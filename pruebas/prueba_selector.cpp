// prueba_selector.cpp — Pruebas de ui/selector (paso 69.3) en el PC, sin LVGL: las opciones de
// quién ataca (NADIE y los rivales en pie, sin la víctima; el elegido y el deducido marcados), la
// geometría (dentro del cristal, sin pisarse ni pisar el título), a qué opción toca un dedo, los
// textos de cada círculo (con la Montserrat real: caben en su hueco) y los colores.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "app/partida.h"
#include "ui/centro_mesa.h"
#include "ui/nombre_jugador.h"
#include "ui/selector.h"
#include "ui/textos.h"
#include "ui/tema.h"

#include "comprobar.h"
#include "juego_magic.h"
#include "medida_fuente.h"

using A = AtacanteFila;

static Partida s_partida(int n) {
  ConfigPartida c = magic_commander();
  c.jugadores = n;
  return Partida(juego_magic(), config_normalizada(juego_magic(), c));
}

static bool es(const OpcionSelector &o, int j, bool elegida, bool deducida) {
  return o.jugador == j && o.elegida == elegida && o.deducida == deducida;
}

static void prueba_opciones() {
  // 4 jugadores, víctima J2, sin atacante: NADIE (elegida: es lo que hay) y J1, J3, J4.
  const Partida p4 = s_partida(4);
  ListaSelector l = selector_atacante(p4, 1, A{});
  COMPROBAR(l.n == 4);
  COMPROBAR(es(l.op[0], -1, true, false) && es(l.op[1], 0, false, false));
  COMPROBAR(es(l.op[2], 2, false, false) && es(l.op[3], 3, false, false));
  // Elegido J4.
  l = selector_atacante(p4, 1, A{3, false});
  COMPROBAR(es(l.op[0], -1, false, false) && es(l.op[3], 3, true, false));
  COMPROBAR(!l.op[1].elegida && !l.op[2].elegida);
  // Deducido del turno J1: apagado, nada elegido.
  l = selector_atacante(p4, 1, A{0, true});
  COMPROBAR(es(l.op[0], -1, false, false) && es(l.op[1], 0, false, true));
  for (int k = 0; k < l.n; k++) COMPROBAR(!l.op[k].elegida);
  // Sin NADIE: solo los rivales.
  l = selector_atacante(p4, 0, A{2, false}, false);
  COMPROBAR(l.n == 3 && es(l.op[0], 1, false, false) && es(l.op[1], 2, true, false));
  // LISTA·COMANDANTE (69.5): sin NADIE y sin víctima (-1), todos los que siguen en pie, quien
  // ataca elegido; con 4, en 2×2 como siempre.
  l = selector_atacante(p4, -1, A{2, false}, false);
  COMPROBAR(l.n == 4 && es(l.op[0], 0, false, false) && es(l.op[2], 2, true, false));
  COMPROBAR(es(l.op[3], 3, false, false));
  // 3 jugadores: NADIE y dos rivales.
  const Partida p3 = s_partida(3);
  l = selector_atacante(p3, 2, A{});
  COMPROBAR(l.n == 3 && l.op[0].jugador == -1 && l.op[1].jugador == 0 && l.op[2].jugador == 1);
  // 2 jugadores: NADIE y el rival (el gestor no lo abre con 2, pero vale).
  l = selector_atacante(s_partida(2), 0, A{1, false});
  COMPROBAR(l.n == 2 && es(l.op[1], 1, true, false));
  // Con J3 fuera, no sale.
  Partida q = s_partida(4);
  q.sumar(2, Contador{MAGIC_VIDAS, -1}, -100);
  COMPROBAR(q.jugador(2).ha_perdido());
  l = selector_atacante(q, 0, A{});
  COMPROBAR(l.n == 3 && l.op[1].jugador == 1 && l.op[2].jugador == 3);
  // La víctima nunca sale.
  for (int v = 0; v < 4; v++) {
    l = selector_atacante(p4, v, A{});
    for (int k = 0; k < l.n; k++) COMPROBAR(l.op[k].jugador != v);
  }
}

// La caja del título (Montserrat 24 centrada en SELECTOR_TITULO_DY), para no pisarla.
static double s_titulo_abajo() {
  double abajo = -1000;
  for (const Idioma i : IDIOMAS_TODOS) {
    const TintaFuente k = fuente_caja(montserrat_texto_24, texto(Texto::QuienAtaca, i));
    const double y = SELECTOR_TITULO_DY - fuente_alto(montserrat_texto_24) / 2.0 + k.abajo;
    if (y > abajo) abajo = y;
  }
  return abajo;
}

static void prueba_geometria() {
  const double r = SELECTOR_LADO / 2.0;
  const double titulo = s_titulo_abajo();
  double peor_radio = 0, peor_hueco = 1e9, peor_titulo = 1e9;
  for (int n = 2; n <= SELECTOR_OPCIONES_MAX; n++) {
    for (int k = 0; k < n; k++) {
      const PuntoSelector c = selector_centro(n, k);
      // Dentro del cristal, con el borde.
      const double lejos = std::hypot(c.x, c.y) + r;
      COMPROBAR(lejos <= SELECTOR_RADIO_MAX);
      peor_radio = std::fmax(peor_radio, lejos);
      // Debajo del título, con aire.
      COMPROBAR(c.y - r - titulo >= 8);
      peor_titulo = std::fmin(peor_titulo, c.y - r - titulo);
      // Sin pisar a los demás.
      for (int m = k + 1; m < n; m++) {
        const PuntoSelector d = selector_centro(n, m);
        const double hueco = std::hypot(c.x - d.x, c.y - d.y) - 2 * r;
        COMPROBAR(hueco >= 6);
        peor_hueco = std::fmin(peor_hueco, hueco);
      }
      // Su centro es suyo, y a SELECTOR_TOQUE_R también (si no está más cerca de otro).
      COMPROBAR(selector_opcion_en(n, c.x, c.y) == k);
      COMPROBAR(selector_opcion_en(n, c.x, c.y + SELECTOR_TOQUE_R) == k ||
                selector_opcion_en(n, c.x, c.y + SELECTOR_TOQUE_R) == -1 || n == 4);
      // Más allá, de nadie (hacia fuera, donde no hay otro).
      const double dx = c.x == 0 ? 0 : (c.x > 0 ? 1 : -1);
      if (dx != 0) {
        COMPROBAR(selector_opcion_en(n, c.x + static_cast<int>(dx) * (SELECTOR_TOQUE_R + 1), c.y) ==
                  -1);
      }
    }
  }
  // Las posiciones del plan.
  COMPROBAR((selector_centro(4, 0) == PuntoSelector{-58, -30}));
  COMPROBAR((selector_centro(4, 3) == PuntoSelector{58, 72}));
  COMPROBAR((selector_centro(3, 2) == PuntoSelector{96, 0}));
  COMPROBAR((selector_centro(2, 0) == PuntoSelector{-52, 0}));
  COMPROBAR((selector_centro(4, 4) == PuntoSelector{}) && (selector_centro(4, -1) == PuntoSelector{}));
  // Con 3 en fila los toques se tocan: el más cercano gana.
  COMPROBAR(selector_opcion_en(3, 47, 0) == 1 && selector_opcion_en(3, 49, 0) == 2);
  // El centro, el título y lo de fuera: de nadie (con 4, el centro queda entre los cuatro).
  COMPROBAR(selector_opcion_en(4, 0, 21) == -1);
  COMPROBAR(selector_opcion_en(4, 0, SELECTOR_TITULO_DY) == -1);
  COMPROBAR(selector_opcion_en(2, 0, 120) == -1 && selector_opcion_en(0, 0, 0) == -1);
  // El título cabe en el cristal (sus esquinas de arriba, a r <= 166).
  for (const Idioma i : IDIOMAS_TODOS) {
    const char *t = texto(Texto::QuienAtaca, i);
    const int w = fuente_ancho(montserrat_texto_24, t);
    COMPROBAR(w > 0);   // con sus glifos (¿, É)
    const TintaFuente k = fuente_caja(montserrat_texto_24, t);
    const double arriba = SELECTOR_TITULO_DY - fuente_alto(montserrat_texto_24) / 2.0 + k.arriba;
    COMPROBAR(std::hypot(w / 2.0, arriba) <= 166);
    COMPROBAR(std::strlen(t) < static_cast<size_t>(SELECTOR_TITULO_TAM));
  }
  std::printf("prueba_selector: lo mas lejano a r %.1f, %.1f px entre circulos y %.1f al titulo\n",
              peor_radio, peor_hueco, peor_titulo);
}

static int s_ancho(const char *t, int talla) {
  const lv_font_t &f = talla == 14 ? montserrat_texto_14
                       : talla == 20 ? montserrat_texto_20
                                     : montserrat_texto_24;
  return fuente_ancho(f, t);
}
static const lv_font_t &s_fuente(int talla) {
  return talla == 14 ? montserrat_texto_14 : montserrat_texto_20;
}

static void prueba_pagina() {
  ConfigPartida c = config_normalizada(juego_magic(), magic_commander());
  const Partida p(juego_magic(), c);
  const ListaSelector l = selector_atacante(p, 1, A{3, false});
  for (const Idioma i : IDIOMAS_TODOS) {
    const PaginaSelector x = pagina_selector(l, PropositoSelector::Atacante, c, i, s_ancho);
    COMPROBAR(igual(x.titulo, texto(Texto::QuienAtaca, i)) && x.titulo_dy == SELECTOR_TITULO_DY);
    COMPROBAR(x.n == 4);
    COMPROBAR(x.op[0].nadie && igual(x.op[0].texto, texto(Texto::Nadie, i)));
    // "NADIE" cabe en la 20; "NO ONE", no: en la 14.
    COMPROBAR(x.op[0].talla == (i == ES ? 20 : 14));
    COMPROBAR(igual(x.op[1].texto, i == ES ? "J1" : "P1") && x.op[1].talla == 20);
    COMPROBAR(x.op[3].elegida && !x.op[3].deducida && x.op[3].color == c.colores[3]);
    for (int k = 0; k < x.n; k++) {
      COMPROBAR(x.op[k].pos == selector_centro(4, k));
      COMPROBAR(x.op[k].texto_dy == (x.op[k].talla == 14 ? SELECTOR_TEXTO_DY_14
                                                         : SELECTOR_TEXTO_DY_20));
      // Cada texto, con sus glifos y en el hueco del círculo.
      const int w = fuente_ancho(s_fuente(x.op[k].talla), x.op[k].texto);
      COMPROBAR(w > 0 && w <= nombre_hueco(SitioNombre::Selector, x.op[k].talla, 4));
    }
    // Sin medir, todo en la 20 (no hay con qué saber que no cabe).
    const PaginaSelector y = pagina_selector(l, PropositoSelector::Atacante, c, i, nullptr);
    COMPROBAR(y.op[0].talla == 20 && y.op[2].talla == 20);
  }
  // Con nombres que caben: el nombre; con uno que no, todos "Jn" (todos o ninguno).
  nombre_copiar(c.nombres[0], "ANA");
  nombre_copiar(c.nombres[2], "LUIS");
  PaginaSelector x = pagina_selector(l, PropositoSelector::Atacante, c, ES, s_ancho);
  COMPROBAR(igual(x.op[1].texto, "ANA") && igual(x.op[2].texto, "LUIS") && igual(x.op[3].texto, "J4"));
  COMPROBAR(x.op[0].talla == 20);
  nombre_copiar(c.nombres[3], "WWWWWW");
  x = pagina_selector(l, PropositoSelector::Atacante, c, ES, s_ancho);
  if (s_ancho("WWWWWW", 14) > nombre_hueco(SitioNombre::Selector, 14, 4)) {
    COMPROBAR(igual(x.op[1].texto, "J1") && igual(x.op[3].texto, "J4"));
  }
  // Igualdad.
  COMPROBAR(x == x);
  PaginaSelector z = x;
  z.op[2].elegida = !z.op[2].elegida;
  COMPROBAR(!(z == x));
}

static void prueba_colores() {
  const Tema &t = tema_oscuro();
  ConfigPartida c = config_normalizada(juego_magic(), magic_commander());
  const Partida p(juego_magic(), c);
  // J4 elegido, J1 deducido no a la vez: dos listas.
  const PaginaSelector e = pagina_selector(selector_atacante(p, 1, A{3, false}),
                                           PropositoSelector::Atacante, c, ES, nullptr);
  const ColoresSelector k = colores_selector(e, t);
  COMPROBAR(k.velo == t.mesa_separador && k.velo_opa == t.selector_velo_opa && k.titulo == t.texto);
  const ColoresPildora nadie = tema_pildora(t, 0, false, true);
  COMPROBAR(k.op[0].fondo == nadie.fondo && k.op[0].borde == nadie.borde);
  COMPROBAR(k.op[0].texto == nadie.texto && k.op[0].borde_ancho == SELECTOR_BORDE);
  const ColoresJugador j1 = tema_color(t, c.colores[0]);
  COMPROBAR(k.op[1].fondo == j1.fondo && k.op[1].borde == j1.acento && k.op[1].texto == t.texto);
  const ColoresJugador j4 = tema_color(t, c.colores[3]);
  COMPROBAR(k.op[3].fondo == j4.fondo && k.op[3].borde == t.texto);
  COMPROBAR(k.op[3].borde_ancho == SELECTOR_BORDE_ELEGIDA);
  // Deducido J1: como la píldora deducida.
  const PaginaSelector d = pagina_selector(selector_atacante(p, 1, A{0, true}),
                                           PropositoSelector::Atacante, c, ES, nullptr);
  const ColoresSelector kd = colores_selector(d, t);
  const ColoresPildora pd = tema_pildora(t, c.colores[0], true, false);
  COMPROBAR(kd.op[1].fondo == pd.fondo && kd.op[1].borde == pd.borde && kd.op[1].texto == pd.texto);
  COMPROBAR(kd.op[1].borde_ancho == SELECTOR_BORDE);
  // NADIE elegido: borde y texto blancos.
  const PaginaSelector n = pagina_selector(selector_atacante(p, 1, A{}),
                                           PropositoSelector::Atacante, c, ES, nullptr);
  const ColoresSelector kn = colores_selector(n, t);
  COMPROBAR(kn.op[0].borde == t.texto && kn.op[0].texto == t.texto);
  COMPROBAR(kn.op[0].borde_ancho == SELECTOR_BORDE_ELEGIDA && kn.op[0].fondo == nadie.fondo);
}

// Paso 70.5: el selector de un marcador. Una marca: todos y NADIE al final, el dueño elegido; un
// sí/no: todos, sin NADIE, con ✓ los que lo tienen; los caídos, atenuados. El título, el nombre del
// marcador en la 24, la 20 o la 14 (cabe en SELECTOR_TITULO_ANCHO); el ✓, dentro del cristal y sin
// pisar a los vecinos.
static void prueba_marcador() {
  const DefinicionJuego &d = juego_magic();
  ConfigPartida c = config_normalizada(d, magic_commander());
  Partida p(d, c);
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  ListaSelector l = selector_marcador(p, e, 0);   // MONARCA, sin dueño
  COMPROBAR(l.n == 5 && l.op[4].jugador == -1 && l.op[4].elegida);
  for (int j = 0; j < 4; j++) COMPROBAR(l.op[j].jugador == j && !l.op[j].elegida && !l.op[j].marcada);
  marcadores_pasar(d, e, 0, 2);
  p.sumar(1, p.principal(), -100);   // J2 cae
  l = selector_marcador(p, e, 0);
  COMPROBAR(l.op[2].elegida && !l.op[4].elegida && l.op[1].deducida && !l.op[2].deducida);
  // Un sí/no: sin NADIE.
  marcadores_alternar(d, e, 3, 0);
  marcadores_alternar(d, e, 3, 3);
  l = selector_marcador(p, e, 3);
  COMPROBAR(l.n == 4 && l.op[0].marcada && !l.op[1].marcada && l.op[3].marcada);
  for (int j = 0; j < 4; j++) COMPROBAR(!l.op[j].elegida);
  // Un estado no tiene selector.
  COMPROBAR(selector_marcador(p, e, 2).n == 0 && selector_marcador(p, e, 7).n == 0);
  // Con 2 jugadores, una marca: 3 en fila.
  ConfigPartida dos = config_normalizada(d, magic_estandar());
  COMPROBAR(selector_marcador(Partida(d, dos), e, 0).n == 3);

  // La página: el título y su talla; el ✓.
  l = selector_marcador(p, e, 3);
  PaginaSelector x = pagina_selector(l, PropositoSelector::SiNo, c, ES, s_ancho, "BENDICION");
  COMPROBAR(igual(x.titulo, "BENDICION") && x.titulo_talla == 24);
  COMPROBAR(x.op[0].marcada && !x.op[1].marcada);
  COMPROBAR(colores_selector(x, tema_oscuro()).marca_fondo == tema_oscuro().texto);
  // Los nombres de todos los marcadores de los juegos publicados caben en alguna talla.
  for (const std::string &ruta : juegos_publicados()) {
    static JuegoCargado s_juego;
    juego_de_fichero(ruta.c_str(), s_juego);
    for (int m = 0; m < s_juego.def.n_marcadores; m++) {
      const char *t = juego_texto(s_juego.def.marcadores[m].nombre);
      x = pagina_selector(l, PropositoSelector::Marca, c, ES, s_ancho, t);
      COMPROBAR(s_ancho(t, x.titulo_talla) <= SELECTOR_TITULO_ANCHO);
      // Y, con la tinta de arriba, dentro del cristal como el de QUIÉN ATACA.
      const TintaFuente k = fuente_caja(x.titulo_talla == 14   ? montserrat_texto_14
                                        : x.titulo_talla == 20 ? montserrat_texto_20
                                                               : montserrat_texto_24,
                                        t);
      const double arriba = SELECTOR_TITULO_DY - fuente_alto(montserrat_texto_24) / 2.0 + k.arriba;
      COMPROBAR(std::hypot(s_ancho(t, x.titulo_talla) / 2.0, arriba) <= 166);
    }
  }
  // Doce "W" no caben en la 24 ni en la 20: en la 14.
  x = pagina_selector(l, PropositoSelector::Marca, c, ES, s_ancho, "WWWWWWWWWWWW");
  COMPROBAR(x.titulo_talla == 14 && s_ancho("WWWWWWWWWWWW", 14) <= SELECTOR_TITULO_ANCHO);
  // El ✓: dentro del cristal y lejos de los círculos de al lado, con todas las formas.
  for (int n = 2; n <= SELECTOR_OPCIONES_MAX; n++) {
    for (int k = 0; k < n; k++) {
      const PuntoSelector q = selector_centro(n, k);
      const double mx = q.x + SELECTOR_MARCA_DX, my = q.y + SELECTOR_MARCA_DY;
      COMPROBAR(std::hypot(mx, my) + SELECTOR_MARCA_LADO / 2.0 <= SELECTOR_RADIO_MAX);
      for (int o = 0; o < n; o++) {
        if (o == k) continue;
        const PuntoSelector v = selector_centro(n, o);
        COMPROBAR(std::hypot(mx - v.x, my - v.y) >= SELECTOR_LADO / 2.0 + SELECTOR_MARCA_LADO / 2.0);
      }
    }
  }
  COMPROBAR((selector_centro(5, 0) == PuntoSelector{-52, -40}));
  COMPROBAR((selector_centro(5, 4) == PuntoSelector{96, 56}));
}

// Paso 72.4: el selector de un estado (DIA Y NOCHE): un círculo por valor y NADA al final, con el
// icono y el tono de cada valor, su nombre en la 14 (el más ancho de los juegos publicados, en los
// dos idiomas, y NADA/NONE caben en la cuerda del círculo), sus colores y la elegida.
static void prueba_estado() {
  const DefinicionJuego &d = juego_magic();
  const int DIA_NOCHE = 2;
  ConfigPartida c = config_normalizada(d, magic_commander());
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  ListaSelector l = selector_estado(d, e, DIA_NOCHE);
  // DIA, NOCHE y NADA, este el de ahora (sin valor).
  COMPROBAR(l.n == 3 && l.op[0].valor == 0 && l.op[1].valor == 1 && l.op[2].valor == -1);
  COMPROBAR(!l.op[0].elegida && !l.op[1].elegida && l.op[2].elegida);
  COMPROBAR(igual(l.op[0].nombre, "DIA") && igual(l.op[1].nombre, "NOCHE"));
  COMPROBAR(l.op[0].icono == centro_icono_indice("sun") && l.op[0].tono == TonoContador::Oro);
  COMPROBAR(l.op[1].icono >= 0 && l.op[1].tono == TonoContador::Lila && l.op[2].icono == -1);
  // Con NOCHE puesta, es la elegida.
  marcadores_poner_valor(d, e, DIA_NOCHE, 1);
  l = selector_estado(d, e, DIA_NOCHE);
  COMPROBAR(!l.op[0].elegida && l.op[1].elegida && !l.op[2].elegida);
  // Lo que no es un estado no tiene selector de estado.
  COMPROBAR(selector_estado(d, e, 0).n == 0 && selector_estado(d, e, 3).n == 0 &&
            selector_estado(d, e, 7).n == 0 && selector_estado(d, e, -1).n == 0);

  // La página: título, los valores con icono, tono y nombre en la 14 por debajo del icono, y NADA.
  PaginaSelector x = pagina_selector(l, PropositoSelector::Estado, c, ES, s_ancho, "DIA Y NOCHE");
  COMPROBAR(igual(x.titulo, "DIA Y NOCHE") && x.n == 3);
  for (int k = 0; k < 2; k++) {
    COMPROBAR(x.op[k].icono == l.op[k].icono && x.op[k].tono == l.op[k].tono && !x.op[k].nadie);
    COMPROBAR(x.op[k].talla == SELECTOR_TALLA_PEQUENA && x.op[k].texto_dy == SELECTOR_ESTADO_NOMBRE_DY);
    COMPROBAR(x.op[k].pos == selector_centro(3, k) && !x.op[k].marcada);
  }
  COMPROBAR(igual(x.op[1].texto, "NOCHE") && x.op[1].elegida && !x.op[0].elegida);
  COMPROBAR(x.op[2].nadie && x.op[2].icono == -1 && igual(x.op[2].texto, texto(Texto::Nada, ES)));
  x = pagina_selector(l, PropositoSelector::Estado, c, Idioma::En, s_ancho, "DAY AND NIGHT");
  COMPROBAR(igual(x.op[2].texto, "NONE"));
  // Sin ancho (sin medir), también.
  x = pagina_selector(l, PropositoSelector::Estado, c, ES, nullptr, "DIA Y NOCHE");
  COMPROBAR(x.n == 3 && x.op[0].icono >= 0 && x.op[2].nadie);

  // Los colores: el negro, con el borde y el icono en el tono; NADA, como NADIE; la de ahora, con
  // el borde blanco.
  const Tema &t = tema_oscuro();
  x = pagina_selector(l, PropositoSelector::Estado, c, ES, s_ancho, "DIA Y NOCHE");
  const ColoresSelector k = colores_selector(x, t);
  const ColorTono oro = tema_tono(t, TonoContador::Oro), lila = tema_tono(t, TonoContador::Lila);
  COMPROBAR(k.op[0].fondo == t.mesa_separador && k.op[0].texto == t.texto);
  COMPROBAR(k.op[0].borde == tema_mezcla(oro.color, t.mesa_separador, oro.opa));
  COMPROBAR(k.op[0].icono == oro.color && k.op[0].icono_opa == oro.opa);
  COMPROBAR(k.op[0].borde_ancho == SELECTOR_BORDE);
  COMPROBAR(k.op[1].fondo == t.mesa_separador && k.op[1].borde == t.texto &&
            k.op[1].borde_ancho == SELECTOR_BORDE_ELEGIDA);
  COMPROBAR(k.op[1].icono == lila.color && k.op[1].texto == t.texto);
  const ColoresPildora nadie = tema_pildora(t, 0, false, true);
  COMPROBAR(k.op[2].fondo == t.mesa_separador && k.op[2].borde == nadie.borde &&
            k.op[2].texto == nadie.texto && k.op[2].borde_ancho == SELECTOR_BORDE);
  // NADA elegida (sin valor): borde y texto blancos.
  marcadores_quitar(d, e, DIA_NOCHE);
  x = pagina_selector(selector_estado(d, e, DIA_NOCHE), PropositoSelector::Estado, c, ES, s_ancho,
                      "DIA Y NOCHE");
  const ColoresSelector kn = colores_selector(x, t);
  COMPROBAR(kn.op[2].borde == t.texto && kn.op[2].texto == t.texto &&
            kn.op[2].borde_ancho == SELECTOR_BORDE_ELEGIDA);
  // La página y los colores cambian con el valor elegido (la vista repinta solo lo que cambia).
  COMPROBAR(!(x == pagina_selector(l, PropositoSelector::Estado, c, ES, s_ancho, "DIA Y NOCHE")));

  // Geometría de un círculo: el icono (32 px, en SELECTOR_ESTADO_ICONO_DY) sobre el nombre, sin
  // tocarse y dentro del círculo (radio 44, menos el borde).
  const double radio = SELECTOR_LADO / 2.0 - SELECTOR_BORDE;
  const double alto14 = fuente_alto(montserrat_texto_14);
  const double icono_abajo = SELECTOR_ESTADO_ICONO_DY + 16;
  COMPROBAR(SELECTOR_ESTADO_NOMBRE_DY - alto14 / 2.0 > icono_abajo - 2);
  COMPROBAR(std::hypot(16, SELECTOR_ESTADO_ICONO_DY - 16) <= radio);
  // Cada nombre de valor de los juegos publicados, en los dos idiomas, y NADA/NONE: su tinta, con
  // la línea del nombre centrada en la x del círculo y a SELECTOR_ESTADO_NOMBRE_DY, dentro de él.
  int valores = 0;
  for (const std::string &ruta : juegos_publicados()) {
    static JuegoCargado s_juego;
    juego_de_fichero(ruta.c_str(), s_juego);
    for (int m = 0; m < s_juego.def.n_marcadores; m++) {
      const DefMarcador &dm = s_juego.def.marcadores[m];
      if (dm.tipo != TipoMarcador::Estado) continue;
      EstadoMarcadores vacio;
      marcadores_reiniciar(s_juego.def, vacio);
      const ListaSelector lj = selector_estado(s_juego.def, vacio, m);
      COMPROBAR(lj.n == dm.n_valores + 1 && lj.n <= SELECTOR_OPCIONES_MAX);
      for (int v = 0; v < dm.n_valores; v++) {
        const char *nombre = lj.op[v].nombre;
        valores++;
        COMPROBAR(s_ancho(nombre, 14) <= SELECTOR_ESTADO_NOMBRE_ANCHO);
        COMPROBAR(std::strlen(nombre) < static_cast<size_t>(SELECTOR_TEXTO_TAM));
        COMPROBAR(lj.op[v].icono >= 0);
        COMPROBAR(fuente_radio_tinta(montserrat_texto_14, nombre, s_ancho(nombre, 14),
                                     alto14 / 2.0 - SELECTOR_ESTADO_NOMBRE_DY) <= radio);
      }
    }
  }
  COMPROBAR(juegos_publicados().empty() || valores >= 2);
  for (const Idioma i : {Idioma::Es, Idioma::En}) {
    const char *nada = texto(Texto::Nada, i);
    x = pagina_selector(l, PropositoSelector::Estado, c, i, s_ancho, "X");
    COMPROBAR(igual(x.op[2].texto, nada));
    COMPROBAR(s_ancho(nada, x.op[2].talla) <= nombre_hueco(SitioNombre::Selector, x.op[2].talla, 4));
  }
}

int main() {
  prueba_estado();
  prueba_marcador();
  prueba_opciones();
  prueba_geometria();
  prueba_pagina();
  prueba_colores();
  return comprobar_resumen("prueba_selector");
}
