// sorteo.cpp — Quién empieza (paso 56): el estado del sorteo y sus reglas.

#include "sorteo.h"

void Sorteo::empezar(int jugadores, uint8_t en_juego) {
  jugadores_ = jugadores < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
             : (jugadores > JUGADORES_MAX ? JUGADORES_MAX : jugadores);
  const uint8_t todos = static_cast<uint8_t>((1u << jugadores_) - 1);
  en_juego_ = (en_juego & todos) != 0 ? static_cast<uint8_t>(en_juego & todos) : todos;
  estado_ = EstadoSorteo::Pregunta;
  elegido_ = -1;
  desde_ = -1;
  sorteado_ = false;
}

bool Sorteo::sortear(FuenteAleatoria f) {
  if (estado_ == EstadoSorteo::Girando) return false;
  // Sin elegido, el último que juega (así el primer paso cae en el primero).
  int ultimo = jugadores_ - 1;
  while (ultimo > 0 && !en_juego(ultimo)) ultimo--;
  desde_ = elegido_ >= 0 ? elegido_ : ultimo;
  // El k-ésimo de los que juegan (con todos, el k-ésimo jugador: el mismo azar de siempre).
  int n = 0;
  for (int j = 0; j < jugadores_; j++) n += en_juego(j) ? 1 : 0;
  int k = jugador_sortear(n, f);
  for (int j = 0; j < jugadores_; j++) {
    if (!en_juego(j)) continue;
    if (k-- == 0) {
      elegido_ = j;
      break;
    }
  }
  estado_ = EstadoSorteo::Girando;
  sorteado_ = true;
  return true;
}

void Sorteo::visto() {
  if (estado_ == EstadoSorteo::Girando) estado_ = EstadoSorteo::Propuesto;
}

ResultadoMover Sorteo::mover(int pasos) {
  if (pasos == 0 || estado_ == EstadoSorteo::Girando || resuelto()) return ResultadoMover::SinCambio;
  // Desde Pregunta, como si el indicador estuviera justo antes del primero (o justo después
  // del último). Cada paso, al siguiente que juega; sin más, el tope.
  int j = elegido_ >= 0 ? elegido_ : (pasos > 0 ? -1 : jugadores_);
  const int dir = pasos > 0 ? 1 : -1;
  int quedan = pasos > 0 ? pasos : -pasos;
  bool tope = false;
  while (quedan > 0) {
    int siguiente = j + dir;
    while (siguiente >= 0 && siguiente < jugadores_ && !en_juego(siguiente)) siguiente += dir;
    if (siguiente < 0 || siguiente >= jugadores_) {
      tope = true;
      break;
    }
    j = siguiente;
    quedan--;
  }
  if (j >= 0 && j < jugadores_ && j != elegido_) {
    elegido_ = j;
    estado_ = EstadoSorteo::Propuesto;
  }
  return tope ? ResultadoMover::Tope : ResultadoMover::Movido;
}

bool Sorteo::elegir(int j) {
  if (estado_ == EstadoSorteo::Girando || resuelto() || !en_juego(j) || j == elegido_) {
    return false;
  }
  elegido_ = j;
  estado_ = EstadoSorteo::Propuesto;
  return true;
}

bool Sorteo::confirmar() {
  if (estado_ != EstadoSorteo::Propuesto) return false;
  estado_ = EstadoSorteo::Confirmado;
  return true;
}
