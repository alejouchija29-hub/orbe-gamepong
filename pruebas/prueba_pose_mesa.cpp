// prueba_pose_mesa.cpp — Pruebas de ui/pose_mesa en el PC, sin framework: que los textos
// girados de MESA (el número, "Jn" y la etiqueta) caben en su sector con todas las vidas
// posibles, sin pisar las rayas, el borde del cristal ni el centro de la mesa (paso 55; hasta
// el 54, la batería), ni pisarse entre sí. Se compila y ejecuta con pruebas/ejecutar.sh.
//
// Lo que se mide es la tinta: la caja de la tinta de cada glifo (de donde empieza a
// donde acaba la suya, con el alto entero de la banda de los dígitos), de "Jn" y de la
// etiqueta (su referencia: la tinta con lados pares), girada con el giro del jugador (sus
// 4 esquinas, en float) y puesta donde la pone la pose (la referencia es el centro de la
// imagen menos su dx, dy). Las imágenes llevan algo de antialias alrededor, pero con
// valores bajos (casi invisibles).
// Todo en los dos idiomas (paso 34): "Jn" es otra imagen ("Pn" en inglés), con su tinta
// y su caja; el número es el mismo.
// Las etiquetas (paso 50) son las que genera la placa (ui/etiquetas_mesa), generadas aquí
// con el mismo código y las mismas fuentes: las de Magic y las peores que admite un juego
// (12 caracteres, los más anchos y los que más suben y bajan). Si caben esas, cabe
// cualquier table_label válida.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "app/partida.h"
#include "recursos/mesa/mesa_medidas.h"
#include "ui/etiquetas_mesa.h"
#include "ui/formato_contador.h"
#include "ui/mesa.h"
#include "ui/pagina_mesa.h"
#include "ui/pose_mesa.h"
#include "ui/marcas_mesa.h"
#include "recursos/marcas/marcas_iconos.h"
#include "ui/textos.h"

#include "juego_magic.h"
#include "medida_fuente.h"
#include "comprobar.h"

static constexpr double PI = 3.14159265358979;

// Lo que se deja libre: a las rayas, desde su eje (media raya de 3 px, 1,5, y 4 px de
// aire); entre dos textos; y el radio hasta el que llega la tinta (el anillo empieza en
// 166, ver MESA_TRAMO_ANCHO).
static constexpr double MARGEN_RAYA = 1.5 + 4.0;
static constexpr double MARGEN_ENTRE = 4.0;
// Paso 70.7: entre la tinta de una marca y la de un texto (contada como un círculo alrededor de la
// marca, que cubre su punta más lejana: casi siempre queda más), 3 px. Con 4 jugadores, la etiqueta
// más ancha del editor (106 px) y las rayas dejan justo eso.
static constexpr double MARGEN_MARCA = 3.0;
static constexpr double RADIO_MAX = 164.0;
// El centro de la mesa (paso 55): nada a menos de MESA_CENTRO_LIBRE px de él.
static constexpr double CENTRO_LIBRE = MESA_CENTRO_LIBRE;

static_assert(POSE_MESA_HUECO == MESA_TEXTOS_HUECO, "el hueco de MESA, el de FRENTE");
static_assert(POSE_MESA_RADIO_MAX == RADIO_MAX, "el radio de la etiqueta, el de la prueba");

struct P {
  double x, y;
};
struct Caja {
  P p[4];
};

// La caja (u0..u1, v0..v1) del marco del texto, girada giro grados y con su origen en
// (ox, oy) de la pantalla.
static Caja s_caja(double ox, double oy, int giro, double u0, double u1, double v0,
                   double v1) {
  const double c = std::cos(giro * PI / 180), s = std::sin(giro * PI / 180);
  const double us[4] = {u0, u1, u1, u0};
  const double vs[4] = {v0, v0, v1, v1};
  Caja k;
  for (int i = 0; i < 4; i++) k.p[i] = {ox + us[i] * c - vs[i] * s, oy + us[i] * s + vs[i] * c};
  return k;
}

static double s_cruz(P o, P a, P b) {
  return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

// Distancia del punto p al segmento ab.
static double s_punto_segmento(P p, P a, P b) {
  const double dx = b.x - a.x, dy = b.y - a.y;
  const double l = dx * dx + dy * dy;
  double t = l == 0 ? 0 : ((p.x - a.x) * dx + (p.y - a.y) * dy) / l;
  t = t < 0 ? 0 : (t > 1 ? 1 : t);
  return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

// Distancia entre los segmentos pq y ab; -1 si se cruzan.
static double s_segmentos(P p, P q, P a, P b) {
  const double d1 = s_cruz(a, b, p), d2 = s_cruz(a, b, q);
  const double d3 = s_cruz(p, q, a), d4 = s_cruz(p, q, b);
  if (d1 * d2 < 0 && d3 * d4 < 0) return -1;
  double d = s_punto_segmento(p, a, b);
  d = std::fmin(d, s_punto_segmento(q, a, b));
  d = std::fmin(d, s_punto_segmento(a, p, q));
  return std::fmin(d, s_punto_segmento(b, p, q));
}

// Si p está dentro de la caja (convexa).
static bool s_dentro(P p, const Caja &k) {
  int signo = 0;
  for (int i = 0; i < 4; i++) {
    const double c = s_cruz(k.p[i], k.p[(i + 1) % 4], p);
    const int sg = c > 0 ? 1 : (c < 0 ? -1 : 0);
    if (sg == 0) continue;
    if (signo == 0) signo = sg;
    else if (sg != signo) return false;
  }
  return true;
}

// Distancia entre dos cajas; -1 si se pisan.
static double s_distancia(const Caja &a, const Caja &b) {
  for (int i = 0; i < 4; i++) {
    if (s_dentro(a.p[i], b) || s_dentro(b.p[i], a)) return -1;
  }
  double d = 1e9;
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < 4; k++) {
      const double e = s_segmentos(a.p[i], a.p[(i + 1) % 4], b.p[k], b.p[(k + 1) % 4]);
      if (e < 0) return -1;
      d = std::fmin(d, e);
    }
  }
  return d;
}

// Distancia de una caja a la raya que sale del centro con el ángulo a (hasta el borde).
static double s_a_raya(const Caja &k, int a) {
  const P o{0, 0};
  const P fin{180 * std::cos(a * PI / 180), 180 * std::sin(a * PI / 180)};
  if (s_dentro(o, k)) return -1;
  double d = 1e9;
  for (int i = 0; i < 4; i++) {
    const double e = s_segmentos(k.p[i], k.p[(i + 1) % 4], o, fin);
    if (e < 0) return -1;
    d = std::fmin(d, e);
  }
  return d;
}

// Distancia del centro de la pantalla a una caja (0 si lo contiene).
static double s_al_centro(const Caja &k) {
  const P o{0, 0};
  if (s_dentro(o, k)) return 0;
  double d = 1e9;
  for (int i = 0; i < 4; i++) d = std::fmin(d, s_punto_segmento(o, k.p[i], k.p[(i + 1) % 4]));
  return d;
}

// Los márgenes más justos que se han visto, por número de jugadores.
struct Margenes {
  double raya = 1e9, borde = 1e9, centro = 1e9, entre = 1e9;
};
static Margenes s_margenes[IDIOMAS][JUGADORES_MAX + 1];
// Los de la etiqueta (paso 50), aparte: con las peores, por número de jugadores.
static Margenes s_margenes_etiqueta[JUGADORES_MAX + 1];
// Las veces que la pose oculta la etiqueta (una que no cabe en el cristal, paso 55), por
// jugadores; y la más ancha que se ve en todos los asientos y la más estrecha que no.
static long s_ocultas[JUGADORES_MAX + 1];
// DOS Y DOS con 4 (paso 51), aparte: sin etiqueta por idioma, con las peores, y las veces que
// oculta una por ancha (decisión D9) o por alta.
static Margenes s_margenes_dos[IDIOMAS];
static Margenes s_margenes_etiqueta_dos;
static long s_anchas_dos, s_ocultas_dos;

// Paso 70.7: las marcas del jugador (las 4 a la vez), con lo justo que quedan de las rayas, del
// borde del cristal y de los textos de su sector; por disposición (FRENTE no: prueba_pagina_mesa).
static Margenes s_margenes_marcas[JUGADORES_MAX + 1];
// La distancia del punto p a la caja k (0 si está dentro).
static double s_punto_caja(P p, const Caja &k) {
  if (s_dentro(p, k)) return 0;
  double d = 1e9;
  for (int i = 0; i < 4; i++) d = std::fmin(d, s_punto_segmento(p, k.p[i], k.p[(i + 1) % 4]));
  return d;
}

// Hasta dónde llega la tinta de una marca desde su centro (la del icono que más llega, gire como
// gire).
static constexpr double S_MARCA_R = MARCAS_GRANDE_TINTA_LEJOS_D / 10.0;
static int s_glifo(char c) { return c == '-' ? 0 : 1 + (c - '0'); }

// La caja de una pieza (u0..u1 y v0..v1 respecto a su referencia, en px) donde la pone la
// pose, con la caja de su imagen (para sacar la referencia: su centro menos dx, dy).
static Caja s_caja_pieza(const PiezaMesa &p, const int16_t *caja, int giro, double u0,
                         double u1, double v0, double v1) {
  return s_caja(p.x - caja[2], p.y - caja[3], giro, u0, u1, v0, v1);
}

// Si una etiqueta no cabe a lo ancho en el cuadrante de DOS Y DOS con 4 del asiento a.
static bool s_ancha_dos(const AsientoMesa &a, const EtiquetaMesa *e) {
  const int cx = a.cx < 0 ? -a.cx : a.cx;
  return e != nullptr && e->tinta[0] > 2 * (cx - POSE_MESA_RAYA_MARGEN) * 16;
}

// Si la etiqueta e del jugador j cabe en el cristal (paso 55): las cuatro esquinas de su
// referencia, girada y en su sitio (como la pone ui/pose_mesa: a ⌈(H + Eh) / 2⌉ + hueco px
// del número, hacia fuera), a RADIO_MAX o menos del centro. Lo mismo que decide la pose, contado
// aquí aparte.
static bool s_cabe_radio(Disposicion disp, int n, int j, const EtiquetaMesa *e) {
  const int altos[] = {MESA_GLIFOS_ALTO_2, MESA_GLIFOS_ALTO_3, MESA_GLIFOS_ALTO_4};
  const AsientoMesa a = mesa_asiento(mesa_cuadrada(disp, n) ? disp : Disposicion::Alrededor, n, j);
  const int v = (altos[n - MESA_JUGADORES_MIN] + e->tinta[1] + 31) / 32 + POSE_MESA_HUECO;
  const double ew = e->tinta[0] / 32.0, eh = e->tinta[1] / 32.0;
  const Caja k = s_caja(a.cx, a.cy, a.giro, -ew, ew, v - eh, v + eh);
  for (const P &q : k.p) {
    if (std::hypot(q.x, q.y) > RADIO_MAX) return false;
  }
  return true;
}

// Comprueba la mesa de la disposición disp (MESA o DOS Y DOS) con n jugadores, el jugador j, con
// el número texto, en el idioma y con la etiqueta e (nullptr: sin ella). Devuelve si cabe todo.
static bool s_comprobar(Disposicion disp, int n, int j, const char *texto, Idioma idioma,
                        const EtiquetaMesa *e = nullptr) {
  const int v = n - MESA_JUGADORES_MIN;
  const int idi = static_cast<int>(idioma);
  const bool dos = mesa_cuadrada(disp, n);
  const AsientoMesa a = mesa_asiento(disp, n, j);
  const int giro = a.giro;
  const PoseSectorMesa con = pose_mesa_en(disp, n, j, texto, idioma, e);
  COMPROBAR(con.vista == v && con.rotulo_dos == dos);
  COMPROBAR(mesa_glifos_giro[v][con.juego] == giro);   // los glifos, de su giro
  const int16_t *caja_rotulo =
      dos ? mesa_rotulos_caja_dos[idi][j] : mesa_rotulos_caja[idi][v][j];
  const int cifras = static_cast<int>(std::strlen(texto));
  const int altos[] = {MESA_GLIFOS_ALTO_2, MESA_GLIFOS_ALTO_3, MESA_GLIFOS_ALTO_4};
  const double h = altos[v] / 16.0;

  // Las cajas de tinta: los glifos y "Jn".
  Caja glifos[POSE_MESA_CIFRAS];
  for (int i = 0; i < POSE_MESA_CIFRAS; i++) {
    COMPROBAR(con.numero[i].visible == (i < cifras));
    if (i >= cifras) continue;
    const int g = s_glifo(texto[i]);
    COMPROBAR(con.numero[i].imagen == g);
    const double medio = mesa_glifos_avance[v][g] / 32.0;
    glifos[i] = s_caja_pieza(con.numero[i], mesa_glifos_caja[v][con.juego][g], giro,
                             mesa_glifos_tinta[v][g][0] / 16.0 - medio,
                             mesa_glifos_tinta[v][g][1] / 16.0 - medio, -h / 2, h / 2);
  }
  COMPROBAR(con.rotulo.visible && con.rotulo.imagen == j);
  const double jw = mesa_rotulos_tinta[idi][j][0] / 32.0;
  const double jh = mesa_rotulos_tinta[idi][j][1] / 32.0;
  const Caja rotulo =
      s_caja_pieza(con.rotulo, caja_rotulo, giro, -jw, jw, -jh, jh);

  // La etiqueta: su referencia, alrededor de donde la pone la pose.
  Caja etiqueta{};
  // Se ve siempre, salvo la que no cabe en el cristal (paso 55, s_cabe_radio; hasta el 54, la
  // muy alta en J1, sobre la batería): entonces se cuenta aparte (s_ocultas) y lo demás tiene
  // que caber igual. En DOS Y DOS con 4, además, la que no cabe a lo ancho en su cuadrante
  // (paso 51, D9).
  const bool fuera = e != nullptr && !s_cabe_radio(disp, n, j, e);
  const bool ancha = dos && s_ancha_dos(a, e);
  COMPROBAR(con.etiqueta.visible == (e != nullptr && !fuera && !ancha));
  if (e != nullptr && !con.etiqueta.visible) {
    if (!dos) s_ocultas[n]++;
    else if (ancha) s_anchas_dos++;
    else s_ocultas_dos++;
  }
  if (e != nullptr && con.etiqueta.visible) {
    const int k = con.etiqueta.imagen;
    COMPROBAR(k >= 0 && k < ETIQUETAS_MESA_GIROS && mesa_capsula_giro[k] == giro);
    const double ew = e->tinta[0] / 32.0, eh = e->tinta[1] / 32.0;
    etiqueta = s_caja_pieza(con.etiqueta, e->giros[k].caja, giro, -ew, ew, -eh, eh);
  }

  Margenes &m = dos ? (e != nullptr ? s_margenes_etiqueta_dos : s_margenes_dos[idi])
                    : (e != nullptr ? s_margenes_etiqueta[n] : s_margenes[idi][n]);
  Caja todas[POSE_MESA_CIFRAS + 2];
  int cuantas = 0;
  for (int i = 0; i < cifras; i++) todas[cuantas++] = glifos[i];
  todas[cuantas++] = rotulo;
  if (e != nullptr && con.etiqueta.visible) todas[cuantas++] = etiqueta;
  bool bien = true;
  for (int k = 0; k < cuantas; k++) {
    // Las rayas de su sector (las de los demás quedan más lejos).
    for (int raya : {a.a1, a.a2}) {
      const double d = s_a_raya(todas[k], raya % 360);
      m.raya = std::fmin(m.raya, d);
      bien = bien && d >= MARGEN_RAYA;
    }
    for (const P &p : todas[k].p) {
      const double r = std::hypot(p.x, p.y);
      m.borde = std::fmin(m.borde, RADIO_MAX - r);
      bien = bien && r <= RADIO_MAX;
    }
    const double d = s_al_centro(todas[k]);
    m.centro = std::fmin(m.centro, d);
    bien = bien && d >= CENTRO_LIBRE;
  }
  // Entre sí: cada glifo con "Jn" y con la etiqueta, y "Jn" con la etiqueta.
  for (int k = 0; k < cifras; k++) {
    const double d = s_distancia(glifos[k], rotulo);
    m.entre = std::fmin(m.entre, d);
    bien = bien && d >= MARGEN_ENTRE;
    if (e != nullptr && con.etiqueta.visible) {
      const double de = s_distancia(glifos[k], etiqueta);
      m.entre = std::fmin(m.entre, de);
      bien = bien && de >= MARGEN_ENTRE;
    }
  }
  if (e != nullptr && con.etiqueta.visible) {
    const double d = s_distancia(rotulo, etiqueta);
    m.entre = std::fmin(m.entre, d);
    bien = bien && d >= MARGEN_ENTRE;
  }
  // Paso 70.7: las marcas, lejos de las rayas, dentro del arco del elegido y sin pisar los textos.
  // Cada una, su tinta: un círculo de S_MARCA_R alrededor de su centro (gire como gire).
  const MarcasJugadorMesa mj = marcas_mesa(disp, n, j, 0b1111);
  COMPROBAR(mj.n == 4);
  Margenes &mm = s_margenes_marcas[n];
  bool bien_m = true;
  for (int k = 0; k < mj.n; k++) {
    const P c{static_cast<double>(mj.m[k].x), static_cast<double>(mj.m[k].y)};
    for (int raya : {a.a1, a.a2}) {
      const P fin{180 * std::cos(raya * PI / 180), 180 * std::sin(raya * PI / 180)};
      const double d = s_punto_segmento(c, P{0, 0}, fin) - S_MARCA_R;
      mm.raya = std::fmin(mm.raya, d);
      bien_m = bien_m && d >= MARGEN_RAYA;
    }
    const double r = std::hypot(c.x, c.y) + S_MARCA_R;
    mm.borde = std::fmin(mm.borde, 167 - r);
    bien_m = bien_m && r <= 167;
    for (int t = 0; t < cuantas; t++) {
      // Una etiqueta más ancha que el tope del editor (ETIQUETA_MESA_MAX, 106 px: solo las de
      // pruebas/juegos/etiquetas_largas.json) no cuenta: ningún juego que se pueda escribir la lleva.
      const bool es_etiqueta = e != nullptr && con.etiqueta.visible && t == cuantas - 1;
      if (es_etiqueta && e->tinta[0] / 16.0 > 106) continue;
      const double d = s_punto_caja(c, todas[t]) - S_MARCA_R;
      mm.entre = std::fmin(mm.entre, d);
      bien_m = bien_m && d >= MARGEN_MARCA;
    }
  }
  // Entre ellas, 2 px de aire.
  for (int k = 0; k + 1 < mj.n; k++) {
    const double d = std::hypot(mj.m[k].x - mj.m[k + 1].x, mj.m[k].y - mj.m[k + 1].y);
    bien_m = bien_m && d - 2 * S_MARCA_R >= 2;
  }
  bien = bien && bien_m;
  COMPROBAR(bien);
  if (!bien) {
    std::printf("  no cabe \"%s\" con %d jugadores (J%d, idioma %d, disposición %d)\n", texto, n,
                j + 1, idi, static_cast<int>(disp));
  }

  // El centro de la tinta del número, en el asiento: entre el borde de fuera del primer
  // glifo (su lado de u0) y el del último (u1).
  const P izq{(glifos[0].p[0].x + glifos[0].p[3].x) / 2, (glifos[0].p[0].y + glifos[0].p[3].y) / 2};
  const Caja &ult = glifos[cifras - 1];
  const P der{(ult.p[1].x + ult.p[2].x) / 2, (ult.p[1].y + ult.p[2].y) / 2};
  COMPROBAR(std::hypot((izq.x + der.x) / 2 - a.cx, (izq.y + der.y) / 2 - a.cy) <= 1.0);

  // El paso entre dos glifos: de pluma a pluma, el avance del primero más el kerning del
  // par, a lo largo del texto (y nada de lado). Cada referencia se redondea a px por su
  // cuenta (hasta media en x y media en y), así que en pantalla, en x y en y, el paso
  // puede apartarse hasta 1 px del exacto.
  const double c = std::cos(giro * PI / 180), s = std::sin(giro * PI / 180);
  for (int i = 0; i + 1 < cifras; i++) {
    const int g0 = s_glifo(texto[i]), g1 = s_glifo(texto[i + 1]);
    const int16_t *k0 = mesa_glifos_caja[v][con.juego][g0];
    const int16_t *k1 = mesa_glifos_caja[v][con.juego][g1];
    const double dx = (con.numero[i + 1].x - k1[2]) - (con.numero[i].x - k0[2]);
    const double dy = (con.numero[i + 1].y - k1[3]) - (con.numero[i].y - k0[3]);
    // De referencia a referencia: de pluma a pluma, más la mitad del avance del segundo
    // menos la del primero.
    const double u = (mesa_glifos_avance[v][g0] + mesa_glifos_kern[v][g0][g1]) / 16.0 +
                     (mesa_glifos_avance[v][g1] - mesa_glifos_avance[v][g0]) / 32.0;
    COMPROBAR(std::fabs(dx - u * c) <= 1.0 + 1e-9);
    COMPROBAR(std::fabs(dy - u * s) <= 1.0 + 1e-9);
  }

  // Los recortes, dentro de la pantalla (360×360).
  auto en_pantalla = [](const PiezaMesa &p, const int16_t *caja) {
    return std::abs(p.x) + caja[0] / 2 <= MESA_MEDIO_LADO &&
           std::abs(p.y) + caja[1] / 2 <= MESA_MEDIO_LADO && caja[0] > 0 && caja[1] > 0;
  };
  for (int i = 0; i < cifras; i++) {
    COMPROBAR(en_pantalla(con.numero[i], mesa_glifos_caja[v][con.juego][s_glifo(texto[i])]));
  }
  COMPROBAR(en_pantalla(con.rotulo, caja_rotulo));
  if (e != nullptr && con.etiqueta.visible) COMPROBAR(en_pantalla(con.etiqueta, e->giros[con.etiqueta.imagen].caja));

  // El número no depende del idioma ni de la etiqueta: el mismo que en español y sin ella.
  const PoseSectorMesa es = pose_mesa_en(disp, n, j, texto, Idioma::Es);
  for (int i = 0; i < POSE_MESA_CIFRAS; i++) {
    COMPROBAR(es.numero[i].visible == con.numero[i].visible && es.numero[i].x == con.numero[i].x &&
              es.numero[i].y == con.numero[i].y && es.numero[i].imagen == con.numero[i].imagen);
  }
  COMPROBAR(!es.etiqueta.visible);
  return bien;
}

// El avance y el kerning de las tablas de la cápsula: el ancho de su texto, en px.
static double s_ancho_capsula(const char *texto) {
  int glifos[POSE_CAPSULA_GLIFOS], n = 0;
  const char *c = texto;
  if (*c == '+') {
    glifos[n++] = 0;
    c++;
  } else {
    glifos[n++] = 1;
    c += std::strlen(FORMATO_MENOS);
  }
  for (; *c != '\0'; c++) glifos[n++] = 2 + (*c - '0');
  int ancho = 0;
  for (int i = 0; i < n; i++) {
    ancho += mesa_capsula_avance[glifos[i]];
    if (i + 1 < n) ancho += mesa_capsula_kern[glifos[i]][glifos[i + 1]];
  }
  return ancho / 16.0;
}

// Cada texto de la cápsula: ±1..±999.
template <typename F>
static void s_para_cada_cambio(F f) {
  for (int v = 1; v <= FORMATO_CAMBIO_MAX; v++) {
    for (const char *signo : {"+", FORMATO_MENOS}) {
      char texto[24];   // de sobra para el compilador: caben en FORMATO_CAMBIO_TAM
      std::snprintf(texto, sizeof texto, "%s%d", signo, v);
      COMPROBAR(std::strlen(texto) < FORMATO_CAMBIO_TAM);
      f(texto);
    }
  }
}

// La cápsula del cambio acumulado de MESA (paso 40): sus tablas, las de la fuente; sus imágenes,
// para todos los giros; y lo que no es un cambio no se ve. Dónde va (en el sector de su
// jugador desde el paso 54), en prueba_capsula_en_sector().
static void prueba_capsula() {
  COMPROBAR(POSE_CAPSULA_TRAZO % 2 == 0);
  // Las tablas dicen lo mismo que la fuente de las demás vistas (Pillow frente a
  // lv_font_conv, misma Montserrat Medium). LVGL redondea el avance de cada glifo a px, así
  // que la suma puede apartarse hasta media por cada uno de los 4 glifos.
  double desvio = 0;
  s_para_cada_cambio([&desvio](const char *texto) {
    const double d = std::fabs(s_ancho_capsula(texto) - fuente_ancho(montserrat_texto_24, texto));
    desvio = std::fmax(desvio, d);
    COMPROBAR(d <= 0.5 * POSE_CAPSULA_GLIFOS);
  });
  std::printf("prueba_pose_mesa: la capsula, tablas frente a la fuente: hasta %.2f px\n", desvio);
  // Todo giro de un jugador tiene sus imágenes.
  for (int v = 0; v < MESA_GLIFOS_VISTAS; v++) {
    for (int j = 0; j < v + MESA_JUGADORES_MIN; j++) {
      bool hay = false;
      for (int k = 0; k < MESA_GLIFOS_GIROS; k++) {
        hay = hay || mesa_capsula_giro[k] == mesa_glifos_giro[v][j];
      }
      COMPROBAR(hay);
    }
  }

  // Lo que no es un cambio no se ve.
  const Disposicion MESA = Disposicion::Alrededor;
  for (const char *malo : {"", "3", "-3", "+", FORMATO_MENOS, "+1000", "+1a", "\xE2\x88", "+ 1"}) {
    const PoseCapsulaMesa p = pose_capsula_en(MESA, 3, 0, malo);
    COMPROBAR(!p.visible && !p.glifos[0].visible && p.hx == 0 && p.hy == 0);
  }
  COMPROBAR(!pose_capsula_en(MESA, 3, 0, nullptr).visible);
  COMPROBAR(!pose_capsula_en(MESA, 3, 3, "+1").visible && !pose_capsula_en(MESA, 4, -1, "+1").visible);
  // Los jugadores se normalizan.
  const PoseCapsulaMesa a = pose_capsula_en(MESA, 9, 3, "+12"), b = pose_capsula_en(MESA, 4, 3, "+12");
  COMPROBAR(a.visible && a.hx == b.hx && a.hy == b.hy && a.glifos[1].x == b.glifos[1].x);
  // El giro de cada uno: J2 con 2, del revés; con 4, de lado.
  const PoseCapsulaMesa r = pose_capsula_en(MESA, 2, 1, "+12");
  COMPROBAR(r.hx < 0 && r.hy == 0 && r.glifos[0].x > r.glifos[2].x);
  const PoseCapsulaMesa l = pose_capsula_en(MESA, 4, 1, "+12");
  COMPROBAR(l.hx == 0 && l.hy > 0 && l.glifos[0].y < l.glifos[2].y);
  const PoseCapsulaMesa o = pose_capsula_en(MESA, 3, 1, "+12");
  COMPROBAR(o.hx < 0 && o.hy > 0);   // J2 con 3, a 120°
  // Cualquier otra disposición, como MESA.
  const PoseCapsulaMesa f = pose_capsula_en(Disposicion::Frente, 4, 2, "+12");
  const PoseCapsulaMesa m = pose_capsula_en(MESA, 4, 2, "+12");
  COMPROBAR(f.visible && f.cx == m.cx && f.cy == m.cy && f.hx == m.hx && f.giro == m.giro);
}


// Las etiquetas de def generadas como en la placa (búferes estáticos: viven lo que la prueba).
static void s_etiquetas(const DefinicionJuego &def, EtiquetasMesa &e, std::vector<uint8_t> &bufer) {
  FuenteA8Pc f(montserrat_texto_14);
  std::vector<uint8_t> trabajo(etiquetas_mesa_trabajo(def, f));
  bufer.resize(etiquetas_mesa_bytes(def, f, trabajo.data(), trabajo.size()));
  COMPROBAR(etiquetas_mesa_generar(def, f, trabajo.data(), trabajo.size(), bufer.data(),
                                   bufer.size(), e));
}

// Las etiquetas (paso 50): las de Magic y las peores, en todos los asientos, con todas las
// vidas y en los dos idiomas (cada idioma, su texto: desde el paso 63 un juego está en un
// idioma, así que son dos definiciones, la de cada idioma con el "Jn" de ese idioma). Si no cabe alguna, dice hasta cuántas
// 'W' caben con cada número de jugadores (el tope que tendría que avisar el editor).
static void prueba_etiquetas() {
  // Las peores: lo más ancho (12 'W': W es la letra que más avanza, y ningún kerning con
  // ella suma) y lo que más sube y más baja de 0x20..0x5F ('$' sube hasta arriba de la
  // línea, y '@' y 'Q' bajan más que nada), también a lo ancho.
  const lv_font_t &f14 = montserrat_texto_14;
  int ancho_max = 0, arriba = 1000, abajo = -1000;
  for (int c = 0x21; c <= 0x5F; c++) {
    const char t[2] = {static_cast<char>(c), '\0'};
    char doce[13];
    std::memset(doce, c, 12);
    doce[12] = '\0';
    if (fuente_ancho(f14, doce) > ancho_max) ancho_max = fuente_ancho(f14, doce);
    const TintaFuente k = fuente_tinta(f14, t);
    if (k.hay && k.arriba < arriba) arriba = k.arriba;
    if (k.hay && k.abajo > abajo) abajo = k.abajo;
  }
  COMPROBAR(ancho_max == fuente_ancho(f14, "WWWWWWWWWWWW") && ancho_max == 192);
  const char *peores[][IDIOMAS] = {
    {"WWWWWWWWWWWW", "MMMMMMMMMMMM"},
    {"W$W@W$W@W$W@", "Q,_[$@Q,_[$@"},
    {"W[WQW_W,W[WQ", "[[[[[[[[[[[["},
  };
  for (const auto &par : peores) {
    for (const char *t : par) COMPROBAR(fuente_ancho(f14, t) > 0);
  }
  // Alguna llega arriba del todo y abajo del todo.
  const TintaFuente alta = fuente_tinta(f14, peores[1][0]);
  COMPROBAR(alta.arriba == arriba && alta.abajo == abajo);
  // Las de Magic: las del Magic en español con "Jn" y las del inglés con "Pn".
  static EtiquetasMesa magic[IDIOMAS], malas[IDIOMAS];
  static std::vector<uint8_t> b1[IDIOMAS], b2[IDIOMAS];
  s_etiquetas(juego_magic(), magic[0], b1[0]);
  s_etiquetas(juego_magic_en(), magic[1], b1[1]);
  for (int i = 0; i < IDIOMAS; i++) {
    DefinicionJuego def = juego_magic();
    for (int c = 0; c < 3; c++) def.contadores[c].etiqueta_mesa.t = peores[c][i];
    s_etiquetas(def, malas[i], b2[i]);
  }
  bool caben = true;
  for (const EtiquetasMesa *e : {magic, malas}) {
    for (int c = 0; c < juego_magic().n_contadores; c++) {
      for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
        const EtiquetaMesa *et = etiquetas_mesa_de(e[static_cast<int>(idioma)], c);
        COMPROBAR(et != nullptr);
        for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
          for (int j = 0; j < n; j++) {
            for (int valor = VIDAS_MIN; valor <= VIDAS_MAX; valor++) {
              char numero[12];
              std::snprintf(numero, sizeof numero, "%d", valor);
              caben = s_comprobar(Disposicion::Alrededor, n, j, numero, idioma, et) && caben;
            }
          }
        }
      }
    }
  }
  // Las de Magic se ven siempre; las ocultas, solo de las peores (las que no caben en el
  // cristal).
  long ocultas = 0;
  for (long o : s_ocultas) ocultas += o;
  std::printf("prueba_pose_mesa: casos con la etiqueta oculta por no caber en el cristal: %ld"
              " (con 2, 3 y 4 jugadores: %ld, %ld, %ld)\n", ocultas, s_ocultas[2], s_ocultas[3],
              s_ocultas[4]);
  COMPROBAR(s_ocultas[4] == 0);   // con 4, caben todas
  for (int c = 0; c < juego_magic().n_contadores; c++) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
        COMPROBAR(pose_mesa(n, 0, "40", idioma,
                            etiquetas_mesa_de(magic[static_cast<int>(idioma)], c)).etiqueta.visible);
      }
    }
  }
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const Margenes &m = s_margenes_etiqueta[n];
    std::printf("prueba_pose_mesa: con etiqueta (las peores), %d jugadores: a las rayas %.2f px,"
                " al borde %.2f, al centro %.2f, entre textos %.2f\n",
                n, m.raya, m.borde, m.centro, m.entre);
  }
  COMPROBAR(caben);
  std::printf("prueba_pose_mesa: %s\n", caben ? "lo que se ve cabe; la que no cabe en el"
                                              " cristal se oculta"
                                              : "NO caben todas las etiquetas");
}

// Hasta qué ancho se ve la etiqueta en MESA (paso 55, la regla del radio): de 1 a 12 'W', con el
// alto de "VIDAS" (las mayúsculas sin nada que baje) y con 14 px ("Q" baja), en los asientos de
// todos. Imprime, por número de jugadores, la más ancha que se ve en todos y la más estrecha que
// se oculta en alguno, de cada alto.
static void prueba_etiquetas_anchas() {
  int se_ve[2][JUGADORES_MAX + 1] = {}, oculta[2][JUGADORES_MAX + 1];
  for (auto &a : oculta) {
    for (int &x : a) x = 10000;
  }
  int altos[2] = {0, 0};
  for (int alto = 0; alto < 2; alto++) {
    for (int k0 = 1; k0 <= 12; k0 += 6) {
      // Dos definiciones (una por idioma, paso 63) con 3 etiquetas cada una.
      static char textos[3][IDIOMAS][16];
      static EtiquetasMesa e[IDIOMAS];
      static std::vector<uint8_t> b[IDIOMAS];
      for (int i = 0; i < IDIOMAS; i++) {
        DefinicionJuego def = juego_magic();
        for (int c = 0; c < 3; c++) {
          const int k = k0 + 2 * c + i;   // 6 por pareja: k0..k0 + 5
          std::memset(textos[c][i], 'W', static_cast<size_t>(k));
          textos[c][i][k] = '\0';
          if (alto == 1) textos[c][i][k - 1] = 'Q';
          def.contadores[c].etiqueta_mesa.t = textos[c][i];
        }
        s_etiquetas(def, e[i], b[i]);
      }
      for (int c = 0; c < 3; c++) {
        for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
          const EtiquetaMesa *et = etiquetas_mesa_de(e[static_cast<int>(idioma)], c);
          COMPROBAR(et != nullptr);
          if (et == nullptr) continue;
          const int ancho = et->tinta[0] / 16;
          altos[alto] = std::max(altos[alto], et->tinta[1] / 16);
          for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
            bool todos = true;
            for (int j = 0; j < n; j++) {
              const bool visible = pose_mesa(n, j, "40", idioma, et).etiqueta.visible;
              COMPROBAR(visible == s_cabe_radio(Disposicion::Alrededor, n, j, et));
              todos = todos && visible;
            }
            if (todos) se_ve[alto][n] = std::max(se_ve[alto][n], ancho);
            else oculta[alto][n] = std::min(oculta[alto][n], ancho);
          }
        }
      }
    }
  }
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    COMPROBAR(se_ve[0][n] < oculta[0][n] && se_ve[1][n] < oculta[1][n]);
    // El tope del editor (106 px, ETIQUETA_MESA_MAX) se ve siempre.
    COMPROBAR(se_ve[0][n] >= 106 && se_ve[1][n] >= 106);
    std::printf("prueba_pose_mesa: MESA %d, etiqueta: alto %d px, se ve con %d de ancho y se oculta"
                " con %d; alto %d px, %d y %d\n", n, altos[0], se_ve[0][n],
                oculta[0][n] == 10000 ? -1 : oculta[0][n], altos[1], se_ve[1][n],
                oculta[1][n] == 10000 ? -1 : oculta[1][n]);
  }
}

// --- DOS Y DOS (paso 51): la mesa cuadrada ---

static constexpr Disposicion DOS = Disposicion::DosYDos;

// Las cajas de tinta del número de un jugador donde lo pone la pose (como en s_comprobar).
static int s_cajas_numero(Disposicion d, int n, int j, const char *numero, Caja *cajas) {
  const int v = n - MESA_JUGADORES_MIN;
  const int altos[] = {MESA_GLIFOS_ALTO_2, MESA_GLIFOS_ALTO_3, MESA_GLIFOS_ALTO_4};
  const double h = altos[v] / 16.0;
  const int giro = mesa_asiento(d, n, j).giro;
  const PoseSectorMesa pose = pose_mesa_en(d, n, j, numero, Idioma::Es);
  int k = 0;
  for (int i = 0; i < POSE_MESA_CIFRAS && pose.numero[i].visible; i++) {
    const int g = s_glifo(numero[i]);
    const double medio = mesa_glifos_avance[v][g] / 32.0;
    cajas[k++] = s_caja_pieza(pose.numero[i], mesa_glifos_caja[v][pose.juego][g], giro,
                              mesa_glifos_tinta[v][g][0] / 16.0 - medio,
                              mesa_glifos_tinta[v][g][1] / 16.0 - medio, -h / 2, h / 2);
  }
  return k;
}

// La caja de "Jn" de un jugador donde lo pone la pose.
static Caja s_caja_rotulo(Disposicion d, int n, int j) {
  const PoseSectorMesa pose = pose_mesa_en(d, n, j, "0", Idioma::Es);
  const int giro = mesa_asiento(d, n, j).giro;
  const double jw = mesa_rotulos_tinta[0][j][0] / 32.0, jh = mesa_rotulos_tinta[0][j][1] / 32.0;
  const int16_t *caja = pose.rotulo_dos ? mesa_rotulos_caja_dos[0][j]
                                        : mesa_rotulos_caja[0][n - MESA_JUGADORES_MIN][j];
  return s_caja_pieza(pose.rotulo, caja, giro, -jw, jw, -jh, jh);
}

static bool s_misma_pieza(const PiezaMesa &a, const PiezaMesa &b) {
  return a.visible == b.visible && (!a.visible || (a.imagen == b.imagen && a.x == b.x && a.y == b.y));
}

static void prueba_dos_y_dos() {
  // Los giros de sus "Jn", los de los asientos; los glifos del número, de MESA 4 con ese giro.
  for (int j = 0; j < JUGADORES_MAX; j++) {
    COMPROBAR(mesa_glifos_giro_dos[j] == mesa_asiento(DOS, 4, j).giro);
    const PoseSectorMesa p = pose_mesa_en(DOS, 4, j, "40", Idioma::Es);
    COMPROBAR(p.rotulo_dos && p.vista == 2 && mesa_glifos_giro[2][p.juego] == mesa_glifos_giro_dos[j]);
    for (int i = 0; i < IDIOMAS; i++) {
      COMPROBAR(mesa_rotulos_caja_dos[i][j][0] > 0 && mesa_rotulos_caja_dos[i][j][1] > 0);
    }
  }
  // Con 2 y 3, exactamente MESA: los textos y la cápsula (en el centro). Las etiquetas, las
  // del Magic de cada idioma (paso 63), con su "Jn".
  static EtiquetasMesa et[IDIOMAS];
  static std::vector<uint8_t> bufer[IDIOMAS];
  s_etiquetas(juego_magic(), et[0], bufer[0]);
  s_etiquetas(juego_magic_en(), et[1], bufer[1]);
  for (int n = 2; n <= 3; n++) {
    for (int j = 0; j < n; j++) {
      for (const char *numero : {"40", "-99", "444", "7"}) {
        for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
          const EtiquetaMesa *e = etiquetas_mesa_de(et[static_cast<int>(idioma)], MAGIC_VIDAS);
          const PoseSectorMesa a = pose_mesa_en(DOS, n, j, numero, idioma, e);
          const PoseSectorMesa b = pose_mesa(n, j, numero, idioma, e);
          for (int i = 0; i < POSE_MESA_CIFRAS; i++) COMPROBAR(s_misma_pieza(a.numero[i], b.numero[i]));
          COMPROBAR(s_misma_pieza(a.rotulo, b.rotulo) && s_misma_pieza(a.etiqueta, b.etiqueta));
          COMPROBAR(!a.rotulo_dos && a.juego == j);
        }
      }
      const PoseCapsulaMesa a = pose_capsula_en(DOS, n, j, "+12");
      const PoseCapsulaMesa b = pose_capsula_en(Disposicion::Alrededor, n, j, "+12");
      COMPROBAR(a.visible && a.cx == b.cx && a.cy == b.cy && a.hx == b.hx && a.hy == b.hy &&
                a.giro == b.giro && s_misma_pieza(a.glifos[0], b.glifos[0]));
    }
  }

  // Con 4: todas las vidas, en los dos idiomas, sin etiqueta…
  for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
    for (int j = 0; j < 4; j++) {
      for (int valor = VIDAS_MIN; valor <= VIDAS_MAX; valor++) {
        char numero[12];
        std::snprintf(numero, sizeof numero, "%d", valor);
        s_comprobar(DOS, 4, j, numero, idioma);
      }
    }
  }
  // …y con las etiquetas de Magic (se ven todas) y unas anchas (se ocultan las que no caben).
  bool caben = true;
  for (int c = 0; c < juego_magic().n_contadores; c++) {
    for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
      const EtiquetaMesa *e = etiquetas_mesa_de(et[static_cast<int>(idioma)], c);
      COMPROBAR(e != nullptr);
      for (int j = 0; j < 4; j++) {
        COMPROBAR(pose_mesa_en(DOS, 4, j, "40", idioma, e).etiqueta.visible);
        for (int valor = VIDAS_MIN; valor <= VIDAS_MAX; valor++) {
          char numero[12];
          std::snprintf(numero, sizeof numero, "%d", valor);
          caben = s_comprobar(DOS, 4, j, numero, idioma, e) && caben;
        }
      }
    }
  }
  // Las anchas: de 1 a 12 'W' y 'M'; la más ancha que se ve y la primera que no.
  const char *anchas[][IDIOMAS] = {{"WWWWWWW", "MMMMMMMM"}, {"WWWWWWWW", "WWWWWWWWWWWW"},
                                   {"W$W@W$W@W$W@", "VIDAS"}};
  static EtiquetasMesa malas[IDIOMAS];
  static std::vector<uint8_t> b2[IDIOMAS];
  for (int i = 0; i < IDIOMAS; i++) {
    DefinicionJuego def = juego_magic();
    for (int c = 0; c < 3; c++) def.contadores[c].etiqueta_mesa.t = anchas[c][i];
    s_etiquetas(def, malas[i], b2[i]);
  }
  int se_ve_max = 0, oculta_min = 10000;
  for (int c = 0; c < 3; c++) {
    for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
      const EtiquetaMesa *e = etiquetas_mesa_de(malas[static_cast<int>(idioma)], c);
      COMPROBAR(e != nullptr);
      if (e == nullptr) continue;
      const int ancho = e->tinta[0] / 16;
      const bool visible = pose_mesa_en(DOS, 4, 0, "40", idioma, e).etiqueta.visible;
      if (visible && ancho > se_ve_max) se_ve_max = ancho;
      if (!visible && ancho < oculta_min) oculta_min = ancho;
      for (int j = 0; j < 4; j++) {
        for (int valor = VIDAS_MIN; valor <= VIDAS_MAX; valor += 7) {
          char numero[12];
          std::snprintf(numero, sizeof numero, "%d", valor);
          caben = s_comprobar(DOS, 4, j, numero, idioma, e) && caben;
        }
      }
    }
  }
  COMPROBAR(caben);
  COMPROBAR(se_ve_max > 0 && oculta_min < 10000 && se_ve_max < oculta_min);
  COMPROBAR(s_anchas_dos > 0);
  std::printf("prueba_pose_mesa: DOS Y DOS, etiqueta: se ve con %d px de tinta, se oculta con %d"
              " (%ld casos ocultos por anchos, %ld por altos)\n", se_ve_max, oculta_min,
              s_anchas_dos, s_ocultas_dos);

  // Simetría de 180°: J3 es J1 dado la vuelta alrededor del centro, y J4, J2 (los giros de 0°
  // y 180° son exactos): sus referencias, opuestas, a 1 px o menos.
  for (int valor = VIDAS_MIN; valor <= VIDAS_MAX; valor++) {
    char numero[12];
    std::snprintf(numero, sizeof numero, "%d", valor);
    for (int j = 0; j < 2; j++) {
      const PoseSectorMesa abajo = pose_mesa_en(DOS, 4, j, numero, Idioma::Es);
      const PoseSectorMesa arriba = pose_mesa_en(DOS, 4, j + 2, numero, Idioma::Es);
      for (int i = 0; i < POSE_MESA_CIFRAS && abajo.numero[i].visible; i++) {
        const int g = s_glifo(numero[i]);
        const int16_t *ka = mesa_glifos_caja[2][abajo.juego][g];
        const int16_t *kb = mesa_glifos_caja[2][arriba.juego][g];
        // La referencia de la cifra i de abajo, y la de arriba, que lee al revés: la misma i.
        const int ax = abajo.numero[i].x - ka[2], ay = abajo.numero[i].y - ka[3];
        const int bx = arriba.numero[i].x - kb[2], by = arriba.numero[i].y - kb[3];
        // Los asientos de J1 y J3 (y J2 y J4) son opuestos: las referencias, también.
        COMPROBAR(std::abs(ax + bx) <= 1 && std::abs(ay + by) <= 1);
      }
    }
  }

  for (int i = 0; i < IDIOMAS; i++) {
    const Margenes &m = s_margenes_dos[i];
    std::printf("prueba_pose_mesa: DOS Y DOS, %s, 4 jugadores: a las rayas %.2f px (desde su eje),"
                " al borde (r %.0f) %.2f, al centro %.2f, entre textos %.2f\n",
                i == 0 ? "es" : "en", m.raya, RADIO_MAX, m.borde, m.centro, m.entre);
  }
  const Margenes &m = s_margenes_etiqueta_dos;
  std::printf("prueba_pose_mesa: DOS Y DOS, con etiqueta (Magic y anchas que se ven), 4 jugadores:"
              " a las rayas %.2f px, al borde %.2f, al centro %.2f, entre textos %.2f\n",
              m.raya, m.borde, m.centro, m.entre);
  // Fuera de rango.
  COMPROBAR(!pose_capsula_en(DOS, 4, 4, "+1").visible && !pose_capsula_en(DOS, 4, -1, "+1").visible);
  COMPROBAR(!pose_capsula_en(DOS, 4, 0, "3").visible);
  const PoseSectorMesa fuera = pose_mesa_en(DOS, 4, 4, "40", Idioma::Es);
  COMPROBAR(!fuera.numero[0].visible && !fuera.rotulo.visible);
}

// La pareja de la cápsula de la mesa (paso 54, R7): en el sector de su jugador, en el sitio de
// su etiqueta, girada como sus textos, en MESA con 2, 3 y 4 y en DOS Y DOS con 4 (con 2 y 3 es
// MESA: prueba_dos_y_dos), con todos los cambios (los más anchos, "+444", "−444", "−999"), contra
// todos los números posibles de todos: a 2 px o más de su número, a MARGEN_ENTRE o más de los
// de los demás, de todos los "Jn" y de la cápsula de otro jugador (las dos de la pareja), a
// MARGEN_RAYA de sus rayas y dentro del cristal (r ≤ 163, con sus puntas redondas). Y fuera del
// centro de la mesa (paso 55): el segmento, a MESA_CENTRO_LIBRE más medio trazo o más del centro
// (hasta el 54 se medía contra la batería, que la de J1 en MESA pisaba).
static void prueba_capsula_en_sector(Disposicion d, int n) {
  const bool cuadrada = mesa_cuadrada(d, n);
  const double banda = MESA_CAPSULA_ALTO / 16.0;
  Caja rotulos[JUGADORES_MAX];
  for (int o = 0; o < n; o++) rotulos[o] = s_caja_rotulo(d, n, o);
  double peor_propio = 1e9, peor_otros = 1e9, peor_rotulo = 1e9, peor_raya = 1e9;
  double r_max = 0, peor_centro = 1e9, peor_tinta = 1e9, peor_pareja = 1e9;
  // La píldora (su caja: un rectángulo, por fuera de las puntas redondas) de cada uno con los
  // textos más anchos, para medir la pareja.
  static const char *const anchos[] = {"+444", FORMATO_MENOS "444", FORMATO_MENOS "999"};
  Caja pildoras[JUGADORES_MAX][3];
  for (int j = 0; j < n; j++) {
    const AsientoMesa a = mesa_asiento(cuadrada ? d : Disposicion::Alrededor, n, j);
    const double c = std::cos(a.giro * PI / 180), sn = std::sin(a.giro * PI / 180);
    // Lo que se aparta del asiento, hacia fuera (v > 0 en el marco del texto).
    double apartado = -1;
    s_para_cada_cambio([&](const char *texto) {
      const PoseCapsulaMesa p = pose_capsula_en(d, n, j, texto);
      COMPROBAR(p.visible && mesa_capsula_giro[p.giro] == a.giro);
      // En el eje del asiento (a 1 px, por el redondeo), hacia fuera del número, siempre igual.
      const double du = (p.cx - a.cx) * c + (p.cy - a.cy) * sn;
      const double dv = -(p.cx - a.cx) * sn + (p.cy - a.cy) * c;
      COMPROBAR(std::fabs(du) <= 1.0 && dv > 0);
      if (apartado < 0) apartado = dv;
      COMPROBAR(std::fabs(dv - apartado) < 1e-9);
      COMPROBAR(std::fabs(p.hx * sn - p.hy * c) <= 1.0 && p.hx * c + p.hy * sn > 0);
      const P p0{static_cast<double>(p.cx - p.hx), static_cast<double>(p.cy - p.hy)};
      const P p1{static_cast<double>(p.cx + p.hx), static_cast<double>(p.cy + p.hy)};
      for (int k = 0; k < POSE_CAPSULA_GLIFOS && p.glifos[k].visible; k++) {
        const PiezaMesa &g = p.glifos[k];
        const int16_t *caja = mesa_capsula_caja[p.giro][g.imagen];
        const double medio = mesa_capsula_avance[g.imagen] / 32.0;
        const Caja tinta = s_caja_pieza(g, caja, a.giro,
                                        mesa_capsula_tinta[g.imagen][0] / 16.0 - medio,
                                        mesa_capsula_tinta[g.imagen][1] / 16.0 - medio,
                                        -banda / 2, banda / 2);
        for (const P &q : tinta.p) {
          peor_tinta = std::fmin(peor_tinta, POSE_CAPSULA_TRAZO / 2.0 - s_punto_segmento(q, p0, p1));
        }
      }
      // Hasta dónde llega: el extremo del segmento más lejano y medio trazo (la punta redonda).
      for (const P &q : {p0, p1}) {
        r_max = std::fmax(r_max, std::hypot(q.x, q.y) + POSE_CAPSULA_TRAZO / 2.0);
      }
      const double fuera = std::hypot(p.hx, p.hy) + POSE_CAPSULA_TRAZO / 2.0;
      const Caja pildora = s_caja(p.cx, p.cy, a.giro, -fuera, fuera, -POSE_CAPSULA_TRAZO / 2.0,
                                  POSE_CAPSULA_TRAZO / 2.0);
      peor_centro = std::fmin(peor_centro, s_punto_segmento(P{0, 0}, p0, p1) -
                                               POSE_CAPSULA_TRAZO / 2.0);
      for (int raya : {a.a1, a.a2}) peor_raya = std::fmin(peor_raya, s_a_raya(pildora, raya % 360));
      for (int o = 0; o < n; o++) peor_rotulo = std::fmin(peor_rotulo, s_distancia(pildora, rotulos[o]));
    });
    // Los textos más anchos, contra todos los números posibles de todos.
    for (int t = 0; t < 3; t++) {
      const PoseCapsulaMesa p = pose_capsula_en(d, n, j, anchos[t]);
      const double fuera = std::hypot(p.hx, p.hy) + POSE_CAPSULA_TRAZO / 2.0;
      const Caja pildora = s_caja(p.cx, p.cy, a.giro, -fuera, fuera, -POSE_CAPSULA_TRAZO / 2.0,
                                  POSE_CAPSULA_TRAZO / 2.0);
      pildoras[j][t] = pildora;
      // Paso 70.7: la cápsula más ancha no pisa las 4 marcas de su jugador.
      const MarcasJugadorMesa mj = marcas_mesa(d, n, j, 0b1111);
      for (int k = 0; k < mj.n; k++) {
        const P cm{static_cast<double>(mj.m[k].x), static_cast<double>(mj.m[k].y)};
        const double dm = s_punto_caja(cm, pildora) - S_MARCA_R;
        COMPROBAR(dm >= MARGEN_MARCA);
        if (dm < MARGEN_MARCA) std::printf("  la cápsula pisa una marca (J%d de %d)\n", j + 1, n);
      }
      for (int o = 0; o < n; o++) {
        for (int valor = VIDAS_MIN; valor <= VIDAS_MAX; valor++) {
          char numero[12];
          std::snprintf(numero, sizeof numero, "%d", valor);
          Caja cajas[POSE_MESA_CIFRAS];
          const int k = s_cajas_numero(cuadrada ? d : Disposicion::Alrededor, n, o, numero, cajas);
          for (int i = 0; i < k; i++) {
            const double dist = s_distancia(pildora, cajas[i]);
            if (o == j) peor_propio = std::fmin(peor_propio, dist);
            else peor_otros = std::fmin(peor_otros, dist);
          }
        }
      }
    }
  }
  // Las dos de una pareja (dos jugadores cualesquiera) no se pisan.
  for (int j = 0; j < n; j++) {
    for (int o = j + 1; o < n; o++) {
      for (int t = 0; t < 3; t++) {
        for (int u = 0; u < 3; u++) {
          peor_pareja = std::fmin(peor_pareja, s_distancia(pildoras[j][t], pildoras[o][u]));
        }
      }
    }
  }
  COMPROBAR(peor_propio >= 2.0);
  COMPROBAR(peor_otros >= MARGEN_ENTRE);
  COMPROBAR(peor_rotulo >= MARGEN_ENTRE);
  COMPROBAR(peor_pareja >= MARGEN_ENTRE);
  COMPROBAR(peor_raya >= MARGEN_RAYA);
  COMPROBAR(r_max <= 163.0);
  COMPROBAR(peor_centro >= CENTRO_LIBRE);
  COMPROBAR(peor_tinta >= 3.0);
  std::printf("prueba_pose_mesa: %s %d, capsula en el sector: a %.1f px de su numero, %.1f de los"
              " demas, %.1f de los Jn, %.1f entre las de una pareja, %.1f de las rayas, r hasta"
              " %.1f, al centro %.1f, tinta a %.1f del borde\n",
              cuadrada ? "DOS Y DOS" : "MESA", n, peor_propio, peor_otros, peor_rotulo,
              peor_pareja, peor_raya, r_max, peor_centro, peor_tinta);
}

int main() {
  prueba_capsula();
  prueba_etiquetas();
  prueba_etiquetas_anchas();
  prueba_dos_y_dos();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    prueba_capsula_en_sector(Disposicion::Alrededor, n);
  }
  prueba_capsula_en_sector(DOS, 4);
  // Los giros de las imágenes, los de los asientos.
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < MESA_GLIFOS_JUGADORES; j++) {
      const int giro = mesa_glifos_giro[n - MESA_JUGADORES_MIN][j];
      COMPROBAR(j < n ? giro == mesa_asiento(Disposicion::Alrededor, n, j).giro : giro == -1);
    }
  }
  // Las imágenes de cada idioma dicen lo mismo que ui/textos: el script las dibuja con su
  // propia tabla (MESA_IDIOMAS, generar_iconos.py), que tiene que coincidir.
  COMPROBAR(MESA_GLIFOS_IDIOMAS == IDIOMAS);
  for (int i = 0; i < IDIOMAS; i++) {
    const Idioma idioma = static_cast<Idioma>(i);
    COMPROBAR(std::strcmp(mesa_idioma_prefijo[i], texto(Texto::PrefijoJugador, idioma)) == 0);
    // Y el alto de su tinta, el de unas mayúsculas sin tilde (como "J1").
    for (int j = 0; j < MESA_GLIFOS_JUGADORES; j++) {
      COMPROBAR(mesa_rotulos_tinta[i][j][0] > 0 && mesa_rotulos_tinta[i][j][1] > 0);
    }
  }
  COMPROBAR(pose_mesa_idioma(Idioma::En) == 1 && pose_mesa_idioma(Idioma::Es) == 0);
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const Margenes &m = s_margenes_marcas[n];
    std::printf("prueba_pose_mesa: las 4 marcas con %d: a %.1f px de las rayas, %.1f del borde del "
                "arco del elegido y %.1f de los textos\n", n, m.raya, m.borde, m.entre);
  }
  COMPROBAR(pose_mesa_idioma(static_cast<Idioma>(IDIOMAS)) == 0);   // el de serie

  // Las tallas, de mayor a menor con más jugadores.
  COMPROBAR(MESA_GLIFOS_TALLA_2 > MESA_GLIFOS_TALLA_3 && MESA_GLIFOS_TALLA_3 > MESA_GLIFOS_TALLA_4);

  // Todas las vidas, en todos los asientos y en los dos idiomas.
  for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      for (int j = 0; j < n; j++) {
        for (int valor = VIDAS_MIN; valor <= VIDAS_MAX; valor++) {
          char numero[12];
          std::snprintf(numero, sizeof numero, "%d", valor);
          s_comprobar(Disposicion::Alrededor, n, j, numero, idioma);
        }
      }
    }
  }
  for (int i = 0; i < IDIOMAS; i++) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      const Margenes &m = s_margenes[i][n];
      std::printf("prueba_pose_mesa: %s, %d jugadores: a las rayas %.2f px (desde su eje), al"
                  " borde (r %.0f) %.2f, al centro %.2f, entre textos %.2f\n",
                  i == 0 ? "es" : "en", n, m.raya, RADIO_MAX, m.borde, m.centro, m.entre);
    }
  }

  // Casos límite: un jugador fuera de rango no pinta nada; un carácter raro o un número
  // demasiado largo deja sin ver el número, no lo demás; los jugadores se normalizan.
  PoseSectorMesa p = pose_mesa(3, 3, "40", Idioma::Es);
  COMPROBAR(!p.numero[0].visible && !p.rotulo.visible);
  p = pose_mesa(4, -1, "40", Idioma::Es);
  COMPROBAR(!p.numero[0].visible && !p.rotulo.visible);
  p = pose_mesa(2, 0, "4a", Idioma::Es);
  COMPROBAR(!p.numero[0].visible && !p.numero[1].visible && p.rotulo.visible);
  p = pose_mesa(2, 0, "1000", Idioma::Es);
  COMPROBAR(!p.numero[0].visible && p.rotulo.visible);
  p = pose_mesa(2, 0, nullptr, Idioma::Es);
  COMPROBAR(!p.numero[0].visible && p.rotulo.visible);
  const PoseSectorMesa a = pose_mesa(9, 3, "40", Idioma::Es);
  const PoseSectorMesa b = pose_mesa(4, 3, "40", Idioma::Es);
  COMPROBAR(a.numero[0].x == b.numero[0].x && a.numero[1].y == b.numero[1].y &&
            a.rotulo.x == b.rotulo.x && a.rotulo.y == b.rotulo.y);
  // J1 derecho: "Jn" encima y la etiqueta debajo, en su eje; J2 con 2, todo del revés.
  static EtiquetasMesa et;
  static std::vector<uint8_t> bufer;
  s_etiquetas(juego_magic(), et, bufer);
  const EtiquetaMesa *vidas = etiquetas_mesa_de(et, MAGIC_VIDAS);
  p = pose_mesa(2, 0, "40", Idioma::Es, vidas);
  COMPROBAR(p.rotulo.y < p.numero[0].y && p.etiqueta.visible && p.etiqueta.y > p.numero[0].y);
  COMPROBAR(p.numero[0].x < 0 && p.numero[1].x > 0 && p.etiqueta.x == 0);
  p = pose_mesa(2, 1, "40", Idioma::Es, vidas);
  COMPROBAR(p.rotulo.y > p.numero[0].y && p.etiqueta.y < p.numero[0].y);
  COMPROBAR(p.numero[0].x > 0 && p.numero[1].x < 0);
  // Una etiqueta que no hay, o sin imagen de ese giro, no se ve; un número raro no la quita.
  EtiquetaMesa sin = *vidas;
  sin.hay = false;
  COMPROBAR(!pose_mesa(2, 0, "40", Idioma::Es, &sin).etiqueta.visible);
  sin = *vidas;
  sin.giros[3].caja[0] = 0;   // 180°: J2 con 2
  COMPROBAR(!pose_mesa(2, 1, "40", Idioma::Es, &sin).etiqueta.visible);
  COMPROBAR(pose_mesa(2, 0, "40", Idioma::Es, &sin).etiqueta.visible);
  COMPROBAR(pose_mesa(2, 0, "4a", Idioma::Es, vidas).etiqueta.visible);
  COMPROBAR(!pose_mesa(3, 3, "40", Idioma::Es, vidas).etiqueta.visible);

  return comprobar_resumen("prueba_pose_mesa");
}
