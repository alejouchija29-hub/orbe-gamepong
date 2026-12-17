// placa.h — Elige la placa para la que se compila: incluye sus pines y capacidades.
// La placa la dice el core (CONFIG_IDF_TARGET_* de sdkconfig.h, según el FQBN del perfil de
// sketch.yaml): no hay opción propia. Solo macros: se puede incluir desde C y desde C++.
// Todo lo que dependa de la placa sale de aquí; nunca se incluye placa_s3.h directamente.
// Lo que solo es de una placa vive en su carpeta (hw/s3/, hw/p4/) y se envuelve entero en #if PLACA_S3 o PLACA_P4:
// Arduino compila todo src/, también lo de las otras placas.

#pragma once

#include "sdkconfig.h"

#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define PLACA_S3 1
#include "s3/placa_s3.h"   // Waveshare ESP32-S3-Knob-Touch-LCD-1.8
#elif defined(CONFIG_IDF_TARGET_ESP32P4)
#define PLACA_P4 1
#include "p4/placa_p4.h"   // Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75
#else
#error "Placa sin soporte: Orbe compila para la ESP32-S3-Knob-Touch-LCD-1.8 y la ESP32-P4-Knob-Touch-AMOLED-1.75"
#endif
