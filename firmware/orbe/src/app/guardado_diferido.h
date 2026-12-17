// guardado_diferido.h — Cuándo toca guardar la partida en la flash, sin tocar la flash.
// Guardar en cada giro de la rueda gastaría la flash (aguanta un número limitado de
// borrados) y una ráfaga de giros serían decenas de escrituras seguidas. En vez de eso,
// cada cambio se apunta con marcar() y se guarda cuando lleva GUARDADO_DIFERIDO_MS sin
// cambiar nada: una ráfaga entera es una sola escritura. Lo peor que puede pasar al
// apagar sin esperar es perder los últimos 5 s de cambios.
// No depende de Arduino: el tiempo llega como un número (millis() en el .ino). Así se
// puede probar en el PC (pruebas/).

#pragma once

#include <stdint.h>

// Tiempo sin cambios tras el que toca guardar, en milisegundos.
constexpr uint32_t GUARDADO_DIFERIDO_MS = 5000;

class GuardadoDiferido {
public:
  // Hay un cambio sin guardar, hecho en el instante ahora (ms). El plazo cuenta desde
  // el último marcar(): cada cambio lo vuelve a empezar.
  void marcar(uint32_t ahora);

  // Que toque guardar ya, en el próximo toca(), sin esperar al plazo.
  void forzar();

  // Ya no hay nada pendiente (p. ej. porque se acaba de guardar a mano): toca() no
  // devolverá true hasta el próximo marcar() o forzar().
  void cancelar();

  // true si hay algo sin guardar (marcado o forzado y aún no ha tocado).
  bool pendiente() const { return pendiente_; }

  // true, una sola vez, cuando han pasado GUARDADO_DIFERIDO_MS desde el último marcar()
  // (o en cuanto se llame tras forzar()). Quien recibe true tiene que guardar: lo
  // pendiente se da por atendido.
  bool toca(uint32_t ahora);

private:
  bool pendiente_ = false;
  bool forzado_ = false;
  uint32_t desde_ = 0;   // instante del último marcar()
};
