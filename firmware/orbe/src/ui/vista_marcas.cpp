// vista_marcas.cpp — Una fila de marcas en LVGL (paso 70.8; ver vista_marcas.h).

#include "vista_marcas.h"

#include <lvgl.h>

#include "../recursos/marcas/marcas_iconos.h"
#include "vista_color.h"

static_assert(FILA_MARCAS_GRANDE == MARCAS_LADO_GRANDE_GEN &&
                  FILA_MARCAS_PEQUENA == MARCAS_LADO_PEQUENO_GEN,
              "las tallas de la fila, las del script");

// Los descriptores de la flash (lv_image_set_src() guarda el puntero: viven siempre). 48, uno por
// icono y talla: unos 1,3 KB.
static lv_image_dsc_t s_grandes[MARCAS_ICONOS_N];
static lv_image_dsc_t s_pequenas[MARCAS_ICONOS_N];
static bool s_listos = false;

static void s_descriptor(lv_image_dsc_t &d, const uint8_t *pixeles, int lado) {
  d = lv_image_dsc_t{};
  d.header.magic = LV_IMAGE_HEADER_MAGIC;
  d.header.cf = LV_COLOR_FORMAT_A8;
  d.header.w = static_cast<uint32_t>(lado);
  d.header.h = static_cast<uint32_t>(lado);
  d.header.stride = static_cast<uint32_t>(lado);
  d.data_size = static_cast<uint32_t>(lado) * static_cast<uint32_t>(lado);
  d.data = pixeles;
}

static const void *s_icono(int k, int talla) {
  if (!s_listos) {
    for (int i = 0; i < MARCAS_ICONOS_N; i++) {
      s_descriptor(s_grandes[i], marcas_grandes_a8[i], MARCAS_LADO_GRANDE_GEN);
      s_descriptor(s_pequenas[i], marcas_pequenas_a8[i], MARCAS_LADO_PEQUENO_GEN);
    }
    s_listos = true;
  }
  if (k < 0 || k >= MARCAS_ICONOS_N) return nullptr;
  return talla == FILA_MARCAS_PEQUENA ? &s_pequenas[k] : &s_grandes[k];
}

bool VistaMarcas::preparar(lv_obj_t *padre, int n) {
  if (padre == nullptr) return false;
  n_ = 0;
  for (int k = 0; k < n && k < MARCADORES_MAX; k++) {
    lv_obj_t *img = lv_image_create(padre);
    if (img == nullptr) return false;
    lv_obj_set_clickable(img, false);
    lv_obj_set_scrollable(img, false);
    lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
    lv_obj_set_hidden(img, true);
    img_[k] = img;
    n_ = k + 1;
  }
  return true;
}

void VistaMarcas::mostrar(const FilaMarcas &f, const Tema &t, bool oculta) {
  for (int k = 0; k < n_; k++) {
    lv_obj_t *img = img_[k];
    const bool ver = !oculta && k < f.n;
    const void *src = ver ? s_icono(f.icono[k], f.talla) : nullptr;
    const bool visible = src != nullptr;
    if (visible != visibles_[k]) lv_obj_set_hidden(img, !visible);
    const bool antes = visibles_[k];
    visibles_[k] = visible;
    if (!visible) continue;
    const ColorTono c = tema_tono(t, f.tono[k]);
    const bool igual = antes && k < mostrada_.n && mostrada_.icono[k] == f.icono[k] &&
                       mostrada_.talla == f.talla && mostrada_.x[k] == f.x[k] &&
                       mostrada_.y == f.y && color_[k] == c.color;
    if (igual) continue;
    lv_image_set_src(img, src);
    lv_obj_align(img, LV_ALIGN_CENTER, f.x[k], f.y);
    lv_obj_set_style_image_recolor(img, vista_color(c.color), 0);
    lv_obj_set_style_image_opa(img, c.opa, 0);
    color_[k] = c.color;
  }
  mostrada_ = f;
}
