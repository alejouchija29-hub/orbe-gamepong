// cst9217_datos.cpp — Ver cst9217_datos.h.

#include "cst9217_datos.h"

static int s_limitar(int v, int min, int max) {
  return v < min ? min : (v > max ? max : v);
}

// Del panel a la interfaz: (f − margen) · ancho / lado, redondeando al más cercano.
static int s_a_interfaz(int f, int ancho, int lado, int margen) {
  const int v = ((f - margen) * 2 * ancho + lado) / (2 * lado);
  return s_limitar(f < margen ? 0 : v, 0, ancho - 1);
}

TactilPunto cst9217_decodificar(const uint8_t datos[CST9217_BYTES_LECTURA], int ancho, int lado, int margen) {
  TactilPunto p;
  const int dedos = datos[5] & 0x7F;
  if (datos[6] != 0xAB || (datos[0] & 0x0F) != 0x06 || dedos != 1) return p;
  const int x = (datos[1] << 4) | (datos[3] >> 4);
  const int y = (datos[2] << 4) | (datos[3] & 0x0F);
  const int fx = CST9217_LADO - 1 - s_limitar(x, 0, CST9217_LADO - 1);
  const int fy = CST9217_LADO - 1 - s_limitar(y, 0, CST9217_LADO - 1);
  p.pulsado = true;
  p.x = (uint16_t)s_a_interfaz(fx, ancho, lado, margen);
  p.y = (uint16_t)s_a_interfaz(fy, ancho, lado, margen);
  return p;
}
