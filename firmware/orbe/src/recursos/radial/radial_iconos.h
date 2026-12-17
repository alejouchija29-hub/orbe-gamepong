// radial_iconos.h — Los iconos del menú radial (paso 57): A8 sin girar, fila a fila, en el
// orden de radial_icono_nombre (radial_medidas.h), de 40 x 40 bytes; y el aviso de la
// batería crítica, de 26 x 26. Los del menú van derechos; el aviso lo gira la placa al
// arrancar (ui/iconos_radial), como los del centro de la mesa. Sin LVGL.
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.

#pragma once

#include <stdint.h>
#include "radial_medidas.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t radial_iconos_a8[RADIAL_ICONOS_N][RADIAL_ICONO_LADO_GEN * RADIAL_ICONO_LADO_GEN];
extern const uint8_t radial_alerta_a8[RADIAL_ALERTA_LADO_GEN * RADIAL_ALERTA_LADO_GEN];

#ifdef __cplusplus
}
#endif
