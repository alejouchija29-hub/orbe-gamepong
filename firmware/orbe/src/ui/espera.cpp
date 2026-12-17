// espera.cpp — Una cuenta atrás que se consulta, sin Arduino ni LVGL.

#include "espera.h"

void Espera::empezar(uint32_t ahora) {
  pendiente_ = true;
  desde_ = ahora;
}

void Espera::cancelar() { pendiente_ = false; }

bool Espera::toca(uint32_t ahora) {
  if (!pendiente_) return false;
  // ahora - desde_ en uint32_t: si millis() ha dado la vuelta entre medias, la resta
  // también, y sale lo que ha pasado de verdad.
  if (ahora - desde_ < ms_) return false;
  pendiente_ = false;
  return true;
}
