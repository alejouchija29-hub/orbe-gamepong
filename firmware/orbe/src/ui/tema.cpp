// tema.cpp — Colores de la interfaz, en una tabla, sin LVGL.
// Cada fondo es el acento oscurecido hasta que el texto blanco contrasta de sobra con
// él (pruebas/prueba_tema.cpp comprueba que pase de 4,5:1, el mínimo de las WCAG para
// texto normal). Los de la batería van sin fondo propio, sobre el de cada sección y el
// de cada jugador, y la prueba les pide lo mismo sobre todos ellos.
// Los de la paleta de los jugadores se eligieron para que se distingan entre sí y de los
// contadores: la prueba mide su contraste (WCAG) y su distancia de color (ΔE en CIELAB)
// entre los 8, porque cada jugador puede llevar cualquiera.

#include "tema.h"

// static: se construye una vez y vive siempre (tema_oscuro() devuelve una referencia).
static const Tema s_oscuro = {
  {
    {0x3DD68C, 0x0B2418},   // Continuar: verde
    {0xF5C451, 0x2A200B},   // NuevaPartida: oro
    {0xFF6B57, 0x2A0F0C},   // Herramientas: coral
    {0x4DA3FF, 0x0B1B30},   // Formato: azul
    {0xB48CFF, 0x1E1430},   // Dispositivo: morado (el de J4)
    {0xAEAEB2, 0x1C1C1E},   // Neutro: gris (el empate)
  },
  0xFFFFFF,   // texto
  184,        // opa_secundario: 72 % (184 / 255)
  71,         // opa_punto_inactivo: 28 % (71 / 255)
  0x8E8E93,   // bateria_normal: gris
  0xFFB000,   // bateria_baja: ámbar
  0xFF453A,   // bateria_critica: rojo (el de letal)
  {
    {0x4DA3FF, 0x0B1B30},   // 0 AZUL (el de FORMATO; J1 de serie)
    {0xFF7AC8, 0x2E0E22},   // 1 ROSA (J2 de serie)
    {0x5CE1E6, 0x062629},   // 2 TURQUESA (J3 de serie)
    {0xB48CFF, 0x1E1430},   // 3 VIOLETA (J4 de serie)
    {0xC8CCD8, 0x1D2027},   // 4 PLATA
    {0xE6CF9E, 0x29231A},   // 5 ARENA
    {0xD4F03C, 0x1F2610},   // 6 LIMA
    {0xF062F5, 0x2B0B2D},   // 7 FUCSIA
  },
  0x34C759,   // contador_veneno: verde
  0xFFB000,   // contador_comandante: ámbar (el de bateria_baja)
  0x2A99BD,   // contador_impuesto: azul acero
  0xF2D15C,   // contador_oro: tono "gold"
  0xB5E550,   // contador_lima: tono "lime"
  0x5FE0B0,   // contador_menta: tono "mint"
  0x6CB8FF,   // contador_cielo: tono "sky"
  0xC4A3FF,   // contador_lila: tono "lilac"
  0xF27AD9,   // contador_magenta: tono "magenta"
  0xFF9CC2,   // contador_rosa: tono "pink"
  0xDCC592,   // contador_arena: tono "sand"
  0xFF453A,   // letal: rojo
  0xF5C451,   // meta: oro (el acento de NUEVA PARTIDA)
  0x000000,   // mesa_separador: negro
  153,        // opa_apagado: 60 % (153 / 255)
  0xD32F2F,   // cambio_malo: rojo oscuro (blanco encima a 4,5:1 o más)
  0x1B7F37,   // cambio_bueno: verde oscuro (lo mismo)
  0x0A0A0B,   // mesa_apagado_fondo: casi negro, más oscuro que los de la paleta
  0x7C7C80,   // mesa_apagado_texto: gris, a 4,5:1 o más sobre ese fondo
  117,        // opa_atenuado: 46 % (117 / 255; al 45 % el blanco no llega a 4,5:1 en todos)
  128,        // mesa_atenuado: el fondo, a medio camino hacia el negro (128 / 255)
  0x5C5C60,   // mesa_centro_borde: gris, a 3,15:1 sobre el negro de mesa_separador
  219,        // radial_velo_opa: 86 % (219 / 255)
  217,        // selector_velo_opa: 85 % (217 / 255)
  92,         // boton_aro_opa: 36 % (92 / 255; al 35 %, 89, el negro de FOCO se queda en 3,0:1)
};

const Tema &tema_oscuro() { return s_oscuro; }

ColoresSeccion tema_seccion(const Tema &t, SeccionMenu s) {
  const int i = static_cast<int>(s);
  // Un enum class puede llevar cualquier int con static_cast: se acota para no leer
  // fuera de la tabla.
  if (i < 0 || i >= TEMA_SECCIONES) return t.secciones[0];
  return t.secciones[i];
}

ColoresJugador tema_color(const Tema &t, int color) {
  if (color < 0 || color >= TEMA_PALETA) return t.paleta[0];
  return t.paleta[color];
}

uint32_t tema_medidor(const Tema &t, TonoContador tono, uint32_t acento) {
  return tono == TonoContador::Vidas ? acento : tema_tono(t, tono).color;
}

uint32_t tema_cambio(const Tema &t, bool malo) { return malo ? t.cambio_malo : t.cambio_bueno; }

uint32_t tema_mezcla(uint32_t frente, uint32_t fondo, uint8_t opa) {
  uint32_t r = 0;
  for (int desp = 16; desp >= 0; desp -= 8) {
    const uint32_t f = (frente >> desp) & 0xFF;
    const uint32_t b = (fondo >> desp) & 0xFF;
    const uint32_t c = (f * opa + b * (255u - opa) + 127u) / 255u;
    r |= c << desp;
  }
  return r;
}

uint32_t tema_atenuado(const Tema &t, uint32_t fondo) {
  return tema_mezcla(0x000000, fondo, t.mesa_atenuado);
}

ColoresPildora tema_pildora(const Tema &t, int color, bool deducida, bool nadie) {
  if (nadie) {
    const uint32_t f = t.mesa_separador;
    return {f, t.mesa_apagado_texto, tema_mezcla(t.texto, f, t.opa_secundario)};
  }
  const ColoresJugador j = tema_color(t, color);
  if (deducida) {
    return {j.fondo, tema_mezcla(j.acento, j.fondo, t.opa_secundario),
            tema_mezcla(t.texto, j.fondo, t.opa_secundario)};
  }
  return {j.fondo, j.acento, t.texto};
}

ColorTono tema_tono(const Tema &t, TonoContador tono) {
  switch (tono) {
    case TonoContador::Vidas: return {t.texto, t.opa_secundario};
    case TonoContador::Veneno: return {t.contador_veneno, 255};
    case TonoContador::Comandante: return {t.contador_comandante, 255};
    case TonoContador::Impuesto: return {t.contador_impuesto, 255};
    case TonoContador::Oro: return {t.contador_oro, 255};
    case TonoContador::Lima: return {t.contador_lima, 255};
    case TonoContador::Menta: return {t.contador_menta, 255};
    case TonoContador::Cielo: return {t.contador_cielo, 255};
    case TonoContador::Lila: return {t.contador_lila, 255};
    case TonoContador::Magenta: return {t.contador_magenta, 255};
    case TonoContador::Rosa: return {t.contador_rosa, 255};
    case TonoContador::Arena: return {t.contador_arena, 255};
    case TonoContador::Letal: return {t.letal, 255};
    case TonoContador::Meta: return {t.meta, 255};
  }
  return {t.texto, 255};
}
