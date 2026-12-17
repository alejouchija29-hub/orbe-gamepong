// diagnostico.ino — Sketch de diagnóstico para la Waveshare ESP32-S3-Knob-Touch-LCD-1.8.

#include <Arduino.h>
#include <Wire.h>

// Bus I2C de la placa (esquemático 2_ESP32S3-R8): SDA en GPIO11 y SCL en GPIO12,
// con pull-ups de 5,1 kΩ. Allí están la háptica DRV2605L y el táctil CST816.
// Este sketch no comparte src/ con el firmware, así que repetimos los pines aquí.
#define DIAG_I2C_SDA 11
#define DIAG_I2C_SCL 12
#define DIAG_I2C_FRECUENCIA 100000   // 100 kHz: lo más lento y seguro para escanear

#define DIAG_DIR_DRV2605L 0x5A
#define DIAG_DIR_CST816   0x15

// Reinicio del táctil CST816 (activo en bajo), como PIN_TACTIL_RST del firmware.
#define DIAG_TACTIL_RST 10
#define DIAG_TACTIL_RESET_BAJO_MS   10   // RST a 0 para reiniciar
#define DIAG_TACTIL_ESPERA_RESET_MS 50   // tras soltar RST, antes del primer I2C

// Registros de identidad del CST816 (hoja de registros del CST816S).
#define DIAG_CST816_REG_CHIP_ID  0xA7
#define DIAG_CST816_REG_PROYECTO 0xA8
#define DIAG_CST816_REG_VERSION  0xA9

// Imprime los datos del chip
void imprimirInfo() {
  Serial.println();
  Serial.println("=== Diagnóstico ESP32-S3 ===");
  Serial.printf("Chip: %s, revisión %u, %u núcleos\n", ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
  Serial.printf("CPU: %lu MHz\n", (unsigned long)ESP.getCpuFreqMHz());
  // El tamaño de flash viene de la cabecera del bootloader (opción FlashSize=16M).
  Serial.printf("Flash: %lu MB\n", (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  // Si sale "no detectada", la opción PSRAM no está en "OPI PSRAM".
  if (psramFound()) {
    Serial.printf("PSRAM: %lu bytes (libres: %lu)\n", (unsigned long)ESP.getPsramSize(), (unsigned long)ESP.getFreePsram());
  } else {
    Serial.println("PSRAM: NO detectada (revisa la opción PSRAM=opi)");
  }
  Serial.println("Pulsa cualquier tecla para volver a ver esta información y repetir el escaneo I2C.");
}

// Nombre de los dispositivos que conocemos de esta placa ("" si no lo sabemos).
static const char *nombreI2C(uint8_t dir) {
  switch (dir) {
    case DIAG_DIR_DRV2605L: return " (DRV2605L háptica)";
    case DIAG_DIR_CST816:   return " (CST816 táctil)";
    default:                return "";
  }
}

// Lee un registro de un byte: dirección del registro sin STOP y lectura con START
// repetido. Devuelve false si no contesta.
static bool leerRegistro(uint8_t dir, uint8_t reg, uint8_t &valor) {
  Wire.beginTransmission(dir);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(dir, static_cast<size_t>(1), true) != 1) {
    return false;
  }
  valor = static_cast<uint8_t>(Wire.read());
  return true;
}

// Modelo del táctil según su ChipID (registro 0xA7).
static const char *modeloCst816(uint8_t id) {
  switch (id) {
    case 0xB4: return "CST816S";
    case 0xB5: return "CST816T";
    case 0xB6: return "CST816D";
    case 0xB7: return "CST820";
    default:   return "desconocido";
  }
}

// Reinicia el CST816 por hardware (RST a 0 un momento). Tras el reinicio queda
// despierto y contesta por I2C aunque nadie toque la pantalla.
static void reiniciarCst816() {
  pinMode(DIAG_TACTIL_RST, OUTPUT);
  digitalWrite(DIAG_TACTIL_RST, LOW);
  delay(DIAG_TACTIL_RESET_BAJO_MS);
  digitalWrite(DIAG_TACTIL_RST, HIGH);
  delay(DIAG_TACTIL_ESPERA_RESET_MS);
}

// Prueba cada dirección de 7 bits válida (0x08–0x77; las demás están reservadas):
// si alguien responde con ACK a su dirección, endTransmission() devuelve 0.
// Con el auto-sueño de fábrica, el táctil CST816 podría dormirse tras unos
// segundos sin toques y dejar de responder; por eso se reinicia antes de escanear.
void escanearI2C() {
  static bool iniciado = false;
  if (!iniciado) {
    iniciado = Wire.begin(DIAG_I2C_SDA, DIAG_I2C_SCL, DIAG_I2C_FRECUENCIA);
    if (!iniciado) {
      Serial.println("I2C: el bus no arrancó");
      return;
    }
  }
  reiniciarCst816();
  int encontrados = 0;
  bool hay_drv = false;
  for (uint8_t dir = 0x08; dir <= 0x77; dir++) {
    Wire.beginTransmission(dir);
    if (Wire.endTransmission() == 0) {
      Serial.printf("I2C: dispositivo en 0x%02X%s\n", dir, nombreI2C(dir));
      encontrados++;
      if (dir == DIAG_DIR_DRV2605L) hay_drv = true;
    }
  }
  Serial.printf("I2C: %d dispositivos\n", encontrados);

  if (hay_drv) {
    // DEVICE_ID, bits 7-5 de STATUS (datasheet DRV2605L, tabla 4):
    // 3 = DRV2605, 4 = DRV2604, 6 = DRV2604L, 7 = DRV2605L.
    uint8_t status;
    if (leerRegistro(DIAG_DIR_DRV2605L, 0x00, status)) {
      Serial.printf("DRV2605L: STATUS 0x%02X, DEVICE_ID %u\n", status, status >> 5);
    } else {
      Serial.println("DRV2605L: responde a su dirección pero no se pudo leer STATUS");
    }
  }

  uint8_t id, proyecto, version;
  if (leerRegistro(DIAG_DIR_CST816, DIAG_CST816_REG_CHIP_ID, id) &&
      leerRegistro(DIAG_DIR_CST816, DIAG_CST816_REG_PROYECTO, proyecto) &&
      leerRegistro(DIAG_DIR_CST816, DIAG_CST816_REG_VERSION, version)) {
    Serial.printf("CST816: ChipID 0x%02X (%s), ProjID 0x%02X, FwVersion 0x%02X\n",
                  id, modeloCst816(id), proyecto, version);
  } else {
    Serial.println("CST816: no responde en 0x15");
  }
}

void setup() {
  // Con USB CDC nativo la velocidad da igual (es USB), pero begin() es necesario.
  Serial.begin(115200);
  // Tras reiniciar, el puerto USB desaparece y vuelve a aparecer
  // Esperamos hasta 5 s a que el PC lo abra para no perder el saludo
  unsigned long inicio = millis();
  while (!Serial && millis() - inicio < 5000) {
    delay(10);
  }
  imprimirInfo();
  escanearI2C();
}

void loop() {
  static unsigned long ultimo = 0;
  static unsigned long latidos = 0;

  // Latido cada segundo sin bloquear con delay() (así haremos luego el encoder).
  if (millis() - ultimo >= 1000) {
    ultimo = millis();
    latidos++;
    Serial.printf("Latido %lu\n", latidos);
  }

  // Cualquier tecla recibida vacía el búfer, vuelve a imprimir la info y repite el escaneo.
  if (Serial.available()) {
    while (Serial.available()) Serial.read();
    imprimirInfo();
    escanearI2C();
  }
}
