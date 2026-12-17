// turnos.cpp — De quién es el turno y cuánto dura (paso 59), sin Arduino ni LVGL.

#include "turnos.h"

// a + b sin pasar de 0xFFFFFFFF (49 días en ms: no pasa, pero así no da la vuelta).
static uint32_t s_sumar(uint32_t a, uint32_t b) {
  return a > 0xFFFFFFFFu - b ? 0xFFFFFFFFu : a + b;
}

void Turnos::reiniciar() { *this = Turnos{}; }

void Turnos::plegar(uint32_t ahora) {
  if (!corriendo_) return;
  const uint32_t d = ahora - desde_;   // con la vuelta de millis(), bien
  partida_acum_ = s_sumar(partida_acum_, d);
  if (empezado()) turno_acum_ = s_sumar(turno_acum_, d);
  desde_ = ahora;
}

void Turnos::correr(bool si, uint32_t ahora) {
  if (si == corriendo_) return;
  if (si) {
    corriendo_ = true;
    desde_ = ahora;
  } else {
    plegar(ahora);
    corriendo_ = false;
  }
}

void Turnos::descontar(uint32_t ms, uint32_t ahora) {
  if (!corriendo_) return;
  const uint32_t lleva = ahora - desde_;
  desde_ += ms < lleva ? ms : lleva;
}

void Turnos::empezar(int j, uint32_t ahora) {
  plegar(ahora);
  empezo_ = juega_ = j;
  numero_ = 1;
  turno_acum_ = 0;
  hay_anterior_ = false;
}

int Turnos::pasar(int jugadores, uint8_t en_juego, uint32_t ahora) {
  if (!empezado() || jugadores < 1) return -1;
  int siguiente = -1;
  // La partida de uno (paso 85.3): PASAR vuelve al mismo y suma una ronda, mientras no haya caído.
  if (jugadores == 1 && juega_ == 0 && (en_juego & 1u)) siguiente = 0;
  for (int k = 1; k < jugadores; k++) {
    const int j = (juega_ + k) % jugadores;
    if ((en_juego >> j) & 1u) {
      siguiente = j;
      break;
    }
  }
  if (siguiente < 0) return -1;
  plegar(ahora);
  hay_anterior_ = true;
  anterior_juega_ = juega_;
  anterior_numero_ = numero_;
  anterior_turno_ = turno_acum_;
  juega_ = siguiente;
  if (numero_ < TURNOS_NUMERO_MAX) numero_++;
  turno_acum_ = 0;
  return siguiente;
}

bool Turnos::deshacer(uint32_t ahora) {
  if (!hay_anterior_) return false;
  plegar(ahora);
  juega_ = anterior_juega_;
  numero_ = anterior_numero_;
  turno_acum_ = s_sumar(anterior_turno_, turno_acum_);
  hay_anterior_ = false;
  return true;
}

uint32_t Turnos::partida_ms(uint32_t ahora) const {
  return corriendo_ ? s_sumar(partida_acum_, ahora - desde_) : partida_acum_;
}

uint32_t Turnos::turno_ms(uint32_t ahora) const {
  if (!empezado()) return 0;
  return corriendo_ ? s_sumar(turno_acum_, ahora - desde_) : turno_acum_;
}

EstadoTurnos Turnos::estado(uint32_t ahora) const {
  EstadoTurnos e;
  e.empezo = empezo_;
  e.juega = juega_;
  e.numero = numero_;
  e.partida_s = partida_ms(ahora) / 1000u;
  e.turno_s = turno_ms(ahora) / 1000u;
  return e;
}

// s segundos en ms, sin pasar de 0xFFFFFFFF.
static uint32_t s_a_ms(uint32_t s) {
  return s > 0xFFFFFFFFu / 1000u ? 0xFFFFFFFFu : s * 1000u;
}

void Turnos::restaurar(const EstadoTurnos &e) {
  *this = Turnos{};
  empezo_ = e.empezo;
  juega_ = e.juega;
  numero_ = e.numero;
  partida_acum_ = s_a_ms(e.partida_s);
  turno_acum_ = empezado() ? s_a_ms(e.turno_s) : 0;
}

bool turnos_valido(const EstadoTurnos &e, int jugadores, bool con_turnos) {
  const bool sin_turno = e.empezo == TURNOS_NINGUNO && e.juega == TURNOS_NINGUNO &&
                         e.numero == 0 && e.turno_s == 0;
  if (!con_turnos || e.empezo == TURNOS_NINGUNO) return sin_turno;
  return e.empezo >= 0 && e.empezo < jugadores && e.juega >= 0 && e.juega < jugadores &&
         e.numero >= 1 && e.numero <= TURNOS_NUMERO_MAX;
}
