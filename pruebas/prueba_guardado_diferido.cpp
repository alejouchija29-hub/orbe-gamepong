// prueba_guardado_diferido.cpp — Pruebas de app/guardado_diferido en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>

#include "app/guardado_diferido.h"

#include "comprobar.h"

static constexpr uint32_t PLAZO = GUARDADO_DIFERIDO_MS;

static void prueba_sin_marcar() {
  GuardadoDiferido d;
  COMPROBAR(!d.pendiente());
  COMPROBAR(!d.toca(0));
  COMPROBAR(!d.toca(PLAZO));
  COMPROBAR(!d.toca(UINT32_MAX));
}

static void prueba_plazo() {
  GuardadoDiferido d;
  d.marcar(1000);
  COMPROBAR(d.pendiente());
  // Antes de 5 s, no.
  COMPROBAR(!d.toca(1000));
  COMPROBAR(!d.toca(1000 + PLAZO - 1));
  COMPROBAR(d.pendiente());
  // A los 5 s justos, sí, y solo una vez.
  COMPROBAR(d.toca(1000 + PLAZO));
  COMPROBAR(!d.pendiente());
  COMPROBAR(!d.toca(1000 + PLAZO));
  COMPROBAR(!d.toca(1000 + 10 * PLAZO));

  // Si se mira tarde, también toca (una vez).
  d.marcar(50000);
  COMPROBAR(d.toca(50000 + 3 * PLAZO));
  COMPROBAR(!d.toca(50000 + 3 * PLAZO + 1));
}

static void prueba_marcar_reinicia() {
  // Una ráfaga de cambios: el plazo cuenta desde el último.
  GuardadoDiferido d;
  d.marcar(0);
  d.marcar(4000);
  COMPROBAR(!d.toca(PLAZO));          // 5 s desde el primero, pero 1 s desde el último
  d.marcar(8000);
  COMPROBAR(!d.toca(8000 + PLAZO - 1));
  COMPROBAR(d.toca(8000 + PLAZO));    // una sola vez para toda la ráfaga
  COMPROBAR(!d.toca(8000 + PLAZO + 1));
}

static void prueba_forzar() {
  // Sin marcar: forzar hace que toque ya.
  GuardadoDiferido d;
  d.forzar();
  COMPROBAR(d.pendiente());
  COMPROBAR(d.toca(0));
  COMPROBAR(!d.toca(0));

  // Con un cambio marcado: no espera al plazo.
  d.marcar(1000);
  d.forzar();
  COMPROBAR(d.toca(1001));
  COMPROBAR(!d.toca(1000 + PLAZO));   // ya se ha atendido: no toca otra vez

  // Lo forzado no se queda pegado: el siguiente marcar vuelve a esperar.
  d.marcar(2000);
  COMPROBAR(!d.toca(2001));
  COMPROBAR(d.toca(2000 + PLAZO));
}

static void prueba_cancelar() {
  GuardadoDiferido d;
  d.marcar(0);
  d.cancelar();   // p. ej. se acaba de guardar a mano
  COMPROBAR(!d.pendiente());
  COMPROBAR(!d.toca(PLAZO));
  d.forzar();
  d.cancelar();
  COMPROBAR(!d.toca(0));
  // Tras cancelar, un marcar nuevo funciona como siempre.
  d.marcar(100);
  COMPROBAR(d.toca(100 + PLAZO));
}

static void prueba_vuelta_de_millis() {
  // millis() da la vuelta a los ~49 días: se marca justo antes y se mira justo después.
  GuardadoDiferido d;
  const uint32_t antes = UINT32_MAX - 1000;   // a 1001 ms de la vuelta
  d.marcar(antes);
  COMPROBAR(!d.toca(UINT32_MAX));                // han pasado 1000 ms
  COMPROBAR(!d.toca(0));                         // 1001 ms (ya ha dado la vuelta)
  COMPROBAR(!d.toca(PLAZO - 1002));              // 4999 ms
  COMPROBAR(d.toca(PLAZO - 1001));               // 5000 ms justos
  COMPROBAR(!d.toca(PLAZO));

  // Y marcando en el último milisegundo antes de la vuelta.
  d.marcar(UINT32_MAX);
  COMPROBAR(!d.toca(PLAZO - 2));                 // 4999 ms
  COMPROBAR(d.toca(PLAZO - 1));                  // 5000 ms
}

int main() {
  prueba_sin_marcar();
  prueba_plazo();
  prueba_marcar_reinicia();
  prueba_forzar();
  prueba_cancelar();
  prueba_vuelta_de_millis();

  return comprobar_resumen("prueba_guardado_diferido");
}
