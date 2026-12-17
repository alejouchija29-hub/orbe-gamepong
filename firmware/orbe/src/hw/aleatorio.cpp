// aleatorio.cpp — La fuente de números al azar de la placa.
//
// esp_random() lee el generador de números aleatorios por hardware (RNG) del ESP32-S3.
// Según la documentación de ESP-IDF
// (https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/system/random.html),
// sus números son aleatorios de verdad solo si hay una fuente de ruido activa: la radio
// (Wi-Fi o Bluetooth), el ADC interno o bootloader_random_enable(). Sin ninguna, como
// aquí, el resultado es pseudoaleatorio: impredecible para jugar, pero no vale para
// criptografía. Se decidió que basta para un dado de mesa y no llamar a
// bootloader_random_enable(): ocupa el ADC y hay que apagarlo antes de usar el Wi-Fi,
// y así no choca con un Wi-Fi futuro.

#include "aleatorio.h"

#include <esp_random.h>   // de ESP-IDF (componente esp_hw_support)

uint32_t aleatorio_u32() {
  return esp_random();
}
