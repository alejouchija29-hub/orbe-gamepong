// transporte.cpp — Qué transporte lee y cuál contesta. Ver transporte.h.

#include "transporte.h"

void Transporte::byte(Via v, char c, uint32_t ahora) {
  if (c == '\n') {
    parcial_ = Sin;
    ultimo_ = v;
  } else if (c != '\r') {
    parcial_ = v_(v);
    byte_ms_ = ahora;
  }
}

bool Transporte::caduca(uint32_t ahora, Via &v) {
  if (parcial_ == Sin || ahora - byte_ms_ < TRANSPORTE_LINEA_MS) return false;
  v = parcial_ == DeUsb ? Via::Usb : Via::Ble;
  parcial_ = Sin;
  return true;
}

Via Transporte::via_salida(size_t hecho) {
  if (hecho == 0) salida_ = ultimo_;
  return salida_;
}

Transporte::Perdida Transporte::perdido_ble() {
  Perdida p;
  p.entrada_a_medias = parcial_ == DeBle;
  p.era_el_ultimo = ultimo_ == Via::Ble;
  p.salida_suya = salida_ == Via::Ble;
  if (p.entrada_a_medias) parcial_ = Sin;
  ultimo_ = Via::Usb;
  salida_ = Via::Usb;
  return p;
}
