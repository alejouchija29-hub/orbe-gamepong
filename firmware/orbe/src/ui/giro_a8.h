// giro_a8.h — Girar una imagen A8 (un texto compuesto con ui/texto_a8) y recortarla a su
// tinta (paso 50.2), como hacía herramientas/iconos/generar_iconos.py con las etiquetas de
// MESA hasta el paso 48: la imagen, con ancho y alto pares, y (dx, dy), dónde cae su
// centro respecto a la referencia del texto. Con eso ui/pose_mesa sabe dónde ponerla.
// Sin LVGL ni memoria propia: todo en el búfer de trabajo que se le pasa (en la placa, de
// la PSRAM). Se prueba en el PC (pruebas/prueba_giro_a8.cpp).
//
// La referencia del texto es el centro de su tinta (lo que tiene algún alfa), alargada a
// ancho y alto pares por la derecha y por abajo (giro_a8_referencia()): así ese centro cae
// entre dos píxeles, como en las imágenes del script, y el recorte, de lados pares, tiene
// su esquina en un píxel entero. Alargar por abajo deja la tinta de arriba justo a medio
// alto de la referencia: es el lado que mira al número en MESA (ui/pose_mesa).
//
// Cómo se gira: en el sentido de las agujas del reloj (con y hacia abajo, como ui/mesa),
// píxel a píxel del resultado hacia atrás: para el centro de cada píxel se busca de dónde
// viene en la imagen (girándolo al revés) y se mezclan los 4 píxeles de alrededor
// (bilineal). Con 0, 90, 180 y 270° cae justo en el centro de un píxel y sale exacto, sin
// mezclar nada (con 2 y 4 jugadores, la etiqueta es la de FRENTE píxel a píxel). Con 120 y
// 240° (3 jugadores) se mezcla, y lo que queda en DADO_TINTA_MIN o menos (el rastro de la
// mezcla, invisible) se pone a 0 para que no agrande la caja.
// Todo con enteros en coma fija (el coseno y el seno, en 1/65536): sin float ni double,
// el PC y la placa dan los mismos bytes y se pueden comparar con un CRC32.

#pragma once

#include <stddef.h>
#include <stdint.h>

// Lo que se pone a 0 tras girar: el DADO_TINTA_MIN del script (el antialias de 1 a 3 no
// se ve y solo agrandaría la caja).
constexpr int GIRO_A8_TINTA_MIN = 3;

// Un rectángulo de una imagen, en px desde su esquina de arriba a la izquierda. hay es
// false si no tiene nada (una imagen sin tinta).
struct RectA8 {
  bool hay = false;
  int x = 0, y = 0;
  int ancho = 0, alto = 0;
};

// La imagen ya girada y recortada: su ancho y su alto (pares) y dónde cae su centro
// respecto a la referencia girada, en px (como las cajas de mesa_medidas.h).
struct CajaGiroA8 {
  int ancho = 0, alto = 0;
  int dx = 0, dy = 0;
};

// La tinta de la imagen (de ancho × alto, fila a fila): lo que tiene un alfa mayor que
// umbral.
RectA8 giro_a8_tinta(const uint8_t *imagen, int ancho, int alto, int umbral);

// La referencia del texto (ver arriba): su tinta (alfa > 0) con ancho y alto pares. Puede
// salirse 1 px de la imagen por la derecha o por abajo: ese píxel cuenta como vacío.
RectA8 giro_a8_referencia(const uint8_t *imagen, int ancho, int alto);

// Si se sabe girar giro grados: los múltiplos de 30 (los de MESA son 0, 90, 120, 180, 240
// y 270).
bool giro_a8_sabe(int giro);

// Los bytes de trabajo que necesita giro_a8_girar() con una referencia de ancho × alto:
// los del lienzo donde cabe girada. 0 si no sabe girar giro.
size_t giro_a8_trabajo(int ancho, int alto, int giro);

// Gira la imagen (de ancho × alto) giro grados alrededor del centro de ref (la de
// giro_a8_referencia()) y la recorta a su tinta con lados pares. El recorte queda al
// principio de trabajo (caja.ancho × caja.alto bytes, fila a fila), y en caja sus medidas.
// false (nada útil en trabajo) si no sabe girar giro, si ref no tiene tinta o no cabe en
// capacidad bytes (giro_a8_trabajo()).
bool giro_a8_girar(const uint8_t *imagen, int ancho, int alto, const RectA8 &ref, int giro,
                   uint8_t *trabajo, size_t capacidad, CajaGiroA8 &caja);
