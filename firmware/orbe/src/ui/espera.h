// espera.h — Una cuenta atrás que se consulta, sin Arduino ni LVGL.
// empezar() pone la cuenta en marcha (o la vuelve a empezar, si ya lo estaba),
// cancelar() la quita y toca() dice, una sola vez, cuándo han pasado los ms de la
// espera desde el último empezar(). No espera nunca: loop() pregunta en cada vuelta.
// Quién decide qué se espera y qué pasa al acabar es otro (el gestor de pantallas y el
// .ino); aquí solo se cuenta el tiempo. Se usa para:
// - el fin de la partida (ESPERA_FIN_MS): al quedar uno en pie (o ninguno), el fin no sale
//   al momento: el número tiene que verse un rato en la partida (con el rojo de letal), y
//   la rueda puede seguir girando o corregir un error antes de que la pantalla cambie.
//   Cada giro que cambia algo con la partida aún acabada la vuelve a empezar, y uno que
//   deja dos en pie la cancela.
// No depende de Arduino ni de LVGL: el tiempo llega como un número (millis() en el
// .ino). Así se puede probar en el PC (pruebas/).

#pragma once

#include <stdint.h>

// Lo que se espera desde el último giro que deja la partida acabada, en milisegundos.
constexpr uint32_t ESPERA_FIN_MS = 1200;

class Espera {
public:
  // Una espera de ms milisegundos, parada.
  explicit Espera(uint32_t ms) : ms_(ms) {}

  // Empieza la cuenta en el instante ahora (ms); si ya estaba en marcha, la reinicia.
  void empezar(uint32_t ahora);

  // Ya no hay espera: toca() no devolverá true hasta el próximo empezar().
  void cancelar();

  // true desde empezar() hasta cancelar() o hasta que toca() devuelva true.
  bool pendiente() const { return pendiente_; }

  // true, una sola vez, cuando han pasado los ms de la espera desde el último empezar().
  // Resta sin signo: vale también cuando millis() da la vuelta (cada ~49 días).
  bool toca(uint32_t ahora);

  // Los ms de la espera.
  uint32_t ms() const { return ms_; }

private:
  uint32_t ms_;
  bool pendiente_ = false;
  uint32_t desde_ = 0;   // instante del último empezar()
};
