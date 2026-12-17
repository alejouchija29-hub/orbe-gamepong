// prueba_juego.cpp — Pruebas de la definición del juego (app/juego) y de la de Magic
// (pruebas/juegos/es/magic.json y, desde el paso 63, pruebas/juegos/en/magic.json, leídas por
// pruebas/juego_magic) en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.
//
// Comprueba que la definición de Magic dice exactamente lo que hacía el firmware antes del
// paso 37 (rangos y letales, la config de serie y los presets, que ahora salen de ella;
// los textos de ui/textos), que juego_validar y aspecto_validar la dan
// por buena y que sus textos caben donde se pintan, medidos con las fuentes reales
// (pruebas/medida_fuente) y en sus búferes, en los dos idiomas.

#include <algorithm>
#include <string>

#include "app/config_partida.h"
#include "app/juego.h"
#include "app/juego_validar.h"
#include "app/partida.h"
#include "ui/aspecto_contador.h"
#include "ui/formato_contador.h"
#include "ui/menu.h"
#include "ui/pagina_menu.h"
#include "ui/textos.h"

#include "juego_magic.h"
#include "medida_fuente.h"
#include "comprobar.h"

static const DefinicionJuego &M = juego_magic();
static const DefinicionJuego &M_EN = juego_magic_en();   // paso 63: el Magic en inglés

static const DefContador &contador(const char *id, const DefinicionJuego &def = M) {
  const int i = juego_contador(def, id);
  COMPROBAR(i >= 0);
  return def.contadores[i < 0 ? 0 : i];
}

// El valor del preset para el contador (-1 si no lo lleva).
static int valor_preset(const PresetJuego &p, const char *id) {
  for (int v = 0; v < p.n_valores; v++) {
    if (igual(p.valores[v].contador, id)) return p.valores[v].valor;
  }
  return -1;
}

static void prueba_busquedas() {
  COMPROBAR(juego_contador(M, "life") == 0);
  COMPROBAR(juego_contador(M, "poison") == 1);
  COMPROBAR(juego_contador(M, "tax") == 2);
  COMPROBAR(juego_contador(M, "commander") == 3);
  COMPROBAR(juego_contador(M, "mana") == -1);
  COMPROBAR(juego_contador(M, nullptr) == -1);
  COMPROBAR(juego_principal(M) == 0);
  COMPROBAR(juego_preset(M, "commander") == 0);
  COMPROBAR(juego_preset(M, "standard") == 1);
  COMPROBAR(juego_preset(M, "modern") == -1);
  COMPROBAR(juego_preset(M, nullptr) == -1);

  // juego_texto: el texto; sin él, "" (nunca nullptr).
  TextoJuego t;
  COMPROBAR(igual(juego_texto(t), ""));
  t.t = "UNO";
  COMPROBAR(igual(juego_texto(t), "UNO"));
}

// Lo mismo que hacía el firmware antes del paso 37 (pruebas/juego_magic.h), con la huella
// y la versión que tenía la tabla generada hasta el paso 48.5.
static void prueba_valores_magic() {
  COMPROBAR(igual(M.id, "magic"));
  COMPROBAR(M.version == MAGIC_VERSION && M.version == 7);
  COMPROBAR(M.huella == MAGIC_HUELLA);
  COMPROBAR(igual(juego_texto(M.nombre), "MAGIC"));
  // El inglés: el mismo juego, con su huella (los textos son parte del JSON canónico).
  COMPROBAR(igual(M_EN.id, "magic") && M_EN.version == MAGIC_VERSION);
  COMPROBAR(M_EN.huella == MAGIC_EN_HUELLA && M_EN.huella != M.huella);
  COMPROBAR(igual(juego_texto(M_EN.nombre), "MAGIC"));
  COMPROBAR(M.perder == FinPerder::CualquierLetal);
  COMPROBAR(M.acabar == FinAcabar::UnoEnPie);

  // La de serie de antes del paso 37 (la ConfigPartida{} de entonces): Commander, 4
  // jugadores, 40 vidas, veneno y comandante; y el impuesto (paso 42), en NO hasta el paso 65,
  // que lo pone en SÍ.
  struct {
    int jugadores = 4;
    int ajustes[CONTADORES_MAX] = {40, 1, 1, 1, 0, 0};
  } serie;
  COMPROBAR(M.jugadores.minimo == MESA_JUGADORES_MIN);
  COMPROBAR(M.jugadores.maximo == JUGADORES_MAX);
  COMPROBAR(M.jugadores.de_serie == serie.jugadores);
  COMPROBAR(M.n_contadores == 4);

  const DefContador &vidas = contador("life");
  COMPROBAR(vidas.principal && !vidas.por_rival);
  COMPROBAR(vidas.minimo == VIDAS_MIN && vidas.maximo == VIDAS_MAX);
  COMPROBAR(vidas.inicio == serie.ajustes[MAGIC_VIDAS]);
  COMPROBAR(vidas.paso_rueda == 1);
  COMPROBAR(vidas.letal == CuandoLetal::IgualOMenos && vidas.umbral == 0);
  COMPROBAR(vidas.medidor == Medidor::SeVacia);
  COMPROBAR(vidas.efecto.tipo == TipoEfecto::Ninguno);
  // FORMATO: VIDAS de 1 en 1 en [1, VIDAS_MAX] (config_normalizada, config_sumar).
  COMPROBAR(vidas.ajuste.tipo == TipoAjuste::Inicio);
  COMPROBAR(vidas.ajuste.minimo == 1 && vidas.ajuste.maximo == VIDAS_MAX);
  COMPROBAR(vidas.ajuste.paso == 1 && vidas.ajuste.de_serie == serie.ajustes[MAGIC_VIDAS]);
  COMPROBAR(igual(vidas.icono, "heart") && igual(vidas.tono, "neutral"));

  const DefContador &veneno = contador("poison");
  COMPROBAR(!veneno.principal && !veneno.por_rival);
  COMPROBAR(veneno.minimo == VENENO_MIN && veneno.maximo == VENENO_MAX);
  COMPROBAR(veneno.inicio == 0 && veneno.paso_rueda == 1);
  COMPROBAR(veneno.letal == CuandoLetal::IgualOMas && veneno.umbral == VENENO_LETAL);
  COMPROBAR(veneno.medidor == Medidor::SeLlena);
  COMPROBAR(veneno.efecto.tipo == TipoEfecto::Ninguno);
  COMPROBAR(veneno.ajuste.tipo == TipoAjuste::Activable);
  COMPROBAR(veneno.ajuste.de_serie == serie.ajustes[MAGIC_VENENO]);
  COMPROBAR(igual(veneno.icono, "drop") && igual(veneno.tono, "poison"));

  // El impuesto (paso 42): de 2 en 2 y sin letal, con un máximo al que se llega justo.
  const DefContador &impuesto = contador("tax");
  COMPROBAR(!impuesto.principal && !impuesto.por_rival);
  COMPROBAR(impuesto.minimo == 0 && impuesto.maximo == IMPUESTO_MAX);
  COMPROBAR(impuesto.inicio == 0 && impuesto.paso_rueda == 2);
  COMPROBAR((impuesto.maximo - impuesto.inicio) % impuesto.paso_rueda == 0);
  COMPROBAR(impuesto.letal == CuandoLetal::Nunca);
  COMPROBAR(impuesto.subir_es_malo);
  COMPROBAR(impuesto.medidor == Medidor::SeLlena);
  COMPROBAR(impuesto.efecto.tipo == TipoEfecto::Ninguno);
  COMPROBAR(impuesto.ajuste.tipo == TipoAjuste::Activable);
  COMPROBAR(impuesto.ajuste.de_serie == serie.ajustes[MAGIC_IMPUESTO]);
  COMPROBAR(igual(impuesto.icono, "pip") && igual(impuesto.tono, "tax"));

  const DefContador &comandante = contador("commander");
  COMPROBAR(!comandante.principal && comandante.por_rival);
  COMPROBAR(comandante.minimo == COMANDANTE_MIN && comandante.maximo == COMANDANTE_MAX);
  COMPROBAR(comandante.inicio == 0 && comandante.paso_rueda == 1);
  COMPROBAR(comandante.letal == CuandoLetal::IgualOMas &&
            comandante.umbral == COMANDANTE_LETAL);
  COMPROBAR(comandante.medidor == Medidor::SeLlena);
  COMPROBAR(comandante.efecto.tipo == TipoEfecto::RestarDe);
  COMPROBAR(igual(comandante.efecto.contador, "life"));
  COMPROBAR(comandante.ajuste.tipo == TipoAjuste::Activable);
  COMPROBAR(comandante.ajuste.de_serie == serie.ajustes[MAGIC_COMANDANTE]);
  COMPROBAR(config_de_serie(M).jugadores == serie.jugadores);
  for (int i = 0; i < CONTADORES_MAX; i++) {
    COMPROBAR(config_de_serie(M).ajustes[i] == serie.ajustes[i]);
  }
  COMPROBAR(igual(comandante.icono, "crown") && igual(comandante.tono, "commander"));

  // Los letales a cada lado del umbral: los de pruebas/juego_magic.h.
  COMPROBAR(contador_es_letal(vidas, 0) && !contador_es_letal(vidas, 1));
  COMPROBAR(contador_es_letal(veneno, VENENO_LETAL));
  COMPROBAR(!contador_es_letal(veneno, VENENO_LETAL - 1));
  COMPROBAR(contador_es_letal(comandante, COMANDANTE_LETAL));
  COMPROBAR(!contador_es_letal(comandante, COMANDANTE_LETAL - 1));

  // Los índices de pruebas/juego_magic.h (los que usan las demás pruebas).
  COMPROBAR(juego_contador(M, "life") == MAGIC_VIDAS);
  COMPROBAR(juego_contador(M, "poison") == MAGIC_VENENO);
  COMPROBAR(juego_contador(M, "tax") == MAGIC_IMPUESTO);
  COMPROBAR(juego_contador(M, "commander") == MAGIC_COMANDANTE);

  // Los presets, los de config_commander() y config_estandar() de antes del paso 37:
  // Commander a 4 con 40 vidas, veneno y comandante; Estándar a 2 con 20, sin comandante.
  COMPROBAR(M.n_presets == 2);
  const struct {
    const char *id;
    int jugadores, vidas, veneno, comandante;
  } presets[] = {{"commander", 4, 40, 1, 1}, {"standard", 2, 20, 1, 0}};
  for (const auto &p : presets) {
    const int i = juego_preset(M, p.id);
    COMPROBAR(i >= 0);
    if (i < 0) continue;
    const PresetJuego &pr = M.presets[i];
    COMPROBAR(pr.jugadores == p.jugadores);
    COMPROBAR(pr.n_valores == 4);
    // El impuesto (paso 65): en SÍ en COMMANDER, en NO en ESTANDAR (sin comandante no hay).
    COMPROBAR(valor_preset(pr, "tax") == p.comandante);
    COMPROBAR(valor_preset(pr, "life") == p.vidas);
    COMPROBAR(valor_preset(pr, "poison") == p.veneno);
    COMPROBAR(valor_preset(pr, "commander") == p.comandante);
    const ConfigPartida c = config_preset(M, p.id);
    COMPROBAR(c.jugadores == p.jugadores && c.ajustes[MAGIC_VIDAS] == p.vidas);
    COMPROBAR(c.ajustes[MAGIC_VENENO] == p.veneno);
    COMPROBAR(c.ajustes[MAGIC_COMANDANTE] == p.comandante);
    COMPROBAR(c.ajustes[MAGIC_IMPUESTO] == p.comandante);
  }
}

// Los textos, los que pintaba el firmware antes del paso 37 (de ui/textos): los españoles en
// pruebas/juegos/es/magic.json y los ingleses en pruebas/juegos/en/magic.json (paso 63).
static void prueba_textos_magic() {
  const struct {
    const char *id;
    const char *es;
    const char *en;
  } nombres[] = {{"life", "VIDAS", "LIFE"},
                 {"poison", "VENENO", "POISON"},
                 {"tax", "IMPUESTO", "TAX"},
                 {"commander", "COMANDANTE", "COMMANDER"}};
  for (const auto &x : nombres) {
    COMPROBAR(igual(juego_texto(contador(x.id).nombre), x.es));
    COMPROBAR(igual(juego_texto(contador(x.id, M_EN).nombre), x.en));
  }
  COMPROBAR(igual(juego_texto(contador("life").nombre_uno), "VIDA"));
  COMPROBAR(igual(juego_texto(contador("life", M_EN).nombre_uno), "LIFE"));
  COMPROBAR(igual(juego_texto(contador("life").etiqueta_mesa), "VIDAS"));
  COMPROBAR(igual(juego_texto(contador("life", M_EN).etiqueta_mesa), "LIFE"));
  COMPROBAR(contador("poison").nombre_uno.t == nullptr);
  COMPROBAR(contador("poison", M_EN).nombre_uno.t == nullptr);
  COMPROBAR(igual(juego_texto(contador("commander").etiqueta_mesa), "CMDR"));
  COMPROBAR(igual(juego_texto(contador("commander", M_EN).etiqueta_mesa), "CMDR"));
  COMPROBAR(igual(juego_texto(contador("tax").etiqueta_mesa), "IMPUESTO"));
  COMPROBAR(igual(juego_texto(contador("tax", M_EN).etiqueta_mesa), "TAX"));
}

// Que cada texto cabe donde se pinta, con sus glifos, en los dos idiomas.
static void prueba_medidas() {
  // El rótulo de la partida más largo de hoy ("COMANDANTE J4"; el tope que se midió en UNO, que
  // ya no está: ningún nombre de contador pasa de él).
  // Desde el paso 63, también "COMANDANTE P4" (el Magic en español con la placa en inglés):
  // 225 px, y el hueco que tenía UNO era de 274.
  const int rotulo_max = std::max(fuente_ancho(montserrat_texto_24, "COMANDANTE J4"),
                                  fuente_ancho(montserrat_texto_24, "COMANDANTE P4"));
  // La etiqueta de la mesa del principal de Magic: como mucho lo que mide "VIDAS" (la que
  // prueba_pagina_mesa mide en FRENTE y en LISTA). De las demás, solo que tienen sus
  // glifos. El tope general de cualquier juego (106 px, el hueco real de FRENTE con 4) lo
  // comprueba prueba_juegos_publicados con todos los de juegos/ (paso 52).
  const int etiqueta_max = fuente_ancho(montserrat_texto_14, "VIDAS");
  COMPROBAR(rotulo_max > 0 && etiqueta_max > 0);
  // Los dos Magic, con la placa en cada idioma (los textos de la interfaz, "J4" y "SÍ").
  for (const DefinicionJuego *def : {&M, &M_EN}) {
    for (int c = 0; c < def->n_contadores; c++) {
      const DefContador &d = def->contadores[c];
      for (Idioma i : IDIOMAS_TODOS) {
        const std::string nombre = juego_texto(d.nombre);
        // Página de FORMATO: rótulo en la Montserrat 32, ≤ 280 px, en MENU_ROTULO_TAM.
        const int pagina = fuente_ancho(montserrat_texto_32, nombre.c_str());
        COMPROBAR(pagina > 0 && pagina <= 280);
        COMPROBAR(nombre.size() < MENU_ROTULO_TAM);
        // Rótulo de la partida: nombre + " J4" en la Montserrat 24 (el de un contador por
        // rival es el más largo; se mide en todos).
        const std::string rotulo = nombre + " " + texto(Texto::PrefijoJugador, i) + "4";
        const int ancho = fuente_ancho(montserrat_texto_24, rotulo.c_str());
        COMPROBAR(ancho > 0 && ancho <= rotulo_max);
        COMPROBAR(rotulo.size() < FORMATO_ROTULO_TAM);
        // La línea del Serial de FORMATO ("VENENO: SÍ").
        const std::string linea = nombre + ": " + texto(Texto::Si, i);
        COMPROBAR(linea.size() < MENU_LINEA_TAM);
        // La etiqueta de la mesa, en la Montserrat 14.
        const char *etiqueta = juego_texto(d.etiqueta_mesa);
        const int e = fuente_ancho(montserrat_texto_14, etiqueta);
        COMPROBAR(e > 0);
        if (d.principal) COMPROBAR(e <= etiqueta_max);
      }
    }
    // El nombre del juego, bajo NUEVA PARTIDA en el menú (paso 84.3; Montserrat 24, ≤ 280 px).
    const char *nombre = juego_texto(def->nombre);
    const int ancho = fuente_ancho(montserrat_texto_24, nombre);
    COMPROBAR(ancho > 0 && ancho <= 280);
    COMPROBAR(std::strlen(nombre) < PAGINA_TEXTO_TAM);
  }
}

// La de Magic vale para el firmware.
static void prueba_valida() {
  COMPROBAR(juego_validar(M).vale());
  COMPROBAR(aspecto_validar(M).vale());
}

int main() {
  prueba_busquedas();
  prueba_valores_magic();
  prueba_textos_magic();
  prueba_medidas();
  prueba_valida();
  return comprobar_resumen("prueba_juego");
}
