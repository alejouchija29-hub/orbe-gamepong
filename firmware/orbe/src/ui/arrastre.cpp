// arrastre.cpp — Apuntar arrastrando del atacante a la víctima (paso 58), sin LVGL.

#include "arrastre.h"

#include <math.h>

#include "aspecto_contador.h"

static bool s_sigue(uint8_t en_juego, int j) {
  return j >= 0 && j < JUGADORES_MAX && (en_juego & (1u << j)) != 0;
}

int arrastre_jugador_en(const ConfigPartida &c, int arriba, int x, int y) {
  if (c.disposicion != Disposicion::Foco) {
    return mesa_jugador_en(c.disposicion, c.jugadores, x, y);
  }
  const int t = mesa_tarjeta_en(c.jugadores, arriba, x, y);
  if (t >= 0) return t;
  if (arriba < 0 || arriba >= c.jugadores) return -1;
  return mesa_franja_en(x, y) ? arriba : -1;
}

int arrastre_candidato(const ConfigPartida &c, int arriba, int origen, uint8_t en_juego, int x,
                       int y) {
  const int j = arrastre_jugador_en(c, arriba, x, y);
  if (j < 0 || j == origen || !s_sigue(en_juego, j)) return -1;
  return j;
}

bool Arrastre::empezar(const ConfigPartida &c, uint8_t en_juego, int x0, int y0, int x, int y,
                       int arriba, int elegida) {
  activo_ = false;
  origen_ = candidato_ = -1;
  x_ = x;
  y_ = y;
  const int o = arrastre_jugador_en(c, arriba, x0, y0);
  if (o < 0 || !s_sigue(en_juego, o)) return false;
  config_ = c;
  en_juego_ = en_juego;
  arriba_ = arriba;
  elegida_ = elegida;
  origen_ = o;
  candidato_ = arrastre_candidato(c, arriba, o, en_juego, x, y);
  activo_ = true;
  return true;
}

bool Arrastre::mover(int x, int y) {
  x_ = x;
  y_ = y;
  if (!activo_) return false;
  const int nuevo = arrastre_candidato(config_, arriba_, origen_, en_juego_, x, y);
  const bool cambia = nuevo >= 0 && nuevo != candidato_;
  candidato_ = nuevo;
  return cambia;
}

int Arrastre::soltar(int x, int y) {
  x_ = x;
  y_ = y;
  if (!activo_) return -1;
  activo_ = false;
  candidato_ = arrastre_candidato(config_, arriba_, origen_, en_juego_, x, y);
  return candidato_;
}

bool PoseArrastre::operator==(const PoseArrastre &o) const {
  if (visible != o.visible) return false;
  if (!visible) return true;
  for (int i = 0; i < ARRASTRE_CURVA_PUNTOS; i++) {
    if (!(curva[i] == o.curva[i])) return false;
  }
  for (int i = 0; i < ARRASTRE_PUNTA_PUNTOS; i++) {
    if (!(punta[i] == o.punta[i])) return false;
  }
  return enganchado == o.enganchado && aro == o.aro && aro_x == o.aro_x && aro_y == o.aro_y &&
         color_origen == o.color_origen && contador == o.contador;
}

static constexpr double S_PI = 3.14159265358979323846;

static PuntoArrastre s_punto(double x, double y) {
  return {static_cast<int>(lround(x)), static_cast<int>(lround(y))};
}

PuntoArrastre arrastre_ancla(const ConfigPartida &c, int j, int arriba, int elegida) {
  if (c.disposicion == Disposicion::Lista) {
    const FilaMesa f = mesa_fila(c.jugadores, j);
    if (f.ancho == 0) return {0, 0};
    return {-f.ancho / 2 + ARRASTRE_LISTA_ANCLA_DX, f.cy};
  }
  if (c.disposicion == Disposicion::Foco) {
    // Paso 69.6: el de arriba, su número en la franja; los demás, el borde de arriba de su
    // tarjeta (paso 69.7: el de la elegida, más grande, es el suyo; no cambia durante el
    // arrastre, que no elige a nadie hasta soltar).
    if (j == arriba) return {0, MESA_FOCO_NUMERO_DY};
    const int k = mesa_tarjeta_hueco(c.jugadores, arriba, j);
    if (k < 0) return {0, 0};
    const TarjetaMesa t = mesa_tarjeta(c.jugadores, k, j == elegida);
    return {t.cx, t.cy - t.alto / 2};
  }
  const int a = mesa_angulo(c.disposicion, c.jugadores, j);
  if (a < 0) return {0, 0};
  const double r = a * S_PI / 180.0;
  return s_punto(ARRASTRE_ANCLA_R * cos(r), ARRASTRE_ANCLA_R * sin(r));
}

PuntoArrastre arrastre_control(const ConfigPartida &c, PuntoArrastre a, PuntoArrastre e) {
  if (c.disposicion != Disposicion::Lista) return {0, 0};
  double x = (a.x < e.x ? a.x : e.x) - ARRASTRE_LISTA_COMBA;
  double y = (a.y + e.y) / 2.0;
  const double r = hypot(x, y);
  if (r > ARRASTRE_EXTREMO_MAX) {
    x *= ARRASTRE_EXTREMO_MAX / r;
    y *= ARRASTRE_EXTREMO_MAX / r;
  }
  return s_punto(x, y);
}

PoseArrastre pose_arrastre(const ConfigPartida &c, const Arrastre &a, int contador) {
  PoseArrastre p;
  if (!a.activo() || a.origen() < 0) return p;
  p.visible = true;
  p.contador = contador;
  p.color_origen = c.colores[a.origen() < JUGADORES_MAX ? a.origen() : 0];
  const PuntoArrastre ancla = arrastre_ancla(c, a.origen(), a.arriba(), a.elegida());
  // El extremo: el ancla del candidato o el dedo, recortado.
  double ex = a.x(), ey = a.y();
  if (a.candidato() >= 0) {
    const PuntoArrastre e = arrastre_ancla(c, a.candidato(), a.arriba(), a.elegida());
    ex = e.x;
    ey = e.y;
    p.enganchado = true;
  } else {
    // Paso 68.a: en LISTA y FOCO, más adentro (ARRASTRE_EXTREMO_LIBRE).
    const bool mesa = c.disposicion != Disposicion::Lista && c.disposicion != Disposicion::Foco;
    const double tope = mesa ? ARRASTRE_EXTREMO_MAX : ARRASTRE_EXTREMO_LIBRE;
    const double r = sqrt(ex * ex + ey * ey);
    if (r > tope) {
      ex *= tope / r;
      ey *= tope / r;
    }
    p.aro = true;
    p.aro_x = a.x();
    p.aro_y = a.y();
  }
  // La curva: B(t) = (1 − t)²·ancla + 2t(1 − t)·control + t²·extremo (el control, el centro
  // salvo en LISTA: arrastre_control).
  const PuntoArrastre ctl = arrastre_control(c, ancla, s_punto(ex, ey));
  double px = 0, py = 0;   // el penúltimo punto, sin redondear (la dirección de la punta)
  const int n = ARRASTRE_CURVA_PUNTOS - 1;
  for (int k = 0; k <= n; k++) {
    const double t = static_cast<double>(k) / n, u = 1.0 - t;
    const double x = u * u * ancla.x + 2 * t * u * ctl.x + t * t * ex;
    const double y = u * u * ancla.y + 2 * t * u * ctl.y + t * t * ey;
    p.curva[k] = s_punto(x, y);
    if (k == n - 1) {
      px = x;
      py = y;
    }
  }
  // La punta, en la dirección del último tramo (o, si es nulo, hacia fuera del ancla; y si el
  // ancla es el centro, hacia abajo).
  double ux = ex - px, uy = ey - py;
  double l = sqrt(ux * ux + uy * uy);
  if (l < 1e-9) {
    ux = -ancla.x;
    uy = -ancla.y;
    l = sqrt(ux * ux + uy * uy);
  }
  if (l < 1e-9) {
    ux = 0;
    uy = 1;
    l = 1;
  }
  ux /= l;
  uy /= l;
  const double nx = -uy, ny = ux;
  // El triángulo encogido medio trazo (el trazo lo devuelve a sus medidas): el vértice y la
  // base, y el abanico de radios entre ellos.
  const double m = ARRASTRE_PUNTA_TRAZO / 2.0;
  const double vx = ex + (ARRASTRE_PUNTA_DELANTE - m) * ux;
  const double vy = ey + (ARRASTRE_PUNTA_DELANTE - m) * uy;
  const double bx = ex - (ARRASTRE_PUNTA_ATRAS - m) * ux;
  const double by = ey - (ARRASTRE_PUNTA_ATRAS - m) * uy;
  const double medio = ARRASTRE_PUNTA_MEDIO_ANCHO - m;
  int i = 0;
  for (int k = 0; k < ARRASTRE_PUNTA_RADIOS; k++) {
    if (k % 2 == 0) p.punta[i++] = s_punto(vx, vy);
    const double s = -medio + 2.0 * medio * k / (ARRASTRE_PUNTA_RADIOS - 1);
    p.punta[i++] = s_punto(bx + s * nx, by + s * ny);
  }
  return p;
}

ColoresArrastre colores_arrastre(const PoseArrastre &p, const DefinicionJuego &def,
                                 const Tema &t) {
  ColoresArrastre k{};
  k.halo = t.mesa_separador;
  k.halo_opa = ARRASTRE_HALO_OPA;
  k.desde = tema_color(t, p.color_origen).acento;
  // El tono de la fila (sin Letal ni Meta: es el contador, no un valor), como el centro.
  TonoContador tono = TonoContador::Vidas;
  if (p.contador >= 0 && p.contador < def.n_contadores) {
    aspecto_tono(def.contadores[p.contador].tono, tono);
  }
  const ColorTono c = tema_tono(t, tono);
  const uint8_t opa = p.enganchado ? c.opa : static_cast<uint8_t>(c.opa * t.opa_secundario / 255);
  k.hasta = tema_mezcla(c.color, t.mesa_separador, opa);
  k.aro = c.color;
  k.aro_opa = static_cast<uint8_t>(c.opa * ARRASTRE_ARO_OPA / 255);
  return k;
}
