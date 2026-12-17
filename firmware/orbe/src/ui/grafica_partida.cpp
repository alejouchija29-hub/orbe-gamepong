// grafica_partida.cpp — La mini gráfica de RESULTADO, sin LVGL.

#include "grafica_partida.h"

#include <stdio.h>

#include "textos.h"

// Si el evento cambia el contador principal (k) de su jugador: un Cambio o un Valor del principal
// (no por rival) o el Efecto que va a él.
static bool s_del_principal(const Evento &e, int k) {
  if (e.contador != k || e.jugador < 0) return false;
  if (e.tipo == TipoEvento::Efecto) return true;
  return (e.tipo == TipoEvento::Cambio || e.tipo == TipoEvento::Valor) && e.rival < 0;
}

GraficaPartida grafica_partida(const Historial *h, const Partida &p, bool por_turno, int turnos,
                               uint32_t dur_s, Idioma i, int (*ancho)(const char *, int)) {
  GraficaPartida g;
  if (h == nullptr) return g;
  const DefinicionJuego &def = p.definicion();
  const int k = p.principal().indice;
  const int n = p.jugadores();
  bool cambia = false;
  for (int e = 0; e < h->eventos(); e++) cambia = cambia || s_del_principal(h->evento(e), k);
  if (!cambia) return g;
  // Los puntos: el inicio y el final de cada tramo (turno o tiempo).
  const int tramos_max = GRAFICA_PUNTOS - 1;
  int tramos;
  if (por_turno) {
    tramos = turnos < 1 ? 1 : (turnos > tramos_max ? tramos_max : turnos);
  } else {
    tramos = dur_s < 1 ? 1 : (dur_s > (uint32_t)tramos_max ? tramos_max : (int)dur_s);
  }
  g.puntos = tramos + 1;
  g.series = n;
  // Los valores, recorriendo el historial una vez: el punto m recoge lo que pasa hasta su
  // límite (el turno o el segundo), incluido.
  int cur[JUGADORES_MAX];
  const int inicio = config_contador_inicio(def, p.config(), k);
  int valores[JUGADORES_MAX][GRAFICA_PUNTOS];
  for (int j = 0; j < n; j++) cur[j] = inicio;
  int e = 0;
  for (int m = 0; m < g.puntos; m++) {
    if (m > 0) {
      // El límite de este punto.
      const uint32_t limite = por_turno ? (uint32_t)((long long)m * (turnos < 1 ? 1 : turnos) / tramos)
                                        : (uint32_t)((long long)m * dur_s / tramos);
      while (e < h->eventos()) {
        const Evento &ev = h->evento(e);
        const uint32_t clave = por_turno ? ev.turno : ev.t_s;
        if (clave > limite && m < g.puntos - 1) break;
        if (s_del_principal(ev, k) && ev.jugador < n) cur[ev.jugador] = ev.valor;
        e++;
      }
    } else if (por_turno) {
      // El primer punto: antes del T1 (los cambios del turno 0, si los hay, cuentan ahí).
      while (e < h->eventos() && h->evento(e).turno == 0) {
        const Evento &ev = h->evento(e);
        if (s_del_principal(ev, k) && ev.jugador < n) cur[ev.jugador] = ev.valor;
        e++;
      }
    }
    for (int j = 0; j < n; j++) valores[j][m] = cur[j];
  }
  // La escala: de min(0, el más bajo) al más alto.
  int vmin = 0, vmax = inicio;
  for (int j = 0; j < n; j++) {
    for (int m = 0; m < g.puntos; m++) {
      if (valores[j][m] < vmin) vmin = valores[j][m];
      if (valores[j][m] > vmax) vmax = valores[j][m];
    }
  }
  if (vmax <= vmin) vmax = vmin + 1;
  for (int m = 0; m < g.puntos; m++) {
    g.x[m] = GRAFICA_X0 + (GRAFICA_X1 - GRAFICA_X0) * m / tramos;
  }
  for (int j = 0; j < n; j++) {
    g.color[j] = p.config().colores[j];
    for (int m = 0; m < g.puntos; m++) {
      g.y[j][m] = GRAFICA_Y_ABAJO -
                  (valores[j][m] - vmin) * (GRAFICA_Y_ABAJO - GRAFICA_Y_ARRIBA) / (vmax - vmin);
    }
  }
  const char *etiqueta = juego_texto(def.contadores[k].etiqueta_mesa);
  snprintf(g.pie, sizeof g.pie, "%s %s", etiqueta,
           texto(por_turno ? Texto::GraficaTurno : Texto::GraficaTiempo, i));
  if (ancho != nullptr && ancho(g.pie, 14) > GRAFICA_PIE_MAX) snprintf(g.pie, sizeof g.pie, "%s", etiqueta);
  g.hay = g.puntos >= 2;
  return g;
}
