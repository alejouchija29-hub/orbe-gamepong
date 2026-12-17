// vista_splash.cpp — Pantalla breve de arranque con identidad visual de marca.
// Se muestra solo en arranque en frío y se cierra al primer giro/toque o tras ~1,8 s.

#include "vista_splash.h"

#include <lvgl.h>

#include "tema.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuentes.h"
#include "../recursos/marca/marca.h"

bool VistaSplash::iniciar() {
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;

  logo_ = lv_image_create(pantalla_);
  if (logo_ == nullptr) return false;
  lv_image_set_src(logo_, &imagen_marca_splash);
  lv_obj_set_clickable(logo_, false);
  lv_obj_set_scrollable(logo_, false);
  lv_obj_align(logo_, LV_ALIGN_CENTER, 0, -18);

  subtitulo_ = lv_label_create(pantalla_);
  if (subtitulo_ == nullptr) return false;
  lv_obj_set_clickable(subtitulo_, false);
  lv_obj_set_width(subtitulo_, 200);
  lv_obj_set_style_text_align(subtitulo_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(subtitulo_, &montserrat_texto_20, 0);
  lv_obj_align(subtitulo_, LV_ALIGN_CENTER, 0, 108);
  lv_label_set_text(subtitulo_, "ORBE");
  return true;
}

void VistaSplash::cargar() {
  if (pantalla_ == nullptr) return;
  lv_screen_load(pantalla_);
}

void VistaSplash::mostrar(const Tema &tema) {
  if (pantalla_ == nullptr || subtitulo_ == nullptr) return;
  lv_obj_set_style_bg_color(pantalla_, vista_color(tema.mesa_separador), 0);
  lv_obj_set_style_text_color(subtitulo_, vista_color(tema.texto), 0);
  lv_obj_set_style_text_opa(subtitulo_, tema.opa_secundario, 0);
}
