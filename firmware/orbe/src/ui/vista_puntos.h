// vista_puntos.h — Los puntos de posición que comparten las vistas: la columna de la
// derecha de todas las pantallas (las páginas de los menús, la partida y la tirada), con
// el elegido en píldora, y la fila de jugadores de la partida, que usa los mismos puntos
// en horizontal. Las medidas y las posiciones las da pagina_menu.h (sin LVGL, probado
// en el PC); los colores, el Tema: aquí no hay ninguno.
// Antes cada vista tenía su copia de este código; mejor una sola: así todas se ven
// igual y un cambio no se olvida en ninguna.
// Pinta con LVGL: solo lo incluyen los .cpp de las vistas (por eso esta cabecera sí
// incluye <lvgl.h>, a diferencia de vista_*.h, que incluye el .ino).

#pragma once

#include <lvgl.h>
#include "pagina_menu.h"   // medidas de la columna (sin LVGL)

// Crea un punto de PAGINA_PUNTO × PAGINA_PUNTO (8×8) en la pantalla, redondo, opaco y
// todavía oculto; su sitio, tamaño y color los pone quien lo usa antes de enseñarlo. No
// es clicable: si lo fuera, un toque que empezase encima se lo quedaría él y ni el
// toque, ni la pulsación larga ni el gesto llegarían a la pantalla, que es donde escucha
// receptor_tactil (lv_obj_create crea los objetos clicables). nullptr si LVGL no tiene
// memoria.
lv_obj_t *vista_puntos_crear(lv_obj_t *pantalla);

// La columna de la derecha (la de las páginas de menú, pagina_menu.h): centrada en
// x = PAGINA_PUNTOS_X (+148) y en y = 0. Coloca los pagina_puntos_visibles(n) primeros de los
// max puntos (todos con 5 o menos; con más, la ventana de 5 de pagina_punto(), paso 84.1): el
// elegido (seleccion), una píldora de PAGINA_PUNTO × PAGINA_PUNTO_ACTIVO (8×22) opaca; los demás,
// de 8×8 con bg_opa opa_inactivo, y el de un extremo con más detrás, más pequeño y tenue; todos de
// color. Oculta los que sobran. Con n <= 1 la columna no dice nada y se oculta entera. n puede
// pasar de max (la lista de SCROLLS): max tiene que ser al menos PAGINA_PUNTOS_VENTANA.
// La opacidad va en bg_opa, nunca con lv_obj_set_style_opa() (que dibuja el objeto en
// una capa aparte).
void vista_puntos_columna(lv_obj_t *const *puntos, int max, int n, int seleccion,
                          lv_color_t color, lv_opa_t opa_inactivo);
