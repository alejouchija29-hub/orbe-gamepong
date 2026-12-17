// inactividad.h — Cuándo se atenúa y cuándo se apaga la pantalla por no usarla, sin
// LVGL ni Arduino.
// La retroiluminación es lo que más gasta de la placa: si nadie toca la rueda ni la
// pantalla, a los INACTIVIDAD_ATENUAR_MS se atenúa y a los INACTIVIDAD_APAGAR_MS se
// apaga, ambos contados desde la última actividad. Cualquier giro o toque la vuelve a
// encender. Si estaba apagada, esa entrada solo despierta (no se ve qué se está
// tocando, así que no debe cambiar nada); si solo estaba atenuada, se atiende normal.
// Aquí solo se decide el estado; encender o apagar la luz es cosa del .ino
// (hw/retroiluminacion). Como GuardadoDiferido, no espera ni bloquea: el tiempo llega
// como un número (millis() en el .ino) y se puede probar en el PC (pruebas/).
//
// Uso desde loop():
//   al leer una entrada:  if (inactividad.actividad(ahora)) -> atenderla
//                         (si da false, se descarta: solo ha despertado)
//   en cada vuelta:       if (inactividad.actualizar(ahora)) -> aplicar_luz(estado())
// actualizar() avisa una vez de cada cambio, venga del tiempo o de actividad(): así la
// luz se toca en un solo sitio del .ino y no en cada entrada.

#pragma once

#include <stdint.h>

// Tiempos por defecto, en milisegundos desde la última actividad.
constexpr uint32_t INACTIVIDAD_ATENUAR_MS = 30000;    // 30 s
constexpr uint32_t INACTIVIDAD_APAGAR_MS = 120000;    // 2 min

// Cómo está la pantalla. El orden importa: por tiempo solo se avanza hacia Apagada.
enum class EstadoLuz { Encendida, Atenuada, Apagada };

// Nombre del estado para el Serial ("ENCENDIDA", "ATENUADA", "APAGADA").
const char *estado_luz_nombre(EstadoLuz e);

// Cuándo atenuar y cuándo apagar. 0 = nunca. Si apagar_ms <= atenuar_ms (y ninguno es
// 0), se apaga directamente, sin pasar por atenuada: no tiene sentido atenuar después
// de apagar.
struct TiemposInactividad {
  uint32_t atenuar_ms = INACTIVIDAD_ATENUAR_MS;
  uint32_t apagar_ms = INACTIVIDAD_APAGAR_MS;
};

class Inactividad {
public:
  // Encendida y la última actividad en ahora (ms). Para el final de setup(): el tiempo
  // empieza a contar cuando ya se ve algo, no al arrancar la placa.
  void reiniciar(uint32_t ahora);

  // Ha habido una entrada (giro o toque) en ahora: el tiempo vuelve a empezar y queda
  // Encendida. true si la entrada hay que atenderla; false si la pantalla estaba
  // Apagada y la entrada solo la despierta. Mira el estado que se está viendo (el del
  // último actualizar()), no lo vuelve a calcular: lo que cuenta es lo que veía el
  // usuario al tocar.
  bool actividad(uint32_t ahora);

  // Calcula el estado que toca en ahora y da true, una sola vez, si ha cambiado desde
  // el último true (también si lo ha cambiado actividad() o cambiar_tiempos()): es
  // cuando hay que aplicar la luz. Si se llama tarde, salta directamente al estado que
  // toque (p. ej. de Encendida a Apagada, con un solo true).
  bool actualizar(uint32_t ahora);

  // El estado actual (el del último actualizar() o actividad()).
  EstadoLuz estado() const { return estado_; }

  // Cambia los tiempos sin perder la última actividad. El próximo actualizar() calcula
  // el estado con los nuevos y, si cambia, lo notifica (también hacia atrás: de
  // Apagada a Encendida si ahora es "nunca").
  void cambiar_tiempos(TiemposInactividad t);

  TiemposInactividad tiempos() const { return tiempos_; }

private:
  // El estado que toca, solo por el tiempo pasado desde ultima_.
  EstadoLuz por_tiempo(uint32_t ahora) const;

  TiemposInactividad tiempos_;
  EstadoLuz estado_ = EstadoLuz::Encendida;
  EstadoLuz notificado_ = EstadoLuz::Encendida;   // el del último true de actualizar()
  uint32_t ultima_ = 0;          // instante de la última actividad
  bool recalcular_ = false;      // cambiar_tiempos(): puede volver hacia atrás
};
