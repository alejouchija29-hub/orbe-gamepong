// grafica_partida.h — La mini gráfica de RESULTADO (paso 60.9, decisión 19b del autor): el
// contador principal de cada jugador (las vidas) a lo largo de la partida, una línea por jugador
// en su color, sacada del historial (app/historial). Con TURNOS, un punto al empezar y otro al
// acabar cada turno; sin TURNOS, por el tiempo (GRAFICA_PUNTOS - 1 tramos iguales de lo que ha
// durado). Con más turnos que puntos, se toman turnos repartidos. Debajo, el pie: la etiqueta de
// la mesa del contador principal y "POR TURNO" o "EN EL TIEMPO" (14), o solo la etiqueta si no
// cabe.
// Sin historial, sin cambios en el principal o con menos de dos puntos, no hay gráfica: RESULTADO
// como siempre.
// Medidas (desde el centro): de x = -110 a +110 y de y = +10 (el valor más alto) a +96 (el más
// bajo o 0, la base, una raya gris); el pie en y = +116. Con la gráfica, la página sube: la
// corona de 40 px en y = -112, el rótulo en -64 y la duración en -28 (vista_pagina).
// No depende de LVGL: se prueba en el PC (pruebas/prueba_grafica_partida.cpp).

#pragma once

#include <stdint.h>

#include "../app/historial.h"
#include "../app/idioma.h"
#include "../app/partida.h"

constexpr int GRAFICA_PUNTOS = 32;
constexpr int GRAFICA_X0 = -110;
constexpr int GRAFICA_X1 = 110;
constexpr int GRAFICA_Y_ARRIBA = 10;
constexpr int GRAFICA_Y_ABAJO = 96;
constexpr int GRAFICA_PIE_Y = 116;
constexpr int GRAFICA_PIE_MAX = 226;   // el ancho del pie (a y = +124, el círculo mide 226)
constexpr int GRAFICA_TRAZO = 2;
// La página con la gráfica (los centros, desde el centro de la pantalla).
constexpr int GRAFICA_ICONO_Y = -112;
constexpr int GRAFICA_ROTULO_Y = -64;
constexpr int GRAFICA_DETALLE_Y = -28;
// La corona pequeña: el icono "crown" del menú radial (src/recursos/radial, 40 px), su índice en
// radial_iconos_a8 (prueba_grafica_partida lo comprueba con radial_icono_nombre).
constexpr int GRAFICA_CORONA = 2;

struct GraficaPartida {
  bool hay = false;
  int series = 0;                          // los jugadores
  int color[JUGADORES_MAX] = {};           // de la paleta
  int puntos = 0;
  int x[GRAFICA_PUNTOS] = {};
  int y[JUGADORES_MAX][GRAFICA_PUNTOS] = {};
  char pie[32] = "";
  bool operator==(const GraficaPartida &) const = default;
};

// La gráfica de p con su historial h. por_turno y turnos: con TURNOS, por turno hasta el turno
// turnos; si no, por el tiempo hasta dur_s. ancho mide el pie (la 14).
GraficaPartida grafica_partida(const Historial *h, const Partida &p, bool por_turno, int turnos,
                               uint32_t dur_s, Idioma i, int (*ancho)(const char *, int));
