// vista_mantener.h — El anillo de mantener (paso 53.8): mientras el dedo se mantiene
// apoyado, un trazo en el color del texto se va llenando por el borde, desde arriba y en
// el sentido de las agujas del reloj, hasta la pulsación larga. Dice que el tiempo corre
// (antes no se veía nada y la gente soltaba antes o se quedaba dudando) y que soltar
// antes de llenarlo no hace nada. Cuánto se ve lo decide ui/pulsacion (sin LVGL, probado
// en el PC); aquí solo se pinta.
// No tiene pantalla propia: va en la capa superior de LVGL (lv_layer_top()), encima de
// la pantalla que se vea, como la batería; no es clicable (en lv_layer_top() nada lo es:
// se quedaría los toques). No escucha el táctil. La cabecera no incluye <lvgl.h>.

#pragma once

#include "tema.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

class VistaMantener {
public:
  // Crea el anillo en lv_layer_top(), oculto. Llamar tras lvgl_puerto_iniciar().
  // Devuelve false si LVGL no puede crearlo (sin memoria).
  bool iniciar();

  // Pinta el anillo lleno por_mil milésimas (de 0 a PULSACION_ANILLO_LLENO, lo que da
  // ReceptorTactil::anillo()), con los colores de t; con -1, lo oculta. Solo toca el arco
  // si cambia lo que se ve (un grado más, o de oculto a visible): se puede llamar en cada
  // vuelta de loop().
  void mostrar(int por_mil, const Tema &t);

private:
  _lv_obj_t *anillo_ = nullptr;
  int grados_ = -1;              // lo que se ve: -1 oculto; si no, de 0 a 359
  const Tema *tema_ = nullptr;   // con qué tema se pintó
};
