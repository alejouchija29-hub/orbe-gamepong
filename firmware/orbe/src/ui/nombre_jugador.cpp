// nombre_jugador.cpp — La regla "todos o ninguno" de los nombres (paso 62), sin LVGL.

#include "nombre_jugador.h"

#include <algorithm>

// Los huecos medidos en el paso 62.0 (pruebas/prueba_medidas_nombres; de 2, 3 y 4 jugadores).
// Cada uno es lo que deja la geometría de su vista: si un día cambia, esa prueba falla.
struct HuecoTalla {
  int talla;
  int hueco[3];   // con 2, 3 y 4 jugadores
};

static constexpr HuecoTalla S_FRENTE[] = {{24, {118, 94, 95}}, {14, {120, 94, 103}}};
static constexpr HuecoTalla S_LISTA[] = {{24, {49, 60, 50}}, {14, {49, 60, 50}}};
// FOCO: hasta el paso 69.5, la cabecera del foco entre las burbujas (273, 158 y 300); desde el
// 69.6, el nombre en la franja (y −112), el mismo con 2, 3 y 4.
static constexpr HuecoTalla S_FOCO[] = {{24, {222, 222, 222}}};
static constexpr HuecoTalla S_FIN[] = {{32, {280, 280, 280}}};
static constexpr HuecoTalla S_MESA[] = {{24, {308, 113, 70}}, {14, {307, 135, 83}}};
// DOS Y DOS con 2 y 3 es como MESA (Disposicion::DosYDos); con 4, su hueco.
static constexpr HuecoTalla S_DOS[] = {{24, {308, 113, 60}}, {14, {307, 135, 66}}};
// La ruleta (paso 74.6): el nombre dentro de su ficha (un círculo de r 40 con su borde y 3 px de
// aire, el mismo con 2, 3 y 4) y el del elegido en el disco del centro (r 92, su borde y 3 px de
// aire, a la altura del nombre con y sin "T1").
static constexpr HuecoTalla S_FICHA[] = {{24, {61, 61, 61}}, {14, {64, 64, 64}}};
static constexpr HuecoTalla S_CENTRO_RULETA[] = {
    {40, {154, 154, 154}}, {32, {158, 158, 158}}, {24, {161, 161, 161}}};

// El selector (paso 69.3): lo que cabe en un círculo de SELECTOR_LADO px, dentro de su borde
// de elegido y con 3 px de aire (el mismo con 2, 3 y 4: los círculos no cambian de tamaño).
static constexpr HuecoTalla S_SELECTOR[] = {{20, {74, 74, 74}}, {14, {74, 74, 74}}};

// La píldora de la cabecera de LISTA (paso 69.4): lo que deja al nombre delante del " ATTACKS"
// (el más ancho de los dos idiomas), a la altura de la píldora (el mismo con 2, 3 y 4): el peor
// de la 20 (153 px) no cabe, el de la 14 (106) sí.
static constexpr HuecoTalla S_PILDORA_LISTA[] = {{20, {99, 99, 99}}, {14, {126, 126, 126}}};

// Las tarjetas de FOCO (paso 69.6): lo de dentro de la de 72 px con 6 de aire a cada lado (la
// elegida es más ancha); el mismo con 2, 3 y 4.
static constexpr HuecoTalla S_TARJETA[] = {{14, {60, 60, 60}}};

struct TablaSitio {
  const HuecoTalla *t;
  int n;
};

template <int N>
static constexpr TablaSitio s_tabla(const HuecoTalla (&t)[N]) {
  return {t, N};
}

static TablaSitio s_sitio(SitioNombre s) {
  switch (s) {
    case SitioNombre::Frente: return s_tabla(S_FRENTE);
    case SitioNombre::Lista: return s_tabla(S_LISTA);
    case SitioNombre::Foco: return s_tabla(S_FOCO);
    case SitioNombre::Fin: return s_tabla(S_FIN);
    case SitioNombre::Mesa: return s_tabla(S_MESA);
    case SitioNombre::DosYDos: return s_tabla(S_DOS);
    case SitioNombre::Ficha: return s_tabla(S_FICHA);
    case SitioNombre::CentroRuleta: return s_tabla(S_CENTRO_RULETA);
    case SitioNombre::Selector: return s_tabla(S_SELECTOR);
    case SitioNombre::PildoraLista: return s_tabla(S_PILDORA_LISTA);
    case SitioNombre::Tarjeta: return s_tabla(S_TARJETA);
  }
  return {nullptr, 0};
}

int nombre_tallas(SitioNombre s, int (&tallas)[4]) {
  const TablaSitio t = s_sitio(s);
  int n = 0;
  for (int i = 0; i < t.n && n < 4; i++) tallas[n++] = t.t[i].talla;
  return n;
}

int nombre_hueco(SitioNombre s, int talla, int jugadores) {
  if (jugadores < MESA_JUGADORES_MIN || jugadores > JUGADORES_MAX) return 0;
  const TablaSitio t = s_sitio(s);
  for (int i = 0; i < t.n; i++) {
    if (t.t[i].talla == talla) return t.t[i].hueco[jugadores - MESA_JUGADORES_MIN];
  }
  return 0;
}

NombresVista nombres_vista(const ConfigPartida &c, SitioNombre s, AnchoTexto ancho) {
  NombresVista v;
  const int n = std::clamp(c.jugadores, MESA_JUGADORES_MIN, JUGADORES_MAX);
  bool alguno = false;
  for (int j = 0; j < n; j++) {
    if (!nombre_valido(c.nombres[j])) continue;
    nombre_copiar(v.nombre[j], c.nombres[j]);
    alguno = alguno || !nombre_vacio(v.nombre[j]);
  }
  if (!alguno || ancho == nullptr) return NombresVista{};
  int tallas[4];
  const int k = nombre_tallas(s, tallas);
  for (int i = 0; i < k; i++) {
    const int hueco = nombre_hueco(s, tallas[i], n);
    bool caben = hueco > 0;
    for (int j = 0; j < n && caben; j++) {
      if (!nombre_vacio(v.nombre[j])) caben = ancho(v.nombre[j], tallas[i]) <= hueco;
    }
    if (caben) {
      v.talla = tallas[i];
      return v;
    }
  }
  return NombresVista{};
}
