// iconos_radial.h — El aviso de la batería crítica del centro de la mesa ya girado (paso 57),
// generado en la placa al arrancar, como los iconos del centro (ui/iconos_centro): la batería
// vacía de 26 px (radial_alerta_a8 de src/recursos/radial, sin girar) a los giros de MESA
// distintos de 0 (90, 120, 180, 240 y 270°: los de mesa_capsula_giro), girada con ui/giro_a8
// alrededor de su centro geométrico. Alterna con el icono del centro (centro_alerta()), que mira
// al jugador: por eso va girada. El giro 0 no se genera: es la imagen de la flash tal cual (así,
// sin PSRAM, el aviso sale derecho).
// Hasta el retoque del paso 59 giraba también los iconos del menú radial (los de los contadores
// del juego y de los atajos, 40 px); desde entonces el radial va siempre derecho y los usa tal
// cual de la flash. El nombre del módulo se queda: el aviso vive en src/recursos/radial.
//
// Sin LVGL ni memoria propia: todo en los búferes que se le pasan, en dos pasadas (como
// iconos_centro): iconos_radial_bytes() mide e iconos_radial_generar() escribe. Cada imagen
// empieza en un múltiplo de 4 bytes, con lo de en medio a 0: el búfer entero (y su CRC32) sale
// igual en la placa y en el PC (la línea "RADIAL:" del Serial).
// Se prueba en el PC (pruebas/prueba_iconos_radial.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "iconos_centro.h"

// Las imágenes del aviso por giro (el índice, el de mesa_capsula_giro; la 0 sin generar,
// pixeles nullptr). Y lo que dice la línea del Serial: cuántos iconos (el aviso), cuántas
// imágenes, bytes y CRC32.
struct IconosRadial {
  ImagenIconoCentro alerta[ICONOS_CENTRO_GIROS];
  int iconos = 0;
  int imagenes = 0;
  size_t bytes = 0;
  uint32_t crc = 0;
};

// Los bytes de trabajo que hacen falta para girar el aviso (a cualquier giro).
size_t iconos_radial_trabajo();

// Lo que ocupan todas las imágenes (con el alineado); 0 si falla.
size_t iconos_radial_bytes(uint8_t *trabajo, size_t n_trabajo);

// Las genera en bufer (de iconos_radial_bytes() bytes) y las apunta en e. false si algo no cabe
// (e queda vacío: el aviso, derecho).
bool iconos_radial_generar(uint8_t *trabajo, size_t n_trabajo, uint8_t *bufer, size_t n_bufer,
                           IconosRadial &e);

// La imagen del aviso en el giro de índice g (1..5), o nullptr si no se generó.
const ImagenIconoCentro *iconos_radial_alerta(const IconosRadial &e, int g);
