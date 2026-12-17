// catalogo_juegos.cpp — Los juegos de la placa, sin Arduino.

#include "catalogo_juegos.h"

#include <stdio.h>
#include <string.h>

#include "juego_validar.h"

static constexpr char S_CARPETA[] = "/juegos/";
static constexpr char S_JSON[] = ".json";
static constexpr char S_TMP[] = ".tmp";

// Copia s en dst (de tam bytes, con su '\0'), cortando si no cabe.
static void s_copiar(char *dst, size_t tam, const char *s) {
  if (tam == 0) return;
  size_t i = 0;
  for (; s != nullptr && s[i] != '\0' && i + 1 < tam; i++) dst[i] = s[i];
  dst[i] = '\0';
}

// Si s acaba en fin.
static bool s_acaba(const char *s, const char *fin) {
  const size_t n = strlen(s), m = strlen(fin);
  return n >= m && strcmp(s + n - m, fin) == 0;
}

bool catalogo_ruta(const char *id, bool temporal, char *buf, size_t tam) {
  if (buf == nullptr || tam == 0) return false;
  buf[0] = '\0';
  if (!juego_id_valido(id)) return false;
  const int n = snprintf(buf, tam, "%s%s%s", S_CARPETA, id, temporal ? S_TMP : S_JSON);
  if (n < 0 || (size_t)n >= tam) {
    buf[0] = '\0';
    return false;
  }
  return true;
}

bool catalogo_id_de_fichero(const char *nombre, char *id) {
  if (nombre == nullptr || !s_acaba(nombre, S_JSON)) return false;
  const size_t n = strlen(nombre) - (sizeof S_JSON - 1);
  if (n == 0 || n > (size_t)JUEGO_ID_MAX) return false;
  char copia[JUEGO_ID_MAX + 1];
  memcpy(copia, nombre, n);
  copia[n] = '\0';
  if (!juego_id_valido(copia)) return false;
  memcpy(id, copia, n + 1);
  return true;
}

bool catalogo_es_temporal(const char *nombre) {
  return nombre != nullptr && s_acaba(nombre, S_TMP);
}

int catalogo_buscar(const CatalogoJuegos &c, const char *id) {
  if (id == nullptr) return -1;
  for (int i = 0; i < c.n; i++) {
    if (strcmp(c.entradas[i].id, id) == 0) return i;
  }
  return -1;
}

bool catalogo_poner(CatalogoJuegos &c, const EntradaCatalogo &e) {
  if (!juego_id_valido(e.id)) return false;
  const int esta = catalogo_buscar(c, e.id);
  if (esta >= 0) {
    c.entradas[esta] = e;
    return true;
  }
  if (c.n >= JUEGOS_MAX) return false;
  // Su sitio: delante del primero con un id mayor. Los de detrás se corren uno.
  int sitio = 0;
  while (sitio < c.n && strcmp(c.entradas[sitio].id, e.id) < 0) sitio++;
  for (int i = c.n; i > sitio; i--) c.entradas[i] = c.entradas[i - 1];
  c.entradas[sitio] = e;
  c.n++;
  return true;
}

bool catalogo_quitar(CatalogoJuegos &c, const char *id) {
  const int i = catalogo_buscar(c, id);
  if (i < 0) return false;
  for (int k = i; k + 1 < c.n; k++) c.entradas[k] = c.entradas[k + 1];
  c.n--;
  c.entradas[c.n] = EntradaCatalogo{};
  return true;
}

int catalogo_elegir_activo(const CatalogoJuegos &c, const char *guardado) {
  const int g = catalogo_buscar(c, guardado);
  if (g >= 0 && c.entradas[g].vale()) return g;
  for (int i = 0; i < c.n; i++) {
    if (c.entradas[i].vale()) return i;
  }
  return -1;
}

int catalogo_siguiente_tras_borrar(const CatalogoJuegos &c, const char *activo,
                                   const char *borrado) {
  const int a = catalogo_buscar(c, activo);
  const int b = catalogo_buscar(c, borrado);
  if (b < 0 || a != b) return a;   // no se borra el que se juega (o no se borra nada)
  for (int k = 1; k < c.n; k++) {
    const int i = (b + k) % c.n;
    if (c.entradas[i].vale()) return i;
  }
  return -1;
}

Recepcion catalogo_decidir(const CatalogoJuegos &c, const char *id, uint32_t huella) {
  const int i = catalogo_buscar(c, id);
  if (i < 0) return c.n < JUEGOS_MAX ? Recepcion::Nuevo : Recepcion::Lleno;
  const EntradaCatalogo &e = c.entradas[i];
  return e.vale() && e.huella == huella ? Recepcion::Igual : Recepcion::Sustituye;
}

// El nombre del juego, si es de los que se pueden pintar (los mismos caracteres que
// pide ReglaJuego::NombreJuego); si no, "" (sale como "?").
static void s_copiar_nombre(char *dst, const char *s) {
  dst[0] = '\0';
  if (s == nullptr) return;
  const size_t n = strlen(s);
  if (n == 0 || n > (size_t)JUEGO_NOMBRE_MAX) return;
  for (size_t i = 0; i < n; i++) {
    const unsigned char ch = (unsigned char)s[i];
    if (ch < 0x20 || ch > 0x5F) return;
  }
  memcpy(dst, s, n + 1);
}

void catalogo_evaluar(const char *json, size_t n, const char *id_fichero,
                      ValidarAspecto aspecto, JuegoCargado &trabajo, EntradaCatalogo &e,
                      DetalleFallo &detalle) {
  e = EntradaCatalogo{};
  detalle = DetalleFallo{};
  e.bytes = (uint32_t)n;
  if (id_fichero != nullptr) s_copiar(e.id, sizeof e.id, id_fichero);

  detalle.forma = juego_leer_json(json, n, trabajo);
  if (!detalle.forma.vale()) {
    s_copiar(e.fallo, sizeof e.fallo, "Shape");
    return;
  }
  const DefinicionJuego &def = trabajo.def;
  e.huella = def.huella;
  s_copiar_nombre(e.nombre, def.nombre.t);
  // Sin fichero, el id es el del JSON (solo si tiene la forma de un id: si no, se queda
  // vacío y la regla IdVacio o IdForma lo dice).
  if (id_fichero == nullptr && juego_id_valido(def.id)) {
    s_copiar(e.id, sizeof e.id, def.id);
  }

  const ErrorJuego ej = juego_validar(def);
  if (!ej.vale()) {
    s_copiar(e.fallo, sizeof e.fallo, juego_regla_nombre(ej.regla));
    detalle.contador = ej.contador;
    detalle.preset = ej.preset;
    detalle.marcador = ej.marcador;
    if (ej.regla == ReglaJuego::Formato) detalle.formato = def.formato;
    return;
  }
  if (id_fichero != nullptr && strcmp(def.id, id_fichero) != 0) {
    s_copiar(e.fallo, sizeof e.fallo, "FileId");
    return;
  }
  if (aspecto != nullptr) {
    int contador = -1;
    int marcador = -1;
    const char *regla = aspecto(def, contador, marcador);
    if (regla != nullptr) {
      s_copiar(e.fallo, sizeof e.fallo, regla);
      detalle.contador = contador;
      detalle.marcador = marcador;
    }
  }
}

bool catalogo_linea(const EntradaCatalogo &e, char *buf, size_t tam) {
  if (buf == nullptr || tam == 0) return false;
  const char *nombre = e.nombre[0] != '\0' ? e.nombre : "?";
  const int n = snprintf(buf, tam, "%s %lu %08lx %s%s %s",
                         e.id[0] != '\0' ? e.id : "-", (unsigned long)e.bytes,
                         (unsigned long)e.huella, e.vale() ? "VALE" : "NO:", e.fallo, nombre);
  if (n < 0 || (size_t)n >= tam) {
    buf[0] = '\0';
    return false;
  }
  return true;
}

bool catalogo_reiniciar_al_recibir(bool sin_juegos, const char *activo, const char *id,
                                   Recepcion r) {
  const bool escrito = r == Recepcion::Nuevo || r == Recepcion::Sustituye;
  if (!escrito) return false;
  if (sin_juegos) return true;
  // Sustituye con el mismo id siempre es otra huella (o uno que no valía, y el activo
  // vale): la copia de la RAM ya no es la del fichero.
  return r == Recepcion::Sustituye && activo != nullptr && id != nullptr &&
         strcmp(activo, id) == 0;
}
