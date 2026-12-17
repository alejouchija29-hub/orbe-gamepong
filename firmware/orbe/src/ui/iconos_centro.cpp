// iconos_centro.cpp — Los iconos del centro de la mesa ya girados (ver iconos_centro.h), sin
// LVGL.

#include "iconos_centro.h"

#include <string.h>

#include "../app/crc32.h"
#include "../recursos/centro/centro_iconos.h"
#include "../recursos/mesa/mesa_medidas.h"
#include "giro_a8.h"

static_assert(ICONOS_CENTRO_GIROS == MESA_GLIFOS_GIROS,
              "una imagen por cada giro de mesa_capsula_giro");
static_assert(CENTRO_ICONO_LADO_GEN % 2 == 0, "el centro del icono, entre dos píxeles");

namespace {

constexpr size_t s_alinear = 4;   // LV_DRAW_BUF_ALIGN (lv_conf.h)
constexpr int s_lado = CENTRO_ICONO_LADO_GEN;

size_t s_alineado(size_t n) { return (n + s_alinear - 1) / s_alinear * s_alinear; }

// El nombre del icono de la entrada i: el del contador i o (paso 70) el del valor de un estado;
// nullptr si no hay.
const char *s_nombre(const DefinicionJuego &def, int i) {
  if (i < CONTADORES_MAX) return i < def.n_contadores ? def.contadores[i].icono : nullptr;
  const int m = (i - CONTADORES_MAX) / MARCADOR_VALORES_MAX;
  const int v = (i - CONTADORES_MAX) % MARCADOR_VALORES_MAX;
  if (m >= def.n_marcadores || def.marcadores[m].tipo != TipoMarcador::Estado ||
      v >= def.marcadores[m].n_valores) {
    return nullptr;
  }
  return def.marcadores[m].valores[v].icono;
}

// La referencia: el cuadrado entero (su centro, el geométrico).
RectA8 s_referencia() {
  RectA8 r;
  r.hay = true;
  r.ancho = s_lado;
  r.alto = s_lado;
  return r;
}

// Las dos pasadas: sin bufer, solo cuenta los bytes; con él, escribe. Devuelve los bytes (0 si
// algo falla).
size_t s_recorrer(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo,
                  uint8_t *bufer, size_t n_bufer, IconosCentro &e) {
  e = IconosCentro{};
  if (trabajo == nullptr) return 0;
  size_t usado = 0;
  for (int c = 0; c < ICONOS_CENTRO_ENTRADAS; c++) {
    const int k = iconos_centro_indice(s_nombre(def, c));
    if (k < 0) continue;   // un icono desconocido (aspecto_validar lo avisa): sin imagen
    // Un icono que ya está: las mismas imágenes.
    bool repetido = false;
    for (int o = 0; o < c && !repetido; o++) {
      if (e.c[o].hay && iconos_centro_indice(s_nombre(def, o)) == k) {
        e.c[c] = e.c[o];
        repetido = true;
      }
    }
    if (repetido) continue;
    IconoCentro &ic = e.c[c];
    for (int g = 0; g < ICONOS_CENTRO_GIROS; g++) {
      CajaGiroA8 caja;
      if (!giro_a8_girar(centro_iconos_a8[k], s_lado, s_lado, s_referencia(),
                         mesa_capsula_giro[g], trabajo, n_trabajo, caja)) {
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

}   // namespace

int iconos_centro_indice(const char *nombre) {
  if (nombre == nullptr) return -1;
  for (int k = 0; k < CENTRO_ICONOS_N; k++) {
    if (strcmp(centro_icono_nombre[k], nombre) == 0) return k;
  }
  return -1;
}

size_t iconos_centro_trabajo() {
  size_t mas = 0;
  for (int g = 0; g < ICONOS_CENTRO_GIROS; g++) {
    const size_t n = giro_a8_trabajo(s_lado, s_lado, mesa_capsula_giro[g]);
    if (n > mas) mas = n;
  }
  return mas;
}

size_t iconos_centro_bytes(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo) {
  IconosCentro e;
  return s_recorrer(def, trabajo, n_trabajo, nullptr, 0, e);
}

bool iconos_centro_generar(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo,
                           uint8_t *bufer, size_t n_bufer, IconosCentro &e) {
  if (bufer == nullptr || s_recorrer(def, trabajo, n_trabajo, bufer, n_bufer, e) == 0) {
    e = IconosCentro{};
    return false;
  }
  e.crc = crc32_sumar(0, bufer, e.bytes);
  return true;
}

const IconoCentro *iconos_centro_de(const IconosCentro &e, int indice) {
  if (indice < 0 || indice >= ICONOS_CENTRO_ENTRADAS) return nullptr;
  return e.c[indice].hay ? &e.c[indice] : nullptr;
}
