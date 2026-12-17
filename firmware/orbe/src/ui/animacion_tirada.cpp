// animacion_tirada.cpp — Cuándo toca cada fotograma de la animación del dado y la moneda.

#include "animacion_tirada.h"

static_assert(ANIMACION_TIRADA_FOTOGRAMAS > 0, "hace falta al menos un fotograma");
static_assert(animacion_tirada_duracion_ms(RitmoTirada::Constante) == 480,
              "el dado dura 8 x 60 ms, como desde el paso 15");
static_assert(animacion_tirada_duracion_ms(RitmoTirada::Frenando) == 570,
              "la moneda dura 570 ms");

// Todos los fotogramas de la moneda más largos que la pausa entre clics de la háptica
// (40 ms) con algo de margen, y cada uno al menos tan largo como el anterior (frena).
static constexpr bool s_frenando_valido() {
  for (int k = 0; k < ANIMACION_TIRADA_FOTOGRAMAS; k++) {
    if (ANIMACION_TIRADA_FRENANDO_MS[k] < 45) return false;
    if (k > 0 && ANIMACION_TIRADA_FRENANDO_MS[k] < ANIMACION_TIRADA_FRENANDO_MS[k - 1]) {
      return false;
    }
  }
  return true;
}
static_assert(s_frenando_valido(), "fotogramas de la moneda: >= 45 ms y sin acortarse");

void AnimacionTirada::empezar(uint32_t ahora, RitmoTirada r) {
  activa_ = true;
  rematando_ = false;
  ritmo_ = r;
  desde_ = ahora;
  ultimo_ = -1;   // el fotograma 0 todavía no se ha dado: fotograma_nuevo() dará true
}

void AnimacionTirada::cancelar() {
  activa_ = false;
  rematando_ = false;
}

int AnimacionTirada::fotograma(uint32_t ahora) const {
  if (!activa_) return -1;
  return animacion_tirada_fotograma_en(ritmo_, transcurrido(ahora));
}

bool AnimacionTirada::fotograma_nuevo(uint32_t ahora) {
  if (!activa_ || transcurrido(ahora) >= duracion()) return false;
  const int k = fotograma(ahora);
  if (k == ultimo_) return false;
  ultimo_ = k;
  return true;
}

bool AnimacionTirada::termina(uint32_t ahora) {
  if (!activa_ || transcurrido(ahora) < duracion()) return false;
  activa_ = false;
  rematando_ = true;
  return true;
}

bool AnimacionTirada::termina_remate(uint32_t ahora) {
  if (!rematando_ || transcurrido(ahora) < duracion() + ANIMACION_TIRADA_REMATE_MS) return false;
  rematando_ = false;
  return true;
}
