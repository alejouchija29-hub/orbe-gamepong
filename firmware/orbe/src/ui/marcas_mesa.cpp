// marcas_mesa.cpp — Dónde van las marcas de cada jugador en las mesas (ver marcas_mesa.h).

#include "marcas_mesa.h"

#include <math.h>

#include "../recursos/marcas/marcas_iconos.h"
#include "aspecto_contador.h"
#include "mesa.h"

static_assert(MARCAS_MESA_LADO == MARCAS_LADO_GRANDE_GEN, "el lado, el del script");
static_assert(MARCAS_MESA_R * 10 + MARCAS_GRANDE_TINTA_LEJOS_D <= (174 - 7) * 10,
              "las marcas, por dentro del arco del elegido (ui/pagina_mesa)");

bool MarcasJugadorMesa::operator==(const MarcasJugadorMesa &o) const {
  if (n != o.n) return false;
  for (int k = 0; k < n && k < MARCADORES_MAX; k++) {
    if (!(m[k] == o.m[k])) return false;
  }
  return true;
}

static constexpr double s_pi = 3.14159265358979323846;

int marcas_mesa_hueco(Disposicion d, int jugadores) {
  const int n = jugadores < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
                                           : (jugadores > JUGADORES_MAX ? JUGADORES_MAX : jugadores);
  // Medidos con prueba_pose_mesa (MESA y DOS Y DOS) y prueba_pagina_mesa (FRENTE): con 2, el
  // número (90 px de alto, "999") llega al arco hasta unos 32° del medio; con 3 y 4, lo que manda
  // es la etiqueta más ancha (ETIQUETA_MESA_MAX, 106 px) por un lado y las rayas por el otro (con
  // 4, el hueco no puede pasar de 27°: la de fuera quedaría a menos de 5,5 px de la raya).
  static constexpr int S_FRENTE[] = {48, 28, 27};
  static constexpr int S_MESA[] = {48, 28, 26};
  return d == Disposicion::Frente ? S_FRENTE[n - MESA_JUGADORES_MIN] : S_MESA[n - MESA_JUGADORES_MIN];
}

MarcasJugadorMesa marcas_mesa(Disposicion d, int jugadores, int j, uint8_t bits) {
  MarcasJugadorMesa x;
  const int a = mesa_angulo(d, jugadores, j);
  if (a < 0) return x;
  const int giro = mesa_asiento(d, jugadores, j).giro;
  int k = 0;
  for (int m = 0; m < MARCADORES_MAX; m++) k += (bits >> m) & 1;
  if (k == 0) return x;
  // El sentido: el de izquierda a derecha tal como lo lee el jugador (su eje u, el del texto
  // girado giro); si el arco va justo de arriba abajo para él (FRENTE con 2, a los lados), de
  // arriba abajo.
  const double g = giro * s_pi / 180.0;
  const auto leer = [&](double grados, bool u) {
    const double t = grados * s_pi / 180.0;
    const double px = cos(t), py = sin(t);
    return u ? px * cos(g) + py * sin(g) : -px * sin(g) + py * cos(g);
  };
  double du = leer(a + 1, true) - leer(a - 1, true);
  if (fabs(du) < 1e-6) du = leer(a + 1, false) - leer(a - 1, false);
  const int sentido = du > 0 ? 1 : -1;
  // Los huecos, de izquierda a derecha para el jugador: dos a cada lado del de la etiqueta y la
  // cápsula (hueco grados a cada lado del ángulo medio), y los que se usan con k marcas.
  const int h = marcas_mesa_hueco(d, jugadores);
  const int sitios[4] = {-(h + MARCAS_MESA_PASO), -h, h, h + MARCAS_MESA_PASO};
  static constexpr int S_USADOS[5][4] = {{}, {2}, {1, 2}, {1, 2, 3}, {0, 1, 2, 3}};
  int i = 0;
  for (int m = 0; m < MARCADORES_MAX; m++) {
    if (!((bits >> m) & 1)) continue;
    const double t = (a + sentido * sitios[S_USADOS[k][i]]) * s_pi / 180.0;
    MarcaMesa &q = x.m[x.n++];
    q.marcador = m;
    q.x = static_cast<int>(lround(MARCAS_MESA_R * cos(t)));
    q.y = static_cast<int>(lround(MARCAS_MESA_R * sin(t)));
    q.giro = giro;
    i++;
  }
  return x;
}

void marcas_de_mesa(const Partida &p, const EstadoMarcadores &e,
                    MarcasJugadorMesa (&marcas)[JUGADORES_MAX], TonoContador (&tonos)[MARCADORES_MAX]) {
  const DefinicionJuego &def = p.definicion();
  const Disposicion d = p.config().disposicion;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    marcas[j] = j < p.jugadores() ? marcas_mesa(d, p.jugadores(), j, marcadores_de_jugador(def, e, j))
                                  : MarcasJugadorMesa{};
  }
  for (int m = 0; m < MARCADORES_MAX; m++) {
    tonos[m] = TonoContador::Vidas;
    if (m < def.n_marcadores && def.marcadores[m].tipo != TipoMarcador::Estado) {
      aspecto_tono(def.marcadores[m].tono, tonos[m]);
    }
  }
}
