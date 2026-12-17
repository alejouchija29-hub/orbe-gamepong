// vista_comun.h — Lo que repetían las vistas (paso 35): crear su pantalla, cambiar el
// texto de una etiqueta solo si cambia y crear una etiqueta vacía y oculta.
// Pinta con LVGL: solo lo incluyen los .cpp de las vistas. Sin colores (los pone cada
// vista con los del tema y vista_color()).

#pragma once

#include <lvgl.h>
#include <string.h>
#include "formato_contador.h"

// Una pantalla nueva para una vista: con nullptr como padre, lv_obj_create() crea una
// pantalla en vez de un hijo, y se pasa de una a otra con lv_screen_load(); hasta
// entonces no se ve. Fondo opaco (su color lo pone la vista) y sin scroll: si la
// pantalla se pudiera desplazar, LVGL usaría el arrastre del dedo para desplazarla y
// no mandaría LV_EVENT_GESTURE (el receptor no vería los deslizamientos).
// nullptr si no hay memoria.
inline lv_obj_t *vista_pantalla_crear() {
  lv_obj_t *pantalla = lv_obj_create(nullptr);
  if (pantalla == nullptr) return nullptr;
  lv_obj_set_style_bg_opa(pantalla, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(pantalla, false);
  return pantalla;
}

// Cambia el texto de la etiqueta solo si es distinto del que ya tenía (mostrado) o si
// todo (la primera vez): lv_label_set_text siempre marca la etiqueta para repintar,
// aunque sea igual.
inline void vista_poner_texto(lv_obj_t *etiqueta, const char *nuevo, const char *mostrado,
                              bool todo) {
  if (todo || strcmp(nuevo, mostrado) != 0) lv_label_set_text(etiqueta, nuevo);
}

// Una etiqueta en esa fuente, vacía y oculta hasta que la vista la coloque y la enseñe.
// lv_label nace no clicable: el toque llega a la pantalla. nullptr si no hay memoria.
inline lv_obj_t *vista_etiqueta_oculta(lv_obj_t *padre, const lv_font_t *fuente) {
  lv_obj_t *e = lv_label_create(padre);
  if (e == nullptr) return nullptr;
  lv_obj_set_style_text_font(e, fuente, 0);
  lv_label_set_text(e, "");
  lv_obj_set_hidden(e, true);
  return e;
}

// Convierte una etiqueta en la cápsula del cambio acumulado (paso 38): su fondo opaco, con
// las puntas redondas (LVGL acota el radio a la mitad del alto) y un margen a los lados.
// El alto, el de su línea. lv_label dibuja el fondo como lv_obj antes de su texto.
inline void vista_capsula_estilo(lv_obj_t *etiqueta) {
  lv_obj_set_style_bg_opa(etiqueta, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(etiqueta, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_pad_hor(etiqueta, FORMATO_CAPSULA_PAD, 0);
}
