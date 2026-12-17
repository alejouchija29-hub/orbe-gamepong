// prueba_mesa.cpp — Pruebas de ui/mesa en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <cstdio>

#include "ui/mesa.h"

#include "medida_fuente.h"
#include "juego_magic.h"
#include "comprobar.h"

static constexpr Disposicion FRENTE = Disposicion::Frente;
static constexpr Disposicion UNO = Disposicion::Uno;
static constexpr Disposicion LISTA = Disposicion::Lista;
static constexpr Disposicion FOCO = Disposicion::Foco;
static constexpr Disposicion MESA = Disposicion::Alrededor;
static constexpr Disposicion DOS = Disposicion::DosYDos;
static constexpr Disposicion SOLO = Disposicion::Solo;
static constexpr double PI = 3.14159265358979;

// El punto a r px del centro en el ángulo a (grados, convención de LVGL), redondeado.
static int px(double r, double a) {
  return static_cast<int>(std::lround(r * std::cos(a * PI / 180)));
}
static int py(double r, double a) {
  return static_cast<int>(std::lround(r * std::sin(a * PI / 180)));
}

static bool asiento(AsientoMesa a, int a1, int a2, int cx, int cy) {
  return a.a1 == a1 && a.a2 == a2 && a.cx == cx && a.cy == cy && a.giro == 0;
}

static void prueba_asientos() {
  COMPROBAR(asiento(mesa_asiento(FRENTE, 2, 0), 90, 270, -98, 0));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 2, 1), 270, 450, 98, 0));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 3, 0), 210, 330, 0, -96));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 3, 1), 330, 450, 83, 48));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 3, 2), 90, 210, -83, 48));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 4, 0), 180, 270, -59, -80));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 4, 1), 270, 360, 59, -80));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 4, 2), 90, 180, -59, 80));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 4, 3), 0, 90, 59, 80));
  // Jugadores fuera de rango se acotan; un j fuera de rango da un sector vacío.
  COMPROBAR(asiento(mesa_asiento(FRENTE, 9, 3), 0, 90, 59, 80));
  // Con 1 jugador no hay mesa (paso 85.2): nada de los asientos de 2.
  COMPROBAR(asiento(mesa_asiento(FRENTE, 1, 0), 0, 0, 0, 0));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 1, 1), 0, 0, 0, 0));
  COMPROBAR(asiento(mesa_asiento(MESA, 1, 0), 0, 0, 0, 0));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 2, 2), 0, 0, 0, 0));
  COMPROBAR(asiento(mesa_asiento(FRENTE, 4, -1), 0, 0, 0, 0));
  // UNO: la pantalla entera para cada uno.
  for (int j = 0; j < 4; j++) COMPROBAR(asiento(mesa_asiento(UNO, 4, j), 0, 360, 0, 0));
  // SOLO (paso 85.2): la pantalla entera para el único jugador, y para nadie más.
  COMPROBAR(asiento(mesa_asiento(SOLO, 1, 0), 0, 360, 0, 0));
  COMPROBAR(asiento(mesa_asiento(SOLO, 1, 1), 0, 0, 0, 0));
  COMPROBAR(asiento(mesa_asiento(SOLO, 4, 0), 0, 0, 0, 0));   // con otros jugadores no vale
  // Sin mesa, nada que tocar ni que pintar: ni sectores, ni filas, ni tarjetas, ni tramos.
  for (Disposicion d : {FRENTE, LISTA, FOCO, MESA, DOS, SOLO, UNO}) {
    COMPROBAR(mesa_angulo(d, 1, 0) == -1);
    COMPROBAR(mesa_jugador_en(d, 1, 0, 100) == -1 && mesa_jugador_en(d, 1, 100, 0) == -1);
  }
  COMPROBAR(mesa_fila(1, 0).ancho == 0 && mesa_fila(1, 0).cy == 0);
  COMPROBAR(mesa_tarjeta(1, 1).ancho == 0 && mesa_tarjeta_jugador(1, 0, 1) == -1);
  COMPROBAR(mesa_tarjeta_hueco(1, 0, 0) == -1 && mesa_tarjeta_en(1, 0, 0, MESA_TARJETA_CY) == -1);
  COMPROBAR(mesa_victima_en_lista(1, 0, 0, 0) == -1);
  COMPROBAR(mesa_tramo(1, 0).inicio == 0 && mesa_tramo(1, 0).fin == 0);
  {
    ConfigPartida c;
    c.jugadores = 1;
    c.disposicion = SOLO;
    COMPROBAR(partida_vista(c) == ModoPartida::Foco);   // hasta el 85.5, la vista de FOCO
    COMPROBAR(partida_boton_abajo(c));   // el botón, abajo, como en FOCO
    COMPROBAR(mesa_arco(SOLO, 1, 0).inicio == mesa_anillo().inicio);
  }
  // Cada sector con a1 en [0, 360) y a1 < a2; y entre todos, 360°.
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    int total = 0;
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(FRENTE, n, j);
      COMPROBAR(a.a1 >= 0 && a.a1 < 360 && a.a1 < a.a2);
      total += a.a2 - a.a1;
    }
    COMPROBAR(total == 360);
  }
}

// El centro de los textos de cada uno está en su sector (y lejos de las rayas).
static void prueba_centros() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(FRENTE, n, j);
      COMPROBAR(mesa_jugador_en(FRENTE, n, a.cx, a.cy) == j);
    }
  }
  // Con 4, en el mockup: J3 abajo a la izquierda.
  COMPROBAR(mesa_jugador_en(FRENTE, 4, -100, 100) == 2);
  COMPROBAR(mesa_jugador_en(FRENTE, 2, -100, 0) == 0);
  COMPROBAR(mesa_jugador_en(FRENTE, 2, 100, 0) == 1);
}

// El centro, las rayas y fuera del cristal no son de nadie (FRENTE y MESA).
static void prueba_zonas_muertas(Disposicion d) {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    COMPROBAR(mesa_jugador_en(d, n, 0, 0) == -1);
    COMPROBAR(mesa_jugador_en(d, n, 23, 0) == -1);
    COMPROBAR(mesa_jugador_en(d, n, 0, -23) == -1);
    COMPROBAR(mesa_jugador_en(d, n, 16, -16) == -1);   // r ≈ 22,6
    // El círculo del centro y su aire (paso 55, r < MESA_CENTRO_LIBRE = 36): en el ángulo medio
    // de cada sector, a r 35 de nadie y a r 37 ya suyo.
    for (int j = 0; j < n; j++) {
      const int a = mesa_angulo(d, n, j);
      COMPROBAR(mesa_jugador_en(d, n, px(35, a), py(35, a)) == -1);
      COMPROBAR(mesa_jugador_en(d, n, px(37, a), py(37, a)) == j);
    }
    COMPROBAR(mesa_jugador_en(d, n, 179, 0) == -1);
    COMPROBAR(mesa_jugador_en(d, n, -127, -127) == -1);   // r ≈ 179,6
    COMPROBAR(mesa_jugador_en(d, n, 200, 200) == -1);
    // Sobre cada raya (el a1 de cada sector) y a 7 px de ella, a varias distancias.
    for (int j = 0; j < n; j++) {
      const int s = mesa_asiento(d, n, j).a1;
      for (int r = 30; r <= 175; r += 5) {
        COMPROBAR(mesa_jugador_en(d, n, px(r, s), py(r, s)) == -1);
        // 7 px a cada lado, perpendicular a la raya.
        const double c = std::cos(s * PI / 180), si = std::sin(s * PI / 180);
        for (int lado = -1; lado <= 1; lado += 2) {
          const int x = static_cast<int>(std::lround(r * c - lado * 7 * si));
          const int y = static_cast<int>(std::lround(r * si + lado * 7 * c));
          COMPROBAR(mesa_jugador_en(d, n, x, y) == -1);
        }
      }
    }
  }
  if (d != FRENTE) return;
  // Con 2 la raya es vertical: x = ±7 es raya; x = ±9, ya de alguien.
  COMPROBAR(mesa_jugador_en(FRENTE, 2, 7, -100) == -1);
  COMPROBAR(mesa_jugador_en(FRENTE, 2, -7, 100) == -1);
  COMPROBAR(mesa_jugador_en(FRENTE, 2, 9, -100) == 1);
  COMPROBAR(mesa_jugador_en(FRENTE, 2, -9, 100) == 0);
  // Por detrás del centro una raya no llega: con 3, la de 90° (abajo) no tapa arriba.
  COMPROBAR(mesa_jugador_en(FRENTE, 3, 0, -100) == 0);
}

// A r = 120, cada grado es de un solo jugador o de nadie, y de nadie solo cerca de una
// raya: a menos de 8 px, que a esa distancia son asin(8 / 120) ≈ 3,8°, así que hasta 3°
// de la raya es de nadie y desde 4° ya es de alguien. Sin huecos ni solapes: cada sector
// recibe todos sus grados salvo esos márgenes. FRENTE, MESA y DOS Y DOS.
static void prueba_barrido(Disposicion d) {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    int por_jugador[JUGADORES_MAX] = {};
    for (int a = 0; a < 360; a++) {
      const int j = mesa_jugador_en(d, n, px(120, a), py(120, a));
      bool cerca_raya = false;
      for (int k = 0; k < n; k++) {
        int g = (a - mesa_asiento(d, n, k).a1) % 360;
        if (g < 0) g += 360;
        if (g <= 3 || g >= 357) cerca_raya = true;
      }
      if (cerca_raya) {
        COMPROBAR(j == -1);
        continue;
      }
      COMPROBAR(j >= 0 && j < n);
      if (j < 0) continue;
      // Y del dueño de ese ángulo.
      const AsientoMesa s = mesa_asiento(d, n, j);
      int desde = (a - s.a1) % 360;
      if (desde < 0) desde += 360;
      COMPROBAR(desde < s.a2 - s.a1);
      por_jugador[j]++;
    }
    for (int j = 0; j < n; j++) {
      const AsientoMesa s = mesa_asiento(d, n, j);
      // Todos sus grados menos los del margen: a1..a1 + 3 y a2 - 3..a2 - 1 (a2 ya es
      // del siguiente).
      COMPROBAR(por_jugador[j] == s.a2 - s.a1 - 7);
    }
  }
}

static void prueba_uno() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    COMPROBAR(mesa_jugador_en(UNO, n, -100, 100) == -1);
    COMPROBAR(mesa_jugador_en(UNO, n, 100, 0) == -1);
    COMPROBAR(mesa_jugador_en(UNO, n, 0, -120) == -1);
  }
  const TramoMesa a = mesa_arco(UNO, 4, 2);
  COMPROBAR(a.inicio == 120 && a.fin == 420);
  // FOCO, igual que UNO: la pantalla entera, y su franja y sus tarjetas aparte (paso 69.6).
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      COMPROBAR(asiento(mesa_asiento(FOCO, n, j), 0, 360, 0, 0));
      const TramoMesa f = mesa_arco(FOCO, n, j);
      COMPROBAR(f.inicio == 120 && f.fin == 420);
    }
    COMPROBAR(asiento(mesa_asiento(FOCO, n, n), 0, 0, 0, 0));
    COMPROBAR(mesa_jugador_en(FOCO, n, -100, 100) == -1);
    COMPROBAR(mesa_jugador_en(FOCO, n, 0, MESA_TARJETA_CY) == -1);   // una tarjeta: no es suya
  }
}

static bool tramo(const TramoMesa &a, int ini, int fin) {
  return a.inicio == ini && a.fin == fin;
}

// El arco de cada jugador de una mesa con sectores (paso 55, el anillo cerrado): un tramo, su
// sector entero menos MESA_ARCO_MARGEN en cada extremo, con inicio en [0, 360) y fin < inicio
// + 360; y los de dos vecinos no se solapan (entre dos, 2·4° de las rayas).
static void comprobar_arcos(Disposicion d) {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      const TramoMesa a = mesa_arco(d, n, j);
      const AsientoMesa s = mesa_asiento(d, n, j);
      COMPROBAR(a.inicio >= 0 && a.inicio < 360 && a.inicio < a.fin && a.fin < a.inicio + 360);
      COMPROBAR(a.inicio == s.a1 + MESA_ARCO_MARGEN && a.fin == s.a2 - MESA_ARCO_MARGEN);
      // El vecino (el sector que empieza en su a2, en el sentido de las agujas; en FRENTE 4
      // no es j + 1) empieza 8° después de que acabe este.
      int vecinos = 0;
      for (int k = 0; k < n; k++) {
        if (mesa_asiento(d, n, k).a1 % 360 != s.a2 % 360) continue;
        vecinos++;
        const TramoMesa b = mesa_arco(d, n, k);
        COMPROBAR(((b.inicio - a.fin) % 360 + 360) % 360 == 2 * MESA_ARCO_MARGEN);
      }
      COMPROBAR(vecinos == 1);
    }
  }
}

// El ángulo medio de cada sector (paso 55): hacia dónde apuntan la punta y la muesca del centro.
static void prueba_angulos() {
  static const int frente[3][4] = {{180, 0}, {270, 30, 150}, {225, 315, 135, 45}};
  static const int mesa[3][4] = {{90, 270}, {90, 210, 330}, {90, 180, 270, 0}};
  static const int dos_4[4] = {45, 135, 225, 315};
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      COMPROBAR(mesa_angulo(FRENTE, n, j) == frente[n - 2][j]);
      COMPROBAR(mesa_angulo(MESA, n, j) == mesa[n - 2][j]);
      COMPROBAR(mesa_angulo(Disposicion::DosYDos, n, j) == (n == 4 ? dos_4[j] : mesa[n - 2][j]));
      for (Disposicion d : {LISTA, UNO, FOCO}) COMPROBAR(mesa_angulo(d, n, j) == -1);
      // Dentro de su sector: lejos del centro, el toque en ese ángulo es suyo.
      for (Disposicion d : {FRENTE, MESA, Disposicion::DosYDos}) {
        const int a = mesa_angulo(d, n, j);
        COMPROBAR(a >= 0 && a < 360);
        COMPROBAR(mesa_jugador_en(d, n, px(120, a), py(120, a)) == j);
      }
    }
    COMPROBAR(mesa_angulo(FRENTE, n, n) == -1 && mesa_angulo(MESA, n, -1) == -1);
  }
  static_assert(MESA_CENTRO_LIBRE == 36 && MESA_RADIO_MUERTO == MESA_CENTRO_LIBRE,
                "el toque muerto del centro es la zona libre");
}

static void prueba_arcos() {
  // Los de FRENTE, uno a uno: margen de 4° en las rayas y, desde el paso 55, sin hueco abajo
  // (J3 y J4 de FRENTE 4 bajan hasta 94° y 86°).
  COMPROBAR(tramo(mesa_arco(FRENTE, 2, 0), 94, 266));
  COMPROBAR(tramo(mesa_arco(FRENTE, 2, 1), 274, 446));
  COMPROBAR(tramo(mesa_arco(FRENTE, 3, 0), 214, 326));
  COMPROBAR(tramo(mesa_arco(FRENTE, 3, 1), 334, 446));
  COMPROBAR(tramo(mesa_arco(FRENTE, 3, 2), 94, 206));
  COMPROBAR(tramo(mesa_arco(FRENTE, 4, 0), 184, 266));
  COMPROBAR(tramo(mesa_arco(FRENTE, 4, 1), 274, 356));
  COMPROBAR(tramo(mesa_arco(FRENTE, 4, 2), 94, 176));
  COMPROBAR(tramo(mesa_arco(FRENTE, 4, 3), 4, 86));
  comprobar_arcos(FRENTE);
  // Un jugador que no existe: sin arco.
  const TramoMesa nada = mesa_arco(FRENTE, 2, 3);
  COMPROBAR(nada.fin <= nada.inicio);
}

static void prueba_partida_vista() {
  ConfigPartida c = magic_commander();   // FRENTE, con veneno y comandante
  Navegacion n(juego_magic(), c);
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  n.mover(Direccion::Derecha);
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);   // otro jugador, en VIDAS
  n.mover(Direccion::Abajo);                              // VENENO: la misma mesa
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  n.mover(Direccion::Abajo);                              // COMANDANTE
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  n.mover(Direccion::Arriba);
  n.mover(Direccion::Arriba);                             // VIDAS otra vez
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  c.disposicion = UNO;   // reservada (paso 72): se ve como FOCO
  COMPROBAR(partida_vista(c) == ModoPartida::Foco);
  // LISTA, como FRENTE: la lista en todas las filas.
  c.disposicion = LISTA;
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  n.mover(Direccion::Abajo);
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  // FOCO, en todas las filas (aquí, VENENO, y luego COMANDANTE y VIDAS).
  c.disposicion = FOCO;
  COMPROBAR(partida_vista(c) == ModoPartida::Foco);
  n.mover(Direccion::Abajo);
  COMPROBAR(partida_vista(c) == ModoPartida::Foco);
  n.mover(Direccion::Arriba);
  n.mover(Direccion::Arriba);
  COMPROBAR(n.fila() == 0);
  COMPROBAR(partida_vista(c) == ModoPartida::Foco);
}

static bool tarjeta(TarjetaMesa t, int cx, int cy, int ancho, int alto, int radio) {
  return t.cx == cx && t.cy == cy && t.ancho == ancho && t.alto == alto && t.radio == radio;
}

// La distancia más lejana del centro de la pantalla a la caja t con las esquinas redondas: la
// del centro de una esquina más su radio.
static double tarjeta_radio(const TarjetaMesa &t) {
  const double ex = std::fabs(static_cast<double>(t.cx)) + t.ancho / 2.0 - t.radio;
  const double ey = std::fabs(static_cast<double>(t.cy)) + t.alto / 2.0 - t.radio;
  return std::hypot(ex, ey) + t.radio;
}

// FOCO (paso 69.6): las tarjetas en sus sitios fijos (con 4, x −84, 0 y +84; con 3, ±46; con 2,
// en el centro), normales de 72 × 52 y la elegida de 92 × 64, todas en y +79; dentro del cristal
// (r <= 166 con su radio), por debajo de la franja (+30) y de la flecha (+44), sin pisarse entre
// ellas (ni con una elegida) y quién va en cada hueco.
static void prueba_tarjetas() {
  COMPROBAR(tarjeta(mesa_tarjeta(2, 1), 0, 79, 72, 52, 12));
  COMPROBAR(tarjeta(mesa_tarjeta(3, 1), -46, 79, 72, 52, 12));
  COMPROBAR(tarjeta(mesa_tarjeta(3, 2, true), 46, 79, 92, 64, 14));
  COMPROBAR(tarjeta(mesa_tarjeta(4, 1), -84, 79, 72, 52, 12));
  COMPROBAR(tarjeta(mesa_tarjeta(4, 2), 0, 79, 72, 52, 12));
  COMPROBAR(tarjeta(mesa_tarjeta(4, 3, true), 84, 79, 92, 64, 14));
  // Fuera de rango, todo a 0; los jugadores se acotan.
  COMPROBAR(tarjeta(mesa_tarjeta(4, 0), 0, 0, 0, 0, 0) && tarjeta(mesa_tarjeta(4, 4), 0, 0, 0, 0, 0));
  COMPROBAR(tarjeta(mesa_tarjeta(9, 3), 84, 79, 72, 52, 12));
  double peor = 0;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int k = 1; k < n; k++) {
      for (bool e : {false, true}) {
        const TarjetaMesa t = mesa_tarjeta(n, k, e);
        COMPROBAR(tarjeta_radio(t) <= MESA_TARJETA_RADIO_MAX);
        if (tarjeta_radio(t) > peor) peor = tarjeta_radio(t);
        COMPROBAR(t.cy - t.alto / 2 > MESA_FOCO_FLECHA_ABAJO);
        COMPROBAR(MESA_FOCO_FLECHA_ARRIBA > MESA_FRANJA_ABAJO);
        // Con la vecina de la derecha (normal o elegida, nunca las dos), a 2 px o más.
        if (k + 1 < n) {
          const TarjetaMesa v = mesa_tarjeta(n, k + 1, false);
          const TarjetaMesa ve = mesa_tarjeta(n, k + 1, true);
          COMPROBAR((v.cx - v.ancho / 2) - (t.cx + t.ancho / 2) >= 2);
          if (!e) COMPROBAR((ve.cx - ve.ancho / 2) - (t.cx + t.ancho / 2) >= 2);
        }
      }
    }
  }
  std::printf("prueba_mesa: FOCO, la esquina de tarjeta más lejana a r %.1f\n", peor);
  // Quién va en cada hueco: (arriba + k) % n, el siguiente en jugar primero; y al revés.
  COMPROBAR(mesa_tarjeta_jugador(4, 0, 1) == 1 && mesa_tarjeta_jugador(4, 0, 3) == 3);
  COMPROBAR(mesa_tarjeta_jugador(4, 2, 1) == 3 && mesa_tarjeta_jugador(4, 2, 2) == 0);
  COMPROBAR(mesa_tarjeta_jugador(3, 2, 1) == 0 && mesa_tarjeta_jugador(2, 1, 1) == 0);
  COMPROBAR(mesa_tarjeta_jugador(4, 0, 0) == -1 && mesa_tarjeta_jugador(4, 0, 4) == -1);
  COMPROBAR(mesa_tarjeta_jugador(4, 4, 1) == -1 && mesa_tarjeta_jugador(4, -1, 1) == -1);
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int a = 0; a < n; a++) {
      COMPROBAR(mesa_tarjeta_hueco(n, a, a) == -1);
      for (int k = 1; k < n; k++) COMPROBAR(mesa_tarjeta_hueco(n, a, mesa_tarjeta_jugador(n, a, k)) == k);
    }
  }
  COMPROBAR(mesa_tarjeta_hueco(4, 0, 4) == -1 && mesa_tarjeta_hueco(4, -1, 1) == -1);
  // El aro: el tramo de arriba, simétrico, entero sobre la franja (en sus puntas, y < +30).
  const TramoMesa aro = mesa_aro_foco();
  COMPROBAR(aro.inicio == 196 && aro.fin == 344 && aro.inicio + aro.fin == 540);
  const double y_punta = 174.0 * std::sin(aro.inicio * std::acos(-1.0) / 180.0);
  COMPROBAR(y_punta < MESA_FRANJA_ABAJO);
}

// El toque de FOCO: cada tarjeta, por toda su caja (también la elegida, más grande); entre dos
// vecinas, un hueco de nadie; la franja, por encima de +36; entre la franja y las tarjetas
// (la flecha) y fuera del cristal, de nadie.
static void prueba_tarjeta_toque() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int a = 0; a < n; a++) {
      for (int k = 1; k < n; k++) {
        const int j = mesa_tarjeta_jugador(n, a, k);
        const TarjetaMesa t = mesa_tarjeta(n, k, false);
        const TarjetaMesa e = mesa_tarjeta(n, k, true);
        COMPROBAR(mesa_tarjeta_en(n, a, t.cx, t.cy) == j);
        // Las esquinas de la normal y, a la altura de las de la elegida, lo mismo a lo ancho (con 4,
        // el borde de la elegida que se acerca a la vecina es del hueco de nadie).
        for (int sx : {-1, 1}) {
          for (int sy : {-1, 1}) {
            COMPROBAR(mesa_tarjeta_en(n, a, t.cx + sx * (t.ancho / 2), t.cy + sy * (t.alto / 2)) == j);
            COMPROBAR(mesa_tarjeta_en(n, a, e.cx + sx * (t.ancho / 2), e.cy + sy * (e.alto / 2)) == j);
          }
        }
        // Nadie a la vez es de dos: cada punto de la banda, de una o de ninguna.
        for (int x = -178; x <= 178; x++) {
          const int q = mesa_tarjeta_en(n, a, x, t.cy);
          if (q < 0) continue;
          const TarjetaMesa c = mesa_tarjeta(n, mesa_tarjeta_hueco(n, a, q), true);
          COMPROBAR(std::abs(x - c.cx) <= MESA_TARJETA_TOQUE_X);
        }
      }
      // Entre la franja y las tarjetas, nadie; por encima, la franja.
      COMPROBAR(mesa_tarjeta_en(n, a, 0, 40) == -1 && !mesa_franja_en(0, 40));
      COMPROBAR(mesa_franja_en(0, 36) && mesa_franja_en(0, -100) && mesa_franja_en(-150, -50));
      COMPROBAR(mesa_tarjeta_en(n, a, 0, 30) == -1);
      COMPROBAR(!mesa_franja_en(0, -179) && !mesa_franja_en(170, -100));
    }
  }
  // Con 4, entre dos sitios (x ±42), el hueco de nadie.
  COMPROBAR(mesa_tarjeta_en(4, 0, -42, 79) == -1 && mesa_tarjeta_en(4, 0, 42, 79) == -1);
  COMPROBAR(mesa_tarjeta_en(3, 0, 0, 79) == -1);
  COMPROBAR(mesa_tarjeta_en(4, 0, -84, 117) == -1);   // por debajo
}

static void prueba_partida_jugador_en() {
  ConfigPartida c = magic_commander();   // FRENTE, 4 jugadores
  Navegacion n(juego_magic(), c);
  // UNO (reservada, como FOCO): nunca.
  c.disposicion = UNO;
  COMPROBAR(partida_jugador_en(c, n, -80, 80) == -1);
  COMPROBAR(partida_jugador_en(c, n, 0, -132) == -1);
  // FRENTE y LISTA, como mesa_jugador_en, en VIDAS y en VENENO.
  for (int fila = 0; fila < 2; fila++) {
    if (fila == 1) n.mover(Direccion::Abajo);   // VENENO de J1
    COMPROBAR(n.fila() == fila);
    for (Disposicion d : {FRENTE, LISTA}) {
      c.disposicion = d;
      for (int x = -170; x <= 170; x += 17) {
        for (int y = -170; y <= 170; y += 17) {
          COMPROBAR(partida_jugador_en(c, n, x, y) == mesa_jugador_en(d, 4, x, y));
        }
      }
    }
  }
  // FOCO (paso 69.6): nunca; sus tarjetas dependen del de arriba (mesa_tarjeta_en, en el gestor).
  c.disposicion = FOCO;
  for (int x = -170; x <= 170; x += 17) {
    for (int y = -170; y <= 170; y += 17) COMPROBAR(partida_jugador_en(c, n, x, y) == -1);
  }
}

static bool rect(RectMesa r, int x1, int y1, int x2, int y2) {
  return r.es_rect && r.x1 == x1 && r.y1 == y1 && r.x2 == x2 && r.y2 == y2;
}

// Con 2 y 4 jugadores cada sector es media pantalla o un cuadrante; con 3, ninguno.
static void prueba_rectangulos() {
  COMPROBAR(rect(mesa_rectangulo(FRENTE, 2, 0), -180, -180, 0, 180));   // izquierda
  COMPROBAR(rect(mesa_rectangulo(FRENTE, 2, 1), 0, -180, 180, 180));    // derecha
  COMPROBAR(rect(mesa_rectangulo(FRENTE, 4, 0), -180, -180, 0, 0));
  COMPROBAR(rect(mesa_rectangulo(FRENTE, 4, 1), 0, -180, 180, 0));
  COMPROBAR(rect(mesa_rectangulo(FRENTE, 4, 2), -180, 0, 0, 180));
  COMPROBAR(rect(mesa_rectangulo(FRENTE, 4, 3), 0, 0, 180, 180));
  for (int j = 0; j < 3; j++) {
    const RectMesa r = mesa_rectangulo(FRENTE, 3, j);
    COMPROBAR(!r.es_rect && r.x1 == 0 && r.y1 == 0 && r.x2 == 0 && r.y2 == 0);
  }
  // UNO: la pantalla entera. Un j fuera de rango (sector vacío): nada.
  COMPROBAR(rect(mesa_rectangulo(UNO, 4, 2), -180, -180, 180, 180));
  COMPROBAR(!mesa_rectangulo(FRENTE, 2, 2).es_rect);
  COMPROBAR(!mesa_rectangulo(FRENTE, 4, -1).es_rect);
  // Cada rectángulo contiene el centro de los textos de su jugador.
  for (int n = 2; n <= 4; n += 2) {
    for (int j = 0; j < n; j++) {
      const RectMesa r = mesa_rectangulo(FRENTE, n, j);
      const AsientoMesa a = mesa_asiento(FRENTE, n, j);
      COMPROBAR(a.cx > r.x1 && a.cx < r.x2 && a.cy > r.y1 && a.cy < r.y2);
    }
  }
}

// --- LISTA ---

static bool fila(FilaMesa f, int cy, int alto, int ancho) {
  return f.cy == cy && f.alto == alto && f.ancho == ancho;
}

static void prueba_lista_filas() {
  COMPROBAR(fila(mesa_fila(2, 0), -34, 84, 236));
  COMPROBAR(fila(mesa_fila(2, 1), 58, 84, 236));
  COMPROBAR(fila(mesa_fila(3, 0), -60, 66, 224));
  COMPROBAR(fila(mesa_fila(3, 1), 8, 66, 224));
  COMPROBAR(fila(mesa_fila(3, 2), 76, 66, 224));
  COMPROBAR(fila(mesa_fila(4, 0), -72, 52, 214));
  COMPROBAR(fila(mesa_fila(4, 1), -20, 52, 214));
  COMPROBAR(fila(mesa_fila(4, 2), 32, 52, 214));
  COMPROBAR(fila(mesa_fila(4, 3), 84, 52, 214));
  // Jugadores fuera de rango se acotan; un j fuera de rango, nada.
  COMPROBAR(fila(mesa_fila(9, 3), 84, 52, 214));
  COMPROBAR(fila(mesa_fila(2, 2), 0, 0, 0));
  COMPROBAR(fila(mesa_fila(4, -1), 0, 0, 0));

  // El asiento: el centro de su fila, sin sector; así, sin arco ni rectángulo.
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      COMPROBAR(asiento(mesa_asiento(LISTA, n, j), 0, 0, 0, mesa_fila(n, j).cy));
      COMPROBAR(mesa_arco(LISTA, n, j).fin <= mesa_arco(LISTA, n, j).inicio);
      COMPROBAR(!mesa_rectangulo(LISTA, n, j).es_rect);
    }
    COMPROBAR(asiento(mesa_asiento(LISTA, n, n), 0, 0, 0, 0));
  }

  // Las píldoras: cada una por debajo de la anterior sin pisarla (solo se pinta la del
  // elegido, pero ninguna pisaría a otra), con sus esquinas
  // (contando la caja entera, más que la píldora redondeada) a r <= 163; por debajo del
  // título "VIDAS" (Montserrat 14: 44 px de ancho y una línea de 16, centrada en
  // MESA_LISTA_TITULO_DY; medidos con su fuente) y por encima de la batería (el botón de
  // abajo, en prueba_boton).
  const int titulo_ancho = fuente_ancho(montserrat_texto_14, "VIDAS");
  const int titulo_alto = fuente_alto(montserrat_texto_14);
  COMPROBAR(titulo_ancho == 44 && titulo_alto == 16);
  const int titulo_abajo = MESA_LISTA_TITULO_DY + titulo_alto / 2;
  const int titulo_arriba = MESA_LISTA_TITULO_DY - titulo_alto / 2;
  COMPROBAR((titulo_ancho / 2) * (titulo_ancho / 2) + titulo_arriba * titulo_arriba < 170 * 170);
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      const FilaMesa f = mesa_fila(n, j);
      const int arriba = f.cy - f.alto / 2;
      const int abajo = f.cy + f.alto / 2;
      const int x = f.ancho / 2;
      for (int y : {arriba, abajo}) COMPROBAR(x * x + y * y <= 163 * 163);
      COMPROBAR(arriba > titulo_abajo);
      COMPROBAR(abajo <= MESA_BATERIA_ARRIBA);
      if (j > 0) {
        const FilaMesa a = mesa_fila(n, j - 1);
        COMPROBAR(a.cy + a.alto / 2 <= arriba);   // con 3, a 2 px; con 4, pegadas (paso 69)
      }
    }
  }
}

// El toque en la lista: el centro de cada fila es suyo, y cada y de una sola fila o de
// nadie (cerca de un punto medio o fuera de los extremos).
static void prueba_lista_toque() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      const FilaMesa f = mesa_fila(n, j);
      COMPROBAR(mesa_jugador_en(LISTA, n, 0, f.cy) == j);
      COMPROBAR(mesa_jugador_en(LISTA, n, -f.ancho / 2 + 4, f.cy) == j);
      COMPROBAR(mesa_jugador_en(LISTA, n, f.ancho / 2 - 4, f.cy) == j);
    }
    const FilaMesa primera = mesa_fila(n, 0);
    const FilaMesa ultima = mesa_fila(n, n - 1);
    const int desde = primera.cy - primera.alto / 2 - MESA_LISTA_MARGEN_FUERA;
    const int hasta = ultima.cy + ultima.alto / 2 + MESA_LISTA_MARGEN_FUERA;
    for (int x : {0, -100, 100}) {
      int anterior = -1;
      for (int y = -180; y <= 180; y++) {
        const int j = mesa_jugador_en(LISTA, n, x, y);
        const bool cristal = x * x + y * y <= MESA_RADIO_CRISTAL * MESA_RADIO_CRISTAL;
        // ¿Cerca de un punto medio?
        bool en_medio = false;
        for (int k = 0; k + 1 < n; k++) {
          const int m = (mesa_fila(n, k).cy + mesa_fila(n, k + 1).cy) / 2;
          if (std::abs(y - m) < MESA_LISTA_MARGEN_MEDIO) en_medio = true;
        }
        if (!cristal || y < desde || y > hasta || en_medio) {
          COMPROBAR(j == -1);
          continue;
        }
        COMPROBAR(j >= 0 && j < n);
        if (j < 0) continue;
        // De arriba abajo, nunca hacia atrás; y cada y, de la fila más cercana.
        COMPROBAR(j >= anterior);
        anterior = j;
        for (int k = 0; k < n; k++) {
          const int dk = std::abs(y - mesa_fila(n, k).cy);
          COMPROBAR(dk >= std::abs(y - mesa_fila(n, j).cy));
        }
      }
    }
    // Sin centro muerto: (0, 0) es de alguien (ningún punto medio cae a menos de 4 px).
    COMPROBAR(mesa_jugador_en(LISTA, n, 0, 0) >= 0);
    // Fuera del cristal, de nadie aunque esté a la altura de una fila.
    COMPROBAR(mesa_jugador_en(LISTA, n, 179, primera.cy) == -1);
  }
  // Con 2 el punto medio es y = 12: de nadie a menos de 4 px, de 9 a 15.
  COMPROBAR(mesa_jugador_en(LISTA, 2, 0, 12) == -1);
  COMPROBAR(mesa_jugador_en(LISTA, 2, 0, 9) == -1);
  COMPROBAR(mesa_jugador_en(LISTA, 2, 0, 15) == -1);
  COMPROBAR(mesa_jugador_en(LISTA, 2, 0, 8) == 0);
  COMPROBAR(mesa_jugador_en(LISTA, 2, 0, 16) == 1);
  COMPROBAR(mesa_jugador_en(LISTA, 2, 0, 0) == 0);
  // Los extremos: hasta el borde de la píldora + 8.
  COMPROBAR(mesa_jugador_en(LISTA, 4, 0, -106) == 0);
  COMPROBAR(mesa_jugador_en(LISTA, 4, 0, -107) == -1);
  COMPROBAR(mesa_jugador_en(LISTA, 4, 0, 118) == 3);   // paso 69: 84 + 26 + 8
  COMPROBAR(mesa_jugador_en(LISTA, 4, 0, 119) == -1);
}

// Las filas de una fila por rival (paso 41; desde el 69.5, las víctimas de quien ataca): sus
// esquinas dentro del círculo y por encima de la batería, la píldora de quien ataca sin tocar la
// primera fila (a 20 px o más: hasta el 69.4 iba ahí la cabecera de la víctima, de −125 a −83),
// el toque y los tramos.
static void prueba_lista_rivales() {
  COMPROBAR(fila(mesa_fila_rival(1, 0), 20, 84, 236));
  COMPROBAR(fila(mesa_fila_rival(2, 0), -28, 66, 240) && fila(mesa_fila_rival(2, 1), 42, 66, 240));
  COMPROBAR(fila(mesa_fila_rival(3, 0), -46, 56, 240) && fila(mesa_fila_rival(3, 2), 74, 56, 240));
  COMPROBAR(fila(mesa_fila_rival(3, 3), 0, 0, 0) && fila(mesa_fila_rival(3, -1), 0, 0, 0));
  COMPROBAR(fila(mesa_fila_rival(0, 0), 0, 0, 0) && fila(mesa_fila_rival(4, 0), 0, 0, 0));
  const int cab_abajo = MESA_LISTA_PILDORA_CY + MESA_LISTA_PILDORA_ALTO / 2;
  COMPROBAR(cab_abajo == -102);
  for (int r = 1; r <= 3; r++) {
    for (int k = 0; k < r; k++) {
      const FilaMesa f = mesa_fila_rival(r, k);
      COMPROBAR(f.cy - f.alto / 2 >= cab_abajo + 20);   // debajo de la píldora, holgada
      // Por encima del botón (paso 69: como mesa_fila, +102 como mucho).
      COMPROBAR(f.cy + f.alto / 2 <= PARTIDA_BOTON_DY - PARTIDA_BOTON_RADIO - 4);
      COMPROBAR(f.cy + f.alto / 2 <= MESA_BATERIA_ARRIBA);
      // Sus puntas, redondas: el centro de cada una a su radio menos 163.
      const double dx = f.ancho / 2.0 - f.alto / 2.0;
      COMPROBAR(std::sqrt(dx * dx + static_cast<double>(f.cy * f.cy)) + f.alto / 2.0 <= 163);
      if (k > 0) {
        const FilaMesa a = mesa_fila_rival(r, k - 1);
        COMPROBAR(a.cy + a.alto / 2 < f.cy - f.alto / 2);   // sin pisarse
      }
    }
  }
  // Toques (paso 69.5): con cada atacante, cada fila, la víctima que le toca; nunca quien ataca,
  // y lo de arriba (la píldora y el rótulo), de nadie.
  for (int n = 2; n <= 4; n++) {
    for (int a = 0; a < n; a++) {
      for (int k = 0; k < n - 1; k++) {
        const FilaMesa f = mesa_fila_rival(n - 1, k);
        const int esperado = k < a ? k : k + 1;
        COMPROBAR(esperado != a);
        COMPROBAR(mesa_victima_en_lista(n, a, 0, f.cy) == esperado);
        COMPROBAR(mesa_victima_en_lista(n, a, 100, f.cy + f.alto / 2 - 3) == esperado);
        COMPROBAR(mesa_victima_en_lista(n, a, -100, f.cy - f.alto / 2 + 3) == esperado);
      }
      for (int y = -178; y <= cab_abajo; y++) COMPROBAR(mesa_victima_en_lista(n, a, 0, y) == -1);
      // Por debajo de la última fila y fuera del cristal, de nadie.
      const FilaMesa u = mesa_fila_rival(n - 1, n - 2);
      COMPROBAR(mesa_victima_en_lista(n, a, 0, u.cy + u.alto / 2 + MESA_LISTA_MARGEN_FUERA + 1) == -1);
      COMPROBAR(mesa_victima_en_lista(n, a, 179, u.cy) == -1);
    }
  }
  // Entre dos filas, de nadie.
  COMPROBAR(mesa_victima_en_lista(4, 0, 0, (-46 + 14) / 2) == -1);
  // Con quien ataca J3 (4 jugadores), las filas son J1, J2 y J4; con J1, J2, J3 y J4.
  COMPROBAR(mesa_victima_en_lista(4, 2, 0, 74) == 3 && mesa_victima_en_lista(4, 2, 0, 14) == 1);
  COMPROBAR(mesa_victima_en_lista(4, 0, 0, -46) == 1 && mesa_victima_en_lista(4, 0, 0, 74) == 3);
  // partida_jugador_en, en LISTA·COMANDANTE, mira al rival de la fila (quien ataca), no a la
  // víctima: J1 víctima de J3, la fila de abajo es J4.
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Lista;
  Navegacion nav(juego_magic(), c);
  nav.elegir_contador(MAGIC_COMANDANTE, 2);
  COMPROBAR(nav.jugador() == 0 && nav.contador().rival == 2);
  COMPROBAR(partida_jugador_en(c, nav, 0, 74) == 3 && partida_jugador_en(c, nav, 0, -46) == 0);
  COMPROBAR(partida_jugador_en(c, nav, 0, 14) == 1);
  // Los tramos: el anillo entero con 1, sin normalizar a 2.
  COMPROBAR(mesa_tramo_rival(1, 0).inicio == 124 && mesa_tramo_rival(1, 0).fin == 416);
  COMPROBAR(mesa_tramo_rival(2, 0).inicio == 124 && mesa_tramo_rival(2, 0).fin == 266);
  COMPROBAR(mesa_tramo_rival(2, 1).inicio == 274 && mesa_tramo_rival(2, 1).fin == 416);
  COMPROBAR(mesa_tramo_rival(3, 0).inicio == 124 && mesa_tramo_rival(3, 0).fin == 216);
  COMPROBAR(mesa_tramo_rival(3, 1).inicio == 224 && mesa_tramo_rival(3, 1).fin == 316);
  COMPROBAR(mesa_tramo_rival(3, 2).inicio == 324 && mesa_tramo_rival(3, 2).fin == 416);
  COMPROBAR(mesa_tramo_rival(3, 3).inicio == 0 && mesa_tramo_rival(0, 0).fin == 0);
}

static void prueba_lista_tramos() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    int total = 0;
    const int largo = mesa_tramo(n, 0).fin - mesa_tramo(n, 0).inicio;
    for (int j = 0; j < n; j++) {
      const TramoMesa t = mesa_tramo(n, j);
      COMPROBAR(t.inicio >= MESA_ANILLO_INICIO && t.fin <= MESA_ANILLO_FIN);
      COMPROBAR(t.inicio < t.fin);
      COMPROBAR(t.fin - t.inicio == largo);   // todos iguales
      if (j > 0) COMPROBAR(t.inicio - mesa_tramo(n, j - 1).fin >= MESA_TRAMO_SEPARACION);
      total += t.fin - t.inicio + MESA_TRAMO_SEPARACION;
      // Hasta dónde: de inicio (0) a fin (1000), sin bajar nunca, y acotado.
      COMPROBAR(mesa_tramo_hasta(t, 0) == t.inicio);
      COMPROBAR(mesa_tramo_hasta(t, 1000) == t.fin);
      COMPROBAR(mesa_tramo_hasta(t, -50) == t.inicio);
      COMPROBAR(mesa_tramo_hasta(t, 5000) == t.fin);
      int antes = t.inicio;
      for (int p = 0; p <= 1000; p++) {
        const int h = mesa_tramo_hasta(t, p);
        COMPROBAR(h >= antes && h >= t.inicio && h <= t.fin);
        antes = h;
      }
    }
    COMPROBAR(total == MESA_ANILLO_FIN - MESA_ANILLO_INICIO);   // 300 con separaciones
  }
  COMPROBAR(mesa_tramo(2, 0).inicio == 124 && mesa_tramo(2, 0).fin == 266);
  COMPROBAR(mesa_tramo(2, 1).inicio == 274 && mesa_tramo(2, 1).fin == 416);
  COMPROBAR(mesa_tramo(3, 2).inicio == 324 && mesa_tramo(3, 2).fin == 416);
  COMPROBAR(mesa_tramo(4, 3).inicio == 349 && mesa_tramo(4, 3).fin == 416);
  COMPROBAR(mesa_tramo(4, 4).inicio == 0 && mesa_tramo(4, 4).fin == 0);
  COMPROBAR(mesa_tramo_hasta(mesa_tramo(2, 0), 500) == 195);
}

// --- MESA (Disposicion::Alrededor): los sectores de FRENTE, cada uno hacia su jugador ---

static bool asiento_girado(AsientoMesa a, int a1, int a2, int cx, int cy, int giro) {
  return a.a1 == a1 && a.a2 == a2 && a.cx == cx && a.cy == cy && a.giro == giro;
}

static void prueba_alrededor() {
  // Los asientos, uno a uno.
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 2, 0), 0, 180, 0, 97, 0));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 2, 1), 180, 360, 0, -97, 180));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 3, 0), 30, 150, 0, 92, 0));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 3, 1), 150, 270, -80, -46, 120));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 3, 2), 270, 390, 80, -46, 240));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 4, 0), 45, 135, 0, 91, 0));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 4, 1), 135, 225, -91, 0, 90));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 4, 2), 225, 315, 0, -91, 180));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 4, 3), 315, 405, 91, 0, 270));
  // Fuera de rango, como en FRENTE.
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 9, 3), 315, 405, 91, 0, 270));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 2, 2), 0, 0, 0, 0, 0));
  COMPROBAR(asiento_girado(mesa_asiento(MESA, 4, -1), 0, 0, 0, 0, 0));

  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    // Los sectores cubren los 360° seguidos: cada uno empieza donde acaba el anterior
    // (el último acaba donde empieza el primero, una vuelta después).
    int total = 0;
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(MESA, n, j);
      const AsientoMesa sig = mesa_asiento(MESA, n, (j + 1) % n);
      COMPROBAR(a.a1 >= 0 && a.a1 < 360 && a.a1 < a.a2);
      COMPROBAR(a.a2 % 360 == sig.a1);
      total += a.a2 - a.a1;
      // El giro mira hacia el jugador: el ángulo medio de su sector menos 90 (0 abajo).
      COMPROBAR(a.giro == ((a.a1 + a.a2) / 2 - 90 + 360) % 360);
      // El centro de sus textos (y el centro de su sector, a r = 100) es suyo.
      COMPROBAR(mesa_jugador_en(MESA, n, a.cx, a.cy) == j);
      const int medio = (a.a1 + a.a2) / 2;
      COMPROBAR(mesa_jugador_en(MESA, n, px(100, medio), py(100, medio)) == j);
    }
    COMPROBAR(total == 360);
    // J1 siempre abajo.
    COMPROBAR(mesa_jugador_en(MESA, n, 0, 120) == 0);
  }
  // Con 2 la raya es horizontal: y = ±7 es raya; y = ±9, ya de alguien.
  COMPROBAR(mesa_jugador_en(MESA, 2, 100, 7) == -1);
  COMPROBAR(mesa_jugador_en(MESA, 2, -100, -7) == -1);
  COMPROBAR(mesa_jugador_en(MESA, 2, 100, 9) == 0);
  COMPROBAR(mesa_jugador_en(MESA, 2, -100, -9) == 1);
  // Con 4, en diagonal: (100, 100) es raya; a los lados, J1 (abajo) y J4 (derecha).
  COMPROBAR(mesa_jugador_en(MESA, 4, 100, 100) == -1);
  COMPROBAR(mesa_jugador_en(MESA, 4, 80, 120) == 0);
  COMPROBAR(mesa_jugador_en(MESA, 4, 120, 80) == 3);
  COMPROBAR(mesa_jugador_en(MESA, 4, -120, 0) == 1);
  COMPROBAR(mesa_jugador_en(MESA, 4, 0, -120) == 2);
  // Con 3: la raya de arriba (270°) separa a J2 (izquierda) de J3 (derecha).
  COMPROBAR(mesa_jugador_en(MESA, 3, -5, -100) == -1);
  COMPROBAR(mesa_jugador_en(MESA, 3, -20, -100) == 1);
  COMPROBAR(mesa_jugador_en(MESA, 3, 20, -100) == 2);

  // Los arcos: desde el paso 55, uno por jugador, también J1 (abajo), sin hueco.
  COMPROBAR(tramo(mesa_arco(MESA, 2, 0), 4, 176));
  COMPROBAR(tramo(mesa_arco(MESA, 2, 1), 184, 356));
  COMPROBAR(tramo(mesa_arco(MESA, 3, 0), 34, 146));
  COMPROBAR(tramo(mesa_arco(MESA, 3, 1), 154, 266));
  COMPROBAR(tramo(mesa_arco(MESA, 3, 2), 274, 386));
  COMPROBAR(tramo(mesa_arco(MESA, 4, 0), 49, 131));
  COMPROBAR(tramo(mesa_arco(MESA, 4, 1), 139, 221));
  COMPROBAR(tramo(mesa_arco(MESA, 4, 2), 229, 311));
  COMPROBAR(tramo(mesa_arco(MESA, 4, 3), 319, 401));
  comprobar_arcos(MESA);
  comprobar_arcos(Disposicion::DosYDos);

  // Los fondos: con 2, rectángulos (abajo y arriba); con 3 y 4, cuñas.
  COMPROBAR(rect(mesa_rectangulo(MESA, 2, 0), -180, 0, 180, 180));
  COMPROBAR(rect(mesa_rectangulo(MESA, 2, 1), -180, -180, 180, 0));
  for (int n = 3; n <= 4; n++) {
    for (int j = 0; j < n; j++) COMPROBAR(!mesa_rectangulo(MESA, n, j).es_rect);
  }

  // En la partida, como FRENTE: la mesa en todas las filas.
  ConfigPartida c = magic_commander();
  c.disposicion = MESA;
  Navegacion nav(juego_magic(), c);
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  for (int x = -170; x <= 170; x += 17) {
    for (int y = -170; y <= 170; y += 17) {
      COMPROBAR(partida_jugador_en(c, nav, x, y) == mesa_jugador_en(MESA, 4, x, y));
    }
  }
  COMPROBAR(partida_jugador_en(c, nav, -120, 0) == 1);
  nav.mover(Direccion::Abajo);   // VENENO
  COMPROBAR(nav.fila() == 1);
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  COMPROBAR(partida_jugador_en(c, nav, -120, 0) == 1);
  nav.mover(Direccion::Abajo);   // COMANDANTE
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
}

// --- DOS Y DOS (Disposicion::DosYDos, paso 51): mesa cuadrada, dos jugadores por lado ---

static void prueba_dos_y_dos() {
  // Con 4: los cuadrantes rectos, en el sentido de las agujas desde abajo a la derecha, y
  // la mitad de arriba girada 180°.
  COMPROBAR(asiento_girado(mesa_asiento(DOS, 4, 0), 0, 90, 64, 60, 0));
  COMPROBAR(asiento_girado(mesa_asiento(DOS, 4, 1), 90, 180, -64, 60, 0));
  COMPROBAR(asiento_girado(mesa_asiento(DOS, 4, 2), 180, 270, -64, -60, 180));
  COMPROBAR(asiento_girado(mesa_asiento(DOS, 4, 3), 270, 360, 64, -60, 180));
  COMPROBAR(asiento_girado(mesa_asiento(DOS, 9, 3), 270, 360, 64, -60, 180));   // se acota
  COMPROBAR(asiento_girado(mesa_asiento(DOS, 4, 4), 0, 0, 0, 0, 0));
  COMPROBAR(asiento_girado(mesa_asiento(DOS, 4, -1), 0, 0, 0, 0, 0));
  // Con 2 y 3, exactamente MESA: asientos, toques, arcos y fondos.
  for (int n = 2; n <= 3; n++) {
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(DOS, n, j), b = mesa_asiento(MESA, n, j);
      COMPROBAR(asiento_girado(a, b.a1, b.a2, b.cx, b.cy, b.giro));
      const TramoMesa x = mesa_arco(DOS, n, j), y = mesa_arco(MESA, n, j);
      COMPROBAR(tramo(x, y.inicio, y.fin));
      const RectMesa r = mesa_rectangulo(DOS, n, j), q = mesa_rectangulo(MESA, n, j);
      COMPROBAR(r.es_rect == q.es_rect && r.x1 == q.x1 && r.y1 == q.y1 && r.x2 == q.x2 &&
                r.y2 == q.y2);
    }
    for (int x = -180; x <= 180; x += 3) {
      for (int y = -180; y <= 180; y += 3) {
        COMPROBAR(mesa_jugador_en(DOS, n, x, y) == mesa_jugador_en(MESA, n, x, y));
      }
    }
  }

  // Los toques con 4, uno por cuadrante; sobre las rayas (la cruz), de nadie.
  COMPROBAR(mesa_jugador_en(DOS, 4, 90, 90) == 0);
  COMPROBAR(mesa_jugador_en(DOS, 4, -90, 90) == 1);
  COMPROBAR(mesa_jugador_en(DOS, 4, -90, -90) == 2);
  COMPROBAR(mesa_jugador_en(DOS, 4, 90, -90) == 3);
  COMPROBAR(mesa_jugador_en(DOS, 4, 0, 100) == -1);
  COMPROBAR(mesa_jugador_en(DOS, 4, 0, -100) == -1);
  COMPROBAR(mesa_jugador_en(DOS, 4, 100, 0) == -1);
  COMPROBAR(mesa_jugador_en(DOS, 4, -100, 0) == -1);
  COMPROBAR(mesa_jugador_en(DOS, 4, 7, 100) == -1 && mesa_jugador_en(DOS, 4, 8, 100) == 0);
  COMPROBAR(mesa_jugador_en(DOS, 4, -8, 100) == 1 && mesa_jugador_en(DOS, 4, 100, -8) == 3);
  for (int j = 0; j < 4; j++) {
    const AsientoMesa a = mesa_asiento(DOS, 4, j);
    COMPROBAR(mesa_jugador_en(DOS, 4, a.cx, a.cy) == j);   // el centro de sus textos es suyo
  }

  // Los arcos con 4: cada cuadrante entero salvo el margen (desde el paso 55, sin hueco).
  COMPROBAR(tramo(mesa_arco(DOS, 4, 0), 4, 86));
  COMPROBAR(tramo(mesa_arco(DOS, 4, 1), 94, 176));
  COMPROBAR(tramo(mesa_arco(DOS, 4, 2), 184, 266));
  COMPROBAR(tramo(mesa_arco(DOS, 4, 3), 274, 356));

  // Los fondos con 4: los cuatro cuadrantes, rectángulos (lo más barato de pintar).
  COMPROBAR(rect(mesa_rectangulo(DOS, 4, 0), 0, 0, 180, 180));
  COMPROBAR(rect(mesa_rectangulo(DOS, 4, 1), -180, 0, 0, 180));
  COMPROBAR(rect(mesa_rectangulo(DOS, 4, 2), -180, -180, 0, 0));
  COMPROBAR(rect(mesa_rectangulo(DOS, 4, 3), 0, -180, 180, 0));

  // En la partida: la mesa en todas las filas, y el toque, el de los sectores.
  ConfigPartida c = magic_commander();
  c.disposicion = DOS;
  Navegacion nav(juego_magic(), c);
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  for (int x = -170; x <= 170; x += 17) {
    for (int y = -170; y <= 170; y += 17) {
      COMPROBAR(partida_jugador_en(c, nav, x, y) == mesa_jugador_en(DOS, 4, x, y));
    }
  }
  nav.mover(Direccion::Abajo);   // VENENO
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  nav.mover(Direccion::Abajo);   // COMANDANTE
  COMPROBAR(partida_vista(c) == ModoPartida::Mesa);
  COMPROBAR(partida_jugador_en(c, nav, -90, -90) == 2);
}

// El medidor de los sectores (paso 38), con mesa_tramo_hasta() sobre el arco (desde el paso 55,
// un tramo): nunca se sale, y con 1000, lleno.
static void prueba_arco_hasta() {
  const TramoMesa a = mesa_arco(Disposicion::Alrededor, 2, 0);
  COMPROBAR(tramo(a, 4, 176));
  COMPROBAR(mesa_tramo_hasta(a, 0) == 4);
  COMPROBAR(mesa_tramo_hasta(a, 500) == 90);
  COMPROBAR(mesa_tramo_hasta(a, 1000) == 176);
  for (Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos}) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      for (int j = 0; j < n; j++) {
        const TramoMesa ar = mesa_arco(d, n, j);
        for (int p = 0; p <= 1000; p++) {
          const int h = mesa_tramo_hasta(ar, p);
          COMPROBAR(h >= ar.inicio && h <= ar.fin);
        }
        COMPROBAR(mesa_tramo_hasta(ar, 1000) == ar.fin);
      }
    }
  }
}

// El botón de la partida (paso 57): en las mesas, el centro (r < 36); en UNO, LISTA y FOCO, abajo,
// en (0, 140) con r 25 (de y = 115 a 165, paso 69) y su toque de r 34 (de y = 106 a 174).
// Ninguna píldora de LISTA (ni las de los rivales) baja a menos de 4 px de su círculo (y <= 111),
// ninguna tarjeta de FOCO baja de ahí ni toca su círculo, y en LISTA con 4 el toque es del botón cerca de él y
// de la última fila a sus lados.
static void prueba_boton() {
  ConfigPartida c = magic_commander();
  for (Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos}) {
    c.disposicion = d;
    COMPROBAR(!partida_boton_abajo(c));
    COMPROBAR(partida_boton_en(c, 0, 0) && partida_boton_en(c, 25, 25));
    COMPROBAR(!partida_boton_en(c, 36, 0) && !partida_boton_en(c, 0, PARTIDA_BOTON_DY));
  }
  for (Disposicion d : {Disposicion::Uno, Disposicion::Lista, Disposicion::Foco}) {
    c.disposicion = d;
    COMPROBAR(partida_boton_abajo(c));
    COMPROBAR(!partida_boton_en(c, 0, 0));
    COMPROBAR(partida_boton_en(c, 0, PARTIDA_BOTON_DY) && partida_boton_en(c, 0, 106) &&
              partida_boton_en(c, 0, 174) && partida_boton_en(c, 34, PARTIDA_BOTON_DY));
    COMPROBAR(!partida_boton_en(c, 0, 105) && !partida_boton_en(c, 35, PARTIDA_BOTON_DY));
  }
  COMPROBAR(PARTIDA_BOTON_DY == 140 && PARTIDA_BOTON_RADIO == 25 && PARTIDA_BOTON_TOQUE == 34);
  COMPROBAR(PARTIDA_BOTON_DY + PARTIDA_BOTON_RADIO <= MESA_RADIO_CRISTAL - 13);   // dentro del anillo
  // En el hueco del anillo (de 60° a 120°, abajo): visto desde el centro, el círculo ocupa
  // 90° ± asin(r / dy), unos 10,3°.
  const double medio_angulo = std::asin(static_cast<double>(PARTIDA_BOTON_RADIO) / PARTIDA_BOTON_DY) *
                              180.0 / std::acos(-1.0);
  COMPROBAR(90.0 - medio_angulo > 60.0 && 90.0 + medio_angulo < 120.0);
  // Lo más bajo que llega una fila: 4 px por encima del círculo (y <= 111). Las filas son de
  // lado a lado (su caja es más ancha que el botón), así que vale para todo |x| < r.
  const int libre = PARTIDA_BOTON_DY - PARTIDA_BOTON_RADIO - 4;   // 111
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      const FilaMesa f = mesa_fila(n, j);
      COMPROBAR(f.cy + f.alto / 2 <= libre);
      COMPROBAR(f.ancho / 2 >= PARTIDA_BOTON_RADIO);
    }
    for (int k = 0; k < n - 1; k++) {
      const FilaMesa f = mesa_fila_rival(n - 1, k);
      COMPROBAR(f.cy + f.alto / 2 <= libre);
      for (bool e : {false, true}) {
        const TarjetaMesa t = mesa_tarjeta(n, k + 1, e);
        COMPROBAR(t.cy + t.alto / 2 <= libre);
        // Del círculo del botón, la caja de la tarjeta (sin contar sus esquinas), a 4 px o más.
        const double dx = std::fmax(std::fabs(static_cast<double>(t.cx)) - t.ancho / 2.0, 0);
        const double dy = PARTIDA_BOTON_DY - (t.cy + t.alto / 2.0);
        COMPROBAR(std::hypot(dx, dy) - PARTIDA_BOTON_RADIO >= 4);
      }
    }
  }
  // LISTA con 4 (paso 69): la banda de la última fila (de 58 a 110, y hasta 118 con el margen)
  // se mete en el toque del botón, que se mira antes. En el centro, de y = 106 abajo, el botón;
  // en el centro de la fila (y 84) y a sus lados (x ±80), J4.
  c.disposicion = Disposicion::Lista;
  Navegacion nav(juego_magic(), c);
  COMPROBAR(partida_boton_en(c, 0, 106) && partida_boton_en(c, 0, 110) &&
            partida_boton_en(c, 0, 118));
  COMPROBAR(partida_jugador_en(c, nav, 0, 110) == 3);   // de J4 si no fuera por el botón
  COMPROBAR(!partida_boton_en(c, 0, 84) && partida_jugador_en(c, nav, 0, 84) == 3);
  COMPROBAR(!partida_boton_en(c, 0, 105) && partida_jugador_en(c, nav, 0, 105) == 3);
  for (int x : {-80, 80}) {
    for (int y : {84, 100, 110}) {
      COMPROBAR(!partida_boton_en(c, x, y) && partida_jugador_en(c, nav, x, y) == 3);
    }
  }
}

// Paso 69.4: la cabecera de LISTA (la píldora "ANA ATACA", o el título) se toca en una banda de
// y −150 a −107 y |x| <= 110 que no se solapa con el toque de ninguna fila (con 2, 3 y 4, en
// cualquier x) ni con el del botón, y que coge la píldora entera (su alto) y el título.
static void prueba_lista_cabecera() {
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Lista;
  COMPROBAR(mesa_lista_cabecera_en(0, MESA_LISTA_PILDORA_CY));
  COMPROBAR(mesa_lista_cabecera_en(0, MESA_LISTA_TITULO_DY));
  COMPROBAR(mesa_lista_cabecera_en(MESA_LISTA_PILDORA_TOQUE_X, -150));
  COMPROBAR(mesa_lista_cabecera_en(-MESA_LISTA_PILDORA_TOQUE_X, -107));
  COMPROBAR(!mesa_lista_cabecera_en(0, -151) && !mesa_lista_cabecera_en(0, -106));
  COMPROBAR(!mesa_lista_cabecera_en(MESA_LISTA_PILDORA_TOQUE_X + 1, -120));
  // La píldora entera (de −130 a −102) cae en la banda salvo sus 5 px de abajo, que son ya del
  // toque de la primera fila con 4 (desde −106): se toca de sobra por encima.
  COMPROBAR(MESA_LISTA_PILDORA_TOQUE_ARRIBA <= MESA_LISTA_PILDORA_CY - MESA_LISTA_PILDORA_ALTO / 2);
  int solapes = 0;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    c.jugadores = n;
    for (int v = 0; v < n; v++) {
      Navegacion nav(juego_magic(), c);
      nav.elegir_jugador(v);
      for (int y = -180; y <= 180; y++) {
        for (int x = -180; x <= 180; x += 4) {
          if (!mesa_lista_cabecera_en(x, y)) continue;
          if (partida_jugador_en(c, nav, x, y) >= 0) solapes++;
          if (mesa_victima_en_lista(n, v, x, y) >= 0) solapes++;
          if (partida_boton_en(c, x, y)) solapes++;
        }
      }
    }
  }
  COMPROBAR(solapes == 0);
  // Con 4, la primera fila empieza a tocarse justo debajo.
  c.jugadores = 4;
  COMPROBAR(partida_jugador_en(c, Navegacion(juego_magic(), c), 0, MESA_LISTA_PILDORA_TOQUE_ABAJO + 1) == 0);
}

int main() {
  prueba_angulos();
  prueba_arco_hasta();
  prueba_asientos();
  prueba_centros();
  prueba_zonas_muertas(FRENTE);
  prueba_zonas_muertas(MESA);
  prueba_barrido(FRENTE);
  prueba_barrido(MESA);
  prueba_zonas_muertas(DOS);
  prueba_barrido(DOS);
  prueba_alrededor();
  prueba_dos_y_dos();
  prueba_uno();
  prueba_arcos();
  prueba_partida_vista();
  prueba_tarjetas();
  prueba_tarjeta_toque();
  prueba_partida_jugador_en();
  prueba_rectangulos();
  prueba_lista_filas();
  prueba_lista_toque();
  prueba_lista_tramos();
  prueba_lista_rivales();

  prueba_boton();
  prueba_lista_cabecera();
  return comprobar_resumen("prueba_mesa");
}
