// tactil_datos.h — Cómo se interpretan los registros del táctil CST816, sin Arduino.
// Las usa hw/s3/tactil.cpp y, como no dependen de nada, se pueden probar en el PC (pruebas/).
// No lleva el #if PLACA_S3: compila en cualquier sitio y, si nadie lo llama, el enlazador lo quita.

#pragma once

#include <cstdint>

#include "../tactil.h"   // TactilPunto

// Bytes que se leen de una vez a partir del registro 0x00 (registros 0x00..0x06).
#define TACTIL_BYTES_LECTURA 7

// Tamaño del panel táctil en píxeles (el mismo que la pantalla).
#define TACTIL_ANCHO 360
#define TACTIL_ALTO  360

// Decodifica los bytes leídos desde el registro 0x00:
//   [1] GestureID, [2] FingerNum, [3] evento (bits 7-6) y X alta (bits 3-0), [4] X baja,
//   [5] Y alta (bits 3-0), [6] Y baja.
// Solo cuenta como pulsado si FingerNum es 1 (0 o 0xFF = sin toque). Las coordenadas
// se limitan al tamaño del panel.
TactilPunto tactil_decodificar(const uint8_t datos[TACTIL_BYTES_LECTURA]);

// Nombre del modelo según el ChipID (registro 0xA7), p. ej. 0xB5 → "CST816T".
// "desconocido" si no es uno de los conocidos. La cadena es estática.
const char *tactil_modelo(uint8_t chip_id);
