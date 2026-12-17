// vista_puntos.cpp — Los puntos de posición de las vistas (ver vista_puntos.h).

#include "vista_puntos.h"

lv_obj_t *vista_puntos_crear(lv_obj_t *pantalla) {
  lv_obj_t *punto = lv_obj_create(pantalla);
  if (punto == nullptr) return nullptr;
  lv_obj_remove_style_all(punto);   // sin el fondo, borde ni relleno del tema de LVGL
  lv_obj_set_size(punto, PAGINA_PUNTO, PAGINA_PUNTO);
  lv_obj_set_style_radius(punto, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(punto, LV_OPA_COVER, 0);
  lv_obj_set_clickable(punto, false);
  lv_obj_set_scrollable(punto, false);
  lv_obj_set_hidden(punto, true);
  return punto;
}

void vista_puntos_columna(lv_obj_t *const *puntos, int max, int n, int seleccion,
                          lv_color_t color, lv_opa_t opa_inactivo) {
  // Con más de PAGINA_PUNTOS_VENTANA opciones solo se ven 5 (paso 84.1): pagina_punto() dice
  // cuál es cada uno, su sitio y su tamaño.
  const int visibles = n > 1 ? pagina_puntos_visibles(n) : 0;
  for (int i = 0; i < max; i++) {
    lv_obj_t *punto = puntos[i];
    const bool visible = i < visibles;
    lv_obj_set_hidden(punto, !visible);
    if (!visible) continue;
    const PuntoColumna p = pagina_punto(i, n, seleccion);
    lv_obj_set_size(punto, p.ancho, p.alto);
    lv_obj_align(punto, LV_ALIGN_CENTER, PAGINA_PUNTOS_X, p.y);
    lv_obj_set_style_bg_color(punto, color, 0);
    lv_obj_set_style_bg_opa(punto, pagina_punto_opa(p, opa_inactivo), 0);
  }
}
