// iconos_marcas.h — Los iconos de las marcas de los jugadores ya girados (paso 70.7), generados en
// la placa al arrancar, como los del centro (ui/iconos_centro): el de cada marca o sí/no del juego
// activo (DefMarcador::icono, uno de los 24 de src/recursos/marcas a 20 px), en cada giro de MESA
// (los de mesa_capsula_giro), con ui/giro_a8 alrededor de su centro. Solo los del juego activo:
// girar los 52 a los 6 giros en el script costaría ~60 KB de flash, y un juego lleva como mucho 4
// (Magic, 3: unos 7 KB de la PSRAM; la línea "MARCAS:" del Serial lo dice). Los estados no van:
// no son de nadie (los enseña el botón, ui/centro_mesa). Dos marcadores con el mismo icono
// comparten sus imágenes.
// Sin LVGL ni memoria propia, en dos pasadas (como iconos_centro): iconos_marcas_bytes() mide e
// iconos_marcas_generar() escribe, en múltiplos de 4 bytes. Se prueba en el PC
// (pruebas/prueba_iconos_centro.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/juego.h"
#include "iconos_centro.h"

// Los de un juego, por marcador (su índice en la definición; un estado, sin imagen).
struct IconosMarcas {
  IconoCentro m[MARCADORES_MAX];
  int iconos = 0;
  int imagenes = 0;
  size_t bytes = 0;
  uint32_t crc = 0;
};

// Los bytes de trabajo para girar uno (a cualquier giro).
size_t iconos_marcas_trabajo();
// Lo que ocupan las de def (0 si falla o no hay ninguna).
size_t iconos_marcas_bytes(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo);
// Las genera en bufer y las apunta en e; false si algo no cabe (e, sin ninguna).
bool iconos_marcas_generar(const DefinicionJuego &def, uint8_t *trabajo, size_t n_trabajo,
                           uint8_t *bufer, size_t n_bufer, IconosMarcas &e);
// Las del marcador m, o nullptr.
const IconoCentro *iconos_marcas_de(const IconosMarcas &e, int m);
// Cuántos marcadores de def se ven en los jugadores (marcas y sí/no): las imágenes que crea la
// vista por jugador.
int iconos_marcas_por_jugador(const DefinicionJuego &def);
