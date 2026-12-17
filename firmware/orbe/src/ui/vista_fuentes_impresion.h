// vista_fuentes_impresion.h — Las fuentes de imprimir (0.83.0): la Montserrat Medium y SemiBold a
// 20, 28, 40 y 60 px con todo el recorte del editor de scrolls (montserrat_imp_{m,s}_{20,28,40,60},
// de herramientas/fuentes/generar.sh). Solo para escribir los valores de los campos en el papel
// (ui/linea_impresa, desde el .ino): ninguna vista las pinta en la pantalla (ejecutar.sh lo vigila:
// montserrat_imp_ solo sale de aquí y de su .cpp).

#pragma once

#include <lvgl.h>

// La de la talla (20, 28, 40 o 60) y el peso (negrita: SemiBold, si no Medium); nullptr con otra.
const lv_font_t *fuente_impresion(int talla, bool negrita);

// El lado del glifo más grande (la «@» de la 60 SemiBold mide unos 70 px): el del búfer de
// FuenteA8Grande al imprimir.
constexpr int FUENTE_IMPRESION_LADO = 96;
