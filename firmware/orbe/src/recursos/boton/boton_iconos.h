// boton_iconos.h — Los iconos del botón de abajo de UNO, LISTA y FOCO (paso 69): los de
// los contadores a 32 px, A8 sin girar, 32 x 32 bytes cada uno, fila a fila, en el orden de
// centro_icono_nombre (recursos/centro/centro_medidas.h), y el aviso de la batería
// crítica, del mismo lado. El botón va siempre derecho: la placa los usa tal cual. Sin LVGL.
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el
// script y volver a ejecutarlo (ver herramientas/iconos/README.md).

#pragma once

#include <stdint.h>

#define BOTON_ICONO_LADO_GEN 32
#define BOTON_ICONO_RADIO_MAX_GEN 21   // la tinta, a r <= esto
#define BOTON_ICONOS_N 52
// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px
// desde el centro del icono, redondeado hacia arriba.
#define BOTON_ICONO_TINTA_LEJOS_D 192
#define BOTON_ALERTA_TINTA_LEJOS_D 171

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t boton_iconos_a8[BOTON_ICONOS_N][BOTON_ICONO_LADO_GEN * BOTON_ICONO_LADO_GEN];
extern const uint8_t boton_alerta_a8[BOTON_ICONO_LADO_GEN * BOTON_ICONO_LADO_GEN];

#ifdef __cplusplus
}
#endif
