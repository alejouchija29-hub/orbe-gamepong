// pantalla_p4.h — Lo del CO5300 que no está en pantalla.h: el brillo es un comando al panel (DCS 0x51), no una
// retroiluminación aparte. Solo lo usa hw/p4/retroiluminacion.cpp.

#pragma once

#include <stdint.h>
#include "esp_err.h"

// El lado de la interfaz en el AMOLED: el panel entero, 360 × 1,294 (opción A del plan). El cristal del P4 enseña
// los 466 px (medido el 7-dic con un patrón de aros); el de la S3 tapa lo que la interfaz pinta más allá de
// PANTALLA_P4_RADIO_UI, que aquí se recorta en redondo: sin el recorte, se veían en recto los bordes del cuadrado.
// Lo usa también el táctil.
#define PANTALLA_P4_LADO 466
// Hasta dónde se ve la interfaz, en píxeles de la interfaz desde su centro: lo que enseña el cristal de la S3
// (MESA_RADIO_CRISTAL de ui/mesa.h es 178, «o en su borde»).
#define PANTALLA_P4_RADIO_UI 179

#ifdef __cplusplus
extern "C" {
#endif

// El brillo del AMOLED: 0 negro, 255 máximo. Antes de pantalla_iniciar() da ESP_ERR_INVALID_STATE.
esp_err_t pantalla_p4_brillo(uint8_t nivel);

#ifdef __cplusplus
}
#endif
