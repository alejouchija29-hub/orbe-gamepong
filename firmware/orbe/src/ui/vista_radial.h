// vista_radial.h — Cómo se ve el menú radial (paso 57): el velo, el anillo de iconos con la marca
// y el disco del centro (el icono, el nombre y la batería de la marcada). Qué se pinta lo decide
// ui/pagina_radial (PaginaRadial, colores_radial) y dónde, ui/radial; la vista solo lo copia.
// No tiene pantalla propia: va en la capa superior de LVGL (lv_layer_top()), encima de la vista
// de la partida, que sigue cargada debajo (variante A del plan). Se crea en setup() ANTES que
// vista_bateria y vista_mantener: lo que se crea después en la capa se pinta encima, y el anillo
// de mantener (el gesto que cierra el menú) tiene que verse sobre el velo. Nada es clicable (en
// lv_layer_top() se quedaría los toques de todas las pantallas). La cabecera no incluye <lvgl.h>.

#pragma once

#include "pagina_radial.h"
#include "tema.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6

class VistaRadial {
public:
  // Crea sus objetos en lv_layer_top(), ocultos. false si LVGL no puede (sin memoria).
  bool iniciar();

  // Pinta p con los colores de t y lo enseña. Solo toca lo que cambia (al mover la marca: dos
  // discos y el centro).
  void mostrar(const PaginaRadial &p, const Tema &t);
  // Lo oculta (fuera del menú radial).
  void ocultar();

private:
  void mostrar_nombre(const PaginaRadial &p, bool todo);
  void mostrar_bateria(const PaginaRadial &p, bool todo);
  void mostrar_turno(const PaginaRadial &p, bool todo);   // paso 59.8

  _lv_obj_t *velo_ = nullptr;          // el padre de todo: 360×360, el velo
  _lv_obj_t *marca_ = nullptr;         // el disco de la marcada
  _lv_obj_t *iconos_[RADIAL_OPCIONES_MAX] = {};
  _lv_obj_t *centro_ = nullptr;        // el disco del centro
  _lv_obj_t *centro_icono_ = nullptr;
  _lv_obj_t *nombre_ = nullptr;
  _lv_obj_t *bateria_ = nullptr;
  _lv_obj_t *bluetooth_ = nullptr;     // paso 77: LV_SYMBOL_BLUETOOTH, a la izquierda de la batería
  _lv_obj_t *turno_ = nullptr;         // paso 59.8: "T7 · 2:14"
  PaginaRadial mostrada_ = {};
  ColoresRadial colores_ = {};
  const Tema *tema_ = nullptr;
  bool visible_ = false;
  bool pintado_ = false;
};
