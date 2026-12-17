// prueba_tema.cpp — Pruebas de ui/tema en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "ui/arrastre.h"
#include "ui/aspecto_contador.h"
#include "ui/selector.h"
#include "ui/pagina_ruleta.h"
#include "ui/tema.h"

#include "juego_magic.h"

#include "comprobar.h"

static const SeccionMenu s_secciones[] = {
  SeccionMenu::Continuar,
  SeccionMenu::NuevaPartida,
  SeccionMenu::Herramientas,
  SeccionMenu::Formato,
  SeccionMenu::Dispositivo,
  SeccionMenu::Neutro,
};
static_assert(sizeof s_secciones / sizeof s_secciones[0] == TEMA_SECCIONES,
              "una por sección");

// Los tonos de contador con color propio (todos menos Vidas, en el texto, Letal y Meta),
// con el nombre del JSON para los avisos y el color que deben dar (paso 44: los 8 del
// catálogo del editor de la web, con el mismo hex).
struct TonoPrueba {
  TonoContador tono;
  const char *nombre;
  uint32_t color;
};
static const TonoPrueba s_tonos[] = {
  {TonoContador::Veneno, "poison", 0x34C759},
  {TonoContador::Comandante, "commander", 0xFFB000},
  {TonoContador::Impuesto, "tax", 0x2A99BD},
  {TonoContador::Oro, "gold", 0xF2D15C},
  {TonoContador::Lima, "lime", 0xB5E550},
  {TonoContador::Menta, "mint", 0x5FE0B0},
  {TonoContador::Cielo, "sky", 0x6CB8FF},
  {TonoContador::Lila, "lilac", 0xC4A3FF},
  {TonoContador::Magenta, "magenta", 0xF27AD9},
  {TonoContador::Rosa, "pink", 0xFF9CC2},
  {TonoContador::Arena, "sand", 0xDCC592},
};
static constexpr int S_TONOS_COLOR = sizeof s_tonos / sizeof s_tonos[0];
static_assert(S_TONOS_COLOR == static_cast<int>(TonoContador::Letal) - 1,
              "todos los tonos salvo Vidas, Letal y Meta");
static_assert(static_cast<int>(TonoContador::Meta) ==
                  static_cast<int>(TonoContador::Letal) + 1,
              "Meta, el último");

// Los nombres de la paleta, para los avisos (los de ui/menu, sin depender de él).
static const char *const s_paleta_nombres[TEMA_PALETA] = {
  "AZUL", "ROSA", "TURQUESA", "VIOLETA", "PLATA", "ARENA", "LIMA", "FUCSIA",
};

// Cuántos avisos ha habido: no fallan, se cuentan en el resumen.
static int s_avisos = 0;
static void avisar_lejos(const char *a, const char *b, double de, double minimo) {
  if (de >= minimo) return;
  s_avisos++;
  printf("AVISO prueba_tema: %s y %s a ΔE %.1f (< %.0f)\n", a, b, de, minimo);
}

// Los colores de serie de J1..J4 (ConfigPartida::colores): los 4 primeros de la paleta.
static constexpr int S_DE_SERIE = 4;

// Luminancia relativa de un color 0xRRGGBB, como la definen las WCAG 2: cada canal se
// pasa de sRGB a lineal y se pondera (el verde pesa más porque el ojo lo ve más claro).
static double luminancia(uint32_t rgb) {
  auto lineal = [](uint32_t c8) {
    const double c = c8 / 255.0;
    return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
  };
  return 0.2126 * lineal((rgb >> 16) & 0xFF) + 0.7152 * lineal((rgb >> 8) & 0xFF) +
         0.0722 * lineal(rgb & 0xFF);
}

// Contraste entre dos colores, de 1 (iguales) a 21 (blanco y negro).
static double contraste(uint32_t a, uint32_t b) {
  const double la = luminancia(a);
  const double lb = luminancia(b);
  const double claro = la > lb ? la : lb;
  const double oscuro = la > lb ? lb : la;
  return (claro + 0.05) / (oscuro + 0.05);
}

// Mezcla fg sobre bg con opacidad opa (0..255), canal a canal y redondeando, como la
// hace LVGL al dibujar con bg_opa o text_opa < 255: el color que se ve de verdad.
static uint32_t mezcla(uint32_t fg, uint32_t bg, int opa) {
  uint32_t r = 0;
  for (int desp = 16; desp >= 0; desp -= 8) {
    const int f = (fg >> desp) & 0xFF;
    const int b = (bg >> desp) & 0xFF;
    const int c = (f * opa + b * (255 - opa) + 127) / 255;
    r |= static_cast<uint32_t>(c) << desp;
  }
  return r;
}

// Color en CIELAB (L*, a*, b*), el espacio en el que la distancia se parece a cuánto
// distingue el ojo dos colores. Pasos: sRGB a lineal (umbral 0,04045 de la norma
// sRGB), lineal a XYZ con la matriz de sRGB (blanco D65), y XYZ a Lab con el blanco de
// referencia D65 (Xn 0,95047, Yn 1, Zn 1,08883).
struct Lab {
  double l, a, b;
};
static Lab lab(uint32_t rgb) {
  auto lineal = [](uint32_t c8) {
    const double c = c8 / 255.0;
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
  };
  const double r = lineal((rgb >> 16) & 0xFF);
  const double g = lineal((rgb >> 8) & 0xFF);
  const double b = lineal(rgb & 0xFF);
  const double x = 0.4124 * r + 0.3576 * g + 0.1805 * b;
  const double y = 0.2126 * r + 0.7152 * g + 0.0722 * b;
  const double z = 0.0193 * r + 0.1192 * g + 0.9505 * b;
  // f(t) de CIELAB: raíz cúbica, salvo muy cerca del negro, donde es una recta.
  auto f = [](double t) {
    const double d = 6.0 / 29.0;
    return t > d * d * d ? std::cbrt(t) : t / (3 * d * d) + 4.0 / 29.0;
  };
  const double fx = f(x / 0.95047);
  const double fy = f(y / 1.0);
  const double fz = f(z / 1.08883);
  return {116 * fy - 16, 500 * (fx - fy), 200 * (fy - fz)};
}

// ΔE*ab de 1976: la distancia euclídea en Lab. Unos 2,3 es lo mínimo que se nota; por
// encima de 30 son colores claramente distintos.
static double delta_e(uint32_t c1, uint32_t c2) {
  const Lab a = lab(c1);
  const Lab b = lab(c2);
  return std::sqrt((a.l - b.l) * (a.l - b.l) + (a.a - b.a) * (a.a - b.a) +
                   (a.b - b.b) * (a.b - b.b));
}

static void prueba_valores() {
  const Tema &t = tema_oscuro();
  COMPROBAR(tema_seccion(t, SeccionMenu::Continuar).acento == 0x3DD68C);
  COMPROBAR(tema_seccion(t, SeccionMenu::Continuar).fondo == 0x0B2418);
  COMPROBAR(tema_seccion(t, SeccionMenu::NuevaPartida).acento == 0xF5C451);
  COMPROBAR(tema_seccion(t, SeccionMenu::NuevaPartida).fondo == 0x2A200B);
  COMPROBAR(tema_seccion(t, SeccionMenu::Herramientas).acento == 0xFF6B57);
  COMPROBAR(tema_seccion(t, SeccionMenu::Herramientas).fondo == 0x2A0F0C);
  COMPROBAR(tema_seccion(t, SeccionMenu::Formato).acento == 0x4DA3FF);
  COMPROBAR(tema_seccion(t, SeccionMenu::Formato).fondo == 0x0B1B30);
  COMPROBAR(tema_seccion(t, SeccionMenu::Dispositivo).acento == 0xB48CFF);
  COMPROBAR(tema_seccion(t, SeccionMenu::Dispositivo).fondo == 0x1E1430);
  COMPROBAR(tema_seccion(t, SeccionMenu::Neutro).acento == 0xAEAEB2);
  COMPROBAR(tema_seccion(t, SeccionMenu::Neutro).fondo == 0x1C1C1E);
  COMPROBAR(t.texto == 0xFFFFFF);
  // Los de la batería: el rojo de crítica es el de letal (con el 0xFF3B30 de antes, sin
  // la píldora, no llegaba a 4,5:1 sobre el fondo de J3).
  COMPROBAR(t.bateria_normal == 0x8E8E93);
  COMPROBAR(t.bateria_baja == 0xFFB000);
  COMPROBAR(t.bateria_critica == 0xFF453A);
  COMPROBAR(t.bateria_critica == t.letal);
  // El subtítulo se ve menos que el rótulo, y los puntos vacíos menos aún.
  COMPROBAR(t.opa_secundario > t.opa_punto_inactivo);
  COMPROBAR(t.opa_secundario < 255 && t.opa_punto_inactivo > 0);
  // La paleta de los jugadores (paso 32) y los contadores de la partida.
  COMPROBAR(tema_color(t, 0).acento == 0x4DA3FF && tema_color(t, 0).fondo == 0x0B1B30);
  COMPROBAR(tema_color(t, 1).acento == 0xFF7AC8 && tema_color(t, 1).fondo == 0x2E0E22);
  COMPROBAR(tema_color(t, 2).acento == 0x5CE1E6 && tema_color(t, 2).fondo == 0x062629);
  COMPROBAR(tema_color(t, 3).acento == 0xB48CFF && tema_color(t, 3).fondo == 0x1E1430);
  COMPROBAR(tema_color(t, 4).acento == 0xC8CCD8 && tema_color(t, 4).fondo == 0x1D2027);
  COMPROBAR(tema_color(t, 5).acento == 0xE6CF9E && tema_color(t, 5).fondo == 0x29231A);
  COMPROBAR(tema_color(t, 6).acento == 0xD4F03C && tema_color(t, 6).fondo == 0x1F2610);
  COMPROBAR(tema_color(t, 7).acento == 0xF062F5 && tema_color(t, 7).fondo == 0x2B0B2D);
  COMPROBAR(t.contador_veneno == 0x34C759);
  COMPROBAR(t.contador_comandante == 0xFFB000);
  COMPROBAR(t.contador_impuesto == 0x2A99BD);
  COMPROBAR(t.contador_oro == 0xF2D15C);
  COMPROBAR(t.contador_lima == 0xB5E550);
  COMPROBAR(t.contador_menta == 0x5FE0B0);
  COMPROBAR(t.contador_cielo == 0x6CB8FF);
  COMPROBAR(t.contador_lila == 0xC4A3FF);
  COMPROBAR(t.contador_magenta == 0xF27AD9);
  COMPROBAR(t.contador_rosa == 0xFF9CC2);
  COMPROBAR(t.contador_arena == 0xDCC592);
  for (const TonoPrueba &p : s_tonos) COMPROBAR(tema_tono(t, p.tono).color == p.color);
  COMPROBAR(t.letal == 0xFF453A);
  // La mesa (paso 28): rayas negras y el número de los no elegidos al 60 %, menos
  // que el subtítulo (se ve menos que VIDAS del elegido, pero no tanto como un punto vacío).
  COMPROBAR(t.mesa_separador == 0x000000);
  COMPROBAR(t.opa_apagado == 153);
  COMPROBAR(t.opa_apagado < t.opa_secundario && t.opa_apagado > t.opa_punto_inactivo);
  // El atenuado de la mesa (paso 54): el número al 46 %, menos que el apagado de LISTA, y el
  // fondo a medio camino hacia el negro.
  COMPROBAR(t.opa_atenuado == 117 && t.mesa_atenuado == 128);
  COMPROBAR(t.opa_atenuado < t.opa_apagado && t.opa_atenuado > t.opa_punto_inactivo);
  COMPROBAR(tema_atenuado(t, 0x000000) == 0x000000);
  COMPROBAR(tema_atenuado(t, 0xFFFFFF) == tema_mezcla(0x000000, 0xFFFFFF, 128));
  // Siempre el mismo tema: la referencia no cambia de una llamada a otra.
  COMPROBAR(&tema_oscuro() == &t);
}

// Que cada sección se distinga de las demás de un vistazo, también las dos de ajustes
// (FORMATO y DISPOSITIVO), que van una al lado de la otra en el menú. Con la paleta de
// ahora (ΔE76), las más cercanas son Formato y Dispositivo (azul y morado), 35,4: el
// mínimo es 30, el mismo que entre dos jugadores cualesquiera. El gris de Neutro (el
// empate) queda a 51,5 del azul de Formato, el más cercano.
static void prueba_secciones_distintas() {
  const Tema &t = tema_oscuro();
  for (int i = 0; i < TEMA_SECCIONES; i++) {
    const ColoresSeccion a = tema_seccion(t, s_secciones[i]);
    COMPROBAR(a.acento != a.fondo);
    for (int j = i + 1; j < TEMA_SECCIONES; j++) {
      const ColoresSeccion b = tema_seccion(t, s_secciones[j]);
      COMPROBAR(a.acento != b.acento);
      COMPROBAR(a.fondo != b.fondo);
      COMPROBAR(delta_e(a.acento, b.acento) >= 30);
    }
  }
}

static void prueba_contraste() {
  // El rótulo blanco se lee sobre el fondo de cada sección (4,5:1, el mínimo de las
  // WCAG para texto normal), y el acento se distingue de su fondo.
  const Tema &t = tema_oscuro();
  COMPROBAR(std::fabs(contraste(0xFFFFFF, 0x000000) - 21.0) < 0.01);   // la cuenta
  for (const SeccionMenu s : s_secciones) {
    const ColoresSeccion c = tema_seccion(t, s);
    COMPROBAR(contraste(t.texto, c.fondo) >= 4.5);
    COMPROBAR(contraste(c.acento, c.fondo) >= 4.5);
    // La batería va sin fondo, directamente sobre el de la sección (vista_bateria):
    // normal, baja y crítica.
    COMPROBAR(contraste(t.bateria_normal, c.fondo) >= 4.5);
    COMPROBAR(contraste(t.bateria_baja, c.fondo) >= 4.5);
    COMPROBAR(contraste(t.bateria_critica, c.fondo) >= 4.5);
  }
}

// Sobre el fondo de cada color de la paleta (cualquier jugador puede llevar cualquiera)
// se lee todo lo que se pinta en la partida: el número y "VIDAS" (blanco, y blanco al
// opa_secundario: lo que se ve es su mezcla con el fondo), "JUGADOR n" (el acento), el
// rojo de letal y los rótulos de los contadores (todos sus tonos, prueba_tonos_contraste).
// 4,5:1 es el mínimo de las WCAG para texto normal; el número es enorme, pero se pide lo
// mismo.
// Las pantallas DADO y MONEDA (pasos 74.3 y 74.5), sobre el fondo de HERRAMIENTAS: los dados
// pequeños y sus números, en el acento (4,5:1: son texto); el total en blanco; el pie, "TOTAL"
// y las tiradas viejas, en blanco a opa_secundario (4,5:1); y las fichas de la moneda (no son
// texto: 3:1), llenas o huecas, la última opaca y las demás a opa_secundario.
static void prueba_contraste_tirada() {
  const Tema &t = tema_oscuro();
  const ColoresSeccion c = tema_seccion(t, SeccionMenu::Herramientas);
  COMPROBAR(contraste(c.acento, c.fondo) >= 4.5);
  COMPROBAR(contraste(t.texto, c.fondo) >= 4.5);
  COMPROBAR(contraste(mezcla(t.texto, c.fondo, t.opa_secundario), c.fondo) >= 4.5);
  // Una ficha vieja: su borde (o su relleno) en el acento a opa_secundario sobre el fondo.
  COMPROBAR(contraste(mezcla(c.acento, c.fondo, t.opa_secundario), c.fondo) >= 3.0);
  // Y se nota que es la vieja: menos contraste que la última, que va opaca.
  COMPROBAR(contraste(mezcla(c.acento, c.fondo, t.opa_secundario), c.fondo) <
            contraste(c.acento, c.fondo));
}

// QUIÉN EMPIEZA con fichas (paso 74.6), sobre el negro de la mesa y con cada color de la paleta
// en cualquier ficha: el nombre en su acento sobre su fondo (4,5:1); lo apagado (su acento a
// opa_atenuado sobre su fondo atenuado, y su borde, del mismo color, sobre el negro) a 2:1: no es
// texto activo y es lo mismo que en las cuñas de antes; la luz (su acento a RULETA_LUZ_OPA sobre
// el negro) se nota sobre el negro y deja ver el borde de su ficha (3:1); las rayas del destello
// (las largas, 3:1; las cortas, 2:1); y en el disco del elegido, "EMPIEZA" y "T1" (blanco a
// opa_secundario) y su nombre, 4,5:1 sobre su fondo, con el borde a 3:1.
static void prueba_contraste_ruleta() {
  const Tema &t = tema_oscuro();
  const uint32_t negro = t.mesa_separador;
  double apagado_min = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador c = tema_color(t, j);
    const uint32_t apagado = tema_atenuado(t, c.fondo);
    const uint32_t rotulo_apagado = mezcla(c.acento, apagado, t.opa_atenuado);
    COMPROBAR(contraste(c.acento, c.fondo) >= 4.5);
    COMPROBAR(contraste(rotulo_apagado, apagado) >= 2.0);   // lo apagado (no es texto activo)
    COMPROBAR(contraste(rotulo_apagado, negro) >= 2.0);
    COMPROBAR(contraste(rotulo_apagado, apagado) < contraste(c.acento, c.fondo));
    apagado_min = std::min({apagado_min, contraste(rotulo_apagado, apagado),
                            contraste(rotulo_apagado, negro)});
    COMPROBAR(contraste(c.acento, negro) >= 3.0);
    const uint32_t luz = mezcla(c.acento, negro, RULETA_LUZ_OPA);
    COMPROBAR(contraste(luz, negro) >= 1.3);
    COMPROBAR(contraste(c.acento, luz) >= 3.0);
    COMPROBAR(contraste(luz, negro) < contraste(c.acento, negro));
    COMPROBAR(contraste(mezcla(c.acento, negro, RULETA_RAYA_CORTA_OPA), negro) >= 2.0);
    COMPROBAR(contraste(mezcla(t.texto, c.fondo, t.opa_secundario), c.fondo) >= 4.5);
    COMPROBAR(contraste(c.acento, c.fondo) >= 3.0);
  }
  // El disco de "?": el borde gris sobre el negro (3:1) y el "?" en blanco.
  COMPROBAR(contraste(t.mesa_centro_borde, negro) >= 3.0);
  COMPROBAR(contraste(t.texto, negro) >= 4.5);
  printf("prueba_tema: ruleta, ficha apagada (nombre y borde) a %.2f:1 como poco\n", apagado_min);
}

// Paso 85.5: en SOLO (la partida de uno) el fondo del jugador llena la pantalla, y sobre él van el
// nombre (acento), el número (blanco, letal u oro de meta), el pie y el aro (tono del contador,
// 3:1 el aro, que no es texto): con cada uno de los 8 colores.
static void prueba_contraste_jugadores() {
  const Tema &t = tema_oscuro();
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador c = tema_color(t, j);
    COMPROBAR(contraste(c.acento, c.fondo) >= 4.5 && contraste(t.texto, c.fondo) >= 4.5);
    COMPROBAR(contraste(t.letal, c.fondo) >= 4.5 && contraste(t.meta, c.fondo) >= 4.5);
    COMPROBAR(contraste(tema_medidor(t, TonoContador::Vidas, c.acento), c.fondo) >= 3.0);
    COMPROBAR(contraste(tema_medidor(t, TonoContador::Letal, c.acento), c.fondo) >= 3.0);
    COMPROBAR(contraste(t.texto, c.fondo) >= 4.5);
    COMPROBAR(contraste(mezcla(t.texto, c.fondo, t.opa_secundario), c.fondo) >= 4.5);
    COMPROBAR(contraste(c.acento, c.fondo) >= 4.5);
    COMPROBAR(contraste(t.letal, c.fondo) >= 4.5);
    // Los puntos de la fila de jugadores van cada uno en su acento sobre el fondo del
    // jugador que se ve: 3:1, el mínimo de las WCAG para lo que no es texto. Con
    // cualquier par de la paleta.
    for (int k = 0; k < TEMA_PALETA; k++) {
      if (k != j) COMPROBAR(contraste(tema_color(t, k).acento, c.fondo) >= 3.0);
    }
    // La batería, sin fondo, directamente sobre el del jugador (vista_bateria):
    // normal, baja y crítica.
    COMPROBAR(contraste(t.bateria_normal, c.fondo) >= 4.5);
    COMPROBAR(contraste(t.bateria_baja, c.fondo) >= 4.5);
    COMPROBAR(contraste(t.bateria_critica, c.fondo) >= 4.5);
  }
}

// Que los colores de la paleta se distingan entre sí y de letal.
// Entre los de serie (0..3, J1..J4) consecutivos, J1-J2 66,9, J2-J3 94,8 y J3-J4 84,3
// (mínimo 55: son los que se ven al deslizar de uno al siguiente con los colores de
// serie; si el usuario elige otros, ya no se puede pedir); entre cualquier par de los 8
// (28 pares), mínimo 30 (el más cercano, PLATA-ARENA, 33,8); y frente a letal, mínimo
// 45. Las de los tonos de los contadores, en prueba_distancia_tonos: solo avisan.
static void prueba_distancia_jugadores() {
  const Tema &t = tema_oscuro();
  COMPROBAR(delta_e(0xFFFFFF, 0xFFFFFF) < 1e-9);                       // la cuenta
  COMPROBAR(std::fabs(lab(0xFFFFFF).l - 100.0) < 0.01);                // blanco: L* 100
  COMPROBAR(std::fabs(delta_e(0x000000, 0xFFFFFF) - 100.0) < 0.01);    // y negro, 0
  int pares = 0;
  for (int i = 0; i < TEMA_PALETA; i++) {
    const ColoresJugador a = tema_color(t, i);
    COMPROBAR(a.acento != a.fondo);
    if (i + 1 < S_DE_SERIE) {
      COMPROBAR(delta_e(a.acento, tema_color(t, i + 1).acento) >= 55);
    }
    for (int j = i + 1; j < TEMA_PALETA; j++) {
      const ColoresJugador b = tema_color(t, j);
      pares++;
      COMPROBAR(delta_e(a.acento, b.acento) >= 30);
      COMPROBAR(a.fondo != b.fondo);
    }
    COMPROBAR(delta_e(a.acento, t.letal) >= 45);
  }
  COMPROBAR(pares == 28);
}

// Los tonos de los contadores (paso 44: los 4 de Magic y los 8 del catálogo de la web).
// Lo que se lee es obligatorio: el rótulo, 4,5:1 sobre el fondo de cada jugador, sobre el
// de la lista (Neutro) y sobre el apagado de la pareja. Lo demás solo avisa: con 12 tonos
// elegibles por cualquier juego y 8 colores de jugador, alguno se parece por fuerza (ARENA
// y "sand", ROSA y "pink"…), y quien hace el juego elige; antes eran obligatorias las de
// veneno, comandante e impuesto, que siguen saliendo en los avisos si se acercan.
static void prueba_tonos_contraste() {
  const Tema &t = tema_oscuro();
  const uint32_t neutro = tema_seccion(t, SeccionMenu::Neutro).fondo;
  for (const TonoPrueba &p : s_tonos) {
    const uint32_t c = tema_tono(t, p.tono).color;
    COMPROBAR(tema_tono(t, p.tono).opa == 255);
    for (int j = 0; j < TEMA_PALETA; j++) COMPROBAR(contraste(c, tema_color(t, j).fondo) >= 4.5);
    COMPROBAR(contraste(c, neutro) >= 4.5);
    COMPROBAR(contraste(c, t.mesa_apagado_fondo) >= 4.5);
  }
}

static void prueba_distancia_tonos() {
  const Tema &t = tema_oscuro();
  for (int i = 0; i < S_TONOS_COLOR; i++) {
    const uint32_t a = s_tonos[i].color;
    for (int j = 0; j < TEMA_PALETA; j++) {
      avisar_lejos(s_tonos[i].nombre, s_paleta_nombres[j], delta_e(a, tema_color(t, j).acento), 30);
    }
    avisar_lejos(s_tonos[i].nombre, "letal", delta_e(a, t.letal), 45);
    for (int k = i + 1; k < S_TONOS_COLOR; k++) {
      avisar_lejos(s_tonos[i].nombre, s_tonos[k].nombre, delta_e(a, s_tonos[k].color), 30);
    }
  }
  printf("prueba_tema: %d avisos de distancia entre tonos y colores\n", s_avisos);
}

// La mesa (FRENTE): cada sector lleva el fondo de su jugador, y sobre él el número de los
// no elegidos en blanco a opa_apagado (lo que se ve es su mezcla con el fondo), que se
// tiene que leer igual (4,5:1). Con 153 el peor es J3 (turquesa), 6,5:1. "Jn" va en el
// acento sobre el fondo de su jugador, y el rojo de un jugador que ha perdido (número,
// "Jn" y VIDAS, opacos), sobre su fondo: los dos ya los pide prueba_contraste_jugadores (acento y letal sobre cada fondo).
// Las rayas son un hueco, no información: solo tienen que ser más oscuras que todos los
// fondos, para que se vean como un corte entre dos sectores.
static void prueba_mesa() {
  const Tema &t = tema_oscuro();
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador c = tema_color(t, j);
    COMPROBAR(contraste(mezcla(t.texto, c.fondo, t.opa_apagado), c.fondo) >= 4.5);
    COMPROBAR(contraste(c.acento, c.fondo) >= 4.5);
    COMPROBAR(contraste(t.letal, c.fondo) >= 4.5);
    COMPROBAR(luminancia(t.mesa_separador) < luminancia(c.fondo));
  }
}

// Lo que no es la pareja en un contador por rival (paso 41): el texto apagado, letal, el
// blanco y la batería se tienen que leer sobre su fondo, a 4,5:1; las rayas, más oscuras que
// él, y él, más oscuro que los fondos de los jugadores (se apaga, no cambia de color).
static void prueba_mesa_apagada() {
  const Tema &t = tema_oscuro();
  const uint32_t f = t.mesa_apagado_fondo;
  COMPROBAR(contraste(t.mesa_apagado_texto, f) >= 4.5);
  COMPROBAR(contraste(t.letal, f) >= 4.5);
  COMPROBAR(contraste(t.texto, f) >= 4.5);
  COMPROBAR(contraste(t.bateria_normal, f) >= 4.5);
  COMPROBAR(contraste(t.bateria_baja, f) >= 4.5);
  COMPROBAR(contraste(t.bateria_critica, f) >= 4.5);
  COMPROBAR(luminancia(t.mesa_separador) < luminancia(f));
  for (int j = 0; j < TEMA_PALETA; j++) {
    COMPROBAR(luminancia(f) < luminancia(tema_color(t, j).fondo));
  }
}

// El atenuado de la mesa (paso 54): quien no mide lleva su fondo hacia el negro
// (tema_atenuado) y el número en blanco a opa_atenuado. Sobre los 8 fondos atenuados, el
// número (su mezcla) a 4,5:1; también lo que puede ir opaco encima: el blanco, letal y meta
// (el número de quien ha perdido o está en su meta), el acento ("Jn", que sigue en su color)
// y la batería (J1 puede llevar cualquier color). Las rayas, más oscuras que todos. Con 117
// el número aún llega (con 115, el 45 %, no: 4,49 en el peor). Se imprime el peor de cada uno.
static void prueba_mesa_atenuada() {
  const Tema &t = tema_oscuro();
  double numero = 99, blanco = 99, letal = 99, meta = 99, acento = 99, bateria = 99;
  int peor_numero = -1;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador c = tema_color(t, j);
    const uint32_t f = tema_atenuado(t, c.fondo);
    COMPROBAR(luminancia(f) < luminancia(c.fondo));
    const double n = contraste(mezcla(t.texto, f, t.opa_atenuado), f);
    if (n < numero) { numero = n; peor_numero = j; }
    blanco = std::min(blanco, contraste(t.texto, f));
    letal = std::min(letal, contraste(t.letal, f));
    meta = std::min(meta, contraste(t.meta, f));
    acento = std::min(acento, contraste(c.acento, f));
    bateria = std::min({bateria, contraste(t.bateria_normal, f), contraste(t.bateria_baja, f),
                        contraste(t.bateria_critica, f)});
    COMPROBAR(luminancia(t.mesa_separador) < luminancia(f));
  }
  COMPROBAR(numero >= 4.5);
  COMPROBAR(blanco >= 4.5 && letal >= 4.5 && meta >= 4.5);
  COMPROBAR(acento >= 4.5 && bateria >= 4.5);
  printf("prueba_tema: atenuado, el más justo: número %.2f (%s), blanco %.2f, letal %.2f, "
         "meta %.2f, acento %.2f, batería %.2f\n",
         numero, peor_numero >= 0 ? s_paleta_nombres[peor_numero] : "?", blanco, letal, meta,
         acento, bateria);
}

// FOCO (paso 69.6; hasta el 69.5, las burbujas): la franja en el fondo del de arriba, con su
// nombre en su acento y el número en blanco (o letal); con víctima, el fondo atenuado
// (tema_atenuado) y sus textos a opa_atenuado; debajo, sobre el negro de mesa_separador, cada
// tarjeta en el fondo de su jugador, con su nombre en su acento y su número en blanco (o letal), la
// elegida con un borde blanco, y la flecha en el acento del de arriba. Lo que es texto, a 4,5:1
// (el número) o 3:1 (los nombres, letras grandes o en negrita de la mesa); el borde y la flecha,
// que no son texto, a 3:1 sobre lo que tienen alrededor. Lo atenuado se mide ya mezclado como lo
// pinta LVGL (tema_mezcla). Imprime lo peor.
static void prueba_foco() {
  const Tema &t = tema_oscuro();
  double peor_numero = 99, peor_nombre = 99, peor_borde = 99, peor_flecha = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador b = tema_color(t, j);
    // La franja y las tarjetas sin atenuar.
    COMPROBAR(contraste(t.texto, b.fondo) >= 4.5);
    COMPROBAR(contraste(t.letal, b.fondo) >= 4.5);
    COMPROBAR(contraste(b.acento, b.fondo) >= 3.0);
    // La franja atenuada.
    const uint32_t f = tema_atenuado(t, b.fondo);
    const double numero = contraste(tema_mezcla(t.texto, f, t.opa_atenuado), f);
    const double nombre = contraste(tema_mezcla(b.acento, f, t.opa_atenuado), f);
    peor_numero = std::fmin(peor_numero, numero);
    peor_nombre = std::fmin(peor_nombre, nombre);
    COMPROBAR(numero >= 3.0);
    COMPROBAR(nombre >= 2.0);   // apagado a propósito: dice de quién es, sin competir
    // La tarjeta elegida: el borde blanco sobre su fondo y sobre el negro de alrededor.
    const double borde = std::fmin(contraste(t.texto, b.fondo), contraste(t.texto, t.mesa_separador));
    peor_borde = std::fmin(peor_borde, borde);
    COMPROBAR(borde >= 3.0);
    // La tarjeta, sobre el negro: se ve su caja.
    COMPROBAR(contraste(b.fondo, t.mesa_separador) >= 1.0);
    // La flecha, en el acento del de arriba, sobre el negro (entre la franja y las tarjetas).
    const double flecha = contraste(b.acento, t.mesa_separador);
    peor_flecha = std::fmin(peor_flecha, flecha);
    COMPROBAR(flecha >= 3.0);
  }
  std::printf("prueba_tema: FOCO, atenuada: el numero a %.2f:1 y el nombre a %.2f:1; el borde "
              "de la elegida a %.2f:1; la flecha a %.2f:1\n", peor_numero, peor_nombre, peor_borde,
              peor_flecha);
  // Paso 69.7, COMANDANTE: el número de cada tarjeta en ámbar, opaco (en FOCO las tarjetas no se
  // apagan: no hace falta la regla de LISTA, opa_secundario), sobre el fondo de su jugador, a
  // 4,5:1; el pie (texto) y el aro (3:1), enteros, sobre la franja atenuada.
  const uint32_t ambar = tema_tono(t, TonoContador::Comandante).color;
  double peor_tarjeta = 99, peor_pie = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador b = tema_color(t, j);
    const double tarjeta = contraste(ambar, b.fondo);
    const double pie = contraste(ambar, tema_atenuado(t, b.fondo));
    peor_tarjeta = std::fmin(peor_tarjeta, tarjeta);
    peor_pie = std::fmin(peor_pie, pie);
    COMPROBAR(tarjeta >= 4.5 && pie >= 4.5);
    COMPROBAR(contraste(t.letal, tema_atenuado(t, b.fondo)) >= 4.5);   // el pie letal
  }
  std::printf("prueba_tema: FOCO COMANDANTE, el ambar a %.2f:1 en las tarjetas y %.2f:1 en el pie "
              "y el aro\n", peor_tarjeta, peor_pie);
}

// La lista (LISTA, paso 29): la pantalla en el fondo de Neutro y, sobre él, "Jn" en el
// acento de cada jugador, el número de los no elegidos en blanco a opa_apagado, el título
// "VIDAS" en blanco a opa_secundario y el rojo de quien ha perdido: 4,5:1 todos. Lo que
// va en la píldora del elegido (su fondo) ya lo pide prueba_contraste_jugadores. Medido
// sobre 0x1C1C1E, con los 4 de serie: J1 6,48, J2 7,19, J3 10,83, J4 6,59, letal 4,99 (el
// más justo), apagado 6,83 y secundario 9,35. Lo lleno de cada tramo (su acento) y el borde de la píldora no
// son texto: con el acento ya pasan de 3:1. Lo vacío (opa_punto_inactivo) es un hueco,
// como un punto vacío: más oscuro que lo lleno.
static void prueba_lista() {
  const Tema &t = tema_oscuro();
  const uint32_t fondo = tema_seccion(t, SeccionMenu::Neutro).fondo;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const uint32_t acento = tema_color(t, j).acento;
    COMPROBAR(contraste(acento, fondo) >= 4.5);
    COMPROBAR(luminancia(mezcla(acento, fondo, t.opa_punto_inactivo)) < luminancia(acento));
  }
  COMPROBAR(contraste(t.letal, fondo) >= 4.5);
  COMPROBAR(contraste(mezcla(t.texto, fondo, t.opa_apagado), fondo) >= 4.5);
  COMPROBAR(contraste(mezcla(t.texto, fondo, t.opa_secundario), fondo) >= 4.5);
}

// La cápsula del cambio acumulado (paso 38): el blanco encima, 4,5:1 (con letal o el verde
// del veneno no llega); su fondo, 3:1 sobre lo que la rodea (cada jugador y Neutro), como
// los demás elementos que no son texto; y bien distintos entre sí y de los acentos.
static void prueba_capsula() {
  const Tema &t = tema_oscuro();
  COMPROBAR(tema_cambio(t, true) == 0xD32F2F && tema_cambio(t, false) == 0x1B7F37);
  COMPROBAR(contraste(t.texto, t.cambio_malo) >= 4.5);
  COMPROBAR(contraste(t.texto, t.cambio_bueno) >= 4.5);
  COMPROBAR(contraste(t.texto, t.letal) < 4.5);             // por eso no sirven
  COMPROBAR(contraste(t.texto, t.contador_veneno) < 4.5);
  COMPROBAR(delta_e(t.cambio_malo, t.cambio_bueno) >= 30);
  const uint32_t neutro = tema_seccion(t, SeccionMenu::Neutro).fondo;
  COMPROBAR(contraste(t.cambio_malo, neutro) >= 3.0 && contraste(t.cambio_bueno, neutro) >= 3.0);
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador c = tema_color(t, j);
    COMPROBAR(contraste(t.cambio_malo, c.fondo) >= 3.0);
    COMPROBAR(contraste(t.cambio_bueno, c.fondo) >= 3.0);
    COMPROBAR(delta_e(t.cambio_malo, c.acento) >= 45);
    COMPROBAR(delta_e(t.cambio_bueno, c.acento) >= 45);
  }
}

// El medidor del anillo (paso 38): las vidas en el acento del jugador y los demás en el
// color de su contador. Lo lleno se tiene que distinguir de lo vacío (el mismo color a
// opa_punto_inactivo, mezclado con el fondo): 3:1 sobre cada jugador y sobre Neutro.
static void prueba_medidor() {
  const Tema &t = tema_oscuro();
  COMPROBAR(tema_medidor(t, TonoContador::Vidas, 0x123456) == 0x123456);
  COMPROBAR(tema_medidor(t, TonoContador::Veneno, 0x123456) == t.contador_veneno);
  COMPROBAR(tema_medidor(t, TonoContador::Comandante, 0x123456) == t.contador_comandante);
  COMPROBAR(tema_medidor(t, TonoContador::Impuesto, 0x123456) == t.contador_impuesto);
  COMPROBAR(tema_medidor(t, TonoContador::Letal, 0x123456) == t.letal);
  auto se_ve = [&](uint32_t color, uint32_t fondo) {
    COMPROBAR(contraste(color, mezcla(color, fondo, t.opa_punto_inactivo)) >= 3.0);
  };
  const uint32_t neutro = tema_seccion(t, SeccionMenu::Neutro).fondo;
  se_ve(t.letal, neutro);
  for (int j = 0; j < TEMA_PALETA; j++) se_ve(t.letal, tema_color(t, j).fondo);
  for (const TonoPrueba &p : s_tonos) {
    const uint32_t c = tema_medidor(t, p.tono, 0x123456);
    COMPROBAR(c == p.color);
    se_ve(c, neutro);
    for (int j = 0; j < TEMA_PALETA; j++) se_ve(c, tema_color(t, j).fondo);
  }
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador c = tema_color(t, j);
    se_ve(c.acento, c.fondo);
    se_ve(c.acento, neutro);
  }
}

// La mezcla de ui/tema (paso 53), la que pinta opacas la flecha ‹ › apagada y la pista
// "gira el borde": da lo mismo que mezcla() (la de LVGL) en las puntas y en medio. Y lo
// que pintan se distingue del fondo de cada página que las lleva (las secciones y, en
// COLOR Jn, cada color de la paleta): la pista, como lo secundario que no es texto, a 3:1;
// la flecha apagada, como un punto inactivo (un hueco, que no se pide a 3:1), más oscura
// que la encendida y más clara que el fondo. Se imprime el contraste más bajo de cada una.
static void prueba_mezcla_flechas() {
  const Tema &t = tema_oscuro();
  COMPROBAR(tema_mezcla(0xFFFFFF, 0x000000, 255) == 0xFFFFFF);
  COMPROBAR(tema_mezcla(0xFFFFFF, 0x000000, 0) == 0x000000);
  COMPROBAR(tema_mezcla(0xFFFFFF, 0x000000, 128) == 0x808080);
  COMPROBAR(tema_mezcla(0x204080, 0x102030, 100) == mezcla(0x204080, 0x102030, 100));
  for (int opa = 0; opa <= 255; opa += 5) {
    COMPROBAR(tema_mezcla(0x3FA7D6, 0x0B1A22, static_cast<uint8_t>(opa)) ==
              mezcla(0x3FA7D6, 0x0B1A22, opa));
  }
  double min_apagada = 100, min_pista = 100;
  auto mira = [&](ColoresSeccion c) {
    const uint32_t apagada = tema_mezcla(c.acento, c.fondo, t.opa_punto_inactivo);
    const uint32_t pista = tema_mezcla(c.acento, c.fondo, t.opa_secundario);
    COMPROBAR(apagada == mezcla(c.acento, c.fondo, t.opa_punto_inactivo));
    COMPROBAR(luminancia(apagada) > luminancia(c.fondo));
    COMPROBAR(luminancia(apagada) < luminancia(pista));
    COMPROBAR(luminancia(pista) < luminancia(c.acento));
    COMPROBAR(contraste(apagada, c.fondo) >= 1.3);
    COMPROBAR(contraste(pista, c.fondo) >= 3.0);
    min_apagada = std::min(min_apagada, contraste(apagada, c.fondo));
    min_pista = std::min(min_pista, contraste(pista, c.fondo));
  };
  for (int s = 0; s < TEMA_SECCIONES; s++) mira(tema_seccion(t, static_cast<SeccionMenu>(s)));
  for (int j = 0; j < TEMA_PALETA; j++) mira(tema_color(t, j));
  printf("prueba_tema: sobre su fondo, la flecha apagada a %.2f:1 y la pista a %.2f:1 (lo menos)\n",
         min_apagada, min_pista);
}

static void prueba_fuera_de_rango() {
  const Tema &t = tema_oscuro();
  const ColoresSeccion continuar = tema_seccion(t, SeccionMenu::Continuar);
  const ColoresSeccion fuera = tema_seccion(t, static_cast<SeccionMenu>(TEMA_SECCIONES));
  const ColoresSeccion negativa = tema_seccion(t, static_cast<SeccionMenu>(-1));
  COMPROBAR(fuera.acento == continuar.acento && fuera.fondo == continuar.fondo);
  COMPROBAR(negativa.acento == continuar.acento && negativa.fondo == continuar.fondo);

  const ColoresJugador primero = tema_color(t, 0);
  COMPROBAR(tema_color(t, TEMA_PALETA).acento == primero.acento);
  COMPROBAR(tema_color(t, -1).acento == primero.acento);
  COMPROBAR(tema_color(t, -1).fondo == primero.fondo);
}

// COLORES (paso 32): la página enseña un círculo por jugador en su acento sobre el fondo
// de la sección Formato. No son texto: 3:1, el mínimo de las WCAG para lo demás.
static void prueba_colores_formato() {
  const Tema &t = tema_oscuro();
  const uint32_t fondo = tema_seccion(t, SeccionMenu::Formato).fondo;
  for (int j = 0; j < TEMA_PALETA; j++) {
    COMPROBAR(contraste(tema_color(t, j).acento, fondo) >= 3.0);
  }
}

// El color de cada tono de contador (tema_tono, paso 37): el de colores_celda de antes.
static void prueba_tonos() {
  const Tema &t = tema_oscuro();
  const ColorTono vidas = tema_tono(t, TonoContador::Vidas);
  COMPROBAR(vidas.color == t.texto && vidas.opa == t.opa_secundario);
  const ColorTono veneno = tema_tono(t, TonoContador::Veneno);
  COMPROBAR(veneno.color == t.contador_veneno && veneno.opa == 255);
  const ColorTono cmd = tema_tono(t, TonoContador::Comandante);
  COMPROBAR(cmd.color == t.contador_comandante && cmd.opa == 255);
  const ColorTono impuesto = tema_tono(t, TonoContador::Impuesto);
  COMPROBAR(impuesto.color == t.contador_impuesto && impuesto.opa == 255);
  const ColorTono letal = tema_tono(t, TonoContador::Letal);
  COMPROBAR(letal.color == t.letal && letal.opa == 255);
  for (const TonoPrueba &p : s_tonos) {
    const ColorTono c = tema_tono(t, p.tono);
    COMPROBAR(c.color == p.color && c.opa == 255);
  }
  // Cada tono con su color, distinto de los demás y de letal.
  for (int i = 0; i < S_TONOS_COLOR; i++) {
    COMPROBAR(s_tonos[i].color != t.letal);
    for (int k = i + 1; k < S_TONOS_COLOR; k++) COMPROBAR(s_tonos[i].color != s_tonos[k].color);
  }
}

// El oro de la meta (paso 49): el de NUEVA PARTIDA y de la corona. Pinta lo mismo que el
// letal (número, rótulo, etiqueta, arco y número de una tarjeta de FOCO), así que pide lo mismo:
// 4,5:1 sobre los 8 fondos de jugador, sobre Neutro (LISTA) y sobre el fondo apagado de
// la mesa; lo lleno del medidor, distinto de lo vacío; y bien lejos del rojo (ΔE 45), que
// ganar no se confunda con perder.
static void prueba_meta() {
  const Tema &t = tema_oscuro();
  COMPROBAR(t.meta == 0xF5C451);
  COMPROBAR(t.meta == tema_seccion(t, SeccionMenu::NuevaPartida).acento);
  const ColorTono meta = tema_tono(t, TonoContador::Meta);
  COMPROBAR(meta.color == t.meta && meta.opa == 255);
  COMPROBAR(tema_medidor(t, TonoContador::Meta, 0x123456) == t.meta);
  double peor = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const double k = contraste(t.meta, tema_color(t, j).fondo);
    COMPROBAR(k >= 4.5);
    if (k < peor) peor = k;
    COMPROBAR(contraste(t.meta, mezcla(t.meta, tema_color(t, j).fondo,
                                       t.opa_punto_inactivo)) >= 3.0);
  }
  const uint32_t neutro = tema_seccion(t, SeccionMenu::Neutro).fondo;
  COMPROBAR(contraste(t.meta, neutro) >= 4.5);
  COMPROBAR(contraste(t.meta, mezcla(t.meta, neutro, t.opa_punto_inactivo)) >= 3.0);
  COMPROBAR(contraste(t.meta, t.mesa_apagado_fondo) >= 4.5);
  COMPROBAR(delta_e(t.meta, t.letal) >= 45);
  printf("prueba_tema: meta a %.2f:1 sobre el fondo de jugador más justo, %.2f sobre "
         "Neutro, %.2f sobre la mesa apagada, ΔE %.1f del letal\n",
         peor, contraste(t.meta, neutro), contraste(t.meta, t.mesa_apagado_fondo),
         delta_e(t.meta, t.letal));
}

// El centro de la mesa (paso 55, ui/centro_mesa): un círculo en el negro de las rayas
// (mesa_separador) con un borde gris que se ve, 3:1 o más (es un objeto, no un texto); dentro,
// el icono de la fila en el tono de su contador con su opacidad (Vidas en el texto a
// opa_secundario), la punta en ese tono opaco y la muesca en el acento del rival: todo a 3:1
// o más sobre el negro.
static void prueba_centro() {
  const Tema &t = tema_oscuro();
  COMPROBAR(t.mesa_centro_borde == 0x5C5C60);
  const double borde = contraste(t.mesa_centro_borde, t.mesa_separador);
  COMPROBAR(borde >= 3.0);
  // Más oscuro que los fondos de los jugadores sobre los que se apoya no hace falta: se ve
  // contra el negro de dentro y contra el fondo del sector de fuera, que lo rodea.
  double peor = 99;
  for (int k = 0; k <= static_cast<int>(TonoContador::Meta); k++) {
    const ColorTono c = tema_tono(t, static_cast<TonoContador>(k));
    const double x = contraste(mezcla(c.color, t.mesa_separador, c.opa), t.mesa_separador);
    COMPROBAR(x >= 3.0);
    if (x < peor) peor = x;
  }
  for (int j = 0; j < TEMA_PALETA; j++) {
    COMPROBAR(contraste(tema_color(t, j).acento, t.mesa_separador) >= 3.0);
  }
  printf("prueba_tema: centro, borde a %.2f:1 sobre el negro; el tono más justo, %.2f:1\n",
         borde, peor);
}

// El aro del turno (paso 59.6, ui/centro_mesa): el borde del botón de la partida, 3 px en el
// acento del que juega. Toca el negro del círculo por dentro y, por fuera, el negro del aire del
// centro (MESA_CENTRO_AIRE, hasta los sectores) o de la partida: 3:1 o más sobre el negro, en los
// 8 colores; y sobre el velo del menú radial (el aro se sigue viendo debajo). Que se distinga del
// gris del borde sin turno lo dice ΔE (cuánto: lo imprime).
static void prueba_aro_turno() {
  const Tema &t = tema_oscuro();
  double peor = 99, peor_de = 999;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const uint32_t a = tema_color(t, j).acento;
    const double x = contraste(a, t.mesa_separador);
    COMPROBAR(x >= 3.0);
    if (x < peor) peor = x;
    const double de = delta_e(a, t.mesa_centro_borde);
    if (de < peor_de) peor_de = de;
    // Y sobre el fondo de un sector atenuado (la mesa apagada, el más oscuro de todos): se ve.
    COMPROBAR(contraste(a, t.mesa_apagado_fondo) >= 3.0);
  }
  printf("prueba_tema: aro del turno a %.2f:1 sobre el negro como poco; ΔE %.1f del borde gris\n",
         peor, peor_de);
}

// El botón de abajo de UNO, LISTA y FOCO (paso 69.9, ui/centro_mesa): sin relleno, el aro en el
// texto (blanco) a boton_aro_opa sobre el fondo que haya debajo: el de cualquier jugador (UNO),
// el de Neutro (LISTA) y el negro de mesa_separador (FOCO, bajo las tarjetas). Es un objeto, no
// un texto: 3:1 o más sobre todos. Dentro, sobre el mismo fondo, el icono en el tono de la fila
// con su opacidad y la alerta en bateria_critica, también a 3:1; y con el turno, el aro y "Tn" en
// el acento del que juega (de cualquier jugador, sobre el fondo de cualquier otro en UNO).
static void prueba_boton() {
  const Tema &t = tema_oscuro();
  COMPROBAR(t.boton_aro_opa == 92);
  uint32_t fondos[TEMA_PALETA + 2];
  int n = 0;
  for (int j = 0; j < TEMA_PALETA; j++) fondos[n++] = tema_color(t, j).fondo;
  fondos[n++] = tema_seccion(t, SeccionMenu::Neutro).fondo;
  fondos[n++] = t.mesa_separador;
  double aro = 99, icono = 99, turno = 99;
  for (int f = 0; f < n; f++) {
    const uint32_t fondo = fondos[f];
    const double x = contraste(mezcla(t.texto, fondo, t.boton_aro_opa), fondo);
    COMPROBAR(x >= 3.0);
    aro = std::fmin(aro, x);
    for (int k = 0; k <= static_cast<int>(TonoContador::Meta); k++) {
      const ColorTono c = tema_tono(t, static_cast<TonoContador>(k));
      const double y = contraste(mezcla(c.color, fondo, c.opa), fondo);
      COMPROBAR(y >= 3.0);
      icono = std::fmin(icono, y);
    }
    const double alerta = contraste(t.bateria_critica, fondo);
    COMPROBAR(alerta >= 3.0);
    icono = std::fmin(icono, alerta);
    for (int j = 0; j < TEMA_PALETA; j++) {
      const double z = contraste(tema_color(t, j).acento, fondo);
      COMPROBAR(z >= 3.0);
      turno = std::fmin(turno, z);
    }
  }
  printf("prueba_tema: botón de abajo, el aro a %.2f:1 como poco; el icono, %.2f; el turno, %.2f\n",
         aro, icono, turno);
}

// El menú radial (paso 57): sobre la partida, el velo (el negro a radial_velo_opa); encima, los
// iconos del anillo en el texto a opa_secundario, a 3:1 o más sobre el velo encima del fondo
// más claro (cualquier fondo de jugador o su atenuado, el de la paleta más claro). El marcado,
// en el negro, sobre el acento del jugador activo (cualquiera de la paleta): 3:1 o más. El
// aviso de la batería crítica del botón (el rojo de bateria_critica) sobre su fondo negro.
static void prueba_radial() {
  const Tema &t = tema_oscuro();
  COMPROBAR(t.radial_velo_opa == 219);
  double peor = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const uint32_t velo = mezcla(t.mesa_separador, tema_color(t, j).fondo, t.radial_velo_opa);
    const double x = contraste(mezcla(t.texto, velo, t.opa_secundario), velo);
    COMPROBAR(x >= 3.0);
    if (x < peor) peor = x;
    COMPROBAR(contraste(t.mesa_separador, tema_color(t, j).acento) >= 3.0);
  }
  COMPROBAR(contraste(t.bateria_critica, t.mesa_separador) >= 3.0);
  printf("prueba_tema: radial, el icono sobre el velo a %.2f:1 como poco\n", peor);
}

// La línea del arrastre (paso 58, ui/arrastre): la primera mitad en el acento del atacante y la
// segunda (con la punta) en el tono del contador por rival, opaca enganchada y a opa_secundario
// sin enganchar (ya mezclada sobre el negro). Cruza cualquier sector, así que cada una, a 3:1 o
// más sobre cada fondo de la paleta, también atenuado (tema_atenuado) y apagado
// (mesa_apagado_fondo), y sobre el negro del centro y de las rayas (mesa_separador), sin contar
// el halo, que la separa aún más. Sin enganchar, la segunda mitad (más apagada: es la vista
// previa) se mide sobre el halo encima de cada fondo, que es lo que la rodea (el tono "tax", el
// más oscuro, se queda en ~2,7:1 sobre los fondos más claros sin él). Cualquier tono del
// catálogo (un juego puede darle cualquiera a un contador por rival).
static void prueba_arrastre() {
  const Tema &t = tema_oscuro();
  uint32_t fondos[3 * TEMA_PALETA + 2];
  int n = 0;
  for (int j = 0; j < TEMA_PALETA; j++) {
    fondos[n++] = tema_color(t, j).fondo;
    fondos[n++] = tema_atenuado(t, tema_color(t, j).fondo);
    fondos[n++] = mezcla(t.mesa_separador, tema_color(t, j).fondo, ARRASTRE_HALO_OPA);
  }
  fondos[n++] = t.mesa_apagado_fondo;
  fondos[n++] = t.mesa_separador;
  double peor_desde = 99, peor_hasta = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    for (int f = 0; f < n; f++) {
      const double x = contraste(tema_color(t, j).acento, fondos[f]);
      COMPROBAR(x >= 3.0);
      if (x < peor_desde) peor_desde = x;
    }
  }
  DefinicionJuego def = juego_magic();
  PoseArrastre p;
  p.visible = true;
  p.contador = MAGIC_COMANDANTE;
  for (int i = 0; i < ASPECTO_TONOS; i++) {
    def.contadores[MAGIC_COMANDANTE].tono = aspecto_tono_nombre(i);
    for (int enganchado = 0; enganchado < 2; enganchado++) {
      p.enganchado = enganchado != 0;
      const ColoresArrastre k = colores_arrastre(p, def, t);
      for (int f = 0; f < n; f++) {
        // Sin enganchar, solo sobre el halo (el tercero de cada jugador) y el negro.
        if (!p.enganchado && f < 3 * TEMA_PALETA && f % 3 != 2) continue;
        const double x = contraste(k.hasta, fondos[f]);
        if (x < 3.0) printf("prueba_tema: arrastre, %s%s sobre %06X a %.2f:1\n",
                            aspecto_tono_nombre(i), enganchado ? "" : " (sin enganchar)",
                            static_cast<unsigned>(fondos[f]), x);
        COMPROBAR(x >= 3.0);
        if (x < peor_hasta) peor_hasta = x;
      }
    }
  }
  printf("prueba_tema: arrastre, el acento más justo a %.2f:1; el tono, a %.2f:1\n", peor_desde,
         peor_hasta);
}

// La píldora de quien ataca (tema_pildora): su texto se lee sobre su fondo (4,5:1) y la
// píldora se ve sobre el fondo de la víctima (3:1, lo que no es texto: el borde, o el fondo
// si destaca más), con cualquier atacante y cualquier víctima. Elegida: el fondo del atacante,
// su acento y el blanco. Deducida: lo mismo apagado (borde y texto a opa_secundario sobre su
// fondo). NADIE: el negro, el borde gris de lo apagado de la mesa (mesa_apagado_texto; el del
// centro de la mesa, mesa_centro_borde, se queda en 2,34:1) y el texto apagado, más claro.
static void prueba_pildora() {
  const Tema &t = tema_oscuro();
  double texto_min = 1e9, texto_deducida = 1e9, texto_nadie = 1e9;
  double borde_min = 1e9, borde_deducida = 1e9, borde_nadie = 1e9;
  for (int k = 0; k < TEMA_PALETA; k++) {
    const ColoresJugador a = tema_color(t, k);
    const ColoresPildora e = tema_pildora(t, k, false, false);
    const ColoresPildora d = tema_pildora(t, k, true, false);
    COMPROBAR(e.fondo == a.fondo && e.borde == a.acento && e.texto == t.texto);
    COMPROBAR(d.fondo == a.fondo && d.borde == mezcla(a.acento, a.fondo, t.opa_secundario));
    COMPROBAR(d.texto == mezcla(t.texto, a.fondo, t.opa_secundario));
    texto_min = std::min(texto_min, contraste(e.texto, e.fondo));
    texto_deducida = std::min(texto_deducida, contraste(d.texto, d.fondo));
    for (int j = 0; j < TEMA_PALETA; j++) {
      if (j == k) continue;
      const uint32_t f = tema_color(t, j).fondo;
      borde_min = std::min(borde_min, std::max(contraste(e.borde, f), contraste(e.fondo, f)));
      borde_deducida = std::min(borde_deducida,
                                std::max(contraste(d.borde, f), contraste(d.fondo, f)));
    }
  }
  // NADIE no depende del atacante (ni de si es deducida).
  const ColoresPildora n = tema_pildora(t, 3, true, true);
  COMPROBAR(n.fondo == t.mesa_separador && n.borde == t.mesa_apagado_texto);
  COMPROBAR(luminancia(n.texto) > luminancia(n.borde));
  COMPROBAR(n.texto == mezcla(t.texto, t.mesa_separador, t.opa_secundario));
  COMPROBAR(n.texto == tema_pildora(t, 0, false, true).texto);
  texto_nadie = contraste(n.texto, n.fondo);
  for (int j = 0; j < TEMA_PALETA; j++) {
    const uint32_t f = tema_color(t, j).fondo;
    borde_nadie = std::min(borde_nadie, std::max(contraste(n.borde, f), contraste(n.fondo, f)));
  }
  COMPROBAR(texto_min >= 4.5 && texto_deducida >= 4.5 && texto_nadie >= 4.5);
  COMPROBAR(borde_min >= 3.0 && borde_deducida >= 3.0 && borde_nadie >= 3.0);
  std::printf("prueba_tema: pildora, texto %.2f (deducida %.2f, NADIE %.2f) y borde sobre la "
              "victima %.2f (deducida %.2f, NADIE %.2f)\n", texto_min, texto_deducida,
              texto_nadie, borde_min, borde_deducida, borde_nadie);
}

// El selector a pantalla completa (paso 69.3, ui/selector): el velo (mesa_separador a
// selector_velo_opa) sobre el fondo de cualquier jugador, con el título encima a 4,5:1; cada
// círculo se ve sobre ese velo (3:1, su borde o su fondo) y su texto se lee sobre su fondo
// (4,5:1), con cualquier color, elegido, deducido o NADIE.
static void prueba_selector() {
  const Tema &t = tema_oscuro();
  COMPROBAR(t.selector_velo_opa == 217);
  ConfigPartida c = config_normalizada(juego_magic(), magic_commander());
  double titulo = 1e9, circulo = 1e9, texto_min = 1e9;
  for (int debajo = 0; debajo < TEMA_PALETA; debajo++) {
    const uint32_t velo = mezcla(t.mesa_separador, tema_color(t, debajo).fondo,
                                 t.selector_velo_opa);
    titulo = std::min(titulo, contraste(t.texto, velo));
    for (int k = 0; k < TEMA_PALETA; k++) {
      for (int marca = 0; marca < 3; marca++) {   // nada, elegida, deducida
        c.colores[2] = k;
        const Partida p(juego_magic(), c);
        const AtacanteFila quien = marca == 0   ? AtacanteFila{}
                                   : marca == 1 ? AtacanteFila{2, false}
                                                : AtacanteFila{2, true};
        const PaginaSelector x = pagina_selector(selector_atacante(p, 0, quien),
                                                 PropositoSelector::Atacante, c, Idioma::Es,
                                                 nullptr);
        const ColoresSelector cs = colores_selector(x, t);
        COMPROBAR(cs.velo == t.mesa_separador && cs.velo_opa == t.selector_velo_opa);
        for (int i = 0; i < x.n; i++) {
          const ColoresOpcionSelector &o = cs.op[i];
          const double ve = std::max(contraste(o.borde, velo), contraste(o.fondo, velo));
          COMPROBAR(ve >= 3.0);
          circulo = std::min(circulo, ve);
          const double tx = contraste(o.texto, o.fondo);
          COMPROBAR(tx >= 4.5);
          texto_min = std::min(texto_min, tx);
        }
      }
    }
  }
  COMPROBAR(titulo >= 4.5);
  std::printf("prueba_tema: selector, titulo %.2f, circulos sobre el velo %.2f y su texto %.2f\n",
              titulo, circulo, texto_min);
}

// LISTA con atacante (paso 69.4): la fila del atacante, atenuada (tema_atenuado de su fondo, sin
// borde), con "Jn" en su acento, el número en blanco a opa_apagado y el rojo de letal encima, a
// 4,5:1; su píldora, más oscura que la de la víctima (se ve que es otra cosa) y distinta del fondo
// de la pantalla (Neutro). El borde blanco de la víctima, 3:1 (no es texto) sobre su fondo y sobre
// el de la pantalla.
static void prueba_lista_atacante() {
  const Tema &t = tema_oscuro();
  const uint32_t pantalla = tema_seccion(t, SeccionMenu::Neutro).fondo;
  double rotulo = 99, numero = 99, letal = 99, borde = 99, pildora = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    const ColoresJugador c = tema_color(t, j);
    const uint32_t f = tema_atenuado(t, c.fondo);
    COMPROBAR(f != pantalla && luminancia(f) < luminancia(c.fondo));
    rotulo = std::min(rotulo, contraste(c.acento, f));
    numero = std::min(numero, contraste(mezcla(t.texto, f, t.opa_apagado), f));
    letal = std::min(letal, contraste(t.letal, f));
    borde = std::min({borde, contraste(t.texto, c.fondo), contraste(t.texto, pantalla)});
    pildora = std::min(pildora, contraste(f, pantalla));
  }
  COMPROBAR(rotulo >= 4.5 && numero >= 4.5 && letal >= 4.5);
  COMPROBAR(borde >= 3.0);
  printf("prueba_tema: LISTA con atacante, la fila atenuada: acento %.2f, numero %.2f, letal %.2f"
         " (su fondo frente a la pantalla, %.2f:1); el borde blanco de la victima, %.2f\n", rotulo,
         numero, letal, pildora, borde);
}

// LISTA·COMANDANTE (paso 69.5): el daño de cada víctima, en el ámbar de COMANDANTE (el color de
// su tono): opaco en la píldora de la elegida, sobre el fondo de cualquier jugador, y a
// opa_secundario en las demás filas, sobre el fondo de la pantalla (Neutro), a 4,5:1 (a
// opa_apagado, como el blanco de VIDAS, se quedaría en 4,16).
static void prueba_lista_comandante() {
  const Tema &t = tema_oscuro();
  const uint32_t pantalla = tema_seccion(t, SeccionMenu::Neutro).fondo;
  const uint32_t ambar = tema_medidor(t, TonoContador::Comandante, t.texto);
  COMPROBAR(ambar == t.contador_comandante);
  double elegida = 99;
  for (int j = 0; j < TEMA_PALETA; j++) {
    elegida = std::min(elegida, contraste(ambar, tema_color(t, j).fondo));
  }
  const double apagada = contraste(mezcla(ambar, pantalla, t.opa_secundario), pantalla);
  COMPROBAR(contraste(mezcla(ambar, pantalla, t.opa_apagado), pantalla) < 4.5);   // el porqué
  COMPROBAR(elegida >= 4.5 && apagada >= 4.5);
  printf("prueba_tema: LISTA COMANDANTE, el dano en ambar: %.2f en la elegida, %.2f apagado\n",
         elegida, apagada);
}

// Paso 70.4: el estado a la vista y su aviso pintan el icono del valor en su tono sobre el negro
// de las rayas (el centro de la mesa, la píldora): cada tono con nombre se lee ahí (3:1, como un
// icono; con su opacidad mezclada) y su borde se distingue del negro.
static void prueba_estado_y_aviso() {
  const Tema &t = tema_oscuro();
  for (int k = 0; k < ASPECTO_TONOS; k++) {
    TonoContador tono = TonoContador::Vidas;
    COMPROBAR(aspecto_tono(aspecto_tono_nombre(k), tono));
    const ColorTono c = tema_tono(t, tono);
    const uint32_t visto = mezcla(c.color, t.mesa_separador, c.opa);
    COMPROBAR(contraste(visto, t.mesa_separador) >= 3.0);
  }
}

int main() {
  prueba_estado_y_aviso();
  prueba_boton();
  prueba_lista_comandante();
  prueba_lista_atacante();
  prueba_selector();
  prueba_arrastre();
  prueba_radial();
  prueba_centro();
  prueba_tonos();
  prueba_valores();
  prueba_secciones_distintas();
  prueba_contraste();
  prueba_contraste_tirada();
  prueba_contraste_ruleta();
  prueba_contraste_jugadores();
  prueba_distancia_jugadores();
  prueba_tonos_contraste();
  prueba_distancia_tonos();
  prueba_mesa();
  prueba_mesa_apagada();
  prueba_aro_turno();
  prueba_mesa_atenuada();
  prueba_lista();
  prueba_foco();
  prueba_capsula();
  prueba_medidor();
  prueba_mezcla_flechas();
  prueba_fuera_de_rango();
  prueba_colores_formato();
  prueba_meta();
  prueba_pildora();

  return comprobar_resumen("prueba_tema");
}
