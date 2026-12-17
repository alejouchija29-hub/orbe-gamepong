// retroiluminacion.h — El brillo de la pantalla, igual en todas las placas.
// Cada placa lo implementa en su carpeta (la S3, por PWM con LEDC en hw/s3/retroiluminacion.cpp).

#pragma once

#include <stdint.h>

// Prepara el brillo (en la S3, el PWM en PIN_RETROILUMINACION). La luz queda apagada hasta llamar a
// retroiluminacion_brillo(). Devuelve false si no pudo.
bool retroiluminacion_iniciar();

// Ajusta el brillo: 0 apagada, 255 máximo.
void retroiluminacion_brillo(uint8_t nivel);
