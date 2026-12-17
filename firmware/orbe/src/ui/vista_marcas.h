// vista_marcas.h — Una fila de marcas (paso 70.8, ui/fila_marcas) en una pantalla de LVGL: hasta
// MARCADORES_MAX lv_image con los iconos de la flash (src/recursos/marcas, a 20 o a 14 px, derechos),
// teñidos con el tono de cada marcador. No clicables. Las crea una vez preparar() (las justas para el
// juego activo) y mostrar() solo recoloca y repinta lo que cambia. Las usan vista_lista y
// vista_foco. La cabecera no incluye <lvgl.h>.

#pragma once

#include "fila_marcas.h"
#include "tema.h"

struct _lv_obj_t;

class VistaMarcas {
public:
  // Crea n imágenes (n <= MARCADORES_MAX) en padre, ocultas. false sin memoria.
  bool preparar(_lv_obj_t *padre, int n);
  // Pinta f con los colores de t (oculta: ninguna).
  void mostrar(const FilaMarcas &f, const Tema &t, bool oculta = false);

private:
  _lv_obj_t *img_[MARCADORES_MAX] = {};
  int n_ = 0;
  FilaMarcas mostrada_;
  bool visibles_[MARCADORES_MAX] = {};
  uint32_t color_[MARCADORES_MAX] = {};
};
