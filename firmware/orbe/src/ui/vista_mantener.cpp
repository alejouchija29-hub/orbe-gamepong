// vista_mantener.cpp — El anillo de mantener (paso 53.8), en lv_layer_top().
// Medidas: un tramo de vista_anillo (vista_anillo_tramo_crear(): el mismo lado que el
// anillo de todas las pantallas, 348, y no clicable) con el trazo del anillo
// (VISTA_ANILLO_TRAZO, de r = 168 a 174), así que lo cubre justo; pasa también por el
// hueco de abajo, por fuera de la batería (que acaba en r ~159). Solo se dibuja el
// indicador (lo lleno), opaco y con las puntas redondas, en el color del texto: de 270°
// (arriba) a 270° + lo que lleve. El fondo (MAIN) del tramo, transparente.

#include "vista_mantener.h"

#include <lvgl.h>

#include "pulsacion.h"
#include "vista_anillo.h"
#include "vista_color.h"

// Dónde empieza a llenarse: arriba (grados de LVGL, 0 a las 3).
static constexpr int32_t VISTA_MANTENER_INICIO = 270;

bool VistaMantener::iniciar() {
  anillo_ = vista_anillo_tramo_crear(lv_layer_top(), VISTA_ANILLO_TRAZO);
  if (anillo_ == nullptr) return false;
  lv_obj_set_style_arc_opa(anillo_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(anillo_, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_hidden(anillo_, true);
  grados_ = -1;
  return true;
}

void VistaMantener::mostrar(int por_mil, const Tema &t) {
  if (anillo_ == nullptr) return;
  // En grados, de 0 a 359: con 360, lv_arc_set_angles() lo dejaría en inicio = fin, que
  // no se dibuja.
  int grados = -1;
  if (por_mil >= 0) {
    const int lleno = por_mil > PULSACION_ANILLO_LLENO ? PULSACION_ANILLO_LLENO : por_mil;
    grados = lleno * 359 / PULSACION_ANILLO_LLENO;
  }
  if (tema_ != &t) {
    lv_obj_set_style_arc_color(anillo_, vista_color(t.texto), LV_PART_INDICATOR);
    tema_ = &t;
  }
  if (grados == grados_) return;
  if (grados < 0) {
    lv_obj_set_hidden(anillo_, true);
  } else {
    lv_arc_set_angles(anillo_, VISTA_MANTENER_INICIO, VISTA_MANTENER_INICIO + grados);
    if (grados_ < 0) lv_obj_set_hidden(anillo_, false);
  }
  grados_ = grados;
}
