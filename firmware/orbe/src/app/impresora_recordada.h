// impresora_recordada.h — La impresora que recuerda la placa (Scrolls, fases 4 y 5): su dirección,
// su tipo de dirección y su nombre, en su propia clave de la NVS ("impresora",
// ALMACEN_CLAVE_IMPRESORA de hw/almacen.h; no toca los bytes de config, partida ni ajustes). Con
// ella, imprimir conecta sin buscar (app/trabajo_impresion). No hay «olvidar»: buscar otra en
// DISPOSITIVO › IMPRESORA la sustituye; y si la búsqueda ve varias, se queda la de mejor señal
// (impresora_elegir()).
// No depende de Arduino ni de NimBLE: se prueba en el PC (pruebas/prueba_impresora_recordada.cpp).
//
// La clave, versión 1, IMPRESORA_RECORDADA_TAM bytes fijos:
//   off  bytes  campo
//   0    1      versión   IMPRESORA_RECORDADA_VERSION (1)
//   1    6      mac       la dirección, en el orden en que la da NimBLE (como EncontradaBle)
//   7    1      tipo      el tipo de dirección (0 pública, 1 aleatoria; el de NimBLE)
//   8    17     nombre    el anunciado, hasta 16 bytes ASCII imprimibles (0x20–0x7E) y el resto
//                         a '\0' (el byte 24, siempre); vacío si no anunciaba nombre

#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr uint8_t IMPRESORA_RECORDADA_VERSION = 1;
constexpr int IMPRESORA_NOMBRE_MAX = 16;                         // bytes, sin el '\0'
constexpr size_t IMPRESORA_NOMBRE_TAM = IMPRESORA_NOMBRE_MAX + 1;
constexpr size_t IMPRESORA_RECORDADA_TAM = 1 + 6 + 1 + IMPRESORA_NOMBRE_TAM;   // 25

struct ImpresoraRecordada {
  uint8_t mac[6] = {};
  uint8_t tipo = 0;
  char nombre[IMPRESORA_NOMBRE_TAM] = {};

  bool operator==(const ImpresoraRecordada &) const = default;
};

// Si vale: la dirección no es toda ceros ni toda FF, el tipo es 0 o 1 y el nombre es ASCII
// imprimible, de como mucho IMPRESORA_NOMBRE_MAX y con el resto a '\0'.
bool impresora_recordada_valida(const ImpresoraRecordada &r);

// La que se recuerda de una encontrada: copia la dirección y el tipo, y del nombre anunciado
// (puede ser nulo) los primeros bytes imprimibles, hasta IMPRESORA_NOMBRE_MAX (corta en el primero
// que no lo es: el nombre de una impresora es ASCII). false si la dirección o el tipo no valen.
bool impresora_recordada_desde(const uint8_t mac[6], uint8_t tipo, const char *nombre,
                               ImpresoraRecordada &r);

// Escribe r en bytes. Solo lo que vale (si no, false y bytes sin tocar).
bool impresora_recordada_codificar(const ImpresoraRecordada &r,
                                   uint8_t (&bytes)[IMPRESORA_RECORDADA_TAM]);

// Lee r de bytes (tam bytes). false, sin tocar r, si bytes es nulo, tam no es
// IMPRESORA_RECORDADA_TAM, la versión no es IMPRESORA_RECORDADA_VERSION o lo leído no vale.
bool impresora_recordada_decodificar(const uint8_t *bytes, size_t tam, ImpresoraRecordada &r);

// Una impresora vista al buscar (la parte de EncontradaBle de hw/ble_central que hace falta para
// elegir).
struct CandidataImpresora {
  uint8_t mac[6] = {};
  uint8_t tipo = 0;
  int rssi = 0;        // dBm: más alto (menos negativo), mejor señal
};

// De las n vistas, la de mejor señal (el rssi más alto; a igualdad, la primera vista). Se saltan las
// de dirección o tipo que no valen. -1 si no queda ninguna.
int impresora_elegir(const CandidataImpresora *c, int n);
