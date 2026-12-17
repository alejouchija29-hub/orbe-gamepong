// bus_i2c.cpp — Bus I2C con Wire (por debajo, el driver i2c_master de ESP-IDF).

#include "bus_i2c.h"

#include <Arduino.h>
#include <Wire.h>

#include "placa.h"

static bool s_iniciado = false;

bool bus_i2c_iniciar() {
  if (s_iniciado) return true;
  s_iniciado = Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, BUS_I2C_FRECUENCIA);
  return s_iniciado;
}

bool bus_i2c_escribir(uint8_t dir, uint8_t reg, const uint8_t *datos, size_t n) {
  // Una sola transacción: dirección, número de registro y los datos seguidos.
  // El dispositivo avanza solo al registro siguiente con cada byte.
  Wire.beginTransmission(dir);
  Wire.write(reg);
  if (n > 0 && Wire.write(datos, n) != n) return false;
  return Wire.endTransmission() == 0;   // 0 = todo con ACK
}

bool bus_i2c_escribir_byte(uint8_t dir, uint8_t reg, uint8_t valor) {
  return bus_i2c_escribir(dir, reg, &valor, 1);
}

bool bus_i2c_leer(uint8_t dir, uint8_t reg, uint8_t *datos, size_t n) {
  // Primero escribimos el número de registro sin STOP (endTransmission(false)) y
  // luego leemos con un START repetido, como pide el protocolo del DRV2605L.
  Wire.beginTransmission(dir);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  // Con dir uint8_t y n size_t casa exactamente con requestFrom(uint8_t, size_t, bool).
  if (Wire.requestFrom(dir, n, true) != n) return false;
  for (size_t i = 0; i < n; i++) {
    datos[i] = static_cast<uint8_t>(Wire.read());
  }
  return true;
}

bool bus_i2c_escribir16(uint8_t dir, uint16_t reg, const uint8_t *datos, size_t n) {
  Wire.beginTransmission(dir);
  Wire.write(static_cast<uint8_t>(reg >> 8));
  Wire.write(static_cast<uint8_t>(reg & 0xFF));
  if (n > 0 && Wire.write(datos, n) != n) return false;
  return Wire.endTransmission() == 0;
}

bool bus_i2c_leer16(uint8_t dir, uint16_t reg, uint8_t *datos, size_t n) {
  // Como bus_i2c_leer(): el registro sin STOP y la lectura con un START repetido.
  Wire.beginTransmission(dir);
  Wire.write(static_cast<uint8_t>(reg >> 8));
  Wire.write(static_cast<uint8_t>(reg & 0xFF));
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(dir, n, true) != n) return false;
  for (size_t i = 0; i < n; i++) {
    datos[i] = static_cast<uint8_t>(Wire.read());
  }
  return true;
}
