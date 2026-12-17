// prueba_grafica_partida.cpp — La mini gráfica de RESULTADO (paso 60.9, ui/grafica_partida): por
// turno y por tiempo, los valores de cada jugador (con el efecto del comandante), la escala, el
// pie y cuándo no hay; y que la corona pequeña es la del menú radial.

#include <cstring>

#include "app/historial.h"
#include "recursos/radial/radial_medidas.h"
#include "ui/grafica_partida.h"

#include "comprobar.h"
#include "juego_magic.h"
#include "medida_fuente.h"

static int s_ancho(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : montserrat_texto_24, t);
}

static Evento s_ev[HISTORIAL_EVENTOS_MAX];

static Evento ev(TipoEvento t, int j, int c, int r, int d, int v, uint32_t s, int n) {
  Evento e;
  e.tipo = t;
  e.jugador = (int8_t)j;
  e.contador = (int8_t)c;
  e.rival = (int8_t)r;
  e.delta = d;
  e.valor = (int16_t)v;
  e.t_s = s;
  e.turno = (uint16_t)n;
  return e;
}

// La y de un valor con la escala de 0 a 40.
static int y40(int v) { return GRAFICA_Y_ABAJO - v * (GRAFICA_Y_ABAJO - GRAFICA_Y_ARRIBA) / 40; }

int main() {
  COMPROBAR(std::strcmp(radial_icono_nombre[GRAFICA_CORONA], "crown") == 0);
  ConfigPartida c = config_de_serie(juego_magic());
  c.turnos = true;
  const Partida p(juego_magic(), c);
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  h.empezar(historial_cabecera(p));
  // Sin cambios del principal: no hay.
  COMPROBAR(!grafica_partida(&h, p, true, 3, 300, ES, s_ancho).hay);
  COMPROBAR(!grafica_partida(nullptr, p, true, 3, 300, ES, s_ancho).hay);
  h.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, -1, -5, 35, 30, 1));
  h.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_COMANDANTE, 2, 3, 3, 90, 2));
  h.apuntar(ev(TipoEvento::Efecto, 0, MAGIC_VIDAS, -1, -3, 32, 90, 2));
  h.apuntar(ev(TipoEvento::Cambio, 3, MAGIC_VIDAS, -1, -40, 0, 100, 3));
  GraficaPartida g = grafica_partida(&h, p, true, 3, 300, ES, s_ancho);
  COMPROBAR(g.hay && g.puntos == 4 && g.series == 4);
  COMPROBAR(g.x[0] == GRAFICA_X0 && g.x[3] == GRAFICA_X1);
  COMPROBAR(g.y[0][0] == y40(40) && g.y[0][1] == y40(35) && g.y[0][2] == y40(32) && g.y[0][3] == y40(32));
  COMPROBAR(g.y[3][2] == y40(40) && g.y[3][3] == y40(0));
  COMPROBAR(g.y[1][3] == GRAFICA_Y_ARRIBA);
  COMPROBAR(g.color[2] == c.colores[2]);
  COMPROBAR(igual(g.pie, "VIDAS POR TURNO"));
  // Por el tiempo: 31 tramos de lo que ha durado.
  g = grafica_partida(&h, p, false, 0, 310, EN, s_ancho);
  COMPROBAR(g.hay && g.puntos == GRAFICA_PUNTOS && igual(g.pie, "VIDAS OVER TIME"));   // paso 63
  COMPROBAR(g.y[0][0] == y40(40) && g.y[0][3] == y40(35) && g.y[0][GRAFICA_PUNTOS - 1] == y40(32));
  // Con muchos turnos, 32 puntos repartidos; con valores por debajo de 0, la base baja.
  h.apuntar(ev(TipoEvento::Cambio, 1, MAGIC_VIDAS, -1, -60, -20, 200, 120));
  g = grafica_partida(&h, p, true, 120, 2000, ES, s_ancho);
  COMPROBAR(g.puntos == GRAFICA_PUNTOS && g.y[1][GRAFICA_PUNTOS - 1] == GRAFICA_Y_ABAJO);
  COMPROBAR(g.y[1][0] == GRAFICA_Y_ARRIBA);
  // Todo cabe en el círculo (r 168) y el pie, en su ancho, con los juegos publicados (Magic).
  for (int m = 0; m < g.puntos; m++) {
    for (int j = 0; j < g.series; j++) {
      COMPROBAR(g.x[m] * g.x[m] + g.y[j][m] * g.y[j][m] < 160 * 160);
    }
  }
  COMPROBAR(s_ancho(g.pie, 14) <= GRAFICA_PIE_MAX);
  return comprobar_resumen("prueba_grafica_partida");
}
