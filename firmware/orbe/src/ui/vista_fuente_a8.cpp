// vista_fuente_a8.cpp — Ver vista_fuente_a8.h.

#include "vista_fuente_a8.h"

#include <string.h>

#include "giro_a8.h"

FuenteA8Lvgl::FuenteA8Lvgl(const lv_font_t &f) : fuente_(&f) {
  listo_ = lv_draw_buf_init(&bufer_, LADO_MAX, LADO_MAX, LV_COLOR_FORMAT_A8, 0, datos_,
                            sizeof datos_) == LV_RESULT_OK;
}

// El glifo de letra en la fuente f, con los píxeles (si pixeles) en bufer, de lado × lado.
static bool s_glifo(const lv_font_t &f, lv_draw_buf_t &bufer, bool listo, int lado,
                    uint32_t letra, uint32_t siguiente, bool pixeles, GlifoA8 &g) {
  g = GlifoA8{};
  lv_font_glyph_dsc_t d;
  // false (o un "placeholder") si la fuente no tiene la letra.
  if (!lv_font_get_glyph_dsc(&f, &d, letra, siguiente) || d.is_placeholder) {
    return false;
  }
  g.avance = d.adv_w;
  g.ancho = d.box_w;
  g.alto = d.box_h;
  g.ofs_x = d.ofs_x;
  g.ofs_y = d.ofs_y;
  if (!pixeles || g.ancho == 0 || g.alto == 0) return true;
  if (!listo || g.ancho > lado || g.alto > lado) return false;
  // Con una fuente de lv_font_conv (lv_font_fmt_txt.c), LVGL pasa el glifo a A8 (de 4 bpp,
  // con su opa4_table: el alfa × 17) en el búfer, fila a fila y sin huecos (con
  // LV_DRAW_BUF_STRIDE_ALIGN 1, el stride de A8 es el ancho), y devuelve el búfer.
  d.req_raw_bitmap = 0;
  const void *r = lv_font_get_glyph_bitmap(&d, &bufer);
  lv_font_glyph_release_draw_data(&d);
  if (r != &bufer) return false;
  g.pixeles = bufer.data;
  return true;
}

bool FuenteA8Lvgl::glifo(uint32_t letra, uint32_t siguiente, bool pixeles, GlifoA8 &g) {
  return s_glifo(*fuente_, bufer_, listo_, LADO_MAX, letra, siguiente, pixeles, g);
}

FuenteA8Grande::FuenteA8Grande(uint8_t *bufer, size_t n, int lado) : lado_(lado) {
  listo_ = bufer != nullptr && lado > 0 &&
           lv_draw_buf_init(&bufer_, lado, lado, LV_COLOR_FORMAT_A8, 0, bufer, n) == LV_RESULT_OK;
}

bool FuenteA8Grande::glifo(uint32_t letra, uint32_t siguiente, bool pixeles, GlifoA8 &g) {
  if (fuente_ == nullptr) return false;
  return s_glifo(*fuente_, bufer_, listo_, lado_, letra, siguiente, pixeles, g);
}

bool vista_componer_girado(const lv_font_t &f, const char *texto, int giro, int ancho_max,
                           int alto_max, uint8_t *trabajo, size_t n_trabajo, uint8_t *destino,
                           size_t n, lv_image_dsc_t &d, int16_t caja[2]) {
  if (trabajo == nullptr || destino == nullptr || texto == nullptr || texto[0] == '\0') return false;
  FuenteA8Lvgl fuente(f);
  const CajaTextoA8 c = texto_a8_caja(fuente, texto);
  if (!c.valida || c.ancho > ancho_max || c.alto > alto_max) return false;
  const size_t n_texto = static_cast<size_t>(ancho_max) * static_cast<size_t>(alto_max);
  if (n_trabajo < n_texto) return false;
  if (!texto_a8_componer(fuente, texto, c, trabajo, n_texto)) return false;
  const RectA8 ref = giro_a8_referencia(trabajo, c.ancho, c.alto);
  CajaGiroA8 g;
  uint8_t *giro_trabajo = trabajo + n_texto;
  if (!giro_a8_girar(trabajo, c.ancho, c.alto, ref, giro, giro_trabajo, n_trabajo - n_texto, g)) {
    return false;
  }
  const size_t bytes = static_cast<size_t>(g.ancho) * static_cast<size_t>(g.alto);
  if (bytes > n) return false;
  memcpy(destino, giro_trabajo, bytes);
  d = lv_image_dsc_t{};
  d.header.magic = LV_IMAGE_HEADER_MAGIC;
  d.header.cf = LV_COLOR_FORMAT_A8;
  d.header.w = static_cast<uint32_t>(g.ancho);
  d.header.h = static_cast<uint32_t>(g.alto);
  d.header.stride = static_cast<uint32_t>(g.ancho);
  d.data_size = static_cast<uint32_t>(bytes);
  d.data = destino;
  caja[0] = static_cast<int16_t>(g.dx);
  caja[1] = static_cast<int16_t>(g.dy);
  return true;
}
