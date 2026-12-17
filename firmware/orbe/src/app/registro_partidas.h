// registro_partidas.h — Qué ficheros de partidas hay en la placa y cuál toca (paso 60), sin
// Arduino: los nombres ("00000031.jsonl" en /partidas: el número de la partida con 8 cifras),
// qué número lleva la siguiente, cuáles se borran para quedarse en HISTORIAL_PARTIDAS_MAX (la
// más vieja primero; nunca la activa) y lo que se guarda en la NVS (ALMACEN_CLAVE_HISTORIAL,
// hw/almacen): la placa (uid, al azar la primera vez), el último número dado y la activa.
// Escribir, leer y borrar los ficheros es cosa de hw/almacen_juegos; los bytes de cada uno, de
// app/historial.
// No depende de Arduino: se prueba en el PC (pruebas/prueba_registro_partidas.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

// Bytes de un nombre con su '\0' ("00000031.jsonl" son 14) y de la ruta entera
// ("/partidas/00000031.jsonl", 24; y su ".tmp", 28).
constexpr size_t REGISTRO_NOMBRE_TAM = 16;
constexpr size_t REGISTRO_RUTA_TAM = 40;
// El número más alto (8 cifras).
constexpr uint32_t REGISTRO_NUMERO_MAX = 99999999u;
// Lo que se deja libre en LittleFS como poco al escribir un historial: dos ficheros de los más
// grandes (HISTORIAL_FICHERO_MAX, ~97 KB): si no lo hay, se borra la más vieja. Los juegos van
// primero: con 8 de 8 KB caben de sobra en los 3,375 MB.
constexpr size_t REGISTRO_ESPACIO_MIN = 2u * 99168u;

// Lo de la NVS: 13 bytes (versión 1, uid, último, activa; little endian).
constexpr int REGISTRO_VERSION = 1;
constexpr size_t REGISTRO_TAM = 13;
struct EstadoRegistro {
  uint32_t uid = 0;       // 0: aún sin placa (se sortea al crear el primero)
  uint32_t ultimo = 0;    // el último número dado (0: ninguno)
  uint32_t activa = 0;    // el fichero de la partida en curso (0: ninguno)
  bool operator==(const EstadoRegistro &) const = default;
};
void registro_codificar(const EstadoRegistro &e, uint8_t (&b)[REGISTRO_TAM]);
// false (y e sin tocar) si no es de esta versión.
bool registro_decodificar(const uint8_t *b, size_t n, EstadoRegistro &e);

// "00000031.jsonl"; false si n es 0 o pasa de REGISTRO_NUMERO_MAX (buf queda vacío).
bool registro_nombre(uint32_t n, char *buf, size_t tam);
// La ruta en la carpeta ("/partidas/00000031.jsonl") y su temporal (con ".tmp" detrás).
bool registro_ruta(const char *carpeta, uint32_t n, bool temporal, char *buf, size_t tam);
// El número de un nombre así (8 cifras y ".jsonl", nada más); false si no es de una partida.
bool registro_numero(const char *nombre, uint32_t &n);
// true si es un temporal que ha quedado de un corte ("….jsonl.tmp").
bool registro_es_temporal(const char *nombre);

// El número de la siguiente: uno más que el mayor de e.ultimo y los de ns (n de ellos); 0 si
// ya no quedan (pasaría de REGISTRO_NUMERO_MAX).
uint32_t registro_siguiente(const EstadoRegistro &e, const uint32_t *ns, int n);

// Cuáles borrar para que, con uno más que se va a crear (nueva), queden como mucho max: los más
// viejos (los de número más bajo), nunca activa. Los deja en borrar (como mucho n) y devuelve
// cuántos.
int registro_a_borrar(const uint32_t *ns, int n, uint32_t activa, int max, bool nueva,
                      uint32_t *borrar);

// El más viejo que se puede borrar (no activa), o 0 si no hay.
uint32_t registro_mas_viejo(const uint32_t *ns, int n, uint32_t activa);
