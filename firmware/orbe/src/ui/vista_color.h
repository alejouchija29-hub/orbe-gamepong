// vista_color.h — El paso de un color del tema (0xRRGGBB, ui/tema.h) al lv_color_t de
// LVGL, para las vistas. Las vistas no tienen colores propios: todo color sale del Tema
// y llega aquí. pruebas/ejecutar.sh comprueba que ningún vista_*.cpp ni vista_*.h
// (salvo este, que es el único que puede) escribe un 0xRRGGBB ni llama a lv_color_hex(),
// lv_color_white(), lv_color_black(), lv_color_make() o lv_palette_*(): solo a
// vista_color(). Así un modo claro sería otra tabla en ui/tema y las vistas no
// cambiarían.
// Pinta con LVGL: solo lo incluyen los .cpp de las vistas (como vista_puntos.h).

#pragma once

#include <stdint.h>
#include <lvgl.h>

// El color c del tema (0xRRGGBB) para LVGL.
inline lv_color_t vista_color(uint32_t c) {
  return lv_color_hex(c);
}
