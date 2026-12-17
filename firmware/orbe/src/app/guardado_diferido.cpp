// guardado_diferido.cpp — Cuándo toca guardar la partida en la flash.

#include "guardado_diferido.h"

void GuardadoDiferido::marcar(uint32_t ahora) {
  pendiente_ = true;
  desde_ = ahora;
}

void GuardadoDiferido::forzar() {
  pendiente_ = true;
  forzado_ = true;
}

void GuardadoDiferido::cancelar() {
  pendiente_ = false;
  forzado_ = false;
}

bool GuardadoDiferido::toca(uint32_t ahora) {
  if (!pendiente_) return false;
  // Resta sin signo: millis() vuelve a 0 a los ~49 días (2^32 ms), y "ahora - desde_"
  // sigue dando el tiempo pasado aunque ahora sea menor que desde_ (la cuenta da la
  // vuelta igual). Comparar "ahora >= desde_ + plazo" fallaría justo en esa vuelta.
  if (!forzado_ && ahora - desde_ < GUARDADO_DIFERIDO_MS) return false;
  cancelar();
  return true;
}
