// nombres.cpp — Recortar un nombre, los de siempre y la clave "nombres", sin Arduino.

#include "nombres.h"

#include "config_partida.h"

static_assert(NOMBRES_JUGADORES == JUGADORES_MAX,
              "la clave \"nombres\" guarda un nombre por cada jugador de JUGADORES_MAX");
static_assert(NOMBRES_GUARDADO_TAM == 129, "el formato v1 de \"nombres\" mide 129 bytes");

void nombre_recortar(const char *texto, char (&salida)[NOMBRE_TAM]) {
  nombre_vaciar(salida);
  if (texto == nullptr) return;
  int inicio = 0;
  while (texto[inicio] == ' ') inicio++;
  int fin = inicio;   // detrás del último que no es espacio
  for (int i = inicio; texto[i] != '\0'; i++) {
    if (!nombre_caracter_valido(texto[i])) return;
    if (texto[i] != ' ') fin = i + 1;
  }
  if (fin - inicio > NOMBRE_LETRAS_MAX) fin = inicio + NOMBRE_LETRAS_MAX;
  // Cortado a 7, puede acabar en espacio: se le quitan.
  while (fin > inicio && texto[fin - 1] == ' ') fin--;
  for (int i = inicio; i < fin; i++) salida[i - inicio] = texto[i];
}

int nombres_recientes_cuantos(const NombresRecientes &r) {
  int n = 0;
  while (n < NOMBRES_RECIENTES && !nombre_vacio(r.n[n])) n++;
  return n;
}

bool nombres_recordar(NombresRecientes &r, const char *nombre) {
  if (nombre == nullptr || nombre[0] == '\0') return false;
  char limpio[NOMBRE_TAM];
  nombre_copiar(limpio, nombre);
  if (!nombre_igual(limpio, nombre) || !nombre_valido(limpio)) return false;
  const NombresRecientes antes = r;
  // Donde estaba (o el último, si no estaba): de ahí para arriba, todos bajan uno.
  int desde = NOMBRES_RECIENTES - 1;
  for (int i = 0; i < NOMBRES_RECIENTES; i++) {
    if (nombre_igual(r.n[i], limpio)) {
      desde = i;
      break;
    }
  }
  for (int i = desde; i > 0; i--) nombre_copiar(r.n[i], r.n[i - 1]);
  nombre_copiar(r.n[0], limpio);
  return !(r == antes);
}

// Los de siempre, limpios: sin inválidos, sin repetidos y sin huecos (en su orden).
static NombresRecientes s_recientes_limpios(const NombresRecientes &r) {
  NombresRecientes limpio;
  int n = 0;
  for (int i = 0; i < NOMBRES_RECIENTES; i++) {
    if (!nombre_valido(r.n[i]) || nombre_vacio(r.n[i])) continue;
    bool repetido = false;
    for (int k = 0; k < n && !repetido; k++) repetido = nombre_igual(limpio.n[k], r.n[i]);
    if (!repetido) nombre_copiar(limpio.n[n++], r.n[i]);
  }
  return limpio;
}

static void s_escribir(const char (&n)[NOMBRE_TAM], uint8_t *&p) {
  char limpio[NOMBRE_TAM];
  for (int i = 0; i < NOMBRE_TAM; i++) limpio[i] = n[i];
  if (!nombre_valido(limpio)) nombre_vaciar(limpio);
  for (int i = 0; i < NOMBRE_TAM; i++) *p++ = static_cast<uint8_t>(limpio[i]);
}

void nombres_codificar(const NombresGuardados &g, uint8_t (&bytes)[NOMBRES_GUARDADO_TAM]) {
  uint8_t *p = bytes;
  *p++ = NOMBRES_VERSION;
  for (int j = 0; j < NOMBRES_JUGADORES; j++) s_escribir(g.config[j], p);
  for (int j = 0; j < NOMBRES_JUGADORES; j++) s_escribir(g.partida[j], p);
  const NombresRecientes r = s_recientes_limpios(g.recientes);
  for (int i = 0; i < NOMBRES_RECIENTES; i++) s_escribir(r.n[i], p);
}

// Lee un nombre de p (avanza NOMBRE_TAM); false si no vale.
static bool s_leer(const uint8_t *&p, char (&n)[NOMBRE_TAM]) {
  for (int i = 0; i < NOMBRE_TAM; i++) n[i] = static_cast<char>(*p++);
  return nombre_valido(n);
}

bool nombres_decodificar(const uint8_t *bytes, size_t tam, NombresGuardados &salida) {
  if (bytes == nullptr || tam != NOMBRES_GUARDADO_TAM || bytes[0] != NOMBRES_VERSION) {
    return false;
  }
  NombresGuardados g;
  const uint8_t *p = bytes + 1;
  for (int j = 0; j < NOMBRES_JUGADORES; j++) {
    if (!s_leer(p, g.config[j])) return false;
  }
  for (int j = 0; j < NOMBRES_JUGADORES; j++) {
    if (!s_leer(p, g.partida[j])) return false;
  }
  for (int i = 0; i < NOMBRES_RECIENTES; i++) {
    if (!s_leer(p, g.recientes.n[i])) return false;
  }
  // Sin huecos ni repetidos: tal cual los escribe nombres_codificar.
  if (!(s_recientes_limpios(g.recientes) == g.recientes)) return false;
  salida = g;
  return true;
}
