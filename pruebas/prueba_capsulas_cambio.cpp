// prueba_capsulas_cambio.cpp — Qué cápsulas del cambio acumulado se pintan (paso 54,
// ui/capsulas_cambio): una en un contador normal y dos en la pareja de COMANDANTE, con sus
// colores, al deshacer y con las vidas de la víctima en su tope.

#include <cstring>

#include "app/partida.h"
#include "ui/capsulas_cambio.h"

#include "juego_magic.h"
#include "comprobar.h"

static constexpr Contador VIDAS = {MAGIC_VIDAS};
static constexpr Contador cmd(int rival) { return {MAGIC_COMANDANTE, rival}; }

// Navegación con el jugador j en la fila f.
static Navegacion nav_en(const DefinicionJuego &def, const ConfigPartida &c, int j, int f) {
  Navegacion n(def, c);
  n.elegir_jugador(j);
  for (int i = 0; i < f; i++) n.mover(Direccion::Abajo);
  return n;
}

// La primera fila por rival (COMANDANTE) del jugador j.
static Navegacion nav_comandante(const DefinicionJuego &def, const ConfigPartida &c, int j) {
  Navegacion n(def, c);
  n.elegir_jugador(j);
  for (int i = 0, f = n.filas(); i < f && !n.en_por_rival(); i++) n.mover(Direccion::Abajo);
  return n;
}

// Un contador normal: una sola cápsula, en el jugador de la navegación, como antes del 54.
static void prueba_normal() {
  const ConfigPartida c = magic_commander();
  const Partida p(juego_magic(), c);
  const Navegacion vidas = nav_en(juego_magic(), c, 2, 0);
  CapsulasCambio k = capsulas_cambio(p, vidas, -3);
  COMPROBAR(k.n == 1 && k.c[0].jugador == 2 && igual(k.c[0].texto, FORMATO_MENOS "3"));
  COMPROBAR(k.c[0].malo);   // bajar vidas acerca a perder
  k = capsulas_cambio(p, vidas, 3, -7);   // sin efecto, el segundo no cuenta
  COMPROBAR(k.n == 1 && igual(k.c[0].texto, "+3") && !k.c[0].malo);
  COMPROBAR(!capsulas_cambio_pareja(p, vidas));
  // VENENO: subir es lo malo.
  const Navegacion veneno = nav_en(juego_magic(), c, 1, 1);
  COMPROBAR(veneno.contador().indice == MAGIC_VENENO);
  k = capsulas_cambio(p, veneno, 2);
  COMPROBAR(k.n == 1 && k.c[0].jugador == 1 && k.c[0].malo);
  // Sin cambio, ninguna (aunque el efecto diga algo).
  COMPROBAR(capsulas_cambio(p, vidas, 0).n == 0 && capsulas_cambio(p, vidas, 0, 4).n == 0);
  // de(): la de cada jugador, o nullptr.
  k = capsulas_cambio(p, vidas, -3);
  COMPROBAR(k.de(2) == &k.c[0] && k.de(0) == nullptr && k.de(-1) == nullptr);
  COMPROBAR(CapsulasCambio{}.de(-1) == nullptr);   // sin ninguna, ni la de -1
}

// La pareja de COMANDANTE: la verde de quien ataca y la roja de la víctima con lo que pierde.
static void prueba_pareja() {
  const ConfigPartida c = magic_commander();
  Partida p(juego_magic(), c);
  const Navegacion n = nav_comandante(juego_magic(), c, 0);   // J1, la víctima
  COMPROBAR(n.en_por_rival() && n.jugador() == 0);
  const int rival = n.contador().rival;
  COMPROBAR(rival != 0 && capsulas_cambio_pareja(p, n));
  // +3 de daño: «+3» verde en el rival y «−3» rojo en la víctima.
  CapsulasCambio k = capsulas_cambio(p, n, 3, -3);
  COMPROBAR(k.n == 2);
  COMPROBAR(k.c[0].jugador == rival && igual(k.c[0].texto, "+3") && !k.c[0].malo);
  COMPROBAR(k.c[1].jugador == 0 && igual(k.c[1].texto, FORMATO_MENOS "3") && k.c[1].malo);
  COMPROBAR(k.de(rival) == &k.c[0] && k.de(0) == &k.c[1]);
  // Deshacer: «−2» rojo en quien ataca y «+2» verde en la víctima.
  k = capsulas_cambio(p, n, -2, 2);
  COMPROBAR(k.n == 2 && igual(k.c[0].texto, FORMATO_MENOS "2") && k.c[0].malo);
  COMPROBAR(igual(k.c[1].texto, "+2") && !k.c[1].malo);
  // Las vidas de la víctima ya en su tope (−99): no le cambian, y la roja no sale.
  p.sumar(0, VIDAS, VIDAS_MIN - 40);
  COMPROBAR(p.valor(0, VIDAS) == VIDAS_MIN);
  k = capsulas_cambio(p, n, 3, 0);
  COMPROBAR(k.n == 1 && k.c[0].jugador == rival && !k.c[0].malo);
  // Los más largos caben en el texto, acotados (formato_cambio).
  k = capsulas_cambio(p, n, 1098, -1098);
  COMPROBAR(igual(k.c[0].texto, "+999") && igual(k.c[1].texto, FORMATO_MENOS "999"));
  // Otro rival: la cápsula va en él.
  Navegacion otro = n;
  otro.mover(Direccion::Abajo);
  if (otro.en_por_rival()) {
    COMPROBAR(capsulas_cambio(p, otro, 1, -1).c[0].jugador == otro.contador().rival);
  }
}

// En LISTA (paso 69.5), las dos en la víctima: la del daño (la primera) va en su fila y es suya,
// con su color («+3» rojo; deshacer, «−2» verde); la de sus vidas, como siempre. En FOCO (paso
// 69.7), solo la del daño.
static void prueba_pareja_lista() {
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Lista;
  const Partida p(juego_magic(), c);
  const Navegacion n = nav_comandante(juego_magic(), c, 0);   // J1, la víctima
  CapsulasCambio k = capsulas_cambio(p, n, 3, -3);
  COMPROBAR(k.n == 2);
  COMPROBAR(k.c[0].jugador == 0 && igual(k.c[0].texto, "+3") && k.c[0].malo);
  COMPROBAR(k.c[1].jugador == 0 && igual(k.c[1].texto, FORMATO_MENOS "3") && k.c[1].malo);
  k = capsulas_cambio(p, n, -2, 2);
  COMPROBAR(!k.c[0].malo && !k.c[1].malo);
  // En FOCO (paso 69.7), una sola, la del daño, en la tarjeta de la víctima y suya (D3: sin la de
  // sus vidas); deshacer, verde.
  {
    ConfigPartida cf = c;
    cf.disposicion = Disposicion::Foco;
    const Partida pf(juego_magic(), cf);
    const Navegacion nf = nav_comandante(juego_magic(), cf, 0);
    CapsulasCambio x = capsulas_cambio(pf, nf, 3, -3);
    COMPROBAR(x.n == 1 && x.c[0].jugador == 0 && igual(x.c[0].texto, "+3") && x.c[0].malo);
    COMPROBAR(x.de(nf.contador().rival) == nullptr);
    x = capsulas_cambio(pf, nf, -2, 2);
    COMPROBAR(x.n == 1 && x.c[0].jugador == 0 && !x.c[0].malo);
    COMPROBAR(capsulas_cambio(pf, nf, 0, 0).n == 0);
  }
  // En las mesas, como siempre: la del daño en quien ataca, verde, y la de las vidas.
  for (Disposicion d : {Disposicion::Frente, Disposicion::Alrededor}) {
    ConfigPartida cd = c;
    cd.disposicion = d;
    const Partida pd(juego_magic(), cd);
    const Navegacion nd = nav_comandante(juego_magic(), cd, 0);
    const CapsulasCambio x = capsulas_cambio(pd, nd, 3, -3);
    COMPROBAR(x.n == 2 && x.c[0].jugador == nd.contador().rival && !x.c[0].malo);
  }
}

// Uno por rival sin efecto (ningún juego publicado lo tiene): una sola, en el rival elegido,
// con su color de siempre (el del contador, sin invertir).
static void prueba_sin_efecto() {
  static DefinicionJuego def = juego_magic();
  def.contadores[MAGIC_COMANDANTE].efecto = EfectoContador{};
  const ConfigPartida c = magic_commander();
  const Partida p(def, c);
  const Navegacion n = nav_comandante(def, c, 1);
  COMPROBAR(n.en_por_rival() && !capsulas_cambio_pareja(p, n));
  const CapsulasCambio k = capsulas_cambio(p, n, 3, -3);
  COMPROBAR(k.n == 1 && k.c[0].jugador == n.contador().rival && k.c[0].malo);
}

// Comparar: solo cuentan las n primeras.
static void prueba_igualdad() {
  const ConfigPartida c = magic_commander();
  const Partida p(juego_magic(), c);
  const Navegacion n = nav_comandante(juego_magic(), c, 0);
  const CapsulasCambio a = capsulas_cambio(p, n, 3, -3);
  CapsulasCambio b = a;
  COMPROBAR(a == b);
  b.c[1].malo = !b.c[1].malo;
  COMPROBAR(!(a == b));
  b = a;
  b.n = 1;
  COMPROBAR(!(a == b));
  CapsulasCambio x, y;
  y.c[1].jugador = 3;   // más allá de n: no cuenta
  COMPROBAR(x == y);
}

int main() {
  prueba_normal();
  prueba_pareja();
  prueba_pareja_lista();
  prueba_sin_efecto();
  prueba_igualdad();
  return comprobar_resumen("prueba_capsulas_cambio");
}
