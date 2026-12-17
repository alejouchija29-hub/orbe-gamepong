// vista_bateria.h — El indicador de batería, abajo y encima de cualquier pantalla salvo la
// partida (paso 55: ahí no se ve): un icono con el nivel y el % ("93%"); con BATERÍA: NO,
// nada (salvo la crítica); con USB, el símbolo USB. Va sin fondo, en colores que se leen
// sobre el de cualquier pantalla (el de las páginas de menú y el de la tirada). Qué se pinta lo decide
// formato_bateria (sin LVGL, probado en el PC) y los colores, el Tema (tema.h); aquí
// solo se traduce a símbolos y colores de LVGL.
// No tiene pantalla propia: su etiqueta va en la capa superior de LVGL (lv_layer_top()),
// que se dibuja encima de la pantalla que se vea, sea cual sea, sin tener que crearla en
// cada una. No escucha el táctil. Como vista_tirada.h, la cabecera no incluye <lvgl.h>.

#pragma once

#include "../app/bateria.h"
#include "formato_bateria.h"
#include "tema.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

// El texto del indicador i como lo pinta la etiqueta (en montserrat_bateria_20): el símbolo de
// LVGL de su icono y, si lo lleva, un espacio y el % ("<icono> 93%"); "" sin nada. En texto
// (de 16 bytes o más). Lo usa también el centro del menú radial (paso 57, vista_radial).
void vista_bateria_texto(const IndicadorBateria &i, char *texto, int tam);

class VistaBateria {
public:
  // Crea su etiqueta en lv_layer_top(), vacía; no crea pantalla ni hace lv_screen_load.
  // Llamar tras lvgl_puerto_iniciar(). Devuelve false si LVGL no puede crearla (sin
  // memoria).
  bool iniciar();

  // Pinta el estado e: nada si en_partida, icono y % si no, y nada si !con_porcentaje (el
  // ajuste BATERÍA) salvo con la batería crítica (ver formato_bateria()), con los colores de t (bateria_normal, _baja y _critica). Si no
  // cambia nada de lo que se ve, no toca la etiqueta; si cambia, LVGL lo repinta en el
  // siguiente lvgl_puerto_atender(). t debe vivir mientras exista la vista
  // (tema_oscuro() vive siempre): se guarda su dirección para comparar.
  void mostrar(const EstadoBateria &e, bool en_partida, bool con_porcentaje, const Tema &t);

private:
  _lv_obj_t *etiqueta_ = nullptr;   // icono y %, Montserrat 24, sin fondo
  IndicadorBateria mostrado_;       // lo que se ve ahora (al nacer, nada: oculta)
  const Tema *tema_ = nullptr;      // con qué tema se pintó (nullptr: aún con ninguno)
};
