// silueta_dado.h — El contorno de los dados pequeños (paso 74.3), sin LVGL ni Arduino.
// Con varios dados a la vez no caben los fotogramas pregirados de src/recursos/dados (de
// unos 80 px de radio): se dibujan con lv_line, solo el contorno (un polígono cerrado), y
// aquí se calculan sus puntos con enteros. Son los contornos del script de los dados
// grandes (herramientas/iconos/generar_iconos.py, DADOS): el D4, un triángulo; el D6, el D8
// y el D20, un hexágono; el D10, la cometa; y el D12, un decágono. Todos con el vértice de
// arriba en (0, -radio) (el D4, a 1,075 × el radio, como el grande: un triángulo cubre mucho
// menos que un hexágono del mismo radio) y girados por muescas como el grande: el mismo paso
// de giro por muesca y las mismas muescas por vuelta (POSE_DADO_MUESCAS), así que la
// animación de pose_tirada vale igual para los dos. Sin las aristas de dentro: a estos
// tamaños no se distinguirían, y el número va encima sin girar.
// Se prueba en el PC (pruebas/prueba_pose_dados.cpp, pruebas/prueba_pose_dados.cpp).

#pragma once

#include <stdint.h>

#include "../app/tirada.h"

// Un punto, en px respecto al centro del dado (+x a la derecha, +y hacia abajo).
struct PuntoSilueta {
  int16_t x;
  int16_t y;
  bool operator==(const PuntoSilueta &) const = default;
};

// Los puntos de una silueta cerrada: los vértices más el primero otra vez. El mayor es el
// decágono del D12.
constexpr int SILUETA_PUNTOS_MAX = 11;

// Cuántos grados avanza el dado en cada muesca de su giro (los pasos del script) y lo que
// tarda su silueta en volver a verse igual (el periodo). Muescas por vuelta = periodo /
// paso, las de POSE_DADO_MUESCAS (pose_tirada.h lo comprueba).
constexpr int SILUETA_GRADOS_MUESCA[DADO_TIPOS] = {20, 20, 20, 30, 12, 20};
constexpr int SILUETA_PERIODO[DADO_TIPOS] = {120, 120, 120, 360, 72, 120};

// La silueta del dado d de radio px de radio (el del hexágono: ver arriba), en la muesca
// muesca de su giro (cualquier número: da la vuelta), centrada en (0, 0), en out (de
// SILUETA_PUNTOS_MAX). Devuelve cuántos puntos (vértices + 1, para cerrarla). Con el radio
// o la muesca fuera de rango, se acotan (radio >= 1).
int silueta_dado(TipoDado d, int radio, int muesca, PuntoSilueta *out);

// Lo más lejos del centro que llega la silueta con cualquier giro, en px (por arriba, sin
// el trazo): el radio del círculo que ocupa el dado al rodar. Es el radio (+ 1, por redondear
// los vértices) para el D6, D8, D10, D12 y D20 y 1,075 × el radio (+ 1) para el D4.
int silueta_radio_ocupado(TipoDado d, int radio);

// El seno de grados, en 1024 partes (cualquier entero: da la vuelta); el coseno es
// seno(g + 90). Con una tabla de 91 valores: nada de float ni <cmath>.
int silueta_seno_1024(int grados);
