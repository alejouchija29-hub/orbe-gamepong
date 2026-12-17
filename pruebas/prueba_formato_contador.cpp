// prueba_formato_contador.cpp — Pruebas de ui/formato_contador en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <climits>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "app/partida.h"
#include "ui/formato_contador.h"

#include "medida_fuente.h"
#include "juego_magic.h"
#include "comprobar.h"

// Atajos para que las comprobaciones se lean mejor.
static constexpr Contador VIDAS = {MAGIC_VIDAS};
static constexpr Contador VENENO = {MAGIC_VENENO};
static constexpr TonoContador T_VIDAS = TonoContador::Vidas;
static constexpr TonoContador T_VENENO = TonoContador::Veneno;
static constexpr TonoContador T_COMANDANTE = TonoContador::Comandante;
static constexpr TonoContador LETAL = TonoContador::Letal;

// Daño de comandante que hace el comandante del jugador rival.
static constexpr Contador cmd(int rival) {
  return {MAGIC_COMANDANTE, rival};
}

// true si formato_contador_texto(valor) escribe exactamente esperado.
static bool texto_es(int valor, const char *esperado) {
  char texto[FORMATO_CONTADOR_TAM];
  formato_contador_texto(valor, texto);
  return std::strcmp(texto, esperado) == 0;
}

// true si formato_contador_rotulo(def, c) en el idioma i (español si no se dice; def, el Magic
// en español si no se dice) escribe exactamente esperado.
static bool rotulo_es(Contador c, const char *esperado, Idioma i = Idioma::Es,
                      const DefinicionJuego &def = juego_magic()) {
  char texto[FORMATO_ROTULO_TAM];
  formato_contador_rotulo(def, c, i, texto);
  return std::strcmp(texto, esperado) == 0;
}

// true si formato_jugador_rotulo(jugador) en el idioma i escribe exactamente esperado.
static bool jugador_es(int jugador, const char *esperado, Idioma i = Idioma::Es) {
  char texto[FORMATO_ROTULO_TAM];
  formato_jugador_rotulo(jugador, i, texto);
  return std::strcmp(texto, esperado) == 0;
}

static void prueba_texto() {
  COMPROBAR(texto_es(20, "20"));
  COMPROBAR(texto_es(40, "40"));
  COMPROBAR(texto_es(0, "0"));
  COMPROBAR(texto_es(-5, "-5"));
  COMPROBAR(texto_es(VIDAS_MAX, "999"));
  COMPROBAR(texto_es(VIDAS_MIN, "-99"));
  COMPROBAR(texto_es(INT_MIN, "-2147483648"));   // el caso más largo cabe
}

static void prueba_rotulos() {
  COMPROBAR(rotulo_es(VIDAS, "VIDAS"));
  COMPROBAR(rotulo_es(VENENO, "VENENO"));
  COMPROBAR(rotulo_es(cmd(0), "COMANDANTE J1"));
  COMPROBAR(rotulo_es(cmd(1), "COMANDANTE J2"));
  COMPROBAR(rotulo_es(cmd(2), "COMANDANTE J3"));
  COMPROBAR(rotulo_es(cmd(3), "COMANDANTE J4"));
  COMPROBAR(rotulo_es(cmd(-1), "COMANDANTE J1"));   // fuera de rango se acota
  COMPROBAR(rotulo_es(cmd(INT_MAX), "COMANDANTE J4"));

  COMPROBAR(jugador_es(0, "JUGADOR 1"));
  COMPROBAR(jugador_es(1, "JUGADOR 2"));
  COMPROBAR(jugador_es(2, "JUGADOR 3"));
  COMPROBAR(jugador_es(3, "JUGADOR 4"));
  COMPROBAR(jugador_es(INT_MIN, "JUGADOR 1"));
  COMPROBAR(jugador_es(INT_MAX, "JUGADOR 4"));

  // En inglés (paso 34): "COMMANDER Pn", con el orden de palabras del español. Desde el paso
  // 63 el nombre es el del juego, en su idioma: con el Magic en inglés, "COMMANDER P1"; con
  // el español y la placa en inglés, "COMANDANTE P1" (solo cambia el prefijo).
  const Idioma en = Idioma::En;
  const DefinicionJuego &magic_en = juego_magic_en();
  COMPROBAR(rotulo_es(VIDAS, "LIFE", en, magic_en));
  COMPROBAR(rotulo_es(VENENO, "POISON", en, magic_en));
  COMPROBAR(rotulo_es(cmd(0), "COMMANDER P1", en, magic_en));
  COMPROBAR(rotulo_es(cmd(3), "COMMANDER P4", en, magic_en));
  COMPROBAR(rotulo_es(cmd(INT_MAX), "COMMANDER P4", en, magic_en));
  COMPROBAR(rotulo_es(VIDAS, "VIDAS", en));
  COMPROBAR(rotulo_es(cmd(0), "COMANDANTE P1", en));
  COMPROBAR(rotulo_es(cmd(0), "COMMANDER J1", Idioma::Es, magic_en));
  COMPROBAR(jugador_es(0, "PLAYER 1", en));
  COMPROBAR(jugador_es(3, "PLAYER 4", en));
  COMPROBAR(jugador_es(INT_MIN, "PLAYER 1", en));
  // Un idioma desconocido, como el de serie.
  COMPROBAR(rotulo_es(cmd(1), "COMANDANTE J2", static_cast<Idioma>(IDIOMAS)));
}

static void prueba_tono() {
  COMPROBAR(formato_contador_tono(juego_magic(), VIDAS, 40) == T_VIDAS);
  COMPROBAR(formato_contador_tono(juego_magic(), VIDAS, 1) == T_VIDAS);
  COMPROBAR(formato_contador_tono(juego_magic(), VIDAS, 0) == LETAL);
  COMPROBAR(formato_contador_tono(juego_magic(), VIDAS, -1) == LETAL);
  COMPROBAR(formato_contador_tono(juego_magic(), VIDAS, VIDAS_MIN) == LETAL);

  COMPROBAR(formato_contador_tono(juego_magic(), VENENO, 0) == T_VENENO);
  COMPROBAR(formato_contador_tono(juego_magic(), VENENO, 9) == T_VENENO);
  COMPROBAR(formato_contador_tono(juego_magic(), VENENO, 10) == LETAL);

  COMPROBAR(formato_contador_tono(juego_magic(), cmd(1), 0) == T_COMANDANTE);
  COMPROBAR(formato_contador_tono(juego_magic(), cmd(1), 20) == T_COMANDANTE);
  COMPROBAR(formato_contador_tono(juego_magic(), cmd(1), 21) == LETAL);
}

// El cambio acumulado (paso 36): "+3", "−3" con el signo menos U+2212, "" con 0.
static void prueba_cambio() {
  char t[FORMATO_CAMBIO_TAM];
  formato_cambio(3, t);
  COMPROBAR(igual(t, "+3"));
  formato_cambio(-3, t);
  COMPROBAR(igual(t, "\xE2\x88\x92" "3"));
  COMPROBAR(igual(t, FORMATO_MENOS "3"));
  COMPROBAR(std::strlen(t) == 4);   // el menos ocupa 3 bytes
  formato_cambio(0, t);
  COMPROBAR(igual(t, ""));
  formato_cambio(999, t);
  COMPROBAR(igual(t, "+999"));
  // Más allá de 999 se acota (la cápsula no cabría) y no se sale del búfer: de 999 a -99
  // vidas de un tirón, y con los extremos de int.
  formato_cambio(1098, t);
  COMPROBAR(igual(t, "+999"));
  formato_cambio(-1098, t);
  COMPROBAR(igual(t, FORMATO_MENOS "999"));
  COMPROBAR(std::strlen(t) + 1 <= FORMATO_CAMBIO_TAM);
  formato_cambio(INT_MIN, t);
  COMPROBAR(igual(t, FORMATO_MENOS "999"));
  formato_cambio(INT_MAX, t);
  COMPROBAR(igual(t, "+999"));
}

// Lo lleno del medidor de un jugador en la partida (paso 38): con el inicio de su config, y
// quien ha perdido, vacío en lo que se vacía y con su valor real en lo que se llena.
static void prueba_llenado() {
  Partida p(juego_magic(), magic_commander());
  const Contador vidas{MAGIC_VIDAS}, veneno{MAGIC_VENENO}, cmd{MAGIC_COMANDANTE, 1};
  COMPROBAR(formato_llenado(p, 0, vidas) == 1000 && formato_llenado(p, 0, veneno) == 0);
  p.sumar(0, vidas, -9);
  p.sumar(0, veneno, 5);
  p.sumar(0, cmd, 7);    // 7 de 21; le quita 7 vidas: 24 de 40
  COMPROBAR(formato_llenado(p, 0, vidas) == 600);
  COMPROBAR(formato_llenado(p, 0, veneno) == 500);
  COMPROBAR(formato_llenado(p, 0, cmd) == 333);
  p.sumar(0, veneno, 5);   // pierde: las vidas, a 0; el veneno y el comandante, lo real
  COMPROBAR(p.jugador(0).ha_perdido());
  COMPROBAR(formato_llenado(p, 0, vidas) == 0);
  COMPROBAR(formato_llenado(p, 0, veneno) == 1000);
  COMPROBAR(formato_llenado(p, 0, cmd) == 333);
  COMPROBAR(formato_llenado(p, 0, Contador{-1}) == 0);
  COMPROBAR(formato_llenado(p, 0, Contador{CONTADORES_MAX}) == 0);
}

// El medidor (paso 37): de inicio al letal según se vacíe o se llene.
static void prueba_medidor() {
  const DefContador &vidas = magic_contador(MAGIC_VIDAS);
  const DefContador &veneno = magic_contador(MAGIC_VENENO);
  const DefContador &cmd = magic_contador(MAGIC_COMANDANTE);
  // Las vidas, vidas · 1000 / inicio (lo que hacía s_llenado de pagina_mesa), acotado.
  COMPROBAR(formato_medidor(vidas, 40, 40) == 1000);
  COMPROBAR(formato_medidor(vidas, 40, 20) == 500);
  COMPROBAR(formato_medidor(vidas, 40, 1) == 25);
  COMPROBAR(formato_medidor(vidas, 40, 0) == 0);
  COMPROBAR(formato_medidor(vidas, 40, -5) == 0);
  COMPROBAR(formato_medidor(vidas, 40, 999) == 1000);
  COMPROBAR(formato_medidor(vidas, 3, 2) == 666);   // hacia abajo
  for (int inicio : {1, 20, 40, 999}) {
    for (int v = VIDAS_MIN; v <= VIDAS_MAX; v++) {
      long x = static_cast<long>(v) * 1000 / inicio;
      x = x < 0 ? 0 : (x > 1000 ? 1000 : x);
      if (formato_medidor(vidas, inicio, v) != x) COMPROBAR(formato_medidor(vidas, inicio, v) == x);
    }
  }
  // Veneno y comandante se llenan: de 0 al letal.
  COMPROBAR(formato_medidor(veneno, 0, 0) == 0);
  COMPROBAR(formato_medidor(veneno, 0, 5) == 500);
  COMPROBAR(formato_medidor(veneno, 0, 10) == 1000);
  COMPROBAR(formato_medidor(veneno, 0, 50) == 1000);
  COMPROBAR(formato_medidor(cmd, 0, 7) == 333);
  // Sin letal, hasta el final del rango; sin recorrido, no divide por 0.
  DefContador sin = veneno;
  sin.letal = CuandoLetal::Nunca;
  COMPROBAR(formato_medidor(sin, 0, 99) == 1000 && formato_medidor(sin, 0, 33) == 333);
  sin.medidor = Medidor::SeVacia;
  sin.minimo = 0;
  COMPROBAR(formato_medidor(sin, 0, 0) == 1000);
  COMPROBAR(formato_medidor(veneno, 10, 10) == 0);
}

// El color de la cápsula (paso 39): malo si acerca a perder, por el letal del contador.
static void prueba_cambio_malo() {
  const DefContador &vidas = magic_contador(MAGIC_VIDAS);
  const DefContador &veneno = magic_contador(MAGIC_VENENO);
  const DefContador &cmd = magic_contador(MAGIC_COMANDANTE);
  COMPROBAR(formato_cambio_malo(vidas, -3) && !formato_cambio_malo(vidas, 3));
  COMPROBAR(formato_cambio_malo(veneno, 1) && !formato_cambio_malo(veneno, -1));
  COMPROBAR(formato_cambio_malo(cmd, 2) && !formato_cambio_malo(cmd, -2));
  // Sin letal, lo normal: bajar es lo malo, aunque su medidor se llene.
  DefContador sin = veneno;
  sin.letal = CuandoLetal::Nunca;
  COMPROBAR(sin.medidor == Medidor::SeLlena);
  COMPROBAR(formato_cambio_malo(sin, -1) && !formato_cambio_malo(sin, 1));
  // Salvo que el JSON diga que subir es lo malo (rising_is_bad).
  DefContador sube = sin;
  sube.subir_es_malo = true;
  COMPROBAR(formato_cambio_malo(sube, 2) && !formato_cambio_malo(sube, -2));
  COMPROBAR(!formato_cambio_malo(sube, 0));
  // Con 0 no hay nada que decir.
  COMPROBAR(!formato_cambio_malo(vidas, 0) && !formato_cambio_malo(veneno, 0));
  COMPROBAR(!formato_cambio_malo(sin, 0));
}

// "Jn" (formato_jn), en los dos idiomas: "J4" y "P4"; un jugador fuera de rango se acota.
static void prueba_jn() {
  for (const Idioma i : {Idioma::Es, Idioma::En}) {
    const bool es = i == Idioma::Es;
    char jn[FORMATO_JN_TAM];
    formato_jn(3, i, jn);
    COMPROBAR(igual(jn, es ? "J4" : "P4"));
    formato_jn(INT_MAX, i, jn);
    COMPROBAR(igual(jn, es ? "J4" : "P4"));
  }
}

// Los contadores con meta (paso 49), con los juegos de prueba: CARRERA (PUNTOS de 0 a 30,
// se llena y gana con 10 o más) y PREMIOS (de 6 a 0, se vacía y gana con 0).
// - El tono: Meta en la meta (y Letal sigue siendo Letal: las VIDAS de CARRERA).
// - El medidor va de su inicio a la meta, no al final del rango: lleno en la meta si se
//   llena, vacío si se vacía.
// - La cápsula: malo lo que aleja de la meta (en PREMIOS, subir; en CARRERA, bajar).
static void prueba_meta() {
  static JuegoCargado carrera;
  static JuegoCargado premios;
  juego_de_fichero("pruebas/juegos/carrera.json", carrera);
  juego_de_fichero("pruebas/juegos/premios.json", premios);
  const DefContador &puntos = carrera.def.contadores[0];
  const DefContador &premio = premios.def.contadores[0];
  COMPROBAR(puntos.gana == CuandoLetal::IgualOMas && puntos.meta == 10);
  COMPROBAR(puntos.medidor == Medidor::SeLlena && puntos.maximo == 30);
  COMPROBAR(premio.gana == CuandoLetal::IgualOMenos && premio.meta == 0);
  COMPROBAR(premio.medidor == Medidor::SeVacia);

  COMPROBAR(formato_contador_tono(carrera.def, {0}, 9) == TonoContador::Oro);
  COMPROBAR(formato_contador_tono(carrera.def, {0}, 10) == TonoContador::Meta);
  COMPROBAR(formato_contador_tono(carrera.def, {0}, 30) == TonoContador::Meta);
  COMPROBAR(formato_contador_tono(carrera.def, {1}, 0) == LETAL);
  COMPROBAR(formato_contador_tono(carrera.def, {1}, 1) == T_VIDAS);
  COMPROBAR(formato_contador_tono(premios.def, {0}, 1) == TonoContador::Cielo);
  COMPROBAR(formato_contador_tono(premios.def, {0}, 0) == TonoContador::Meta);

  // Se llena hasta la meta (10), no hasta el máximo (30).
  COMPROBAR(formato_medidor(puntos, 0, 0) == 0);
  COMPROBAR(formato_medidor(puntos, 0, 5) == 500);
  COMPROBAR(formato_medidor(puntos, 0, 9) == 900);
  COMPROBAR(formato_medidor(puntos, 0, 10) == 1000);
  COMPROBAR(formato_medidor(puntos, 0, 25) == 1000);
  // Se vacía de su inicio (el del ajuste) a la meta.
  COMPROBAR(formato_medidor(premio, 6, 6) == 1000);
  COMPROBAR(formato_medidor(premio, 6, 3) == 500);
  COMPROBAR(formato_medidor(premio, 6, 0) == 0);
  COMPROBAR(formato_medidor(premio, 4, 2) == 500);
  COMPROBAR(formato_medidor(premio, 4, 6) == 1000);
  // Una meta igual al inicio no divide por 0.
  COMPROBAR(formato_medidor(puntos, 10, 10) == 0);
  COMPROBAR(formato_medidor(premio, 0, 0) == 1000);
  // Y en una partida, con el inicio de su config.
  Partida c(carrera.def, config_de_serie(carrera.def));
  c.sumar(0, {0}, 4);
  COMPROBAR(formato_llenado(c, 0, {0}) == 400);
  Partida q(premios.def, config_de_serie(premios.def));
  q.sumar(1, {0}, -3);
  COMPROBAR(formato_llenado(q, 1, {0}) == 500 && formato_llenado(q, 0, {0}) == 1000);

  // La cápsula: en CARRERA bajar es malo; en PREMIOS, subir.
  COMPROBAR(formato_cambio_malo(puntos, -1) && !formato_cambio_malo(puntos, 2));
  COMPROBAR(formato_cambio_malo(premio, 1) && !formato_cambio_malo(premio, -2));
  COMPROBAR(!formato_cambio_malo(puntos, 0) && !formato_cambio_malo(premio, 0));
}

int main() {
  prueba_jn();
  prueba_cambio_malo();
  prueba_medidor();
  prueba_llenado();
  prueba_texto();
  prueba_rotulos();
  prueba_tono();
  prueba_cambio();
  prueba_meta();

  return comprobar_resumen("prueba_formato_contador");
}
