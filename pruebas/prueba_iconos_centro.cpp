// prueba_iconos_centro.cpp — Pruebas de ui/iconos_centro en el PC, sin framework: los iconos
// del centro de la mesa (paso 55) girados como en la placa. Con 0, 90, 180 y 270° son el icono
// con sus píxeles permutados (exactos); con 120 y 240, su tinta sigue dentro del círculo; un
// icono desconocido no tiene imagen; dos contadores con el mismo icono comparten las suyas.
// Y con Magic imprime lo mismo que la línea "CENTRO:" del Serial de la placa (sin el tiempo),
// para compararla. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>
#include <vector>

#include "recursos/centro/centro_iconos.h"
#include "recursos/mesa/mesa_medidas.h"
#include "ui/giro_a8.h"
#include "ui/iconos_centro.h"
#include "ui/iconos_marcas.h"
#include "recursos/marcas/marcas_iconos.h"

#include "comprobar.h"
#include "juego_magic.h"

static constexpr int LADO = CENTRO_ICONO_LADO_GEN;

// Los iconos de def, como en la placa (las dos pasadas).
static bool s_generar(const DefinicionJuego &def, IconosCentro &e, std::vector<uint8_t> &bufer) {
  std::vector<uint8_t> trabajo(iconos_centro_trabajo());
  bufer.resize(iconos_centro_bytes(def, trabajo.data(), trabajo.size()));
  return iconos_centro_generar(def, trabajo.data(), trabajo.size(), bufer.data(), bufer.size(),
                               e);
}

// El píxel (x, y) del marco de 26 × 26 centrado en el icono, sacado de la imagen girada (0
// fuera de su recorte).
static int s_pixel(const ImagenIconoCentro &im, int x, int y) {
  const int x0 = LADO / 2 + im.caja[2] - im.caja[0] / 2;
  const int y0 = LADO / 2 + im.caja[3] - im.caja[1] / 2;
  const int i = x - x0, j = y - y0;
  if (i < 0 || j < 0 || i >= im.caja[0] || j >= im.caja[1]) return 0;
  return im.pixeles[j * im.caja[0] + i];
}

// Los giros exactos: cada píxel del icono, donde lo lleva el giro (en el sentido de las agujas,
// con y hacia abajo, alrededor del centro del cuadrado), y nada fuera de ahí.
static void prueba_exactos(const IconoCentro &ic, int k) {
  const uint8_t *src = centro_iconos_a8[k];
  for (int g = 0; g < ICONOS_CENTRO_GIROS; g++) {
    const int giro = mesa_capsula_giro[g];
    const ImagenIconoCentro &im = ic.giros[g];
    COMPROBAR(im.pixeles != nullptr && im.caja[0] > 0 && im.caja[1] > 0);
    COMPROBAR(im.caja[0] % 2 == 0 && im.caja[1] % 2 == 0);
    if (giro % 90 != 0) {
      // 120 y 240: la tinta, a r <= CENTRO_ICONO_RADIO_MAX_GEN (con 1 px de la mezcla).
      for (int j = 0; j < im.caja[1]; j++) {
        for (int i = 0; i < im.caja[0]; i++) {
          if (im.pixeles[j * im.caja[0] + i] == 0) continue;
          const double x = im.caja[2] - im.caja[0] / 2.0 + i + 0.5;
          const double y = im.caja[3] - im.caja[1] / 2.0 + j + 0.5;
          COMPROBAR(std::hypot(x, y) <= CENTRO_ICONO_RADIO_MAX_GEN + 1.0);
        }
      }
      continue;
    }
    const double r = giro * 3.14159265358979 / 180;
    const int c = static_cast<int>(std::lround(std::cos(r)));
    const int s = static_cast<int>(std::lround(std::sin(r)));
    bool igual_todo = true;
    for (int y = 0; y < LADO; y++) {
      for (int x = 0; x < LADO; x++) {
        // El centro del píxel respecto al del icono, en medios píxeles.
        const int u = 2 * x + 1 - LADO, v = 2 * y + 1 - LADO;
        const int gu = u * c - v * s, gv = u * s + v * c;
        const int gx = (gu + LADO - 1) / 2, gy = (gv + LADO - 1) / 2;
        // Lo que no pasa de GIRO_A8_TINTA_MIN (el rastro del antialias) sale a 0.
        const int a = src[y * LADO + x];
        igual_todo = igual_todo && s_pixel(im, gx, gy) == (a <= GIRO_A8_TINTA_MIN ? 0 : a);
      }
    }
    COMPROBAR(igual_todo);
    if (!igual_todo) std::printf("  el icono %d a %d no es el exacto\n", k, giro);
  }
}

static void prueba_todos() {
  // Un juego de cuatro contadores con cada icono del catálogo, de 4 en 4.
  for (int k0 = 0; k0 < CENTRO_ICONOS_N; k0 += 4) {
    DefinicionJuego def = juego_magic();
    def.n_marcadores = 0;   // solo los contadores (los estados, en prueba_magic)
    for (int c = 0; c < def.n_contadores; c++) {
      def.contadores[c].icono = centro_icono_nombre[(k0 + c) % CENTRO_ICONOS_N];
    }
    IconosCentro e;
    std::vector<uint8_t> b;
    COMPROBAR(s_generar(def, e, b));
    COMPROBAR(e.iconos == def.n_contadores && e.imagenes == def.n_contadores * ICONOS_CENTRO_GIROS);
    for (int c = 0; c < def.n_contadores; c++) {
      const IconoCentro *ic = iconos_centro_de(e, c);
      COMPROBAR(ic != nullptr);
      if (ic != nullptr) prueba_exactos(*ic, (k0 + c) % CENTRO_ICONOS_N);
    }
  }
}

// Un icono desconocido, sin imagen (el centro va vacío); dos iguales, las mismas imágenes.
static void prueba_raros() {
  DefinicionJuego def = juego_magic();
  def.n_marcadores = 0;
  def.contadores[0].icono = "nada";
  def.contadores[1].icono = def.contadores[2].icono;
  IconosCentro e;
  std::vector<uint8_t> b;
  COMPROBAR(s_generar(def, e, b));
  COMPROBAR(iconos_centro_de(e, 0) == nullptr);
  COMPROBAR(iconos_centro_de(e, 1) != nullptr && iconos_centro_de(e, 2) != nullptr);
  COMPROBAR(iconos_centro_de(e, 1)->giros[0].pixeles == iconos_centro_de(e, 2)->giros[0].pixeles);
  COMPROBAR(e.iconos == def.n_contadores - 2);
  COMPROBAR(iconos_centro_de(e, -1) == nullptr && iconos_centro_de(e, CONTADORES_MAX) == nullptr);
  COMPROBAR(iconos_centro_indice(nullptr) == -1 && iconos_centro_indice("heart") == 0);
  // Sin búfer, o pequeño, falla y no deja nada.
  std::vector<uint8_t> t(iconos_centro_trabajo());
  IconosCentro f;
  COMPROBAR(!iconos_centro_generar(juego_magic(), t.data(), t.size(), nullptr, 0, f));
  uint8_t poco[16];
  COMPROBAR(!iconos_centro_generar(juego_magic(), t.data(), t.size(), poco, sizeof poco, f));
  COMPROBAR(f.iconos == 0 && iconos_centro_de(f, 0) == nullptr);
}

// Magic: la línea del Serial de la placa ("CENTRO: …"), sin el tiempo, para comparar.
static void prueba_magic() {
  IconosCentro e;
  std::vector<uint8_t> b;
  COMPROBAR(s_generar(juego_magic(), e, b));
  // Dos generaciones, los mismos bytes.
  IconosCentro e2;
  std::vector<uint8_t> b2;
  COMPROBAR(s_generar(juego_magic(), e2, b2) && e2.crc == e.crc && b2 == b);
  // Paso 70.4: los 4 de los contadores y los 2 de DIA Y NOCHE (el sol y la luna), detrás.
  COMPROBAR(e.iconos == 6 && e.imagenes == 6 * ICONOS_CENTRO_GIROS);
  const IconoCentro *dia = iconos_centro_de(e, iconos_centro_estado(2, 0));
  const IconoCentro *noche = iconos_centro_de(e, iconos_centro_estado(2, 1));
  COMPROBAR(dia != nullptr && noche != nullptr && dia->giros[0].pixeles != noche->giros[0].pixeles);
  if (dia != nullptr) prueba_exactos(*dia, iconos_centro_indice("sun"));
  COMPROBAR(iconos_centro_de(e, iconos_centro_estado(2, 2)) == nullptr);   // solo hay dos
  COMPROBAR(iconos_centro_de(e, iconos_centro_estado(0, 0)) == nullptr);   // una marca
  COMPROBAR(iconos_centro_estado(4, 0) == -1 && iconos_centro_estado(0, 4) == -1);
  std::printf("prueba_iconos_centro: CENTRO: %d iconos, %d imágenes, %u bytes, crc %08lx"
              " (trabajo %u bytes)\n",
              e.iconos, e.imagenes, static_cast<unsigned>(e.bytes),
              static_cast<unsigned long>(e.crc), static_cast<unsigned>(iconos_centro_trabajo()));
}

// Paso 70.7: las marcas de Magic (MONARCA, INICIATIVA y BENDICION; DIA Y NOCHE es un estado, sin
// imagen): 3 iconos en los 6 giros, la de 0° exacta, y la línea "MARCAS:" de la placa.
static void prueba_marcas() {
  const DefinicionJuego &d = juego_magic();
  COMPROBAR(iconos_marcas_por_jugador(d) == 3);
  std::vector<uint8_t> t(iconos_marcas_trabajo());
  const size_t n = iconos_marcas_bytes(d, t.data(), t.size());
  std::vector<uint8_t> b(n);
  IconosMarcas e;
  COMPROBAR(n > 0 && iconos_marcas_generar(d, t.data(), t.size(), b.data(), b.size(), e));
  COMPROBAR(e.iconos == 3 && e.imagenes == 3 * ICONOS_CENTRO_GIROS && e.bytes == n);
  COMPROBAR(iconos_marcas_de(e, 2) == nullptr && iconos_marcas_de(e, 0) != nullptr);
  const IconoCentro *m = iconos_marcas_de(e, 0);
  // A 0°, el de la flash tal cual (recortado a su caja, centrada).
  COMPROBAR(m != nullptr && m->giros[0].caja[0] <= MARCAS_LADO_GRANDE_GEN &&
            m->giros[0].caja[1] <= MARCAS_LADO_GRANDE_GEN);
  // Dos marcadores con el mismo icono comparten imágenes.
  DefinicionJuego dos = d;
  dos.marcadores[1].icono = dos.marcadores[0].icono;
  IconosMarcas f;
  std::vector<uint8_t> b2(iconos_marcas_bytes(dos, t.data(), t.size()));
  COMPROBAR(iconos_marcas_generar(dos, t.data(), t.size(), b2.data(), b2.size(), f));
  COMPROBAR(f.iconos == 2 && f.m[0].giros[3].pixeles == f.m[1].giros[3].pixeles);
  // Sin marcadores, nada.
  DefinicionJuego sin = d;
  sin.n_marcadores = 0;
  COMPROBAR(iconos_marcas_bytes(sin, t.data(), t.size()) == 0 && iconos_marcas_por_jugador(sin) == 0);
  std::printf("prueba_iconos_centro: MARCAS: %d iconos, %d imágenes, %u bytes, crc %08lx, %d por"
              " jugador (trabajo %u bytes)\n", e.iconos, e.imagenes, static_cast<unsigned>(e.bytes),
              static_cast<unsigned long>(e.crc), iconos_marcas_por_jugador(d),
              static_cast<unsigned>(t.size()));
}

int main() {
  prueba_marcas();
  prueba_todos();
  prueba_raros();
  prueba_magic();
  return comprobar_resumen("prueba_iconos_centro");
}
