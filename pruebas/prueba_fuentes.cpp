// prueba_fuentes.cpp — Las fuentes de los textos (montserrat_texto_14/24/32/40, paso 33)
// miden lo mismo que las Montserrat integradas de LVGL que sustituirán, y el medidor de
// las pruebas (medida_fuente) mide como LVGL. Se compila y ejecuta con
// pruebas/ejecutar.sh.
//
// Las tablas de aquí son las que había copiadas a mano en las pruebas hasta el paso 33,
// medidas sobre lv_font_montserrat_14/24/32/40.c de LVGL 9.6: las demás pruebas ya miden
// al momento con las fuentes nuevas, y esta comprueba que con ellas sale lo mismo.

#include <cmath>
#include <cstdio>
#include <cstring>

#include "medida_fuente.h"
#include "comprobar.h"
#include "ui/mesa.h"
#include "ui/pagina_radial.h"

struct Medida {
  const char *texto;
  int px;
};

// Anchos (px) en la Montserrat 32: los rótulos de las páginas.
static const Medida s_m32[] = {
  {"CONTINUAR", 202}, {"NUEVA PARTIDA", 272}, {"HERRAMIENTAS", 265}, {"FORMATO", 169},
  {"DISPOSITIVO", 214}, {"DADO", 102},        {"MONEDA", 154},       {"JUGADORES", 206},
  {"VIDAS", 101},     {"VENENO", 143},        {"COMANDANTE", 245},   {"BRILLO", 122},
  {"ATENUAR", 159},   {"APAGAR", 139},        {"BATERIA", 142},      {"SEGUIR", 124},
  {"REINICIAR", 169}, {"SALIR AL MENU", 258}, {"NO", 53},            {"SI", 30},
  {"DESCARTAR", 200}, {"TERMINAR", 176},      {"CORREGIR", 175},     {"EMPATE", 136},
  {"JUGADOR 1", 186}, {"JUGADOR 2", 192},     {"JUGADOR 3", 192},    {"JUGADOR 4", 195},
  {"VISTA", 93},      {"COLORES", 160},       {"COLOR J1", 156},     {"COLOR J2", 162},
  {"COLOR J3", 162},  {"COLOR J4", 165},
};
// En la Montserrat 24: subtítulos, el pie de la moneda y "Jn" de la mesa y la lista.
// Algunos ya no salen en pantalla ("SIN GUARDAR", "BORRAR PARTIDA?", "PANTALLA Y
// BATERIA"): se quedan como muestras medidas sobre las integradas, que es lo que se prueba.
static const Medida s_m24[] = {
  {"PARTIDA A MEDIAS", 239}, {"DADOS Y SORTEOS", 238}, {"DADO Y MONEDA", 223}, {"PANTALLA Y BATERIA", 266},
  {"JUGADORES Y VIDAS", 261},
  {"CARA O CRUZ", 171},      {"4 JUG / 40 VIDAS", 207}, {"4 JUG / 999 VIDAS", 220},
  {"2 JUG / 999 VIDAS", 218}, {"2 JUG / 1 VIDA", 167},
  {"A LA PARTIDA", 172},      {"DESDE CERO", 163},      {"SE GUARDA", 148},
  {"BORRAR PARTIDA?", 235},
  {"SIN GUARDAR", 176},       {"GANA LA PARTIDA", 229}, {"VOLVER AL MENU", 222},
  {"SEGUIR JUGANDO", 227},    {"NADIE EN PIE", 169},
  {"CARA", 70},              {"CRUZ", 69},
  {"J1", 21},                {"J2", 26},              {"J3", 26},              {"J4", 28},
  {"444", 48},               {"-99", 39},
};
// En la Montserrat 40: valores de las páginas y números de los dados.
static const Medida s_m40[] = {
  {"NUNCA", 155}, {"10 MIN", 136}, {"5 MIN", 117}, {"2 MIN", 117}, {"1 MIN", 109},
  {"30 S", 86},   {"15 S", 74},    {"999", 75},    {"40", 54},     {"20", 50},
  {"SI", 37},     {"NO", 67},      {"1", 15},      {"2", 23},      {"3", 23},
  {"4", 27},      {"5", 23},
  {"6", 25},      {"7", 24},       {"8", 26},      {"9", 25},      {"10", 42},
  {"11", 30},     {"12", 38},      {"13", 38},     {"14", 42},     {"15", 38},
  {"16", 40},     {"17", 39},      {"18", 41},     {"19", 40},
  {"FRENTE", 165}, {"UNO", 99}, {"LISTA", 111}, {"FOCO", 121}, {"MESA", 119},
  {"AZUL", 111},   {"ROSA", 117}, {"TURQUESA", 231}, {"VIOLETA", 176}, {"PLATA", 132},
  {"ARENA", 147},  {"LIMA", 103}, {"FUCSIA", 152},
};
// En la Montserrat 14: "Jn" de los círculos de COLORES y "VIDAS" de la mesa y la lista.
static const Medida s_m14[] = {
  {"J1", 12}, {"J2", 15}, {"J3", 15}, {"J4", 16}, {"VIDAS", 44},
};

// La caja de la tinta de los rótulos de la partida y de "Jn" en la Montserrat 24, en x:
// respecto al centro de una etiqueta de su ancho (los de la partida) o a la pluma (los
// "Jn" de la lista).
struct Caja {
  const char *texto;
  int izquierda, derecha;
};
static const Caja s_caja24_centrada[] = {
  {"JUGADOR 1", -71, 68},       {"JUGADOR 2", -74, 71},       {"JUGADOR 3", -74, 71},
  {"JUGADOR 4", -75, 73},       {"VIDAS", -40, 37},           {"VENENO", -56, 54},
  {"COMANDANTE J1", -106, 104}, {"COMANDANTE J2", -108, 108}, {"COMANDANTE J3", -108, 108},
  {"COMANDANTE J4", -109, 110},
};
static const Caja s_caja24_pluma[] = {{"J1", -1, 19}, {"J2", -1, 25}, {"J3", -1, 25}, {"J4", -1, 28}};

// Los dígitos de la Montserrat 24 (avance en 1/16 de px, ancho de la caja y su x; '-' y
// '0'..'9') y su kerning por parejas, como estaban en la prueba de la partida de UNO (borrada en el paso 73).
struct Glifo {
  char letra;
  int adv_w, box_w, ofs_x;
};
static const Glifo s_digitos24[] = {
  {'-', 147, 7, 1},  {'0', 256, 14, 1}, {'1', 142, 7, 0},  {'2', 220, 13, 0},
  {'3', 220, 13, 0}, {'4', 257, 16, 0}, {'5', 220, 13, 0}, {'6', 237, 14, 1},
  {'7', 230, 14, 0}, {'8', 247, 14, 1}, {'9', 237, 14, 0},
};
struct KernPar {
  char a, b;
  int kv;
};
static const KernPar s_kern24[] = {
  {'-', '-', 1},  {'-', '0', 3},  {'-', '1', -7}, {'-', '2', -5}, {'-', '3', -8},
  {'-', '4', 3},  {'-', '6', 3},  {'-', '7', -4}, {'0', '-', 3},  {'0', '1', -1},
  {'0', '2', -1}, {'0', '3', -4}, {'0', '7', -3}, {'2', '-', -3}, {'2', '0', -1},
  {'2', '4', -7}, {'2', '6', -1}, {'2', '7', -1}, {'3', '2', -2}, {'3', '3', -2},
  {'3', '5', -4}, {'3', '7', -5}, {'4', '-', 4},  {'4', '1', -10}, {'4', '2', -1},
  {'4', '3', -5}, {'4', '5', -1}, {'4', '7', -18}, {'4', '8', 4}, {'4', '9', -3},
  {'5', '2', -2}, {'5', '3', -2}, {'5', '5', -2}, {'5', '7', -5}, {'6', '-', 2},
  {'6', '7', -3}, {'7', '-', -19}, {'7', '0', -8}, {'7', '1', 4}, {'7', '3', -3},
  {'7', '4', -25}, {'7', '5', -7}, {'7', '6', -8}, {'7', '8', -7}, {'9', '-', 3},
  {'9', '1', -1}, {'9', '2', -1}, {'9', '3', -4}, {'9', '7', -3},
};

// Lo lejos que llegaba la tinta de cada número de los dados en lv_font_montserrat_40, en
// px desde el eje del dado (el centro de su etiqueta de 120, con la línea de 44: a 22 px
// de arriba), redondeado hacia arriba.
static const Medida s_r40[] = {
  {"1", 17},  {"2", 18},  {"3", 18},  {"4", 16},  {"5", 17},  {"6", 17},  {"7", 18},
  {"8", 16},  {"9", 17},  {"10", 26}, {"11", 21}, {"12", 24}, {"13", 24}, {"14", 26},
  {"15", 24}, {"16", 25}, {"17", 25}, {"18", 26}, {"19", 25}, {"20", 28},
};

template <int N>
static void s_comprobar_anchos(const lv_font_t &f, const Medida (&tabla)[N]) {
  for (const Medida &m : tabla) {
    const int px = fuente_ancho(f, m.texto);
    COMPROBAR(px == m.px);
    if (px != m.px) std::printf("  \"%s\": %d (antes %d)\n", m.texto, px, m.px);
  }
}

static void prueba_altos() {
  COMPROBAR(fuente_alto(montserrat_texto_14) == 16 && fuente_base(montserrat_texto_14) == 3);
  // La 24 sigue en 27 con el signo menos (paso 36): es bajo, no sube la línea. Tampoco el
  // punto medio (paso 59), en la 14 y la 24.
  COMPROBAR(fuente_alto(montserrat_texto_24) == 27 && fuente_base(montserrat_texto_24) == 5);
  // La 20 (paso 63), 4 px más baja: vista_pagina la baja 2 px para centrarla como la 24.
  COMPROBAR(fuente_alto(montserrat_texto_20) == 23 && fuente_base(montserrat_texto_20) == 4);
  COMPROBAR(fuente_alto(montserrat_texto_32) == 35 && fuente_base(montserrat_texto_32) == 6);
  // La 40, 1 px más alta que la integrada (44) con la misma base: lv_font_conv 1.5.3 la
  // calcula con los glifos que lleva, y las tildes de las mayúsculas suben la línea (sin
  // ellas sería de 43; la integrada llega a 44 por sus símbolos de FontAwesome).
  COMPROBAR(fuente_alto(montserrat_texto_40) == 45 && fuente_base(montserrat_texto_40) == 8);
}

// Lo que lleva cada una: ASCII hasta 0x5F (sin minúsculas); salvo la 14, las tildes, la
// Ñ, la Ü, ¡ y ¿; la 24 y la 20, el signo menos (U+2212, paso 36); la 14, la 20 y la 24, el
// punto medio (U+00B7, paso 59: "T7 · 2:14", "12 TURNOS · 34:12"). La 20 (paso 63) lleva lo
// mismo que la 24: es la del subtítulo que no cabe en ella. Los símbolos de la batería
// y del USB, ya en ninguna: están en montserrat_bateria_20 (prueba_bateria).
static void prueba_glifos() {
  const lv_font_t *const fuentes[] = {&montserrat_texto_14, &montserrat_texto_20,
                                      &montserrat_texto_24, &montserrat_texto_32,
                                      &montserrat_texto_40};
  const uint32_t acentos[] = {0xA1, 0xBF, 0xC1, 0xC9, 0xCD, 0xD1, 0xD3, 0xDA, 0xDC};
  const uint32_t simbolos[] = {0xF240, 0xF241, 0xF242, 0xF243, 0xF244, 0xF287};
  for (const lv_font_t *f : fuentes) {
    for (uint32_t c = 0x20; c <= 0x5F; c++) COMPROBAR(fuente_glifo(*f, c) != 0);
    COMPROBAR(fuente_glifo(*f, 'a') == 0 && fuente_glifo(*f, 0x7E) == 0);
    COMPROBAR(fuente_glifo(*f, 0xE1) == 0);   // 'á': solo mayúsculas
    for (uint32_t c : acentos) COMPROBAR((fuente_glifo(*f, c) != 0) == (f != &montserrat_texto_14));
    for (uint32_t c : simbolos) COMPROBAR(fuente_glifo(*f, c) == 0);
    COMPROBAR((fuente_glifo(*f, 0x2212) != 0) ==
              (f == &montserrat_texto_20 || f == &montserrat_texto_24));
    COMPROBAR((fuente_glifo(*f, 0xB7) != 0) == (f == &montserrat_texto_14 ||
                                                f == &montserrat_texto_20 ||
                                                f == &montserrat_texto_24));
  }
  // El punto medio, estrecho (como un espacio, más o menos) y con tinta.
  COMPROBAR(fuente_ancho(montserrat_texto_24, "\xC2\xB7") > 0);
  COMPROBAR(fuente_ancho(montserrat_texto_14, "\xC2\xB7") > 0);
  COMPROBAR(fuente_tinta(montserrat_texto_14, "\xC2\xB7").hay);
  // El menos del cambio acumulado ("−3"): más ancho que el guion y como el "+".
  COMPROBAR(fuente_ancho(montserrat_texto_24, "\xE2\x88\x92") ==
            fuente_ancho(montserrat_texto_24, "+"));
  COMPROBAR(fuente_ancho(montserrat_texto_24, "\xE2\x88\x92") >
            fuente_ancho(montserrat_texto_24, "-"));
  // Un texto con un glifo que falta no se mide; uno con tildes (UTF-8), sí.
  COMPROBAR(fuente_ancho(montserrat_texto_32, "Vidas") == -1);
  COMPROBAR(fuente_ancho(montserrat_texto_14, "\xC3\x91") == -1);   // Ñ
  COMPROBAR(fuente_ancho(montserrat_texto_32, "\xC3\x91") > 0);
  COMPROBAR(fuente_ancho(montserrat_texto_32, "\xC3") == -1);       // UTF-8 cortado
  COMPROBAR(fuente_ancho(montserrat_texto_32, "") == 0);
}

static void prueba_anchos() {
  s_comprobar_anchos(montserrat_texto_32, s_m32);
  s_comprobar_anchos(montserrat_texto_24, s_m24);
  s_comprobar_anchos(montserrat_texto_40, s_m40);
  s_comprobar_anchos(montserrat_texto_14, s_m14);
}

// Las cajas de la tinta: centradas como las centra LVGL en una etiqueta de su ancho (la
// pluma, a -(ancho + 1) / 2 del centro) y desde la pluma. En vertical, las mayúsculas
// ocupan 17 px de la línea de 27 (de 5 a 22).
static void prueba_cajas() {
  for (const Caja &c : s_caja24_centrada) {
    const int ancho = fuente_ancho(montserrat_texto_24, c.texto);
    const TintaFuente t = fuente_caja(montserrat_texto_24, c.texto);
    const int pluma = -((ancho + 1) / 2);
    COMPROBAR(t.hay && t.izquierda + pluma == c.izquierda && t.derecha + pluma == c.derecha);
    COMPROBAR(t.arriba == 5 && t.abajo == 22);
  }
  for (const Caja &c : s_caja24_pluma) {
    const TintaFuente t = fuente_caja(montserrat_texto_24, c.texto);
    COMPROBAR(t.hay && t.izquierda == c.izquierda && t.derecha == c.derecha);
    // La caja de la 'J' empieza 1 px antes que su tinta.
    COMPROBAR(fuente_tinta(montserrat_texto_24, c.texto).izquierda == c.izquierda + 1);
  }
}

// Cada par de dígitos de la 24 avanza lo mismo que con la tabla de antes, y cada dígito
// tiene la misma caja.
static void prueba_digitos24() {
  for (const Glifo &a : s_digitos24) {
    const char solo[2] = {a.letra, 0};
    const TintaFuente t = fuente_caja(montserrat_texto_24, solo);
    COMPROBAR(t.izquierda == a.ofs_x && t.derecha - t.izquierda == a.box_w);
    for (const Glifo &b : s_digitos24) {
      int kv = 0;
      for (const KernPar &k : s_kern24) {
        if (k.a == a.letra && k.b == b.letra) kv = k.kv;
      }
      int w = a.adv_w + kv;
      if (w < 0) w = 0;
      COMPROBAR(fuente_avance(montserrat_texto_24, a.letra, b.letra) == (w + 8) >> 4);
    }
    COMPROBAR(fuente_avance(montserrat_texto_24, a.letra, 0) == (a.adv_w + 8) >> 4);
  }
}

// El número de los dados: la tinta de la 40 nueva es la de la integrada (los mismos
// glifos), 1 px más abajo en su línea, que es 1 px más alta. Medida desde el eje donde
// estaba con la integrada (14 px por encima de la línea base: 44 - 8 - 22), sale lo de
// antes. Ver prueba_numero_dado en prueba_pagina_menu.
static constexpr int DADO_EJE_SOBRE_BASE = 14;

static void prueba_numeros_dado() {
  const lv_font_t &f = montserrat_texto_40;
  const double eje_y = fuente_alto(f) - fuente_base(f) - DADO_EJE_SOBRE_BASE;
  for (const Medida &m : s_r40) {
    const int r = static_cast<int>(std::ceil(fuente_radio_tinta(f, m.texto, 120, eje_y)));
    COMPROBAR(r == m.px);
    if (r != m.px) std::printf("  dado \"%s\": %d (antes %d)\n", m.texto, r, m.px);
  }
}

// La batería (vista_bateria): su fuente, con solo lo que pinta, tiene la línea tan alta
// como su tinta. Cada símbolo avanza 25 (la tinta del USB, 26 × 17), y lo más ancho, el símbolo, un espacio y
// "100%", 80 px, dentro de su ancho máximo.
static void prueba_bateria() {
  const lv_font_t &f = montserrat_bateria_20;
  COMPROBAR(fuente_alto(f) == 17 && fuente_alto(f) == MESA_BATERIA_ALTO);
  COMPROBAR(fuente_base(f) == 1);
  const char *const niveles[] = {
    "\xEF\x89\x80", "\xEF\x89\x81", "\xEF\x89\x82", "\xEF\x89\x83", "\xEF\x89\x84",   // F240..F244
  };
  for (const char *s : niveles) COMPROBAR(fuente_ancho(f, s) == 25);
  const char *const usb = "\xEF\x8A\x87";   // F287
  COMPROBAR(fuente_ancho(f, usb) == 25);
  const TintaFuente tinta_usb = fuente_caja(f, usb);
  COMPROBAR(tinta_usb.derecha - tinta_usb.izquierda == 26);
  COMPROBAR(fuente_ancho(f, "100%") >= 0);
  const int mas_ancho = fuente_ancho(f, "\xEF\x89\x80 100%");
  COMPROBAR(mas_ancho == 25 + fuente_ancho(f, " ") + fuente_ancho(f, "100%"));
  COMPROBAR(mas_ancho == 80);
  COMPROBAR(mas_ancho <= 2 * MESA_BATERIA_MEDIO_ANCHO);
  // Solo lleva eso: lo demás queda en las fuentes de los textos.
  COMPROBAR(fuente_glifo(f, 'A') == 0 && fuente_glifo(f, 0x2212) == 0);
  for (uint32_t c = '0'; c <= '9'; c++) COMPROBAR(fuente_glifo(f, c) != 0);
  COMPROBAR(fuente_glifo(f, '%') != 0 && fuente_glifo(f, ' ') != 0);
}

// Dónde cae la batería (vista_bateria): su tinta, centrada y desde la fila de debajo de
// MESA_BATERIA_ARRIBA, a r ≤ 164 (el límite de la tinta de MESA) y lejos de las puntas del
// anillo (r = 171, 3 px de radio), con lo más ancho ("100%") y con el USB.
static void prueba_bateria_sitio() {
  const lv_font_t &f = montserrat_bateria_20;
  const char *const textos[] = {"\xEF\x89\x80 100%", "\xEF\x8A\x87"};
  const double pi = std::acos(-1.0);
  const double punta_x = 171.0 * std::cos(60.0 * pi / 180.0);
  const double punta_y = 171.0 * std::sin(60.0 * pi / 180.0);
  COMPROBAR(MESA_ANILLO_FIN == 420);   // 60° + 360
  for (const char *t : textos) {
    const int ancho = fuente_ancho(f, t);
    double radio = 0, punta = 1e9;
    COMPROBAR(fuente_pixeles(f, t, [&](int x, int y, int) {
      const double px = x + 0.5 - ancho / 2.0;
      const double py = y + 0.5 + MESA_BATERIA_ARRIBA + 1;
      radio = std::fmax(radio, std::hypot(px, py));
      punta = std::fmin(punta, std::hypot(std::fabs(px) - punta_x, py - punta_y) - 3.0);
    }));
    COMPROBAR(radio <= 164.0);
    COMPROBAR(punta >= 30.0);
    std::printf("prueba_fuentes: bateria r %.1f, a %.1f px de las puntas\n", radio, punta);
  }
}

// El símbolo de Bluetooth del radial (paso 77, montserrat_bluetooth_16): una fuente aparte con solo
// U+F293, para no subir la línea de la de la batería (17 px); y el grupo símbolo + hueco + la
// batería más ancha ("100%", 80 px) cabe en el disco del centro del radial, en su fila.
static void prueba_bluetooth() {
  const lv_font_t &f = montserrat_bluetooth_16;
  COMPROBAR(fuente_alto(f) <= MESA_BATERIA_ALTO);
  COMPROBAR(fuente_glifo(f, 0xF293) != 0 && fuente_glifo(f, 'A') == 0);
  const char *const bt = "\xEF\x8A\x93";   // F293
  const int ancho_bt = fuente_ancho(f, bt);
  COMPROBAR(ancho_bt > 0 && ancho_bt <= 16);
  const int ancho_bat = fuente_ancho(montserrat_bateria_20, "\xEF\x89\x80 100%");
  const double grupo = ancho_bt + PAGINA_RADIAL_BT_HUECO + ancho_bat;
  // La esquina de abajo del grupo, en la fila de la batería del radial (su centro a +42, 17 de alto).
  const double r = std::hypot(grupo / 2.0, PAGINA_RADIAL_BATERIA_DY + MESA_BATERIA_ALTO / 2.0);
  COMPROBAR(r <= RADIAL_CENTRO_R - 2);
  std::printf("prueba_fuentes: bluetooth %d px, grupo %.0f px, esquina a r %.1f (disco %d)\n", ancho_bt,
              grupo, r, RADIAL_CENTRO_R);
}

int main() {
  prueba_bluetooth();
  prueba_altos();
  prueba_glifos();
  prueba_anchos();
  prueba_cajas();
  prueba_digitos24();
  prueba_numeros_dado();
  prueba_bateria();
  prueba_bateria_sitio();

  return comprobar_resumen("prueba_fuentes");
}
