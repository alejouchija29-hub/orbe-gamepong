// partida.cpp — Lógica de la partida, sin Arduino.

#include "partida.h"

#include <algorithm>
#include <iterator>

bool contador_es_letal(const DefContador &c, int valor) {
  switch (c.letal) {
    case CuandoLetal::IgualOMenos: return valor <= c.umbral;
    case CuandoLetal::IgualOMas: return valor >= c.umbral;
    case CuandoLetal::Nunca: break;
  }
  return false;
}

bool contador_en_meta(const DefContador &c, int valor) {
  switch (c.gana) {
    case CuandoLetal::IgualOMenos: return valor <= c.meta;
    case CuandoLetal::IgualOMas: return valor >= c.meta;
    case CuandoLetal::Nunca: break;
  }
  return false;
}

// Suma delta a valor saturando en el rango del contador y dice qué ha pasado (ver
// Jugador::sumar).
static ResultadoSuma s_sumar_saturado(int &valor, int delta, const DefContador &c) {
  if (delta == 0) return ResultadoSuma::SinCambio;

  // Sumamos en long long: valor + delta en int podría desbordar (p. ej. delta = INT_MAX).
  const long long suma = static_cast<long long>(valor) + delta;
  const int nuevo = static_cast<int>(std::clamp<long long>(suma, c.minimo, c.maximo));
  const int antes = valor;
  valor = nuevo;

  // Tope: hemos quedado en el límite empujando hacia él (hayamos llegado ahora o no).
  if ((delta > 0 && nuevo == c.maximo) || (delta < 0 && nuevo == c.minimo)) {
    return ResultadoSuma::Tope;
  }
  // Letal: cruzamos el umbral, aunque un giro rápido se lo salte (p. ej. de 2 a -1 vidas).
  if (!contador_es_letal(c, antes) && contador_es_letal(c, nuevo)) return ResultadoSuma::Letal;
  // Meta: lo mismo con la meta (paso 49).
  if (!contador_en_meta(c, antes) && contador_en_meta(c, nuevo)) {
    return ResultadoSuma::Meta;
  }
  return nuevo != antes ? ResultadoSuma::Cambio : ResultadoSuma::SinCambio;
}

static bool s_rival_en_rango(int rival) {
  return rival >= 0 && rival < JUGADORES_MAX;
}

static bool s_contador_existe(const DefinicionJuego *def, int indice) {
  return def != nullptr && indice >= 0 && indice < def->n_contadores &&
         indice < CONTADORES_MAX;
}

int Jugador::casillas(int i) const {
  return def_->contadores[i].por_rival ? JUGADORES_MAX : 1;
}

int Jugador::valor(int indice, int rival) const {
  if (!s_contador_existe(def_, indice)) return 0;
  if (!def_->contadores[indice].por_rival) return valores_[indice][0];
  return s_rival_en_rango(rival) ? valores_[indice][rival] : 0;
}

bool Jugador::ha_perdido() const {
  if (def_ == nullptr) return false;
  switch (def_->perder) {
    case FinPerder::CualquierLetal:
      for (int i = 0; i < def_->n_contadores && i < CONTADORES_MAX; i++) {
        for (int k = 0; k < casillas(i); k++) {
          if (contador_es_letal(def_->contadores[i], valores_[i][k])) return true;
        }
      }
      break;
  }
  return false;
}

bool Jugador::ha_ganado() const {
  if (def_ == nullptr) return false;
  switch (def_->ganar) {
    case FinGanar::Nunca: return false;
    case FinGanar::CualquierMeta: break;
  }
  if (ha_perdido()) return false;   // quien ha perdido ya no gana
  for (int i = 0; i < def_->n_contadores && i < CONTADORES_MAX; i++) {
    for (int k = 0; k < casillas(i); k++) {
      if (contador_en_meta(def_->contadores[i], valores_[i][k])) return true;
    }
  }
  return false;
}

void Jugador::reiniciar(const DefinicionJuego &def, const int (&inicios)[CONTADORES_MAX]) {
  def_ = &def;
  for (int i = 0; i < CONTADORES_MAX; i++) {
    std::fill(std::begin(valores_[i]), std::end(valores_[i]), inicios[i]);
  }
}

ResultadoSuma Jugador::sumar(Contador c, int delta) {
  if (!s_contador_existe(def_, c.indice)) return ResultadoSuma::SinCambio;
  const DefContador &d = def_->contadores[c.indice];
  int casilla = 0;
  if (d.por_rival) {
    if (!s_rival_en_rango(c.rival)) return ResultadoSuma::SinCambio;
    casilla = c.rival;
  }
  if (d.efecto.tipo == TipoEfecto::RestarDe) {
    const int destino = juego_contador(*def_, d.efecto.contador);
    if (s_contador_existe(def_, destino)) {
      return sumar_con_efecto(c.indice, casilla, destino, delta);
    }
  }
  return s_sumar_saturado(valores_[c.indice][casilla], delta, d);
}

EstadoJugador Jugador::estado() const {
  EstadoJugador e;
  for (int i = 0; i < CONTADORES_MAX; i++) {
    std::copy(std::begin(valores_[i]), std::end(valores_[i]), std::begin(e.valores[i]));
  }
  return e;
}

void Jugador::restaurar(const EstadoJugador &e) {
  if (def_ == nullptr) return;
  for (int i = 0; i < def_->n_contadores && i < CONTADORES_MAX; i++) {
    const DefContador &d = def_->contadores[i];
    for (int k = 0; k < JUGADORES_MAX; k++) {
      valores_[i][k] = std::clamp(e.valores[i][k], d.minimo, d.maximo);
    }
  }
}

// El efecto RestarDe (en Magic, el daño de comandante también es pérdida de vidas, CR
// 120.3a y 903.10a): lo que sube este baja el destino, y al revés (bajarlo corrige un
// error y lo devuelve). Se resta lo que de verdad ha cambiado este, ya saturado en sus
// límites.
// Asimetría: si el destino satura en su mínimo, esa parte se pierde; al bajar luego este
// se devuelve todo, así que el destino puede acabar más alto que antes.
ResultadoSuma Jugador::sumar_con_efecto(int indice, int casilla, int destino, int delta) {
  const DefContador &d = def_->contadores[indice];
  const int antes = valores_[indice][casilla];
  const ResultadoSuma r_este = s_sumar_saturado(valores_[indice][casilla], delta, d);
  const int real = valores_[indice][casilla] - antes;
  const ResultadoSuma r_destino =
      s_sumar_saturado(valores_[destino][0], -real, def_->contadores[destino]);

  // Solo el tope de este es Tope: el del destino es una consecuencia.
  if (r_este == ResultadoSuma::Tope) return ResultadoSuma::Tope;
  if (r_este == ResultadoSuma::Letal || r_destino == ResultadoSuma::Letal) {
    return ResultadoSuma::Letal;
  }
  if (r_este == ResultadoSuma::Meta || r_destino == ResultadoSuma::Meta) {
    return ResultadoSuma::Meta;
  }
  return real != 0 ? ResultadoSuma::Cambio : ResultadoSuma::SinCambio;
}

Partida::Partida(const DefinicionJuego &def) : Partida(def, config_de_serie(def)) {}

Partida::Partida(const DefinicionJuego &def, ConfigPartida c)
    : def_(&def), config_(config_normalizada(def, c)) {
  const int p = juego_principal(def);
  principal_ = p < 0 ? 0 : p;
  reiniciar();
}

bool Partida::contador_activo(int indice) const {
  return config_contador_activo(*def_, config_, indice);
}

const Jugador &Partida::jugador(int j) const {
  return jugadores_[std::clamp(j, 0, jugadores() - 1)];
}

bool Partida::contador_valido(int jugador, Contador c) const {
  if (jugador < 0 || jugador >= jugadores()) return false;
  if (!contador_activo(c.indice)) return false;
  if (!def_->contadores[c.indice].por_rival) return true;
  return c.rival >= 0 && c.rival < jugadores() && c.rival != jugador;
}

int Partida::valor(int jugador, Contador c) const {
  if (!contador_valido(jugador, c)) return 0;
  return jugadores_[jugador].valor(c.indice, c.rival);
}

ResultadoSuma Partida::sumar(int jugador, Contador c, int delta) {
  if (!contador_valido(jugador, c)) return ResultadoSuma::SinCambio;
  return jugadores_[jugador].sumar(c, delta);
}

void Partida::inicios(int (&salida)[CONTADORES_MAX]) const {
  for (int i = 0; i < CONTADORES_MAX; i++) {
    salida[i] = config_contador_inicio(*def_, config_, i);
  }
}

void Partida::reiniciar() {
  int ini[CONTADORES_MAX];
  inicios(ini);
  for (Jugador &j : jugadores_) j.reiniciar(*def_, ini);
}

bool Partida::restaurar(int jugador, const EstadoJugador &e) {
  if (jugador < 0 || jugador >= jugadores()) return false;
  // Copia de e con el inicio en lo que esta partida no usa (ver partida.h).
  int ini[CONTADORES_MAX];
  inicios(ini);
  EstadoJugador limpio = e;
  for (int i = 0; i < CONTADORES_MAX; i++) {
    const bool existe = i < def_->n_contadores;
    const bool por_rival = existe && def_->contadores[i].por_rival;
    for (int k = 0; k < JUGADORES_MAX; k++) {
      const bool usada = por_rival ? contador_valido(jugador, Contador{i, k})
                                   : existe && k == 0 && contador_activo(i);
      if (!usada) limpio.valores[i][k] = ini[i];
    }
  }
  jugadores_[jugador].restaurar(limpio);
  return true;
}

int partida_en_pie(const Partida &p) {
  int n = 0;
  for (int j = 0; j < p.jugadores(); j++) {
    if (!p.jugador(j).ha_perdido()) n++;
  }
  return n;
}

ResultadoPartida partida_resultado(const Partida &p) {
  ResultadoPartida r;
  // La meta, antes que nada: ganar acaba al instante, aunque queden varios en pie
  // (ha_ganado() ya deja fuera a los que han perdido).
  int en_meta = 0;
  for (int j = 0; j < p.jugadores(); j++) {
    if (!p.jugador(j).ha_ganado()) continue;
    en_meta++;
    r.ganador = j;
  }
  if (en_meta > 0) {
    r.causa = CausaFin::Meta;
    r.estado = en_meta == 1 ? EstadoPartida::Gana : EstadoPartida::Empate;
    if (en_meta > 1) r.ganador = -1;
    return r;
  }
  switch (p.definicion().acabar) {
    case FinAcabar::UnoEnPie: break;   // la única que hay: lo de abajo
  }
  const int n = partida_en_pie(p);
  // La partida de uno (paso 85.3): "quedar uno en pie" no es ganar; se pierde al caer el único.
  if (p.jugadores() == 1) {
    if (n == 0) r.estado = EstadoPartida::Pierde;
    return r;
  }
  if (n >= 2) return r;
  if (n == 0) {
    r.estado = EstadoPartida::Empate;
    return r;
  }
  r.estado = EstadoPartida::Gana;
  for (int j = 0; j < p.jugadores(); j++) {
    if (!p.jugador(j).ha_perdido()) r.ganador = j;
  }
  return r;
}
