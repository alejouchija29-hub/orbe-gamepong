// tactil_datos.cpp — Decodificación de los registros del CST816, sin Arduino.

#include "tactil_datos.h"

// Junta los 4 bits altos (bits 3-0 de alta) y el byte bajo en una coordenada de
// 12 bits y la limita a maximo. Los bits 7-4 de alta (el evento, en X) se descartan.
static uint16_t coordenada(uint8_t alta, uint8_t baja, uint16_t maximo) {
  const uint16_t valor = static_cast<uint16_t>(((alta & 0x0F) << 8) | baja);
  return valor > maximo ? maximo : valor;
}

TactilPunto tactil_decodificar(const uint8_t datos[TACTIL_BYTES_LECTURA]) {
  TactilPunto punto;
  punto.gesto = datos[1];
  // FingerNum: 1 = un dedo. 0 es "nada" y 0xFF (u otro valor) lo tratamos igual:
  // el CST816 solo detecta un dedo, así que cualquier otra cosa no es un toque válido.
  punto.pulsado = datos[2] == 1;
  punto.x = coordenada(datos[3], datos[4], TACTIL_ANCHO - 1);
  punto.y = coordenada(datos[5], datos[6], TACTIL_ALTO - 1);
  return punto;
}

const char *tactil_modelo(uint8_t chip_id) {
  switch (chip_id) {
    case 0xB4: return "CST816S";
    case 0xB5: return "CST816T";
    case 0xB6: return "CST816D";
    case 0xB7: return "CST820";
    default:   return "desconocido";
  }
}
