// capsulas_marcador.cpp — Las cápsulas de una marca que suma (ver capsulas_marcador.h).

#include "capsulas_marcador.h"

static void s_poner(CapsulasCambio &x, const DefContador &d, int jugador, int delta) {
  if (jugador < 0 || jugador >= JUGADORES_MAX || delta == 0 || x.n >= CAPSULAS_CAMBIO_MAX) return;
  CapsulaCambio &k = x.c[x.n++];
  k.jugador = jugador;
  formato_cambio(delta, k.texto);
  k.malo = formato_cambio_malo(d, delta);
}

CapsulasCambio capsulas_marcador(const Partida &p, const Navegacion &nav, int contador,
                                 int pierde, int d_pierde, int gana, int d_gana) {
  CapsulasCambio x;
  const DefinicionJuego &def = p.definicion();
  if (contador < 0 || contador >= def.n_contadores) return x;
  const DefContador &d = def.contadores[contador];
  // La del de la navegación, primero; si no es ninguno de los dos, la del que la gana.
  if (nav.jugador() == pierde) {
    s_poner(x, d, pierde, d_pierde);
    s_poner(x, d, gana, d_gana);
  } else {
    s_poner(x, d, gana, d_gana);
    s_poner(x, d, pierde, d_pierde);
  }
  return x;
}
