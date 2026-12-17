// prueba_cst9217_datos.cpp — Pruebas de hw/p4/cst9217_datos (el táctil del P4) en el PC.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>

#include "hw/p4/cst9217_datos.h"

#include "comprobar.h"

static const int ANCHO = 360;
static const int LADO = 466;                            // la interfaz escalada (PANTALLA_P4_LADO)
static const int MARGEN = (CST9217_LADO - LADO) / 2;   // 0

// Unos bytes de 0xD000 con un dedo en (x, y) del chip (sin girar).
static TactilPunto decodificar(int x, int y, uint8_t estado = 0x06, uint8_t dedos = 1, uint8_t firma = 0xAB) {
  const uint8_t datos[CST9217_BYTES_LECTURA] = {
    estado, (uint8_t)(x >> 4), (uint8_t)(y >> 4), (uint8_t)(((x & 0x0F) << 4) | (y & 0x0F)), 0, dedos, firma, 0, 0, 0,
  };
  return cst9217_decodificar(datos, ANCHO, LADO, MARGEN);
}

// Del chip (sin girar) a la interfaz, a mano: girar 180°, quitar el aro y deshacer el escalado.
static int esperado(int chip) {
  const int panel = CST9217_LADO - 1 - chip;
  const double v = (panel - MARGEN) * 360.0 / LADO;
  const int r = (int)(v + 0.5);
  return r < 0 ? 0 : (r > ANCHO - 1 ? ANCHO - 1 : r);
}

static void prueba_validez() {
  COMPROBAR(decodificar(233, 233).pulsado);
  COMPROBAR(!decodificar(233, 233, 0x06, 0).pulsado);         // sin dedos
  COMPROBAR(!decodificar(233, 233, 0x06, 2).pulsado);         // dos dedos
  COMPROBAR(decodificar(233, 233, 0x06, 0x81).pulsado);       // el bit 7 de los dedos no cuenta
  COMPROBAR(!decodificar(233, 233, 0x06, 1, 0x00).pulsado);   // sin la firma 0xAB
  COMPROBAR(!decodificar(233, 233, 0x00).pulsado);            // el dedo no está apoyado
  COMPROBAR(decodificar(233, 233, 0x16).pulsado);             // solo mira el nibble bajo
}

static void prueba_coordenadas() {
  // El centro del panel es el centro de la interfaz.
  TactilPunto p = decodificar(232, 232);
  COMPROBAR(p.x == 180 && p.y == 180);
  // Girado 180° y escalado: cada punto del chip, donde toca.
  for (int c = 0; c < CST9217_LADO; c += 7) {
    p = decodificar(c, CST9217_LADO - 1 - c);
    COMPROBAR(p.x == esperado(c) && p.y == esperado(CST9217_LADO - 1 - c));
  }
  // X e Y no se mezclan (el byte 3 lleva las dos partes bajas).
  p = decodificar(0x0F + 100, 0x10 + 100);
  COMPROBAR(p.x == esperado(0x0F + 100) && p.y == esperado(0x10 + 100));
  // Los bordes de la imagen escalada son los de la interfaz.
  p = decodificar(CST9217_LADO - 1 - MARGEN, CST9217_LADO - 1 - (MARGEN + LADO - 1));
  COMPROBAR(p.x == 0 && p.y == ANCHO - 1);
}

static void prueba_aro() {
  // En el aro de fuera de la interfaz, el punto se pega al borde.
  TactilPunto p = decodificar(0, 0);
  COMPROBAR(p.pulsado && p.x == ANCHO - 1 && p.y == ANCHO - 1);
  p = decodificar(CST9217_LADO - 1, CST9217_LADO - 1);
  COMPROBAR(p.pulsado && p.x == 0 && p.y == 0);
  // Fuera del panel (no debería pasar): también se limita.
  p = decodificar(4095, 4095);
  COMPROBAR(p.x == 0 && p.y == 0);
}

int main() {
  prueba_validez();
  prueba_coordenadas();
  prueba_aro();
  return comprobar_resumen("prueba_cst9217_datos");
}
