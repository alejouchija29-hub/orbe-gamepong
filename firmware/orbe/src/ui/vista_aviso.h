// vista_aviso.h — El aviso de un marcador (paso 70.4) en la pantalla, en lv_layer_top(): una
// píldora (un lv_obj con el radio de sus extremos), su icono (lv_image) y su nombre (lv_label en la
// Montserrat 20). Qué, dónde y de qué color lo dice ui/aviso_marcador; aquí solo se pinta. Nada es
// clicable (el toque sigue llegando a la partida de debajo). Se crea en setup() después de la
// partida y del radial, para ir encima de ellos. La cabecera no incluye <lvgl.h>.

#pragma once

#include "aviso_marcador.h"
#include "tema.h"

struct _lv_obj_t;

class VistaAviso {
public:
  // Crea la píldora oculta. false sin memoria.
  bool iniciar();
  // Pinta a con los colores de t (invisible: la oculta).
  void mostrar(const AvisoMarcador &a, const Tema &t);
  void ocultar() { mostrar(AvisoMarcador{}, tema_); }

private:
  _lv_obj_t *pildora_ = nullptr;
  _lv_obj_t *icono_ = nullptr;
  _lv_obj_t *nombre_ = nullptr;
  char texto_[JUEGO_TEXTO_MAX + 1] = "";
  AvisoMarcador mostrado_;
  Tema tema_ = {};
};
