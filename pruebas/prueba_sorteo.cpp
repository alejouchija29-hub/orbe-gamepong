// prueba_sorteo.cpp — Pruebas de ui/sorteo (QUIÉN EMPIEZA, paso 56) en el PC: los estados, la
// rueda con tope, tocar, confirmar y desde(). Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>

#include "ui/sorteo.h"

#include "comprobar.h"

static uint32_t s_fijo = 0;
static uint32_t fuente_fija() { return s_fijo; }

static void prueba_empezar() {
  Sorteo s;
  s.empezar(3);
  COMPROBAR(s.jugadores() == 3);
  COMPROBAR(s.estado() == EstadoSorteo::Pregunta);
  COMPROBAR(s.elegido() == -1 && s.desde() == -1);
  s.empezar(1);
  COMPROBAR(s.jugadores() == 2);
  s.empezar(7);
  COMPROBAR(s.jugadores() == 4);
  // Sin confirmar nada desde Pregunta.
  COMPROBAR(!s.confirmar());
  COMPROBAR(s.estado() == EstadoSorteo::Pregunta);
}

static void prueba_rueda() {
  Sorteo s;
  // Desde Pregunta: + va a J1, - va a Jn.
  s.empezar(4);
  COMPROBAR(s.mover(1) == ResultadoMover::Movido);
  COMPROBAR(s.elegido() == 0 && s.estado() == EstadoSorteo::Propuesto);
  s.empezar(4);
  COMPROBAR(s.mover(-1) == ResultadoMover::Movido);
  COMPROBAR(s.elegido() == 3);
  // Tope en Jn y en J1 (sin moverse), y Tope tras moverse algo.
  COMPROBAR(s.mover(1) == ResultadoMover::Tope && s.elegido() == 3);
  COMPROBAR(s.mover(-1) == ResultadoMover::Movido && s.elegido() == 2);
  COMPROBAR(s.mover(-5) == ResultadoMover::Tope && s.elegido() == 0);
  COMPROBAR(s.mover(-1) == ResultadoMover::Tope && s.elegido() == 0);
  COMPROBAR(s.mover(0) == ResultadoMover::SinCambio);
  // Desde Pregunta, con un salto de más: tope en la otra punta.
  s.empezar(2);
  COMPROBAR(s.mover(3) == ResultadoMover::Tope && s.elegido() == 1);
}

static void prueba_sortear() {
  Sorteo s;
  s.empezar(4);
  s_fijo = 6;   // 6 % 4 = 2: J3
  COMPROBAR(s.sortear(fuente_fija));
  COMPROBAR(s.estado() == EstadoSorteo::Girando);
  COMPROBAR(s.elegido() == 2);
  COMPROBAR(s.desde() == 3);   // sin elegido, desde el último: el primer paso cae en J1
  // Girando no responde a nada.
  COMPROBAR(!s.sortear(fuente_fija));
  COMPROBAR(s.mover(1) == ResultadoMover::SinCambio && s.elegido() == 2);
  COMPROBAR(!s.elegir(0) && s.elegido() == 2);
  COMPROBAR(!s.confirmar());
  COMPROBAR(s.estado() == EstadoSorteo::Girando);
  COMPROBAR(!s.resuelto());   // girando, aún no
  s.visto();
  COMPROBAR(s.estado() == EstadoSorteo::Propuesto && s.elegido() == 2);
  s.visto();   // ya no gira: nada
  COMPROBAR(s.estado() == EstadoSorteo::Propuesto);
  // Paso 74.6: sorteado, el resultado ya no se cambia (ni con la rueda ni tocando).
  COMPROBAR(s.resuelto());
  COMPROBAR(s.mover(1) == ResultadoMover::SinCambio && s.mover(-1) == ResultadoMover::SinCambio);
  COMPROBAR(!s.elegir(0) && !s.elegir(3) && s.elegido() == 2);
  COMPROBAR(s.estado() == EstadoSorteo::Propuesto);
  // Confirmar al sorteado (los turnos: el centro); volver a sortear desde él.
  COMPROBAR(s.confirmar());
  COMPROBAR(s.estado() == EstadoSorteo::Confirmado && s.resuelto());
  COMPROBAR(!s.confirmar());
  s_fijo = 1;
  COMPROBAR(s.sortear(fuente_fija));
  COMPROBAR(s.desde() == 2 && s.elegido() == 1);
  COMPROBAR(!s.resuelto());   // girando
  s.visto();
  COMPROBAR(s.resuelto() && s.mover(1) == ResultadoMover::SinCambio);
  // Entrar de nuevo, "?": vuelve a poderse elegir.
  s.empezar(4);
  COMPROBAR(!s.resuelto() && s.mover(1) == ResultadoMover::Movido && s.elegido() == 0);
}

static void prueba_tocar() {
  Sorteo s;
  s.empezar(3);
  // Tocar desde Pregunta lo propone.
  COMPROBAR(s.elegir(1));
  COMPROBAR(s.estado() == EstadoSorteo::Propuesto && s.elegido() == 1);
  // Tocar al mismo no lo cambia (eso confirma, en el gestor).
  COMPROBAR(!s.elegir(1));
  COMPROBAR(!s.elegir(3) && !s.elegir(-1));
  COMPROBAR(s.elegir(0) && s.elegido() == 0);
  COMPROBAR(!s.resuelto());   // a mano, propuesto: aún se cambia
  COMPROBAR(s.confirmar());
  // Paso 74.6: confirmado a mano, ya no se cambia: tocar a otro o mover no hacen nada.
  COMPROBAR(s.resuelto() && s.estado() == EstadoSorteo::Confirmado);
  COMPROBAR(!s.elegir(2) && s.estado() == EstadoSorteo::Confirmado && s.elegido() == 0);
  COMPROBAR(s.mover(1) == ResultadoMover::SinCambio && s.elegido() == 0);
  // Pero se puede sortear otra vez.
  s_fijo = 2;
  COMPROBAR(s.sortear(fuente_fija) && s.elegido() == 2 && s.desde() == 0);
  s.visto();
  // Sin fuente, sale J1.
  COMPROBAR(s.sortear(nullptr) && s.elegido() == 0 && s.desde() == 2);
}

// Paso 57.9: sin los que han perdido (la máscara). J2 fuera: no sale, la rueda se lo salta y
// tocarlo no hace nada; con todos, lo de siempre (el mismo azar).
static void prueba_mascara() {
  Sorteo s;
  s.empezar(4, 0b1101);
  COMPROBAR(s.en_juego(0) && !s.en_juego(1) && s.en_juego(2) && s.en_juego(3));
  COMPROBAR(s.mover(1) == ResultadoMover::Movido && s.elegido() == 0);
  COMPROBAR(s.mover(1) == ResultadoMover::Movido && s.elegido() == 2);
  COMPROBAR(s.mover(-1) == ResultadoMover::Movido && s.elegido() == 0);
  COMPROBAR(s.mover(5) == ResultadoMover::Tope && s.elegido() == 3);
  COMPROBAR(!s.elegir(1) && s.elegido() == 3);
  // Sortear: con 3 que juegan, el azar elige entre ellos (0 -> J1, 1 -> J3, 2 -> J4).
  for (uint32_t k = 0; k < 3; k++) {
    Sorteo t;
    t.empezar(4, 0b1101);
    s_fijo = k;
    COMPROBAR(t.sortear(fuente_fija));
    const int esperado[] = {0, 2, 3};
    COMPROBAR(t.elegido() == esperado[k]);
    COMPROBAR(t.desde() == 3);
  }
  // Con todos, igual que sin máscara.
  for (uint32_t k = 0; k < 4; k++) {
    Sorteo a, b;
    a.empezar(4);
    b.empezar(4, SORTEO_TODOS);
    s_fijo = k;
    a.sortear(fuente_fija);
    b.sortear(fuente_fija);
    COMPROBAR(a.elegido() == b.elegido() && a.elegido() == static_cast<int>(k));
  }
  // Ninguno (o solo de fuera de la partida): todos.
  Sorteo n;
  n.empezar(3, 0b1000);
  COMPROBAR(n.en_juego(0) && n.en_juego(1) && n.en_juego(2) && n.mascara() == 0b111);
  s_fijo = 0;
}

int main() {
  prueba_empezar();
  prueba_rueda();
  prueba_sortear();
  prueba_tocar();
  prueba_mascara();
    return comprobar_resumen("prueba_sorteo");
}
