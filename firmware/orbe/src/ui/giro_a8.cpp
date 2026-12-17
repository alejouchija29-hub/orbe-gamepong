// giro_a8.cpp — Girar y recortar una imagen A8 (ver giro_a8.h), sin LVGL.

#include "giro_a8.h"

#include <string.h>

namespace {

constexpr int32_t s_uno = 65536;   // 1 en coma fija (16 bits de fracción)

// El coseno y el seno de los múltiplos de 30°, en 1/65536: 0,5 es exacto (32768) y
// √3/2 = 0,8660254… se redondea a 56756.
constexpr int32_t s_raiz3_medios = 56756;
constexpr int32_t s_cos30[12] = {
  s_uno, s_raiz3_medios, 32768, 0, -32768, -s_raiz3_medios,
  -s_uno, -s_raiz3_medios, -32768, 0, 32768, s_raiz3_medios,
};

// El índice de giro en s_cos30 (0..11), o -1 si no es múltiplo de 30.
int s_indice(int giro) {
  int g = giro % 360;
  if (g < 0) g += 360;
  return g % 30 == 0 ? g / 30 : -1;
}

int32_t s_cos(int k) { return s_cos30[k]; }
int32_t s_sin(int k) { return s_cos30[(k + 9) % 12]; }   // sin(a) = cos(a - 90°)

int32_t s_abs(int32_t v) { return v < 0 ? -v : v; }

bool s_exacto(int k) { return k % 3 == 0; }   // 0, 90, 180 y 270

// El lado del lienzo (par) en el que cabe girado un lado a con el otro b: con el giro
// exacto, el que le toque; si no, la proyección de los dos redondeada hacia arriba, más
// 1 px a cada lado para lo que la mezcla deja en el borde.
int s_lado(int a, int b, int32_t ca, int32_t cb, bool exacto) {
  if (exacto) return ca != 0 ? a : b;
  const int64_t doble = static_cast<int64_t>(s_abs(ca)) * a + static_cast<int64_t>(s_abs(cb)) * b;
  const int64_t medio = (doble + 2 * s_uno - 1) / (2 * s_uno);   // hacia arriba
  return 2 * (static_cast<int>(medio) + 1);
}

}   // namespace

RectA8 giro_a8_tinta(const uint8_t *imagen, int ancho, int alto, int umbral) {
  RectA8 r;
  if (imagen == nullptr || ancho <= 0 || alto <= 0) return r;
  int izq = ancho, der = -1, arriba = alto, abajo = -1;
  for (int y = 0; y < alto; y++) {
    const uint8_t *fila = imagen + static_cast<size_t>(y) * ancho;
    for (int x = 0; x < ancho; x++) {
      if (fila[x] <= umbral) continue;
      if (x < izq) izq = x;
      if (x > der) der = x;
      if (y < arriba) arriba = y;
      if (y > abajo) abajo = y;
    }
  }
  if (der < 0) return r;
  r.hay = true;
  r.x = izq;
  r.y = arriba;
  r.ancho = der - izq + 1;
  r.alto = abajo - arriba + 1;
  return r;
}

RectA8 giro_a8_referencia(const uint8_t *imagen, int ancho, int alto) {
  RectA8 r = giro_a8_tinta(imagen, ancho, alto, 0);
  if (!r.hay) return r;
  r.ancho += r.ancho % 2;
  r.alto += r.alto % 2;
  return r;
}

bool giro_a8_sabe(int giro) { return s_indice(giro) >= 0; }

size_t giro_a8_trabajo(int ancho, int alto, int giro) {
  const int k = s_indice(giro);
  if (k < 0 || ancho <= 0 || alto <= 0) return 0;
  const bool exacto = s_exacto(k);
  const int an = s_lado(ancho, alto, s_cos(k), s_sin(k), exacto);
  const int al = s_lado(ancho, alto, s_sin(k), s_cos(k), exacto);
  return static_cast<size_t>(an) * static_cast<size_t>(al);
}

bool giro_a8_girar(const uint8_t *imagen, int ancho, int alto, const RectA8 &ref, int giro,
                   uint8_t *trabajo, size_t capacidad, CajaGiroA8 &caja) {
  caja = CajaGiroA8{};
  const int k = s_indice(giro);
  if (k < 0 || imagen == nullptr || trabajo == nullptr || !ref.hay || ref.ancho <= 0 ||
      ref.alto <= 0 || ref.ancho % 2 || ref.alto % 2) {
    return false;
  }
  const int32_t c = s_cos(k), s = s_sin(k);
  const bool exacto = s_exacto(k);
  const int W = ref.ancho, H = ref.alto;
  const int an = s_lado(W, H, c, s, exacto);   // el lienzo
  const int al = s_lado(W, H, s, c, exacto);
  if (static_cast<size_t>(an) * static_cast<size_t>(al) > capacidad) return false;

  // Un píxel de la referencia (fuera de ella o de la imagen, vacío).
  auto pixel = [&](int x, int y) -> int {
    if (x < 0 || y < 0 || x >= W || y >= H) return 0;
    const int ix = ref.x + x, iy = ref.y + y;
    if (ix >= ancho || iy >= alto) return 0;
    return imagen[static_cast<size_t>(iy) * ancho + ix];
  };

  // Cada píxel del lienzo, hacia atrás. Con el doble de las coordenadas todo es entero:
  // el centro del píxel (ox, oy) está en x2 = 2·ox + 1 - an (y lo mismo en y) respecto al
  // centro del lienzo; girado al revés, u = x·cos + y·sen y v = -x·sen + y·cos; y en la
  // referencia, con los centros de sus píxeles en 0, 1…, sx = u + (W - 1) / 2.
  for (int oy = 0; oy < al; oy++) {
    const int32_t y2 = 2 * oy + 1 - al;
    uint8_t *fila = trabajo + static_cast<size_t>(oy) * an;
    for (int ox = 0; ox < an; ox++) {
      const int32_t x2 = 2 * ox + 1 - an;
      // En 1/65536 de px (cabe en 32 bits: |x2|, |y2| < 1000).
      const int32_t sx = (x2 * c + y2 * s + (W - 1) * s_uno) >> 1;
      const int32_t sy = (-x2 * s + y2 * c + (H - 1) * s_uno) >> 1;
      // Hacia abajo también con negativos (>> es aritmético en C++20 y en GCC).
      const int ix = sx >> 16, iy = sy >> 16;
      const int fx = (sx >> 8) & 0xFF, fy = (sy >> 8) & 0xFF;
      const int a = pixel(ix, iy), b = pixel(ix + 1, iy);
      const int d = pixel(ix, iy + 1), e = pixel(ix + 1, iy + 1);
      const int32_t arriba = a * (256 - fx) + b * fx;
      const int32_t abajo = d * (256 - fx) + e * fx;
      int v = static_cast<int>((arriba * (256 - fy) + abajo * fy + 32768) >> 16);
      if (v <= GIRO_A8_TINTA_MIN) v = 0;
      fila[ox] = static_cast<uint8_t>(v);
    }
  }

  // Recortar a la tinta con lados pares, como recortar_a_tinta() del script: si sale
  // impar, se alarga 1 px por la derecha (o por abajo) o, si ya toca el borde, por el
  // otro lado. El lienzo es par, así que el centro del recorte cae en un píxel entero
  // respecto al del lienzo (la referencia girada).
  const RectA8 t = giro_a8_tinta(trabajo, an, al, 0);
  if (!t.hay) return false;
  int izq = t.x, der = t.x + t.ancho, arr = t.y, aba = t.y + t.alto;
  if ((der - izq) % 2) {
    if (der < an) der++;
    else izq--;
  }
  if ((aba - arr) % 2) {
    if (aba < al) aba++;
    else arr--;
  }
  caja.ancho = der - izq;
  caja.alto = aba - arr;
  caja.dx = (izq + der - an) / 2;
  caja.dy = (arr + aba - al) / 2;
  // El recorte, al principio del lienzo: cada fila va a un sitio anterior (o el mismo) al
  // suyo, así que se pueden mover en orden sin pisar lo que falta.
  for (int y = 0; y < caja.alto; y++) {
    memmove(trabajo + static_cast<size_t>(y) * caja.ancho,
            trabajo + static_cast<size_t>(arr + y) * an + izq, caja.ancho);
  }
  return true;
}
