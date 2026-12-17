// radial.cpp — El menú radial (paso 57): sus opciones, dónde va cada una y el toque.

#include "radial.h"

#include <math.h>

#include "mesa.h"

static_assert(RADIAL_ICONO_R + RADIAL_MARCA_R <= MESA_RADIO_CRISTAL - 14,
              "la marca, dentro del cristal (y por dentro del anillo de mantener)");
static_assert(RADIAL_ICONO_R - RADIAL_MARCA_R >= RADIAL_CENTRO_TOQUE + 4,
              "la marca, lejos del toque del centro");
static_assert(RADIAL_CENTRO_R + RADIAL_CENTRO_BORDE <= RADIAL_CENTRO_TOQUE,
              "el toque del centro cubre el disco entero");

static constexpr double s_pi = 3.14159265358979323846;

ListaRadial radial_opciones(const DefinicionJuego &def, const ConfigPartida &c, bool scrolls) {
  ListaRadial l;
  const ConfigPartida n = config_normalizada(def, c);
  const int p = juego_principal(def);
  const int contadores = def.n_contadores < CONTADORES_MAX ? def.n_contadores : CONTADORES_MAX;
  // Los contadores y los marcadores, como mucho JUEGO_RADIAL_HUECOS: los fijos caben siempre.
  const int huecos = RADIAL_OPCIONES_MAX - RADIAL_ATAJOS_FIJOS;
  // Primero el principal (con "order", lo es el primero: ReglaJuego::OrdenIds) y luego los demás
  // contadores y marcadores activos en el orden común (paso 70.1, juego_orden: sin "order", los
  // contadores en el orden de la rejilla y luego los marcadores). Un marcador inactivo (sin
  // elegir en FORMATO, config_marcador_activo) no sale.
  // Paso 72.2: con un solo contador activo (el principal) no sale su icono: no hay a dónde
  // cambiar, y la partida ya lo enseña.
  int activos = 0;
  for (int i = 0; i < contadores; i++) {
    if (config_contador_activo(def, n, i)) activos++;
  }
  const bool con_contadores = activos > 1;
  if (con_contadores && p >= 0 && p < contadores && config_contador_activo(def, n, p)) {
    l.op[l.n++] = {TipoOpcionRadial::Contador, p, -1};
    l.contadores++;
  }
  ElementoJuego orden[JUEGO_ORDEN_MAX];
  const int n_orden = juego_orden(def, orden);
  for (int k = 0; k < n_orden && l.n < huecos; k++) {
    const ElementoJuego &e = orden[k];
    if (e.tipo == TipoElemento::Contador) {
      if (!con_contadores || e.indice == p || e.indice < 0 || e.indice >= contadores ||
          !config_contador_activo(def, n, e.indice)) {
        continue;
      }
      l.op[l.n++] = {TipoOpcionRadial::Contador, e.indice, -1};
      l.contadores++;
    } else if (config_marcador_activo(def, n, e.indice)) {
      l.op[l.n++] = {TipoOpcionRadial::Marcador, -1, e.indice};
      l.marcadores++;
    }
  }
  if (n.turnos) l.op[l.n++] = {TipoOpcionRadial::Pasar, -1, -1};   // paso 59
  l.op[l.n++] = {TipoOpcionRadial::Dado, -1, -1};
  // AL AZAR sortea quién empieza: con 1 jugador (paso 85.3) no hay a quién.
  if (n.jugadores >= MESA_JUGADORES_MIN) l.op[l.n++] = {TipoOpcionRadial::AlAzar, -1, -1};
  if (scrolls) l.op[l.n++] = {TipoOpcionRadial::Scrolls, -1, -1};   // paso 80
  l.op[l.n++] = {TipoOpcionRadial::Menu, -1, -1};
  return l;
}

int radial_inicial(const ListaRadial &l, const Navegacion &nav) {
  for (int k = 0; k < l.n; k++) {
    if (l.op[k].tipo == TipoOpcionRadial::Pasar) return k;
  }
  // Con "order" (paso 70.1) los contadores ya no van todos seguidos: se busca en toda la lista.
  const int c = nav.contador().indice;
  for (int k = 0; k < l.n; k++) {
    if (l.op[k].tipo == TipoOpcionRadial::Contador && l.op[k].contador == c) return k;
  }
  // Paso 72.2: sin PASAR ni contador (Catán sin TURNOS, o con un solo contador), el DADO.
  for (int k = 0; k < l.n; k++) {
    if (l.op[k].tipo == TipoOpcionRadial::Dado) return k;
  }
  return 0;
}

// Un solo anillo (paso 70): la opción k de n, en 270° + k·360/n (la primera arriba, -90°, y
// en el sentido de las agujas). Solo depende de k y de n (ver radial.h).
int radial_angulo_d(const ListaRadial &l, int k) {
  if (k < 0 || k >= l.n || k >= RADIAL_OPCIONES_MAX) return -1;
  return (2700 + k * 3600 / l.n) % 3600;
}

PuntoRadial radial_posicion(const ListaRadial &l, int k) {
  const int a = radial_angulo_d(l, k);
  if (a < 0) return {0, 0};
  const double r = a / 10.0 * s_pi / 180.0;
  return {static_cast<int>(lround(RADIAL_ICONO_R * cos(r))),
          static_cast<int>(lround(RADIAL_ICONO_R * sin(r)))};
}

int radial_toque(const ListaRadial &l, int x, int y) {
  const long r2 = static_cast<long>(x) * x + static_cast<long>(y) * y;
  if (r2 < static_cast<long>(RADIAL_CENTRO_TOQUE) * RADIAL_CENTRO_TOQUE) return RADIAL_CENTRO;
  if (r2 < static_cast<long>(RADIAL_ANILLO_DESDE) * RADIAL_ANILLO_DESDE) return -1;
  if (r2 > static_cast<long>(MESA_RADIO_CRISTAL) * MESA_RADIO_CRISTAL) return -1;
  // El ángulo del toque, en décimas, y la opción más cercana.
  double a = atan2(static_cast<double>(y), static_cast<double>(x)) * 1800.0 / s_pi;
  a = fmod(a, 3600.0);
  if (a < 0) a += 3600.0;
  int mejor = -1;
  double distancia = 1e9;
  for (int k = 0; k < l.n; k++) {
    double d = fabs(a - radial_angulo_d(l, k));
    if (d > 1800.0) d = 3600.0 - d;
    if (d < distancia) {
      distancia = d;
      mejor = k;
    }
  }
  return mejor;
}
