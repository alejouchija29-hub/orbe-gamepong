// marcas_iconos.h — Los iconos de las marcas de los jugadores (paso 70.7): los de los
// contadores a 20 px (las mesas, UNO y LISTA) y a 14 px (las tarjetas de FOCO), A8 sin girar,
// fila a fila, en el orden de centro_icono_nombre (recursos/centro/centro_medidas.h). Las mesas
// los giran en la placa (ui/iconos_marcas). Sin LVGL.
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el
// script y volver a ejecutarlo (ver herramientas/iconos/README.md).

#pragma once

#include <stdint.h>

#define MARCAS_LADO_GRANDE_GEN 20
#define MARCAS_LADO_PEQUENO_GEN 14
#define MARCAS_ICONOS_N 52
// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px
// desde el centro del icono, redondeado hacia arriba.
#define MARCAS_GRANDE_TINTA_LEJOS_D 129
#define MARCAS_PEQUENO_TINTA_LEJOS_D 87

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t marcas_grandes_a8[MARCAS_ICONOS_N][MARCAS_LADO_GRANDE_GEN * MARCAS_LADO_GRANDE_GEN];
extern const uint8_t marcas_pequenas_a8[MARCAS_ICONOS_N][MARCAS_LADO_PEQUENO_GEN * MARCAS_LADO_PEQUENO_GEN];

#ifdef __cplusplus
}
#endif
