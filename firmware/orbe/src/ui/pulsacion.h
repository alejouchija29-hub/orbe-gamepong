// pulsacion.h — Lo que dura y cuánto se mueve un dedo apoyado, para el anillo de mantener
// (paso 53.8), sin LVGL. El receptor del táctil (ui/receptor_tactil) le cuenta cuándo se
// apoya el dedo, por dónde va y cuándo se levanta, y le pregunta: si un toque cuenta, si
// una pulsación larga cuenta y cuánto se ve del anillo (ui/vista_mantener).
// Las reglas (decisiones 3, 4 y 7 del paso 53):
// - Un umbral único, PULSACION_UMBRAL_MS: hasta ahí, soltar es un toque; desde ahí se ve el
//   anillo, que se llena hasta la pulsación larga, y soltar antes de que se llene no es
//   nada (ni toque ni pulsación larga). Así se puede empezar a mantener y arrepentirse.
// - Un dedo que se arrastra (más de PULSACION_ARRASTRE_PX desde donde se apoyó, o un
//   gesto) no es una pulsación larga, aunque pase el tiempo: el anillo se va y la larga
//   que llegue después no cuenta. Un arrastre lento no llega a gesto (lo mide LVGL por
//   velocidad) y, sin esto, a 1 s era una pulsación larga.
// - Donde mantener no hace nada, el anillo se ve igual (y el gestor no pide vibrar).
// No depende de nada: se prueba en el PC (pruebas/prueba_pulsacion.cpp).

#pragma once

#include <stdint.h>

// Desde cuándo un dedo apoyado deja de ser un toque y se ve el anillo, en ms. Una sola
// constante, fácil de cambiar: 350 ms es una estimación (un toque normal dura de 80 a
// 200 ms); falta medir en una mesa de verdad los toques lentos (decisión 3).
constexpr uint32_t PULSACION_UMBRAL_MS = 350;

// Cuánto puede alejarse el dedo de donde se apoyó (en x o en y, en px) sin dejar de ser
// una pulsación: el temblor de un dedo quieto son pocos px; un arrastre a propósito, más.
constexpr int PULSACION_ARRASTRE_PX = 20;

// El anillo lleno, en lo que devuelve anillo().
constexpr int PULSACION_ANILLO_LLENO = 1000;

class Pulsacion {
public:
  // larga_ms: lo que tarda la pulsación larga (lvgl_puerto_pulsacion_larga_ms(), en la
  // placa). Si no es mayor que el umbral, se toma el umbral: el anillo no se ve nunca.
  explicit Pulsacion(uint32_t larga_ms = 1000);

  // El dedo se apoya en (x, y) en ms (millis()): empieza una pulsación nueva.
  void apoyar(uint32_t ms, int x, int y);
  // El dedo sigue apoyado, ahora en (x, y): si se ha alejado más de
  // PULSACION_ARRASTRE_PX de donde se apoyó, queda arrastrada. true solo la vez que pasa a
  // arrastrada (paso 58: ahí empieza un arrastre en la mesa); si ya lo estaba (también por
  // arrastrar()) o sin dedo, false.
  bool mover(int x, int y);
  // Un gesto (deslizar): arrastrada sin más.
  void arrastrar();
  // El dedo se levanta en ms. Lo que dure se queda apuntado para toque_vale().
  void soltar(uint32_t ms);

  bool apoyada() const { return apoyada_; }
  // Dónde se apoyó el dedo (lo de apoyar()).
  int x0() const { return x0_; }
  int y0() const { return y0_; }
  bool arrastrada() const { return arrastrada_; }
  // Lo que duró la última, en ms (0 mientras está apoyada o si no ha habido ninguna).
  uint32_t duracion() const { return duracion_; }

  // Cuánto se ve del anillo en ms: -1 si no se ve (sin dedo, arrastrada, antes del
  // umbral o ya en la pulsación larga, que cambia de pantalla); si no, de 0 (al pasar el
  // umbral) a PULSACION_ANILLO_LLENO (al llegar a la larga), en línea recta.
  int anillo(uint32_t ms) const;

  // Para el toque que llega al soltar (LVGL lo manda después de soltar): true si la
  // última pulsación duró menos que el umbral. Sin ninguna pulsación apuntada, true (como
  // antes del paso 53.8: el toque cuenta).
  bool toque_vale() const;

  // Para la pulsación larga que llega con el dedo aún apoyado: true si no se ha
  // arrastrado. Sin ninguna pulsación apuntada, true.
  bool larga_vale() const;

private:
  uint32_t larga_ms_;
  bool conocida_ = false;    // ha habido algún apoyar()
  bool apoyada_ = false;
  bool arrastrada_ = false;
  uint32_t inicio_ = 0;
  uint32_t duracion_ = 0;    // la de la última, al soltar
  int x0_ = 0;
  int y0_ = 0;
};
