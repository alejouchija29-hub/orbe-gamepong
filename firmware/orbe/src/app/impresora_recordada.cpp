// impresora_recordada.cpp — Ver impresora_recordada.h.

#include "impresora_recordada.h"

#include <string.h>

static bool mac_valida(const uint8_t mac[6]) {
  bool ceros = true, unos = true;
  for (int i = 0; i < 6; i++) {
    if (mac[i] != 0x00) ceros = false;
    if (mac[i] != 0xFF) unos = false;
  }
  return !ceros && !unos;
}

static bool tipo_valido(uint8_t tipo) { return tipo <= 1; }

static bool imprimible(char c) {
  return (unsigned char)c >= 0x20 && (unsigned char)c <= 0x7E;
}

bool impresora_recordada_valida(const ImpresoraRecordada &r) {
  if (!mac_valida(r.mac) || !tipo_valido(r.tipo)) return false;
  size_t i = 0;
  while (i < IMPRESORA_NOMBRE_TAM && r.nombre[i] != '\0') {
    if (!imprimible(r.nombre[i])) return false;
    i++;
  }
  if (i > (size_t)IMPRESORA_NOMBRE_MAX) return false;   // sin '\0' en los 17
  for (; i < IMPRESORA_NOMBRE_TAM; i++) {
    if (r.nombre[i] != '\0') return false;   // el relleno, a '\0'
  }
  return true;
}

bool impresora_recordada_desde(const uint8_t mac[6], uint8_t tipo, const char *nombre,
                               ImpresoraRecordada &r) {
  if (mac == nullptr || !mac_valida(mac) || !tipo_valido(tipo)) return false;
  ImpresoraRecordada n;
  memcpy(n.mac, mac, 6);
  n.tipo = tipo;
  if (nombre != nullptr) {
    for (int i = 0; i < IMPRESORA_NOMBRE_MAX && imprimible(nombre[i]); i++) n.nombre[i] = nombre[i];
  }
  r = n;
  return true;
}

bool impresora_recordada_codificar(const ImpresoraRecordada &r,
                                   uint8_t (&bytes)[IMPRESORA_RECORDADA_TAM]) {
  if (!impresora_recordada_valida(r)) return false;
  bytes[0] = IMPRESORA_RECORDADA_VERSION;
  memcpy(bytes + 1, r.mac, 6);
  bytes[7] = r.tipo;
  memcpy(bytes + 8, r.nombre, IMPRESORA_NOMBRE_TAM);
  return true;
}

bool impresora_recordada_decodificar(const uint8_t *bytes, size_t tam, ImpresoraRecordada &r) {
  if (bytes == nullptr || tam != IMPRESORA_RECORDADA_TAM) return false;
  if (bytes[0] != IMPRESORA_RECORDADA_VERSION) return false;
  ImpresoraRecordada n;
  memcpy(n.mac, bytes + 1, 6);
  n.tipo = bytes[7];
  memcpy(n.nombre, bytes + 8, IMPRESORA_NOMBRE_TAM);
  if (!impresora_recordada_valida(n)) return false;
  r = n;
  return true;
}

int impresora_elegir(const CandidataImpresora *c, int n) {
  int mejor = -1;
  if (c == nullptr) return mejor;
  for (int i = 0; i < n; i++) {
    if (!mac_valida(c[i].mac) || !tipo_valido(c[i].tipo)) continue;
    if (mejor < 0 || c[i].rssi > c[mejor].rssi) mejor = i;
  }
  return mejor;
}
