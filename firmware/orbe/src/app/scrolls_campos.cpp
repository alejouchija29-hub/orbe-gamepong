// scrolls_campos.cpp — Los campos de un scroll (ver scrolls_campos.h).

#include "scrolls_campos.h"

#include <stdio.h>
#include <string.h>

static_assert(SCROLL_META_MAX >= 2 * (4 + 49 + 2 + 20 * 73) + 1 + 16 * (7 + 255),
              "la META más grande cabe");

// --- Letras ------------------------------------------------------------------------------

bool campo_letra_imprimible(uint32_t c) {
  if (c >= 0x20 && c <= 0x7E) return true;
  if (c >= 0xA0 && c <= 0xFF) return c != 0xAD;
  switch (c) {
    case 0x2013: case 0x2014: case 0x2018: case 0x2019: case 0x201C: case 0x201D:
    case 0x2026: case 0x2192: case 0x2212: return true;
    default: return false;
  }
}

bool campo_utf8_siguiente(const char *&p, uint32_t &c) {
  const uint8_t *s = reinterpret_cast<const uint8_t *>(p);
  c = 0;
  if (s[0] == 0) return true;
  int n;
  uint32_t min;
  if (s[0] < 0x80) {
    c = s[0];
    p++;
    return true;
  } else if ((s[0] & 0xE0) == 0xC0) {
    c = s[0] & 0x1F; n = 1; min = 0x80;
  } else if ((s[0] & 0xF0) == 0xE0) {
    c = s[0] & 0x0F; n = 2; min = 0x800;
  } else if ((s[0] & 0xF8) == 0xF0) {
    c = s[0] & 0x07; n = 3; min = 0x10000;
  } else {
    return false;
  }
  for (int i = 1; i <= n; i++) {
    if ((s[i] & 0xC0) != 0x80) return false;
    c = (c << 6) | (s[i] & 0x3F);
  }
  if (c < min || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) return false;
  p += n + 1;
  return true;
}

// Si los n bytes de t son UTF-8 de letras imprimibles, sin '\0', y cuántas letras.
static bool s_texto_imprimible(const uint8_t *t, size_t n, int &letras) {
  char b[SCROLL_LINEA_TAM];
  letras = 0;
  if (n >= sizeof b) return false;
  memcpy(b, t, n);
  b[n] = '\0';
  if (strlen(b) != n) return false;
  const char *p = b;
  while (*p != '\0') {
    uint32_t c;
    if (!campo_utf8_siguiente(p, c) || !campo_letra_imprimible(c)) return false;
    letras++;
  }
  return true;
}

// --- La META -----------------------------------------------------------------------------

namespace {
struct Lector {
  const uint8_t *d;
  size_t n, i = 0;
  bool u8(uint8_t &v) {
    if (i + 1 > n) return false;
    v = d[i++];
    return true;
  }
  bool u16(uint16_t &v) {
    if (i + 2 > n) return false;
    v = (uint16_t)(d[i] | (d[i + 1] << 8));
    i += 2;
    return true;
  }
  bool i32(int32_t &v) {
    if (i + 4 > n) return false;
    v = (int32_t)((uint32_t)d[i] | ((uint32_t)d[i + 1] << 8) | ((uint32_t)d[i + 2] << 16) |
                  ((uint32_t)d[i + 3] << 24));
    i += 4;
    return true;
  }
  // Un texto con su largo delante: dónde empieza y cuántos bytes.
  bool texto(const uint8_t *&t, size_t &l) {
    uint8_t k;
    if (!u8(k) || i + k > n) return false;
    t = d + i;
    l = k;
    i += k;
    return true;
  }
};

bool s_numero_vale(int32_t v) { return v >= -SCROLL_NUMERO_MAX && v <= SCROLL_NUMERO_MAX; }

bool s_talla_vale(int t) {
  for (int x : SCROLL_TALLAS) {
    if (x == t) return true;
  }
  return false;
}
}  // namespace

bool campos_meta_leer(const uint8_t *meta, size_t m, int alto, MetaScroll *out) {
  if (meta == nullptr || m == 0 || m > (size_t)SCROLL_META_MAX || alto < 1 ||
      alto > SCROLL_ALTO_MAX) {
    return false;
  }
  Lector r{meta, m};
  uint8_t n_campos;
  if (!r.u8(n_campos) || n_campos < 1 || n_campos > SCROLL_CAMPOS_MAX) return false;
  if (out != nullptr) {
    out->campos.n = n_campos;
    out->n_lineas = 0;
  }
  uint8_t ids[SCROLL_CAMPOS_MAX] = {};
  // Lo más que mide cada valor escrito (para el tope de una línea resuelta).
  size_t largo_valor[SCROLL_CAMPOS_MAX] = {};
  for (int k = 0; k < n_campos; k++) {
    uint8_t id, tipo, flags;
    const uint8_t *t;
    size_t l;
    int letras;
    if (!r.u8(id) || (id != 1 && id != 2) || !r.u8(tipo) || tipo > 1 || !r.u8(flags) ||
        (flags & ~0x03) != 0 || !r.texto(t, l) || !s_texto_imprimible(t, l, letras) ||
        letras > SCROLL_CAMPO_NOMBRE_MAX) {
      return false;
    }
    for (int j = 0; j < k; j++) {
      if (ids[j] == id) return false;
    }
    ids[k] = id;
    CampoScroll *c = out != nullptr ? &out->campos.c[k] : nullptr;
    if (c != nullptr) {
      *c = CampoScroll{};
      c->id = id;
      c->tipo = static_cast<TipoCampo>(tipo);
      c->azar = (flags & 1) != 0;
      c->signo = (flags & 2) != 0;
      memcpy(c->nombre, t, l);
      c->nombre[l] = '\0';
    }
    if (tipo == 0) {
      int32_t mn, mx, paso, ini;
      if (!r.i32(mn) || !r.i32(mx) || !r.i32(paso) || !r.i32(ini) || !s_numero_vale(mn) ||
          !s_numero_vale(mx) || !s_numero_vale(ini) || mx < mn || paso < 1 ||
          paso > SCROLL_NUMERO_MAX || ini < mn || ini > mx || (ini - mn) % paso != 0) {
        return false;
      }
      largo_valor[k] = 8;   // «−99999»
      if (c != nullptr) {
        c->minimo = mn;
        c->maximo = mx;
        c->paso = paso;
        c->inicio = ini;
      }
    } else {
      uint8_t n, ini;
      if (!r.u8(n) || n < 1 || n > SCROLL_OPCIONES_MAX || !r.u8(ini) || ini >= n) return false;
      for (int o = 0; o < n; o++) {
        if (!r.texto(t, l) || l == 0 || !s_texto_imprimible(t, l, letras) ||
            letras > SCROLL_OPCION_MAX) {
          return false;
        }
        if (l > largo_valor[k]) largo_valor[k] = l;
        if (c != nullptr) {
          memcpy(c->opciones[o], t, l);
          c->opciones[o][l] = '\0';
        }
      }
      if (c != nullptr) {
        c->n_opciones = n;
        c->minimo = 0;
        c->maximo = n - 1;
        c->paso = 1;
        c->inicio = ini;
      }
    }
  }
  uint8_t n_lineas;
  if (!r.u8(n_lineas) || n_lineas < 1 || n_lineas > SCROLL_LINEAS_MAX) return false;
  for (int k = 0; k < n_lineas; k++) {
    uint16_t cx, y;
    uint8_t talla, negrita;
    const uint8_t *t;
    size_t l;
    int letras;
    if (!r.u16(cx) || cx > SCROLL_ANCHO || !r.u16(y) || y >= alto || !r.u8(talla) ||
        !s_talla_vale(talla) || !r.u8(negrita) || negrita > 1 || !r.texto(t, l) || l == 0 ||
        !s_texto_imprimible(t, l, letras)) {
      return false;
    }
    // Las referencias a un campo que existe: al menos una, y lo que mide con sus valores.
    int refs = 0;
    size_t resuelta = l;
    for (size_t i = 0; i + 2 < l; i++) {
      if (t[i] != '{' || t[i + 2] != '}') continue;
      for (int j = 0; j < n_campos; j++) {
        if (t[i + 1] == '0' + ids[j]) {
          refs++;
          resuelta = resuelta - 3 + largo_valor[j];
        }
      }
    }
    if (refs == 0 || resuelta >= SCROLL_LINEA_RESUELTA_TAM) return false;
    if (out != nullptr) {
      LineaCampo &ln = out->lineas[k];
      ln.cx = cx;
      ln.y_base = y;
      ln.talla = talla;
      ln.negrita = negrita != 0;
      memcpy(ln.texto, t, l);
      ln.texto[l] = '\0';
      out->n_lineas = (uint8_t)(k + 1);
    }
  }
  return r.i == m;   // sin nada detrás
}

bool campos_datos_validos(const uint8_t *datos, size_t n, int alto, int campos) {
  const uint8_t *meta, *imagen;
  size_t m, ni;
  if (n > (size_t)SCROLL_V2_DATOS_MAX ||
      !scroll_partes(datos, n, SCROLL_VERSION_CAMPOS, meta, m, imagen, ni)) {
    return false;
  }
  if (campos != 0 && meta[0] != campos) return false;
  return campos_meta_leer(meta, m, alto, nullptr) && scroll_datos_validos(imagen, ni, alto);
}

// --- Los valores -------------------------------------------------------------------------

uint32_t campo_n_valores(const CampoScroll &c) {
  if (c.paso < 1 || c.maximo < c.minimo) return 1;
  return (uint32_t)((c.maximo - c.minimo) / c.paso) + 1;
}

int32_t campo_valor(const CampoScroll &c, uint32_t i) {
  const uint32_t n = campo_n_valores(c);
  if (i >= n) i = n - 1;
  return c.minimo + (int32_t)i * (c.paso < 1 ? 1 : c.paso);
}

int32_t campo_acotar(const CampoScroll &c, int32_t v) {
  if (v <= c.minimo) return c.minimo;
  const int32_t paso = c.paso < 1 ? 1 : c.paso;
  const uint32_t i = (uint32_t)((v - c.minimo + paso / 2) / paso);
  return campo_valor(c, i);
}

int32_t campo_mover(const CampoScroll &c, int32_t v, int pasos, bool &tope) {
  const int64_t n = campo_n_valores(c);
  const int32_t paso = c.paso < 1 ? 1 : c.paso;
  int64_t i = (int64_t)(campo_acotar(c, v) - c.minimo) / paso + pasos;
  tope = false;
  if (i < 0) {
    i = 0;
    tope = true;
  } else if (i >= n) {
    i = n - 1;
    tope = true;
  }
  return campo_valor(c, (uint32_t)i);
}

void campo_formato(const CampoScroll &c, int32_t v, char (&out)[SCROLL_VALOR_TAM]) {
  out[0] = '\0';
  if (c.tipo == TipoCampo::Lista) {
    if (v >= 0 && v < c.n_opciones) snprintf(out, sizeof out, "%s", c.opciones[v]);
    return;
  }
  const long a = v < 0 ? -(long)v : (long)v;
  // −, U+2212: E2 88 92.
  snprintf(out, sizeof out, "%s%ld", v < 0 ? "\xE2\x88\x92" : c.signo ? "+" : "", a);
}

bool campos_resolver(const char *linea, const CamposScroll &cs, const int32_t *valores, char *out,
                     size_t cap) {
  if (out == nullptr || cap == 0) return false;
  size_t o = 0;
  for (const char *p = linea; *p != '\0';) {
    int k = -1;
    if (p[0] == '{' && p[1] != '\0' && p[2] == '}') {
      for (int j = 0; j < cs.n; j++) {
        if (p[1] == '0' + cs.c[j].id) k = j;
      }
    }
    if (k >= 0) {
      char v[SCROLL_VALOR_TAM];
      campo_formato(cs.c[k], valores[k], v);
      const size_t l = strlen(v);
      if (o + l >= cap) return false;
      memcpy(out + o, v, l);
      o += l;
      p += 3;
    } else {
      if (o + 1 >= cap) return false;
      out[o++] = *p++;
    }
  }
  out[o] = '\0';
  return true;
}

void campos_valores_copia(const CamposScroll &cs, const int32_t *elegidos, FuenteAleatoria f,
                          int32_t *out) {
  for (int k = 0; k < cs.n; k++) {
    const CampoScroll &c = cs.c[k];
    out[k] = c.azar ? campo_valor(c, aleatorio_menor_que(f, campo_n_valores(c)))
                    : campo_acotar(c, elegidos[k]);
  }
}

// --- En la pantalla ----------------------------------------------------------------------

// Lo que se escribe en la pantalla por una letra (ya en mayúsculas si es Latin-1).
static const char *s_pantalla(uint32_t c, int talla, char (&b)[8]) {
  const bool chica = talla <= 24;
  if (c >= 'a' && c <= 'z') c -= 0x20;
  if (c >= 0xE0 && c <= 0xFE && c != 0xF7) c -= 0x20;
  if (c >= 0x20 && c <= 0x5F) {
    b[0] = (char)c;
    b[1] = '\0';
    return b;
  }
  switch (c) {
    // Las que tienen las fuentes de la pantalla.
    case 0xC1: case 0xC9: case 0xCD: case 0xD3: case 0xDA: case 0xDC: case 0xD1: case 0xA1:
    case 0xBF:
      b[0] = (char)(0xC0 | (c >> 6));
      b[1] = (char)(0x80 | (c & 0x3F));
      b[2] = '\0';
      return b;
    case 0x2212: return chica ? "\xE2\x88\x92" : "-";
    case 0xB7: return chica ? "\xC2\xB7" : "-";
    case '`': return "'";
    case '{': return "(";
    case '}': return ")";
    case '|': return "I";
    case '~': return "-";
    case 0xA0: return " ";
    case 0xA2: return "C";
    case 0xA3: return "L";
    case 0xA4: return "*";
    case 0xA5: return "Y";
    case 0xA6: return "I";
    case 0xA7: return "S";
    case 0xA8: return "\"";
    case 0xA9: return "(C)";
    case 0xAA: return "A";
    case 0xAB: case 0xBB: return "\"";
    case 0xAC: case 0xAF: return "-";
    case 0xAD: return "";
    case 0xAE: return "(R)";
    case 0xB0: case 0xBA: return "O";
    case 0xB1: return "+-";
    case 0xB2: return "2";
    case 0xB3: return "3";
    case 0xB4: return "'";
    case 0xB5: return "U";
    case 0xB6: return "P";
    case 0xB8: return ",";
    case 0xB9: return "1";
    case 0xBC: return "1/4";
    case 0xBD: return "1/2";
    case 0xBE: return "3/4";
    case 0xC0: case 0xC2: case 0xC3: case 0xC4: case 0xC5: return "A";
    case 0xC6: return "AE";
    case 0xC7: return "C";
    case 0xC8: case 0xCA: case 0xCB: return "E";
    case 0xCC: case 0xCE: case 0xCF: return "I";
    case 0xD0: return "D";
    case 0xD2: case 0xD4: case 0xD5: case 0xD6: case 0xD8: return "O";
    case 0xD7: return "X";
    case 0xD9: case 0xDB: return "U";
    case 0xDD: case 0xFF: return "Y";
    case 0xDE: return "TH";
    case 0xDF: return "SS";
    case 0xF7: return "/";
    case 0x2013: case 0x2014: return "-";
    case 0x2018: case 0x2019: return "'";
    case 0x201C: case 0x201D: return "\"";
    case 0x2026: return "...";
    case 0x2192: return ">";
    default: return "?";
  }
}

void campo_rotulo_pantalla(const char *utf8, int talla, char *out, size_t cap) {
  if (out == nullptr || cap == 0) return;
  size_t o = 0;
  out[0] = '\0';
  const char *p = utf8 != nullptr ? utf8 : "";
  while (*p != '\0') {
    uint32_t c;
    if (!campo_utf8_siguiente(p, c)) break;
    char b[8];
    const char *s = s_pantalla(c, talla, b);
    const size_t l = strlen(s);
    if (o + l >= cap) break;
    memcpy(out + o, s, l);
    o += l;
    out[o] = '\0';
  }
}
