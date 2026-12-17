// prueba_medidas_nombres.cpp — Paso 62.0: antes de poner nombres a los jugadores (hasta 7
// caracteres de "A-Z 0-9 espacio", que quepan en 106 px en la Montserrat 14), MEDIR si el peor
// cabe donde hoy va "Jn" o "JUGADOR n". No toca src/: busca el peor nombre de cada talla
// (14, 24, 32 y 40) y lo mide en cada sitio con la geometría que ya usan las demás pruebas
// (de donde sale cada cuenta lo dice su comentario). Imprime una tabla (sitio, talla, ancho,
// hueco, cabe, margen) y solo comprueba lo que ya debe cumplirse: que la búsqueda es coherente
// y que el peor de la 14 cabe en los 106 px. Que un sitio no quepa no es un fallo: es el
// resultado que se busca. Se compila y ejecuta con pruebas/ejecutar.sh.
//
// La búsqueda del peor (el más ancho en la talla T de entre los que caben en 106 px en la 14)
// es exacta, por programación dinámica: el ancho de LVGL es la suma de lo que avanza cada letra
// con el kerning con la siguiente (pruebas/medida_fuente), así que basta llevar, por largo y
// última letra, el ancho en la 14 hasta ahí (0..106 px) y, para cada uno, el mayor ancho en la
// talla T. Son 7 × 37 × 107 estados con 37 letras siguientes: se recorren todos. Se comprueba
// contra la fuerza bruta con hasta 3 letras y contra unos candidatos a mano.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <string>

#include "app/partida.h"
#include "ui/formato_contador.h"
#include "ui/mesa.h"
#include "ui/navegacion.h"
#include "ui/nombre_jugador.h"
#include "ui/pagina_historial.h"
#include "ui/pagina_mesa.h"
#include "ui/pose_mesa.h"
#include "ui/ruleta.h"
#include "ui/selector.h"
#include "ui/textos.h"
#include "recursos/mesa/mesa_medidas.h"

#include "medida_fuente.h"
#include "juego_magic.h"
#include "comprobar.h"

static constexpr double PI = 3.14159265358979;

// --- El juego de letras y el tope ---
static constexpr char LETRAS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
static constexpr int N_LETRAS = sizeof LETRAS - 1;   // 37
static constexpr int NOMBRE_MAX = 7;
// El tope en la Montserrat 14: ETIQUETA_MESA_MAX de prueba_juegos_publicados (el del editor).
static constexpr int TOPE_14 = 106;

struct Talla {
  int px;
  const lv_font_t *f;
};
static const Talla TALLAS[] = {
  {14, &montserrat_texto_14},
  {24, &montserrat_texto_24},
  {32, &montserrat_texto_32},
  {40, &montserrat_texto_40},
  {20, &montserrat_texto_20},   // la píldora de la cabecera de LISTA
};
static constexpr int N_TALLAS = sizeof TALLAS / sizeof TALLAS[0];
static const lv_font_t &fuente(int px) {
  for (const Talla &t : TALLAS) {
    if (t.px == px) return *t.f;
  }
  return montserrat_texto_14;
}

// Lo que avanza la letra i seguida de la j (j = N_LETRAS: ninguna), en la fuente de cada talla.
static int s_avance[N_TALLAS][N_LETRAS][N_LETRAS + 1];

static void s_preparar_avances() {
  for (int t = 0; t < N_TALLAS; t++) {
    for (int i = 0; i < N_LETRAS; i++) {
      for (int j = 0; j <= N_LETRAS; j++) {
        const uint32_t sig = j == N_LETRAS ? 0 : static_cast<uint32_t>(LETRAS[j]);
        s_avance[t][i][j] = fuente_avance(*TALLAS[t].f, static_cast<uint32_t>(LETRAS[i]), sig);
      }
    }
  }
}

struct Peor {
  std::string nombre;
  int ancho = -1;     // en su talla
  int ancho14 = -1;   // en la 14
};

// El más ancho en la talla t (índice de TALLAS) de los de 1..largo letras con ancho en la 14
// <= TOPE_14. Programación dinámica (ver arriba): mejor[k][c][w] es el mayor ancho en t de las
// primeras k letras (sin contar lo que avanza la última, que depende de la siguiente) acabadas
// en c, con w el de la 14 contado igual. -1: no se llega.
static Peor s_peor(int t, int largo) {
  static int mejor[NOMBRE_MAX + 1][N_LETRAS][TOPE_14 + 1];
  static int8_t de_letra[NOMBRE_MAX + 1][N_LETRAS][TOPE_14 + 1];
  static int16_t de_w[NOMBRE_MAX + 1][N_LETRAS][TOPE_14 + 1];
  std::memset(mejor, -1, sizeof mejor);
  for (int c = 0; c < N_LETRAS; c++) mejor[1][c][0] = 0;
  for (int k = 1; k < largo; k++) {
    for (int l = 0; l < N_LETRAS; l++) {
      for (int w = 0; w <= TOPE_14; w++) {
        const int v = mejor[k][l][w];
        if (v < 0) continue;
        for (int c = 0; c < N_LETRAS; c++) {
          const int w2 = w + s_avance[0][l][c];
          if (w2 > TOPE_14) continue;   // lo que falta solo suma
          const int v2 = v + s_avance[t][l][c];
          if (v2 > mejor[k + 1][c][w2]) {
            mejor[k + 1][c][w2] = v2;
            de_letra[k + 1][c][w2] = static_cast<int8_t>(l);
            de_w[k + 1][c][w2] = static_cast<int16_t>(w);
          }
        }
      }
    }
  }
  Peor p;
  int bk = 0, bc = 0, bw = 0;
  for (int k = 1; k <= largo; k++) {
    for (int c = 0; c < N_LETRAS; c++) {
      for (int w = 0; w <= TOPE_14; w++) {
        if (mejor[k][c][w] < 0) continue;
        const int w14 = w + s_avance[0][c][N_LETRAS];
        if (w14 > TOPE_14) continue;
        const int total = mejor[k][c][w] + s_avance[t][c][N_LETRAS];
        if (total > p.ancho) {
          p.ancho = total;
          p.ancho14 = w14;
          bk = k;
          bc = c;
          bw = w;
        }
      }
    }
  }
  if (p.ancho < 0) return p;
  std::string al_reves;
  for (int k = bk, c = bc, w = bw; k >= 1; k--) {
    al_reves += LETRAS[c];
    if (k == 1) break;
    const int l = de_letra[k][c][w];
    w = de_w[k][c][w];
    c = l;
  }
  p.nombre.assign(al_reves.rbegin(), al_reves.rend());
  return p;
}

// La fuerza bruta con hasta 3 letras: el más ancho en t de los que caben en la 14.
static int s_bruta(int t) {
  int peor = -1;
  char s[4] = {};
  for (int a = 0; a < N_LETRAS; a++) {
    for (int b = -1; b < N_LETRAS; b++) {
      for (int c = -1; c < N_LETRAS; c++) {
        if (b < 0 && c >= 0) continue;
        s[0] = LETRAS[a];
        s[1] = b < 0 ? '\0' : LETRAS[b];
        s[2] = c < 0 ? '\0' : LETRAS[c];
        if (fuente_ancho(montserrat_texto_14, s) > TOPE_14) continue;
        const int w = fuente_ancho(*TALLAS[t].f, s);
        if (w > peor) peor = w;
      }
    }
  }
  return peor;
}

static Peor s_peores[N_TALLAS];
static const Peor &peor(int px) {
  for (int t = 0; t < N_TALLAS; t++) {
    if (TALLAS[t].px == px) return s_peores[t];
  }
  return s_peores[0];
}

static void prueba_busqueda() {
  s_preparar_avances();
  // fuente_ancho es la suma de los avances (lo que usa la búsqueda).
  for (const char *s : {"ANA", "WWMQ", "J4 OK", "M0W"}) {
    for (int t = 0; t < N_TALLAS; t++) {
      int suma = 0;
      for (size_t k = 0; s[k] != '\0'; k++) {
        const int i = static_cast<int>(std::strchr(LETRAS, s[k]) - LETRAS);
        const int j = s[k + 1] == '\0' ? N_LETRAS
                                       : static_cast<int>(std::strchr(LETRAS, s[k + 1]) - LETRAS);
        suma += s_avance[t][i][j];
      }
      COMPROBAR(suma == fuente_ancho(*TALLAS[t].f, s));
    }
  }
  // Con hasta 3 letras, la búsqueda da lo mismo que probarlas todas.
  for (int t = 0; t < N_TALLAS; t++) COMPROBAR(s_peor(t, 3).ancho == s_bruta(t));

  std::printf("prueba_medidas_nombres: el peor nombre de cada talla (hasta %d de \"A-Z 0-9 "
              "espacio\", <= %d px en la 14):\n", NOMBRE_MAX, TOPE_14);
  for (int t = 0; t < N_TALLAS; t++) {
    Peor &p = s_peores[t];
    p = s_peor(t, NOMBRE_MAX);
    const lv_font_t &f = *TALLAS[t].f;
    // Lo que se ha encontrado es de verdad lo que dice: su ancho, el de la 14 y su largo.
    COMPROBAR(!p.nombre.empty() && p.nombre.size() <= NOMBRE_MAX);
    COMPROBAR(fuente_ancho(f, p.nombre.c_str()) == p.ancho);
    COMPROBAR(fuente_ancho(montserrat_texto_14, p.nombre.c_str()) == p.ancho14);
    COMPROBAR(p.ancho14 <= TOPE_14);
    for (char c : p.nombre) COMPROBAR(std::strchr(LETRAS, c) != nullptr);
    // Y no lo gana ningún candidato a mano que quepa en la 14.
    for (const char *c : {"WWWWWW", "MMMMMM", "WWWWWWW", "MMMMMMM", "WMWMWM", "QQQQQQ",
                          "OOOOOOO", "MWMWMWM", "WWWWWM", "0000000", "WOW WOW", "MAXIMUM"}) {
      if (fuente_ancho(montserrat_texto_14, c) <= TOPE_14) {
        COMPROBAR(fuente_ancho(f, c) <= p.ancho);
      }
    }
    const TintaFuente k = fuente_caja(f, p.nombre.c_str());
    std::printf("  %2d: \"%s\" %d px (tinta %d; %d px en la 14)\n", TALLAS[t].px,
                p.nombre.c_str(), p.ancho, k.derecha - k.izquierda, p.ancho14);
  }
  // El de la 14, en los 106 (lo que pide el paso 62).
  COMPROBAR(peor(14).ancho == peor(14).ancho14 && peor(14).ancho <= TOPE_14);
}

// --- La tabla ---

// La banda vertical de las letras del juego en la fuente f: de dónde a dónde llega su caja, de
// arriba abajo, en su línea (de 0 a line_height). La 'Q' baja por debajo de las mayúsculas.
struct Banda {
  int arriba = 1000, abajo = -1000, izquierda = 1000;
};
static Banda banda(const lv_font_t &f) {
  Banda b;
  for (int i = 0; i < N_LETRAS - 1; i++) {   // sin el espacio (no tiene tinta)
    const char s[2] = {LETRAS[i], '\0'};
    const TintaFuente k = fuente_caja(f, s);
    if (!k.hay) continue;
    if (k.arriba < b.arriba) b.arriba = k.arriba;
    if (k.abajo > b.abajo) b.abajo = k.abajo;
    if (k.izquierda < b.izquierda) b.izquierda = k.izquierda;
  }
  return b;
}
// La caja de una etiqueta de la fuente f centrada (su línea) en yc: y0..y1.
static double y_arriba(const lv_font_t &f, double yc) {
  return yc - fuente_alto(f) / 2.0 + banda(f).arriba;
}
static double y_abajo(const lv_font_t &f, double yc) {
  return yc - fuente_alto(f) / 2.0 + banda(f).abajo;
}

// El mayor ancho entero (1..400) con el que cabe; 0 si ni con 1 (con 0 la caja de MESA sería un
// segmento en línea con el centro, y s_dentro lo daría por dentro).
static int s_hueco(const std::function<bool(double)> &cabe) {
  if (!cabe(1)) return 0;
  int lo = 1, hi = 400;
  if (cabe(hi)) return hi;
  while (hi - lo > 1) {
    const int m = (lo + hi) / 2;
    if (cabe(m)) lo = m;
    else hi = m;
  }
  return lo;
}

static int s_filas = 0, s_no_caben = 0;
static void fila(const std::string &sitio, int talla, int ancho, int hueco) {
  const bool cabe = ancho <= hueco;
  if (!cabe) s_no_caben++;
  s_filas++;
  std::printf("  %-58s %3d %5d %5d   %-2s %+5d\n", sitio.c_str(), talla, ancho, hueco,
              cabe ? "SI" : "NO", hueco - ancho);
}
// Paso 62: el hueco que usa ui/nombre_jugador para el sitio s (talla px, n jugadores) no pasa
// del medido aquí (si la geometría de una vista cambia, esto falla y hay que copiar el nuevo).
static int s_huecos_vistos = 0;
static void comprobar_hueco(SitioNombre s, int px, int n, int medido) {
  const int usado = nombre_hueco(s, px, n);
  COMPROBAR(usado > 0 && usado <= medido);
  if (usado <= 0 || usado > medido) {
    std::printf("  FALLO: nombre_hueco(%d, %d, %d) = %d y se ha medido %d\n",
                static_cast<int>(s), px, n, usado, medido);
  }
  s_huecos_vistos++;
}

static void cabecera(const char *vista) {
  std::printf("\n%s\n  %-58s %3s %5s %5s %4s %5s\n", vista, "sitio (texto medido)", "px", "ancho",
              "hueco", "cabe", "marg.");
}

// --- FRENTE: la geometría de prueba_pagina_mesa (s_cabe_caja, s_al_centro) ---
// El rótulo, centrado en (cx, cy + rotulo_dy) como "Jn": su caja de ancho w (el avance, centrado
// como LVGL) y la banda de la fuente, del lado de dentro de las dos rayas con su margen (1,5 +
// 4), a r <= 174 − 7 − 3 y fuera del centro (MESA_CENTRO_LIBRE).
static constexpr double FRENTE_RADIO_MAX = 174 - MESA_ARCO_ELEGIDO - 3;
static constexpr double FRENTE_SEPARADOR_MARGEN = 4;
static bool frente_cabe_caja(int a1, int a2, double x0, double x1, double y0, double y1) {
  const double r1 = a1 * PI / 180, r2 = a2 * PI / 180;
  const double ux = std::cos(r1), uy = std::sin(r1), vx = std::cos(r2), vy = std::sin(r2);
  const double raya = MESA_SEPARADOR_ANCHO / 2.0 + FRENTE_SEPARADOR_MARGEN;
  for (int i = 0; i < 4; i++) {
    const double x = i & 1 ? x1 : x0;
    const double y = i & 2 ? y1 : y0;
    if (ux * y - uy * x < raya) return false;
    if (x * vy - y * vx < raya) return false;
    if (std::sqrt(x * x + y * y) > FRENTE_RADIO_MAX) return false;
  }
  return true;
}
static double frente_al_centro(double x0, double x1, double y0, double y1) {
  const double dx = x0 > 0 ? x0 : (x1 < 0 ? -x1 : 0);
  const double dy = y0 > 0 ? y0 : (y1 < 0 ? -y1 : 0);
  return std::sqrt(dx * dx + dy * dy);
}

static void prueba_frente() {
  cabecera("FRENTE: el nombre en el sitio de \"Jn\" (SectorMesa::rotulo, mesa_textos().rotulo_dy)");
  for (int px : {24, 14}) {
    const lv_font_t &f = fuente(px);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      const TextosMesa tx = mesa_textos(n);
      auto cabe = [&](double w) {
        for (int j = 0; j < n; j++) {
          const AsientoMesa a = mesa_asiento(Disposicion::Frente, n, j);
          const double yc = a.cy + tx.rotulo_dy;
          const double x0 = a.cx - w / 2, x1 = a.cx + w / 2;
          const double y0 = y_arriba(f, yc), y1 = y_abajo(f, yc);
          if (!frente_cabe_caja(a.a1, a.a2, x0, x1, y0, y1)) return false;
          if (frente_al_centro(x0, x1, y0, y1) < MESA_CENTRO_LIBRE) return false;
        }
        return true;
      };
      const Peor &p = peor(px);
      const int h = s_hueco(cabe);
      fila("FRENTE " + std::to_string(n) + ": \"" + p.nombre + "\"", px, p.ancho, h);
      comprobar_hueco(SitioNombre::Frente, px, n, h);
      if (px == 24 && n == MESA_JUGADORES_MIN) {
        // La 'Q' baja: lo que queda hasta el número (8 con las mayúsculas, MESA_TEXTOS_HUECO).
        const double hueco = (tx.numero_dy - tx.numero_alto / 2.0) - y_abajo(f, tx.rotulo_dy);
        std::printf("  (con la 'Q', del nombre al numero quedan %.1f px; con mayusculas, %d)\n",
                    hueco, MESA_TEXTOS_HUECO);
      }
    }
  }
}

// --- MESA y DOS Y DOS: la geometría de prueba_pose_mesa (cajas giradas) ---
struct P {
  double x, y;
};
struct Caja {
  P p[4];
};
static Caja s_caja(double ox, double oy, int giro, double u0, double u1, double v0, double v1) {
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
static double s_punto_segmento(P p, P a, P b) {
  const double dx = b.x - a.x, dy = b.y - a.y;
  const double l = dx * dx + dy * dy;
  double t = l == 0 ? 0 : ((p.x - a.x) * dx + (p.y - a.y) * dy) / l;
  t = t < 0 ? 0 : (t > 1 ? 1 : t);
  return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}
static double s_segmentos(P p, P q, P a, P b) {
  const double d1 = s_cruz(a, b, p), d2 = s_cruz(a, b, q);
  const double d3 = s_cruz(p, q, a), d4 = s_cruz(p, q, b);
  if (d1 * d2 < 0 && d3 * d4 < 0) return -1;
  double d = s_punto_segmento(p, a, b);
  d = std::fmin(d, s_punto_segmento(q, a, b));
  d = std::fmin(d, s_punto_segmento(a, p, q));
  return std::fmin(d, s_punto_segmento(b, p, q));
}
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
static double s_caja_al_centro(const Caja &k) {
  const P o{0, 0};
  if (s_dentro(o, k)) return 0;
  double d = 1e9;
  for (int i = 0; i < 4; i++) d = std::fmin(d, s_punto_segmento(o, k.p[i], k.p[(i + 1) % 4]));
  return d;
}
static constexpr double MESA_MARGEN_RAYA = 1.5 + 4.0;   // los de prueba_pose_mesa
static constexpr double MESA_RADIO_MAX = POSE_MESA_RADIO_MAX;

// El nombre, una imagen girada como "Jn" (ui/pose_mesa): centrado por su tinta (de w × la banda
// de la fuente) en v = −(⌈(H + Jh) / 2⌉ + POSE_MESA_HUECO), con H la banda de los dígitos.
static bool mesa_cabe(Disposicion d, int n, const lv_font_t &f, double w) {
  const int v = n - MESA_JUGADORES_MIN;
  const bool dos = mesa_cuadrada(d, n);
  const int altos[] = {MESA_GLIFOS_ALTO_2, MESA_GLIFOS_ALTO_3, MESA_GLIFOS_ALTO_4};
  const Banda b = banda(f);
  const int jh16 = (b.abajo - b.arriba) * 16;
  const int rotulo_v = -((altos[v] + jh16 + 31) / 32 + POSE_MESA_HUECO);
  const double jh = (b.abajo - b.arriba) / 2.0;
  for (int j = 0; j < n; j++) {
    const AsientoMesa a = mesa_asiento(dos ? Disposicion::DosYDos : Disposicion::Alrededor, n, j);
    const int giro = dos ? mesa_glifos_giro_dos[j] : mesa_glifos_giro[v][j];
    const Caja k = s_caja(a.cx, a.cy, giro, -w / 2, w / 2, rotulo_v - jh, rotulo_v + jh);
    for (int raya : {a.a1, a.a2}) {
      if (s_a_raya(k, raya % 360) < MESA_MARGEN_RAYA) return false;
    }
    for (const P &q : k.p) {
      if (std::hypot(q.x, q.y) > MESA_RADIO_MAX) return false;
    }
    if (s_caja_al_centro(k) < MESA_CENTRO_LIBRE) return false;
  }
  return true;
}

static void prueba_mesa() {
  cabecera("MESA y DOS Y DOS: el nombre girado en el sitio de \"Jn\" (pose_mesa; ancho = tinta)");
  for (int px : {24, 14}) {
    const lv_font_t &f = fuente(px);
    const Peor &p = peor(px);
    const TintaFuente k = fuente_caja(f, p.nombre.c_str());
    const int tinta = k.derecha - k.izquierda;
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      const int h = s_hueco([&](double w) { return mesa_cabe(Disposicion::Alrededor, n, f, w); });
      fila("MESA " + std::to_string(n) + ": \"" + p.nombre + "\"", px, tinta, h);
      comprobar_hueco(SitioNombre::Mesa, px, n, h);
      if (n < 4) comprobar_hueco(SitioNombre::DosYDos, px, n, h);   // con 2 y 3, como MESA
    }
    const int h4 = s_hueco([&](double w) { return mesa_cabe(Disposicion::DosYDos, 4, f, w); });
    fila("DOS Y DOS 4: \"" + p.nombre + "\"", px, tinta, h4);
    comprobar_hueco(SitioNombre::DosYDos, px, 4, h4);
  }
}

// --- LISTA: la geometría de prueba_pagina_mesa (s_holgura_pildora, s_caja_lista) ---
static constexpr double LISTA_HUECO_MIN = 12;
static constexpr double LISTA_PILDORA_MARGEN = 4;
static constexpr double LISTA_RADIO_MAX = 163;
static double s_holgura_pildora(const FilaMesa &f, double x, double y) {
  const double r = f.alto / 2.0;
  const double recto = f.ancho / 2.0 - r;
  double dx = std::fabs(x) - recto;
  if (dx < 0) dx = 0;
  const double dy = y - f.cy;
  return r - MESA_FILA_BORDE - std::sqrt(dx * dx + dy * dy);
}
static const lv_font_t &fuente_mesa(int talla) {
  return talla == 72 ? montserrat_mesa_72
       : talla == 64 ? montserrat_mesa_64
       : talla == 58 ? montserrat_mesa_58
                     : montserrat_mesa_52;
}
// Donde empieza (a la izquierda) la tinta del número más a la izquierda, alineado a la derecha
// en numero_x, con todas las vidas (como prueba_lista_medidas).
static double s_numero_izquierda(const TextosLista &tx) {
  const lv_font_t &f = fuente_mesa(tx.talla);
  double izq = 1e9;
  for (int v = VIDAS_MIN; v <= VIDAS_MAX; v++) {
    char t[FORMATO_CONTADOR_TAM];
    formato_contador_texto(v, t);
    const int ancho = fuente_ancho(f, t);
    const TintaFuente k = fuente_caja(f, t);
    izq = std::fmin(izq, tx.numero_x - ancho + k.izquierda);
  }
  return izq;
}
// El nombre a la izquierda de cada fila (su borde izquierdo en rotulo_x, de ancho w): hasta el
// número, 12 px; por dentro de la píldora, 4; a r <= 163.
static bool lista_cabe(const TextosLista &tx, int filas, bool rivales, const lv_font_t &f,
                       double w) {
  const double num = s_numero_izquierda(tx);
  const Banda b = banda(f);
  for (int j = 0; j < filas; j++) {
    const FilaMesa fila = rivales ? mesa_fila_rival(filas, j) : mesa_fila(filas, j);
    const double y = tx.fila_cy[j];
    const double x0 = tx.rotulo_x + (b.izquierda < 0 ? b.izquierda : 0), x1 = tx.rotulo_x + w;
    const double y0 = y_arriba(f, y), y1 = y_abajo(f, y);
    if (num - x1 < LISTA_HUECO_MIN) return false;
    for (int i = 0; i < 4; i++) {
      const double x = i & 1 ? x1 : x0;
      const double yy = i & 2 ? y1 : y0;
      if (s_holgura_pildora(fila, x, yy) < LISTA_PILDORA_MARGEN) return false;
      if (std::hypot(x, yy) > LISTA_RADIO_MAX) return false;
    }
  }
  return true;
}

static void prueba_lista() {
  cabecera("LISTA: el nombre a la izquierda de cada fila (lista_textos().rotulo_x; numero \"444\")");
  for (int px : {24, 14}) {
    const lv_font_t &f = fuente(px);
    const Peor &p = peor(px);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      const TextosLista tx = lista_textos(n);
      const int h = s_hueco([&](double w) { return lista_cabe(tx, n, false, f, w); });
      fila("LISTA " + std::to_string(n) + ": \"" + p.nombre + "\"", px, p.ancho, h);
      comprobar_hueco(SitioNombre::Lista, px, n, h);
      // Paso 69: con 4, las filas suben (pegadas, de -98 a +110) sin cambiar de alto (52): el
      // hueco sigue en 50 (lo limita el número). El nombre de 7 letras más ancho no cabe, como
      // antes: va "Jn" (prueba_regla).
      if (n == 4) COMPROBAR(mesa_fila(4, 0).alto == 52 && h >= 50);
    }
    // Paso 69.5: en la pareja (las víctimas de quien ataca, r = n - 1 filas) van los mismos
    // nombres que en VIDAS (SitioNombre::Lista con n jugadores): su hueco tiene que caber también
    // ahí (el número, como en VIDAS, hasta "444": el daño de COMANDANTE no pasa de 99).
    for (int r = 1; r <= 3; r++) {
      const TextosLista tx = lista_textos_rivales(r);
      const int h = s_hueco([&](double w) { return lista_cabe(tx, r, true, f, w); });
      fila("LISTA pareja, " + std::to_string(r) + " victimas: \"" + p.nombre + "\"", px, p.ancho, h);
      comprobar_hueco(SitioNombre::Lista, px, r + 1, h);
    }
  }
  // Hasta el 69.4 se medía aquí la cabecera de la pareja ("NOMBRE / 444 VIDAS"): ya no está. La
  // píldora de quien ataca es la de VIDAS (prueba_pildora_lista) y el rótulo de encima,
  // prueba_pagina_mesa.
}

// --- FOCO: la geometría de prueba_pagina_foco ---
static constexpr double FOCO_RADIO_MAX = 165;   // el nombre de arriba (paso 69.6)

// Un texto centrado en x = 0 con su línea en yc, de ancho w: a r <= 165.
static bool foco_cabe(const lv_font_t &f, double yc, double w) {
  const double y0 = y_arriba(f, yc), y1 = y_abajo(f, yc);
  const double y = std::fmax(std::fabs(y0), std::fabs(y1));
  return std::hypot(w / 2, y) <= FOCO_RADIO_MAX;
}
static std::string s_mas_ancho(const lv_font_t &f, std::initializer_list<std::string> ts) {
  std::string m;
  for (const std::string &t : ts) {
    if (fuente_ancho(f, t.c_str()) > fuente_ancho(f, m.c_str())) m = t;
  }
  return m;
}

static void prueba_foco() {
  const lv_font_t &f24 = montserrat_texto_24;
  const Peor &p24 = peor(24);
  cabecera("FOCO: el nombre en lugar de \"JUGADOR n\"");
  const Peor &p14 = peor(14);
  // FOCO (paso 69.6): el nombre de arriba en la franja (y −112), a r <= 165, el mismo con 2, 3 y
  // 4; y el de cada tarjeta en la 14, en la de 72 px con 6 de aire a cada lado.
  {
    const int h = s_hueco([&](double w) { return foco_cabe(f24, MESA_FOCO_NOMBRE_DY, w); });
    fila("FOCO: \"" + p24.nombre + "\" (la franja, y -112)", 24, p24.ancho, h);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) comprobar_hueco(SitioNombre::Foco, 24, n, h);
    const int ht = MESA_TARJETA_ANCHO - 2 * 6;
    fila("FOCO: \"" + p14.nombre + "\" (cada tarjeta)", 14, p14.ancho, ht);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) comprobar_hueco(SitioNombre::Tarjeta, 14, n, ht);
    // "Jn" siempre cabe (la tarjeta sin nombres).
    for (const Idioma i : {Idioma::Es, Idioma::En}) {
      for (int j = 0; j < JUGADORES_MAX; j++) {
        char jn[FORMATO_JN_TAM];
        formato_jn(j, i, jn);
        COMPROBAR(fuente_ancho(montserrat_texto_14, jn) <= ht);
      }
    }
  }
  // El pie de un contador por rival en FOCO (paso 69.7) es solo el contador, sin nombres
  // ("COMANDANTE"; si pasa de PAGINA_FOCO_PIE_MAX, su etiqueta: prueba_pagina_foco).
}

// --- La píldora de la cabecera de LISTA (paso 69.4, ui/pagina_mesa) ---
// El nombre + " ATACA" / " ATTACKS", centrada en MESA_LISTA_PILDORA_CY, con
// MESA_LISTA_PILDORA_PAD a cada lado y las puntas redondas, a r <= MESA_LISTA_PILDORA_RADIO_MAX. El
// hueco del nombre es el del texto entero menos lo que va detrás en el idioma en que más ocupa
// (" ATTACKS"): el mismo en los dos idiomas y con 2, 3 y 4 (la píldora no cambia de sitio).
static void prueba_pildora_lista() {
  cabecera("LISTA: la pildora de la cabecera, \"NOMBRE ATACA\" (hoy \"Jn ATACA\" en la 20)");
  for (int px : {20, 14}) {
    const lv_font_t &f = fuente(px);
    const Peor &p = peor(px);
    const double rc = MESA_LISTA_PILDORA_ALTO / 2.0;
    auto cabe = [&](double w) {
      return std::hypot(w / 2 + MESA_LISTA_PILDORA_PAD - rc, MESA_LISTA_PILDORA_CY) + rc <=
             MESA_LISTA_PILDORA_RADIO_MAX;
    };
    int detras = 0;
    std::string mas_largo;
    for (const Idioma i : {Idioma::Es, Idioma::En}) {
      const std::string d = std::string(" ") + texto(Texto::Ataca, i);
      const int w = fuente_ancho(f, d.c_str());
      if (w > detras) {
        detras = w;
        mas_largo = d;
      }
    }
    const int h_texto = s_hueco(cabe);
    const int h = h_texto - detras;
    const std::string t = p.nombre + mas_largo;
    fila("LISTA: la pildora \"" + t + "\" (el nombre)", px, p.ancho, h);
    // Con el peor de la talla y lo de detrás, entero (con el kerning del espacio).
    if (p.ancho <= h) COMPROBAR(fuente_ancho(f, t.c_str()) <= h_texto);
    // "Jn" siempre cabe en la 20 (la que se usa sin nombres).
    for (const Idioma i : {Idioma::Es, Idioma::En}) {
      for (int j = 0; j < JUGADORES_MAX; j++) {
        char jn[FORMATO_JN_TAM];
        formato_jn(j, i, jn);
        const std::string x = std::string(jn) + " " + texto(Texto::Ataca, i);
        if (px == 20) COMPROBAR(fuente_ancho(f, x.c_str()) <= h_texto);
      }
    }
    for (const char *w7 : {"WWWWWWW ATACA", "WWWWWWW ATTACKS"}) {
      std::printf("  (la pildora con \"%s\" en la %d: %d px de texto; caben %d)\n", w7, px,
                  fuente_ancho(f, w7), h_texto);
    }
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      comprobar_hueco(SitioNombre::PildoraLista, px, n, h);
    }
  }
}

// --- El selector a pantalla completa (paso 69.3, ui/selector) ---
// Cada texto, centrado en su círculo (subido SELECTOR_TEXTO_DY_20 o _14), con su caja (la banda
// de la fuente, con la cola de la 'Q') dentro del círculo a 3 px del borde de elegida.
static void prueba_selector() {
  cabecera("SELECTOR: el nombre dentro de cada circulo (hoy \"Jn\" en la 20)");
  const double r = SELECTOR_LADO / 2.0 - SELECTOR_BORDE_ELEGIDA - 3;
  for (int px : {20, 14}) {
    const lv_font_t &f = fuente(px);
    const Peor &p = peor(px);
    const double dy = px == 14 ? SELECTOR_TEXTO_DY_14 : SELECTOR_TEXTO_DY_20;
    auto cabe = [&](double w) {
      for (const double y : {y_arriba(f, dy), y_abajo(f, dy)}) {
        if (std::hypot(w / 2, y) > r) return false;
      }
      return true;
    };
    const int h = s_hueco(cabe);
    fila("SELECTOR: \"" + p.nombre + "\"", px, p.ancho, h);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) comprobar_hueco(SitioNombre::Selector, px, n, h);
  }
}

// --- QUIÉN EMPIEZA: la ruleta (ui/ruleta; paso 74.6) ---
// El nombre en su ficha (un círculo de r RULETA_FICHA_RADIO con su borde y 3 px de aire; el mismo
// con 2, 3 y 4: las fichas no cambian de tamaño) y, el del elegido, en el disco del centro
// (r RULETA_DISCO_RADIO, su borde y 3 px de aire), a la altura del nombre con y sin "T1".
static void prueba_ruleta() {
  cabecera("QUIEN EMPIEZA: el nombre en su ficha (r 40; hoy \"Jn\" en la 24)");
  const double r_ficha = RULETA_FICHA_RADIO - RULETA_FICHA_BORDE - 3;
  for (int px : {24, 14}) {
    const lv_font_t &f = fuente(px);
    const Peor &p = peor(px);
    auto cabe = [&](double w) {
      for (const double y : {y_arriba(f, 0), y_abajo(f, 0)}) {
        if (std::hypot(w / 2, y) > r_ficha) return false;
      }
      return true;
    };
    const int h = s_hueco(cabe);
    fila("FICHA: \"" + p.nombre + "\"", px, p.ancho, h);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      comprobar_hueco(SitioNombre::Ficha, px, n, h);
    }
  }
  cabecera("QUIEN EMPIEZA: el nombre del elegido en el disco (r 92; hoy \"Jn\" en la 40)");
  const double r_disco = RULETA_DISCO_RADIO - RULETA_DISCO_BORDE - 3;
  for (int px : {40, 32, 24}) {
    const lv_font_t &f = fuente(px);
    const Peor &p = peor(px);
    auto cabe = [&](double w) {
      for (const double dy : {static_cast<double>(RULETA_DISCO_NOMBRE_DY),
                              static_cast<double>(RULETA_DISCO_NOMBRE_DY_SOLO)}) {
        for (const double y : {y_arriba(f, dy), y_abajo(f, dy)}) {
          if (std::hypot(w / 2, y) > r_disco) return false;
        }
      }
      return true;
    };
    const int h = s_hueco(cabe);
    fila("DISCO: \"" + p.nombre + "\"", px, p.ancho, h);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      comprobar_hueco(SitioNombre::CentroRuleta, px, n, h);
    }
  }
  // Lo demás del disco, con y sin "T1": el rótulo (la 14, EMPIEZA / LE TOCA, en los dos idiomas)
  // y el turno (la 20), dentro del círculo y sin pisar el nombre (la 40, la que más alto es).
  const lv_font_t &f14 = montserrat_texto_14, &f20 = montserrat_texto_20, &f40 = montserrat_texto_40;
  for (const Idioma i : {Idioma::Es, Idioma::En}) {
    for (Texto t : {Texto::FilaEmpieza, Texto::SorteoLeToca}) {
      const int w = fuente_ancho(f14, texto(t, i));
      for (const int dy : {RULETA_DISCO_ROTULO_DY, RULETA_DISCO_ROTULO_DY_SOLO}) {
        COMPROBAR(std::hypot(w / 2.0, std::fmax(std::fabs(y_arriba(f14, dy)),
                                                std::fabs(y_abajo(f14, dy)))) <= r_disco);
      }
    }
  }
  COMPROBAR(y_abajo(f14, RULETA_DISCO_ROTULO_DY) < y_arriba(f40, RULETA_DISCO_NOMBRE_DY));
  COMPROBAR(y_abajo(f14, RULETA_DISCO_ROTULO_DY_SOLO) < y_arriba(f40, RULETA_DISCO_NOMBRE_DY_SOLO));
  COMPROBAR(y_abajo(f40, RULETA_DISCO_NOMBRE_DY) < y_arriba(f20, RULETA_DISCO_TURNO_DY));
  const int w_t = fuente_ancho(f20, "T1");
  COMPROBAR(std::hypot(w_t / 2.0, std::fmax(std::fabs(y_arriba(f20, RULETA_DISCO_TURNO_DY)),
                                            std::fabs(y_abajo(f20, RULETA_DISCO_TURNO_DY)))) <=
            r_disco);
}

// --- El fin, TURNO ATRÁS e HISTORIAL ---
static void prueba_fin_historial() {
  cabecera("FIN, TURNO ATRAS e HISTORIAL");
  // El fin: "JUGADOR n" en la 32, en los 280 de la página (prueba_textos).
  fila("FIN: \"" + peor(32).nombre + "\" (en lugar de \"JUGADOR n\")", 32, peor(32).ancho, 280);
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) comprobar_hueco(SitioNombre::Fin, 32, n, 280);
  // TURNO ATRÁS (paso 59/60): "A J2 · 999 CAMBIOS" en la 24, en los 280 de los subtítulos.
  std::string sub;
  for (const Idioma i : {Idioma::Es, Idioma::En}) {
    const std::string t = std::string(texto(Texto::SorteoHasta, i)) + " " + peor(24).nombre +
                          " \xC2\xB7 999 " + texto(Texto::Cambios, i);
    sub = s_mas_ancho(montserrat_texto_24, {sub, t});
  }
  fila("TURNO ATRAS: \"" + sub + "\"", 24, fuente_ancho(montserrat_texto_24, sub.c_str()), 280);
  // HISTORIAL (prueba_cabe de prueba_pagina_historial): la fila acaba a r <= 166 a la altura de
  // la de arriba o abajo del todo (y ±88, con media línea de la 14: 96).
  const double x_max = std::sqrt(166.0 * 166.0 - 96.0 * 96.0);
  // Las filas de un jugador ("TURNO DE J3", "J4 FUERA"…) empiezan en HISTORIAL_TEXTO_X.
  std::string larga;
  for (const Idioma i : {Idioma::Es, Idioma::En}) {
    for (Texto t : {Texto::FilaTurno, Texto::FilaEmpieza, Texto::FilaFuera, Texto::FilaVuelve,
                    Texto::FilaGana}) {
      const std::string s = texto_jugador_delante(t, i)
                                ? peor(14).nombre + " " + texto(t, i)
                                : std::string(texto(t, i)) + " " + peor(14).nombre;
      larga = s_mas_ancho(montserrat_texto_14, {larga, s});
    }
  }
  fila("HISTORIAL: \"" + larga + "\"", 14, fuente_ancho(montserrat_texto_14, larga.c_str()),
       static_cast<int>(x_max - HISTORIAL_TEXTO_X));
  // Paso 62: el tope de la fila de PASAR con nombre (pagina_historial.h) no pasa de lo medido.
  COMPROBAR(HISTORIAL_TURNO_NOMBRE_MAX <= static_cast<int>(x_max - HISTORIAL_TEXTO_X));
  // Un cambio por rival: el cambio más largo ("−1098", la 24) desde HISTORIAL_NUMERO_X, el hueco
  // y "CMDR > NOMBRE · -99" (la 14); con la etiqueta más ancha que deja el editor (106 px), peor.
  const int x0 = HISTORIAL_NUMERO_X + fuente_ancho(montserrat_texto_24, "\xE2\x88\x92" "1098") +
                 HISTORIAL_DETALLE_HUECO;
  const std::string det = std::string("CMDR > ") + peor(14).nombre + " \xC2\xB7 -99";
  fila("HISTORIAL: \"" + det + "\"", 14, fuente_ancho(montserrat_texto_14, det.c_str()),
       static_cast<int>(x_max - x0));
  const std::string resto = std::string(" > ") + peor(14).nombre + " \xC2\xB7 -99";
  fila("HISTORIAL: \"<etiqueta de 106 px>" + resto + "\"", 14,
       TOPE_14 + fuente_ancho(montserrat_texto_14, resto.c_str()), static_cast<int>(x_max - x0));
  // Los búferes de hoy (para el plan): "Jn" en FORMATO_JN_TAM y los trozos del historial.
  std::printf("  (bufferes de hoy: FORMATO_JN_TAM %zu, HISTORIAL_TROZO_TAM %zu, FORMATO_ROTULO_TAM %zu"
              "; el nombre pide %d + 1)\n", FORMATO_JN_TAM,
              HISTORIAL_TROZO_TAM, FORMATO_ROTULO_TAM, NOMBRE_MAX);
}

// --- La regla "todos o ninguno" (paso 62, ui/nombre_jugador) con las fuentes de verdad ---
static int s_ancho(const char *t, int talla) { return fuente_ancho(fuente(talla), t); }

static ConfigPartida s_con(int n, std::initializer_list<const char *> nombres) {
  ConfigPartida c = magic_commander();
  c.jugadores = n;
  int j = 0;
  for (const char *x : nombres) nombre_copiar(c.nombres[j++], x);
  return config_normalizada_comun(c);
}

static void prueba_regla() {
  cabecera("LA REGLA: que talla elige cada vista con nombres reales (0 = \"Jn\")");
  // Sin nombres, o sin medir: ninguno.
  COMPROBAR(nombres_vista(s_con(4, {}), SitioNombre::Frente, s_ancho).talla == 0);
  COMPROBAR(nombres_vista(s_con(4, {"ANA"}), SitioNombre::Frente, nullptr).talla == 0);
  // Cortos: en la talla propia; uno sin nombre no obliga a los demás.
  NombresVista v = nombres_vista(s_con(4, {"ANA", "", "LUIS"}), SitioNombre::Frente, s_ancho);
  COMPROBAR(v.talla == 24 && v.con_nombre(0) && !v.con_nombre(1) && v.con_nombre(2));
  COMPROBAR(igual(v.nombre[2], "LUIS"));
  // MARTINA (117 en la 24) no cabe en FRENTE con 3 o 4 (94, 95): todos a la 14 (66).
  v = nombres_vista(s_con(3, {"ANA", "MARTINA", "LUIS"}), SitioNombre::Frente, s_ancho);
  COMPROBAR(v.talla == 14 && v.con_nombre(0) && v.con_nombre(1));
  // Con 2 cabe en la 24 (118).
  COMPROBAR(nombres_vista(s_con(2, {"ANA", "MARTINA"}), SitioNombre::Frente, s_ancho).talla == 24);
  // El peor de la 14 no cabe en FRENTE con 3 (94): todos "Jn".
  v = nombres_vista(s_con(3, {"ANA", "WWWWWWG"}), SitioNombre::Frente, s_ancho);
  COMPROBAR(v.talla == 0 && !v.con_nombre(0));
  // LISTA (49/60/50): ANA (31 en la 14, 56 en la 24) va en la 14 con 2; MARTA (51) en la 14 con
  // 3 (60), no con 2 ni 4.
  COMPROBAR(nombres_vista(s_con(2, {"ANA"}), SitioNombre::Lista, s_ancho).talla == 14);
  COMPROBAR(nombres_vista(s_con(3, {"ANA", "MARTA"}), SitioNombre::Lista, s_ancho).talla == 14);
  COMPROBAR(nombres_vista(s_con(4, {"ANA", "MARTA"}), SitioNombre::Lista, s_ancho).talla == 0);
  COMPROBAR(nombres_vista(s_con(4, {"J", "LU"}), SitioNombre::Lista, s_ancho).talla == 24);
  // FOCO y el fin: el peor siempre cabe (FOCO, desde el paso 69.6, también con 3); en las
  // tarjetas de FOCO, ANA sí y el peor de la 14, no.
  const std::string w24 = peor(24).nombre, w32 = peor(32).nombre;
  COMPROBAR(nombres_vista(s_con(4, {w24.c_str()}), SitioNombre::Foco, s_ancho).talla == 24);
  COMPROBAR(nombres_vista(s_con(3, {w24.c_str()}), SitioNombre::Foco, s_ancho).talla == 24);
  COMPROBAR(nombres_vista(s_con(3, {"ANA", "LUIS"}), SitioNombre::Tarjeta, s_ancho).talla == 14);
  COMPROBAR(nombres_vista(s_con(3, {peor(14).nombre.c_str()}), SitioNombre::Tarjeta, s_ancho).talla == 0);
  COMPROBAR(nombres_vista(s_con(3, {"ROBERTO"}), SitioNombre::Foco, s_ancho).talla == 24);
  COMPROBAR(nombres_vista(s_con(4, {w32.c_str()}), SitioNombre::Fin, s_ancho).talla == 32);
  const std::string w20 = peor(20).nombre;
  // El selector (paso 69.3): ANA en la 20; MARTA (74 en la 20) justo; ROBERTO, en la 14 o "Jn".
  COMPROBAR(nombres_vista(s_con(4, {"ANA", "LUIS"}), SitioNombre::Selector, s_ancho).talla == 20);
  // La píldora de LISTA (paso 69.4): ANA y LUIS en la 20; el peor de la 20, en la 14.
  COMPROBAR(nombres_vista(s_con(4, {"ANA", "LUIS"}), SitioNombre::PildoraLista, s_ancho).talla == 20);
  COMPROBAR(nombres_vista(s_con(4, {w20.c_str()}), SitioNombre::PildoraLista, s_ancho).talla == 14);
  // La ruleta (paso 74.6): en la ficha, la 24 o la 14; en el disco, la 40, 32 o 24.
  COMPROBAR(nombres_vista(s_con(2, {"ANA", "LU"}), SitioNombre::Ficha, s_ancho).talla == 24);
  COMPROBAR(nombres_vista(s_con(2, {"MARTA"}), SitioNombre::Ficha, s_ancho).talla == 14);
  COMPROBAR(nombres_vista(s_con(2, {"MARTINA"}), SitioNombre::Ficha, s_ancho).talla == 0);   // 66 > 64
  COMPROBAR(nombres_vista(s_con(2, {"ANA", "LU"}), SitioNombre::CentroRuleta, s_ancho).talla == 40);
  COMPROBAR(nombres_vista(s_con(2, {"MARTINA"}), SitioNombre::CentroRuleta, s_ancho).talla == 32);
  // MESA con 4 (24: 70; 14: 83): ANA en la 24, MARTA en la 14 (51), ROBERTO (72), también.
  COMPROBAR(nombres_vista(s_con(4, {"ANA"}), SitioNombre::Mesa, s_ancho).talla == 24);
  COMPROBAR(nombres_vista(s_con(4, {"ANA", "MARTA"}), SitioNombre::Mesa, s_ancho).talla == 14);
  COMPROBAR(nombres_vista(s_con(4, {"ROBERTO"}), SitioNombre::DosYDos, s_ancho).talla == 0);
  // Las tallas de cada sitio, de mayor a menor.
  for (SitioNombre s : {SitioNombre::Frente, SitioNombre::Lista,
                        SitioNombre::Foco, SitioNombre::Fin, SitioNombre::Mesa,
                        SitioNombre::DosYDos, SitioNombre::Ficha, SitioNombre::CentroRuleta,
                        SitioNombre::Selector, SitioNombre::PildoraLista, SitioNombre::Tarjeta}) {
    int t[4];
    const int k = nombre_tallas(s, t);
    COMPROBAR(k >= 1 && k <= 4);
    for (int i = 1; i < k; i++) COMPROBAR(t[i] < t[i - 1]);
    COMPROBAR(nombre_hueco(s, 99, 3) == 0 && nombre_hueco(s, t[0], 5) == 0);
  }
  std::printf("  (%d huecos de ui/nombre_jugador comprobados contra lo medido)\n", s_huecos_vistos);
}

// Paso 70.8: el hueco de los nombres frente a las marcas de LISTA (informativo): con el nombre más
// ancho que cabe ("todos o ninguno", 7 "W" en la 14) y con "Jn", cuántas marcas caben detrás antes
// del número más ancho. Con los nombres largos, ninguna: la fila sigue siendo del nombre y del
// número; la marca la dicen la mesa y FOCO.
static int s_ancho_marcas(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : montserrat_texto_24, t);
}

static void prueba_marcas_lista() {
  const DefinicionJuego &d = juego_magic();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (const char *nombre : {"", "WWWWWWW", "ANA"}) {
      ConfigPartida c = config_normalizada(d, magic_commander());
      c.jugadores = n;
      c.disposicion = Disposicion::Lista;
      for (int j = 0; j < n; j++) nombre_copiar(c.nombres[j], nombre);
      if (nombre[0] != '\0') {
        static const char *const otros[] = {"", "BEA", "CAL", "DANI"};
        for (int j = 1; j < n; j++) nombre_copiar(c.nombres[j], otros[j]);
      }
      c = config_normalizada(d, c);
      const Partida p(d, c);
      const Navegacion nav(d, c);
      EstadoMarcadores e;
      marcadores_reiniciar(d, e);
      marcadores_pasar(d, e, 0, 0);
      marcadores_pasar(d, e, 1, 0);
      marcadores_alternar(d, e, 3, 0);
      PaginaMesa x = pagina_mesa(p, nav, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{},
                                 s_ancho_marcas);
      pagina_mesa_poner_marcas(x, p, e, s_ancho_marcas);
      COMPROBAR(x.marcas_lista[0].n >= 0 && x.marcas_lista[0].n <= 3);
      std::printf("prueba_medidas_nombres: LISTA con %d, \"%s\": %d de 3 marcas detrás\n", n,
                  x.sectores[0].rotulo, x.marcas_lista[0].n);
    }
  }
}

int main() {
  prueba_marcas_lista();
  prueba_busqueda();
  prueba_frente();
  prueba_mesa();
  prueba_lista();
  prueba_foco();
  prueba_ruleta();
  prueba_selector();
  prueba_pildora_lista();
  prueba_fin_historial();
  prueba_regla();
  std::printf("\nprueba_medidas_nombres: %d sitios medidos, %d donde el peor no cabe (informativo)\n",
              s_filas, s_no_caben);
  return comprobar_resumen("prueba_medidas_nombres");
}
