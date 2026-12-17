// tactil.cpp — Driver mínimo del CST816 (registros según las demos de Waveshare y
// la hoja de registros del CST816S de Hynitron).
//
// El chip guarda el último toque en los registros 0x00..0x06: basta con leerlos
// desde 0x00 de una vez. Su identidad está en 0xA7 (ChipID), 0xA8 (ProjID) y
// 0xA9 (FwVersion).

#include "../placa.h"
#if PLACA_S3  // todo el fichero: solo se compila para la S3

#include "../tactil.h"
#include "tactil_datos.h"

#include <Arduino.h>
#include <stdio.h>

#include "../bus_i2c.h"

// Dirección de 7 bits del CST816 (fija).
#define TACTIL_DIRECCION_I2C 0x15

// ---- Registros -------------------------------------------------------------------
#define TACTIL_REG_DATOS     0x00   // 0x00..0x06: gesto, dedos y coordenadas
#define TACTIL_REG_CHIP_ID   0xA7
#define TACTIL_REG_PROYECTO  0xA8
#define TACTIL_REG_VERSION   0xA9
// DisAutoSleep: 0 (por defecto) = auto-sueño activo; distinto de 0 lo desactiva.
// Con el auto-sueño el chip pasa a standby tras ~2 s sin toques y entonces no
// contesta por I2C. Desactivado siempre contesta, así que un fallo de lectura es un
// error real. Cuesta ~1,6 mA más en reposo.
#define TACTIL_REG_SIN_AUTOSUENO 0xFE

// ---- Tiempos (los mismos órdenes que usan las demos de Waveshare) ----------------
#define TACTIL_RESET_BAJO_MS     10    // RST a 0 para reiniciar
#define TACTIL_ESPERA_RESET_MS   50    // tras soltar RST, antes del primer I2C
#define TACTIL_ESPERA_ID_MS      200   // tiempo máximo para que conteste a 0xA7
#define TACTIL_REINTENTO_ID_MS   10

static uint8_t s_id = 0;
static uint8_t s_proyecto = 0;
static uint8_t s_version = 0;
static const char *s_error = "";      // paso que falló en tactil_iniciar ("" si ninguno)
static char s_error_texto[40];        // para los mensajes que llevan un valor
static uint32_t s_fallos = 0;

static bool leer(uint8_t reg, uint8_t &valor) {
  return bus_i2c_leer(TACTIL_DIRECCION_I2C, reg, &valor, 1);
}

bool tactil_iniciar() {
  s_id = 0;
  s_proyecto = 0;
  s_version = 0;
  s_error = "";
  if (!bus_i2c_iniciar()) {
    s_error = "bus I2C no arrancó";
    return false;
  }

  // Reinicio por hardware: RST a 0 un momento y lo soltamos. Así partimos de un
  // estado conocido y, además, el chip queda despierto un rato para contestar.
  pinMode(PIN_TACTIL_RST, OUTPUT);
  digitalWrite(PIN_TACTIL_RST, LOW);
  delay(TACTIL_RESET_BAJO_MS);
  digitalWrite(PIN_TACTIL_RST, HIGH);
  delay(TACTIL_ESPERA_RESET_MS);

  // ¿Hay un CST816 al otro lado? Tras el reinicio puede tardar en contestar:
  // reintentamos hasta TACTIL_ESPERA_ID_MS.
  uint8_t id = 0;
  const unsigned long inicio = millis();
  while (!leer(TACTIL_REG_CHIP_ID, id)) {
    if (millis() - inicio > TACTIL_ESPERA_ID_MS) {
      s_error = "0xA7 sin respuesta en 0x15";
      return false;
    }
    delay(TACTIL_REINTENTO_ID_MS);
  }
  s_id = id;
  // 0xB4 = CST816S, 0xB5 = CST816T, 0xB6 = CST816D, 0xB7 = CST820 (tactil_modelo()).
  if (id < 0xB4 || id > 0xB7) {
    snprintf(s_error_texto, sizeof(s_error_texto), "ChipID inesperado 0x%02X", id);
    s_error = s_error_texto;
    return false;
  }

  if (!leer(TACTIL_REG_PROYECTO, s_proyecto)) {
    s_error = "0xA8 sin respuesta";
    return false;
  }
  if (!leer(TACTIL_REG_VERSION, s_version)) {
    s_error = "0xA9 sin respuesta";
    return false;
  }

  // Desactivamos el auto-sueño y lo releemos para comprobar que se ha quedado.
  if (!bus_i2c_escribir_byte(TACTIL_DIRECCION_I2C, TACTIL_REG_SIN_AUTOSUENO, 0x01)) {
    s_error = "escritura de DisAutoSleep (0xFE)";
    return false;
  }
  uint8_t sin_autosueno = 0;
  if (!leer(TACTIL_REG_SIN_AUTOSUENO, sin_autosueno)) {
    s_error = "0xFE sin respuesta";
    return false;
  }
  if (sin_autosueno != 0x01) {
    snprintf(s_error_texto, sizeof(s_error_texto), "DisAutoSleep no se quedó a 1 (0x%02X)",
             sin_autosueno);
    s_error = s_error_texto;
    return false;
  }
  return true;
}

void tactil_describir(char *texto, size_t tam) {
  snprintf(texto, tam, "%s en 0x%02X, id 0x%02X, proyecto 0x%02X, fw 0x%02X",
           tactil_modelo(s_id), TACTIL_DIRECCION_I2C, s_id, s_proyecto, s_version);
}

const char *tactil_error() {
  return s_error;
}

bool tactil_leer(TactilPunto &punto) {
  uint8_t datos[TACTIL_BYTES_LECTURA];
  if (!bus_i2c_leer(TACTIL_DIRECCION_I2C, TACTIL_REG_DATOS, datos, TACTIL_BYTES_LECTURA)) {
    punto.pulsado = false;
    s_fallos++;
    return false;
  }
  punto = tactil_decodificar(datos);
  return true;
}

uint32_t tactil_fallos() {
  return s_fallos;
}

#endif  // PLACA_S3
