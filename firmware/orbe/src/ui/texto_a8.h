// texto_a8.h — Compone un texto de una línea en una imagen A8 (un byte de opacidad por
// píxel, de 0 a 255), glifo a glifo y como lo pinta LVGL en una etiqueta (paso 50.1). Es
// el primer paso de las etiquetas de MESA ("VIDAS" girada hacia su jugador): antes eran
// imágenes que generaba el script en el PC, pero con los juegos en LittleFS (paso 48) la
// placa no sabe qué textos habrá hasta que lee el juego, así que los compone ella.
// Sin LVGL: los glifos llegan por la interfaz FuenteA8. En la placa la cumple
// ui/vista_fuente_a8 (con la API de fuentes de LVGL); en el PC, pruebas/medida_fuente
// (con los mismos .c de las fuentes). Así lo que se compone se prueba en el PC y da los
// mismos bytes que en la placa.
//
// Cómo coloca LVGL cada glifo (lv_draw_label.c), y así se hace aquí: la pluma empieza en
// x = 0 y avanza el avance de cada glifo (en px enteros, ya con el kerning con el
// siguiente); la línea empieza en y = 0 (su borde de arriba); y cada glifo, una caja de
// ancho × alto, va en x = pluma + ofs_x, y = (alto_linea - base) - alto - ofs_y. Donde dos
// glifos se pisan (con algún kerning), se suman como los pinta LVGL uno encima de otro:
// a + b - a·b/255.

#pragma once

#include <stddef.h>
#include <stdint.h>

// Un glifo, como lo da LVGL (lv_font_glyph_dsc_t, ya en px).
struct GlifoA8 {
  int avance = 0;                    // lo que avanza la pluma, con el kerning
  int ancho = 0, alto = 0;           // su caja (puede ser 0 × 0: el espacio)
  int ofs_x = 0, ofs_y = 0;          // dónde va la caja (ver arriba)
  const uint8_t *pixeles = nullptr;  // ancho × alto bytes, fila a fila, sin huecos
};

// De dónde salen los glifos. Una clase con funciones virtuales (y no un puntero a
// función, como FuenteAleatoria) porque necesita tres cosas y, en la placa, un búfer
// propio donde LVGL deja los píxeles del glifo.
class FuenteA8 {
public:
  // El alto de la línea y la línea base (desde abajo), en px: los de lv_font_t.
  virtual int alto_linea() const = 0;
  virtual int base() const = 0;
  // El glifo de letra (un código Unicode) con el kerning con siguiente (0: ninguna). Con
  // pixeles false basta con las medidas (g.pixeles se queda en nullptr); con true,
  // g.pixeles vale hasta la siguiente llamada. false si la fuente no tiene la letra (o
  // si no se pueden leer sus píxeles).
  virtual bool glifo(uint32_t letra, uint32_t siguiente, bool pixeles, GlifoA8 &g) = 0;

protected:
  ~FuenteA8() = default;   // no se borra a través de la interfaz
};

// Lo que ocupa un texto compuesto: la unión de las cajas de sus glifos, en el marco de
// arriba (x desde la pluma inicial, y desde el borde de arriba de la línea). valida es
// false si falta algún glifo, el UTF-8 no vale o el texto no tiene ninguna caja (vacío o
// solo espacios).
struct CajaTextoA8 {
  bool valida = false;
  int x = 0, y = 0;
  int ancho = 0, alto = 0;
};

// La caja del texto (UTF-8), sin pintar nada (solo las medidas de los glifos).
CajaTextoA8 texto_a8_caja(FuenteA8 &f, const char *utf8);

// El avance del texto (UTF-8) en una línea: la suma de los avances de sus glifos (con el
// kerning), como lv_text_get_width() sin espacio entre letras (y fuente_ancho() en el PC).
// -1 si falta algún glifo o el UTF-8 no vale. Lo usa el centro del menú radial (paso 57) para
// saber si un nombre cabe.
int texto_a8_avance(FuenteA8 &f, const char *utf8);

// Compone el texto en destino, una imagen de caja.ancho × caja.alto bytes (la de
// texto_a8_caja(), que se le pasa), fila a fila: el píxel (x, y) de la caja es
// destino[y * caja.ancho + x]. false si la caja no vale o no cabe en capacidad (destino
// sin tocar) o si algún glifo no da sus píxeles (destino a medias: no sirve).
bool texto_a8_componer(FuenteA8 &f, const char *utf8, const CajaTextoA8 &caja,
                       uint8_t *destino, size_t capacidad);
