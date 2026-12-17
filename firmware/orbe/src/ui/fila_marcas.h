// fila_marcas.h — Una fila de marcas de un jugador fuera de las mesas (paso 70.8), sin LVGL: en
// UNO, debajo del número; en LISTA, detrás de su nombre; en FOCO, junto al nombre del de arriba y,
// la primera, en la esquina de cada tarjeta. Los iconos de las marcas y los sí/no que tiene
// (marcadores_de_jugador), derechos, de izquierda a derecha en el orden del juego, en el tono de
// cada marcador, a FILA_MARCAS_GRANDE px (src/recursos/marcas) o, en las tarjetas de FOCO, a
// FILA_MARCAS_PEQUENA. Dónde va cada fila lo decide su página (ui/pagina_mesa y pagina_foco); aquí, solo cómo se reparte. La pinta ui/vista_marcas.
// Se prueba en el PC con sus páginas.

#pragma once

#include "../app/juego.h"
#include "../app/marcadores.h"
#include "formato_contador.h"

constexpr int FILA_MARCAS_GRANDE = 20;
constexpr int FILA_MARCAS_PEQUENA = 14;

struct FilaMarcas {
  int n = 0;
  int talla = FILA_MARCAS_GRANDE;          // 20 o 14
  int icono[MARCADORES_MAX] = {};          // su índice en marcas_grandes_a8 / marcas_pequenas_a8
  TonoContador tono[MARCADORES_MAX] = {};
  int x[MARCADORES_MAX] = {};              // el centro de cada icono, respecto al de la pantalla
  int y = 0;
  bool operator==(const FilaMarcas &o) const;
};

// La fila del jugador j con los marcadores e: la primera con su centro en (x0, y) y las demás cada
// paso px a la derecha (paso < 0: hacia la izquierda), hasta max marcas, y solo las que acaban
// (su centro más media talla) antes de x_hasta (con paso < 0, después). talla, 20 o 14.
FilaMarcas fila_marcas(const DefinicionJuego &def, const EstadoMarcadores &e, int j, int x0, int y,
                       int paso, int talla, int x_hasta, int max = MARCADORES_MAX);

// Si el juego def tiene marcas o sí/no (lo que se ve en los jugadores) activos con la config c
// (paso 70.1: un marcador en NO en FORMATO no cuenta): solo entonces UNO deja sitio a la fila; si
// no, UNO es el del paso 69.
bool fila_marcas_hay(const DefinicionJuego &def, const ConfigPartida &c);
