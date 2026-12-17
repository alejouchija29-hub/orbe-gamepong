// retroiluminacion.cpp — PWM de la retroiluminación con LEDC.

#include "../placa.h"
#if PLACA_S3  // todo el fichero: solo se compila para la S3

#include "../retroiluminacion.h"

#include <Arduino.h>


// 50 kHz y 8 bits (0-255), como la demo: a esa frecuencia no se nota parpadeo.
#define RETROILUMINACION_FRECUENCIA 50000
#define RETROILUMINACION_BITS       8

bool retroiluminacion_iniciar() {
  return ledcAttach(PIN_RETROILUMINACION, RETROILUMINACION_FRECUENCIA, RETROILUMINACION_BITS);
}

void retroiluminacion_brillo(uint8_t nivel) {
  ledcWrite(PIN_RETROILUMINACION, nivel);
}

#endif  // PLACA_S3
