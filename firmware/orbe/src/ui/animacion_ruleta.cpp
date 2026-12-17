// animacion_ruleta.cpp — Cuándo toca cada paso del giro de QUIÉN EMPIEZA (paso 56).

#include "animacion_ruleta.h"

static constexpr bool s_pasos_validos() {
  for (int k = 0; k < RULETA_FALSOS_MAX; k++) {
    if (RULETA_PASO_MS[k] < 45) return false;                              // > pausa de 40
    if (k > 0 && RULETA_PASO_MS[k] > RULETA_PASO_MS[k - 1]) return false;   // frena
  }
  return true;
}
static_assert(s_pasos_validos(), "pasos de la ruleta: >= 45 ms y frenando");

static constexpr uint32_t s_suma(int falsos) {
  uint32_t t = 0;
  for (int k = 0; k < falsos && k < RULETA_FALSOS_MAX; k++) t += RULETA_PASO_MS[k];
  return t;
}
static_assert(s_suma(RULETA_PASOS_MIN - 1) >= RULETA_DURACION_MIN_MS &&
                  s_suma(RULETA_FALSOS_MAX) <= RULETA_DURACION_MAX_MS,
              "el giro dura ~2,5 s con 12 y con 15 pasos");
static_assert(RULETA_PASOS_MAX == 4 * ((RULETA_PASOS_MIN + 3) / 4) + 3,
              "con 4 jugadores, hasta 3 pasos más que las vueltas");

static int s_acotar(int v, int n) { return v < 0 ? 0 : (v >= n ? n - 1 : v); }

// Los que juegan con n jugadores y la máscara (si no queda ninguno, todos), en v; cuántos.
static int s_validos(int n, uint8_t en_juego, int v[JUGADORES_MAX]) {
  int m = 0;
  for (int j = 0; j < n && j < JUGADORES_MAX; j++) {
    if ((en_juego & (1u << j)) != 0) v[m++] = j;
  }
  if (m == 0) {
    for (int j = 0; j < n && j < JUGADORES_MAX; j++) v[m++] = j;
  }
  return m;
}

// La posición de j entre los válidos; si no está, la del último de antes (o el último).
static int s_posicion(const int v[], int m, int j) {
  int pos = m - 1;
  for (int k = 0; k < m; k++) {
    if (v[k] <= j) pos = k;
  }
  return pos;
}

int animacion_ruleta_pasos(int jugadores, int desde, int elegido, uint8_t en_juego) {
  const int n = jugadores < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
              : (jugadores > JUGADORES_MAX ? JUGADORES_MAX : jugadores);
  const int d = s_acotar(desde, n), e = s_acotar(elegido, n);
  int v[JUGADORES_MAX];
  const int m = s_validos(n, en_juego, v);
  const int pd = s_posicion(v, m, d), pe = s_posicion(v, m, e);
  const int vueltas = m * ((RULETA_PASOS_MIN + m - 1) / m);
  return vueltas + ((pe - pd) % m + m) % m;
}

uint32_t animacion_ruleta_duracion_ms(int pasos) { return s_suma(pasos - 1); }

// Lo que dura el paso falso k (1..pasos-1) con pasos pasos: contado desde el final.
static uint32_t s_paso_ms(int pasos, int k) {
  const int i = pasos - 1 - k;
  return i >= 0 && i < RULETA_FALSOS_MAX ? RULETA_PASO_MS[i] : 0;
}

void AnimacionRuleta::empezar(uint32_t ahora, int jugadores, int desde, int elegido,
                              uint8_t en_juego) {
  jugadores_ = jugadores < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
             : (jugadores > JUGADORES_MAX ? JUGADORES_MAX : jugadores);
  desde_ = s_acotar(desde, jugadores_);
  elegido_ = s_acotar(elegido, jugadores_);
  m_ = s_validos(jugadores_, en_juego, validos_);
  desde_pos_ = s_posicion(validos_, m_, desde_);
  pasos_ = animacion_ruleta_pasos(jugadores_, desde_, elegido_, en_juego);
  activa_ = true;
  rematando_ = false;
  desde_t_ = ahora;
  ultimo_ = 0;
}

void AnimacionRuleta::cancelar() {
  activa_ = false;
  rematando_ = false;
}

int AnimacionRuleta::paso(uint32_t ahora) const {
  if (!activa_) return 0;
  const uint32_t t = transcurrido(ahora);
  int k = 1;
  uint32_t fin = s_paso_ms(pasos_, 1);
  while (k < pasos_ - 1 && t >= fin) {
    k++;
    fin += s_paso_ms(pasos_, k);
  }
  return k;
}

int AnimacionRuleta::indicado(uint32_t ahora) const {
  if (desde_ < 0) return -1;
  if (!activa_) return elegido_;
  return validos_[(desde_pos_ + paso(ahora)) % m_];
}

bool AnimacionRuleta::fotograma_nuevo(uint32_t ahora) {
  if (!activa_ || transcurrido(ahora) >= duracion()) return false;
  const int k = paso(ahora);
  if (k == ultimo_) return false;
  ultimo_ = k;
  return true;
}

bool AnimacionRuleta::termina(uint32_t ahora) {
  if (!activa_ || transcurrido(ahora) < duracion()) return false;
  activa_ = false;
  rematando_ = true;
  return true;
}

bool AnimacionRuleta::termina_remate(uint32_t ahora) {
  if (!rematando_ || transcurrido(ahora) < duracion() + ANIMACION_TIRADA_REMATE_MS) return false;
  rematando_ = false;
  return true;
}

PoseRuleta pose_ruleta(const AnimacionRuleta &a, uint32_t ahora, const Sorteo &s) {
  PoseRuleta p;
  if (a.activa()) {
    p.indicado = a.indicado(ahora);
    p.girando = true;
  } else if (a.rematando() && s.estado() != EstadoSorteo::Pregunta) {
    p.indicado = s.elegido();
    p.destello = true;
  } else {
    p.indicado = s.elegido();
  }
  return p;
}
