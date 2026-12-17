// etiquetas_mesa.h — Las etiquetas de MESA de un juego ("VIDAS" bajo el número, girada
// hacia su jugador), generadas en la placa al arrancar (paso 50.3): la de cada contador
// (su table_label, DefContador::etiqueta_mesa) en cada giro de MESA (los de
// mesa_capsula_giro: 0, 90, 120, 180, 240 y 270°), compuestas con ui/texto_a8 en la
// Montserrat Medium 14 de FRENTE (montserrat_texto_14) y giradas con ui/giro_a8.
// Por qué en la placa y no en el script del PC, como "Jn" y los números: los juegos llegan
// por el USB (paso 48) y la placa no sabe qué etiquetas tendrá hasta que lee el suyo.
// Por qué todas al arrancar: cambiar de juego ya reinicia la placa, y el número de
// jugadores cambia en caliente (así solo hay que cambiar de imagen). Son pocos ms y unas
// decenas de KB de la PSRAM (paso 50: la línea "MESA:" del Serial lo dice).
// Una por contador, no por idioma (paso 63): el juego está en un idioma, y cambiar el de
// la placa en DISPOSITIVO no cambia sus textos. Hasta el paso 62 se hacían las de los dos
// idiomas (el doble de PSRAM y de tiempo al arrancar).
//
// Sin LVGL ni memoria propia: los glifos llegan por FuenteA8 y todo va en los búferes que
// se le pasan. En dos pasadas, porque lo que ocupa cada imagen recortada no se sabe sin
// girarla: etiquetas_mesa_bytes() lo mide (con un búfer de trabajo,
// etiquetas_mesa_trabajo()) y etiquetas_mesa_generar() lo repite escribiendo las
// imágenes. Cada imagen empieza en un múltiplo de 4 bytes (LV_DRAW_BUF_ALIGN), con lo de en
// medio a 0: así el búfer entero (y su CRC32) sale igual en la placa y en el PC.
// Dos contadores con el mismo texto comparten sus imágenes.
// Se prueba en el PC (pruebas/prueba_etiquetas_mesa.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/juego.h"
#include "texto_a8.h"

// Los giros de MESA: los de mesa_capsula_giro (mesa_medidas.h), en su orden.
constexpr int ETIQUETAS_MESA_GIROS = 6;

// Una imagen ya girada: sus píxeles (A8, caja[0] × caja[1], fila a fila) y su caja, como
// las de mesa_medidas.h: {ancho, alto, dx, dy}, dx y dy dónde cae su centro respecto a la
// referencia girada (el centro de la tinta, ui/giro_a8).
struct ImagenEtiquetaMesa {
  const uint8_t *pixeles = nullptr;
  int16_t caja[4] = {0, 0, 0, 0};
};

// La etiqueta de un contador: si la hay (un texto que se puede componer y
// con tinta), lo que mide su referencia sin girar (ancho y alto, pares, en 1/16 px, como
// las tintas de mesa_medidas.h) y una imagen por giro (el índice, el de mesa_capsula_giro).
struct EtiquetaMesa {
  bool hay = false;
  int16_t tinta[2] = {0, 0};
  ImagenEtiquetaMesa giros[ETIQUETAS_MESA_GIROS];
};

// Las de un juego: por contador (su índice en la definición). Y lo que dice la línea del
// Serial: cuántos textos distintos, cuántas imágenes, cuántos bytes y su CRC32.
struct EtiquetasMesa {
  EtiquetaMesa e[CONTADORES_MAX];
  int textos = 0;
  int imagenes = 0;
  size_t bytes = 0;
  uint32_t crc = 0;
};

// Los bytes de trabajo que hacen falta para generar las de def (componer un texto y girarlo).
size_t etiquetas_mesa_trabajo(const DefinicionJuego &def, FuenteA8 &f);

// Lo que ocupan todas las imágenes de def (con lo que se deja para alinearlas), usando
// trabajo (de etiquetas_mesa_trabajo() bytes); 0 si falla o no hay ninguna.
size_t etiquetas_mesa_bytes(const DefinicionJuego &def, FuenteA8 &f, uint8_t *trabajo,
                            size_t n_trabajo);

// Genera las de def en bufer (de etiquetas_mesa_bytes() bytes) y las apunta en e. false
// si algo no cabe o no se puede componer (e queda sin ninguna: MESA, sin etiquetas).
bool etiquetas_mesa_generar(const DefinicionJuego &def, FuenteA8 &f, uint8_t *trabajo,
                            size_t n_trabajo, uint8_t *bufer, size_t n_bufer,
                            EtiquetasMesa &e);

// La etiqueta del contador indice, o nullptr si no la hay (un índice fuera de rango o un
// texto sin imágenes).
const EtiquetaMesa *etiquetas_mesa_de(const EtiquetasMesa &e, int indice);
