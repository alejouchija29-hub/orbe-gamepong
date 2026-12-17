// bateria.cpp (P4) — La alimentación con el PMU AXP2101 (0x34) por I2C, con los registros del
// ejemplo 05_axp2101 de Waveshare. Para no cambiar nada por encima (app/bateria, el .ino), da lo
// mismo que la red "5V" de la S3: con USB, la tensión del VBUS (~5000 mV); sin USB, la de la
// batería. Los raíles del PMU no se tocan: solo se encienden sus medidas (ADC) de VBUS y batería.

#include "../placa.h"
#if PLACA_P4  // todo el fichero: solo se compila para el P4

#include "../bateria.h"
#include "bateria_p4.h"

#include "../bus_i2c.h"

#include <stdio.h>

#define AXP_DIRECCION_I2C 0x34

#define AXP_REG_ESTADO1   0x00   // bit 5: VBUS bueno; bit 3: hay batería
#define AXP_REG_ESTADO2   0x01   // bit 3 a 1: el VBUS no entra (aunque esté)
#define AXP_REG_ID        0x03   // 0x4A (0x47 en otras tiradas)
#define AXP_REG_ENCENDIDO 0x20   // por qué se encendió (bits: datasheet, «PWRON status»)
#define AXP_REG_APAGADO   0x21   // por qué se apagó la última vez («PWROFF status»)
#define AXP_REG_ADC       0x30   // canales del ADC: bit 0 batería, bit 2 VBUS
#define AXP_REG_BATERIA   0x34   // 0x34-0x35: 13 bits, mV
#define AXP_REG_VBUS      0x38   // 0x38-0x39: 14 bits, mV

#define AXP_ADC_BATERIA (1u << 0)
#define AXP_ADC_VBUS    (1u << 2)

// Lo que se devuelve si el PMU no contesta: como con USB, para no avisar de una batería baja falsa.
#define BATERIA_SIN_PMU_MV 5000

static bool s_pmu = false;
static uint8_t s_id = 0;
static uint8_t s_encendido = 0;
static uint8_t s_apagado = 0;
static bool s_motivos = false;
static bool s_vbus = true;   // bateria_p4_hay_vbus()

bool bateria_p4_hay_vbus() { return s_vbus; }

static bool leer_mv(uint8_t reg, uint8_t mascara_alta, uint32_t &mv) {
  uint8_t d[2];
  if (!bus_i2c_leer(AXP_DIRECCION_I2C, reg, d, sizeof d)) return false;
  mv = ((uint32_t)(d[0] & mascara_alta) << 8) | d[1];
  return true;
}

void bateria_iniciar() {
  uint8_t id = 0, adc = 0;
  if (!bus_i2c_iniciar() || !bus_i2c_leer(AXP_DIRECCION_I2C, AXP_REG_ID, &id, 1)) return;
  if (id != 0x4A && id != 0x47) return;
  s_id = id;
  // Por qué se encendió y por qué se apagó la última vez: solo para el log (bateria_describir).
  s_motivos = bus_i2c_leer(AXP_DIRECCION_I2C, AXP_REG_ENCENDIDO, &s_encendido, 1) &&
              bus_i2c_leer(AXP_DIRECCION_I2C, AXP_REG_APAGADO, &s_apagado, 1);
  if (!bus_i2c_leer(AXP_DIRECCION_I2C, AXP_REG_ADC, &adc, 1)) return;
  const uint8_t con = adc | AXP_ADC_BATERIA | AXP_ADC_VBUS;
  if (con != adc && !bus_i2c_escribir_byte(AXP_DIRECCION_I2C, AXP_REG_ADC, con)) return;
  s_pmu = true;
}

// Los motivos de los registros 0x20 y 0x21, por bit (el primero que esté puesto basta para el log).
static const char *const ENCENDIDO[8] = {"tecla", "IRQ", "VBUS", "carga", "bateria", "ENMODE", "?", "?"};
static const char *const APAGADO[8] = {"tecla larga", "software", "tecla", "VSYS bajo", "VBUS alto",
                                       "DCDC bajo", "DCDC alto", "temperatura"};

static void motivos(char *texto, size_t tam, uint8_t bits, const char *const nombres[8]) {
  size_t n = 0;
  texto[0] = '\0';
  for (int b = 0; b < 8 && n < tam; b++) {
    if (bits & (1u << b)) n += snprintf(texto + n, tam - n, "%s%s", n ? "+" : "", nombres[b]);
  }
  if (n == 0) snprintf(texto, tam, "-");
}

void bateria_describir(char *texto, size_t tam) {
  if (!s_pmu) {
    snprintf(texto, tam, "AXP2101 en 0x%02X sin respuesta (se da %u mV)", AXP_DIRECCION_I2C, BATERIA_SIN_PMU_MV);
    return;
  }
  if (!s_motivos) {
    snprintf(texto, tam, "AXP2101 en 0x%02X (id 0x%02X)", AXP_DIRECCION_I2C, s_id);
    return;
  }
  char encendido[48], apagado[96];
  motivos(encendido, sizeof encendido, s_encendido, ENCENDIDO);
  motivos(apagado, sizeof apagado, s_apagado, APAGADO);
  snprintf(texto, tam, "AXP2101 en 0x%02X (id 0x%02X), encendido por %s (0x%02X), apagado antes por %s (0x%02X)",
           AXP_DIRECCION_I2C, s_id, encendido, s_encendido, apagado, s_apagado);
}

uint32_t bateria_leer_mv() {
  s_vbus = true;
  if (!s_pmu) return BATERIA_SIN_PMU_MV;
  uint8_t e1 = 0, e2 = 0;
  if (!bus_i2c_leer(AXP_DIRECCION_I2C, AXP_REG_ESTADO1, &e1, 1) ||
      !bus_i2c_leer(AXP_DIRECCION_I2C, AXP_REG_ESTADO2, &e2, 1)) {
    return BATERIA_SIN_PMU_MV;
  }
  const bool vbus = (e1 & (1u << 5)) && !(e2 & (1u << 3));
  s_vbus = vbus;
  const bool bateria = e1 & (1u << 3);
  uint32_t mv = 0;
  if (vbus) return leer_mv(AXP_REG_VBUS, 0x3F, mv) && mv > 0 ? mv : BATERIA_SIN_PMU_MV;
  if (bateria && leer_mv(AXP_REG_BATERIA, 0x1F, mv) && mv > 0) return mv;
  return BATERIA_SIN_PMU_MV;
}

#endif  // PLACA_P4
