// registro_partidas.cpp — Los ficheros de partidas: nombres, números y cuáles borrar.

#include "registro_partidas.h"

#include <stdio.h>
#include <string.h>

static void s_poner32(uint8_t *b, uint32_t v) {
  for (int i = 0; i < 4; i++) b[i] = static_cast<uint8_t>(v >> (8 * i));
}
static uint32_t s_leer32(const uint8_t *b) {
  uint32_t v = 0;
  for (int i = 0; i < 4; i++) v |= static_cast<uint32_t>(b[i]) << (8 * i);
  return v;
}

void registro_codificar(const EstadoRegistro &e, uint8_t (&b)[REGISTRO_TAM]) {
  b[0] = REGISTRO_VERSION;
  s_poner32(b + 1, e.uid);
  s_poner32(b + 5, e.ultimo);
  s_poner32(b + 9, e.activa);
}

bool registro_decodificar(const uint8_t *b, size_t n, EstadoRegistro &e) {
  if (b == nullptr || n != REGISTRO_TAM || b[0] != REGISTRO_VERSION) return false;
  EstadoRegistro r;
  r.uid = s_leer32(b + 1);
  r.ultimo = s_leer32(b + 5);
  r.activa = s_leer32(b + 9);
  if (r.ultimo > REGISTRO_NUMERO_MAX || r.activa > REGISTRO_NUMERO_MAX) return false;
  e = r;
  return true;
}

bool registro_nombre(uint32_t n, char *buf, size_t tam) {
  if (buf == nullptr || tam == 0) return false;
  buf[0] = '\0';
  if (n == 0 || n > REGISTRO_NUMERO_MAX) return false;
  const int k = snprintf(buf, tam, "%08lu.jsonl", static_cast<unsigned long>(n));
  if (k < 0 || static_cast<size_t>(k) >= tam) {
    buf[0] = '\0';
    return false;
  }
  return true;
}

bool registro_ruta(const char *carpeta, uint32_t n, bool temporal, char *buf, size_t tam) {
  char nombre[REGISTRO_NOMBRE_TAM];
  if (buf == nullptr || tam == 0) return false;
  buf[0] = '\0';
  if (carpeta == nullptr || !registro_nombre(n, nombre, sizeof nombre)) return false;
  const int k = snprintf(buf, tam, "%s/%s%s", carpeta, nombre, temporal ? ".tmp" : "");
  if (k < 0 || static_cast<size_t>(k) >= tam) {
    buf[0] = '\0';
    return false;
  }
  return true;
}

bool registro_numero(const char *nombre, uint32_t &n) {
  if (nombre == nullptr || strlen(nombre) != 14 || strcmp(nombre + 8, ".jsonl") != 0) {
    return false;
  }
  uint32_t v = 0;
  for (int i = 0; i < 8; i++) {
    if (nombre[i] < '0' || nombre[i] > '9') return false;
    v = v * 10 + static_cast<uint32_t>(nombre[i] - '0');
  }
  if (v == 0) return false;
  n = v;
  return true;
}

bool registro_es_temporal(const char *nombre) {
  if (nombre == nullptr) return false;
  const size_t n = strlen(nombre);
  return n > 4 && strcmp(nombre + n - 4, ".tmp") == 0;
}

uint32_t registro_siguiente(const EstadoRegistro &e, const uint32_t *ns, int n) {
  uint32_t mayor = e.ultimo;
  for (int i = 0; i < n; i++) {
    if (ns[i] > mayor) mayor = ns[i];
  }
  return mayor >= REGISTRO_NUMERO_MAX ? 0 : mayor + 1;
}

uint32_t registro_mas_viejo(const uint32_t *ns, int n, uint32_t activa) {
  uint32_t v = 0;
  for (int i = 0; i < n; i++) {
    if (ns[i] == activa || ns[i] == 0) continue;
    if (v == 0 || ns[i] < v) v = ns[i];
  }
  return v;
}

int registro_a_borrar(const uint32_t *ns, int n, uint32_t activa, int max, bool nueva,
                      uint32_t *borrar) {
  int quedan = n + (nueva ? 1 : 0);
  int k = 0;
  // Los candidatos, del más viejo al más nuevo (de uno en uno: son 20 como mucho).
  uint32_t ultimo = 0;
  while (quedan > max && k < n) {
    uint32_t v = 0;
    for (int i = 0; i < n; i++) {
      if (ns[i] == activa || ns[i] <= ultimo) continue;
      if (v == 0 || ns[i] < v) v = ns[i];
    }
    if (v == 0) break;
    borrar[k++] = v;
    ultimo = v;
    quedan--;
  }
  return k;
}
