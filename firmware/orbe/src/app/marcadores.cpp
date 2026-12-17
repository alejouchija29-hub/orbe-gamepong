// marcadores.cpp — Lo que tiene cada marcador en la partida (ver marcadores.h), sin Arduino.

#include "marcadores.h"

static bool s_es(const DefinicionJuego &def, int m, TipoMarcador t) {
  return m >= 0 && m < def.n_marcadores && m < MARCADORES_MAX && def.marcadores[m].tipo == t;
}

static bool s_jugador(int j) { return j >= 0 && j < JUGADORES_MAX; }

void marcadores_reiniciar(const DefinicionJuego &def, EstadoMarcadores &e) {
  for (int m = 0; m < MARCADORES_MAX; m++) {
    const bool sino = m < def.n_marcadores && def.marcadores[m].tipo == TipoMarcador::SiNo;
    e.v[m] = sino ? 0 : MARCADOR_NADIE;   // MARCADOR_NADIE == MARCADOR_SIN_VALOR
  }
}

bool marcadores_validos(const DefinicionJuego &def, const ConfigPartida &c,
                        const EstadoMarcadores &e) {
  for (int m = 0; m < MARCADORES_MAX; m++) {
    const int x = e.v[m];
    if (m >= def.n_marcadores) {
      if (x != MARCADOR_NADIE) return false;
      continue;
    }
    const DefMarcador &d = def.marcadores[m];
    // Paso 70.1: inactivo, vacío (una marca o un estado, -1; un sí/no, 0).
    if (!config_marcador_activo(def, c, m)) {
      if (x != (d.tipo == TipoMarcador::SiNo ? 0 : MARCADOR_NADIE)) return false;
      continue;
    }
    switch (d.tipo) {
      case TipoMarcador::Marca:
        if (x != MARCADOR_NADIE && !s_jugador(x)) return false;
        break;
      case TipoMarcador::Estado:
        if (x != MARCADOR_SIN_VALOR && (x < 0 || x >= d.n_valores)) return false;
        break;
      case TipoMarcador::SiNo:
        if (x < 0 || x >= (1 << JUGADORES_MAX)) return false;
        break;
    }
  }
  return true;
}

bool marcadores_pasar(const DefinicionJuego &def, EstadoMarcadores &e, int m, int j) {
  if (!s_es(def, m, TipoMarcador::Marca) || (j != MARCADOR_NADIE && !s_jugador(j))) return false;
  if (e.v[m] == j) return false;
  e.v[m] = static_cast<int8_t>(j);
  return true;
}

bool marcadores_poner_valor(const DefinicionJuego &def, EstadoMarcadores &e, int m, int v) {
  if (!s_es(def, m, TipoMarcador::Estado)) return false;
  if (v < 0 || v >= def.marcadores[m].n_valores || v >= MARCADOR_VALORES_MAX) return false;
  if (e.v[m] == v) return false;
  e.v[m] = static_cast<int8_t>(v);
  return true;
}

bool marcadores_quitar(const DefinicionJuego &def, EstadoMarcadores &e, int m) {
  if (m < 0 || m >= def.n_marcadores || m >= MARCADORES_MAX) return false;
  const int8_t vacio = def.marcadores[m].tipo == TipoMarcador::SiNo ? 0 : MARCADOR_NADIE;
  if (e.v[m] == vacio) return false;
  e.v[m] = vacio;
  return true;
}

bool marcadores_alternar(const DefinicionJuego &def, EstadoMarcadores &e, int m, int j) {
  if (!s_es(def, m, TipoMarcador::SiNo) || !s_jugador(j)) return false;
  e.v[m] = static_cast<int8_t>(e.v[m] ^ (1 << j));
  return true;
}

int marcadores_suma(const DefinicionJuego &def, const EstadoMarcadores &e, int j, int contador) {
  if (!s_jugador(j) || contador < 0 || contador >= def.n_contadores) return 0;
  int total = 0;
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    const DefMarcador &d = def.marcadores[m];
    if (d.tipo != TipoMarcador::Marca || e.v[m] != j || d.suma.contador == nullptr) continue;
    if (juego_contador(def, d.suma.contador) == contador) total += d.suma.valor;
  }
  return total;
}

uint8_t marcadores_de_jugador(const DefinicionJuego &def, const EstadoMarcadores &e, int j) {
  uint8_t bits = 0;
  if (!s_jugador(j)) return 0;
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    const bool tiene = (def.marcadores[m].tipo == TipoMarcador::Marca && e.v[m] == j) ||
                       (def.marcadores[m].tipo == TipoMarcador::SiNo && (e.v[m] >> j & 1));
    if (tiene) bits = static_cast<uint8_t>(bits | (1u << m));
  }
  return bits;
}

int marcadores_valor(const DefinicionJuego &def, const EstadoMarcadores &e, int m) {
  return s_es(def, m, TipoMarcador::Estado) ? e.v[m] : MARCADOR_SIN_VALOR;
}

int marcadores_dueno(const DefinicionJuego &def, const EstadoMarcadores &e, int m) {
  return s_es(def, m, TipoMarcador::Marca) ? e.v[m] : MARCADOR_NADIE;
}

bool marcadores_tiene(const DefinicionJuego &def, const EstadoMarcadores &e, int m, int j) {
  return s_es(def, m, TipoMarcador::SiNo) && s_jugador(j) && (e.v[m] >> j & 1);
}
