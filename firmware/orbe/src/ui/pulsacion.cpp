// pulsacion.cpp — Lo que dura y cuánto se mueve un dedo apoyado (paso 53.8), sin LVGL.

#include "pulsacion.h"

Pulsacion::Pulsacion(uint32_t larga_ms)
    : larga_ms_(larga_ms > PULSACION_UMBRAL_MS ? larga_ms : PULSACION_UMBRAL_MS) {}

void Pulsacion::apoyar(uint32_t ms, int x, int y) {
  conocida_ = true;
  apoyada_ = true;
  arrastrada_ = false;
  inicio_ = ms;
  duracion_ = 0;
  x0_ = x;
  y0_ = y;
}

bool Pulsacion::mover(int x, int y) {
  if (!apoyada_ || arrastrada_) return false;
  const int dx = x > x0_ ? x - x0_ : x0_ - x;
  const int dy = y > y0_ ? y - y0_ : y0_ - y;
  if (dx > PULSACION_ARRASTRE_PX || dy > PULSACION_ARRASTRE_PX) arrastrada_ = true;
  return arrastrada_;
}

void Pulsacion::arrastrar() {
  if (apoyada_) arrastrada_ = true;
}

void Pulsacion::soltar(uint32_t ms) {
  if (!apoyada_) return;
  apoyada_ = false;
  duracion_ = ms - inicio_;   // sin signo: vale también si millis() da la vuelta
}

int Pulsacion::anillo(uint32_t ms) const {
  if (!apoyada_ || arrastrada_) return -1;
  const uint32_t t = ms - inicio_;
  if (t < PULSACION_UMBRAL_MS || t >= larga_ms_) return -1;
  return static_cast<int>(static_cast<uint64_t>(t - PULSACION_UMBRAL_MS) *
                          PULSACION_ANILLO_LLENO / (larga_ms_ - PULSACION_UMBRAL_MS));
}

bool Pulsacion::toque_vale() const {
  if (!conocida_) return true;
  return duracion_ < PULSACION_UMBRAL_MS;
}

bool Pulsacion::larga_vale() const {
  if (!conocida_) return true;
  return !arrastrada_;
}
