// iconos_marcas.cpp — Los iconos de las marcas ya girados (ver iconos_marcas.h), sin LVGL.

#include "iconos_marcas.h"

#include <string.h>

#include "../app/crc32.h"
#include "../recursos/centro/centro_medidas.h"
#include "../recursos/marcas/marcas_iconos.h"
#include "../recursos/mesa/mesa_medidas.h"
#include "giro_a8.h"

static_assert(MARCAS_ICONOS_N == CENTRO_ICONOS_N, "los de las marcas, en el orden de los del centro");
static_assert(MARCAS_LADO_GRANDE_GEN % 2 == 0, "el centro del icono, entre dos píxeles");

namespace {

constexpr size_t s_alinear = 4;   // LV_DRAW_BUF_ALIGN (lv_conf.h)
constexpr int s_lado = MARCAS_LADO_GRANDE_GEN;

size_t s_alineado(size_t n) { return (n + s_alinear - 1) / s_alinear * s_alinear; }

// El índice del icono del marcador m (una marca o un sí/no) en marcas_grandes_a8, o -1.
int s_icono(const DefinicionJuego &def, int m) {
  if (m >= def.n_marcadores || def.marcadores[m].tipo == TipoMarcador::Estado) return -1;
  return iconos_centro_indice(def.marcadores[m].icono);
}

size_t s_recorrer(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo, uint8_t *bufer,
                  size_t n_bufer, IconosMarcas &e) {
  e = IconosMarcas{};
  if (trabajo == nullptr) return 0;
  RectA8 ref;
  ref.hay = true;
  ref.ancho = s_lado;
  ref.alto = s_lado;
  size_t usado = 0;
  for (int m = 0; m < MARCADORES_MAX; m++) {
    const int k = s_icono(def, m);
    if (k < 0) continue;
    bool repetido = false;
    for (int o = 0; o < m && !repetido; o++) {
      if (e.m[o].hay && s_icono(def, o) == k) {
        e.m[m] = e.m[o];
        repetido = true;
      }
    }
    if (repetido) continue;
    IconoCentro &ic = e.m[m];
    for (int g = 0; g < ICONOS_CENTRO_GIROS; g++) {
      CajaGiroA8 caja;
      if (!giro_a8_girar(marcas_grandes_a8[k], s_lado, s_lado, ref, mesa_capsula_giro[g], trabajo,
                         n_trabajo, caja)) {
        return 0;
      }
      const size_t n = static_cast<size_t>(caja.ancho) * static_cast<size_t>(caja.alto);
      const size_t hasta = s_alineado(usado + n);
      if (bufer != nullptr) {
        if (hasta > n_bufer) return 0;
        memcpy(bufer + usado, trabajo, n);
        memset(bufer + usado + n, 0, hasta - usado - n);
        ImagenIconoCentro &im = ic.giros[g];
        im.pixeles = bufer + usado;
        im.caja[0] = static_cast<int16_t>(caja.ancho);
        im.caja[1] = static_cast<int16_t>(caja.alto);
        im.caja[2] = static_cast<int16_t>(caja.dx);
        im.caja[3] = static_cast<int16_t>(caja.dy);
      }
      usado = hasta;
      e.imagenes++;
    }
    ic.hay = true;
    e.iconos++;
  }
  e.bytes = usado;
  return usado;
}

}  // namespace

size_t iconos_marcas_trabajo() {
  size_t mas = 0;
  for (int g = 0; g < ICONOS_CENTRO_GIROS; g++) {
    const size_t n = giro_a8_trabajo(s_lado, s_lado, mesa_capsula_giro[g]);
    if (n > mas) mas = n;
  }
  return mas;
}

size_t iconos_marcas_bytes(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo) {
  IconosMarcas e;
  return s_recorrer(def, trabajo, n_trabajo, nullptr, 0, e);
}

bool iconos_marcas_generar(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo,
                           uint8_t *bufer, size_t n_bufer, IconosMarcas &e) {
  if (bufer == nullptr || s_recorrer(def, trabajo, n_trabajo, bufer, n_bufer, e) == 0) {
    e = IconosMarcas{};
    return false;
  }
  e.crc = crc32_sumar(0, bufer, e.bytes);
  return true;
}

const IconoCentro *iconos_marcas_de(const IconosMarcas &e, int m) {
  if (m < 0 || m >= MARCADORES_MAX) return nullptr;
  return e.m[m].hay ? &e.m[m] : nullptr;
}

int iconos_marcas_por_jugador(const DefinicionJuego &def) {
  int n = 0;
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    n += def.marcadores[m].tipo != TipoMarcador::Estado;
  }
  return n;
}
