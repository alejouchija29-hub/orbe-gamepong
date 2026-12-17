// tactil.cpp (P4) — Driver mínimo del táctil CST9217 (0x5A), según board_display.cpp de los
// ejemplos Arduino de Waveshare para el P4: reinicio por RST, una escritura que lo deja listo y,
// en cada lectura, 10 bytes desde el registro 0xD000 (registros de 16 bits). Cómo se leen esos
// bytes, en cst9217_datos (probado en el PC).
//
// La identidad (tipo de chip y proyecto, registro 0xD204, en el modo de comandos que abre 0xD101)
// solo va al log: si no contesta, el táctil sigue.

#include "../placa.h"
#if PLACA_P4  // todo el fichero: solo se compila para el P4

#include "../tactil.h"
#include "cst9217_datos.h"

#include <Arduino.h>
#include <stdio.h>

#include "../bus_i2c.h"
#include "../pantalla.h"
#include "pantalla_p4.h"

#define TACTIL_DIRECCION_I2C 0x5A

#define TACTIL_REG_DATOS     0xD000   // 10 bytes: estado, coordenadas, dedos y 0xAB
#define TACTIL_REG_COMANDOS  0xD101   // abre el modo de comandos (lo que escribe Waveshare al arrancar)
#define TACTIL_REG_INFO      0xD204   // 4 bytes: proyecto (16 bits) y tipo de chip (16 bits)

#define TACTIL_RESET_BAJO_MS    10
#define TACTIL_ESPERA_RESET_MS  50
#define TACTIL_ESPERA_INFO_MS   10

static const int TACTIL_MARGEN = (CST9217_LADO - PANTALLA_P4_LADO) / 2;

static uint16_t s_tipo = 0;
static uint16_t s_proyecto = 0;
static bool s_con_info = false;
static const char *s_error = "";
static uint32_t s_fallos = 0;

bool tactil_iniciar() {
  s_error = "";
  s_con_info = false;
  if (!bus_i2c_iniciar()) {
    s_error = "bus I2C no arrancó";
    return false;
  }
  pinMode(PIN_TACTIL_INT, INPUT_PULLUP);   // sin usar aún: se sondea por I2C, como en la S3
  pinMode(PIN_TACTIL_RST, OUTPUT);
  digitalWrite(PIN_TACTIL_RST, LOW);
  delay(TACTIL_RESET_BAJO_MS);
  digitalWrite(PIN_TACTIL_RST, HIGH);
  delay(TACTIL_ESPERA_RESET_MS);

  // Los mismos 4 bytes que manda Waveshare (D1 01 D1 01): el registro 0xD101 y otra vez D1 01.
  const uint8_t comandos[] = {0xD1, 0x01};
  if (!bus_i2c_escribir16(TACTIL_DIRECCION_I2C, TACTIL_REG_COMANDOS, comandos, sizeof comandos)) {
    s_error = "0xD101 sin respuesta en 0x5A";
    return false;
  }
  delay(TACTIL_ESPERA_INFO_MS);
  uint8_t info[4];
  if (bus_i2c_leer16(TACTIL_DIRECCION_I2C, TACTIL_REG_INFO, info, sizeof info)) {
    s_proyecto = (uint16_t)(info[0] | (info[1] << 8));
    s_tipo = (uint16_t)(info[2] | (info[3] << 8));
    s_con_info = true;
  }
  // Que la lectura de datos contesta (sin dedo, los bytes no cuentan como toque).
  uint8_t datos[CST9217_BYTES_LECTURA];
  if (!bus_i2c_leer16(TACTIL_DIRECCION_I2C, TACTIL_REG_DATOS, datos, sizeof datos)) {
    s_error = "0xD000 sin respuesta";
    return false;
  }
  return true;
}

void tactil_describir(char *texto, size_t tam) {
  if (s_con_info) {
    snprintf(texto, tam, "CST9217 en 0x%02X, tipo 0x%04X, proyecto 0x%04X, interfaz a %d px, aro de %d px", TACTIL_DIRECCION_I2C,
             s_tipo, s_proyecto, PANTALLA_P4_LADO, TACTIL_MARGEN);
  } else {
    snprintf(texto, tam, "CST9217 en 0x%02X (sin tipo: 0xD204 no contestó), aro de %d px", TACTIL_DIRECCION_I2C,
             TACTIL_MARGEN);
  }
}

const char *tactil_error() {
  return s_error;
}

bool tactil_leer(TactilPunto &punto) {
  uint8_t datos[CST9217_BYTES_LECTURA];
  if (!bus_i2c_leer16(TACTIL_DIRECCION_I2C, TACTIL_REG_DATOS, datos, sizeof datos)) {
    punto.pulsado = false;
    s_fallos++;
    return false;
  }
  punto = cst9217_decodificar(datos, PANTALLA_ANCHO, PANTALLA_P4_LADO, TACTIL_MARGEN);
  return true;
}

uint32_t tactil_fallos() {
  return s_fallos;
}

#endif  // PLACA_P4
