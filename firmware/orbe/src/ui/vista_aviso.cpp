// vista_aviso.cpp — El aviso de un marcador (paso 70.4; ver vista_aviso.h), en lv_layer_top().

#include "vista_aviso.h"

#include <lvgl.h>
#include <string.h>

#include "vista_boton.h"
#include "vista_color.h"
#include "vista_fuentes.h"

bool VistaAviso::iniciar() {
  lv_obj_t *capa = lv_layer_top();
  pildora_ = lv_obj_create(capa);
  if (pildora_ == nullptr) return false;
  lv_obj_remove_style_all(pildora_);
  lv_obj_set_clickable(pildora_, false);   // decorativo: nada clicable en lv_layer_top()
  lv_obj_set_scrollable(pildora_, false);
  lv_obj_set_size(pildora_, AVISO_ANCHO, AVISO_ALTO);
  lv_obj_set_style_radius(pildora_, AVISO_RADIO, 0);
  lv_obj_set_style_bg_opa(pildora_, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(pildora_, AVISO_BORDE, 0);
  lv_obj_set_hidden(pildora_, true);
  icono_ = lv_image_create(pildora_);
  if (icono_ == nullptr) return false;
  lv_obj_set_clickable(icono_, false);
  lv_obj_set_scrollable(icono_, false);
  lv_obj_set_style_image_recolor_opa(icono_, LV_OPA_COVER, 0);
  lv_obj_align(icono_, LV_ALIGN_CENTER, 0, AVISO_ICONO_DY);
  nombre_ = lv_label_create(pildora_);
  if (nombre_ == nullptr) return false;
  lv_obj_set_clickable(nombre_, false);
  lv_obj_set_scrollable(nombre_, false);
  lv_obj_set_style_text_font(nombre_, &montserrat_texto_20, 0);
  lv_label_set_text_static(nombre_, texto_);
  return true;
}

void VistaAviso::mostrar(const AvisoMarcador &a, const Tema &t) {
  if (nombre_ == nullptr) return;
  tema_ = t;
  if (!a.visible) {
    if (mostrado_.visible) lv_obj_set_hidden(pildora_, true);
    mostrado_ = a;
    return;
  }
  if (a == mostrado_) return;
  const ColoresAviso k = colores_aviso(a, t);
  lv_obj_set_style_bg_color(pildora_, vista_color(k.fondo), 0);
  lv_obj_set_style_border_color(pildora_, vista_color(k.borde), 0);
  lv_obj_align(pildora_, LV_ALIGN_CENTER, a.x, a.y);
  const void *src = vista_boton_icono(a.icono);
  lv_obj_set_hidden(icono_, src == nullptr);
  if (src != nullptr) lv_image_set_src(icono_, src);
  lv_obj_set_style_image_recolor(icono_, vista_color(k.icono), 0);
  lv_obj_set_style_image_opa(icono_, k.icono_opa, 0);
  strncpy(texto_, a.nombre, sizeof texto_ - 1);
  texto_[sizeof texto_ - 1] = '\0';
  lv_label_set_text_static(nombre_, texto_);
  lv_obj_set_style_text_color(nombre_, vista_color(k.nombre), 0);
  lv_obj_align(nombre_, LV_ALIGN_CENTER, 0, AVISO_NOMBRE_DY);
  lv_obj_set_hidden(pildora_, false);
  lv_obj_move_foreground(pildora_);
  mostrado_ = a;
}
