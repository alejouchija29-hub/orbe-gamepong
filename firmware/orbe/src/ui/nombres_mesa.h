// nombres_mesa.h — Los nombres de los jugadores en MESA y DOS Y DOS (paso 62): en lugar de la
// imagen girada de "Jn" (la del script, mesa_glifos_rotulos), una que genera la placa con el
// nombre, girada hacia su jugador. Como las etiquetas de MESA (ui/etiquetas_mesa), compuesta
// con ui/texto_a8 en la Montserrat de su talla (la 24 o la 14) y girada con ui/giro_a8.
// La regla "todos o ninguno" (ui/nombre_jugador): o todos con su nombre en la misma talla, o
// todos con "Jn" de siempre. En la 24, el que no tiene nombre lleva el "Jn" del script (es de
// la 24); en la 14, también su "Jn", generado aquí en la 14 y en cada idioma (el idioma cambia
// en caliente). Los demás textos no dependen del idioma: la misma imagen para los dos.
// Por qué en la placa: los nombres se escriben en ella. Por qué solo el giro de cada uno: la
// mesa (disposición y jugadores) es la de la partida y no cambia hasta otra (el .ino los
// regenera al empezar una partida y al arrancar con la guardada), así que basta una imagen por
// jugador: caben de sobra en NOMBRES_MESA_BUFER, un búfer fijo de la PSRAM (con su trabajo,
// NOMBRES_MESA_TRABAJO) que el .ino pide una vez en setup(); sin PSRAM, "Jn".
// Sin LVGL ni memoria propia: los glifos llegan por FuenteA8 y todo va en los búferes que se le
// pasan; cada imagen empieza en un múltiplo de 4 bytes con lo de en medio a 0, así que el
// búfer entero (y su CRC32, el de la línea "NOMBRES:" del Serial) sale igual en la placa y en
// el PC. Se prueba en el PC (pruebas/prueba_nombres_mesa.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/config_partida.h"
#include "../app/idioma.h"
#include "ancho_texto.h"
#include "etiquetas_mesa.h"
#include "texto_a8.h"

// Los bytes de las imágenes y del trabajo (componer y girar uno): con el peor nombre de cada
// talla en cada mesa caben (lo comprueba prueba_nombres_mesa).
constexpr size_t NOMBRES_MESA_BUFER = 24 * 1024;   // el peor caso, ~15,5 KB
constexpr size_t NOMBRES_MESA_TRABAJO = 32 * 1024;

// Los de una partida: la talla (0: ninguno, "Jn" del script), y por jugador e idioma su imagen
// (EtiquetaMesa::giros, solo la del giro de ese jugador en esa mesa; sin hay, la del script).
// Y lo que dice la línea del Serial: cuántas imágenes, cuántos bytes y su CRC32.
struct NombresMesa {
  int talla = 0;
  EtiquetaMesa e[JUGADORES_MAX][IDIOMAS];
  int imagenes = 0;
  size_t bytes = 0;
  uint32_t crc = 0;
};

// Genera los de la partida con config c (su disposición, sus jugadores y sus nombres): con
// MESA o DOS Y DOS y algún nombre que quepa (nombres_vista, midiendo con ancho), las imágenes en
// bufer; si no, ninguna (talla 0) y true. f14 y f24 son las fuentes de las dos tallas. false si
// algo no cabe en los búferes o no se puede componer: entonces n queda sin ninguno ("Jn").
bool nombres_mesa_generar(const ConfigPartida &c, FuenteA8 &f14, FuenteA8 &f24,
                          AnchoTexto ancho, uint8_t *trabajo, size_t n_trabajo, uint8_t *bufer,
                          size_t n_bufer, NombresMesa &n);

// La imagen del jugador j en el idioma i, o nullptr: lleva el "Jn" del script.
const EtiquetaMesa *nombres_mesa_de(const NombresMesa &n, int j, Idioma i);
