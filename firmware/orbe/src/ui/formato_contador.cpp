// formato_contador.cpp — Reglas de cómo se presentan los contadores, sin LVGL.

#include "formato_contador.h"

#include <stdio.h>
#include <algorithm>

#include "aspecto_contador.h"
#include "textos.h"

static_assert(JUGADORES_MAX <= 9, "el número de jugador del rótulo debe ser de una cifra");

// Cifra del jugador en los rótulos ('1' para el índice 0), con el índice acotado a
// [0, JUGADORES_MAX). Como carácter y no con %d: así el compilador sabe que cabe.
static char s_cifra_jugador(int jugador) {
  return static_cast<char>('1' + std::clamp(jugador, 0, JUGADORES_MAX - 1));
}

void formato_contador_texto(int valor, char (&texto)[FORMATO_CONTADOR_TAM]) {
  snprintf(texto, FORMATO_CONTADOR_TAM, "%d", valor);
}

void formato_contador_rotulo(const DefinicionJuego &def, Contador c, Idioma i,
                             char (&salida)[FORMATO_ROTULO_TAM]) {
  if (c.indice < 0 || c.indice >= def.n_contadores || c.indice >= CONTADORES_MAX) {
    salida[0] = '\0';
    return;
  }
  const DefContador &d = def.contadores[c.indice];
  if (d.por_rival) {
    // Nombre + " " + PrefijoJugador + cifra (textos.h): "COMANDANTE J3".
    snprintf(salida, FORMATO_ROTULO_TAM, "%s %s%c", juego_texto(d.nombre),
             texto(Texto::PrefijoJugador, i), s_cifra_jugador(c.rival));
  } else {
    snprintf(salida, FORMATO_ROTULO_TAM, "%s", juego_texto(d.nombre));
  }
}

void formato_jugador_rotulo(int jugador, Idioma i, char (&salida)[FORMATO_ROTULO_TAM]) {
  // Jugador + " " + cifra (textos.h).
  snprintf(salida, FORMATO_ROTULO_TAM, "%s %c", texto(Texto::Jugador, i),
           s_cifra_jugador(jugador));
}

void formato_jn(int jugador, Idioma i, char (&salida)[FORMATO_JN_TAM]) {
  // PrefijoJugador + cifra (textos.h).
  snprintf(salida, FORMATO_JN_TAM, "%s%c", texto(Texto::PrefijoJugador, i),
           s_cifra_jugador(jugador));
}

TonoContador formato_contador_tono(const DefinicionJuego &def, Contador c, int valor) {
  if (c.indice < 0 || c.indice >= def.n_contadores || c.indice >= CONTADORES_MAX) {
    return TonoContador::Vidas;
  }
  const DefContador &d = def.contadores[c.indice];
  if (contador_es_letal(d, valor)) return TonoContador::Letal;
  if (contador_en_meta(d, valor)) return TonoContador::Meta;
  TonoContador tono = TonoContador::Vidas;   // uno desconocido (aspecto_validar lo avisa)
  aspecto_tono(d.tono, tono);
  return tono;
}

void formato_cambio(int cambio, char (&texto)[FORMATO_CAMBIO_TAM]) {
  if (cambio == 0) {
    texto[0] = '\0';
    return;
  }
  // Acotado así, el texto siempre cabe y sin desbordar con -INT_MIN.
  const int n = cambio > 0 ? std::min(cambio, FORMATO_CAMBIO_MAX)
                           : -std::max(cambio, -FORMATO_CAMBIO_MAX);
  snprintf(texto, FORMATO_CAMBIO_TAM, "%s%d", cambio > 0 ? "+" : FORMATO_MENOS, n);
}

int formato_medidor(const DefContador &d, int inicio, int valor) {
  const bool vacia = d.medidor == Medidor::SeVacia;
  // Hasta la meta (paso 49) o el letal (un contador no tiene los dos: juego_validar) y,
  // sin ninguno, hasta el final del rango.
  int fin = vacia ? d.minimo : d.maximo;
  if (d.gana != CuandoLetal::Nunca) {
    fin = d.meta;
  } else if (d.letal != CuandoLetal::Nunca) {
    fin = d.umbral;
  }
  // Se vacía: de fin (0) a inicio (1000). Se llena: de inicio (0) a fin (1000).
  const long cero = vacia ? fin : inicio;
  const long mil = vacia ? inicio : fin;
  if (mil == cero) return vacia ? 1000 : 0;
  const long x = (static_cast<long>(valor) - cero) * 1000 / (mil - cero);
  if (x < 0) return 0;
  if (x > 1000) return 1000;
  return static_cast<int>(x);
}

bool formato_cambio_malo(const DefContador &d, int cambio) {
  // Subir es malo si acerca a un letal por arriba o aleja de una meta por abajo (paso
  // 49: los premios, que se ganan al quedarse sin ninguno), o si el JSON lo dice.
  const bool subir_malo = d.letal == CuandoLetal::IgualOMas || d.subir_es_malo ||
                          d.gana == CuandoLetal::IgualOMenos;
  return subir_malo ? cambio > 0 : cambio < 0;
}

int formato_llenado(const Partida &p, int jugador, Contador c) {
  const DefinicionJuego &def = p.definicion();
  if (c.indice < 0 || c.indice >= def.n_contadores || c.indice >= CONTADORES_MAX) return 0;
  const DefContador &d = def.contadores[c.indice];
  if (d.medidor == Medidor::SeVacia && p.jugador(jugador).ha_perdido()) return 0;
  return formato_medidor(d, config_contador_inicio(def, p.config(), c.indice),
                         p.valor(jugador, c));
}
