// inactividad.cpp — Cuándo se atenúa y cuándo se apaga la pantalla por no usarla.

#include "inactividad.h"

const char *estado_luz_nombre(EstadoLuz e) {
  switch (e) {
    case EstadoLuz::Encendida: return "ENCENDIDA";
    case EstadoLuz::Atenuada: return "ATENUADA";
    case EstadoLuz::Apagada: return "APAGADA";
  }
  return "";
}

void Inactividad::reiniciar(uint32_t ahora) {
  estado_ = EstadoLuz::Encendida;
  ultima_ = ahora;
  recalcular_ = false;
  // notificado_ no se toca: si la luz no estaba encendida, actualizar() avisará.
}

bool Inactividad::actividad(uint32_t ahora) {
  const bool atender = estado_ != EstadoLuz::Apagada;
  estado_ = EstadoLuz::Encendida;
  ultima_ = ahora;
  recalcular_ = false;
  return atender;
}

EstadoLuz Inactividad::por_tiempo(uint32_t ahora) const {
  // Resta sin signo, como en GuardadoDiferido: sigue dando el tiempo pasado aunque
  // millis() haya dado la vuelta desde la última actividad.
  const uint32_t pasado = ahora - ultima_;
  // Apagar se mira primero: si apagar_ms <= atenuar_ms, al llegar a apagar_ms ya es
  // Apagada, y antes no se llega a atenuar_ms. Así se apaga sin pasar por Atenuada.
  if (tiempos_.apagar_ms != 0 && pasado >= tiempos_.apagar_ms) return EstadoLuz::Apagada;
  if (tiempos_.atenuar_ms != 0 && pasado >= tiempos_.atenuar_ms) return EstadoLuz::Atenuada;
  return EstadoLuz::Encendida;
}

bool Inactividad::actualizar(uint32_t ahora) {
  const EstadoLuz nuevo = por_tiempo(ahora);
  if (recalcular_) {
    // Tras cambiar_tiempos() vale lo que digan los tiempos nuevos, aunque sea volver
    // atrás.
    estado_ = nuevo;
    recalcular_ = false;
  } else if (nuevo > estado_) {
    // Por tiempo solo se avanza. Si no, al pasar ~49 días apagada, la resta daría la
    // vuelta, "pasado" volvería a ser pequeño y la pantalla se encendería sola.
    estado_ = nuevo;
  }
  if (estado_ == notificado_) return false;
  notificado_ = estado_;
  return true;
}

void Inactividad::cambiar_tiempos(TiemposInactividad t) {
  tiempos_ = t;
  recalcular_ = true;
}
