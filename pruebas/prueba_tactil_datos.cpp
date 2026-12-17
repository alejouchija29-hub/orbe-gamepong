// prueba_tactil_datos.cpp — Pruebas de hw/s3/tactil_datos en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "hw/s3/tactil_datos.h"

#include "comprobar.h"

// Decodifica unos registros 0x00..0x06 inventados: [0] no se usa.
static TactilPunto decodificar(uint8_t gesto, uint8_t dedos, uint8_t x_alta, uint8_t x_baja,
                               uint8_t y_alta, uint8_t y_baja) {
  const uint8_t datos[TACTIL_BYTES_LECTURA] = {0, gesto, dedos, x_alta, x_baja, y_alta, y_baja};
  return tactil_decodificar(datos);
}

static void prueba_dedos() {
  COMPROBAR(!decodificar(0, 0, 0, 0x10, 0, 0x20).pulsado);    // 0 dedos
  COMPROBAR(decodificar(0, 1, 0, 0x10, 0, 0x20).pulsado);     // 1 dedo
  COMPROBAR(!decodificar(0, 0xFF, 0, 0x10, 0, 0x20).pulsado); // 0xFF = sin toque
  COMPROBAR(!decodificar(0, 2, 0, 0x10, 0, 0x20).pulsado);    // el CST816 no da 2 dedos
}

static void prueba_coordenadas() {
  // Bits 7-6 de datos[3] = evento (0x80 = contacto): no deben colarse en X.
  TactilPunto p = decodificar(0, 1, 0x81, 0x67, 0, 0);
  COMPROBAR(p.x == 359);   // 0x167
  // Ese caso no basta: 0x8167 también se limitaría a 359. Con X pequeña sí se nota.
  p = decodificar(0, 1, 0x80, 0x10, 0, 0);
  COMPROBAR(p.x == 16);

  // 0x40 = evento de subida, X alta 0.
  p = decodificar(0, 1, 0x40, 0x10, 0, 0);
  COMPROBAR(p.x == 16);

  // Y sale de datos[5] (bits 3-0) y datos[6].
  p = decodificar(0, 1, 0, 0, 0x01, 0x2C);
  COMPROBAR(p.y == 300);   // 0x12C

  // El máximo de 12 bits (0xFFF) se limita al tamaño del panel.
  p = decodificar(0, 1, 0x0F, 0xFF, 0x0F, 0xFF);
  COMPROBAR(p.x == TACTIL_ANCHO - 1);
  COMPROBAR(p.y == TACTIL_ALTO - 1);
}

static void prueba_gesto() {
  COMPROBAR(decodificar(0x0C, 1, 0, 0, 0, 0).gesto == 0x0C);
  COMPROBAR(decodificar(0x0C, 0, 0, 0, 0, 0).gesto == 0x0C);   // se copia aunque no haya dedo
  COMPROBAR(decodificar(0, 1, 0, 0, 0, 0).gesto == 0);
}

static void prueba_modelo() {
  COMPROBAR(std::strcmp(tactil_modelo(0xB4), "CST816S") == 0);
  COMPROBAR(std::strcmp(tactil_modelo(0xB5), "CST816T") == 0);
  COMPROBAR(std::strcmp(tactil_modelo(0xB6), "CST816D") == 0);
  COMPROBAR(std::strcmp(tactil_modelo(0xB7), "CST820") == 0);
  COMPROBAR(std::strcmp(tactil_modelo(0x00), "desconocido") == 0);
}

int main() {
  prueba_dedos();
  prueba_coordenadas();
  prueba_gesto();
  prueba_modelo();

  return comprobar_resumen("prueba_tactil_datos");
}
