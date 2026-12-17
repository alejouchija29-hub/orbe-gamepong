// mesa_glifos.h — Los textos de MESA (Disposicion::Alrededor) ya girados: cada glifo
// del número ("-0123456789"), "Jn" y las cifras de la cápsula, como imágenes A8
// (solo alfa) para LVGL.
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el
// script y volver a ejecutarlo (ver herramientas/iconos/README.md).
// Mismos índices que mesa_medidas.h (las medidas y las cajas, sin LVGL). Se pintan
// como máscara con el color de image_recolor, como los iconos. NULL donde no hay
// jugador.

#pragma once

#include <lvgl.h>
#include "mesa_medidas.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const lv_image_dsc_t *const mesa_glifos_digitos[MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES][MESA_GLIFOS_N];
extern const lv_image_dsc_t *const mesa_glifos_rotulos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES];
extern const lv_image_dsc_t *const mesa_capsula_glifos[MESA_GLIFOS_GIROS][MESA_CAPSULA_N];   // por mesa_capsula_giro
extern const lv_image_dsc_t *const mesa_glifos_rotulos_dos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_JUGADORES];   // DOS Y DOS con 4

#ifdef __cplusplus
}
#endif
