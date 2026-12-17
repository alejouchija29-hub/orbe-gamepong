// lvgl.h (falso) — Lo justo de LVGL 9.6 para compilar en el PC, sin LVGL, los .c de
// fuentes de lv_font_conv (src/terceros/montserrat) y leer sus tablas desde las pruebas
// (pruebas/medida_fuente). Los tipos copian los de include/lvgl/font/lv_font_fmt_txt.h de
// LVGL 9.6.0 (con LV_FONT_FMT_TXT_LARGE a 0, como en lv_conf.h); lv_font_t solo tiene los
// campos que escribe lv_font_conv. Las funciones de LVGL que nombra el .c (dibujar y
// buscar glifos) no existen aquí: valen NULL, y la medida la hace medida_fuente.cpp.
// Solo se usa con -I pruebas/fuentes al compilar esos .c y desde medida_fuente.h.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LVGL_VERSION_MAJOR 9
#define LVGL_VERSION_MINOR 6
#define LVGL_VERSION_PATCH 0
#define LV_VERSION_CHECK(x, y, z)                                                         \
  ((x) == LVGL_VERSION_MAJOR &&                                                           \
   ((y) < LVGL_VERSION_MINOR || ((y) == LVGL_VERSION_MINOR && (z) <= LVGL_VERSION_PATCH)))
#define LV_ATTRIBUTE_LARGE_CONST
#define lv_font_get_glyph_dsc_fmt_txt NULL
#define lv_font_get_bitmap_fmt_txt NULL

typedef enum { LV_FONT_SUBPX_NONE, LV_FONT_SUBPX_HOR, LV_FONT_SUBPX_VER, LV_FONT_SUBPX_BOTH } lv_font_subpx_t;

typedef struct {
  uint32_t bitmap_index : 20;   // dónde empieza su bitmap en glyph_bitmap
  uint32_t adv_w : 12;          // avance en 1/16 de px
  uint8_t box_w;                // caja del glifo (su tinta: lv_font_conv la recorta)
  uint8_t box_h;
  int8_t ofs_x;                 // x de la caja respecto a la pluma
  int8_t ofs_y;                 // y de la caja respecto a la línea base (hacia arriba)
} lv_font_fmt_txt_glyph_dsc_t;

typedef enum {
  LV_FONT_FMT_TXT_CMAP_FORMAT0_FULL,
  LV_FONT_FMT_TXT_CMAP_SPARSE_FULL,
  LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY,
  LV_FONT_FMT_TXT_CMAP_SPARSE_TINY,
} lv_font_fmt_txt_cmap_type_t;

typedef struct {
  uint32_t range_start;
  uint16_t range_length;
  uint16_t glyph_id_start;
  const uint16_t *unicode_list;
  const void *glyph_id_ofs_list;
  uint16_t list_length;
  lv_font_fmt_txt_cmap_type_t type;
} lv_font_fmt_txt_cmap_t;

typedef struct {
  const void *glyph_ids;
  const int8_t *values;
  uint32_t pair_cnt : 30;
  uint32_t glyph_ids_size : 2;   // 0: glyph_ids en uint8_t; 1: en uint16_t
} lv_font_fmt_txt_kern_pair_t;

typedef struct {
  const int8_t *class_pair_values;
  const uint8_t *left_class_mapping;
  const uint8_t *right_class_mapping;
  uint8_t left_class_cnt;
  uint8_t right_class_cnt;
} lv_font_fmt_txt_kern_classes_t;

typedef struct {
  const uint8_t *glyph_bitmap;
  const lv_font_fmt_txt_glyph_dsc_t *glyph_dsc;
  const lv_font_fmt_txt_cmap_t *cmaps;
  const void *kern_dsc;
  uint16_t kern_scale;
  uint16_t cmap_num;
  uint8_t bpp : 4;
  uint8_t kern_classes : 1;
  uint8_t bitmap_format : 2;
  uint8_t stride;
} lv_font_fmt_txt_dsc_t;

typedef struct _lv_font_t lv_font_t;
struct _lv_font_t {
  const void *get_glyph_dsc;      // NULL aquí
  const void *get_glyph_bitmap;   // NULL aquí
  int32_t line_height;            // alto de la línea (el de una etiqueta de una línea)
  int32_t base_line;              // línea base, desde abajo de la línea
  uint8_t subpx : 2;
  int8_t underline_position;
  int8_t underline_thickness;
  const void *dsc;                // const lv_font_fmt_txt_dsc_t *
  const lv_font_t *fallback;
  void *user_data;
};

#ifdef __cplusplus
}   // extern "C"
#endif
