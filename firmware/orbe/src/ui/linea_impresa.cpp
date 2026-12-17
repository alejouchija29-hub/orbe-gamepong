// linea_impresa.cpp — Una línea de texto en la imagen de un scroll (ver linea_impresa.h).

#include "linea_impresa.h"

#include "../app/scrolls.h"

bool linea_imprimir(FuenteA8 &f, const char *utf8, int cx, int y_base, uint8_t *bits, int alto,
                    uint8_t *trabajo, size_t n) {
  if (utf8 == nullptr || bits == nullptr || trabajo == nullptr) return false;
  const int avance = texto_a8_avance(f, utf8);
  if (avance < 0) return false;
  const CajaTextoA8 caja = texto_a8_caja(f, utf8);
  if (!caja.valida) {
    // Sin ninguna caja: vacía o solo espacios (si faltase una letra, el avance ya lo habría dicho).
    return true;
  }
  if (!texto_a8_componer(f, utf8, caja, trabajo, n)) return false;
  const int x0 = cx - avance / 2 + caja.x;
  const int y0 = y_base - (f.alto_linea() - f.base()) + caja.y;
  for (int y = 0; y < caja.alto; y++) {
    const int fy = y0 + y;
    if (fy < 0 || fy >= alto) continue;
    uint8_t *fila = bits + static_cast<size_t>(fy) * SCROLL_BYTES_FILA;
    for (int x = 0; x < caja.ancho; x++) {
      const int fx = x0 + x;
      if (fx < 0 || fx >= SCROLL_ANCHO) continue;
      if (trabajo[y * caja.ancho + x] >= LINEA_IMPRESA_UMBRAL) {
        fila[fx >> 3] |= static_cast<uint8_t>(1u << (fx & 7));
      }
    }
  }
  return true;
}
