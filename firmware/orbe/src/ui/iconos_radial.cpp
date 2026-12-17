// iconos_radial.cpp — El aviso de la batería del centro ya girado (ver iconos_radial.h), sin LVGL.

#include "iconos_radial.h"

#include <string.h>

#include "../app/crc32.h"
#include "../recursos/mesa/mesa_medidas.h"
#include "../recursos/radial/radial_iconos.h"
#include "giro_a8.h"

static_assert(RADIAL_ALERTA_LADO_GEN % 2 == 0, "el centro del aviso, entre dos píxeles");

namespace {

constexpr size_t s_alinear = 4;   // LV_DRAW_BUF_ALIGN (lv_conf.h)

size_t s_alineado(size_t n) { return (n + s_alinear - 1) / s_alinear * s_alinear; }

// Gira el aviso a los giros 1..5 y los apunta en e (con bufer) o solo cuenta.
size_t s_recorrer(uint8_t *trabajo, size_t n_trabajo, uint8_t *bufer, size_t n_bufer,
                  IconosRadial &e) {
  e = IconosRadial{};
  if (trabajo == nullptr) return 0;
  const int lado = RADIAL_ALERTA_LADO_GEN;
  RectA8 ref;
  ref.hay = true;
  ref.ancho = lado;
  ref.alto = lado;
  size_t usado = 0;
  for (int g = 1; g < ICONOS_CENTRO_GIROS; g++) {
    CajaGiroA8 caja;
    if (!giro_a8_girar(radial_alerta_a8, lado, lado, ref, mesa_capsula_giro[g], trabajo,
                       n_trabajo, caja)) {
      return 0;
    }
    const size_t n = static_cast<size_t>(caja.ancho) * static_cast<size_t>(caja.alto);
    const size_t hasta = s_alineado(usado + n);
    if (bufer != nullptr) {
      if (hasta > n_bufer) return 0;
      memcpy(bufer + usado, trabajo, n);
      memset(bufer + usado + n, 0, hasta - usado - n);
      ImagenIconoCentro &im = e.alerta[g];
      im.pixeles = bufer + usado;
      im.caja[0] = static_cast<int16_t>(caja.ancho);
      im.caja[1] = static_cast<int16_t>(caja.alto);
      im.caja[2] = static_cast<int16_t>(caja.dx);
      im.caja[3] = static_cast<int16_t>(caja.dy);
    }
    usado = hasta;
    e.imagenes++;
  }
  e.iconos = 1;
  e.bytes = usado;
  return usado;
}

}   // namespace

size_t iconos_radial_trabajo() {
  size_t mas = 0;
  for (int g = 0; g < ICONOS_CENTRO_GIROS; g++) {
    const size_t n = giro_a8_trabajo(RADIAL_ALERTA_LADO_GEN, RADIAL_ALERTA_LADO_GEN,
                                     mesa_capsula_giro[g]);
    if (n > mas) mas = n;
  }
  return mas;
}

size_t iconos_radial_bytes(uint8_t *trabajo, size_t n_trabajo) {
  IconosRadial e;
  return s_recorrer(trabajo, n_trabajo, nullptr, 0, e);
}

bool iconos_radial_generar(uint8_t *trabajo, size_t n_trabajo, uint8_t *bufer, size_t n_bufer,
                           IconosRadial &e) {
  if (bufer == nullptr || s_recorrer(trabajo, n_trabajo, bufer, n_bufer, e) == 0) {
    e = IconosRadial{};
    return false;
  }
  e.crc = crc32_sumar(0, bufer, e.bytes);
  return true;
}

const ImagenIconoCentro *iconos_radial_alerta(const IconosRadial &e, int g) {
  if (g < 1 || g >= ICONOS_CENTRO_GIROS) return nullptr;
  return e.alerta[g].pixeles != nullptr ? &e.alerta[g] : nullptr;
}
