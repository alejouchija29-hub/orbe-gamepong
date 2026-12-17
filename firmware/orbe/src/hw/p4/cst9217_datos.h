// cst9217_datos.h — Cómo se interpretan los datos del táctil CST9217 del P4, sin Arduino.
// Las usa hw/p4/tactil.cpp y, como no dependen de nada, se prueban en el PC
// (pruebas/prueba_cst9217_datos.cpp). Sin el #if PLACA_P4, como hw/s3/tactil_datos: si nadie
// lo llama, el enlazador lo quita.
//
// El formato, de readTouch() de board_display.cpp (ejemplos Arduino de Waveshare para el P4).

#pragma once

#include <cstdint>
#include "../tactil.h"   // TactilPunto

// Bytes que se leen de una vez a partir del registro 0xD000.
#define CST9217_BYTES_LECTURA 10

// El panel táctil mide lo mismo que el AMOLED (466×466).
#define CST9217_LADO 466

// Decodifica los bytes leídos desde 0xD000:
//   [0] estado del primer dedo (nibble bajo 0x06 = apoyado), [1] X alta, [2] Y alta,
//   [3] X baja (nibble alto) e Y baja (nibble bajo), [5] dedos (bits 6-0), [6] 0xAB fijo.
// El chip va girado 180° respecto a la imagen: (465 − x, 465 − y). El resultado, en píxeles de
// la interfaz (ancho × ancho), que en el panel ocupa lado × lado centrado, con un aro de margen a
// cada lado (escalada: hw/p4/pantalla.c): un toque en el aro se pega al borde de la interfaz.
// Solo cuenta como pulsado con un dedo exactamente.
TactilPunto cst9217_decodificar(const uint8_t datos[CST9217_BYTES_LECTURA], int ancho, int lado, int margen);
