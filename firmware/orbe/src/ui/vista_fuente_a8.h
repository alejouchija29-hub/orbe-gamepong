// vista_fuente_a8.h — La FuenteA8 de la placa (paso 50.1): los glifos de una fuente de
// LVGL para ui/texto_a8, con la API pública de LVGL 9.6 (lv_font_get_glyph_dsc() y
// lv_font_get_glyph_bitmap(), la misma que usa lv_draw_label para pintar una etiqueta).
// Así el texto que se compone en la placa es el mismo que pinta una etiqueta de LVGL, y
// el mismo que compone el PC con pruebas/medida_fuente (las mismas tablas de las fuentes).
// Los píxeles del glifo los deja LVGL en un búfer propio (un lv_draw_buf_t sobre un array
// del objeto): sin pedir nada a la memoria de LVGL (LV_MEM_SIZE). Va con LVGL: solo lo usa
// el .ino, mientras compone las etiquetas de MESA al arrancar (desde setup(), nunca desde
// otra tarea).

#pragma once

#include <lvgl.h>
#include "texto_a8.h"

// Compone texto en la fuente f (una caja de ancho_max × alto_max px como mucho), lo gira giro
// grados (ui/giro_a8) y deja la imagen recortada en destino (de n bytes), con su descriptor A8 en
// d y dónde cae su centro respecto a la referencia del texto en caja (dx, dy). trabajo (de
// n_trabajo bytes) lleva el texto (ancho_max × alto_max) y, detrás, el giro. false si no se
// puede (sin búferes, sin glifos o sin sitio): quien la llama pinta el texto derecho. La usa la
// mesa ("Tn" en el círculo del centro, paso 59), desde loop(); el menú radial la usó para el
// nombre y la batería hasta el retoque del paso 59, en que pasó a ir siempre derecho.
bool vista_componer_girado(const lv_font_t &f, const char *texto, int giro, int ancho_max,
                           int alto_max, uint8_t *trabajo, size_t n_trabajo, uint8_t *destino,
                           size_t n, lv_image_dsc_t &d, int16_t caja[2]);

class FuenteA8Lvgl final : public FuenteA8 {
public:
  explicit FuenteA8Lvgl(const lv_font_t &f);
  int alto_linea() const override { return fuente_->line_height; }
  int base() const override { return fuente_->base_line; }
  bool glifo(uint32_t letra, uint32_t siguiente, bool pixeles, GlifoA8 &g) override;

private:
  // El glifo más grande que admite: los de montserrat_texto_14 miden menos de 20 × 20
  // (y los de la 24, menos de 32 × 32). Uno mayor da false: no se compone.
  static constexpr int LADO_MAX = 40;
  const lv_font_t *fuente_;
  lv_draw_buf_t bufer_ = {};
  bool listo_ = false;
  // Con LV_DRAW_BUF_ALIGN de sobra: lv_draw_buf_init() alinea el principio de los datos.
  uint8_t datos_[LADO_MAX * LADO_MAX + LV_DRAW_BUF_ALIGN];
};

// La FuenteA8 de imprimir (0.83.0, ui/linea_impresa): la misma, con glifos de hasta lado × lado
// (los de la 60 miden unos 80 px) en un búfer de fuera (en la PSRAM, de lado × lado +
// LV_DRAW_BUF_ALIGN bytes) y la fuente cambiable (usar()), para pintar las líneas de una copia
// con una sola. La usa el .ino al imprimir, desde loop().
class FuenteA8Grande final : public FuenteA8 {
public:
  FuenteA8Grande(uint8_t *bufer, size_t n, int lado);
  void usar(const lv_font_t &f) { fuente_ = &f; }
  int alto_linea() const override { return fuente_ != nullptr ? fuente_->line_height : 0; }
  int base() const override { return fuente_ != nullptr ? fuente_->base_line : 0; }
  bool glifo(uint32_t letra, uint32_t siguiente, bool pixeles, GlifoA8 &g) override;

private:
  const lv_font_t *fuente_ = nullptr;
  lv_draw_buf_t bufer_ = {};
  bool listo_ = false;
  int lado_ = 0;
};
