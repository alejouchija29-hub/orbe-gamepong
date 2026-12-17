// prueba_navegacion.cpp — Pruebas de ui/navegacion en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>

#include "app/partida.h"
#include "ui/navegacion.h"

#include "juego_magic.h"
#include "comprobar.h"

// Atajos para que las comprobaciones se lean mejor.
static constexpr ResultadoMover MOVIDO = ResultadoMover::Movido;
static constexpr ResultadoMover TOPE = ResultadoMover::Tope;

static ConfigPartida config(int jugadores, bool veneno, bool comandante) {
  ConfigPartida c = magic_commander();   // con el impuesto en NO, como antes del paso 65
  c.jugadores = jugadores;
  c.ajustes[MAGIC_VENENO] = veneno;
  c.ajustes[MAGIC_COMANDANTE] = comandante;
  return c;
}

static bool es(Contador c, int indice, int rival = -1) {
  return c.indice == indice && (indice != MAGIC_COMANDANTE || c.rival == rival);
}

// Baja hasta la fila f del jugador actual (desde la fila 0).
static void bajar_a(Navegacion &n, int f) {
  for (int i = 0; i < f; i++) n.mover(Direccion::Abajo);
}

static void prueba_filas() {
  COMPROBAR(Navegacion(juego_magic(), magic_commander()).filas() == 5);    // VIDAS, VENENO, CMD×3
  COMPROBAR(Navegacion(juego_magic(), config(4, false, true)).filas() == 4);
  COMPROBAR(Navegacion(juego_magic(), magic_estandar()).filas() == 2);     // VIDAS, VENENO
  COMPROBAR(Navegacion(juego_magic(), config(2, false, false)).filas() == 1);
  COMPROBAR(Navegacion(juego_magic(), config(3, true, true)).filas() == 4);
  COMPROBAR(Navegacion(juego_magic(), config(9, true,
                                             true)).filas() == 5);   // normaliza a 4 jugadores
  // El impuesto, en NO de serie: con él activo y el máximo de jugadores se llega a
  // MAGIC_FILAS_MAX, y va antes de COMANDANTE.
  ConfigPartida todo = config(JUGADORES_MAX, true, true);
  todo.ajustes[MAGIC_IMPUESTO] = true;
  Navegacion n(juego_magic(), todo);
  COMPROBAR(n.filas() == MAGIC_FILAS_MAX);
  bajar_a(n, 2);
  COMPROBAR(es(n.contador(), MAGIC_IMPUESTO));
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 1));
  // Sin veneno, el impuesto sube.
  todo.ajustes[MAGIC_VENENO] = false;
  Navegacion m(juego_magic(), todo);
  COMPROBAR(m.filas() == 5);
  m.mover(Direccion::Abajo);
  COMPROBAR(es(m.contador(), MAGIC_IMPUESTO));
}

static void prueba_inicio() {
  Navegacion n(juego_magic(), magic_commander());
  COMPROBAR(n.jugador() == 0);
  COMPROBAR(n.fila() == 0);
  COMPROBAR(es(n.contador(), MAGIC_VIDAS));
}

static void prueba_commander() {
  Navegacion n(juego_magic(), magic_commander());
  COMPROBAR(n.mover(Direccion::Abajo) == MOVIDO);
  COMPROBAR(es(n.contador(), MAGIC_VENENO));
  // J1 (índice 0): comandante de 1, 2 y 3.
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 1));
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 2));
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 3));

  // J2 (índice 1): comandante de 0, 2 y 3.
  n.ir_al_inicio();
  n.mover(Direccion::Derecha);
  bajar_a(n, 2);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 0));
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 2));
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 3));
}

static void prueba_sin_veneno() {
  Navegacion n(juego_magic(), config(4, false, true));
  n.mover(Direccion::Derecha);
  n.mover(Direccion::Derecha);   // J3 (índice 2): comandante de 0, 1 y 3
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 0));
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 1));
  n.mover(Direccion::Abajo);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 3));
}

static void prueba_estandar() {
  Navegacion n(juego_magic(), magic_estandar());
  COMPROBAR(n.mover(Direccion::Abajo) == MOVIDO);
  COMPROBAR(es(n.contador(), MAGIC_VENENO));
  COMPROBAR(n.mover(Direccion::Abajo) == TOPE);
  COMPROBAR(n.fila() == 1);
}

static void prueba_solo_vidas() {
  Navegacion n(juego_magic(), config(2, false, false));
  COMPROBAR(n.mover(Direccion::Arriba) == TOPE);
  COMPROBAR(n.mover(Direccion::Abajo) == TOPE);
  COMPROBAR(n.fila() == 0);
  COMPROBAR(n.mover(Direccion::Derecha) == MOVIDO);
  COMPROBAR(n.jugador() == 1);
  COMPROBAR(es(n.contador(), MAGIC_VIDAS));
}

// Para cada jugador y fila, el rival de Comandante nunca es el propio jugador, y cada
// rival aparece una sola vez.
static void prueba_rivales() {
  for (int jugadores = MESA_JUGADORES_MIN; jugadores <= JUGADORES_MAX; jugadores++) {
    for (int j = 0; j < jugadores; j++) {
      Navegacion n(juego_magic(), config(jugadores, true, true));
      int vistos[JUGADORES_MAX] = {};
      for (int f = 0; f < n.filas(); f++) {
        n.ir_al_inicio();
        for (int i = 0; i < j; i++) n.mover(Direccion::Derecha);
        bajar_a(n, f);
        const Contador c = n.contador();
        if (c.indice != MAGIC_COMANDANTE) continue;
        COMPROBAR(c.rival != j);
        COMPROBAR(c.rival >= 0 && c.rival < jugadores);
        if (c.rival >= 0 && c.rival < JUGADORES_MAX) vistos[c.rival]++;
      }
      for (int r = 0; r < jugadores; r++) COMPROBAR(vistos[r] == (r == j ? 0 : 1));
    }
  }
}

static void prueba_bordes() {
  Navegacion n(juego_magic(), magic_commander());
  COMPROBAR(n.mover(Direccion::Arriba) == TOPE);
  COMPROBAR(n.mover(Direccion::Izquierda) == TOPE);
  COMPROBAR(n.jugador() == 0 && n.fila() == 0);

  bajar_a(n, 4);
  COMPROBAR(n.fila() == 4);
  COMPROBAR(n.mover(Direccion::Abajo) == TOPE);
  COMPROBAR(n.fila() == 4);
  COMPROBAR(n.mover(Direccion::Izquierda) == TOPE);   // en J0 tampoco se mueve de fila
  COMPROBAR(n.fila() == 4);

  for (int i = 0; i < 3; i++) COMPROBAR(n.mover(Direccion::Derecha) == MOVIDO);
  COMPROBAR(n.jugador() == 3 && n.fila() == 4);   // al cambiar de jugador, la misma fila
  for (int i = 0; i < 2; i++) n.mover(Direccion::Arriba);
  COMPROBAR(n.mover(Direccion::Derecha) == TOPE);
  COMPROBAR(n.jugador() == 3 && n.fila() == 2);
  COMPROBAR(n.mover(Direccion::Arriba) == MOVIDO);
  COMPROBAR(n.fila() == 1);
}

static void prueba_cambio_jugador() {
  Navegacion n(juego_magic(), magic_commander());
  bajar_a(n, 1);   // VENENO
  COMPROBAR(n.mover(Direccion::Derecha) == MOVIDO);
  COMPROBAR(n.jugador() == 1 && n.fila() == 1);
  COMPROBAR(es(n.contador(), MAGIC_VENENO));
  bajar_a(n, 1);   // COMANDANTE J1
  COMPROBAR(n.mover(Direccion::Izquierda) == MOVIDO);
  // J2 pasa a J1, que era el rival: se intercambian.
  COMPROBAR(n.jugador() == 0 && n.fila() == 2);
  COMPROBAR(n.contador().indice == MAGIC_COMANDANTE && n.contador().rival == 1);
}

static void prueba_ir_al_inicio() {
  Navegacion n(juego_magic(), magic_commander());
  n.mover(Direccion::Derecha);
  n.mover(Direccion::Derecha);
  bajar_a(n, 3);
  n.ir_al_inicio();
  COMPROBAR(n.jugador() == 0 && n.fila() == 0);
  COMPROBAR(es(n.contador(), MAGIC_VIDAS));
}

// Todas las celdas dan un contador que una Partida real con la misma config acepta.
static void prueba_contador_valido() {
  const ConfigPartida configs[] = {
      magic_commander(), config(4, false, true), magic_estandar(), config(2, false, false),
      config(3, true, true), config(2, true, true),
  };
  for (const ConfigPartida &c : configs) {
    Partida p(juego_magic(), c);
    Navegacion n(juego_magic(), c);
    for (int j = 0; j < p.jugadores(); j++) {
      for (int f = 0; f < n.filas(); f++) {
        n.ir_al_inicio();
        for (int i = 0; i < j; i++) n.mover(Direccion::Derecha);
        bajar_a(n, f);
        COMPROBAR(n.jugador() == j && n.fila() == f);
        COMPROBAR(p.sumar(j, n.contador(), 1) != ResultadoSuma::SinCambio);
      }
    }
  }
}

// Al cambiar de jugador a uno vecino (deslizar, paso 38), con cualquier contador activo o
// desactivado y 2, 3 y 4 jugadores: la fila se conserva y, en un contador por rival, el
// rival también, salvo que fuera el jugador nuevo: entonces se intercambian.
static void prueba_conservar_fila() {
  for (int jugadores = 2; jugadores <= 4; jugadores++) {
    for (int veneno = 0; veneno <= 1; veneno++) {
      ConfigPartida c = magic_commander();
      c.jugadores = jugadores;
      c.ajustes[MAGIC_VENENO] = veneno;
      const ConfigPartida norm = config_normalizada(juego_magic(), c);
      for (int fila = 0; fila < Navegacion(juego_magic(), norm).filas(); fila++) {
        for (int j = 0; j + 1 < jugadores; j++) {
          Navegacion n(juego_magic(), norm);
          for (int i = 0; i < j; i++) n.mover(Direccion::Derecha);
          bajar_a(n, fila);
          const Contador antes = n.contador();
          COMPROBAR(n.mover(Direccion::Derecha) == MOVIDO);
          COMPROBAR(n.jugador() == j + 1 && n.fila() == fila);
          const Contador despues = n.contador();
          COMPROBAR(despues.indice == antes.indice);
          if (juego_magic().contadores[antes.indice].por_rival) {
            COMPROBAR(despues.rival != n.jugador());
            COMPROBAR(despues.rival == (antes.rival == j + 1 ? j : antes.rival));
          }
          // Volver deja donde estaba: el mismo contador y el mismo rival.
          COMPROBAR(n.mover(Direccion::Izquierda) == MOVIDO);
          COMPROBAR(n.fila() == fila && n.contador().indice == antes.indice &&
                    n.contador().rival == antes.rival);
          // elegir_jugador hace lo mismo que deslizar.
          Navegacion e(juego_magic(), norm);
          for (int i = 0; i < j; i++) e.mover(Direccion::Derecha);
          bajar_a(e, fila);
          COMPROBAR(e.elegir_jugador(j + 1) == MOVIDO);
          COMPROBAR(e.fila() == fila && e.contador().rival == despues.rival);
        }
      }
    }
  }
}

// elegir_rival(): en una fila por rival, a la de ese rival del mismo contador.
static void prueba_elegir_rival() {
  for (int jugadores = 2; jugadores <= 4; jugadores++) {
    ConfigPartida c = magic_commander();
    c.jugadores = jugadores;
    const ConfigPartida norm = config_normalizada(juego_magic(), c);
    for (int j = 0; j < jugadores; j++) {
      Navegacion n(juego_magic(), norm);
      n.elegir_jugador(j);
      // En VIDAS y en VENENO no es por rival: nada.
      COMPROBAR(n.elegir_rival((j + 1) % jugadores) == ResultadoMover::SinCambio);
      COMPROBAR(n.fila() == 0);
      bajar_a(n, 1);
      COMPROBAR(n.elegir_rival((j + 1) % jugadores) == ResultadoMover::SinCambio);
      COMPROBAR(n.fila() == 1);
      bajar_a(n, 1);
      COMPROBAR(n.contador().indice == MAGIC_COMANDANTE);
      for (int r = 0; r < jugadores; r++) {
        const int rival_antes = n.contador().rival;
        const ResultadoMover m = n.elegir_rival(r);
        if (r == j || r == rival_antes) {
          COMPROBAR(m == ResultadoMover::SinCambio);
          COMPROBAR(n.contador().rival == rival_antes);
        } else {
          COMPROBAR(m == MOVIDO);
          COMPROBAR(n.contador().rival == r && n.contador().indice == MAGIC_COMANDANTE);
        }
        COMPROBAR(n.jugador() == j);   // la víctima no cambia
      }
      COMPROBAR(n.elegir_rival(jugadores) == ResultadoMover::SinCambio);
      COMPROBAR(n.elegir_rival(-1) == ResultadoMover::SinCambio);
    }
  }
}

// elegir_jugador(): salta a ese jugador en la misma fila (como al tocar su sector en la mesa).
static void prueba_elegir_jugador() {
  Navegacion n(juego_magic(), magic_commander());
  COMPROBAR(n.elegir_jugador(2) == MOVIDO);
  COMPROBAR(n.jugador() == 2 && n.fila() == 0);
  // Ya en J3: nada que hacer, también en otra fila.
  COMPROBAR(n.elegir_jugador(2) == ResultadoMover::SinCambio);
  COMPROBAR(n.jugador() == 2 && n.fila() == 0);
  bajar_a(n, 3);
  COMPROBAR(n.elegir_jugador(2) == ResultadoMover::SinCambio);
  COMPROBAR(n.jugador() == 2 && n.fila() == 3);
  // Otro desde una fila de abajo: conserva la fila, como al deslizar a un lado.
  for (int i = 0; i < 2; i++) n.mover(Direccion::Arriba);
  COMPROBAR(n.elegir_jugador(0) == MOVIDO);
  COMPROBAR(n.jugador() == 0 && n.fila() == 1);
  COMPROBAR(es(n.contador(), MAGIC_VENENO));
  // Fuera de la partida: no se mueve.
  COMPROBAR(n.elegir_jugador(4) == ResultadoMover::SinCambio);
  COMPROBAR(n.elegir_jugador(-1) == ResultadoMover::SinCambio);
  COMPROBAR(n.jugador() == 0 && n.fila() == 1);
  Navegacion d(juego_magic(), magic_estandar());   // 2 jugadores
  COMPROBAR(d.elegir_jugador(2) == ResultadoMover::SinCambio);
  COMPROBAR(d.elegir_jugador(1) == MOVIDO && d.jugador() == 1);
}

// elegir_contador() (paso 57, el menú radial): a la primera fila del contador, sin cambiar de
// jugador; en COMANDANTE, la del primer rival. Con IMPUESTO y sin él.
static void prueba_elegir_contador() {
  for (int k = 0; k < 2; k++) {
    const bool impuesto = k == 1;
    ConfigPartida c = magic_commander();   // 4 jugadores, veneno y comandante
    c.ajustes[MAGIC_IMPUESTO] = impuesto;
    Navegacion n(juego_magic(), c);
    COMPROBAR(n.elegir_jugador(2) == MOVIDO);
    COMPROBAR(n.elegir_contador(MAGIC_VIDAS) == ResultadoMover::SinCambio);
    COMPROBAR(n.elegir_contador(MAGIC_VENENO) == MOVIDO);
    COMPROBAR(n.jugador() == 2 && n.fila() == 1 && es(n.contador(), MAGIC_VENENO));
    COMPROBAR(n.elegir_contador(MAGIC_VENENO) == ResultadoMover::SinCambio);
    if (impuesto) {
      COMPROBAR(n.elegir_contador(MAGIC_IMPUESTO) == MOVIDO);
      COMPROBAR(n.fila() == 2 && es(n.contador(), MAGIC_IMPUESTO));
    } else {
      COMPROBAR(n.elegir_contador(MAGIC_IMPUESTO) == ResultadoMover::SinCambio);   // inactivo
      COMPROBAR(es(n.contador(), MAGIC_VENENO));
    }
    // COMANDANTE: el primer rival de J3 es J1.
    COMPROBAR(n.elegir_contador(MAGIC_COMANDANTE) == MOVIDO);
    COMPROBAR(n.jugador() == 2 && n.fila() == (impuesto ? 3 : 2));
    COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 0));
    // En otro rival del mismo contador: ya está en él.
    COMPROBAR(n.elegir_rival(3) == MOVIDO);
    COMPROBAR(n.elegir_contador(MAGIC_COMANDANTE) == ResultadoMover::SinCambio);
    COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 3));
    COMPROBAR(n.elegir_contador(MAGIC_VIDAS) == MOVIDO);
    COMPROBAR(n.jugador() == 2 && n.fila() == 0);
    // Fuera de rango: nada.
    COMPROBAR(n.elegir_contador(-1) == ResultadoMover::SinCambio);
    COMPROBAR(n.elegir_contador(CONTADORES_MAX) == ResultadoMover::SinCambio);
    COMPROBAR(n.elegir_contador(juego_magic().n_contadores) == ResultadoMover::SinCambio);
    COMPROBAR(n.fila() == 0);
  }
  // Con J1, el primer rival es J2.
  Navegacion n(juego_magic(), magic_commander());
  COMPROBAR(n.elegir_contador(MAGIC_COMANDANTE) == MOVIDO);
  COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 1));
}

// Paso 58: arrastrar del atacante a la víctima fija la pareja, solo en una fila por rival.
static void prueba_elegir_pareja() {
  const ResultadoMover NADA = ResultadoMover::SinCambio;
  for (int impuesto = 0; impuesto < 2; impuesto++) {
    ConfigPartida c = magic_commander();
    c.ajustes[MAGIC_IMPUESTO] = impuesto != 0;
    Navegacion n(juego_magic(), c);
    // Fuera de una fila por rival (VIDAS, VENENO, IMPUESTO), nada.
    COMPROBAR(n.elegir_pareja(2, 1) == NADA);
    COMPROBAR(n.jugador() == 0 && n.fila() == 0);
    n.mover(Direccion::Abajo);   // VENENO
    COMPROBAR(n.elegir_pareja(2, 1) == NADA);
    COMPROBAR(es(n.contador(), MAGIC_VENENO) && n.jugador() == 0);
    // En COMANDANTE (J1 recibe de J2): J3 recibe de J2.
    COMPROBAR(n.elegir_contador(MAGIC_COMANDANTE) == MOVIDO);
    COMPROBAR(es(n.contador(), MAGIC_COMANDANTE, 1) && n.jugador() == 0);
    COMPROBAR(n.elegir_pareja(2, 1) == MOVIDO);
    COMPROBAR(n.jugador() == 2 && es(n.contador(), MAGIC_COMANDANTE, 1));
    // Su fila: VIDAS, VENENO, (IMPUESTO), y J2 es el segundo hueco de J3 (J1, J2, J4).
    COMPROBAR(n.fila() == (impuesto ? 3 : 2) + 1);
    // Todas las parejas posibles cuadran.
    for (int v = 0; v < 4; v++) {
      for (int r = 0; r < 4; r++) {
        if (v == r) continue;
        const bool misma = v == n.jugador() && r == n.contador().rival;
        COMPROBAR(n.elegir_pareja(v, r) == (misma ? NADA : MOVIDO));
        COMPROBAR(n.jugador() == v && es(n.contador(), MAGIC_COMANDANTE, r));
        COMPROBAR(n.fila() == (impuesto ? 3 : 2) + (r < v ? r : r - 1));
      }
    }
    // La misma pareja, víctima igual a rival o fuera de rango: nada, sin moverse.
    COMPROBAR(n.elegir_pareja(1, 2) == MOVIDO);
    const int fila = n.fila();
    COMPROBAR(n.elegir_pareja(1, 2) == NADA);
    COMPROBAR(n.elegir_pareja(1, 1) == NADA);
    COMPROBAR(n.elegir_pareja(-1, 2) == NADA);
    COMPROBAR(n.elegir_pareja(4, 2) == NADA);
    COMPROBAR(n.elegir_pareja(1, 4) == NADA);
    COMPROBAR(n.elegir_pareja(1, -1) == NADA);
    COMPROBAR(n.jugador() == 1 && n.fila() == fila && es(n.contador(), MAGIC_COMANDANTE, 2));
  }
  // Con 2 jugadores, la única fila: de J1 recibe de J2 a J2 recibe de J1.
  Navegacion n(juego_magic(), config(2, true, true));
  COMPROBAR(n.elegir_contador(MAGIC_COMANDANTE) == MOVIDO);
  COMPROBAR(n.elegir_pareja(1, 0) == MOVIDO);
  COMPROBAR(n.jugador() == 1 && es(n.contador(), MAGIC_COMANDANTE, 0) && n.fila() == 2);
  COMPROBAR(n.elegir_pareja(1, 0) == NADA);
  // Sin COMANDANTE no hay fila por rival: nada en ninguna.
  Navegacion s(juego_magic(), config(4, true, false));
  for (int f = 0; f < s.filas(); f++) {
    COMPROBAR(!s.en_por_rival());
    COMPROBAR(s.elegir_pareja(2, 1) == NADA);
    s.mover(Direccion::Abajo);
  }
}

int main() {
  prueba_filas();
  prueba_inicio();
  prueba_commander();
  prueba_sin_veneno();
  prueba_estandar();
  prueba_solo_vidas();
  prueba_rivales();
  prueba_bordes();
  prueba_cambio_jugador();
  prueba_ir_al_inicio();
  prueba_contador_valido();
  prueba_elegir_jugador();
  prueba_conservar_fila();
  prueba_elegir_rival();
  prueba_elegir_contador();
  prueba_elegir_pareja();

  return comprobar_resumen("prueba_navegacion");
}
