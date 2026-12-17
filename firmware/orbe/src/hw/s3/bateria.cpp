// bateria.cpp — Lectura de la tensión de la batería con el ADC1.
//
// Como la demo 01_ADC_Test de Waveshare: atenuación de 12 dB (ADC_11db en Arduino, el
// mismo ajuste con el nombre antiguo; mide hasta ~3,1 V) y analogReadMilliVolts(), que
// ya aplica la calibración de fábrica del chip (curva) y devuelve milivoltios en el pin.
// El pin ve la mitad de la tensión (divisor 10k/10k), así que se multiplica por 2.

#include "../placa.h"
#if PLACA_S3  // todo el fichero: solo se compila para la S3

#include "../bateria.h"

#include <Arduino.h>
#include <stdio.h>


// Divisor 10k/10k del esquemático (hoja 4): el pin ve la mitad de la tensión.
#define BATERIA_DIVISOR 2
// Lecturas que se promedian en cada bateria_leer_mv().
#define BATERIA_MUESTRAS 16

void bateria_iniciar() {
  // ADC_11db ya es el valor por defecto del core, pero se pone explícito: la medida
  // depende de él y así no cambia si el core cambia su defecto.
  analogSetPinAttenuation(PIN_BATERIA_ADC, ADC_11db);
}

void bateria_describir(char *texto, size_t tam) {
  snprintf(texto, tam, "ADC en GPIO%d, divisor x%d, %d muestras", PIN_BATERIA_ADC, BATERIA_DIVISOR, BATERIA_MUESTRAS);
}

uint32_t bateria_leer_mv() {
  // Se promedian varias lecturas seguidas porque una sola baila: el divisor es de alta
  // impedancia (10k/10k) y en el esquemático no se ve un condensador que estabilice el
  // pin, así que el muestreo del ADC lo carga y recoge ruido, sobre todo el del PWM de
  // la retroiluminación (50 kHz). 16 lecturas tardan poco (unas decenas de µs cada una).
  uint32_t suma = 0;
  for (int i = 0; i < BATERIA_MUESTRAS; i++) {
    suma += analogReadMilliVolts(PIN_BATERIA_ADC);
  }
  // Primero ×2 y luego la división (redondeando): así no se pierde precisión.
  return (suma * BATERIA_DIVISOR + BATERIA_MUESTRAS / 2) / BATERIA_MUESTRAS;
}

#endif  // PLACA_S3
