// bus_i2c.h — Bus I2C compartido (en la S3, háptica DRV2605L y táctil CST816; en el P4, táctil CST9217,
// PMU AXP2101, RTC e IMU).
// En C++ (bus_i2c.cpp) porque usa Wire, la librería I2C de Arduino.
// Es el único sitio donde se arranca el I2C: no usar driver/i2c.h (el driver antiguo
// de ESP-IDF choca con el nuevo que usa Wire y el programa aborta al arrancar).

#pragma once

#include <stddef.h>
#include <stdint.h>

// 300 kHz, como las demos de Waveshare (el DRV2605L admite hasta 400 kHz).
#define BUS_I2C_FRECUENCIA 300000

// Arranca Wire en PIN_I2C_SDA/PIN_I2C_SCL. Se puede llamar varias veces: solo
// arranca la primera. Devuelve false si el bus no pudo configurarse.
bool bus_i2c_iniciar();

// Escribe n bytes a partir del registro reg del dispositivo dir (dirección de 7 bits).
// Devuelve false si el dispositivo no responde (NACK) o hay un error en el bus.
bool bus_i2c_escribir(uint8_t dir, uint8_t reg, const uint8_t *datos, size_t n);

// Atajo para escribir un solo registro.
bool bus_i2c_escribir_byte(uint8_t dir, uint8_t reg, uint8_t valor);

// Lee n bytes a partir del registro reg. Devuelve false si no llegan los n bytes.
bool bus_i2c_leer(uint8_t dir, uint8_t reg, uint8_t *datos, size_t n);

// Lo mismo con registros de 16 bits (el byte alto primero), como los del CST9217 del P4.
bool bus_i2c_escribir16(uint8_t dir, uint16_t reg, const uint8_t *datos, size_t n);
bool bus_i2c_leer16(uint8_t dir, uint16_t reg, uint8_t *datos, size_t n);
