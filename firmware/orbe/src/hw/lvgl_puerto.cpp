// lvgl_puerto.cpp — Puente entre LVGL 9.6 y la pantalla (pantalla.c).
// LVGL pinta en s_bufer (una franja de PANTALLA_FRANJA_ALTO filas) y volcar()
// la envía al panel con pantalla_dibujar().
// Lo que no hace falta aquí, y por qué:
//  - Sin intercambio manual de bytes: LVGL ya pinta en LV_COLOR_FORMAT_RGB565_SWAPPED
//    (lv_conf.h), que sustituye a LV_COLOR_16_SWAP de la 8.4.
//  - Sin temporizador de tick (lv_tick_inc): lv_tick_set_cb() le da a LVGL millis().
//    En la 8.4 lo hacía LV_TICK_CUSTOM en lv_conf.h; la 9 quitó esa opción.
//  - Sin mutex: todas las llamadas a lv_* se hacen desde loop().
// El táctil (tactil.h) se registra como puntero con lvgl_puerto_registrar_tactil()
// y LVGL lo lee con leer_tactil(). Con la pantalla apagada (lvgl_puerto_tactil_dormido)
// leer_tactil() se traga el toque que la despierta: LVGL no llega a verlo.

#include "lvgl_puerto.h"

#include <Arduino.h>
#include <lvgl.h>
#include "esp_heap_caps.h"
#include "../app/log.h"
#include "pantalla.h"
#include "tactil.h"

// La API cambia entre versiones: si el IDE actualiza la librería, mejor fallar aquí.
#if LVGL_VERSION_MAJOR != 9 || LVGL_VERSION_MINOR != 6
#error "Hace falta LVGL 9.6.x (ver docs/development.md)"
#endif

// ORBE_LV_CONF lo define nuestro lv_conf.h. Si falta, LVGL ha cogido otro (o ninguno).
#ifndef ORBE_LV_CONF
#error "LVGL no usa firmware/orbe/lv_conf.h (ver docs/development.md)"
#endif

// pantalla_dibujar() espera RGB565 con los bytes ya intercambiados. En la 9,
// LV_COLOR_DEPTH sale de LV_COLOR_FORMAT_DEFAULT, y el pintado por software
// necesita tener activado ese formato.
#if LV_COLOR_DEPTH != 16 || !LV_DRAW_SW_SUPPORT_RGB565_SWAPPED
#error "lv_conf.h: hace falta LV_COLOR_FORMAT_RGB565_SWAPPED y LV_DRAW_SW_SUPPORT_RGB565_SWAPPED"
#endif

// Restos de un lv_conf.h de la 8.4: el formato ya va intercambiado.
#if defined(LV_COLOR_16_SWAP) && LV_COLOR_16_SWAP
#error "lv_conf.h: quita LV_COLOR_16_SWAP: se intercambiarían dos veces"
#endif

// pantalla_dibujar() espera las filas seguidas, sin relleno al final de cada una.
#if LV_DRAW_BUF_STRIDE_ALIGN != 1
#error "lv_conf.h: hace falta LV_DRAW_BUF_STRIDE_ALIGN 1 (filas sin relleno)"
#endif

// LV_COLOR_FORMAT_* es un enum: el preprocesador no lo ve, el compilador sí.
static_assert(LV_COLOR_FORMAT_DEFAULT == LV_COLOR_FORMAT_RGB565_SWAPPED,
              "lv_conf.h: LV_COLOR_FORMAT_DEFAULT debe ser LV_COLOR_FORMAT_RGB565_SWAPPED");

// Bytes del búfer de dibujo: una franja de PANTALLA_FRANJA_ALTO filas a 2 bytes
// por píxel (360 x 40 x 2 = 28,8 KB). La pantalla entera no cabe en RAM interna
// con DMA. Va en bytes y no en lv_color_t: en la 9, lv_color_t mide 3 bytes
// (RGB888) aunque el búfer se pinte en RGB565.
static constexpr uint32_t LVGL_PUERTO_BYTES = PANTALLA_ANCHO * PANTALLA_FRANJA_ALTO * 2;

// Cuánto hay que mantener el dedo para que LVGL lo cuente como pulsación larga.
// Por defecto son 400 ms (LV_INDEV_DEF_LONG_PRESS_TIME): demasiado poco, un roce
// algo largo bastaría para, p. ej., reiniciar la partida sin querer.
#define LVGL_PUERTO_PULSACION_LARGA_MS 1000

// 1 = escribe en el log (app/log.h) cada toque y cada suelta (solo los cambios, no cada lectura).
// Apagado: ya se sabe que el táctil funciona y el log cuenta lo que hace cada pantalla.
#define LVGL_PUERTO_LOG_TACTIL 0

// 1 = mide cuánto tarda cada refresco de LVGL y lo escribe en el log, una línea por
// racha (refrescos seguidos, p. ej. los de una animación): cuántos, en cuánto tiempo, a
// cuántos FPS, y cuánto se va en dibujar (LVGL pinta en s_bufer) y en enviar
// (pantalla_dibujar(), el QSPI). Sirve para saber si una animación va fluida en la placa
// (paso 20: la moneda que gira). Solo para medir: dejarlo siempre en 0 en los commits
// (pruebas/ejecutar.sh lo vigila).
#define LVGL_PUERTO_MEDIR_REFRESCO 0

static lv_display_t *s_pantalla = nullptr;   // la pantalla tal como la ve LVGL
static uint8_t *s_bufer = nullptr;           // los píxeles (nullptr = sin iniciar)
static esp_err_t s_ultimo_error = ESP_OK;
static lv_indev_t *s_tactil = nullptr;       // el táctil como puntero (nullptr = sin registrar)
static TactilPunto s_ultimo_punto;           // último punto con el dedo apoyado
static bool s_hubo_toque = false;      // dedo apoyado desde el último lvgl_puerto_tomar_toque()
static bool s_dormido = false;         // pantalla apagada: LVGL no debe ver ningún toque
static bool s_ignorando = false;       // tragándose un toque hasta que se levante el dedo
static bool s_lvgl_pulsado = false;    // lo último que se le dijo a LVGL fue PRESSED
static bool s_panel_dormido = false;   // panel en SLPIN o saliendo: no se le manda nada

#if LVGL_PUERTO_MEDIR_REFRESCO
// Una racha termina cuando pasan estos ms sin refrescos: entonces se escribe su línea.
// 300 es más que el periodo de refresco (LV_DEF_REFR_PERIOD, 33 ms) y que el fotograma
// más largo de la animación (115 ms): una animación entera sale en una sola línea.
#define LVGL_PUERTO_RACHA_PAUSA_MS 300

// Lo que se lleva medido de la racha en curso. Un refresco es lo que va de
// LV_EVENT_RENDER_START a LV_EVENT_RENDER_READY: todas las zonas que había que repintar,
// cada una pintada por franjas y enviada al panel en volcar().
struct RachaRefresco {
  uint32_t refrescos = 0;   // 0 = no hay racha
  uint32_t desde_ms = 0;    // inicio del primer refresco de la racha
  uint32_t hasta_ms = 0;    // fin del último
  uint64_t dibujo_us = 0;   // suma de lo que se ha ido en dibujar (total - envío)
  uint64_t envio_us = 0;    // suma de lo que se ha ido en pantalla_dibujar()
  uint32_t dibujo_max_us = 0;
  uint32_t envio_max_us = 0;
  uint64_t px = 0;          // píxeles enviados al panel
};

static RachaRefresco s_racha;
static uint32_t s_refresco_desde_us = 0;   // micros() al empezar el refresco en curso
static uint32_t s_refresco_envio_us = 0;   // envío del refresco en curso (de volcar())

// LV_EVENT_RENDER_START: empieza un refresco.
static void medir_inicio(lv_event_t *e) {
  (void)e;
  s_refresco_desde_us = micros();
  s_refresco_envio_us = 0;
  if (s_racha.refrescos == 0) s_racha.desde_ms = millis();
}

// LV_EVENT_RENDER_READY: acaba el refresco; lo que no ha sido enviar ha sido dibujar.
static void medir_fin(lv_event_t *e) {
  (void)e;
  const uint32_t total = micros() - s_refresco_desde_us;
  const uint32_t envio = s_refresco_envio_us;
  const uint32_t dibujo = total > envio ? total - envio : 0;
  s_racha.refrescos++;
  s_racha.dibujo_us += dibujo;
  s_racha.envio_us += envio;
  if (dibujo > s_racha.dibujo_max_us) s_racha.dibujo_max_us = dibujo;
  if (envio > s_racha.envio_max_us) s_racha.envio_max_us = envio;
  s_racha.hasta_ms = millis();
}

// Si la racha ha terminado (LVGL_PUERTO_RACHA_PAUSA_MS sin refrescos), escribe su línea y
// empieza otra: "Refresco: 18 en 612 ms (29.4 FPS), dibujo medio 3120 us (max 9800),
// envio medio 2400 us (max 8100), 1234 kpx". Los FPS son los refrescos entre lo que va
// del inicio del primero al fin del último, en décimas y con enteros (sin float); con
// uno solo no dicen nada: "(- FPS)". Fuera de los callbacks de LVGL: log_info
// no tarda tanto, pero y no debe contar en la medida.
static void medir_informar() {
  if (s_racha.refrescos == 0 || millis() - s_racha.hasta_ms < LVGL_PUERTO_RACHA_PAUSA_MS) {
    return;
  }
  const RachaRefresco r = s_racha;
  s_racha = RachaRefresco{};
  const uint32_t ms = r.hasta_ms - r.desde_ms;
  char fps[16];
  if (r.refrescos > 1 && ms > 0) {
    const uint32_t decimas = (uint32_t)((uint64_t)r.refrescos * 10000 / ms);
    snprintf(fps, sizeof(fps), "%lu.%lu", (unsigned long)(decimas / 10),
             (unsigned long)(decimas % 10));
  } else {
    snprintf(fps, sizeof(fps), "-");
  }
  log_info("lvgl", "Refresco: %lu en %lu ms (%s FPS), dibujo medio %lu us (max %lu), "
                   "envio medio %lu us (max %lu), %lu kpx",
           (unsigned long)r.refrescos, (unsigned long)ms, fps,
           (unsigned long)(r.dibujo_us / r.refrescos), (unsigned long)r.dibujo_max_us,
           (unsigned long)(r.envio_us / r.refrescos), (unsigned long)r.envio_max_us,
           (unsigned long)(r.px / 1000));
}
#endif

// Reloj de LVGL: milisegundos desde el arranque.
static uint32_t leer_ms() {
  return millis();
}

// El ST77916 solo acepta rectángulos con esquinas pares: ensanchamos la zona que
// LVGL va a redibujar para que empiece en par y acabe en impar (ancho y alto pares).
// En la 9 ya no hay rounder_cb: se hace en el evento LV_EVENT_INVALIDATE_AREA.
static void redondear(lv_event_t *e) {
  lv_area_t *area = lv_event_get_invalidated_area(e);
  area->x1 &= ~1;
  area->y1 &= ~1;
  area->x2 |= 1;
  area->y2 |= 1;
}

// LVGL ha terminado de pintar una zona en s_bufer: la mandamos al panel.
// LVGL usa x2/y2 incluidos y pantalla_dibujar() los quiere excluidos: de ahí el +1.
// En la 9 los píxeles llegan como bytes (uint8_t *): el formato lo dice la pantalla.
static void volcar(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
#if LVGL_PUERTO_MEDIR_REFRESCO
  const uint32_t desde = micros();
#endif
  // Con el panel dormido o despertando, LVGL pinta en s_bufer pero no se envía: el panel
  // no lo necesita (al despertar se repinta todo, lvgl_puerto_invalidar_todo()) y así
  // nada le llega antes de los ms que pide tras SLPOUT.
  esp_err_t err = ESP_OK;
  if (!s_panel_dormido) {
    err = pantalla_dibujar(area->x1, area->y1, area->x2 + 1, area->y2 + 1,
                           reinterpret_cast<const uint16_t *>(px_map));
  }
#if LVGL_PUERTO_MEDIR_REFRESCO
  s_refresco_envio_us += micros() - desde;
  s_racha.px += (uint64_t)lv_area_get_width(area) * (uint64_t)lv_area_get_height(area);
#endif
  if (err != ESP_OK) s_ultimo_error = err;
  // Siempre, aunque haya fallado: si no, LVGL se queda esperando el búfer para siempre.
  // pantalla_dibujar() ya ha esperado al DMA, así que el búfer está libre.
  lv_display_flush_ready(disp);
}

// Los avisos de LVGL (LV_USE_LOG) van al log de la placa (app/log.h, área «lvgl»), con su nivel;
// el texto ya trae el nivel y el sitio, y el salto de línea de detrás lo quita el log.
static void registrar(lv_log_level_t nivel, const char *texto) {
  const NivelLog n = nivel == LV_LOG_LEVEL_ERROR  ? NivelLog::Error
                     : nivel == LV_LOG_LEVEL_WARN ? NivelLog::Aviso
                                                  : NivelLog::Info;
  log_escribir(n, "lvgl", "%s", texto);
}

// LVGL pregunta por el táctil cada LV_DEF_REFR_PERIOD ms (33 en lv_conf.h): es el
// periodo del temporizador que crea lv_indev_create(), y corre dentro de
// lv_timer_handler(), o sea, desde loop(). Basta para seguir un dedo.
// Al soltar, LVGL quiere el punto donde se levantó el dedo: el último que se leyó
// apoyado. Si la lectura falla, tactil_leer() deja pulsado = false: cuenta como suelta.
static void leer_tactil(lv_indev_t *indev, lv_indev_data_t *data) {
  (void)indev;
  TactilPunto punto;
  tactil_leer(punto);
#if LVGL_PUERTO_LOG_TACTIL
  static bool estaba_pulsado = false;
  if (punto.pulsado && !estaba_pulsado) {
    log_info("tactil", "Toque: (%u, %u)", punto.x, punto.y);
  } else if (!punto.pulsado && estaba_pulsado) {
    log_info("tactil", "Suelta: (%u, %u)", s_ultimo_punto.x, s_ultimo_punto.y);
  }
  estaba_pulsado = punto.pulsado;
#endif
  if (punto.pulsado) {
    s_ultimo_punto = punto;
    s_hubo_toque = true;
    // Con la pantalla apagada, el dedo que se apoya empieza a ignorarse aquí mismo, antes
    // de que LVGL vea un solo PRESSED. Es el orden lo que importa: si LVGL viera PRESSED
    // y luego le dijéramos RELEASED, al "soltar" mandaría LV_EVENT_SHORT_CLICKED
    // (indev_proc_release() de lv_indev.c) y el toque que solo despierta tiraría el dado.
    if (s_dormido) s_ignorando = true;
  } else {
    s_ignorando = false;   // el dedo se ha levantado de verdad: el siguiente ya cuenta
  }
  data->point.x = s_ultimo_punto.x;
  data->point.y = s_ultimo_punto.y;
  // Mientras se ignora, siempre "suelto": para LVGL ese toque no existe. Sigue hasta que
  // se levante el dedo aunque la pantalla ya esté encendida (s_dormido ya en false).
  const bool pulsado = punto.pulsado && !s_ignorando;
  data->state = pulsado ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
  s_lvgl_pulsado = pulsado;
}

bool lvgl_puerto_iniciar() {
  if (s_bufer != nullptr) return true;   // ya iniciado

  // DMA + interna: el bus QSPI lee el búfer directamente, y la PSRAM sería más lenta.
  // Alineado a LV_DRAW_BUF_ALIGN: la 9 lo exige para los búferes de dibujo.
  s_bufer = static_cast<uint8_t *>(
      heap_caps_aligned_alloc(LV_DRAW_BUF_ALIGN, LVGL_PUERTO_BYTES,
                              MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (s_bufer == nullptr) return false;

  lv_init();
  // Después de lv_init(): lv_init() pone a cero el estado de LVGL.
  lv_tick_set_cb(leer_ms);
  lv_log_register_print_cb(registrar);

  s_pantalla = lv_display_create(PANTALLA_ANCHO, PANTALLA_ALTO);
  if (s_pantalla == nullptr) {
    heap_caps_free(s_bufer);
    s_bufer = nullptr;
    return false;
  }
  lv_display_add_event_cb(s_pantalla, redondear, LV_EVENT_INVALIDATE_AREA, nullptr);

  // Un solo búfer: con dos, LVGL pintaría uno mientras el DMA envía el otro, pero
  // pantalla_dibujar() espera al DMA y no se ganaría nada.
  // PARTIAL: LVGL pinta por trozos que caben en el búfer (como en la 8.4).
  lv_display_set_buffers(s_pantalla, s_bufer, nullptr, LVGL_PUERTO_BYTES,
                         LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(s_pantalla, volcar);
#if LVGL_PUERTO_MEDIR_REFRESCO
  lv_display_add_event_cb(s_pantalla, medir_inicio, LV_EVENT_RENDER_START, nullptr);
  lv_display_add_event_cb(s_pantalla, medir_fin, LV_EVENT_RENDER_READY, nullptr);
#endif
  return true;
}

bool lvgl_puerto_registrar_tactil() {
  if (s_tactil != nullptr) return true;    // ya registrado
  if (s_pantalla == nullptr) return false; // LVGL sin iniciar

  s_tactil = lv_indev_create();
  if (s_tactil == nullptr) return false;
  lv_indev_set_type(s_tactil, LV_INDEV_TYPE_POINTER);   // un dedo que señala (x, y)
  lv_indev_set_display(s_tactil, s_pantalla);           // el táctil va sobre nuestra pantalla
  lv_indev_set_read_cb(s_tactil, leer_tactil);
  lv_indev_set_long_press_time(s_tactil, LVGL_PUERTO_PULSACION_LARGA_MS);
  return true;
}

void lvgl_puerto_refrescar_ya() {
  lv_refr_now(s_pantalla);
}

void lvgl_puerto_invalidar_todo() {
  if (s_pantalla == nullptr) return;
  lv_obj_invalidate(lv_screen_active());
  lv_obj_invalidate(lv_layer_top());   // la batería va ahí, encima de todas
}

void lvgl_puerto_panel_dormido(bool dormido) {
  s_panel_dormido = dormido;
}

uint32_t lvgl_puerto_atender() {
  const uint32_t espera = lv_timer_handler();
#if LVGL_PUERTO_MEDIR_REFRESCO
  medir_informar();
#endif
  return espera;
}

bool lvgl_puerto_tomar_toque() {
  const bool hubo = s_hubo_toque;
  s_hubo_toque = false;
  return hubo;
}

void lvgl_puerto_tactil_dormido(bool dormido) {
  // Caso raro: se apaga justo con el dedo apoyado y LVGL ya lo ha visto pulsado (en
  // condiciones normales no pasa: mantener el dedo es actividad y no deja apagar). Pasar
  // a RELEASED a secas daría un clic, así que antes se le pide a LVGL que espere a la
  // suelta: con wait_until_release, indev_proc_release() olvida el objeto pulsado y no
  // manda ni RELEASED ni SHORT_CLICKED. Y se sigue ignorando hasta levantar el dedo.
  if (dormido && s_lvgl_pulsado && s_tactil != nullptr) {
    lv_indev_wait_release(s_tactil);
    s_ignorando = true;
  }
  s_dormido = dormido;
}

uint32_t lvgl_puerto_pulsacion_larga_ms() {
  return LVGL_PUERTO_PULSACION_LARGA_MS;
}

esp_err_t lvgl_puerto_tomar_error() {
  esp_err_t err = s_ultimo_error;
  s_ultimo_error = ESP_OK;
  return err;
}
