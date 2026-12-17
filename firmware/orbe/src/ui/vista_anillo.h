// vista_anillo.h — El anillo abierto abajo que llevan las pantallas del rediseño: las
// páginas de los menús (vista_pagina), la tirada
// (vista_tirada). Uno solo para todas: así miden lo mismo, la batería cae en el mismo
// hueco y ninguna se olvida de que lv_arc nace clicable (ver vista_anillo.cpp).
// Pinta con LVGL: solo lo incluyen los .cpp de las vistas (por eso esta cabecera sí
// incluye <lvgl.h>, como vista_puntos.h).

#pragma once

#include <lvgl.h>

// Medidas del anillo (las cuentas, en vista_anillo.cpp): el lado del lv_arc, el grosor
// del trazo y sus extremos, en grados de LVGL (0° a las 3, en el sentido de las agujas
// del reloj). Aquí y no en el .cpp porque el cometa de la moneda (pose_tirada.h) recorre
// el anillo de punta a punta: vista_tirada.cpp comprueba que coinciden.
constexpr int32_t VISTA_ANILLO_LADO = 348;
constexpr int32_t VISTA_ANILLO_TRAZO = 6;
constexpr int32_t VISTA_ANILLO_INICIO = 120;
constexpr int32_t VISTA_ANILLO_FIN = 60;

// Crea el anillo en la pantalla: un lv_arc de 348×348 centrado, con un trazo de 6 px
// (de r = 168 a 174), de 120° a 60° (300°, con el hueco de 60° abajo, para la batería),
// sin estilos del tema y no clicable. Su color (arc_color de LV_PART_MAIN) lo pone quien
// lo usa. nullptr si LVGL no tiene memoria.
lv_obj_t *vista_anillo_crear(lv_obj_t *pantalla);

// Crea el fondo de un sector de la mesa (vista_mesa): un lv_arc sin estilos del tema y
// no clicable (como el anillo), todavía oculto y sin tamaño. Sirve de las dos maneras
// en que la mesa pinta un sector:
// - como rectángulo (vista_anillo_sector_rect()): su fondo (bg) con el tamaño del
//   rectángulo, y el arco transparente;
// - como cuña (vista_anillo_sector_cuna()): sin fondo, y el arco de 360×360 con un trazo
//   tan ancho como su radio (180), que lo llena desde el borde hasta el centro, sin
//   puntas redondas.
// El color lo pone quien lo usa en los dos sitios (bg_color y arc_color de LV_PART_MAIN).
// nullptr si LVGL no tiene memoria.
lv_obj_t *vista_anillo_sector_crear(lv_obj_t *pantalla);

// El sector s como rectángulo: de (x, y) (px desde la esquina de arriba a la izquierda
// de la pantalla) con ancho w y alto h.
void vista_anillo_sector_rect(lv_obj_t *s, int32_t x, int32_t y, int32_t w, int32_t h);

// El sector s como cuña de a1 a a2 (grados de LVGL; a2 puede pasar de 360).
void vista_anillo_sector_cuna(lv_obj_t *s, int32_t a1, int32_t a2);

// Crea un tramo del anillo de la lista (vista_lista): como vista_anillo_crear() (el mismo
// lado, así que su borde de fuera es el de todos los anillos, r = 174, y no clicable),
// pero con un trazo de ancho px, también en el indicador (LV_PART_INDICATOR, lo lleno),
// y las puntas redondas en los dos. Quien lo usa pone sus ángulos (lv_arc_set_bg_angles
// para el tramo entero y lv_arc_set_angles para lo lleno: el indicador nace vacío, con
// inicio = fin, que lv_draw_arc no dibuja), sus colores y sus opacidades (arc_opa de
// las dos partes). nullptr si LVGL no tiene memoria.
lv_obj_t *vista_anillo_tramo_crear(lv_obj_t *pantalla, int32_t ancho);

// Prepara el indicador del anillo (LV_PART_INDICATOR, el trozo entre los ángulos de
// lv_arc_set_angles()) para el cometa de la moneda: del mismo grosor que el anillo, con
// las puntas redondas y transparente (no se ve hasta que quien lo usa le pone arc_opa y
// arc_color). Solo vista_tirada lo usa; vista_anillo_crear() lo deja sin dibujar.
void vista_anillo_preparar_cometa(lv_obj_t *anillo);

// Crea la luz de la ruleta (paso 74.7): una corona gruesa, de radio interior r_int a exterior
// r_ext, centrada en la pantalla (un lv_arc de 2·r_ext de lado con el trazo de r_ext - r_int
// px), sin puntas redondas (el color ya va mezclado con el fondo y opaco: dos círculos de
// punta sumarían su opacidad donde se solapan), no clicable, todavía oculta y sin ángulos
// (lv_arc_set_bg_angles() los pone quien la usa) ni color (arc_color de LV_PART_MAIN).
// nullptr si LVGL no tiene memoria.
lv_obj_t *vista_anillo_luz_crear(lv_obj_t *pantalla, int32_t r_int, int32_t r_ext);
