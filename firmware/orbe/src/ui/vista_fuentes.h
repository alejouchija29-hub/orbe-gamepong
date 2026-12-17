// vista_fuentes.h — Las fuentes de los textos de la interfaz (paso 33): la Montserrat
// Medium de las integradas de LVGL, con las mayúsculas con tilde, la Ñ, ¿ y ¡ que aquellas
// no tienen (terceros/montserrat/README.md, "Los textos"). Las vistas las usan en lugar de
// lv_font_montserrat_14/24/32/40, que ya no se compilan (lv_conf.h).
// - montserrat_texto_14: "Jn" de los círculos de COLORES y "VIDAS" de la mesa y la lista
//   (solo ASCII: no tiene tildes). También es la fuente de serie de LVGL (LV_FONT_DEFAULT,
//   en lv_conf.h), así que lv_font.h ya la declara.
// - montserrat_texto_24: subtítulos, "Jn", rótulos de la partida, títulos y pie de la
//   tirada y el cambio acumulado (con su signo menos).
// - montserrat_bateria_20: solo la batería (paso 39): el espacio, el %, las cifras y los
//   símbolos LV_SYMBOL_BATTERY_* y LV_SYMBOL_USB; su línea, 17 px.
// - montserrat_bluetooth_16: solo LV_SYMBOL_BLUETOOTH (U+F293, paso 77), el de la fila de la
//   batería del menú radial; su línea, 16 px (en la de la batería subía la línea a 21).
// - montserrat_texto_32: rótulos de las páginas.
// - montserrat_texto_40: valores de las páginas y número de los dados. Su línea mide 45 px
//   (la integrada, 44) con la misma línea base (8): quien la use tiene que dejar la línea
//   base donde la dejaba la integrada (vista_pagina y vista_tirada lo compensan).
// - montserrat_mesa_64, _58 y _52: el número de FRENTE (58 y 52, paso 55) y de LISTA (64 y 52),
//   solo dígitos y "-", SemiBold; terceros/montserrat, según su talla: vista_fuente_mesa(). La
//   72 (el foco de la pareja con 3 hasta el paso 69.6) no se declara desde el 69.7: sin nadie
//   que la nombre, el enlazador la descarta (su .c sigue para las pruebas que la miden).
// Medidas: pruebas/prueba_fuentes.cpp (lo mismo que las integradas en ASCII).
// Pinta con LVGL: solo lo incluyen los .cpp de las vistas.

#pragma once

#include <lvgl.h>
#include "pagina_mesa.h"   // MESA_TALLA_2, _3 y _4

// Los .c de terceros/montserrat son C: se declaran con enlace de C (como LV_FONT_DECLARE
// dentro de lv_font.h, que también declara montserrat_texto_14 con LV_FONT_CUSTOM_DECLARE).
#ifdef __cplusplus
extern "C" {
#endif

LV_FONT_DECLARE(montserrat_texto_14)
LV_FONT_DECLARE(montserrat_texto_20)
LV_FONT_DECLARE(montserrat_texto_24)
LV_FONT_DECLARE(montserrat_texto_32)
LV_FONT_DECLARE(montserrat_texto_40)
LV_FONT_DECLARE(montserrat_bateria_20)
LV_FONT_DECLARE(montserrat_bluetooth_16)
LV_FONT_DECLARE(montserrat_mesa_64)
LV_FONT_DECLARE(montserrat_mesa_58)
LV_FONT_DECLARE(montserrat_mesa_52)

#ifdef __cplusplus
}
#endif

static_assert(MESA_TALLA_2 == 58 && MESA_TALLA_3 == 58 && MESA_TALLA_4 == 52,
              "las tallas de pagina_mesa.h deben ser las de las fuentes montserrat_mesa_*");

// La fuente del número de la mesa y de la lista para cada talla de mesa_textos() y
// lista_textos() (pagina_mesa.h): 64, 58 o, cualquier otra, 52.
inline const lv_font_t *vista_fuente_mesa(int talla) {
  switch (talla) {
    case 64: return &montserrat_mesa_64;
    case 58: return &montserrat_mesa_58;
    default: return &montserrat_mesa_52;
  }
}
