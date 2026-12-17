// almacen.cpp — Bytes en NVS con Preferences (por debajo, nvs_get_blob/nvs_set_blob de
// ESP-IDF). Ver Preferences.cpp en el core esp32 de Arduino.

#include "almacen.h"

#include <Arduino.h>
#include <Preferences.h>
#include <string.h>   // memcmp()

// Hasta cuántos bytes se comparan antes de escribir. Lo nuestro mide 10 (configuración),
// 5 (ajustes) y 38 bytes (partida) (app/guardado); si un día algo midiera más, se
// escribiría sin comparar.
#define ALMACEN_COMPARAR_MAX 64

static Preferences s_prefs;
static bool s_abierto = false;
static bool s_escribio = false;

bool almacen_iniciar() {
  if (s_abierto) return true;
  // false = lectura y escritura. Si el espacio no existe, NVS lo crea.
  s_abierto = s_prefs.begin(ALMACEN_ESPACIO, false);
  return s_abierto;
}

// true si clave existe y es de bytes (blob). Se mira antes de leer porque
// getBytesLength() saca un error por el log ("nvs_get_blob len fail") cuando la clave
// no existe, y la primera vez que arranca la placa es lo normal. getType() es lo que usa
// isKey() por dentro, pero además dice el tipo: si la clave fuese de otro tipo,
// getBytesLength() también sacaría el error.
static bool s_es_bytes(const char *clave) {
  return s_prefs.getType(clave) == PT_BLOB;
}

bool almacen_leer(const char *clave, uint8_t *datos, size_t tam) {
  if (!s_abierto || clave == nullptr || datos == nullptr || tam == 0) return false;
  if (!s_es_bytes(clave)) return false;
  // Con otro tamaño no se lee: getBytes() solo copia si cabe, y unos datos más cortos
  // dejarían el resto de datos con lo que tuviera.
  if (s_prefs.getBytesLength(clave) != tam) return false;
  // getBytes() devuelve los bytes copiados (0 si falla).
  return s_prefs.getBytes(clave, datos, tam) == tam;
}

bool almacen_escribir(const char *clave, const uint8_t *datos, size_t tam) {
  s_escribio = false;
  if (!s_abierto || clave == nullptr || datos == nullptr || tam == 0) return false;

  // Si ya está igual, no se escribe: cada escritura gasta flash. Comparando aquí no
  // dependemos de lo que haga NVS por dentro, y así también lo podemos contar.
  if (tam <= ALMACEN_COMPARAR_MAX) {
    uint8_t actual[ALMACEN_COMPARAR_MAX];
    if (almacen_leer(clave, actual, tam) && memcmp(actual, datos, tam) == 0) return true;
  }

  // putBytes() escribe y hace commit; devuelve los bytes escritos (0 si falla).
  if (s_prefs.putBytes(clave, datos, tam) != tam) return false;
  s_escribio = true;
  return true;
}

bool almacen_borrar(const char *clave) {
  s_escribio = false;
  if (!s_abierto || clave == nullptr) return false;
  // getType() da PT_INVALID si no existe (sin sacar errores por el log, ver s_es_bytes).
  if (s_prefs.getType(clave) == PT_INVALID) return true;
  // remove() borra la entrada y hace commit; devuelve false si NVS falla.
  if (!s_prefs.remove(clave)) return false;
  s_escribio = true;
  return true;
}

bool almacen_escribio() {
  return s_escribio;
}
