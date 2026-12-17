// formato_turno.cpp — Los textos del turno y de los relojes (paso 59), sin LVGL.

#include "formato_turno.h"

#include <stdio.h>

#include "textos.h"

static int s_acotar_numero(int n) {
  return n < 1 ? 1 : (n > TURNOS_NUMERO_MAX ? TURNOS_NUMERO_MAX : n);
}

void formato_turno_numero(int n, char (&buf)[FORMATO_TURNO_NUMERO_TAM]) {
  snprintf(buf, sizeof buf, "T%d", s_acotar_numero(n));
}

void formato_duracion(uint32_t ms, char (&buf)[FORMATO_DURACION_TAM]) {
  constexpr uint32_t MAX_S = 99u * 3600u + 59u * 60u + 59u;
  uint32_t s = ms / 1000u;
  if (s > MAX_S) s = MAX_S;
  const unsigned h = static_cast<unsigned>(s / 3600u);
  const unsigned m = static_cast<unsigned>((s / 60u) % 60u);
  const unsigned seg = static_cast<unsigned>(s % 60u);
  if (h == 0) {
    snprintf(buf, sizeof buf, "%u:%02u", m, seg);
  } else {
    snprintf(buf, sizeof buf, "%u:%02u:%02u", h, m, seg);
  }
}

void formato_turno_radial(const Turnos &t, uint32_t ahora,
                          char (&buf)[FORMATO_TURNO_RADIAL_TAM]) {
  if (!t.empezado()) {
    buf[0] = '\0';
    return;
  }
  char numero[FORMATO_TURNO_NUMERO_TAM];
  char duracion[FORMATO_DURACION_TAM];
  formato_turno_numero(t.numero(), numero);
  formato_duracion(t.turno_ms(ahora), duracion);
  snprintf(buf, sizeof buf, "%s" FORMATO_TURNO_SEPARADOR "%s", numero, duracion);
}

void formato_turnos_fin(bool con_turnos, int numero, uint32_t ms, Idioma i,
                        char (&buf)[FORMATO_TURNOS_FIN_TAM]) {
  char duracion[FORMATO_DURACION_TAM];
  formato_duracion(ms, duracion);
  if (!con_turnos || numero < 1) {
    snprintf(buf, sizeof buf, "%s", duracion);
    return;
  }
  snprintf(buf, sizeof buf, "%d %s" FORMATO_TURNO_SEPARADOR "%s", s_acotar_numero(numero),
           texto(Texto::Turnos, i), duracion);
}

RotuloTurno formato_turno_rotulo(int n, bool boton) {
  RotuloTurno r;
  n = s_acotar_numero(n);
  const bool tres_cifras = n >= 100;
  r.talla = boton || tres_cifras ? 14 : 24;
  if (boton && tres_cifras) {
    snprintf(r.texto, sizeof r.texto, "%d", n % 1000);   // n ≤ 999: el % es para el compilador
  } else {
    formato_turno_numero(n, r.texto);
  }
  return r;
}
