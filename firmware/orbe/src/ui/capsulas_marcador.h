// capsulas_marcador.h — Las cápsulas de una marca que suma al pasar de mano (paso 70.6, Catán: el
// ejército más grande y la ruta más larga, 2 puntos cada una), sin LVGL. Al pasar, el que la
// pierde ve «−2» y el que la gana «+2», en el sitio de su etiqueta, como el cambio acumulado de la
// rueda (ui/capsulas_cambio, CapsulasCambio: las pinta cada vista igual), durante
// CAMBIO_ACUMULADO_MS. El color, el de siempre (formato_cambio_malo): perder puntos de la meta,
// rojo. Va aparte de capsulas_cambio porque no sale de la rueda ni de la navegación: sale de lo que
// de verdad se ha sumado al pasar la marca (lo que no satura).
// La primera, la del jugador de la navegación si es uno de los dos (UNO y LISTA enseñan solo la
// primera: la suya); si no, la del que la gana. En UNO, mientras se ve, tapa la fila de marcas.
// No depende de LVGL: se prueba en el PC (pruebas/prueba_marcadores.cpp y prueba_gestor_pantallas).

#pragma once

#include "capsulas_cambio.h"

// Las de una marca que ha restado d_pierde al jugador pierde y sumado d_gana a gana en el contador
// (su índice en la definición de p); un jugador -1 o un delta 0, sin cápsula. nav da el jugador
// que va primero.
CapsulasCambio capsulas_marcador(const Partida &p, const Navegacion &nav, int contador,
                                 int pierde, int d_pierde, int gana, int d_gana);
