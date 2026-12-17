// scrolls.cpp — Los scrolls sin la flash: topes, PackBits, base64, cabecera y decisión.

#include "scrolls.h"

#include <string.h>

#include "impresora.h"

static_assert(SCROLL_ANCHO == IMPRESORA_ANCHO, "el scroll es tan ancho como el papel");
static_assert(SCROLL_BYTES_FILA == SCROLL_ANCHO / 8, "48 bytes por fila");
static_assert(SCROLL_DATOS_MAX == SCROLL_ALTO_MAX * SCROLL_BYTES_FILA +
                                      (SCROLL_ALTO_MAX * SCROLL_BYTES_FILA + 127) / 128,
              "SCROLL_DATOS_MAX es el peor caso de PackBits de la imagen más alta");
static_assert(SCROLLS_JUEGO_BYTES_MAX % SCROLL_BLOQUE == 0, "en bloques enteros");
static_assert(SCROLL_V2_DATOS_MAX == 2 + SCROLL_META_MAX + SCROLL_DATOS_MAX, "u16 M, META e imagen");
static_assert(SCROLL_META_MAX <= 65535, "M va en un u16");
static_assert(SCROLL_CABECERA_TAM == 4 + 1 + 1 + 2 + 2 + 1 + 1 + SCROLL_NOMBRE_MAX + 4,
              "la cabecera mide 32 bytes");

// --- Id y nombre -------------------------------------------------------------------------

bool scroll_id_valido(const char *id) {
  if (id == nullptr || id[0] == '\0') return false;
  int n = 0;
  for (const char *p = id; *p != '\0'; p++, n++) {
    const char c = *p;
    const bool vale = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    if (!vale || n >= SCROLL_ID_MAX) return false;
  }
  return true;
}

bool scroll_nombre_valido(const char *nombre) {
  if (nombre == nullptr || nombre[0] == '\0') return false;
  int n = 0;
  for (const char *p = nombre; *p != '\0'; p++, n++) {
    const unsigned char c = static_cast<unsigned char>(*p);
    if (c < 0x20 || c > 0x5F || n >= SCROLL_NOMBRE_MAX) return false;
  }
  return true;
}

// --- PackBits ----------------------------------------------------------------------------

size_t scroll_empaquetado_max(size_t n) { return n + (n + 127) / 128; }

size_t scroll_empaquetar(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
  if (in == nullptr || out == nullptr || n == 0) return 0;
  size_t o = 0;
  size_t lit = 0;   // los bytes del literal en curso, que acaban en i (aún sin escribir)
  size_t i = 0;
  // Escribe el literal en curso (los lit bytes antes de i).
  const auto soltar = [&]() -> bool {
    if (lit == 0) return true;
    if (o + 1 + lit > cap) return false;
    out[o++] = static_cast<uint8_t>(lit - 1);
    memcpy(out + o, in + i - lit, lit);
    o += lit;
    lit = 0;
    return true;
  };
  while (i < n) {
    size_t r = 1;
    while (i + r < n && r < 128 && in[i + r] == in[i]) r++;
    if (r >= 3) {
      if (!soltar() || o + 2 > cap) return 0;
      out[o++] = static_cast<uint8_t>(257 - r);   // −(r − 1), como byte
      out[o++] = in[i];
      i += r;
      continue;
    }
    lit++;
    i++;
    if (lit == 128 && !soltar()) return 0;
  }
  return soltar() ? o : 0;
}

size_t scroll_desempaquetar(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
  if (in == nullptr) return SCROLL_NO_VALE;
  size_t o = 0;
  size_t i = 0;
  while (i < n) {
    const uint8_t c = in[i++];
    if (c == 0x80) return SCROLL_NO_VALE;
    if (c < 0x80) {
      const size_t k = (size_t)c + 1;
      if (k > n - i || k > cap - o) return SCROLL_NO_VALE;
      if (out != nullptr) memcpy(out + o, in + i, k);
      i += k;
      o += k;
    } else {
      const size_t k = 257 - (size_t)c;
      if (i >= n || k > cap - o) return SCROLL_NO_VALE;
      if (out != nullptr) memset(out + o, in[i], k);
      i++;
      o += k;
    }
  }
  return o;
}

bool scroll_datos_validos(const uint8_t *in, size_t n, int alto) {
  if (alto < 1 || alto > SCROLL_ALTO_MAX || n == 0 || n > (size_t)SCROLL_DATOS_MAX) return false;
  const size_t quiero = (size_t)alto * SCROLL_BYTES_FILA;
  // Se mide con tope: más allá de alto × 48 ya no vale (y no hace falta seguir).
  return scroll_desempaquetar(in, n, nullptr, quiero) == quiero;
}

bool scroll_partes(const uint8_t *datos, size_t n, int version, const uint8_t *&meta, size_t &m,
                   const uint8_t *&imagen, size_t &ni) {
  meta = imagen = nullptr;
  m = ni = 0;
  if (datos == nullptr || n == 0) return false;
  if (version == SCROLL_VERSION) {
    imagen = datos;
    ni = n;
    return true;
  }
  if (version != SCROLL_VERSION_CAMPOS || n < 2) return false;
  m = (size_t)datos[0] | ((size_t)datos[1] << 8);
  if (m == 0 || m > (size_t)SCROLL_META_MAX || 2 + m >= n) return false;
  meta = datos + 2;
  imagen = datos + 2 + m;
  ni = n - 2 - m;
  return true;
}

// --- Base64 ------------------------------------------------------------------------------

static const char S_BASE64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t base64_codificar(const uint8_t *in, size_t n, char *out, size_t cap) {
  const size_t largo = base64_largo(n);
  if (out == nullptr || (in == nullptr && n > 0) || cap < largo + 1) return 0;
  size_t o = 0;
  for (size_t i = 0; i < n; i += 3) {
    const uint32_t a = in[i];
    const uint32_t b = i + 1 < n ? in[i + 1] : 0;
    const uint32_t c = i + 2 < n ? in[i + 2] : 0;
    const uint32_t v = (a << 16) | (b << 8) | c;
    out[o++] = S_BASE64[(v >> 18) & 63];
    out[o++] = S_BASE64[(v >> 12) & 63];
    out[o++] = i + 1 < n ? S_BASE64[(v >> 6) & 63] : '=';
    out[o++] = i + 2 < n ? S_BASE64[v & 63] : '=';
  }
  out[o] = '\0';
  return o;
}

static int s_valor64(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

size_t base64_decodificar(const char *in, size_t n, uint8_t *out, size_t cap) {
  if (in == nullptr || out == nullptr || n % 4 != 0) return SCROLL_NO_VALE;
  size_t o = 0;
  for (size_t i = 0; i < n; i += 4) {
    const bool ultimo = i + 4 == n;
    int v[4];
    int relleno = 0;
    for (int k = 0; k < 4; k++) {
      const char c = in[i + k];
      if (c == '=') {
        // Solo en el último grupo, en las dos últimas posiciones y sin nada detrás.
        if (!ultimo || k < 2) return SCROLL_NO_VALE;
        relleno++;
        v[k] = 0;
      } else {
        if (relleno > 0) return SCROLL_NO_VALE;
        v[k] = s_valor64(c);
        if (v[k] < 0) return SCROLL_NO_VALE;
      }
    }
    const size_t k = (size_t)(3 - relleno);
    if (k > cap - o) return SCROLL_NO_VALE;
    const uint32_t x = ((uint32_t)v[0] << 18) | ((uint32_t)v[1] << 12) | ((uint32_t)v[2] << 6) |
                       (uint32_t)v[3];
    // Se escribe después de leer el grupo entero: así vale in == out (3 bytes por cada 4 leídos).
    out[o++] = (uint8_t)(x >> 16);
    if (k > 1) out[o++] = (uint8_t)(x >> 8);
    if (k > 2) out[o++] = (uint8_t)x;
  }
  return o;
}

// --- La cabecera -------------------------------------------------------------------------

static void s_poner16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

static void s_poner32(uint8_t *p, uint32_t v) {
  for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i));
}

static uint16_t s_leer16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static uint32_t s_leer32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void scroll_cabecera_escribir(const CabeceraScroll &c, uint8_t (&out)[SCROLL_CABECERA_TAM]) {
  memset(out, 0, sizeof out);
  memcpy(out, "ORSC", 4);
  out[4] = c.version;
  out[5] = c.compresion;
  s_poner16(out + 6, c.ancho);
  s_poner16(out + 8, c.alto);
  out[10] = c.orden;
  size_t largo = strnlen(c.nombre, SCROLL_NOMBRE_MAX);
  out[11] = (uint8_t)largo;
  memcpy(out + 12, c.nombre, largo);
  s_poner32(out + 28, c.crc);
}

LecturaCabecera scroll_cabecera_leer(const uint8_t *d, size_t n, CabeceraScroll &c) {
  c = CabeceraScroll{};
  if (d == nullptr || n < 5 || memcmp(d, "ORSC", 4) != 0) return LecturaCabecera::Rota;
  c.version = d[4];
  if (c.version != SCROLL_VERSION && c.version != SCROLL_VERSION_CAMPOS) {
    return LecturaCabecera::Desconocida;
  }
  if (n < (size_t)SCROLL_CABECERA_TAM) return LecturaCabecera::Rota;
  c.compresion = d[5];
  c.ancho = s_leer16(d + 6);
  c.alto = s_leer16(d + 8);
  c.orden = d[10];
  const uint8_t largo = d[11];
  c.crc = s_leer32(d + 28);
  if (largo > SCROLL_NOMBRE_MAX) return LecturaCabecera::Rota;
  memcpy(c.nombre, d + 12, largo);
  c.nombre[largo] = '\0';
  if (c.compresion != SCROLL_COMPRESION_PACKBITS || c.ancho != SCROLL_ANCHO || c.alto < 1 ||
      c.alto > SCROLL_ALTO_MAX || strlen(c.nombre) != largo || !scroll_nombre_valido(c.nombre)) {
    return LecturaCabecera::Rota;
  }
  return LecturaCabecera::Bien;
}

// --- Lo que tiene un juego ---------------------------------------------------------------

uint32_t scroll_ocupa(uint32_t fichero) {
  const uint32_t bloques = (fichero + SCROLL_BLOQUE - 1) / SCROLL_BLOQUE;
  return (bloques > 0 ? bloques : 1) * SCROLL_BLOQUE;
}

uint32_t scrolls_ocupan(const ListaScrolls &l) {
  uint32_t total = 0;
  for (int i = 0; i < l.n; i++) total += scroll_ocupa(l.s[i].fichero);
  return total;
}

int scrolls_buscar(const ListaScrolls &l, const char *id) {
  if (id == nullptr) return -1;
  for (int i = 0; i < l.n; i++) {
    if (strcmp(l.s[i].id, id) == 0) return i;
  }
  return -1;
}

// a va antes que b.
static bool s_antes(const FichaScroll &a, const FichaScroll &b) {
  if (a.vale != b.vale) return a.vale;
  if (a.vale && a.cab.orden != b.cab.orden) return a.cab.orden < b.cab.orden;
  return strcmp(a.id, b.id) < 0;
}

void scrolls_ordenar(ListaScrolls &l) {
  // Inserción: como mucho 16.
  for (int i = 1; i < l.n; i++) {
    const FichaScroll f = l.s[i];
    int j = i;
    for (; j > 0 && s_antes(f, l.s[j - 1]); j--) l.s[j] = l.s[j - 1];
    l.s[j] = f;
  }
}

DecisionScroll scroll_decidir(const ListaScrolls &l, const char *id, const CabeceraScroll &c,
                              uint32_t bytes) {
  const int i = scrolls_buscar(l, id);
  if (i >= 0) {
    const FichaScroll &f = l.s[i];
    if (f.vale && f.bytes == bytes && f.cab.crc == c.crc && f.cab.alto == c.alto &&
        f.cab.version == c.version &&
        f.cab.ancho == c.ancho && f.cab.orden == c.orden && strcmp(f.cab.nombre, c.nombre) == 0) {
      return DecisionScroll::Igual;
    }
  } else if (l.n >= SCROLLS_MAX) {
    return DecisionScroll::Lleno;
  }
  const uint32_t antes = i >= 0 ? scroll_ocupa(l.s[i].fichero) : 0;
  const uint32_t despues = scrolls_ocupan(l) - antes + scroll_ocupa(SCROLL_CABECERA_TAM + bytes);
  if (despues > (uint32_t)SCROLLS_JUEGO_BYTES_MAX) return DecisionScroll::Lleno;
  return i >= 0 ? DecisionScroll::Sustituye : DecisionScroll::Nuevo;
}
