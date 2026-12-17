// receptor_tactil.h — Convierte lo que LVGL detecta en el táctil (deslizar, toque corto y
// pulsación larga) en Entradas (entrada.h) y las guarda en una cola pequeña. El .ino las
// recoge en loop() con tomar() y decide qué hacer: así ninguna vista escucha el táctil
// por su cuenta y la lógica no vive dentro de los callbacks de LVGL.
// Desde el paso 53.8 sigue también el dedo apoyado (cuándo se apoya, por dónde va y
// cuándo se levanta) con una Pulsacion (ui/pulsacion): un toque que dura más que
// PULSACION_UMBRAL_MS ya no cuenta, un arrastre no es una pulsación larga, y anillo() dice
// cuánto se ve del anillo de mantener (ui/vista_mantener).
// Desde el paso 58, donde se puede apuntar arrastrando (permitir_arrastre(), lo dice el gestor
// en cada vuelta), el dedo que pasa a arrastrado manda un arrastre (TipoEntrada::Arrastre:
// Empieza, Mueve en cada lectura y Suelta al levantarlo) y ni el gesto ni la pulsación larga
// con el dedo arrastrado lo cortan (sin Deslizar, sin descarte y sin lv_indev_wait_release()).
// Donde no, todo como en el paso 57.
// Pensado para una sola instancia. Como vista_foco.h, la cabecera no incluye <lvgl.h>.

#pragma once

#include <stdint.h>

#include "entrada.h"
#include "pulsacion.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)
struct _lv_event_t;   // lv_event_t de LVGL 9.6 (typedef struct _lv_event_t lv_event_t)

// Lo que el receptor ha tirado (paso 53.8), para contarlo por el Serial: así se puede
// ajustar PULSACION_UMBRAL_MS viendo cuánto duran los toques que no cuentan.
enum class Descarte {
  Ninguno,
  ToqueLento,        // un toque de PULSACION_UMBRAL_MS o más (ver duración)
  LargaArrastrada,   // una pulsación larga con el dedo arrastrado
};

// Cuántas entradas caben sin recoger. Entre dos vueltas de loop() llega como mucho una o
// dos (el dedo no da para más), así que 4 sobra; si se llena, se descartan las nuevas.
constexpr int RECEPTOR_TACTIL_COLA_TAM = 4;

class ReceptorTactil {
public:
  // Escucha en esa pantalla los gestos, los toques cortos y las pulsaciones largas.
  // Se llama una vez por cada pantalla que se cree, tras lvgl_puerto_iniciar().
  // Con nullptr (la pantalla no se pudo crear) no hace nada.
  void escuchar(_lv_obj_t *pantalla);

  // true si hay alguna entrada pendiente; deja en e la más antigua y la quita de la cola.
  bool tomar(Entrada &e);

  // Lo que tarda la pulsación larga (lvgl_puerto_pulsacion_larga_ms()): hasta ahí se
  // llena el anillo. Se llama en setup(), antes del primer toque.
  void fijar_larga_ms(uint32_t ms) { pulsacion_ = Pulsacion(ms); }

  // Cuánto se ve ahora del anillo de mantener (Pulsacion::anillo(), con el reloj de LVGL,
  // que es millis()): -1 si nada. Desde loop().
  int anillo() const;

  // true si desde la última llamada se ha tirado algo (el último): qué, y cuánto duró el
  // toque. Desde loop(), para el Serial.
  bool tomar_descarte(Descarte &d, uint32_t &ms);

  // Si ahora se puede apuntar arrastrando (paso 58: GestorPantallas::arrastre_posible()). Desde
  // loop(), en cada vuelta, antes de lvgl_puerto_atender(). Un arrastre que ya ha empezado
  // sigue hasta soltar aunque deje de estar permitido (el gestor lo ignora si lo ha cancelado).
  void permitir_arrastre(bool si) { arrastre_permitido_ = si; }
  // Las lecturas del dedo (PRESSING) del último arrastre, desde que empezó: para medir en la
  // placa cuántas muestras da el táctil (paso 58).
  int arrastre_muestras() const { return arrastre_muestras_; }

private:
  // Callbacks de LVGL para LV_EVENT_GESTURE, LV_EVENT_SHORT_CLICKED y
  // LV_EVENT_LONG_PRESSED; reciben el receptor en user_data.
  static void al_deslizar(_lv_event_t *e);
  static void al_tocar(_lv_event_t *e);
  static void al_pulsar_largo(_lv_event_t *e);
  // Y para seguir el dedo (paso 53.8): LV_EVENT_PRESSED, LV_EVENT_PRESSING, y
  // LV_EVENT_RELEASED o LV_EVENT_PRESS_LOST (tras un gesto o una pulsación larga, con
  // lv_indev_wait_release(), LVGL manda PRESS_LOST en vez de RELEASED).
  static void al_apoyar(_lv_event_t *e);
  static void al_mover(_lv_event_t *e);
  static void al_soltar(_lv_event_t *e);

  // Mete e al final de la cola; si está llena, la descarta.
  void encolar(const Entrada &e);
  // El dedo, en (x, y) respecto al centro, en una lectura: Pulsacion::mover() y, con el
  // arrastre permitido, Empieza (al pasar a arrastrado) o Mueve (si el punto ha cambiado).
  void seguir(int x, int y);
  // Encola un Mueve; si el último de la cola es otro Mueve, lo sobrescribe (la cola de 4 no
  // se llena aunque loop() tarde).
  void encolar_mueve(int x, int y);

  // Cola circular: primero_ es la más antigua y cuantas_ las que hay.
  Entrada cola_[RECEPTOR_TACTIL_COLA_TAM] = {};
  int primero_ = 0;
  int cuantas_ = 0;
  // El dedo apoyado (paso 53.8) y lo último que se ha tirado.
  Pulsacion pulsacion_;
  Descarte descarte_ = Descarte::Ninguno;
  uint32_t descarte_ms_ = 0;
  // El arrastre (paso 58): si está permitido, si hay uno en marcha (desde Empieza hasta
  // soltar), el último punto mandado y cuántas lecturas lleva.
  bool arrastre_permitido_ = false;
  bool arrastrando_ = false;
  int arrastre_x_ = 0;
  int arrastre_y_ = 0;
  int arrastre_muestras_ = 0;
};
