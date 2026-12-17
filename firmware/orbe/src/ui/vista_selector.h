// vista_selector.h — Cómo se ve el selector a pantalla completa (paso 69.3): el velo, el título y
// un círculo por opción con su texto. Qué se pinta lo decide ui/selector (PaginaSelector,
// colores_selector); la vista solo lo copia.
// Como vista_radial, no tiene pantalla propia: va en lv_layer_top(), encima de la vista de la
// partida, que sigue cargada debajo. Se crea en setup() DESPUÉS de vista_radial y ANTES que
// vista_bateria y vista_mantener (el anillo de mantener, que lo cierra, tiene que verse sobre el
// velo). Nada es clicable (en lv_layer_top() se quedaría los toques de todas las pantallas). Los
// objetos se crean una vez; luego solo se ocultan, recolocan y repintan. La cabecera no incluye
// <lvgl.h>.

#pragma once

#include "selector.h"
#include "tema.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6

class VistaSelector {
public:
  // Crea sus objetos en lv_layer_top(), ocultos. false si LVGL no puede (sin memoria).
  bool iniciar();

  // Pinta p con los colores de t y lo enseña. Solo toca lo que cambia.
  void mostrar(const PaginaSelector &p, const Tema &t);
  // Lo oculta (fuera del selector).
  void ocultar();

private:
  _lv_obj_t *velo_ = nullptr;      // el padre de todo: 360×360, el velo
  _lv_obj_t *titulo_ = nullptr;
  _lv_obj_t *circulos_[SELECTOR_OPCIONES_MAX] = {};
  _lv_obj_t *textos_[SELECTOR_OPCIONES_MAX] = {};   // cada uno, hijo de su círculo
  _lv_obj_t *iconos_[SELECTOR_OPCIONES_MAX] = {};   // paso 72.4: el de un valor (lv_image, hija del círculo)
  _lv_obj_t *marcas_[SELECTOR_OPCIONES_MAX] = {};   // paso 70.5: el ✓ (un círculo, hijo del velo)
  _lv_obj_t *trazos_[SELECTOR_OPCIONES_MAX] = {};   //   y su marca (lv_line, hija del círculo)
  PaginaSelector mostrada_ = {};
  ColoresSelector colores_ = {};
  const Tema *tema_ = nullptr;
  bool visible_ = false;
  bool pintado_ = false;
};
