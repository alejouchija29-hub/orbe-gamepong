// texto_a8.cpp — Componer un texto en A8 (ver texto_a8.h), sin LVGL.

#include "texto_a8.h"

#include <string.h>

namespace {

constexpr uint32_t s_invalida = 0xFFFFFFFF;

// La siguiente letra de UTF-8, avanzando p; 0 al final y s_invalida si no vale (como el
// de pruebas/medida_fuente).
uint32_t s_siguiente(const char *&p) {
  const unsigned char *u = reinterpret_cast<const unsigned char *>(p);
  if (u[0] == 0) return 0;
  int n;
  uint32_t c;
  if (u[0] < 0x80) {
    n = 1;
    c = u[0];
  } else if ((u[0] & 0xE0) == 0xC0) {
    n = 2;
    c = u[0] & 0x1F;
  } else if ((u[0] & 0xF0) == 0xE0) {
    n = 3;
    c = u[0] & 0x0F;
  } else if ((u[0] & 0xF8) == 0xF0) {
    n = 4;
    c = u[0] & 0x07;
  } else {
    return s_invalida;
  }
  for (int i = 1; i < n; i++) {
    if ((u[i] & 0xC0) != 0x80) return s_invalida;
    c = (c << 6) | (u[i] & 0x3F);
  }
  p += n;
  return c;
}

// Recorre los glifos del texto con su sitio (x, y de la esquina de su caja, en el marco de
// texto_a8.h). cada(g, x, y) devuelve false para parar. false si falta una letra o el
// UTF-8 no vale.
template <typename Cada>
bool s_recorrer(FuenteA8 &f, const char *utf8, bool pixeles, Cada cada) {
  if (utf8 == nullptr) return false;
  const int arriba = f.alto_linea() - f.base();
  const char *p = utf8;
  uint32_t letra = s_siguiente(p);
  int pluma = 0;
  while (letra != 0) {
    if (letra == s_invalida) return false;
    const char *q = p;
    uint32_t siguiente = s_siguiente(q);
    if (siguiente == s_invalida) return false;
    GlifoA8 g;
    if (!f.glifo(letra, siguiente, pixeles, g)) return false;
    if (!cada(g, pluma + g.ofs_x, arriba - g.alto - g.ofs_y)) return false;
    pluma += g.avance;
    p = q;
    letra = siguiente;
  }
  return true;
}

}   // namespace

int texto_a8_avance(FuenteA8 &f, const char *utf8) {
  int avance = 0;
  const bool ok = s_recorrer(f, utf8, false, [&](const GlifoA8 &g, int, int) {
    avance += g.avance;
    return true;
  });
  return ok ? avance : -1;
}

CajaTextoA8 texto_a8_caja(FuenteA8 &f, const char *utf8) {
  CajaTextoA8 c;
  int izquierda = 0, derecha = 0, arriba = 0, abajo = 0;
  bool hay = false;
  const bool bien = s_recorrer(f, utf8, false, [&](const GlifoA8 &g, int x, int y) {
    if (g.ancho <= 0 || g.alto <= 0) return true;   // el espacio no ocupa
    if (!hay || x < izquierda) izquierda = x;
    if (!hay || y < arriba) arriba = y;
    if (!hay || x + g.ancho > derecha) derecha = x + g.ancho;
    if (!hay || y + g.alto > abajo) abajo = y + g.alto;
    hay = true;
    return true;
  });
  if (!bien || !hay) return c;
  c.valida = true;
  c.x = izquierda;
  c.y = arriba;
  c.ancho = derecha - izquierda;
  c.alto = abajo - arriba;
  return c;
}

bool texto_a8_componer(FuenteA8 &f, const char *utf8, const CajaTextoA8 &caja,
                       uint8_t *destino, size_t capacidad) {
  if (!caja.valida || caja.ancho <= 0 || caja.alto <= 0 || destino == nullptr) return false;
  const size_t n = static_cast<size_t>(caja.ancho) * static_cast<size_t>(caja.alto);
  if (n > capacidad) return false;
  memset(destino, 0, n);
  return s_recorrer(f, utf8, true, [&](const GlifoA8 &g, int x, int y) {
    if (g.ancho <= 0 || g.alto <= 0) return true;
    if (g.pixeles == nullptr) return false;
    // Dentro de la caja siempre que caja sea la de texto_a8_caja() de este texto; si no,
    // lo que se salga no se pinta (nunca se escribe fuera de destino).
    for (int fy = 0; fy < g.alto; fy++) {
      const int dy = y + fy - caja.y;
      if (dy < 0 || dy >= caja.alto) continue;
      for (int fx = 0; fx < g.ancho; fx++) {
        const int dx = x + fx - caja.x;
        if (dx < 0 || dx >= caja.ancho) continue;
        const int a = g.pixeles[fy * g.ancho + fx];
        if (a == 0) continue;
        uint8_t &d = destino[dy * caja.ancho + dx];
        // Uno encima de otro, como LVGL: a + b - a·b/255 (redondeado).
        d = static_cast<uint8_t>(a + d - (a * d + 127) / 255);
      }
    }
    return true;
  });
}
