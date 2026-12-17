// iconos_centro.h — Los iconos del centro de la mesa ya girados (paso 55), generados en la
// placa al arrancar: el de cada contador del juego (DefContador::icono, uno de los 52 de
// src/recursos/centro a 26 px, sin girar) en cada giro de MESA (los de mesa_capsula_giro: 0,
// 90, 120, 180, 240 y 270°), girado con ui/giro_a8 alrededor de su centro geométrico (el del
// cuadrado de 26 × 26, que la vista pone en el centro de la pantalla).
// Por qué en la placa, como las etiquetas de MESA (ui/etiquetas_mesa): girar los 52 iconos a
// los 6 giros en el script costaría unos 100 KB de flash, y un juego solo usa los de sus
// contadores (Magic, 4: unos 15 KB de la PSRAM; la línea "CENTRO:" del Serial lo dice).
// Dos contadores con el mismo icono comparten sus imágenes.
// Desde el paso 70, también los de los valores de cada estado del juego (el sol y la luna de DIA
// Y NOCHE en Magic): el botón enseña el del valor que tiene (ui/centro_mesa), girado como el de la
// fila. Van detrás de los contadores, en iconos_centro_estado(m, v); comparten imágenes con los
// contadores y entre ellos igual (en Magic, 2 iconos más: unos 7 KB de la PSRAM).
//
// Sin LVGL ni memoria propia: todo en los búferes que se le pasan, en dos pasadas (como
// etiquetas_mesa): iconos_centro_bytes() mide lo que ocupan (con un búfer de trabajo,
// iconos_centro_trabajo()) e iconos_centro_generar() lo repite escribiéndolas. Cada imagen
// empieza en un múltiplo de 4 bytes (LV_DRAW_BUF_ALIGN), con lo de en medio a 0: el búfer
// entero (y su CRC32) sale igual en la placa y en el PC.
// Se prueba en el PC (pruebas/prueba_iconos_centro.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/juego.h"

// Los giros: los de mesa_capsula_giro (mesa_medidas.h), en su orden.
constexpr int ICONOS_CENTRO_GIROS = 6;

// Una imagen ya girada: sus píxeles (A8, caja[0] × caja[1], fila a fila) y su caja: {ancho,
// alto, dx, dy}, (dx, dy) dónde cae su centro respecto al centro del icono (el de la pantalla).
struct ImagenIconoCentro {
  const uint8_t *pixeles = nullptr;
  int16_t caja[4] = {0, 0, 0, 0};
};

// El icono de un contador: si lo hay (un nombre de los de src/recursos/centro) y una imagen
// por giro (el índice, el de mesa_capsula_giro).
struct IconoCentro {
  bool hay = false;
  ImagenIconoCentro giros[ICONOS_CENTRO_GIROS];
};

// Las entradas: una por contador (su índice en la definición) y, detrás, una por cada valor de
// cada estado (paso 70).
constexpr int ICONOS_CENTRO_ENTRADAS = CONTADORES_MAX + MARCADORES_MAX * MARCADOR_VALORES_MAX;
// La entrada del valor v del marcador m (un estado), o -1 fuera de rango.
constexpr int iconos_centro_estado(int m, int v) {
  return m < 0 || m >= MARCADORES_MAX || v < 0 || v >= MARCADOR_VALORES_MAX
             ? -1
             : CONTADORES_MAX + m * MARCADOR_VALORES_MAX + v;
}

// Los de un juego, por entrada. Y lo que dice la línea del Serial: cuántos iconos distintos,
// cuántas imágenes, cuántos bytes y su CRC32.
struct IconosCentro {
  IconoCentro c[ICONOS_CENTRO_ENTRADAS];
  int iconos = 0;
  int imagenes = 0;
  size_t bytes = 0;
  uint32_t crc = 0;
};

// El índice del icono con ese nombre en centro_iconos_a8 (src/recursos/centro), o -1.
int iconos_centro_indice(const char *nombre);

// Los bytes de trabajo que hacen falta para girar un icono (a cualquier giro).
size_t iconos_centro_trabajo();

// Lo que ocupan todas las imágenes de def (con lo que se deja para alinearlas), usando
// trabajo (de iconos_centro_trabajo() bytes); 0 si falla o no hay ninguna.
size_t iconos_centro_bytes(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo);

// Genera las de def en bufer (de iconos_centro_bytes() bytes) y las apunta en e. false si algo
// no cabe (e queda sin ninguna: el centro, sin icono).
bool iconos_centro_generar(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo,
                           uint8_t *bufer, size_t n_bufer, IconosCentro &e);

// El icono de la entrada indice (un contador o, paso 70, iconos_centro_estado()), o nullptr si
// no lo hay (un índice fuera de rango o un icono sin imagen).
const IconoCentro *iconos_centro_de(const IconosCentro &e, int indice);
