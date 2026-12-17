// ruleta.cpp — Dónde se sienta cada jugador en QUIÉN EMPIEZA (paso 56; fichas desde el 74.6).

#include "ruleta.h"

#include <math.h>

static constexpr float s_pi = 3.14159265f;

static int s_jugadores(int n) {
  return n < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN : (n > JUGADORES_MAX ? JUGADORES_MAX : n);
}

int ruleta_angulo_continuo(int jugadores, int j) {
  const int n = s_jugadores(jugadores);
  if (j < 0 || j >= n) return -1;
  const int paso = 360 / n;
  return RULETA_ARRANQUE + j * paso + paso / 2;
}

int ruleta_angulo(int jugadores, int j) {
  const int a = ruleta_angulo_continuo(jugadores, j);
  return a < 0 ? -1 : a % 360;
}

PuntoRuleta ruleta_ficha(int jugadores, int j) {
  const int a = ruleta_angulo(jugadores, j);
  if (a < 0) return {0, 0};
  const float r = static_cast<float>(a) * s_pi / 180.0f;
  return {static_cast<int>(lroundf(RULETA_FICHA_R * cosf(r))),
          static_cast<int>(lroundf(RULETA_FICHA_R * sinf(r)))};
}

TramoMesa ruleta_tramo(int jugadores, int j) {
  const int c = ruleta_angulo_continuo(jugadores, j);
  if (c < 0) return {0, 0};
  // Centrado en la ficha, como la luz: la ruleta no tiene anillo abierto que esquivar (sus
  // puntas, a 111° y 429° con 4 jugadores, quedan fuera de la batería crítica).
  return {c - RULETA_TRAMO_SEMI, c + RULETA_TRAMO_SEMI};
}

TramoMesa ruleta_luz(int jugadores, int j) {
  const int c = ruleta_angulo_continuo(jugadores, j);
  if (c < 0) return {0, 0};
  return {c - RULETA_LUZ_SEMI, c + RULETA_LUZ_SEMI};
}

RayaRuleta ruleta_raya(int k) {
  if (k < 0 || k >= RULETA_RAYAS) return {0, 0, 0, 0};
  const float a = (22.5f + 45.0f * static_cast<float>(k)) * s_pi / 180.0f;
  const float c = cosf(a), s = sinf(a);
  const float fuera = static_cast<float>(k % 2 == 0 ? RULETA_RAYA_LARGA : RULETA_RAYA_CORTA);
  return {static_cast<int>(lroundf(RULETA_RAYA_DESDE * c)),
          static_cast<int>(lroundf(RULETA_RAYA_DESDE * s)), static_cast<int>(lroundf(fuera * c)),
          static_cast<int>(lroundf(fuera * s))};
}

int ruleta_toque(int jugadores, int x, int y) {
  const long r2 = static_cast<long>(x) * x + static_cast<long>(y) * y;
  if (r2 > static_cast<long>(MESA_RADIO_CRISTAL) * MESA_RADIO_CRISTAL) return -1;
  const int n = s_jugadores(jugadores);
  int mejor = -1;
  long mejor_d2 = static_cast<long>(RULETA_FICHA_TOQUE) * RULETA_FICHA_TOQUE;
  for (int j = 0; j < n; j++) {
    const PuntoRuleta p = ruleta_ficha(n, j);
    const long dx = x - p.x, dy = y - p.y;
    const long d2 = dx * dx + dy * dy;
    if (d2 <= mejor_d2) {
      mejor_d2 = d2;
      mejor = j;
    }
  }
  if (mejor >= 0) return mejor;
  if (r2 < static_cast<long>(RULETA_CENTRO_TOQUE) * RULETA_CENTRO_TOQUE) return RULETA_CENTRO;
  return -1;
}
