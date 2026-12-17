// medida_fuente.h — Mide textos en el PC con las mismas tablas que pinta el firmware: los
// .c de lv_font_conv de src/terceros/montserrat, compilados contra el lvgl.h falso de
// pruebas/fuentes (ejecutar.sh los compila a build/pruebas/*.o y los enlaza en las pruebas
// que los usan). La cuenta copia la de LVGL 9.6 (lv_font_fmt_txt.c y lv_text.c): por cada
// glifo, su avance más el kerning con el siguiente, (valor × kern_scale) >> 4, sin bajar de
// 0, redondeado a px enteros ((w + 8) >> 4), y sumados. Así un texto nuevo se mide al
// momento, sin tablas copiadas a mano.
#pragma once

#include <cstdint>
#include <functional>

#include "fuentes/lvgl.h"
#include "ui/texto_a8.h"

// Las fuentes del firmware (cada prueba enlaza las que usa).
extern "C" {
extern const lv_font_t montserrat_texto_14;
extern const lv_font_t montserrat_texto_20;
extern const lv_font_t montserrat_texto_24;
extern const lv_font_t montserrat_texto_32;
extern const lv_font_t montserrat_texto_40;
extern const lv_font_t montserrat_bateria_20;
extern const lv_font_t montserrat_bluetooth_16;
extern const lv_font_t montserrat_foco_96;
extern const lv_font_t montserrat_mesa_72;
extern const lv_font_t montserrat_mesa_64;
extern const lv_font_t montserrat_mesa_58;
extern const lv_font_t montserrat_mesa_52;
// Las de imprimir (0.83.0, ui/vista_fuentes_impresion): Medium (m) y SemiBold (s).
extern const lv_font_t montserrat_imp_m_20, montserrat_imp_m_28, montserrat_imp_m_40,
    montserrat_imp_m_60, montserrat_imp_s_20, montserrat_imp_s_28, montserrat_imp_s_40,
    montserrat_imp_s_60;
}

// La de imprimir de la talla (20, 28, 40 o 60) y el peso, como fuente_impresion() de la placa;
// nullptr con otra talla.
inline const lv_font_t *fuente_impresion_pc(int talla, bool negrita) {
  switch (talla) {
    case 20: return negrita ? &montserrat_imp_s_20 : &montserrat_imp_m_20;
    case 28: return negrita ? &montserrat_imp_s_28 : &montserrat_imp_m_28;
    case 40: return negrita ? &montserrat_imp_s_40 : &montserrat_imp_m_40;
    case 60: return negrita ? &montserrat_imp_s_60 : &montserrat_imp_m_60;
    default: return nullptr;
  }
}

// El id del glifo de la letra (un código Unicode) en la fuente, como lo busca LVGL en sus
// cmaps (los cuatro tipos); 0 si no lo tiene.
uint32_t fuente_glifo(const lv_font_t &f, uint32_t letra);

// Lo que avanza la pluma tras la letra, en px, con el kerning con la siguiente (0: ninguna),
// como lv_font_get_glyph_width(); -1 si la fuente no tiene la letra.
int fuente_avance(const lv_font_t &f, uint32_t letra, uint32_t siguiente);

// El ancho del texto (UTF-8) en una línea, como lv_text_get_width() sin espacio entre
// letras: la suma de los avances. -1 si falta algún glifo o el UTF-8 no es válido.
int fuente_ancho(const lv_font_t &f, const char *utf8);

// Recorre cada píxel con tinta (alfa de 1 a 15, 4 bpp) del texto pintado como lo pinta
// LVGL (lv_draw_label.c): la pluma empieza en x = 0 y la línea en y = 0 (su borde de
// arriba), y cada glifo va en x = pluma + ofs_x, y = (line_height - base_line) - box_h -
// ofs_y. false si falta algún glifo (y entonces no recorre nada).
bool fuente_pixeles(const lv_font_t &f, const char *utf8,
                    const std::function<void(int x, int y, int alfa)> &pixel);

// La caja de la tinta del texto, con las mismas coordenadas: de izquierda a derecha y de
// arriba a abajo, los dos últimos sin incluir (derecha - izquierda es su ancho en px).
// hay es false si el texto no tiene tinta o falta algún glifo.
struct TintaFuente {
  bool hay = false;
  int izquierda = 0, derecha = 0, arriba = 0, abajo = 0;
};
TintaFuente fuente_tinta(const lv_font_t &f, const char *utf8);

// Lo mismo con las cajas de los glifos (box_w × box_h en ofs_x, ofs_y) en lugar de sus
// píxeles: lo más que puede pintar LVGL. lv_font_conv recorta cada caja a su tinta, pero
// a veces deja una columna sin tinta (la 'J' de la Montserrat Medium empieza 1 px antes
// que su tinta), así que la caja nunca es menor que la tinta y sirve de cota segura.
TintaFuente fuente_caja(const lv_font_t &f, const char *utf8);

// La distancia del punto (ancho_etiqueta / 2, eje_y) al centro del píxel con tinta más
// lejano, con el texto centrado como lo centra LVGL en una etiqueta de ese ancho (la pluma
// empieza en (ancho_etiqueta - ancho) / 2) y eje_y desde arriba de la línea. -1 si falta
// algún glifo.
double fuente_radio_tinta(const lv_font_t &f, const char *utf8, int ancho_etiqueta,
                          double eje_y);

// El alto de la línea (el de una etiqueta de una línea) y la línea base, desde abajo.
inline int fuente_alto(const lv_font_t &f) { return f.line_height; }
inline int fuente_base(const lv_font_t &f) { return f.base_line; }

// El glifo de la letra como lo da LVGL a ui/texto_a8 (paso 50.1): su avance con el kerning
// con la siguiente (fuente_avance), su caja y, si pixeles no es nullptr, sus píxeles en
// A8 (el alfa de 4 bpp × 17, como opa4_table de lv_font_fmt_txt.c) en pixeles, de
// capacidad bytes. false si falta la letra o sus píxeles no caben.
bool fuente_glifo_a8(const lv_font_t &f, uint32_t letra, uint32_t siguiente, uint8_t *pixeles,
                     int capacidad, GlifoA8 &g);

// La FuenteA8 del PC: la de la placa (ui/vista_fuente_a8) con estas tablas.
class FuenteA8Pc final : public FuenteA8 {
public:
  explicit FuenteA8Pc(const lv_font_t &f) : f_(f) {}
  int alto_linea() const override { return f_.line_height; }
  int base() const override { return f_.base_line; }
  bool glifo(uint32_t letra, uint32_t siguiente, bool pixeles, GlifoA8 &g) override {
    return fuente_glifo_a8(f_, letra, siguiente, pixeles ? pixeles_ : nullptr,
                           static_cast<int>(sizeof pixeles_), g);
  }

private:
  const lv_font_t &f_;
  uint8_t pixeles_[128 * 128];   // los de la 60 de imprimir miden unos 80 px
};
