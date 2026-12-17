// vista_anillo.cpp — El anillo abierto abajo de las pantallas (ver vista_anillo.h).
// Medidas (pantalla de 360×360, círculo visible de radio 180): LVGL toma como radio del
// arco la mitad del lado (174) y dibuja el trazo hacia dentro: de r = 168 a 174 (centro
// del trazo en 171), a 6 px del borde del cristal. Todo lo que se pinte dentro tiene que
// quedarse por debajo de r = 168.
// Ángulos de LVGL 9.6: en grados, 0° a las 3 en punto y creciendo en el sentido de las
// agujas del reloj (la y de la pantalla crece hacia abajo), así que 90° es abajo. Se
// dibuja de inicio a fin en ese sentido: de 120° (abajo a la izquierda) pasando por la
// izquierda, arriba y la derecha hasta 60° (abajo a la derecha). El hueco, de 60° a
// 120°, queda centrado en 90°: ahí va la batería (vista_bateria, de y = +142 a +159 y
// como mucho 80 de ancho). Los extremos del anillo, en 60° y 120°, están en (±86, +148),
// con la punta redonda 3 px más allá: a más de 40 px de la batería (prueba_fuentes lo
// mide). (Los de serie de lv_arc, 135° a 45°, son lo mismo con un hueco de 90°.)
//
// Toques: lv_arc nace clicable (lv_arc_constructor() llama a lv_obj_set_clickable(obj,
// true): es un control deslizante) y además amplía su zona de toque. Como el anillo
// ocupa casi toda la pantalla, se quedaría todos los toques y los gestos, y no llegarían
// a la pantalla, donde escucha receptor_tactil: hay que quitárselo a mano.
//
// Solo se dibuja la parte MAIN (el fondo del arco). Sin los estilos del tema de LVGL no
// hay relleno (el radio es la mitad del lado), ni fondo, ni perilla (KNOB, que sin
// bg_opa no se dibuja), ni indicador (INDICATOR, sin arc_width; además arc_opa 0 por si
// acaso: lv_draw_arc no dibuja nada transparente). La moneda usa el indicador como
// cometa (vista_anillo_preparar_cometa()): sin relleno ni pad en el indicador, se dibuja
// en el mismo radio que el anillo, encima de él.

#include "vista_anillo.h"

#include "mesa.h"

// Los tramos de LISTA (mesa_tramo) y el medidor de la celda (mesa_anillo), en ui/mesa sin
// LVGL, esquivan el mismo hueco de abajo: sus extremos son los del anillo, con el fin pasado
// a la vuelta siguiente (60° + 360°). Los arcos de las mesas con sectores ya no (paso 55:
// van cerrados, mesa_arco).
static_assert(MESA_ANILLO_INICIO == VISTA_ANILLO_INICIO &&
                  MESA_ANILLO_FIN == VISTA_ANILLO_FIN + 360,
              "los tramos de la lista deben esquivar el hueco del anillo");

lv_obj_t *vista_anillo_crear(lv_obj_t *pantalla) {
  lv_obj_t *anillo = lv_arc_create(pantalla);
  if (anillo == nullptr) return nullptr;
  lv_obj_remove_style_all(anillo);
  lv_obj_set_size(anillo, VISTA_ANILLO_LADO, VISTA_ANILLO_LADO);
  lv_obj_align(anillo, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_clickable(anillo, false);   // ver arriba: lv_arc nace clicable
  lv_obj_set_scrollable(anillo, false);
  lv_arc_set_bg_angles(anillo, VISTA_ANILLO_INICIO, VISTA_ANILLO_FIN);
  lv_obj_set_style_arc_width(anillo, VISTA_ANILLO_TRAZO, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(anillo, true, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(anillo, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(anillo, LV_OPA_TRANSP, LV_PART_INDICATOR);
  return anillo;
}

// El fondo de un sector de la mesa. Por qué un lv_arc también para los rectángulos: así
// cada jugador tiene un solo objeto de fondo, que vale para las dos formas (cambiar de 2
// a 3 jugadores solo cambia sus estilos, sin crear ni borrar nada). De rectángulo dibuja
// solo el fondo (lv_arc dibuja primero el de lv_obj, un relleno sin máscaras: lo más
// barato) y su arco no se ve (arc_opa 0: lv_draw_arc no dibuja nada transparente).
// La cuña (ver lv_draw_sw_arc() en LVGL 9.6): el radio es la mitad del lado (180) y el
// trazo se recorta a ese radio; el hueco de dentro sería el cuadrado de 360 - 2·180 = 0
// px, así que no se crea máscara interior y no queda agujero en el centro: es un
// "quesito" lleno. Sin puntas redondas (arc_rounded false): las puntas cortan recto por
// los radios a1 y a2, donde van las rayas. El precio: con el trazo igual al radio,
// lv_draw_arc_get_area() no puede acotar el arco a su cuarto y toma el cuadrado entero,
// así que cada cuña pasa la máscara de ángulo y la del borde por toda la zona que se
// repinte (un rectángulo solo rellena). Por eso solo se usa donde hace falta (3
// jugadores, sectores de 120°). Las rayas de la mesa tapan las costuras suavizadas entre
// dos cuñas vecinas.
lv_obj_t *vista_anillo_sector_crear(lv_obj_t *pantalla) {
  lv_obj_t *s = lv_arc_create(pantalla);
  if (s == nullptr) return nullptr;
  lv_obj_remove_style_all(s);
  lv_obj_set_clickable(s, false);   // como el anillo: lv_arc nace clicable
  lv_obj_set_scrollable(s, false);
  lv_obj_set_style_arc_rounded(s, false, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(s, LV_OPA_TRANSP, LV_PART_INDICATOR);
  lv_obj_set_hidden(s, true);
  return s;
}

void vista_anillo_sector_rect(lv_obj_t *s, int32_t x, int32_t y, int32_t w, int32_t h) {
  lv_obj_set_pos(s, x, y);
  lv_obj_set_size(s, w, h);
  lv_obj_set_style_bg_opa(s, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(s, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_arc_width(s, 0, LV_PART_MAIN);
}

void vista_anillo_sector_cuna(lv_obj_t *s, int32_t a1, int32_t a2) {
  const int32_t lado = 2 * MESA_MEDIO_LADO;
  lv_obj_set_pos(s, 0, 0);
  lv_obj_set_size(s, lado, lado);
  lv_obj_set_style_bg_opa(s, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(s, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_arc_width(s, MESA_MEDIO_LADO, LV_PART_MAIN);
  lv_arc_set_bg_angles(s, a1, a2);
}

// El tramo de la lista. Sobre el anillo de siempre (mismo lado y alineación, no clicable)
// cambia el trazo y deja el indicador listo para dibujarse: sin pad (remove_style_all),
// LVGL lo dibuja en el mismo radio que el tramo, encima. lv_arc nace con el indicador en
// 135..270 y sin valor (VALUE_UNSET: value_update() no lo toca al cambiar los ángulos
// del fondo); aquí se deja vacío (inicio = fin: lv_draw_arc() sale sin dibujar nada)
// hasta que quien lo usa ponga los suyos.
lv_obj_t *vista_anillo_tramo_crear(lv_obj_t *pantalla, int32_t ancho) {
  lv_obj_t *tramo = vista_anillo_crear(pantalla);
  if (tramo == nullptr) return nullptr;
  lv_obj_set_style_arc_width(tramo, ancho, LV_PART_MAIN);
  lv_obj_set_style_arc_width(tramo, ancho, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(tramo, true, LV_PART_INDICATOR);
  lv_arc_set_angles(tramo, VISTA_ANILLO_INICIO, VISTA_ANILLO_INICIO);
  return tramo;
}

void vista_anillo_preparar_cometa(lv_obj_t *anillo) {
  lv_obj_set_style_arc_width(anillo, VISTA_ANILLO_TRAZO, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(anillo, true, LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(anillo, LV_OPA_TRANSP, LV_PART_INDICATOR);
}

// La luz de la ruleta: sobre el fondo de un lv_arc cualquiera (sin estilos del tema, no
// clicable), el trazo tan ancho como la corona y sin puntas. LVGL toma como radio la mitad del
// lado y dibuja el trazo hacia dentro: de r_ext a r_int.
lv_obj_t *vista_anillo_luz_crear(lv_obj_t *pantalla, int32_t r_int, int32_t r_ext) {
  lv_obj_t *luz = lv_arc_create(pantalla);
  if (luz == nullptr) return nullptr;
  lv_obj_remove_style_all(luz);
  lv_obj_set_size(luz, 2 * r_ext, 2 * r_ext);
  lv_obj_align(luz, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_clickable(luz, false);   // lv_arc nace clicable
  lv_obj_set_scrollable(luz, false);
  lv_obj_set_style_arc_width(luz, r_ext - r_int, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(luz, false, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(luz, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(luz, LV_OPA_TRANSP, LV_PART_INDICATOR);
  lv_obj_set_hidden(luz, true);
  return luz;
}
