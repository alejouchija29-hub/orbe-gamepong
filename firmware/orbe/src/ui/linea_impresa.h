// linea_impresa.h — Escribe en la imagen de 1 bit de un scroll una línea de texto (0.83.0): las
// líneas con campo, que la placa pinta ella misma al imprimir cada copia con sus valores
// (app/scrolls_campos). Como el editor de la web (textAlign center y umbral 128): la línea va
// centrada por su avance en cx (la pluma empieza en cx − ⌊avance / 2⌋), con su línea base en la
// fila y_base, y cada píxel con cobertura de 128 o más se pone en negro (OR, recortado al papel).
// La componen texto_a8 (glifo a glifo, como lv_draw_label) y la FuenteA8 que le llegue: en la
// placa, FuenteA8Lvgl con las fuentes de imprimir (ui/vista_fuente_a8, montserrat_imp_*); en el
// PC, pruebas/medida_fuente, con los mismos .c. Diferencias aceptadas con el navegador: la pluma
// entera y otro rasterizador (1–2 px y algún píxel del borde).
// Sin LVGL: se prueba en el PC (pruebas/prueba_linea_impresa).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "texto_a8.h"

// El umbral de un píxel: cobertura de 0 a 255 (la de 4 bpp × 17; 8 de 15 o más).
constexpr int LINEA_IMPRESA_UMBRAL = 128;

// Pinta utf8 en bits (48 bytes por fila, bit 0 a la izquierda, 1 = negro; alto filas). trabajo, de
// n bytes, lleva la línea en A8. false si falta una letra o la línea no cabe en trabajo (entonces
// bits queda sin tocar); una línea vacía o solo de espacios no pinta nada y da true.
bool linea_imprimir(FuenteA8 &f, const char *utf8, int cx, int y_base, uint8_t *bits, int alto,
                    uint8_t *trabajo, size_t n);
