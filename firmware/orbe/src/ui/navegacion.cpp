// navegacion.cpp — Movimiento por la rejilla jugador × contador, sin LVGL.

#include "navegacion.h"

Navegacion::Navegacion(const DefinicionJuego &def, const ConfigPartida &c) : def_(&def) {
  const ConfigPartida n = config_normalizada(def, c);
  jugadores_ = n.jugadores;
  const int p = juego_principal(def);
  principal_ = p < 0 ? 0 : p;
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    activo_[i] = config_contador_activo(def, n, i);
  }
}

int Navegacion::filas_de(int i) const {
  if (!activo_[i]) return 0;
  return def_->contadores[i].por_rival ? jugadores_ - 1 : 1;
}

int Navegacion::filas() const {
  int n = 0;
  for (int i = 0; i < CONTADORES_MAX; i++) n += filas_de(i);
  return n;
}

Contador Navegacion::contador() const {
  if (fila_ == 0) return {principal_};
  // Las demás filas, en el orden de la definición, sin el principal.
  int resto = fila_ - filas_de(principal_);
  for (int i = 0; i < CONTADORES_MAX; i++) {
    if (i == principal_) continue;
    const int f = filas_de(i);
    if (resto < f) {
      if (!def_->contadores[i].por_rival) return {i};
      // k-ésima fila de un contador por rival: los rivales en orden, sin el propio jugador.
      return {i, resto < jugador_ ? resto : resto + 1};
    }
    resto -= f;
  }
  return {principal_};
}

ResultadoMover Navegacion::mover(Direccion d) {
  switch (d) {
    case Direccion::Arriba:
      if (fila_ == 0) return ResultadoMover::Tope;
      fila_--;
      return ResultadoMover::Movido;
    case Direccion::Abajo:
      if (fila_ == filas() - 1) return ResultadoMover::Tope;
      fila_++;
      return ResultadoMover::Movido;
    case Direccion::Izquierda:
      if (jugador_ == 0) return ResultadoMover::Tope;
      jugador_--;
      deducir_atacante();
      return ResultadoMover::Movido;
    case Direccion::Derecha:
      if (jugador_ == jugadores_ - 1) return ResultadoMover::Tope;
      jugador_++;
      deducir_atacante();
      return ResultadoMover::Movido;
  }
  return ResultadoMover::Tope;
}

ResultadoMover Navegacion::elegir_jugador(int j) {
  if (j < 0 || j >= jugadores_) return ResultadoMover::SinCambio;
  if (j == jugador_) return ResultadoMover::SinCambio;
  jugador_ = j;
  deducir_atacante();
  return ResultadoMover::Movido;
}

ResultadoMover Navegacion::elegir_rival(int r) {
  const Contador c = contador();
  if (!def_->contadores[c.indice].por_rival) return ResultadoMover::SinCambio;
  if (r < 0 || r >= jugadores_ || r == jugador_ || r == c.rival) return ResultadoMover::SinCambio;
  fila_ += hueco_rival(r) - hueco_rival(c.rival);
  modo_atacante_ = ModoAtacante::Elegido;   // tocar a un rival es elegir quién ataca (paso 68)
  atacante_ = r;
  return ResultadoMover::Movido;
}

ResultadoMover Navegacion::elegir_contador(int indice, int preferido) {
  if (indice < 0 || indice >= CONTADORES_MAX || filas_de(indice) == 0) {
    return ResultadoMover::SinCambio;
  }
  if (contador().indice == indice) return ResultadoMover::SinCambio;
  fila_ = primera_fila(indice);
  if (def_->contadores[indice].por_rival && preferido >= 0 && preferido < jugadores_ &&
      preferido != jugador_) {
    fila_ += hueco_rival(preferido);
  }
  return ResultadoMover::Movido;
}

int Navegacion::primera_fila(int indice) const {
  if (indice == principal_) return 0;
  int fila = filas_de(principal_);
  for (int i = 0; i < indice; i++) {
    if (i != principal_) fila += filas_de(i);
  }
  return fila;
}

ResultadoMover Navegacion::elegir_pareja(int victima, int rival) {
  const Contador c = contador();
  if (!def_->contadores[c.indice].por_rival) return ResultadoMover::SinCambio;
  if (victima < 0 || victima >= jugadores_ || rival < 0 || rival >= jugadores_ ||
      victima == rival) {
    return ResultadoMover::SinCambio;
  }
  if (victima == jugador_ && rival == c.rival) return ResultadoMover::SinCambio;
  // hueco_rival() mira el jugador: primero la víctima, luego su fila.
  jugador_ = victima;
  fila_ = primera_fila(c.indice) + hueco_rival(rival);
  modo_atacante_ = ModoAtacante::Elegido;
  atacante_ = rival;
  return ResultadoMover::Movido;
}

ResultadoMover Navegacion::elegir_victima(int victima, int atacante) {
  const DefContador &dc = def_->contadores[contador().indice];
  if (!dc.atribuible || dc.por_rival) return ResultadoMover::SinCambio;
  if (victima < 0 || victima >= jugadores_ || atacante < 0 || atacante >= jugadores_ ||
      victima == atacante) {
    return ResultadoMover::SinCambio;
  }
  if (victima == jugador_ && modo_atacante_ == ModoAtacante::Elegido && atacante_ == atacante) {
    return ResultadoMover::SinCambio;
  }
  jugador_ = victima;
  modo_atacante_ = ModoAtacante::Elegido;
  atacante_ = atacante;
  return ResultadoMover::Movido;
}

ResultadoMover Navegacion::elegir_atacante(int j) {
  const DefContador &dc = def_->contadores[contador().indice];
  if (!dc.atribuible || dc.por_rival) return ResultadoMover::SinCambio;
  if (j < 0 || j >= jugadores_ || j == jugador_) return ResultadoMover::SinCambio;
  if (modo_atacante_ == ModoAtacante::Elegido && atacante_ == j) return ResultadoMover::SinCambio;
  modo_atacante_ = ModoAtacante::Elegido;
  atacante_ = j;
  return ResultadoMover::Movido;
}

void Navegacion::ir_al_inicio() {
  jugador_ = 0;
  fila_ = 0;
  deducir_atacante();
}
