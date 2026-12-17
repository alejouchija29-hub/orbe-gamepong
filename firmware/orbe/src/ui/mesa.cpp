// mesa.cpp — Asientos, toques y arcos de la mesa (FRENTE, MESA y DOS Y DOS), filas y tramos de la lista
// (LISTA) y la franja y las tarjetas de FOCO (paso 69.6), sin LVGL.

#include "mesa.h"

#include <math.h>

namespace {

// Los asientos de FRENTE, por número de jugadores (2, 3 y 4) y jugador. Hasta el paso 54, a
// mano desde el mockup: con 2, ±88 respecto al centro; con 3, r = 88 en el ángulo medio; con
// 4, r = 84 a 45°. Desde el paso 55 se apartan del centro de la mesa (el círculo de
// MESA_CENTRO_LIBRE) con números más pequeños (MESA_TALLA_n, pagina_mesa.h): con 2, ±98; con
// 3, r = 96 en el ángulo medio (270°, 30° y 150°: 96·cos 30° ≈ 83, 96·sin 30° = 48); con 4,
// (±59, ±80), más abajo y más arriba que a 45° para que "444" en la 52 no pise la raya
// vertical ni el centro (prueba_pagina_mesa).
constexpr AsientoMesa s_frente_2[] = {
  {90, 270, -98, 0, 0},
  {270, 450, 98, 0, 0},
};
constexpr AsientoMesa s_frente_3[] = {
  {210, 330, 0, -96, 0},
  {330, 450, 83, 48, 0},
  {90, 210, -83, 48, 0},
};
constexpr AsientoMesa s_frente_4[] = {
  {180, 270, -59, -80, 0},
  {270, 360, 59, -80, 0},
  {90, 180, -59, 80, 0},
  {0, 90, 59, 80, 0},
};

// Los asientos de MESA (Disposicion::Alrededor): los sectores giran con su jugador,
// sentado alrededor de la mesa, y sus textos miran hacia él (giro: 0 el de abajo,
// derecho; 180 el de enfrente, del revés). J1 siempre abajo y los demás en el sentido de
// las agujas del reloj (a la izquierda de J1 se sienta J2). Los centros, en el ángulo
// medio: con 2, a r = 97 (abajo y arriba); con 3, a r = 92 (92·cos 30° ≈ 80, 92·sin 30°
// = 46); con 4, a r = 91. Con los textos girados (ui/pose_mesa, paso 31.4), la talla más
// grande que cabe en cada mesa y el radio con el que cabe. Desde el paso 55, más pequeñas
// con 2 y 3 (90 y 69; antes 98 a r 75 y 74 a r 84) y más lejos del centro, para dejarle
// libre su círculo (MESA_CENTRO_LIBRE); con 2, a r 97 y no a 100, para que la cápsula de J1 y
// J2 no pase de r 163 (el arco del elegido empieza en 167: prueba_pose_mesa).
constexpr AsientoMesa s_alrededor_2[] = {
  {0, 180, 0, 97, 0},
  {180, 360, 0, -97, 180},
};
constexpr AsientoMesa s_alrededor_3[] = {
  {30, 150, 0, 92, 0},
  {150, 270, -80, -46, 120},
  {270, 390, 80, -46, 240},
};
constexpr AsientoMesa s_alrededor_4[] = {
  {45, 135, 0, 91, 0},
  {135, 225, -91, 0, 90},
  {225, 315, 0, -91, 180},
  {315, 405, 91, 0, 270},
};

// Los asientos de DOS Y DOS (Disposicion::DosYDos, paso 51), una mesa cuadrada con dos
// jugadores por lado. Solo con 4 es una mesa nueva: los cuadrantes rectos de FRENTE 4 (las
// rayas en cruz), con J1 y J2 en la mitad de abajo, derechos, y J3 y J4 en la de arriba,
// girados 180° (los que se sientan enfrente leen su mitad derecha). El orden es el de las
// agujas del reloj, como en MESA: J1 abajo a la derecha, J2 abajo a la izquierda, J3 arriba
// a la izquierda y J4 arriba a la derecha (deslizar da la vuelta a la mesa). Los centros, a
// (±64, ±60), con los textos en la talla 55 de MESA 4: así "444" queda a más de 5,5 px de la
// raya vertical y "VIDAS" de J1 y J2, lejos de la batería (prueba_pose_mesa). Con 2 y 3 es
// igual que MESA (s_alrededor_2 y _3): con 2, MESA ya es una mesa de dos lados, y con 3 no
// hay una forma cuadrada que se lea bien desde los tres sitios.
constexpr AsientoMesa s_dos_4[] = {
  {0, 90, 64, 60, 0},
  {90, 180, -64, 60, 0},
  {180, 270, -64, -60, 180},
  {270, 360, 64, -60, 180},
};

// Las filas de LISTA, por número de jugadores (2, 3 y 4), del mockup.
constexpr FilaMesa s_lista_2[] = {
  {-34, 84, 236},
  {58, 84, 236},
};
// Paso 69: con 3 y 4, más arriba para dejar sitio al botón de r 25 (con 4, pegadas: solo se
// pinta la píldora del elegido; con 50 de alto, la tinta del número quedaba a 3,9 px del borde).
constexpr FilaMesa s_lista_3[] = {
  {-60, 66, 224},
  {8, 66, 224},
  {76, 66, 224},
};
constexpr FilaMesa s_lista_4[] = {
  {-72, 52, 214},
  {-20, 52, 214},
  {32, 52, 214},
  {84, 52, 214},
};

// Las de los rivales en una fila por rival (paso 41), por número de rivales (1, 2 y 3).
constexpr FilaMesa s_lista_rivales_1[] = {
  {20, 84, 236},
};
constexpr FilaMesa s_lista_rivales_2[] = {
  {-28, 66, 240},
  {42, 66, 240},
};
constexpr FilaMesa s_lista_rivales_3[] = {
  {-46, 56, 240},
  {14, 56, 240},
  {74, 56, 240},
};

// Las x de las tarjetas de FOCO (paso 69.6), por número de jugadores (2, 3 y 4) y hueco k
// (1..n - 1), de izquierda a derecha: sitios fijos, la elegida crece en el suyo.
constexpr int s_tarjetas_2[] = {0};
constexpr int s_tarjetas_3[] = {-46, 46};
constexpr int s_tarjetas_4[] = {-84, 0, 84};

int s_jugadores(int n) {
  return n < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN : (n > JUGADORES_MAX ? JUGADORES_MAX : n);
}

// Con 1 jugador no hay mesa (paso 85.2): las tablas empiezan en MESA_JUGADORES_MIN y s_jugadores
// subiría el 1 a 2, dando asientos, filas o tarjetas que no son suyos. Lo que se pregunta por la
// mesa con menos jugadores no tiene respuesta (la vista SOLO no tiene sectores).
bool s_sin_mesa(int jugadores) { return jugadores < MESA_JUGADORES_MIN; }

const AsientoMesa *s_frente(int jugadores) {
  switch (jugadores) {
    case 2: return s_frente_2;
    case 3: return s_frente_3;
    default: return s_frente_4;
  }
}

const AsientoMesa *s_alrededor(int jugadores) {
  switch (jugadores) {
    case 2: return s_alrededor_2;
    case 3: return s_alrededor_3;
    default: return s_alrededor_4;
  }
}

// DOS Y DOS: la suya con 4; con 2 y 3, las de MESA.
const AsientoMesa *s_dos(int jugadores) {
  return jugadores == 4 ? s_dos_4 : s_alrededor(jugadores);
}

// Los sectores de una disposición con sectores (FRENTE, MESA o DOS Y DOS), o nullptr si no
// los tiene.
const AsientoMesa *s_sectores(Disposicion d, int jugadores) {
  switch (d) {
    case Disposicion::Frente: return s_frente(jugadores);
    case Disposicion::Alrededor: return s_alrededor(jugadores);
    case Disposicion::DosYDos: return s_dos(jugadores);
    default: return nullptr;
  }
}

const FilaMesa *s_lista(int jugadores) {
  switch (jugadores) {
    case 2: return s_lista_2;
    case 3: return s_lista_3;
    default: return s_lista_4;
  }
}

constexpr float s_pi = 3.14159265f;

// Distancia perpendicular de (x, y) a la raya que sale del centro con el ángulo a
// (grados), o "lejos" si el punto está detrás del centro (la raya no llega ahí).
float s_distancia_a_raya(float x, float y, int a) {
  const float r = static_cast<float>(a) * s_pi / 180.0f;
  const float c = cosf(r);
  const float s = sinf(r);
  if (x * c + y * s <= 0.0f) return 1e9f;
  return fabsf(x * s - y * c);
}

}   // namespace

AsientoMesa mesa_asiento(Disposicion d, int jugadores, int j) {
  const int n = s_jugadores(jugadores);
  if (j < 0 || j >= n) return {0, 0, 0, 0, 0};
  if (d == Disposicion::Solo) return j == 0 && jugadores == 1 ? AsientoMesa{0, 360, 0, 0, 0}
                                                              : AsientoMesa{0, 0, 0, 0, 0};
  if (s_sin_mesa(jugadores)) return {0, 0, 0, 0, 0};
  switch (d) {
    case Disposicion::Frente:
    case Disposicion::Alrededor:
    case Disposicion::DosYDos: return s_sectores(d, n)[j];
    case Disposicion::Lista: return {0, 0, 0, s_lista(n)[j].cy, 0};   // sin sector
    case Disposicion::Solo:   // ya atendida arriba
    case Disposicion::Uno:
    case Disposicion::Foco: break;   // la pantalla entera; las tarjetas, aparte
  }
  return {0, 360, 0, 0, 0};   // UNO y FOCO (o una desconocida): la pantalla entera
}

int mesa_angulo(Disposicion d, int jugadores, int j) {
  const int n = s_jugadores(jugadores);
  const AsientoMesa *asientos = s_sectores(d, n);
  if (s_sin_mesa(jugadores) || asientos == nullptr || j < 0 || j >= n) return -1;
  return ((asientos[j].a1 + asientos[j].a2) / 2) % 360;
}

bool mesa_con_imagenes(Disposicion d) {
  return d == Disposicion::Alrededor || d == Disposicion::DosYDos;
}

bool mesa_cuadrada(Disposicion d, int jugadores) {
  return d == Disposicion::DosYDos && s_jugadores(jugadores) == 4;
}

// La fila de la banda horizontal de y entre n filas (ver mesa.h), o -1. Solo cuenta y.
static int s_fila_en_lista(const FilaMesa *filas, int n, int y) {
  if (y < filas[0].cy - filas[0].alto / 2 - MESA_LISTA_MARGEN_FUERA) return -1;
  const FilaMesa &ultima = filas[n - 1];
  if (y > ultima.cy + ultima.alto / 2 + MESA_LISTA_MARGEN_FUERA) return -1;
  for (int j = 0; j < n; j++) {
    if (j == n - 1) return j;   // por debajo del último punto medio: la última
    const int medio = (filas[j].cy + filas[j + 1].cy) / 2;
    const int d = y - medio;
    if (d > -MESA_LISTA_MARGEN_MEDIO && d < MESA_LISTA_MARGEN_MEDIO) return -1;
    if (y < medio) return j;
  }
  return -1;
}

int mesa_jugador_en(Disposicion d, int jugadores, int x, int y) {
  // Con enteros, sin raíz: r² frente a los radios al cuadrado.
  const long r2 = static_cast<long>(x) * x + static_cast<long>(y) * y;
  const int n = s_jugadores(jugadores);
  if (s_sin_mesa(jugadores)) return -1;
  switch (d) {
    case Disposicion::Frente:
    case Disposicion::Alrededor:
    case Disposicion::DosYDos: break;
    case Disposicion::Lista:
      if (r2 > static_cast<long>(MESA_RADIO_CRISTAL) * MESA_RADIO_CRISTAL) return -1;
      return s_fila_en_lista(s_lista(n), n, y);
    case Disposicion::Solo:   // sin sectores (paso 85.2)
    case Disposicion::Uno:
    case Disposicion::Foco:   // las tarjetas se tocan con mesa_tarjeta_en (paso 69.6)
    default: return -1;
  }
  if (r2 < static_cast<long>(MESA_RADIO_MUERTO) * MESA_RADIO_MUERTO) return -1;
  if (r2 > static_cast<long>(MESA_RADIO_CRISTAL) * MESA_RADIO_CRISTAL) return -1;

  const AsientoMesa *asientos = s_sectores(d, n);
  const float fx = static_cast<float>(x);
  const float fy = static_cast<float>(y);
  // Las rayas son los bordes de los sectores (a1 de uno es a2 del de antes).
  // "A menos de" el margen: justo a 8 px ya es de alguien. Con una milésima de holgura,
  // porque cosf(90°) no da 0 exacto y un toque en x = 8 junto a la raya vertical saldría
  // a 7,9999 px.
  const float margen = static_cast<float>(MESA_MARGEN_SEPARADOR) - 0.001f;
  for (int j = 0; j < n; j++) {
    if (s_distancia_a_raya(fx, fy, asientos[j].a1) < margen) return -1;
  }

  // El ángulo del toque en [0, 360): atan2 con +y abajo ya va en el sentido de LVGL.
  float a = atan2f(fy, fx) * 180.0f / s_pi;
  if (a < 0.0f) a += 360.0f;
  for (int j = 0; j < n; j++) {
    float desde = a - static_cast<float>(asientos[j].a1);
    if (desde < 0.0f) desde += 360.0f;
    if (desde < static_cast<float>(asientos[j].a2 - asientos[j].a1)) return j;
  }
  return -1;   // no debería pasar: los sectores cubren la vuelta entera
}

TramoMesa mesa_arco(Disposicion d, int jugadores, int j) {
  const AsientoMesa a = mesa_asiento(d, jugadores, j);
  if (a.a2 <= a.a1) return {0, 0};
  // Sin rayas (UNO): el anillo entero, con su hueco abajo.
  if (a.a2 - a.a1 >= 360) return mesa_anillo();
  // Los a1 de las tablas van en [0, 360): el inicio también.
  return {a.a1 + MESA_ARCO_MARGEN, a.a2 - MESA_ARCO_MARGEN};
}

RectMesa mesa_rectangulo(Disposicion d, int jugadores, int j) {
  RectMesa x{false, 0, 0, 0, 0};
  const AsientoMesa a = mesa_asiento(d, jugadores, j);
  const int ancho = a.a2 - a.a1;
  if (ancho != 90 && ancho != 180 && ancho != 360) return x;
  if (a.a1 % 90 != 0) return x;
  // La unión de los cuadrantes que cubre (uno, dos vecinos o los cuatro). Cuadrante k
  // (de 90·k a 90·k + 90, en la convención de LVGL): 0 abajo a la derecha, 1 abajo a la
  // izquierda, 2 arriba a la izquierda y 3 arriba a la derecha.
  constexpr int M = MESA_MEDIO_LADO;
  x.x1 = M;
  x.y1 = M;
  x.x2 = -M;
  x.y2 = -M;
  for (int k = a.a1 / 90; k < a.a2 / 90; k++) {
    const int q = k % 4;
    const int qx1 = (q == 0 || q == 3) ? 0 : -M;
    const int qy1 = (q == 0 || q == 1) ? 0 : -M;
    if (qx1 < x.x1) x.x1 = qx1;
    if (qy1 < x.y1) x.y1 = qy1;
    if (qx1 + M > x.x2) x.x2 = qx1 + M;
    if (qy1 + M > x.y2) x.y2 = qy1 + M;
  }
  x.es_rect = true;
  return x;
}

ModoPartida partida_vista(const ConfigPartida &c) {
  switch (c.disposicion) {
    case Disposicion::Solo:   // paso 85.2: como FOCO sin tarjetas (la vista de FOCO, hasta el 85.5)
    case Disposicion::Uno:   // reservada (paso 72): se ve como FOCO
    case Disposicion::Foco: return ModoPartida::Foco;
    case Disposicion::Frente:
    case Disposicion::Alrededor:
    case Disposicion::DosYDos:
    case Disposicion::Lista: break;
  }
  return ModoPartida::Mesa;
}

int partida_jugador_en(const ConfigPartida &c, const Navegacion &n, int x, int y) {
  switch (partida_vista(c)) {
    case ModoPartida::Mesa:
      // En LISTA, en un contador por rival, las filas son de las víctimas de quien ataca (paso
      // 69.5; desde el 41 hasta el 69.4, de los rivales de la víctima).
      if (c.disposicion == Disposicion::Lista && n.en_por_rival()) {
        return mesa_victima_en_lista(c.jugadores, n.contador().rival, x, y);
      }
      return mesa_jugador_en(c.disposicion, c.jugadores, x, y);
    case ModoPartida::Foco: break;   // paso 69.6: mesa_tarjeta_en, con el de arriba (en el gestor)
  }
  return -1;
}

bool partida_boton_abajo(const ConfigPartida &c) {
  return c.disposicion == Disposicion::Uno || c.disposicion == Disposicion::Lista ||
         c.disposicion == Disposicion::Foco || c.disposicion == Disposicion::Solo;
}

bool partida_boton_en(const ConfigPartida &c, int x, int y) {
  const long dy = partida_boton_abajo(c) ? y - PARTIDA_BOTON_DY : y;
  const long r2 = static_cast<long>(x) * x + dy * dy;
  if (partida_boton_abajo(c)) {
    return r2 <= static_cast<long>(PARTIDA_BOTON_TOQUE) * PARTIDA_BOTON_TOQUE;
  }
  return r2 < static_cast<long>(MESA_RADIO_MUERTO) * MESA_RADIO_MUERTO;
}

static const int *s_tarjetas(int n) {
  switch (n) {
    case 2: return s_tarjetas_2;
    case 3: return s_tarjetas_3;
    default: return s_tarjetas_4;
  }
}

TarjetaMesa mesa_tarjeta(int jugadores, int k, bool elegida) {
  const int n = s_jugadores(jugadores);
  if (s_sin_mesa(jugadores) || k < 1 || k >= n) return {0, 0, 0, 0, 0};
  const int cx = s_tarjetas(n)[k - 1];
  if (elegida) {
    return {cx, MESA_TARJETA_CY, MESA_TARJETA_ELEGIDA_ANCHO, MESA_TARJETA_ELEGIDA_ALTO,
            MESA_TARJETA_ELEGIDA_RADIO};
  }
  return {cx, MESA_TARJETA_CY, MESA_TARJETA_ANCHO, MESA_TARJETA_ALTO, MESA_TARJETA_RADIO};
}

int mesa_tarjeta_jugador(int jugadores, int arriba, int k) {
  const int n = s_jugadores(jugadores);
  if (s_sin_mesa(jugadores) || k < 1 || k >= n || arriba < 0 || arriba >= n) return -1;
  return (arriba + k) % n;
}

int mesa_tarjeta_hueco(int jugadores, int arriba, int j) {
  const int n = s_jugadores(jugadores);
  if (s_sin_mesa(jugadores) || arriba < 0 || arriba >= n || j < 0 || j >= n || j == arriba) return -1;
  return (j - arriba + n) % n;
}

static bool s_en_cristal(int x, int y) {
  const long r2 = static_cast<long>(x) * x + static_cast<long>(y) * y;
  return r2 <= static_cast<long>(MESA_RADIO_CRISTAL) * MESA_RADIO_CRISTAL;
}

int mesa_tarjeta_en(int jugadores, int arriba, int x, int y) {
  if (!s_en_cristal(x, y)) return -1;
  if (y < MESA_TARJETA_TOQUE_ARRIBA || y > MESA_TARJETA_TOQUE_ABAJO) return -1;
  if (s_sin_mesa(jugadores)) return -1;   // SOLO: sin tarjetas
  const int n = s_jugadores(jugadores);
  const int *xs = s_tarjetas(n);
  // La mitad de la distancia entre dos sitios, menos 2 px; con una sola tarjeta, la fija.
  const int medio = n == 2 ? MESA_TARJETA_TOQUE_X : (xs[1] - xs[0]) / 2 - 2;
  for (int k = 1; k < n; k++) {
    const int dx = x - xs[k - 1];
    if (dx >= -medio && dx <= medio) return mesa_tarjeta_jugador(n, arriba, k);
  }
  return -1;
}

bool mesa_franja_en(int x, int y) { return s_en_cristal(x, y) && y <= MESA_FRANJA_TOQUE_ABAJO; }

FilaMesa mesa_fila(int jugadores, int j) {
  const int n = s_jugadores(jugadores);
  if (s_sin_mesa(jugadores) || j < 0 || j >= n) return {0, 0, 0};
  return s_lista(n)[j];
}

// Las filas de los rivales (rivales en 1..JUGADORES_MAX - 1).
static const FilaMesa *s_lista_rivales(int rivales) {
  switch (rivales) {
    case 1: return s_lista_rivales_1;
    case 2: return s_lista_rivales_2;
    default: return s_lista_rivales_3;
  }
}

FilaMesa mesa_fila_rival(int rivales, int k) {
  if (rivales < 1 || rivales >= JUGADORES_MAX || k < 0 || k >= rivales) return {0, 0, 0};
  return s_lista_rivales(rivales)[k];
}

bool mesa_lista_cabecera_en(int x, int y) {
  return y >= MESA_LISTA_PILDORA_TOQUE_ARRIBA && y <= MESA_LISTA_PILDORA_TOQUE_ABAJO &&
         x >= -MESA_LISTA_PILDORA_TOQUE_X && x <= MESA_LISTA_PILDORA_TOQUE_X;
}

int mesa_victima_en_lista(int jugadores, int atacante, int x, int y) {
  const long r2 = static_cast<long>(x) * x + static_cast<long>(y) * y;
  if (r2 > static_cast<long>(MESA_RADIO_CRISTAL) * MESA_RADIO_CRISTAL) return -1;
  if (s_sin_mesa(jugadores)) return -1;
  const int victimas = s_jugadores(jugadores) - 1;
  const int k = s_fila_en_lista(s_lista_rivales(victimas), victimas, y);
  if (k < 0) return -1;
  return k < atacante ? k : k + 1;   // saltándose a quien ataca, como ui/pagina_mesa
}

// El tramo j del anillo partido en n huecos iguales.
static TramoMesa s_tramo(int n, int j) {
  const int hueco = (MESA_ANILLO_FIN - MESA_ANILLO_INICIO) / n;
  const int inicio = MESA_ANILLO_INICIO + j * hueco + MESA_TRAMO_SEPARACION / 2;
  return {inicio, inicio + hueco - MESA_TRAMO_SEPARACION};
}

TramoMesa mesa_tramo(int jugadores, int j) {
  const int n = s_jugadores(jugadores);
  if (s_sin_mesa(jugadores) || j < 0 || j >= n) return {0, 0};
  return s_tramo(n, j);
}

TramoMesa mesa_tramo_rival(int rivales, int k) {
  if (rivales < 1 || rivales >= JUGADORES_MAX || k < 0 || k >= rivales) return {0, 0};
  return s_tramo(rivales, k);
}

int mesa_tramo_hasta(const TramoMesa &t, int permil) {
  if (permil <= 0) return t.inicio;
  if (permil >= 1000) return t.fin;
  return t.inicio + (t.fin - t.inicio) * permil / 1000;
}
