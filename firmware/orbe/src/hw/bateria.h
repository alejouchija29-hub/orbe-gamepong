// bateria.h — La tensión de la alimentación, igual en todas las placas.
// Cada placa la implementa en su carpeta (la S3, por el ADC en PIN_BATERIA_ADC: hw/s3/bateria.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

// Prepara la lectura (en la S3, la atenuación del ADC). Llamar una vez, en setup().
void bateria_iniciar();

// En la S3, tensión en la red "5V" de la placa, en milivoltios (ya deshecho el divisor ×2): con
// USB es VBUS (~5000 mV); sin USB, la de la batería. Promedia varias lecturas.
uint32_t bateria_leer_mv();

// Una línea para el log del arranque: qué mide y cómo (en el P4, además, por qué se encendió y por
// qué se apagó la última vez, de los registros 0x20 y 0x21 del AXP2101).
void bateria_describir(char *texto, size_t tam);
