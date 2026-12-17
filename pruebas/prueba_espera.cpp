// prueba_espera.cpp — Pruebas de ui/espera en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "ui/espera.h"

#include "comprobar.h"

// Las mismas pruebas con varias duraciones: la del fin (ESPERA_FIN_MS) y otras, para que
// ninguna dependa de un número fijo. 1 ms es la más corta que tiene sentido.
static constexpr uint32_t PLAZOS[] = {ESPERA_FIN_MS, 1, 250, 1800, 60000};

static void prueba_constantes() {
  COMPROBAR(ESPERA_FIN_MS == 1200);
  COMPROBAR(Espera(ESPERA_FIN_MS).ms() == 1200);
  COMPROBAR(Espera(7).ms() == 7);
}

static void prueba_sin_empezar(uint32_t plazo) {
  Espera f(plazo);
  COMPROBAR(!f.pendiente());
  COMPROBAR(!f.toca(0));
  COMPROBAR(!f.toca(plazo));
  COMPROBAR(!f.toca(UINT32_MAX));
}

static void prueba_plazo(uint32_t plazo) {
  Espera f(plazo);
  f.empezar(1000);
  COMPROBAR(f.pendiente());
  COMPROBAR(!f.toca(1000));
  COMPROBAR(!f.toca(1000 + plazo - 1));
  COMPROBAR(f.pendiente());
  // Al plazo justo, sí, y solo una vez.
  COMPROBAR(f.toca(1000 + plazo));
  COMPROBAR(!f.pendiente());
  COMPROBAR(!f.toca(1000 + plazo));
  COMPROBAR(!f.toca(1000 + 10 * plazo));
}

static void prueba_tarde(uint32_t plazo) {
  // Si loop() llega tarde (p. ej. escribiendo en la flash), toca igual.
  Espera f(plazo);
  f.empezar(0);
  COMPROBAR(f.toca(plazo + 500));
  COMPROBAR(!f.toca(plazo + 501));
}

static void prueba_reiniciar(uint32_t plazo) {
  // Volver a empezar con la cuenta en marcha: cuenta desde el último.
  Espera f(plazo);
  f.empezar(1000);
  f.empezar(1000 + plazo / 2 + 1);
  const uint32_t desde = 1000 + plazo / 2 + 1;
  COMPROBAR(!f.toca(desde + plazo - 1));
  COMPROBAR(f.toca(desde + plazo));
  // Tras tocar, otro empezar() vuelve a contar.
  f.empezar(5000);
  COMPROBAR(f.pendiente());
  COMPROBAR(!f.toca(5000 + plazo - 1));
  COMPROBAR(f.toca(5000 + plazo));
}

static void prueba_cancelar(uint32_t plazo) {
  Espera f(plazo);
  f.empezar(1000);
  f.cancelar();
  COMPROBAR(!f.pendiente());
  COMPROBAR(!f.toca(1000 + plazo));
  COMPROBAR(!f.toca(1000 + 10 * plazo));
  // Cancelar sin espera no rompe nada.
  f.cancelar();
  COMPROBAR(!f.pendiente());
  // Y se puede volver a empezar.
  f.empezar(9000);
  COMPROBAR(f.toca(9000 + plazo));
}

static void prueba_vuelta_de_millis(uint32_t plazo) {
  // millis() da la vuelta a los ~49 días: la resta sin signo lo aguanta.
  Espera f(plazo);
  const uint32_t inicio = UINT32_MAX - plazo / 2;
  f.empezar(inicio);
  if (plazo > 1) COMPROBAR(!f.toca(inicio + 1));
  COMPROBAR(!f.toca(static_cast<uint32_t>(inicio + plazo - 1)));   // ya ha dado la vuelta
  COMPROBAR(f.toca(static_cast<uint32_t>(inicio + plazo)));
}

// Dos esperas con duraciones distintas no se mezclan: cada una cuenta la suya.
static void prueba_dos_esperas() {
  Espera corta(300);
  Espera larga(1200);
  corta.empezar(0);
  larga.empezar(0);
  COMPROBAR(corta.toca(300));
  COMPROBAR(!larga.toca(300));
  COMPROBAR(larga.pendiente());
  COMPROBAR(larga.toca(1200));
  COMPROBAR(!corta.pendiente() && !larga.pendiente());
}

int main() {
  prueba_constantes();
  for (uint32_t plazo : PLAZOS) {
    prueba_sin_empezar(plazo);
    prueba_plazo(plazo);
    prueba_tarde(plazo);
    prueba_reiniciar(plazo);
    prueba_cancelar(plazo);
    prueba_vuelta_de_millis(plazo);
  }
  prueba_dos_esperas();

  return comprobar_resumen("prueba_espera");
}
