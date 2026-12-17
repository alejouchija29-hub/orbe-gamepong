// prueba_arrastre.cpp — Pruebas de ui/arrastre (paso 58) en el PC, sin framework: el
// candidato, el estado del arrastre, la línea (curva, punta y aro, todo a r ≤ 162) y sus colores.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>

#include "ui/arrastre.h"
#include "ui/mesa.h"
#include "ui/tema.h"

#include "juego_magic.h"
#include "comprobar.h"

static constexpr uint8_t TODOS = 0x0F;
static constexpr Disposicion MESAS[] = {Disposicion::Frente, Disposicion::Alrededor,
                                        Disposicion::DosYDos};

static ConfigPartida config(Disposicion d, int jugadores) {
  ConfigPartida c = config_commander(juego_magic());
  c.disposicion = d;
  c.jugadores = jugadores;
  return config_normalizada(juego_magic(), c);
}

// Un punto del sector de j, a r del centro en su ángulo medio.
static PuntoArrastre en(const ConfigPartida &c, int j, int r = 110) {
  const double a = mesa_angulo(c.disposicion, c.jugadores, j) * M_PI / 180.0;
  return {static_cast<int>(lround(r * cos(a))), static_cast<int>(lround(r * sin(a)))};
}

// Un punto en una raya (mesa_jugador_en da -1) a r 100, buscándolo por el círculo.
static bool en_raya(const ConfigPartida &c, PuntoArrastre &p) {
  for (int g = 0; g < 360; g++) {
    const double a = g * M_PI / 180.0;
    p = {static_cast<int>(lround(100 * cos(a))), static_cast<int>(lround(100 * sin(a)))};
    if (mesa_jugador_en(c.disposicion, c.jugadores, p.x, p.y) < 0) return true;
  }
  return false;
}

static double radio(const PuntoArrastre &p) { return std::hypot(p.x, p.y); }

// Desde el paso 73 se arrastra en todas las vistas (partida_arrastra se borró con UNO): en las
// mesas, empezar en el centro, que no es de nadie, no engancha.
static void prueba_partida_arrastra() {
  ConfigPartida c = config(Disposicion::Frente, 4);
  for (Disposicion d : MESAS) {
    c.disposicion = d;
    Arrastre a;
    COMPROBAR(!a.empezar(c, TODOS, 0, 0, 0, 30));
    COMPROBAR(!a.activo());
  }
}

// Lo que tiene que cumplir cualquier pose (paso 68.a: también en LISTA y FOCO): todo a r ≤ 162
// (la curva con su halo, por dentro del arco), el aro en el dedo sin candidato y, enganchada, el
// extremo en el ancla del candidato. Guarda en maximo y maximo_curva lo más lejos que llega.
static void s_comprobar_pose(const ConfigPartida &c, const Arrastre &a, int x, int y,
                             double &maximo, double &maximo_curva) {
  const PoseArrastre p = pose_arrastre(c, a, MAGIC_VIDAS);
  COMPROBAR(p.visible && p.contador == MAGIC_VIDAS);
  COMPROBAR(p.curva[0] == arrastre_ancla(c, a.origen(), a.arriba(), a.elegida()));
  for (const PuntoArrastre &q : p.curva) {
    const double r = radio(q) + ARRASTRE_HALO / 2.0;
    if (r > maximo_curva) maximo_curva = r;
    COMPROBAR(r <= ARRASTRE_RADIO_MAX + 4);
  }
  for (const PuntoArrastre &q : p.punta) {
    const double r = radio(q);
    if (r > maximo) maximo = r;
    COMPROBAR(r <= ARRASTRE_RADIO_MAX - ARRASTRE_PUNTA_TRAZO / 2.0 + 1);
  }
  const PuntoArrastre &e = p.curva[ARRASTRE_CURVA_PUNTOS - 1];
  if (a.candidato() >= 0) {
    COMPROBAR(p.enganchado && !p.aro &&
              e == arrastre_ancla(c, a.candidato(), a.arriba(), a.elegida()));
  } else {
    COMPROBAR(!p.enganchado && p.aro && p.aro_x == x && p.aro_y == y);
    COMPROBAR(radio(e) <= ARRASTRE_EXTREMO_MAX + 1);
  }
}

// Paso 68.a, LISTA: de fila a fila. El ancla, en el borde izquierdo de la fila; la curva, por la
// izquierda (su punto del medio, a la izquierda de las dos puntas).
static void prueba_lista() {
  double maximo = 0, maximo_curva = 0;
  for (int n = 2; n <= 4; n++) {
    const ConfigPartida c = config(Disposicion::Lista, n);
    for (int o = 0; o < n; o++) {
      const FilaMesa f = mesa_fila(n, o);
      const PuntoArrastre ancla = arrastre_ancla(c, o);
      COMPROBAR(ancla.x == -f.ancho / 2 + ARRASTRE_LISTA_ANCLA_DX && ancla.y == f.cy);
      COMPROBAR(arrastre_jugador_en(c, 0, 0, f.cy) == o);
      Arrastre a;
      // Desde un eliminado, nada; desde su fila, sí.
      COMPROBAR(!a.empezar(c, static_cast<uint8_t>(TODOS & ~(1u << o)), 0, f.cy, 0, f.cy + 3));
      for (int k = 0; k < n; k++) {
        const int ky = mesa_fila(n, k).cy;
        COMPROBAR(a.empezar(c, TODOS, 30, f.cy, -20, ky));
        COMPROBAR(a.activo() && a.origen() == o && a.candidato() == (k == o ? -1 : k));
        const PoseArrastre p = pose_arrastre(c, a, MAGIC_VIDAS);
        if (k != o) {
          // Por la izquierda de las dos.
          const PuntoArrastre &m = p.curva[ARRASTRE_MITAD];
          COMPROBAR(m.x < ancla.x && m.x < arrastre_ancla(c, k).x);
        }
        COMPROBAR(a.soltar(-20, ky) == (k == o ? -1 : k));
      }
      // El dedo por todo el cristal.
      for (int y = -190; y <= 190; y += 5) {
        for (int x = -190; x <= 190; x += 5) {
          if (std::hypot(x, y) > 190) continue;
          Arrastre b;
          COMPROBAR(b.empezar(c, TODOS, 0, f.cy, x, y));
          s_comprobar_pose(c, b, x, y, maximo, maximo_curva);
        }
      }
    }
  }
  std::printf("prueba_arrastre: LISTA, la punta hasta r %.1f; la curva con el halo, hasta r %.1f\n",
              maximo, maximo_curva);
}

// Paso 69.6, FOCO: entre las tarjetas y la franja (el de arriba). El ancla de una tarjeta, el
// centro de su borde de arriba (paso 69.7: el de la grande si es la víctima elegida, por debajo de
// la flecha); la de la franja, su número. Vale de arriba a una tarjeta, de una tarjeta a otra y de
// una tarjeta a la franja.
static void prueba_foco() {
  double maximo = 0, maximo_curva = 0;
  for (int n = 2; n <= 4; n++) {
    const ConfigPartida c = config(Disposicion::Foco, n);
    for (int arriba = 0; arriba < n; arriba++) {
      COMPROBAR(arrastre_jugador_en(c, arriba, 0, MESA_FOCO_NUMERO_DY) == arriba);
      COMPROBAR(arrastre_jugador_en(c, arriba, 0, MESA_FRANJA_TOQUE_ABAJO) == arriba);
      COMPROBAR(arrastre_jugador_en(c, arriba, 0, 40) == -1);   // la flecha: nadie
      COMPROBAR(arrastre_jugador_en(c, arriba, 0, PARTIDA_BOTON_DY + 20) == -1);
      COMPROBAR(arrastre_ancla(c, arriba, arriba) == (PuntoArrastre{0, MESA_FOCO_NUMERO_DY}));
      for (int k = 1; k < n; k++) {
        const TarjetaMesa t = mesa_tarjeta(n, k);
        const int j = mesa_tarjeta_jugador(n, arriba, k);
        COMPROBAR(arrastre_jugador_en(c, arriba, t.cx, t.cy) == j);
        COMPROBAR(arrastre_ancla(c, j, arriba) == (PuntoArrastre{t.cx, t.cy - t.alto / 2}));
        // Elegida, la grande: su borde de arriba, por debajo de la flecha; las demás, igual.
        const TarjetaMesa g = mesa_tarjeta(n, k, true);
        COMPROBAR(arrastre_ancla(c, j, arriba, j) == (PuntoArrastre{g.cx, g.cy - g.alto / 2}));
        COMPROBAR(g.cy - g.alto / 2 > MESA_FOCO_FLECHA_ABAJO);
        COMPROBAR(arrastre_ancla(c, arriba, arriba, j) == (PuntoArrastre{0, MESA_FOCO_NUMERO_DY}));
        for (int h = 1; h < n; h++) {
          if (h == k) continue;
          const int o = mesa_tarjeta_jugador(n, arriba, h);
          COMPROBAR(arrastre_ancla(c, o, arriba, j) == arrastre_ancla(c, o, arriba));
        }
        {
          // Con ella elegida: de la franja a ella, de ella a la franja y de otra a ella, enganchado
          // a la grande (y la pose, dentro del cristal).
          Arrastre e;
          COMPROBAR(e.empezar(c, TODOS, 0, -60, t.cx, t.cy, arriba, j) && e.elegida() == j);
          s_comprobar_pose(c, e, t.cx, t.cy, maximo, maximo_curva);
          COMPROBAR(e.empezar(c, TODOS, t.cx, t.cy, 0, -60, arriba, j));
          s_comprobar_pose(c, e, 0, -60, maximo, maximo_curva);
          COMPROBAR(pose_arrastre(c, e, MAGIC_VIDAS).curva[0] ==
                    (PuntoArrastre{g.cx, g.cy - g.alto / 2}));
          for (int h = 1; h < n; h++) {
            if (h == k) continue;
            const TarjetaMesa o = mesa_tarjeta(n, h);
            COMPROBAR(e.empezar(c, TODOS, o.cx, o.cy, t.cx, t.cy, arriba, j));
            s_comprobar_pose(c, e, t.cx, t.cy, maximo, maximo_curva);
          }
        }
        // De la tarjeta a la franja y de la franja a la tarjeta.
        Arrastre a;
        COMPROBAR(a.empezar(c, TODOS, t.cx, t.cy, 5, -60, arriba));
        COMPROBAR(a.origen() == j && a.candidato() == arriba && a.soltar(5, -60) == arriba);
        COMPROBAR(a.empezar(c, TODOS, 0, -60, t.cx, t.cy, arriba));
        COMPROBAR(a.origen() == arriba && a.candidato() == j && a.soltar(t.cx, t.cy) == j);
        // De una tarjeta a otra.
        if (k + 1 < n) {
          const TarjetaMesa v = mesa_tarjeta(n, k + 1);
          COMPROBAR(a.empezar(c, TODOS, t.cx, t.cy, v.cx, v.cy, arriba));
          COMPROBAR(a.soltar(v.cx, v.cy) == mesa_tarjeta_jugador(n, arriba, k + 1));
        }
        // Soltar en la propia tarjeta: nada (el gestor lo cuenta como toque, D10).
        COMPROBAR(a.empezar(c, TODOS, t.cx, t.cy, t.cx + 30, t.cy - 40, arriba));
        COMPROBAR(a.soltar(t.cx + 2, t.cy) == -1 && a.origen() == j);
        // Al de arriba eliminado, nada.
        COMPROBAR(a.empezar(c, static_cast<uint8_t>(TODOS & ~(1u << arriba)), t.cx, t.cy, 0, -60,
                            arriba));
        COMPROBAR(a.candidato() == -1);
        for (int y = -190; y <= 190; y += 5) {
          for (int x = -190; x <= 190; x += 5) {
            if (std::hypot(x, y) > 190) continue;
            Arrastre d;
            COMPROBAR(d.empezar(c, TODOS, t.cx, t.cy, x, y, arriba));
            s_comprobar_pose(c, d, x, y, maximo, maximo_curva);
            COMPROBAR(d.empezar(c, TODOS, 0, -60, x, y, arriba));
            s_comprobar_pose(c, d, x, y, maximo, maximo_curva);
          }
        }
      }
    }
  }
  std::printf("prueba_arrastre: FOCO, la punta hasta r %.1f; la curva con el halo, hasta r %.1f\n",
              maximo, maximo_curva);
}

static void prueba_estado() {
  for (Disposicion d : MESAS) {
    for (int n = 2; n <= 4; n++) {
      const ConfigPartida c = config(d, n);
      Arrastre a;
      // Empezar en el centro, en una raya, fuera del cristal: nada.
      COMPROBAR(!a.empezar(c, TODOS, 0, 0, 30, 0));
      COMPROBAR(!a.empezar(c, TODOS, 10, -20, 40, 0));
      PuntoArrastre raya{};
      COMPROBAR(en_raya(c, raya));
      COMPROBAR(!a.empezar(c, TODOS, raya.x, raya.y, raya.x + 25, raya.y));
      const PuntoArrastre fuera = en(c, 0, 179);
      COMPROBAR(!a.empezar(c, TODOS, fuera.x, fuera.y, 0, 0));
      COMPROBAR(!a.activo() && pose_arrastre(c, a, MAGIC_COMANDANTE).visible == false);
      for (int o = 0; o < n; o++) {
        const PuntoArrastre po = en(c, o);
        // Desde un eliminado, nada.
        COMPROBAR(!a.empezar(c, static_cast<uint8_t>(TODOS & ~(1u << o)), po.x, po.y, po.x,
                             po.y + 25));
        COMPROBAR(a.empezar(c, TODOS, po.x, po.y, po.x, po.y));
        COMPROBAR(a.activo() && a.origen() == o && a.candidato() == -1);
        // En su propio sector, temblando: nada.
        COMPROBAR(!a.mover(po.x + 3, po.y - 2));
        COMPROBAR(a.candidato() == -1 && a.x() == po.x + 3 && a.y() == po.y - 2);
        for (int k = 0; k < n; k++) {
          if (k == o) continue;
          const PuntoArrastre pk = en(c, k);
          COMPROBAR(a.mover(pk.x, pk.y));            // engancha: Clic
          COMPROBAR(a.candidato() == k);
          COMPROBAR(!a.mover(pk.x + 4, pk.y + 3));   // tiembla: nada
          COMPROBAR(!a.mover(0, 0));                 // el centro: suelta el candidato, sin Clic
          COMPROBAR(a.candidato() == -1);
          COMPROBAR(a.mover(pk.x, pk.y));            // vuelve: otra vez
          // Con k eliminado, no es candidato.
          Arrastre b;
          COMPROBAR(b.empezar(c, static_cast<uint8_t>(TODOS & ~(1u << k)), po.x, po.y, pk.x,
                              pk.y));
          COMPROBAR(b.candidato() == -1 && !b.mover(pk.x, pk.y + 1));
          COMPROBAR(b.soltar(pk.x, pk.y) == -1 && !b.activo());
        }
        // Soltar: en otro, el destino; en el propio, el centro, una raya o fuera, -1.
        const int k = (o + 1) % n;
        const PuntoArrastre pk = en(c, k);
        COMPROBAR(a.soltar(pk.x, pk.y) == k && !a.activo());
        COMPROBAR(a.origen() == o && a.candidato() == k);
        COMPROBAR(a.soltar(pk.x, pk.y) == -1);   // ya no está activo
        const PuntoArrastre cancelan[] = {po, {0, 0}, {5, 30}, raya, fuera, en(c, k, 185)};
        for (const PuntoArrastre &q : cancelan) {
          COMPROBAR(a.empezar(c, TODOS, po.x, po.y, pk.x, pk.y));
          COMPROBAR(a.candidato() == k);
          COMPROBAR(a.soltar(q.x, q.y) == -1 && !a.activo());
        }
        // Cancelar lo deja inactivo y la pose, sin ver.
        COMPROBAR(a.empezar(c, TODOS, po.x, po.y, pk.x, pk.y));
        a.cancelar();
        COMPROBAR(!a.activo() && !pose_arrastre(c, a, MAGIC_COMANDANTE).visible);
      }
    }
  }
}

static void prueba_pose() {
  double maximo = 0, maximo_curva = 0;
  for (Disposicion d : MESAS) {
    for (int n = 2; n <= 4; n++) {
      const ConfigPartida c = config(d, n);
      for (int o = 0; o < n; o++) {
        const PuntoArrastre ancla = arrastre_ancla(c, o);
        COMPROBAR(std::fabs(radio(ancla) - ARRASTRE_ANCLA_R) <= 1);
        const PuntoArrastre po = en(c, o);
        // El dedo por todo el cristal (y algo fuera), cada 5 px.
        for (int y = -190; y <= 190; y += 5) {
          for (int x = -190; x <= 190; x += 5) {
            if (std::hypot(x, y) > 190) continue;
            Arrastre a;
            COMPROBAR(a.empezar(c, TODOS, po.x, po.y, x, y));
            const PoseArrastre p = pose_arrastre(c, a, MAGIC_COMANDANTE);
            COMPROBAR(p.visible && p.contador == MAGIC_COMANDANTE);
            COMPROBAR(p.color_origen == c.colores[o]);
            COMPROBAR(p.curva[0] == ancla);
            const PuntoArrastre &e = p.curva[ARRASTRE_CURVA_PUNTOS - 1];
            for (const PuntoArrastre &q : p.curva) {
              const double r = radio(q) + ARRASTRE_HALO / 2.0;
              if (r > maximo_curva) maximo_curva = r;
              COMPROBAR(r <= ARRASTRE_RADIO_MAX + 4);   // el halo, por dentro del arco (167)
              COMPROBAR(radio(q) <= ARRASTRE_RADIO_MAX);
            }
            for (const PuntoArrastre &q : p.punta) {
              // Con el contorno encogido y su trazo, lo pintado llega a lo que dicen las medidas.
              const double r = radio(q);
              if (r > maximo) maximo = r;
              COMPROBAR(r <= ARRASTRE_RADIO_MAX - ARRASTRE_PUNTA_TRAZO / 2.0 + 1);
            }
            COMPROBAR(p.punta[3] == p.punta[0]);
            if (a.candidato() >= 0) {
              // Enganchado: al ancla del candidato, sin aro, y la punta hacia fuera.
              COMPROBAR(p.enganchado && !p.aro);
              COMPROBAR(e == arrastre_ancla(c, a.candidato()));
              COMPROBAR(radio(p.punta[0]) > radio(e));
            } else {
              COMPROBAR(!p.enganchado && p.aro && p.aro_x == x && p.aro_y == y);
              COMPROBAR(radio(e) <= ARRASTRE_EXTREMO_MAX + 1);
              if (std::hypot(x, y) <= ARRASTRE_EXTREMO_MAX - 1) {
                COMPROBAR(e.x == x && e.y == y);   // sin recortar, el dedo
              }
            }
            // El punto del medio: un cuarto del ancla y un cuarto del extremo (control en 0, 0).
            const PuntoArrastre &m = p.curva[ARRASTRE_MITAD];
            COMPROBAR(std::abs(m.x - (ancla.x + e.x) / 4.0) <= 1.0);
            COMPROBAR(std::abs(m.y - (ancla.y + e.y) / 4.0) <= 1.0);
          }
        }
      }
    }
  }
  std::printf("prueba_arrastre: la punta, hasta r %.1f (+%d de trazo); la curva con el halo, "
              "hasta r %.1f\n", maximo, ARRASTRE_PUNTA_TRAZO / 2, maximo_curva);
  // Una misma pose es igual a sí misma; otra, distinta.
  const ConfigPartida c = config(Disposicion::Frente, 4);
  Arrastre a;
  const PuntoArrastre p0 = en(c, 0), p1 = en(c, 1);
  COMPROBAR(a.empezar(c, TODOS, p0.x, p0.y, p0.x, p0.y + 20));
  const PoseArrastre x = pose_arrastre(c, a, MAGIC_COMANDANTE);
  COMPROBAR(x == pose_arrastre(c, a, MAGIC_COMANDANTE));
  a.mover(p1.x, p1.y);
  const PoseArrastre y = pose_arrastre(c, a, MAGIC_COMANDANTE);
  COMPROBAR(!(x == y));
  // Enganchado, temblar no cambia la pose (no se repinta).
  a.mover(p1.x + 3, p1.y + 2);
  COMPROBAR(y == pose_arrastre(c, a, MAGIC_COMANDANTE));
  COMPROBAR(PoseArrastre{} == PoseArrastre{});
}

// El abanico trazado con ARRASTRE_PUNTA_TRAZO px rellena el triángulo: cada punto del triángulo
// encogido (el vértice y las dos puntas de la base) queda a medio trazo o menos de un tramo.
static double s_distancia_tramo(double px, double py, const PuntoArrastre &a,
                                const PuntoArrastre &b) {
  const double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
  double t = l2 > 0 ? ((px - a.x) * dx + (py - a.y) * dy) / l2 : 0;
  t = t < 0 ? 0 : (t > 1 ? 1 : t);
  return std::hypot(px - (a.x + t * dx), py - (a.y + t * dy));
}

static void prueba_punta_rellena() {
  int dentro = 0;
  for (Disposicion d : MESAS) {
    const ConfigPartida c = config(d, 3);
    const PuntoArrastre p0 = en(c, 0);
    // Enganchado y siguiendo al dedo en varias direcciones.
    const PuntoArrastre dedos[] = {en(c, 1), en(c, 2), {37, 120}, {-150, 20}, {90, -90}};
    for (const PuntoArrastre &q : dedos) {
      Arrastre a;
      COMPROBAR(a.empezar(c, TODOS, p0.x, p0.y, q.x, q.y));
      const PoseArrastre p = pose_arrastre(c, a, MAGIC_COMANDANTE);
      const PuntoArrastre tri[3] = {p.punta[0], p.punta[1], p.punta[ARRASTRE_PUNTA_PUNTOS - 1]};
      for (double y = -180; y <= 180; y += 0.5) {
        for (double x = -180; x <= 180; x += 0.5) {
          double s[3];
          for (int i = 0; i < 3; i++) {
            const PuntoArrastre &u = tri[i], &v = tri[(i + 1) % 3];
            s[i] = (v.x - u.x) * (y - u.y) - (v.y - u.y) * (x - u.x);
          }
          const bool in = (s[0] >= 0 && s[1] >= 0 && s[2] >= 0) ||
                          (s[0] <= 0 && s[1] <= 0 && s[2] <= 0);
          if (!in) continue;
          dentro++;
          double dmin = 1e9;
          for (int i = 0; i + 1 < ARRASTRE_PUNTA_PUNTOS; i++) {
            const double dd = s_distancia_tramo(x, y, p.punta[i], p.punta[i + 1]);
            if (dd < dmin) dmin = dd;
          }
          COMPROBAR(dmin <= ARRASTRE_PUNTA_TRAZO / 2.0 + 0.5);   // + el redondeo de los puntos
        }
      }
    }
  }
  COMPROBAR(dentro > 0);
}

static void prueba_colores() {
  const Tema &t = tema_oscuro();
  const ConfigPartida c = config(Disposicion::Frente, 4);
  Arrastre a;
  const PuntoArrastre p1 = en(c, 1), p2 = en(c, 2);
  COMPROBAR(a.empezar(c, TODOS, p1.x, p1.y, p1.x, p1.y + 25));
  PoseArrastre p = pose_arrastre(c, a, MAGIC_COMANDANTE);
  ColoresArrastre k = colores_arrastre(p, juego_magic(), t);
  COMPROBAR(k.halo == t.mesa_separador && k.halo_opa == ARRASTRE_HALO_OPA);
  COMPROBAR(k.desde == tema_color(t, c.colores[1]).acento);
  // Sin enganchar, el ámbar de COMANDANTE a opa_secundario sobre el negro; enganchado, entero.
  COMPROBAR(k.hasta == tema_mezcla(t.contador_comandante, t.mesa_separador, t.opa_secundario));
  COMPROBAR(k.aro == t.contador_comandante && k.aro_opa == ARRASTRE_ARO_OPA);
  a.mover(p2.x, p2.y);
  p = pose_arrastre(c, a, MAGIC_COMANDANTE);
  k = colores_arrastre(p, juego_magic(), t);
  COMPROBAR(k.hasta == t.contador_comandante);
  COMPROBAR(k == colores_arrastre(p, juego_magic(), t));
  // Con otro color de jugador, el suyo (sin switch por contador ni por jugador).
  ConfigPartida d = c;
  d.colores[1] = 6;
  COMPROBAR(a.empezar(d, TODOS, p1.x, p1.y, p2.x, p2.y));
  p = pose_arrastre(d, a, MAGIC_COMANDANTE);
  COMPROBAR(colores_arrastre(p, juego_magic(), t).desde == tema_color(t, 6).acento);
  // Un contador de tono neutro (VIDAS): el texto a su opacidad.
  p.contador = MAGIC_VIDAS;
  const ColorTono v = tema_tono(t, TonoContador::Vidas);
  COMPROBAR(colores_arrastre(p, juego_magic(), t).hasta ==
            tema_mezcla(v.color, t.mesa_separador, v.opa));
}

int main() {
  prueba_partida_arrastra();
  prueba_estado();
  prueba_pose();
  prueba_lista();
  prueba_foco();
  prueba_punta_rellena();
  prueba_colores();
  return comprobar_resumen("prueba_arrastre");
}
