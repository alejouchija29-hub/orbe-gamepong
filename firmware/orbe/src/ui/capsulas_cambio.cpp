// capsulas_cambio.cpp — Qué cápsulas del cambio acumulado se pintan (ver capsulas_cambio.h).

#include "capsulas_cambio.h"

#include <string.h>

bool CapsulaCambio::operator==(const CapsulaCambio &o) const {
  return jugador == o.jugador && malo == o.malo && strcmp(texto, o.texto) == 0;
}

bool CapsulaPartida::operator==(const CapsulaPartida &o) const {
  return strcmp(texto, o.texto) == 0 && malo == o.malo && x == o.x && y == o.y &&
         ancla == o.ancla;
}

const CapsulaCambio *CapsulasCambio::de(int j) const {
  for (int k = 0; k < n && k < CAPSULAS_CAMBIO_MAX; k++) {
    if (c[k].jugador == j) return &c[k];
  }
  return nullptr;
}

bool CapsulasCambio::operator==(const CapsulasCambio &o) const {
  if (n != o.n) return false;
  for (int k = 0; k < n && k < CAPSULAS_CAMBIO_MAX; k++) {
    if (!(c[k] == o.c[k])) return false;
  }
  return true;
}

// El índice del contador al que resta el de nav (RestarDe), o -1 si no tiene.
static int s_destino(const DefinicionJuego &def, const DefContador &d) {
  if (d.efecto.tipo != TipoEfecto::RestarDe) return -1;
  return juego_contador(def, d.efecto.contador);
}

bool capsulas_cambio_pareja(const Partida &p, const Navegacion &nav) {
  const DefinicionJuego &def = p.definicion();
  const Contador c = nav.contador();
  if (c.indice < 0 || c.indice >= def.n_contadores) return false;
  const DefContador &d = def.contadores[c.indice];
  return d.por_rival && s_destino(def, d) >= 0;
}

// Pone la cápsula k con el cambio cambio del contador d, al revés de color si invertida.
static void s_poner(CapsulaCambio &k, int jugador, const DefContador &d, int cambio,
                    bool invertida) {
  k.jugador = jugador;
  formato_cambio(cambio, k.texto);
  k.malo = formato_cambio_malo(d, cambio) != invertida;
}

CapsulasCambio capsulas_cambio(const Partida &p, const Navegacion &nav, int cambio,
                               int cambio_efecto) {
  CapsulasCambio x;
  if (cambio == 0) return x;
  const DefinicionJuego &def = p.definicion();
  const Contador c = nav.contador();
  if (c.indice < 0 || c.indice >= def.n_contadores) return x;
  const DefContador &d = def.contadores[c.indice];
  const int victima = nav.jugador();
  if (capsulas_cambio_pareja(p, nav)) {
    // La pareja: quien ataca, con el color al revés, y la víctima, con lo que pierde. En LISTA
    // (paso 69.5) y FOCO (paso 69.7), el daño va en la víctima (su fila, su tarjeta): suyo, con su
    // color. En FOCO, solo esa (D3): lo que pierde de vidas lo dice su tarjeta en VIDAS.
    const Disposicion disp = p.config().disposicion;
    const bool foco = disp == Disposicion::Foco;
    const bool en_victima = foco || disp == Disposicion::Lista;
    s_poner(x.c[x.n++], en_victima ? victima : c.rival, d, cambio, !en_victima);
    if (cambio_efecto != 0 && !foco) {
      s_poner(x.c[x.n++], victima, def.contadores[s_destino(def, d)], cambio_efecto, false);
    }
    return x;
  }
  s_poner(x.c[x.n++], d.por_rival ? c.rival : victima, d, cambio, false);
  return x;
}
