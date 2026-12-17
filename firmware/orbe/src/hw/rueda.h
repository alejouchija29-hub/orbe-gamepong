// rueda.h — Lectura de la rueda (doble interruptor bidireccional Alps SSCM110100).
// Está en C (rueda.c); extern "C" permite llamarlo desde el .ino (C++).

#pragma once

#include <stdbool.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// Configura GPIO8 y GPIO7 como entradas y arranca un esp_timer que las muestrea cada 3 ms.
esp_err_t rueda_iniciar(void);

// Devuelve los pasos acumulados desde la última llamada (+ hacia A, − hacia B)
// y pone el contador a 0.
int rueda_tomar_pasos(void);

// true si la rueda está quieta del todo: las dos líneas en alto ahora, el muestreador
// sin un contacto a medias (ni una muestra baja por contar) y ningún paso sin recoger.
// Para dormir (paso 43): la placa despierta cuando una línea baja, así que con una ya
// baja despertaría al momento, y un paso sin recoger se perdería hasta despertar.
bool rueda_en_reposo(void);

#ifdef __cplusplus
}
#endif
