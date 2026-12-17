// prueba_impresora_recordada.cpp — La impresora recordada (app/impresora_recordada, Scrolls fases 4
// y 5): la clave "impresora" byte a byte, ida y vuelta, lo que no se lee (tamaño, versión,
// dirección, tipo, nombre), recordar una encontrada (el nombre recortado) y elegir la de mejor
// señal entre varias.

#include <stdint.h>
#include <string.h>

#include "comprobar.h"
#include "app/impresora_recordada.h"

static_assert(IMPRESORA_RECORDADA_TAM == 25, "la clave \"impresora\" mide 25 bytes (versión 1)");

static const uint8_t MAC_AUTOR[6] = {0x7A, 0x19, 0x3F, 0x10, 0x25, 0xCC};

static void prueba_bytes() {
  ImpresoraRecordada r;
  COMPROBAR(impresora_recordada_desde(MAC_AUTOR, 0, "X6h-197A", r));
  COMPROBAR(impresora_recordada_valida(r) && igual(r.nombre, "X6h-197A") && r.tipo == 0);
  uint8_t b[IMPRESORA_RECORDADA_TAM];
  memset(b, 0xAA, sizeof b);
  COMPROBAR(impresora_recordada_codificar(r, b));
  // Byte a byte: versión, dirección, tipo y el nombre con su relleno a '\0'.
  const uint8_t esperado[IMPRESORA_RECORDADA_TAM] = {
      1, 0x7A, 0x19, 0x3F, 0x10, 0x25, 0xCC, 0, 'X', '6', 'h', '-', '1', '9', '7', 'A',
      0, 0, 0, 0, 0, 0, 0, 0, 0};
  COMPROBAR(memcmp(b, esperado, sizeof b) == 0);
  ImpresoraRecordada l;
  COMPROBAR(impresora_recordada_decodificar(b, sizeof b, l) && l == r);

  // Lo que no se lee, sin tocar la salida.
  ImpresoraRecordada x;
  x.tipo = 1;
  COMPROBAR(!impresora_recordada_decodificar(nullptr, sizeof b, x));
  COMPROBAR(!impresora_recordada_decodificar(b, sizeof b - 1, x));   // otro tamaño
  uint8_t m[IMPRESORA_RECORDADA_TAM];
  memcpy(m, b, sizeof m);
  m[0] = 2;   // otra versión
  COMPROBAR(!impresora_recordada_decodificar(m, sizeof m, x));
  memcpy(m, b, sizeof m);
  memset(m + 1, 0, 6);   // dirección toda ceros
  COMPROBAR(!impresora_recordada_decodificar(m, sizeof m, x));
  memset(m + 1, 0xFF, 6);   // toda FF
  COMPROBAR(!impresora_recordada_decodificar(m, sizeof m, x));
  memcpy(m, b, sizeof m);
  m[7] = 2;   // tipo
  COMPROBAR(!impresora_recordada_decodificar(m, sizeof m, x));
  memcpy(m, b, sizeof m);
  m[10] = 0x07;   // un carácter que no se imprime
  COMPROBAR(!impresora_recordada_decodificar(m, sizeof m, x));
  memcpy(m, b, sizeof m);
  m[20] = 'Z';   // relleno que no es '\0'
  COMPROBAR(!impresora_recordada_decodificar(m, sizeof m, x));
  memcpy(m, b, sizeof m);
  memset(m + 8, 'W', IMPRESORA_NOMBRE_TAM);   // sin '\0' al final
  COMPROBAR(!impresora_recordada_decodificar(m, sizeof m, x));
  COMPROBAR(x.tipo == 1 && x.nombre[0] == '\0');   // sin tocar

  // El nombre más largo: 16 bytes y el '\0'.
  memcpy(m, b, sizeof m);
  memset(m + 8, 'W', IMPRESORA_NOMBRE_MAX);
  m[IMPRESORA_RECORDADA_TAM - 1] = 0;
  COMPROBAR(impresora_recordada_decodificar(m, sizeof m, x) && strlen(x.nombre) == 16);

  // Lo que no vale no se escribe.
  ImpresoraRecordada mala;
  uint8_t c[IMPRESORA_RECORDADA_TAM] = {};
  COMPROBAR(!impresora_recordada_valida(mala) && !impresora_recordada_codificar(mala, c));
  COMPROBAR(c[0] == 0);
}

static void prueba_desde() {
  ImpresoraRecordada r;
  // Sin nombre (valió el servicio): vacío.
  COMPROBAR(impresora_recordada_desde(MAC_AUTOR, 1, nullptr, r) && r.nombre[0] == '\0' &&
            r.tipo == 1 && impresora_recordada_valida(r));
  COMPROBAR(impresora_recordada_desde(MAC_AUTOR, 0, "", r) && r.nombre[0] == '\0');
  // Largo: los 16 primeros.
  COMPROBAR(impresora_recordada_desde(MAC_AUTOR, 0, "GB01-ABCDEFGHIJKLMNOP", r));
  COMPROBAR(igual(r.nombre, "GB01-ABCDEFGHIJK") && impresora_recordada_valida(r));
  // Corta en el primer byte que no se imprime (una tilde en UTF-8, por ejemplo).
  COMPROBAR(impresora_recordada_desde(MAC_AUTOR, 0, "MX\xC3\xA9", r) && igual(r.nombre, "MX"));
  // Dirección o tipo que no valen: false y r sin tocar.
  const uint8_t ceros[6] = {};
  COMPROBAR(!impresora_recordada_desde(ceros, 0, "X6", r) && igual(r.nombre, "MX"));
  COMPROBAR(!impresora_recordada_desde(MAC_AUTOR, 3, "X6", r) && igual(r.nombre, "MX"));
  COMPROBAR(!impresora_recordada_desde(nullptr, 0, "X6", r));
  // Sustituir: la nueva pisa la anterior entera (no quedan restos del nombre largo).
  COMPROBAR(impresora_recordada_desde(MAC_AUTOR, 0, "GB01-ABCDEFGHIJK", r));
  const uint8_t otra[6] = {1, 2, 3, 4, 5, 6};
  COMPROBAR(impresora_recordada_desde(otra, 0, "X6", r) && igual(r.nombre, "X6"));
  COMPROBAR(impresora_recordada_valida(r) && r.mac[5] == 6);
}

static void prueba_elegir() {
  COMPROBAR(impresora_elegir(nullptr, 3) == -1);
  CandidataImpresora c[4];
  COMPROBAR(impresora_elegir(c, 0) == -1);
  COMPROBAR(impresora_elegir(c, 4) == -1);   // todas con la dirección a ceros
  for (int i = 0; i < 4; i++) c[i].mac[0] = (uint8_t)(i + 1);
  c[0].rssi = -80;
  c[1].rssi = -55;
  c[2].rssi = -55;   // empata: gana la primera vista
  c[3].rssi = -70;
  COMPROBAR(impresora_elegir(c, 4) == 1);
  c[1].tipo = 5;   // ya no vale: la siguiente con esa señal
  COMPROBAR(impresora_elegir(c, 4) == 2);
  COMPROBAR(impresora_elegir(c, 1) == 0);   // una sola
  c[3].rssi = -10;
  COMPROBAR(impresora_elegir(c, 4) == 3);
}

int main() {
  prueba_bytes();
  prueba_desde();
  prueba_elegir();
  return comprobar_resumen("prueba_impresora_recordada");
}
