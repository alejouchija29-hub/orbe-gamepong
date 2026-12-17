// prueba_giro_a8.cpp — Pruebas de ui/giro_a8 en el PC (paso 50.2): girar un texto
// compuesto (ui/texto_a8) y recortarlo a su tinta. A 0° sale lo mismo que entra; a 90, 180
// y 270°, los mismos píxeles recolocados (exacto); a 120 y 240° (bilineal), casi la misma
// tinta y con su centro en su sitio. Las cajas, pares. Se compila y ejecuta con
// pruebas/ejecutar.sh.
// Imprime el CRC32 de "VIDAS" girada 120°: la placa lo compara con el suyo (paso 50.3).

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "app/crc32.h"
#include "comprobar.h"
#include "medida_fuente.h"
#include "ui/giro_a8.h"
#include "ui/texto_a8.h"

struct Imagen {
  int ancho = 0, alto = 0;
  std::vector<uint8_t> px;
  int en(int x, int y) const {
    if (x < 0 || y < 0 || x >= ancho || y >= alto) return 0;
    return px[static_cast<size_t>(y) * ancho + x];
  }
};

static Imagen s_componer(const char *texto) {
  FuenteA8Pc f(montserrat_texto_14);
  const CajaTextoA8 c = texto_a8_caja(f, texto);
  Imagen i;
  i.ancho = c.ancho;
  i.alto = c.alto;
  i.px.assign(static_cast<size_t>(c.ancho) * c.alto, 0);
  COMPROBAR(texto_a8_componer(f, texto, c, i.px.data(), i.px.size()));
  return i;
}

// La suma del alfa y su centro (la media de las posiciones de los centros de los
// píxeles, pesada por su alfa), respecto a un origen.
struct Momentos {
  double suma = 0, cx = 0, cy = 0;
};
static Momentos s_momentos(const Imagen &i, double ox, double oy) {
  Momentos m;
  for (int y = 0; y < i.alto; y++) {
    for (int x = 0; x < i.ancho; x++) {
      const int a = i.en(x, y);
      m.suma += a;
      m.cx += a * (x + 0.5 - ox);
      m.cy += a * (y + 0.5 - oy);
    }
  }
  if (m.suma > 0) {
    m.cx /= m.suma;
    m.cy /= m.suma;
  }
  return m;
}

// Gira con giro_a8 y devuelve el recorte (y su caja).
static Imagen s_girar(const Imagen &e, const RectA8 &ref, int giro, CajaGiroA8 &caja) {
  const size_t n = giro_a8_trabajo(ref.ancho, ref.alto, giro);
  COMPROBAR(n > 0);
  std::vector<uint8_t> trabajo(n, 0x55);
  Imagen r;
  COMPROBAR(giro_a8_girar(e.px.data(), e.ancho, e.alto, ref, giro, trabajo.data(), n, caja));
  COMPROBAR(caja.ancho > 0 && caja.alto > 0 && caja.ancho % 2 == 0 && caja.alto % 2 == 0);
  r.ancho = caja.ancho;
  r.alto = caja.alto;
  r.px.assign(trabajo.begin(), trabajo.begin() + static_cast<long>(caja.ancho) * caja.alto);
  // Recortado a la tinta: algo en cada borde, salvo el píxel que se añade para que sea par.
  const RectA8 t = giro_a8_tinta(r.px.data(), r.ancho, r.alto, 0);
  COMPROBAR(t.hay && t.ancho >= r.ancho - 1 && t.alto >= r.alto - 1);
  // Sin el rastro de la mezcla.
  bool limpio = true;
  for (uint8_t p : r.px) limpio = limpio && (p == 0 || p > GIRO_A8_TINTA_MIN);
  COMPROBAR(limpio);
  return r;
}

static void s_comprobar(const char *texto, uint32_t *crc120 = nullptr) {
  const Imagen e = s_componer(texto);
  const RectA8 ref = giro_a8_referencia(e.px.data(), e.ancho, e.alto);
  const RectA8 tinta = giro_a8_tinta(e.px.data(), e.ancho, e.alto, 0);
  COMPROBAR(ref.hay && ref.ancho % 2 == 0 && ref.alto % 2 == 0);
  COMPROBAR(ref.x == tinta.x && ref.y == tinta.y && ref.ancho - tinta.ancho <= 1 &&
            ref.alto - tinta.alto <= 1 && ref.ancho >= tinta.ancho && ref.alto >= tinta.alto);
  // La referencia, como imagen (con el píxel de más vacío).
  Imagen r0;
  r0.ancho = ref.ancho;
  r0.alto = ref.alto;
  r0.px.resize(static_cast<size_t>(ref.ancho) * ref.alto);
  for (int y = 0; y < ref.alto; y++) {
    for (int x = 0; x < ref.ancho; x++) r0.px[static_cast<size_t>(y) * ref.ancho + x] =
        static_cast<uint8_t>(x < tinta.ancho && y < tinta.alto ? e.en(ref.x + x, ref.y + y) : 0);
  }
  const Momentos m0 = s_momentos(r0, ref.ancho / 2.0, ref.alto / 2.0);

  for (int giro : {0, 90, 120, 180, 240, 270}) {
    CajaGiroA8 caja;
    const Imagen g = s_girar(e, ref, giro, caja);
    const double rad = giro * 3.14159265358979323846 / 180.0;
    const double co = std::cos(rad), si = std::sin(rad);
    if (giro % 90 == 0) {
      // Exacto: cada píxel del recorte es el de la referencia girada (el centro del
      // recorte está en (dx, dy) de la referencia; el de un píxel, a medio px del suyo).
      const int k = giro / 90;
      const bool cruzado = k % 2 == 1;
      COMPROBAR(caja.ancho == (cruzado ? ref.alto : ref.ancho));
      COMPROBAR(caja.alto == (cruzado ? ref.ancho : ref.alto));
      bool igual = true;
      for (int y = 0; y < g.alto; y++) {
        for (int x = 0; x < g.ancho; x++) {
          // El centro del píxel, en doble, respecto a la referencia girada.
          const int x2 = 2 * x + 1 - g.ancho + 2 * caja.dx;
          const int y2 = 2 * y + 1 - g.alto + 2 * caja.dy;
          // Girado al revés (u = x·cos + y·sen, v = -x·sen + y·cos), con cos y sen enteros.
          const int c = static_cast<int>(std::lround(co)), s = static_cast<int>(std::lround(si));
          const int u2 = x2 * c + y2 * s, v2 = -x2 * s + y2 * c;
          const int px = (u2 + ref.ancho - 1) / 2, py = (v2 + ref.alto - 1) / 2;
          igual = igual && g.en(x, y) == r0.en(px, py);
        }
      }
      COMPROBAR(igual);
      COMPROBAR(s_momentos(g, 0, 0).suma == m0.suma);
      if (giro == 0) COMPROBAR(caja.dx == 0 && caja.dy == 0 && g.px == r0.px);
    } else {
      // Mezclando: casi la misma tinta (lo que se pierde es el rastro de 1 a 3) y su
      // centro donde cae el de la referencia girado, a 1 px como mucho.
      const Momentos m = s_momentos(g, g.ancho / 2.0 - caja.dx, g.alto / 2.0 - caja.dy);
      const double cx = m0.cx * co - m0.cy * si, cy = m0.cx * si + m0.cy * co;
      COMPROBAR(std::fabs(m.suma - m0.suma) <= 0.03 * m0.suma);
      COMPROBAR(std::hypot(m.cx - cx, m.cy - cy) <= 1.0);
      if (std::fabs(m.suma - m0.suma) > 0.03 * m0.suma ||
          std::hypot(m.cx - cx, m.cy - cy) > 1.0) {
        std::printf("  \"%s\" a %d: alfa %.0f de %.0f, centro a %.2f px\n", texto, giro,
                    m.suma, m0.suma, std::hypot(m.cx - cx, m.cy - cy));
      }
      if (giro == 120 && crc120 != nullptr) {
        *crc120 = crc32_sumar(0, g.px.data(), g.px.size());
        std::printf("prueba_giro_a8: \"%s\" a 120: %dx%d, (%d, %d), crc %08lx\n", texto,
                    caja.ancho, caja.alto, caja.dx, caja.dy,
                    static_cast<unsigned long>(*crc120));
      }
    }
  }
}

int main() {
  uint32_t crc = 0;
  s_comprobar("VIDAS", &crc);
  for (const char *t : {"LIFE", "VENENO", "POISON", "CMDR", "IMPUESTO", "TAX", "I", "-",
                        "WWWWWWWWWWWW", "MMMMMMMMMMMM", "Q,_[$@Q,_[$@", "A B"}) {
    s_comprobar(t);
  }

  // Lo que sabe girar: los múltiplos de 30 (también negativos o de más de una vuelta).
  COMPROBAR(giro_a8_sabe(0) && giro_a8_sabe(120) && giro_a8_sabe(330) && giro_a8_sabe(-90) &&
            giro_a8_sabe(480));
  COMPROBAR(!giro_a8_sabe(45) && !giro_a8_sabe(1));
  COMPROBAR(giro_a8_trabajo(10, 10, 45) == 0 && giro_a8_trabajo(0, 10, 90) == 0);
  COMPROBAR(giro_a8_trabajo(44, 10, 0) == 440 && giro_a8_trabajo(44, 10, 90) == 440);

  // Sin sitio, con un giro que no sabe o sin tinta: false.
  const Imagen e = s_componer("VIDAS");
  const RectA8 ref = giro_a8_referencia(e.px.data(), e.ancho, e.alto);
  std::vector<uint8_t> t(giro_a8_trabajo(ref.ancho, ref.alto, 120));
  CajaGiroA8 caja;
  COMPROBAR(!giro_a8_girar(e.px.data(), e.ancho, e.alto, ref, 120, t.data(), t.size() - 1, caja));
  COMPROBAR(!giro_a8_girar(e.px.data(), e.ancho, e.alto, ref, 45, t.data(), t.size(), caja));
  COMPROBAR(!giro_a8_girar(e.px.data(), e.ancho, e.alto, RectA8{}, 0, t.data(), t.size(), caja));
  RectA8 impar = ref;
  impar.ancho--;
  COMPROBAR(!giro_a8_girar(e.px.data(), e.ancho, e.alto, impar, 0, t.data(), t.size(), caja));
  const uint8_t vacia[4] = {0, 0, 0, 0};
  COMPROBAR(!giro_a8_referencia(vacia, 2, 2).hay);
  // Un solo píxel: la referencia, 2 × 2; girado 180°, el píxel pasa a la otra esquina.
  const uint8_t uno[1] = {200};
  const RectA8 r1 = giro_a8_referencia(uno, 1, 1);
  COMPROBAR(r1.hay && r1.ancho == 2 && r1.alto == 2);
  uint8_t t1[4];
  COMPROBAR(giro_a8_girar(uno, 1, 1, r1, 180, t1, sizeof t1, caja));
  COMPROBAR(caja.ancho == 2 && caja.alto == 2 && caja.dx == 0 && caja.dy == 0);
  COMPROBAR(t1[0] == 0 && t1[1] == 0 && t1[2] == 0 && t1[3] == 200);

  return comprobar_resumen("prueba_giro_a8");
}
