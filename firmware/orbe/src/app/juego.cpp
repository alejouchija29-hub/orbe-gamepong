// juego.cpp — Búsquedas en la definición de un juego, sin Arduino.

#include "juego.h"

#include <string.h>

bool juego_id_valido(const char *id) {
  if (id == nullptr || id[0] == '\0') return false;
  int n = 0;
  for (const char *p = id; *p != '\0'; p++, n++) {
    const char c = *p;
    const bool vale = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    if (!vale || n >= JUEGO_ID_MAX) return false;
  }
  return true;
}

int juego_contador(const DefinicionJuego &def, const char *id) {
  if (id == nullptr) return -1;
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    const char *otro = def.contadores[i].id;
    if (otro != nullptr && strcmp(otro, id) == 0) return i;
  }
  return -1;
}

int juego_principal(const DefinicionJuego &def) {
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    if (def.contadores[i].principal) return i;
  }
  return -1;
}

int juego_preset(const DefinicionJuego &def, const char *id) {
  if (id == nullptr) return -1;
  for (int i = 0; i < def.n_presets && i < PRESETS_MAX; i++) {
    const char *otro = def.presets[i].id;
    if (otro != nullptr && strcmp(otro, id) == 0) return i;
  }
  return -1;
}

int juego_marcador(const DefinicionJuego &def, const char *id) {
  if (id == nullptr) return -1;
  for (int i = 0; i < def.n_marcadores && i < MARCADORES_MAX; i++) {
    const char *otro = def.marcadores[i].id;
    if (otro != nullptr && strcmp(otro, id) == 0) return i;
  }
  return -1;
}

int juego_orden(const DefinicionJuego &def, ElementoJuego (&out)[JUEGO_ORDEN_MAX]) {
  int n = 0;
  if (def.n_orden > 0) {
    for (int k = 0; k < def.n_orden && k < JUEGO_ORDEN_MAX; k++) out[n++] = def.orden[k];
    return n;
  }
  // Sin "order": el de serie, el de hasta el paso 70.
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX && n < JUEGO_ORDEN_MAX; i++) {
    out[n++] = {TipoElemento::Contador, i};
  }
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX && n < JUEGO_ORDEN_MAX; m++) {
    out[n++] = {TipoElemento::Marcador, m};
  }
  return n;
}

const char *juego_texto(const TextoJuego &t) { return t.t != nullptr ? t.t : ""; }
