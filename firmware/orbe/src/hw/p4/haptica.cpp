// haptica.cpp (P4) — La vibración con un motor ERM (de masa excéntrica) y el puente DRV8837 (IN1 e IN2
// por GPIO, sin I2C ni efectos: ejemplo 08_motor_drive de Waveshare). Cada vibración es una
// secuencia de tramos (empujar, frenar, soltar) que va pasando un esp_timer de un disparo: nadie
// espera en loop().
//
// Un ERM tarda en arrancar y en pararse (no es el LRA de la S3): los tramos empujan un poco más
// de lo que se nota y frenan cortocircuitando el motor (IN1 = IN2 = 1). Las duraciones salen del
// P0 del plan (se nota desde 10 ms; un clic claro, de 20 a 80 ms) y se ajustan probando en la placa.
// Las pausas entre vibraciones son las comunes de haptica.h.

#include "../placa.h"
#if PLACA_P4  // todo el fichero: solo se compila para el P4

#include "../haptica.h"

#include <Arduino.h>
#include <esp_timer.h>
#include <stdio.h>
#include "driver/gpio.h"

// Lo que hace el puente en un tramo.
enum Modo : uint8_t { SOLTAR, EMPUJAR, FRENAR };

struct Tramo {
  Modo modo;
  uint16_t ms;
};

// Las vibraciones (el último tramo, siempre SOLTAR con 0 ms: deja el motor libre y acaba).
// El clic, de 20 a 60 ms tras probarlo (7-dic): con 20 y con 40 se notaba menos que el de la S3. La fuerza
// de un ERM por GPIO no se sube (va a tensión llena): solo cuánto tiempo empuja.
static const Tramo CLIC[] = {{EMPUJAR, 60}, {FRENAR, 15}, {SOLTAR, 0}};
static const Tramo DOBLE[] = {{EMPUJAR, 40}, {FRENAR, 20}, {SOLTAR, 60}, {EMPUJAR, 40}, {FRENAR, 20}, {SOLTAR, 0}};
static const Tramo LARGA[] = {{EMPUJAR, 700}, {FRENAR, 50}, {SOLTAR, 0}};
static const Tramo ALERTA[] = {{EMPUJAR, 700}, {FRENAR, 50}, {SOLTAR, 300}, {EMPUJAR, 700}, {FRENAR, 50}, {SOLTAR, 0}};

static esp_timer_handle_t s_timer = nullptr;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
// La secuencia que suena y por qué tramo va (los toca el esp_timer y loop(), bajo s_mux).
static const Tramo *s_tramos = nullptr;
static uint8_t s_tramo = 0;
static volatile bool s_sonando = false;

static bool s_lista = false;
static bool s_reposo = false;
static uint32_t s_ultimo_clic = 0;
static uint32_t s_bloqueo_hasta = 0;   // hasta cuándo no suenan los de menos prioridad
static uint8_t s_bloqueo_nivel = 0;    // 0 nada, 1 doble, 2 larga, 3 alerta

static void poner(Modo m) {
  gpio_set_level((gpio_num_t)PIN_HAPTICA_IN1, m == SOLTAR ? 0 : 1);
  gpio_set_level((gpio_num_t)PIN_HAPTICA_IN2, m == FRENAR ? 1 : 0);
}

// Pone el tramo actual y programa el siguiente (o acaba). Desde el esp_timer o desde empezar().
static void avanzar() {
  Tramo t;
  portENTER_CRITICAL(&s_mux);
  const bool hay = s_tramos != nullptr;
  if (hay) t = s_tramos[s_tramo++];
  portEXIT_CRITICAL(&s_mux);
  if (!hay) return;
  poner(t.modo);
  if (t.ms == 0) {
    portENTER_CRITICAL(&s_mux);
    s_tramos = nullptr;
    s_sonando = false;
    portEXIT_CRITICAL(&s_mux);
    return;
  }
  esp_timer_start_once(s_timer, (uint64_t)t.ms * 1000ULL);
}

static void al_vencer(void *) { avanzar(); }

// Corta lo que suene y empieza la secuencia.
static void empezar(const Tramo *tramos) {
  if (!s_lista) return;
  esp_timer_stop(s_timer);   // si no estaba en marcha, da un error que no importa
  portENTER_CRITICAL(&s_mux);
  s_tramos = tramos;
  s_tramo = 0;
  s_sonando = true;
  portEXIT_CRITICAL(&s_mux);
  avanzar();
}

// Si lo bloquea algo de más prioridad que aún dura.
static bool bloqueado(uint8_t nivel, uint32_t ahora) {
  return s_bloqueo_nivel >= nivel && (int32_t)(s_bloqueo_hasta - ahora) > 0;
}

static void bloquear(uint8_t nivel, uint32_t ahora, uint32_t ms) {
  s_bloqueo_nivel = nivel;
  s_bloqueo_hasta = ahora + ms;
}

bool haptica_iniciar() {
  if (s_lista) return true;
  const gpio_config_t pines = {
    .pin_bit_mask = (1ULL << PIN_HAPTICA_IN1) | (1ULL << PIN_HAPTICA_IN2),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE,
  };
  if (gpio_config(&pines) != ESP_OK) return false;
  poner(SOLTAR);
  const esp_timer_create_args_t args = {.callback = al_vencer, .arg = nullptr, .dispatch_method = ESP_TIMER_TASK,
                                        .name = "haptica", .skip_unhandled_events = false};
  if (esp_timer_create(&args, &s_timer) != ESP_OK) return false;
  s_lista = true;
  return true;
}

const char *haptica_error() {
  return s_lista ? "" : "GPIO o esp_timer";
}

void haptica_describir(char *texto, size_t tam) {
  snprintf(texto, tam, "ERM con DRV8837 en GPIO%d/%d, clic %u ms + freno %u ms", PIN_HAPTICA_IN1,
           PIN_HAPTICA_IN2, CLIC[0].ms, CLIC[1].ms);
}

void haptica_clic() {
  const uint32_t ahora = millis();
  if (bloqueado(1, ahora) || ahora - s_ultimo_clic < HAPTICA_PAUSA_CLIC_MS) return;
  s_ultimo_clic = ahora;
  empezar(CLIC);
}

void haptica_doble() {
  const uint32_t ahora = millis();
  if (bloqueado(1, ahora)) return;   // también la pausa entre dobles
  bloquear(1, ahora, HAPTICA_PAUSA_TOPE_MS);
  empezar(DOBLE);
}

void haptica_larga() {
  const uint32_t ahora = millis();
  if (bloqueado(2, ahora)) return;
  bloquear(2, ahora, HAPTICA_PAUSA_LARGA_MS);
  empezar(LARGA);
}

void haptica_alerta() {
  const uint32_t ahora = millis();
  bloquear(3, ahora, HAPTICA_PAUSA_ALERTA_MS);
  empezar(ALERTA);
}

// El DRV8837 de esta placa no tiene un reposo aparte que mandar: con el motor suelto (IN1 = IN2 = 0)
// ya no gasta. Se apunta para el log, como en la S3.
void haptica_reposo(bool reposo) { s_reposo = reposo; }

void haptica_atender() {}

bool haptica_ocupada() { return s_sonando; }

bool haptica_en_reposo() { return s_reposo && !s_sonando; }

#endif  // PLACA_P4
