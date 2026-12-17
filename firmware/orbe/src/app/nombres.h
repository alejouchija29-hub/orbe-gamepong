// nombres.h — Los nombres de los jugadores (paso 62): cómo es un nombre que vale, recortarlo,
// la lista de "los de siempre" y los bytes de la clave "nombres" de la NVS. Son de la placa,
// no del juego: cambiar de juego no los borra.
// Un nombre: hasta NOMBRE_LETRAS_MAX (7) caracteres de "A-Z 0-9 espacio" (sin Ñ ni tildes),
// sin espacio al principio ni al final, en un char[NOMBRE_TAM] relleno con '\0' detrás. El
// vacío ("") es "sin nombre": entonces se ve "Jn". Que quepa en NOMBRE_ANCHO_MAX px de la
// Montserrat 14 no se puede mirar aquí (no hay fuentes): lo asegura la recreativa
// (ui/escribir_nombre), y quien lo pinta lo vuelve a medir (ui/nombre_jugador).
// Lo que usa config_normalizada_comun (app/config_partida) va EN LÍNEA aquí: el oráculo de
// la web compila config_partida.cpp con una lista fija de fuentes y no debe necesitar
// nombres.cpp. No depende de Arduino ni de ESP-IDF: se prueba en el PC (pruebas/).

#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int NOMBRE_LETRAS_MAX = 7;                 // las casillas de la recreativa
constexpr int NOMBRE_TAM = NOMBRE_LETRAS_MAX + 1;    // con su '\0'
constexpr int NOMBRES_RECIENTES = 8;                 // "los de siempre" (decisión D4)
// El tope de ancho en la Montserrat 14 (px): el de la etiqueta de la mesa, ETIQUETA_MESA_MAX
// de pruebas/prueba_juegos_publicados.cpp (lo comprueba esa prueba con un static_assert).
constexpr int NOMBRE_ANCHO_MAX = 106;
// Cuántos jugadores guarda la clave: los de JUGADORES_MAX (app/config_partida.h, que incluye
// este fichero; nombres.cpp lo comprueba con un static_assert).
constexpr int NOMBRES_JUGADORES = 4;

// true si c puede ir en un nombre: A-Z, 0-9 o espacio.
inline bool nombre_caracter_valido(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ';
}

// true si n es un nombre que vale: acaba en '\0' dentro de NOMBRE_TAM, solo con caracteres
// válidos, sin espacio al principio ni al final, y relleno con '\0' detrás. "" vale (sin
// nombre).
inline bool nombre_valido(const char (&n)[NOMBRE_TAM]) {
  int largo = 0;
  while (largo < NOMBRE_TAM && n[largo] != '\0') {
    if (!nombre_caracter_valido(n[largo])) return false;
    largo++;
  }
  if (largo > NOMBRE_LETRAS_MAX) return false;
  for (int i = largo; i < NOMBRE_TAM; i++) {
    if (n[i] != '\0') return false;
  }
  if (largo > 0 && (n[0] == ' ' || n[largo - 1] == ' ')) return false;
  return true;
}

inline bool nombre_vacio(const char (&n)[NOMBRE_TAM]) { return n[0] == '\0'; }

// true si a y b son el mismo nombre (byte a byte hasta el '\0'; dos vacíos también).
inline bool nombre_igual(const char *a, const char *b) {
  int i = 0;
  while (a[i] != '\0' && a[i] == b[i]) i++;
  return a[i] == b[i];
}

inline void nombre_vaciar(char (&n)[NOMBRE_TAM]) {
  for (int i = 0; i < NOMBRE_TAM; i++) n[i] = '\0';
}

// Copia el nombre s en n (sin comprobar nada: s ya vale), con el relleno a '\0'.
inline void nombre_copiar(char (&n)[NOMBRE_TAM], const char *s) {
  int i = 0;
  for (; s != nullptr && s[i] != '\0' && i < NOMBRE_LETRAS_MAX; i++) n[i] = s[i];
  for (; i < NOMBRE_TAM; i++) n[i] = '\0';
}

// Los nombres de los jugadores de una config, limpios (lo usa config_normalizada_comun): uno
// que no vale pasa a "" y, entre los activos (los activos primeros), uno igual al de un
// jugador anterior también (dos que juegan nunca se llaman igual, decisión D7).
inline void nombres_normalizar(char (&nombres)[NOMBRES_JUGADORES][NOMBRE_TAM], int activos) {
  for (int j = 0; j < NOMBRES_JUGADORES; j++) {
    if (!nombre_valido(nombres[j])) nombre_vaciar(nombres[j]);
  }
  for (int j = 1; j < activos && j < NOMBRES_JUGADORES; j++) {
    if (nombre_vacio(nombres[j])) continue;
    for (int k = 0; k < j; k++) {
      if (nombre_igual(nombres[k], nombres[j])) {
        nombre_vaciar(nombres[j]);
        break;
      }
    }
  }
}

// --- Lo que no hace falta en línea (nombres.cpp) ---

// Deja en salida lo escrito en las casillas (texto, con espacios donde no hay letra): sin
// los espacios del principio ni del final y, como mucho, NOMBRE_LETRAS_MAX caracteres. Con
// un carácter que no vale, o con texto nulo, "".
void nombre_recortar(const char *texto, char (&salida)[NOMBRE_TAM]);

// Los de siempre: el más reciente primero, sin repetidos y sin huecos (los vacíos, al final).
struct NombresRecientes {
  char n[NOMBRES_RECIENTES][NOMBRE_TAM] = {};

  bool operator==(const NombresRecientes &) const = default;
};

// Cuántos hay (los no vacíos del principio).
int nombres_recientes_cuantos(const NombresRecientes &r);

// Apunta nombre como el más reciente: si ya estaba, sube al principio; si no, entra el
// primero y el último sale si ya había NOMBRES_RECIENTES. Un nombre vacío o que no vale, nada.
// Devuelve true si la lista ha cambiado.
bool nombres_recordar(NombresRecientes &r, const char *nombre);

// La clave "nombres" (ALMACEN_CLAVE_NOMBRES, hw/almacen.h), versión 1, NOMBRES_GUARDADO_TAM
// bytes fijos:
//   off  bytes   campo
//   0    1       versión     NOMBRES_VERSION (1)
//   1    4 × 8   config      los de NUEVA PARTIDA (J1..J4), cada uno de NOMBRE_TAM bytes
//   33   4 × 8   partida     los de la partida en curso (J1..J4)
//   65   8 × 8   recientes   los de siempre, el más reciente primero
// Cada nombre: hasta 7 caracteres válidos, sin espacio al principio ni al final, y el resto a
// '\0' (el byte 7, siempre). No cambia GUARDADO_VERSION: va en su propia clave.
constexpr uint8_t NOMBRES_VERSION = 1;
constexpr size_t NOMBRES_GUARDADO_TAM =
    1 + (2 * NOMBRES_JUGADORES + NOMBRES_RECIENTES) * NOMBRE_TAM;   // 129

struct NombresGuardados {
  char config[NOMBRES_JUGADORES][NOMBRE_TAM] = {};
  char partida[NOMBRES_JUGADORES][NOMBRE_TAM] = {};
  NombresRecientes recientes;

  bool operator==(const NombresGuardados &) const = default;
};

// Escribe g en bytes. Lo que no vale (un nombre inválido, un repetido o un hueco en los de
// siempre) se escribe limpio: lo escrito siempre se puede leer.
void nombres_codificar(const NombresGuardados &g, uint8_t (&bytes)[NOMBRES_GUARDADO_TAM]);

// Lee g de bytes (tam bytes). false, sin tocar salida, si bytes es nulo, si tam no es
// NOMBRES_GUARDADO_TAM, si la versión no es NOMBRES_VERSION, si un nombre no vale (un carácter
// fuera de "A-Z 0-9 espacio", espacios en las puntas, más de 7 o relleno que no es '\0') o si
// los de siempre tienen repetidos o huecos.
bool nombres_decodificar(const uint8_t *bytes, size_t tam, NombresGuardados &salida);
