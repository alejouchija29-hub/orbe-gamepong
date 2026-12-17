// vista_arrastre.h — La línea de apuntar arrastrando (paso 58): la curva del atacante al dedo o
// al candidato, con su halo, su punta y el aro bajo el dedo. Qué se pinta y de qué color lo
// deciden pose_arrastre() y colores_arrastre() (ui/arrastre, sin LVGL, probado en el PC); aquí
// solo se copia.
// No tiene pantalla propia: sus objetos van en la de la mesa (VistaMesa::pantalla()), creados
// justo después de vista_mesa.iniciar(), así que se dibujan encima de todo lo de la mesa (el
// círculo del centro incluido). Desde el paso 68.a hay otras dos, en la de la lista y en la de
// la celda (FOCO), cada una creada justo después de su vista y debajo de lv_layer_top() (el menú radial, la batería y el anillo
// de mantener). No son clicables (se quedarían el toque) ni escuchan el táctil. La cabecera no
// incluye <lvgl.h>.

#pragma once

#include "arrastre.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

class VistaArrastre {
public:
  // Crea sus objetos en pantalla (la de la mesa), ocultos. false si LVGL no puede (sin memoria)
  // o pantalla es nullptr.
  bool iniciar(_lv_obj_t *pantalla);

  // Pinta la pose p con los colores k; sin ver (p.visible false), la oculta. Solo toca lo que
  // cambia: con la misma pose y los mismos colores, nada (enganchado, temblar no repinta).
  void mostrar(const PoseArrastre &p, const ColoresArrastre &k);

private:
  _lv_obj_t *halo_ = nullptr;    // la curva entera, en negro y translúcida, más ancha
  _lv_obj_t *desde_ = nullptr;   // la primera mitad, en el acento del atacante
  _lv_obj_t *hasta_ = nullptr;   // la segunda mitad, en el tono del contador
  _lv_obj_t *punta_ = nullptr;   // el abanico de la punta, en el mismo tono
  _lv_obj_t *aro_ = nullptr;     // el aro bajo el dedo (un lv_obj redondo con borde)
  PoseArrastre mostrada_;
  ColoresArrastre colores_{};
  bool colores_puestos_ = false;
};
