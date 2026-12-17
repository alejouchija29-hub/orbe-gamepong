// pose_mesa.cpp — Dónde va cada imagen de los textos de MESA (ver pose_mesa.h), sin LVGL.

#include "pose_mesa.h"

#include <math.h>
#include <string.h>

#include "../recursos/mesa/mesa_medidas.h"
#include "formato_contador.h"
#include "mesa.h"

static_assert(POSE_MESA_CIFRAS == 3, "un número de vidas tiene hasta 3 glifos");
static_assert(MESA_GLIFOS_VISTAS == JUGADORES_MAX - MESA_JUGADORES_MIN + 1,
              "una vista de mesa_medidas.h por número de jugadores");
static_assert(FORMATO_CAMBIO_MAX <= 999 && POSE_CAPSULA_GLIFOS == 4,
              "el cambio acumulado cabe en el signo y 3 cifras");
static_assert(MESA_CAPSULA_N == 12, "'+', el menos y las 10 cifras");
static_assert(MESA_GLIFOS_IDIOMAS == IDIOMAS,
              "unas imágenes de \"Jn\" por idioma (regenerar con el script)");

int pose_mesa_idioma(Idioma idioma) {
  const int i = static_cast<int>(idioma);
  return i >= 0 && i < MESA_GLIFOS_IDIOMAS ? i : static_cast<int>(IDIOMA_DEFECTO);
}

namespace {

constexpr int s_subpixel = 16;   // las medidas de mesa_medidas.h van en 1/16 px
constexpr double s_pi = 3.14159265358979323846;

// El alto de la banda de los dígitos de cada vista (1/16 px).
constexpr int s_alto_banda[MESA_GLIFOS_VISTAS] = {
  MESA_GLIFOS_ALTO_2, MESA_GLIFOS_ALTO_3, MESA_GLIFOS_ALTO_4,
};

// El glifo de c (0 el '-', 1..10 los '0'..'9'), o -1 si no es de los glifos.
int s_glifo(char c) {
  if (c == '-') return 0;
  if (c >= '0' && c <= '9') return 1 + (c - '0');
  return -1;
}

// La mitad de a + b (1/16 px) redondeada hacia arriba a px, más el hueco: lo que se
// aparta del número (v = 0) el centro de un texto de alto b, con el número de alto a.
int s_apartado(int a, int b) {
  return (a + b + 2 * s_subpixel - 1) / (2 * s_subpixel) + POSE_MESA_HUECO;
}

// Una pieza en la referencia (u, v) del marco del texto (px), girada giro grados y
// llevada al asiento (cx, cy), con el (dx, dy) de su caja.
struct Marco {
  double cx, cy, c, s;
  PiezaMesa pieza(int imagen, double u, double v, const int16_t *caja) const {
    PiezaMesa p;
    p.visible = true;
    p.imagen = imagen;
    p.x = static_cast<int>(lround(cx + u * c - v * s)) + caja[2];
    p.y = static_cast<int>(lround(cy + u * s + v * c)) + caja[3];
    return p;
  }
};

}   // namespace

// El juego de glifos del número de MESA con n jugadores (vista v) que tiene el giro giro:
// el de su primer jugador con ese giro, o -1 si ninguno (en DOS Y DOS con 4: J1 para 0° y J3
// para 180°).
static int s_juego_con_giro(int v, int giro) {
  for (int k = 0; k < MESA_GLIFOS_JUGADORES; k++) {
    if (mesa_glifos_giro[v][k] == giro) return k;
  }
  return -1;
}

PoseSectorMesa pose_mesa(int jugadores, int j, const char *numero, Idioma idioma,
                         const EtiquetaMesa *etiqueta) {
  return pose_mesa_en(Disposicion::Alrededor, jugadores, j, numero, idioma, etiqueta);
}

PoseSectorMesa pose_mesa_en(Disposicion d, int jugadores, int j, const char *numero,
                            Idioma idioma, const EtiquetaMesa *etiqueta,
                            const EtiquetaMesa *nombre) {
  const int idi = pose_mesa_idioma(idioma);
  PoseSectorMesa pose{};   // todo sin ver
  const int n = jugadores < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
              : (jugadores > JUGADORES_MAX ? JUGADORES_MAX : jugadores);
  if (j < 0 || j >= n) return pose;
  const int v = n - MESA_JUGADORES_MIN;
  // DOS Y DOS con 4 (paso 51): sus asientos y giros, los números de MESA 4 de ese giro y
  // sus "Jn". Con 2 y 3 (y cualquier otra disposición), MESA.
  const bool dos = mesa_cuadrada(d, n);
  const AsientoMesa a = mesa_asiento(dos ? Disposicion::DosYDos : Disposicion::Alrededor, n, j);
  const int giro = dos ? mesa_glifos_giro_dos[j] : mesa_glifos_giro[v][j];
  const int juego = dos ? s_juego_con_giro(v, giro) : j;
  if (juego < 0) return pose;   // no debería pasar: lo comprueba prueba_pose_mesa
  pose.vista = v;
  pose.juego = juego;
  pose.rotulo_dos = dos;
  const int16_t *rotulo_caja = dos ? mesa_rotulos_caja_dos[idi][j] : mesa_rotulos_caja[idi][v][j];
  const double rad = giro * s_pi / 180.0;
  const Marco m{static_cast<double>(a.cx), static_cast<double>(a.cy), cos(rad), sin(rad)};
  const int alto = s_alto_banda[v];

  // El número: los glifos, sus plumas (1/16 px) y su centro de tinta.
  int glifos[POSE_MESA_CIFRAS];
  int cuantos = 0;
  bool valido = numero != nullptr;
  for (const char *c = numero; valido && *c != '\0'; c++) {
    const int g = s_glifo(*c);
    if (g < 0 || cuantos == POSE_MESA_CIFRAS) valido = false;
    else glifos[cuantos++] = g;
  }
  if (valido && cuantos > 0) {
    int plumas[POSE_MESA_CIFRAS];
    plumas[0] = 0;
    for (int i = 1; i < cuantos; i++) {
      const int antes = glifos[i - 1];
      plumas[i] = plumas[i - 1] + mesa_glifos_avance[v][antes] +
                  mesa_glifos_kern[v][antes][glifos[i]];
    }
    const int izquierda = plumas[0] + mesa_glifos_tinta[v][glifos[0]][0];
    const int derecha = plumas[cuantos - 1] + mesa_glifos_tinta[v][glifos[cuantos - 1]][1];
    // El doble del centro, para no perder la media unidad.
    const int centro2 = izquierda + derecha;
    for (int i = 0; i < cuantos; i++) {
      const int g = glifos[i];
      const int u2 = 2 * plumas[i] + mesa_glifos_avance[v][g] - centro2;
      const double u = u2 / (2.0 * s_subpixel);
      pose.numero[i] = m.pieza(g, u, 0.0, mesa_glifos_caja[v][juego][g]);
    }
  }

  // "Jn", por encima.
  const int rotulo_v = -s_apartado(alto, mesa_rotulos_tinta[idi][j][1]);
  pose.rotulo = m.pieza(j, 0.0, rotulo_v, rotulo_caja);
  // Paso 62: el nombre, con la imagen de su giro (si la hay), en el mismo sitio según su tinta.
  if (nombre != nullptr && nombre->hay) {
    for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
      if (mesa_capsula_giro[k] != giro) continue;
      const ImagenEtiquetaMesa &im = nombre->giros[k];
      if (im.pixeles == nullptr || im.caja[0] <= 0 || im.caja[1] <= 0) break;
      pose.rotulo = m.pieza(k, 0.0, -s_apartado(alto, nombre->tinta[1]), im.caja);
      pose.rotulo_nombre = true;
      break;
    }
  }

  // La etiqueta ("VIDAS"), por debajo, con la imagen de su giro.
  if (etiqueta != nullptr && etiqueta->hay) {
    for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
      if (mesa_capsula_giro[k] != giro) continue;
      const ImagenEtiquetaMesa &im = etiqueta->giros[k];
      if (im.caja[0] <= 0 || im.caja[1] <= 0) break;
      const int etiqueta_v = s_apartado(alto, etiqueta->tinta[1]);
      // Las cuatro esquinas de su referencia (la tinta con lados pares), giradas y en su
      // sitio, a POSE_MESA_RADIO_MAX o menos del centro; si no, no se ve (paso 55, ver arriba).
      const double mw = etiqueta->tinta[0] / (2.0 * s_subpixel);
      const double mh = etiqueta->tinta[1] / (2.0 * s_subpixel);
      bool cabe = true;
      for (int e = 0; e < 4 && cabe; e++) {
        const double u = e & 1 ? mw : -mw;
        const double w = etiqueta_v + (e & 2 ? mh : -mh);
        const double x = m.cx + u * m.c - w * m.s;
        const double y = m.cy + u * m.s + w * m.c;
        cabe = x * x + y * y <= static_cast<double>(POSE_MESA_RADIO_MAX) * POSE_MESA_RADIO_MAX;
      }
      if (!cabe) break;
      // En DOS Y DOS con 4, a lo ancho: su tinta, a POSE_MESA_RAYA_MARGEN o más del eje de la
      // raya vertical (en x = 0); si no, no se ve (decisión D9 del paso 51). Por fuera queda
      // sitio de sobra (el borde del cristal está más lejos que la raya).
      if (dos) {
        const int cx = a.cx < 0 ? -a.cx : a.cx;
        if (etiqueta->tinta[0] > 2 * (cx - POSE_MESA_RAYA_MARGEN) * s_subpixel) break;
      }
      pose.etiqueta = m.pieza(k, 0.0, etiqueta_v, im.caja);
      break;
    }
  }
  return pose;
}

// La cápsula con el texto cambio, con el giro giro (grados) y su centro en (cx, cy).
static PoseCapsulaMesa s_capsula(int giro, int cx, int cy, const char *cambio) {
  PoseCapsulaMesa pose{};   // todo sin ver
  if (cambio == nullptr) return pose;

  // El signo y de 1 a 3 cifras.
  int glifos[POSE_CAPSULA_GLIFOS];
  int cuantos = 0;
  const char *c = cambio;
  const size_t menos = strlen(FORMATO_MENOS);
  if (*c == '+') {
    glifos[cuantos++] = 0;
    c++;
  } else if (strncmp(c, FORMATO_MENOS, menos) == 0) {
    glifos[cuantos++] = 1;
    c += menos;
  } else {
    return pose;
  }
  for (; *c != '\0'; c++) {
    if (*c < '0' || *c > '9' || cuantos == POSE_CAPSULA_GLIFOS) return pose;
    glifos[cuantos++] = 2 + (*c - '0');
  }
  if (cuantos < 2) return pose;

  int k = -1;
  for (int i = 0; i < MESA_GLIFOS_GIROS; i++) {
    if (mesa_capsula_giro[i] == giro) k = i;
  }
  if (k < 0) return pose;

  // Las plumas (1/16 px) y el ancho del texto, de pluma a fin del último avance.
  int plumas[POSE_CAPSULA_GLIFOS];
  plumas[0] = 0;
  for (int i = 1; i < cuantos; i++) {
    plumas[i] = plumas[i - 1] + mesa_capsula_avance[glifos[i - 1]] +
                mesa_capsula_kern[glifos[i - 1]][glifos[i]];
  }
  const int ancho = plumas[cuantos - 1] + mesa_capsula_avance[glifos[cuantos - 1]];

  const double rad = giro * s_pi / 180.0;
  const Marco m{static_cast<double>(cx), static_cast<double>(cy), cos(rad), sin(rad)};
  for (int i = 0; i < cuantos; i++) {
    const int g = glifos[i];
    const double u = (2 * plumas[i] + mesa_capsula_avance[g] - ancho) / (2.0 * s_subpixel);
    pose.glifos[i] = m.pieza(g, u, 0.0, mesa_capsula_caja[k][g]);
  }

  // La línea: su largo total es el del texto más el margen a cada lado, y las puntas
  // redondas (medio trazo a cada lado) ya están contadas en él.
  const double largo = static_cast<double>(ancho) / s_subpixel + 2 * FORMATO_CAPSULA_PAD -
                       POSE_CAPSULA_TRAZO;
  pose.hx = static_cast<int>(lround(largo / 2 * m.c));
  pose.hy = static_cast<int>(lround(largo / 2 * m.s));
  pose.cx = cx;
  pose.cy = cy;
  pose.giro = k;
  pose.visible = true;
  return pose;
}

PoseCapsulaMesa pose_capsula_en(Disposicion d, int jugadores, int j, const char *cambio) {
  const int n = jugadores < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
              : (jugadores > JUGADORES_MAX ? JUGADORES_MAX : jugadores);
  if (j < 0 || j >= n) return PoseCapsulaMesa{};
  // En el sitio de la etiqueta (paso 54, R7; en DOS Y DOS con 4, desde el 51): hacia fuera
  // (v > 0) del número, girado con sus textos. La mesa, como pose_mesa_en().
  const bool dos = mesa_cuadrada(d, n);
  const int vista = n - MESA_JUGADORES_MIN;
  const AsientoMesa a = mesa_asiento(dos ? Disposicion::DosYDos : Disposicion::Alrededor, n, j);
  const int giro = dos ? mesa_glifos_giro_dos[j] : mesa_glifos_giro[vista][j];
  const int v = s_apartado(s_alto_banda[vista], MESA_CAPSULA_ALTO);
  const double rad = giro * s_pi / 180.0;
  const int cx = a.cx - static_cast<int>(lround(v * sin(rad)));
  const int cy = a.cy + static_cast<int>(lround(v * cos(rad)));
  return s_capsula(giro, cx, cy, cambio);
}
