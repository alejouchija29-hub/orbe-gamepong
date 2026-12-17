// etiquetas_mesa.cpp — Las etiquetas de MESA de un juego (ver etiquetas_mesa.h), sin LVGL.

#include "etiquetas_mesa.h"

#include <string.h>

#include "../app/crc32.h"
#include "../recursos/mesa/mesa_medidas.h"
#include "giro_a8.h"

static_assert(ETIQUETAS_MESA_GIROS == MESA_GLIFOS_GIROS,
              "una imagen por cada giro de mesa_capsula_giro");

namespace {

constexpr size_t s_alinear = 4;   // LV_DRAW_BUF_ALIGN (lv_conf.h)

size_t s_alineado(size_t n) { return (n + s_alinear - 1) / s_alinear * s_alinear; }

// El texto del contador c ("" si no lo hay).
const char *s_texto(const DefinicionJuego &def, int c) {
  return juego_texto(def.contadores[c].etiqueta_mesa);
}

// La etiqueta de un contador anterior a c ya hecha con el mismo texto, o nullptr.
const EtiquetaMesa *s_igual(const DefinicionJuego &def, const EtiquetasMesa &e, int c) {
  const char *t = s_texto(def, c);
  for (int k = 0; k < c; k++) {
    if (e.e[k].hay && strcmp(s_texto(def, k), t) == 0) return &e.e[k];
  }
  return nullptr;
}

int s_contadores(const DefinicionJuego &def) {
  return def.n_contadores < CONTADORES_MAX ? def.n_contadores : CONTADORES_MAX;
}

// Las dos pasadas: sin bufer, solo cuenta los bytes; con él, escribe. Devuelve los bytes
// (0 si algo falla).
size_t s_recorrer(const DefinicionJuego &def, FuenteA8 &f, uint8_t *trabajo, size_t n_trabajo,
                  uint8_t *bufer, size_t n_bufer, EtiquetasMesa &e) {
  e = EtiquetasMesa{};
  if (trabajo == nullptr) return 0;
  size_t usado = 0;
  for (int c = 0; c < s_contadores(def); c++) {
    // Un texto que ya está: las mismas imágenes.
    const EtiquetaMesa *igual = s_igual(def, e, c);
    if (igual != nullptr) {
      e.e[c] = *igual;
      continue;
    }
    const char *texto = s_texto(def, c);
    const CajaTextoA8 caja = texto_a8_caja(f, texto);
    if (!caja.valida) continue;   // sin tinta (o sin glifos): sin etiqueta
    const size_t n0 = static_cast<size_t>(caja.ancho) * static_cast<size_t>(caja.alto);
    if (n0 > n_trabajo) return 0;
    if (!texto_a8_componer(f, texto, caja, trabajo, n_trabajo)) return 0;
    const RectA8 ref = giro_a8_referencia(trabajo, caja.ancho, caja.alto);
    if (!ref.hay) continue;
    EtiquetaMesa &et = e.e[c];
    et.tinta[0] = static_cast<int16_t>(ref.ancho * 16);
    et.tinta[1] = static_cast<int16_t>(ref.alto * 16);
    // El lienzo, detrás de la imagen compuesta.
    uint8_t *lienzo = trabajo + n0;
    const size_t n_lienzo = n_trabajo - n0;
    for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
      CajaGiroA8 g;
      if (!giro_a8_girar(trabajo, caja.ancho, caja.alto, ref, mesa_capsula_giro[k], lienzo,
                         n_lienzo, g)) {
        return 0;
      }
      const size_t n = static_cast<size_t>(g.ancho) * static_cast<size_t>(g.alto);
      const size_t hasta = s_alineado(usado + n);
      if (bufer != nullptr) {
        if (hasta > n_bufer) return 0;
        memcpy(bufer + usado, lienzo, n);
        memset(bufer + usado + n, 0, hasta - usado - n);
        ImagenEtiquetaMesa &im = et.giros[k];
        im.pixeles = bufer + usado;
        im.caja[0] = static_cast<int16_t>(g.ancho);
        im.caja[1] = static_cast<int16_t>(g.alto);
        im.caja[2] = static_cast<int16_t>(g.dx);
        im.caja[3] = static_cast<int16_t>(g.dy);
      }
      usado = hasta;
      e.imagenes++;
    }
    et.hay = true;
    e.textos++;
  }
  e.bytes = usado;
  return usado;
}

}   // namespace

size_t etiquetas_mesa_trabajo(const DefinicionJuego &def, FuenteA8 &f) {
  size_t mas = 0;
  for (int c = 0; c < s_contadores(def); c++) {
    const CajaTextoA8 caja = texto_a8_caja(f, s_texto(def, c));
    if (!caja.valida) continue;
    // La referencia es la tinta con lados pares: como mucho, la caja más 1 px.
    const int an = caja.ancho + 1, al = caja.alto + 1;
    size_t lienzo = 0;
    for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
      const size_t n = giro_a8_trabajo(an, al, mesa_capsula_giro[k]);
      if (n > lienzo) lienzo = n;
    }
    const size_t n = static_cast<size_t>(caja.ancho) * static_cast<size_t>(caja.alto) + lienzo;
    if (n > mas) mas = n;
  }
  return mas;
}

size_t etiquetas_mesa_bytes(const DefinicionJuego &def, FuenteA8 &f, uint8_t *trabajo,
                            size_t n_trabajo) {
  EtiquetasMesa e;
  return s_recorrer(def, f, trabajo, n_trabajo, nullptr, 0, e);
}

bool etiquetas_mesa_generar(const DefinicionJuego &def, FuenteA8 &f, uint8_t *trabajo,
                            size_t n_trabajo, uint8_t *bufer, size_t n_bufer,
                            EtiquetasMesa &e) {
  if (bufer == nullptr ||
      s_recorrer(def, f, trabajo, n_trabajo, bufer, n_bufer, e) == 0) {
    e = EtiquetasMesa{};
    return false;
  }
  e.crc = crc32_sumar(0, bufer, e.bytes);
  return true;
}

const EtiquetaMesa *etiquetas_mesa_de(const EtiquetasMesa &e, int indice) {
  if (indice < 0 || indice >= CONTADORES_MAX) return nullptr;
  const EtiquetaMesa &et = e.e[indice];
  return et.hay ? &et : nullptr;
}
