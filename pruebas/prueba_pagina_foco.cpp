// prueba_pagina_foco.cpp — Pruebas de ui/pagina_foco (FOCO, la franja, paso 69.6) en el PC: qué
// se pinta con 2, 3 y 4 jugadores, que los números de -99 a 999 caben en sus fuentes (en la
// franja y en las tarjetas, normales y elegidas), los nombres, la flecha, lo atenuado, las
// cápsulas y los colores. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "app/partida.h"
#include "ui/capsulas_cambio.h"
#include "ui/mesa.h"
#include "ui/navegacion.h"
#include "ui/nombre_jugador.h"
#include "ui/pagina_foco.h"
#include "ui/tema.h"

#include "medida_fuente.h"
#include "juego_magic.h"
#include "comprobar.h"

static ConfigPartida config_foco(int n) {
  ConfigPartida c = magic_commander();
  c.jugadores = n;
  c.disposicion = Disposicion::Foco;
  return c;
}

static Navegacion nav_en(const ConfigPartida &c, int jugador, int fila) {
  Navegacion n(juego_magic(), c);
  n.elegir_jugador(jugador);
  for (int i = 0; i < fila; i++) n.mover(Direccion::Abajo);
  return n;
}

static int s_ancho(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : talla == 20 ? montserrat_texto_20
                      : talla == 32 ? montserrat_texto_32
                      : talla == 40 ? montserrat_texto_40 : montserrat_texto_24, t);
}

// La caja de tinta (la de los glifos: la cota segura) de texto en f, en una etiqueta de su
// ancho centrada en (cx, cy), como la pinta LVGL.
struct Caja {
  double x0, x1, y0, y1;
};
static Caja caja(const lv_font_t &f, const char *texto, double cx, double cy) {
  const TintaFuente t = fuente_caja(f, texto);
  COMPROBAR(t.hay);
  const double pluma = cx - (fuente_ancho(f, texto) + 1) / 2;
  const double arriba = cy - fuente_alto(f) / 2.0;
  return {pluma + t.izquierda, pluma + t.derecha, arriba + t.arriba, arriba + t.abajo};
}
static double radio(const Caja &k) {
  double r = 0;
  for (double x : {k.x0, k.x1}) {
    for (double y : {k.y0, k.y1}) r = std::fmax(r, std::hypot(x, y));
  }
  return r;
}

// Con 2, 3 y 4, J1 arriba: las tarjetas de los demás en el orden del turno, sin víctima.
static void prueba_geometria() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = config_foco(n);
    const Partida p(juego_magic(), c);
    for (int arriba = 0; arriba < n; arriba++) {
      const PaginaFoco x = pagina_foco(p, nav_en(c, arriba, 0), arriba, Idioma::Es);
      COMPROBAR(x.jugadores == n && x.arriba == arriba && x.tarjetas == n - 1);
      COMPROBAR(!x.atenuada && !x.flecha.visible && x.color == c.colores[arriba]);
      COMPROBAR(igual(x.numero, "40") && igual(x.pie, "VIDAS") && x.llenado == 1000);
      COMPROBAR(x.aro.inicio == MESA_FOCO_ARO_INICIO && x.aro.fin == MESA_FOCO_ARO_FIN);
      COMPROBAR(x.boton.visible);
      for (int k = 1; k < n; k++) {
        const TarjetaFoco &t = x.tarjeta[k - 1];
        COMPROBAR(t.jugador == (arriba + k) % n && !t.elegida);
        const TarjetaMesa m = mesa_tarjeta(n, k);
        COMPROBAR(t.caja.cx == m.cx && t.caja.ancho == MESA_TARJETA_ANCHO);
        char jn[FORMATO_JN_TAM];
        formato_jn(t.jugador, Idioma::Es, jn);
        COMPROBAR(igual(t.nombre, jn) && igual(t.numero, "40"));
      }
    }
    // J1 arriba y J3 (o J2 con 2) de víctima: su tarjeta crece, la flecha va a ella, en el
    // color de J1, y la franja se atenúa.
    const int v = n == 2 ? 1 : 2;
    const PaginaFoco x = pagina_foco(p, nav_en(c, v, 0), 0, Idioma::Es);
    COMPROBAR(x.arriba == 0 && x.atenuada && igual(x.numero, "40"));
    const TarjetaFoco &t = x.tarjeta[v - 1];
    COMPROBAR(t.jugador == v && t.elegida && t.caja.ancho == MESA_TARJETA_ELEGIDA_ANCHO);
    COMPROBAR(x.flecha.visible && x.flecha.x == t.caja.cx && x.flecha.color == c.colores[0]);
    for (int k = 0; k < x.tarjetas; k++) COMPROBAR(x.tarjeta[k].elegida == (k == v - 1));
    // Otra víctima es otra página.
    COMPROBAR(!(x == pagina_foco(p, nav_en(c, 0, 0), 0, Idioma::Es)));
  }
}

// Los números de -99 a 999: el de arriba en la 96 (en MESA_FOCO_NUMERO_DY) dentro del cristal (r
// <= 160, por dentro del aro, 168) y de la franja, a 8 px o más del nombre y del pie (la banda de
// la 24, con la cola de la 'Q'); el de las tarjetas en la 24 (normal) y en la 32 (elegida), a 4 px
// o más de los bordes de la caja (en la elegida, de dentro del borde blanco) y del nombre, a r <=
// MESA_TARJETA_RADIO_MAX.
static void prueba_numeros() {
  const lv_font_t &f96 = montserrat_foco_96, &f24 = montserrat_texto_24, &f14 = montserrat_texto_14;
  COMPROBAR(fuente_alto(f96) == PAGINA_FOCO_NUMERO_ALTO);
  // La banda de las mayúsculas de la 24 (y la 'Q') arriba y abajo.
  const Caja nombre = caja(f24, "JUGADOR Q", 0, MESA_FOCO_NOMBRE_DY);
  const Caja pie = caja(f24, "QOMANDANTE", 0, MESA_FOCO_PIE_DY);
  double peor_r = 0, peor_nombre = 1e9, peor_pie = 1e9, peor_tarjeta = 1e9, peor_elegida = 1e9;
  for (int v = JUEGO_VALOR_MIN; v <= JUEGO_VALOR_MAX; v++) {
    char t[FORMATO_CONTADOR_TAM];
    formato_contador_texto(v, t);
    const Caja k = caja(f96, t, 0, MESA_FOCO_NUMERO_DY);
    peor_r = std::fmax(peor_r, radio(k));
    peor_nombre = std::fmin(peor_nombre, k.y0 - nombre.y1);
    peor_pie = std::fmin(peor_pie, pie.y0 - k.y1);
    COMPROBAR(k.y1 <= MESA_FRANJA_ABAJO);
    // En las tarjetas (relativo a su centro).
    for (bool elegida : {false, true}) {
      const double ancho = elegida ? MESA_TARJETA_ELEGIDA_ANCHO : MESA_TARJETA_ANCHO;
      const double alto = elegida ? MESA_TARJETA_ELEGIDA_ALTO : MESA_TARJETA_ALTO;
      const double borde = elegida ? MESA_TARJETA_BORDE : 0;
      const lv_font_t &fn = elegida ? montserrat_texto_32 : f24;
      const Caja m = caja(fn, t, 0, elegida ? PAGINA_FOCO_ELEGIDA_NUMERO_DY : PAGINA_FOCO_TARJETA_NUMERO_DY);
      const Caja jn = caja(f14, "J4", 0, elegida ? PAGINA_FOCO_ELEGIDA_NOMBRE_DY : PAGINA_FOCO_TARJETA_NOMBRE_DY);
      const double dentro = std::fmin(std::fmin(m.x0 + ancho / 2 - borde, ancho / 2 - borde - m.x1),
                                      std::fmin(alto / 2 - borde - m.y1, jn.y0 + alto / 2 - borde));
      const double al_nombre = m.y0 - jn.y1;
      double &peor = elegida ? peor_elegida : peor_tarjeta;
      peor = std::fmin(peor, std::fmin(dentro, al_nombre));
    }
  }
  COMPROBAR(peor_r <= 160 && peor_nombre >= 8 && peor_pie >= 8);
  COMPROBAR(peor_tarjeta >= 3 && peor_elegida >= 3);
  // La franja: el nombre de arriba, por debajo del borde del cristal (la banda, a r <= 165 con lo
  // que mide SitioNombre::Foco) y el pie por encima de su borde de abajo.
  COMPROBAR(pie.y1 <= MESA_FRANJA_ABAJO - 8);
  std::printf("prueba_pagina_foco: el numero de arriba hasta r %.1f, a %.1f px del nombre y %.1f "
              "del pie; en las tarjetas, %.1f (normal) y %.1f (elegida) de lo que le rodea\n",
              peor_r, peor_nombre, peor_pie, peor_tarjeta, peor_elegida);
}

// Los nombres ("todos o ninguno"): arriba, en la 24 (SitioNombre::Foco), sin "· TURNO"; en las
// tarjetas, en la 14 (SitioNombre::Tarjeta) o "Jn"; sin medir, "JUGADOR n" y "Jn".
static void prueba_nombres() {
  ConfigPartida c = config_foco(4);
  nombre_copiar(c.nombres[0], "ANA");
  nombre_copiar(c.nombres[1], "LUIS");
  c = config_normalizada_comun(c);
  const Partida p(juego_magic(), c);
  PaginaFoco x = pagina_foco(p, nav_en(c, 0, 0), 0, Idioma::Es);
  COMPROBAR(igual(x.nombre, "JUGADOR 1") && igual(x.tarjeta[0].nombre, "J2"));
  x = pagina_foco(p, nav_en(c, 0, 0), 0, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{},
                  s_ancho);
  COMPROBAR(igual(x.nombre, "ANA") && igual(x.tarjeta[0].nombre, "LUIS"));
  COMPROBAR(igual(x.tarjeta[1].nombre, "J3"));   // sin nombre: su "Jn"
  x = pagina_foco(p, nav_en(c, 2, 0), 2, Idioma::En, CapsulasCambio{}, false, IndicadorTurno{},
                  s_ancho);
  COMPROBAR(igual(x.nombre, "PLAYER 3") && igual(x.tarjeta[1].nombre, "ANA"));
  // Uno que no cabe en la tarjeta: todos con "Jn" ahí; arriba, el nombre.
  nombre_copiar(c.nombres[1], "WWWWWOW");
  const Partida q(juego_magic(), c);
  x = pagina_foco(q, nav_en(c, 1, 0), 1, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{},
                  s_ancho);
  COMPROBAR(igual(x.nombre, "WWWWWOW") && igual(x.tarjeta[2].nombre, "J1"));
  COMPROBAR(s_ancho(x.nombre, 24) <= nombre_hueco(SitioNombre::Foco, 24, 4));
}

// Los colores: la franja en el fondo del de arriba (atenuado con víctima, y sus textos y el aro
// a opa_atenuado), las tarjetas en el de cada uno con el nombre en su acento, la elegida con el
// borde blanco, la flecha en el acento del de arriba; letal y meta.
static void prueba_colores() {
  const Tema &t = tema_oscuro();
  ConfigPartida c = config_foco(4);
  Partida p(juego_magic(), c);
  const ColoresJugador j1 = tema_color(t, c.colores[0]), j3 = tema_color(t, c.colores[2]);
  PaginaFoco x = pagina_foco(p, nav_en(c, 0, 0), 0, Idioma::Es);
  ColoresFoco k = colores_foco(x, t);
  COMPROBAR(k.fondo == t.mesa_separador && k.franja == j1.fondo && k.nombre == j1.acento);
  COMPROBAR(k.numero == t.texto && k.textos_opa == 255 && k.aro_opa == 255);
  COMPROBAR(k.aro == j1.acento && k.aro_vacio_opa == t.opa_punto_inactivo);
  COMPROBAR(k.pie == tema_tono(t, TonoContador::Vidas).color);
  COMPROBAR(k.pie_opa == tema_tono(t, TonoContador::Vidas).opa);
  COMPROBAR(k.tarjeta[1].fondo == j3.fondo && k.tarjeta[1].nombre == j3.acento);
  COMPROBAR(k.tarjeta[1].numero == t.texto);
  // Con víctima (J3): atenuada.
  x = pagina_foco(p, nav_en(c, 2, 0), 0, Idioma::Es);
  k = colores_foco(x, t);
  COMPROBAR(k.franja == tema_atenuado(t, j1.fondo) && k.textos_opa == t.opa_atenuado);
  COMPROBAR(k.aro_opa == t.opa_atenuado);
  COMPROBAR(k.pie_opa == tema_tono(t, TonoContador::Vidas).opa * t.opa_atenuado / 255);
  COMPROBAR(x.tarjeta[1].elegida && k.tarjeta[1].borde == t.texto && k.flecha == j1.acento);
  // Letal: J2 a 0 (su tarjeta, número y nombre en rojo); J1 a 0 arriba (todo en rojo).
  p.sumar(1, Contador{MAGIC_VIDAS}, -40);
  x = pagina_foco(p, nav_en(c, 0, 0), 0, Idioma::Es);
  k = colores_foco(x, t);
  COMPROBAR(x.tarjeta[0].letal && k.tarjeta[0].numero == t.letal && k.tarjeta[0].nombre == t.letal);
  p.sumar(0, Contador{MAGIC_VIDAS}, -40);
  x = pagina_foco(p, nav_en(c, 0, 0), 0, Idioma::Es);
  k = colores_foco(x, t);
  COMPROBAR(x.perdido && k.numero == t.letal && k.nombre == t.letal && k.aro == t.letal);
  COMPROBAR(x.pie_tono == TonoContador::Letal && k.pie == t.letal);
  // Meta (CARRERA: PUNTOS gana con 10): en oro.
  static JuegoCargado carrera;
  juego_de_fichero("pruebas/juegos/carrera.json", carrera);
  ConfigPartida cc = config_de_serie(carrera.def);
  cc.jugadores = 2;
  cc.disposicion = Disposicion::Foco;
  Partida pc(carrera.def, cc);
  pc.sumar(1, Contador{0}, 10);
  Navegacion nc(carrera.def, cc);
  x = pagina_foco(pc, nc, 0, Idioma::Es);
  COMPROBAR(x.tarjeta[0].meta && colores_foco(x, t).tarjeta[0].numero == t.meta);
  pc.sumar(0, Contador{0}, 10);
  x = pagina_foco(pc, nc, 0, Idioma::Es);
  COMPROBAR(x.tono == TonoContador::Meta && colores_foco(x, t).numero == t.meta);
}

// Las cápsulas: la del de arriba en el sitio del pie (que se oculta); la de la víctima, sobre el
// nombre de su tarjeta (la elegida); dentro del cristal y, la de arriba, de la franja, a 4 px o
// más del número.
static void prueba_capsulas() {
  const ConfigPartida c = config_foco(4);
  const Partida p(juego_magic(), c);
  Navegacion arriba = nav_en(c, 0, 0);
  PaginaFoco x = pagina_foco(p, arriba, 0, Idioma::Es, capsulas_cambio(p, arriba, -3));
  COMPROBAR(x.pie_oculto && igual(x.capsulas[0].texto, FORMATO_MENOS "3") && x.capsulas[0].malo);
  COMPROBAR(x.capsulas[0].x == 0 && x.capsulas[0].y == MESA_FOCO_PIE_DY);
  COMPROBAR(igual(x.capsulas[1].texto, ""));
  COMPROBAR(!pagina_foco(p, arriba, 0, Idioma::Es).pie_oculto);
  // La de la víctima (J4, la tercera tarjeta).
  Navegacion victima = nav_en(c, 3, 0);
  x = pagina_foco(p, victima, 0, Idioma::Es, capsulas_cambio(p, victima, -5));
  const TarjetaFoco &t = x.tarjeta[2];
  COMPROBAR(t.elegida && !x.pie_oculto && igual(x.capsulas[0].texto, FORMATO_MENOS "5"));
  COMPROBAR(x.capsulas[0].x == t.caja.cx);
  COMPROBAR(x.capsulas[0].y == t.caja.cy + PAGINA_FOCO_ELEGIDA_NOMBRE_DY);
  // Las medidas, con las más anchas.
  const double rc = FORMATO_CAPSULA_ALTO / 2.0;
  double peor_r = 0, peor_numero = 1e9;
  for (const char *texto : {"+999", FORMATO_MENOS "999", "+444"}) {
    const double medio = fuente_ancho(montserrat_texto_24, texto) / 2.0 + FORMATO_CAPSULA_PAD;
    // Arriba: entre el número (hasta -15) y el borde de la franja.
    const double y0 = MESA_FOCO_PIE_DY - rc, y1 = MESA_FOCO_PIE_DY + rc;
    peor_numero = std::fmin(peor_numero, y0 - (MESA_FOCO_NUMERO_DY + PAGINA_FOCO_NUMERO_ALTO / 2.0));
    COMPROBAR(y1 <= MESA_FRANJA_ABAJO);
    peor_r = std::fmax(peor_r, std::hypot(medio, y1));
    // Sobre la tarjeta elegida más a un lado (x ±84 con 4).
    for (int k = 1; k < 4; k++) {
      const TarjetaMesa m = mesa_tarjeta(4, k, true);
      const double cy = m.cy + PAGINA_FOCO_ELEGIDA_NOMBRE_DY;
      peor_r = std::fmax(peor_r, std::hypot(std::fabs(m.cx) + medio - rc, cy) + rc);
    }
  }
  COMPROBAR(peor_numero >= 4 && peor_r <= 166);
  std::printf("prueba_pagina_foco: las capsulas hasta r %.1f; la de arriba a %.1f px del numero\n",
              peor_r, peor_numero);
}

// VENENO e IMPUESTO: la franja con el suyo; en COMANDANTE (prueba_comandante), el de arriba es el
// rival de la fila (quien ataca), su número es su principal y cada tarjeta, lo que el de arriba le
// ha hecho; la víctima, la elegida.
static void prueba_contadores() {
  ConfigPartida c = config_foco(4);
  c.ajustes[MAGIC_IMPUESTO] = true;
  Partida p(juego_magic(), c);
  p.sumar(2, Contador{MAGIC_VENENO}, 4);
  PaginaFoco x = pagina_foco(p, nav_en(c, 2, 1), 2, Idioma::Es);
  COMPROBAR(igual(x.numero, "4") && igual(x.pie, "VENENO") && x.pie_tono == TonoContador::Veneno);
  COMPROBAR(colores_foco(x, tema_oscuro()).aro == tema_oscuro().contador_veneno);
  COMPROBAR(igual(x.tarjeta[0].numero, "0") && !x.atenuada);
  // COMANDANTE: J1 víctima de J3.
  Navegacion n(juego_magic(), c);
  n.elegir_contador(MAGIC_COMANDANTE);
  n.elegir_pareja(0, 2);
  COMPROBAR(n.en_por_rival() && n.jugador() == 0 && n.contador().rival == 2);
  p.sumar(0, Contador{MAGIC_COMANDANTE, 2}, 6);
  x = pagina_foco(p, n, 0, Idioma::Es);   // arriba no cuenta: el rival
  COMPROBAR(x.arriba == 2 && x.atenuada && igual(x.numero, "40"));
  COMPROBAR(x.tarjeta[1].jugador == 0 && x.tarjeta[1].elegida && igual(x.tarjeta[1].numero, "6"));
  COMPROBAR(igual(x.tarjeta[0].numero, "0") && x.llenado > 0);
}

// Paso 69.7, COMANDANTE: arriba quien ataca, con sus VIDAS atenuadas (contexto); el pie, solo
// "COMANDANTE" (su nombre; si no cabe en PAGINA_FOCO_PIE_MAX, su etiqueta de la mesa, "CMDR"), y
// el aro, el daño a la víctima, los dos enteros en ámbar (rojo si ese daño es letal); cada tarjeta,
// lo que le ha hecho el de arriba, en ámbar opaco (letal en rojo); la cápsula del daño, una, en la
// tarjeta de la víctima (sin la de sus vidas).
static int s_ancho_enorme(const char *, int) { return 999; }
static Navegacion nav_pareja(const DefinicionJuego &def, const ConfigPartida &c, int victima,
                             int rival) {
  Navegacion n(def, c);
  n.elegir_contador(MAGIC_COMANDANTE);
  n.elegir_pareja(victima, rival);
  return n;
}
static void prueba_comandante() {
  const Tema &t = tema_oscuro();
  const ConfigPartida c = config_foco(4);
  Partida p(juego_magic(), c);
  p.sumar(1, Contador{MAGIC_COMANDANTE, 0}, 6);   // J1 le ha hecho 6 a J2
  p.sumar(2, Contador{MAGIC_COMANDANTE, 0}, 2);   // y 2 a J3
  p.sumar(3, Contador{MAGIC_COMANDANTE, 1}, 9);   // J2 a J4 (no se ve con J1 arriba)
  const Navegacion n = nav_pareja(juego_magic(), c, 1, 0);
  PaginaFoco x = pagina_foco(p, n, 0, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho);
  COMPROBAR(x.pareja && x.atenuada && x.arriba == 0 && igual(x.numero, "40"));
  COMPROBAR(x.tono == TonoContador::Vidas);
  COMPROBAR(igual(x.pie, "COMANDANTE") && x.pie_tono == TonoContador::Comandante);
  COMPROBAR(s_ancho(x.pie, PAGINA_FOCO_TALLA_NOMBRE) <= PAGINA_FOCO_PIE_MAX);
  COMPROBAR(x.llenado == formato_llenado(p, 1, Contador{MAGIC_COMANDANTE, 0}) && x.llenado > 0);
  // Las tarjetas: J2 (la víctima, elegida), J3 y J4, con lo que les ha hecho J1, en ámbar.
  COMPROBAR(x.tarjeta[0].jugador == 1 && x.tarjeta[0].elegida && igual(x.tarjeta[0].numero, "6"));
  COMPROBAR(igual(x.tarjeta[1].numero, "2") && igual(x.tarjeta[2].numero, "0"));
  ColoresFoco k = colores_foco(x, t);
  for (int h = 0; h < x.tarjetas; h++) {
    COMPROBAR(x.tarjeta[h].numero_tono == TonoContador::Comandante && !x.tarjeta[h].letal);
    COMPROBAR(k.tarjeta[h].numero == t.contador_comandante);
  }
  // Arriba, lo suyo atenuado; el pie y el aro, de la víctima, enteros y en ámbar.
  const ColoresJugador j1 = tema_color(t, c.colores[0]);
  COMPROBAR(k.franja == tema_atenuado(t, j1.fondo) && k.textos_opa == t.opa_atenuado);
  COMPROBAR(k.numero == t.texto && k.pie == t.contador_comandante && k.pie_opa == 255);
  COMPROBAR(k.aro == t.contador_comandante && k.aro_opa == 255);
  // En inglés, "COMMANDER"; sin medir, el nombre; si no cabe, la etiqueta de la mesa.
  const Partida pe(juego_magic_en(), c);
  x = pagina_foco(pe, nav_pareja(juego_magic_en(), c, 1, 0), 0, Idioma::En, CapsulasCambio{}, false,
                  IndicadorTurno{}, s_ancho);
  COMPROBAR(igual(x.pie, "COMMANDER"));
  COMPROBAR(igual(pagina_foco(p, n, 0, Idioma::Es).pie, "COMANDANTE"));
  x = pagina_foco(p, n, 0, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_enorme);
  COMPROBAR(igual(x.pie, "CMDR"));
  // El pie más ancho que se admite, en MESA_FOCO_PIE_DY: dentro del cristal y de la franja.
  {
    const double medio = PAGINA_FOCO_PIE_MAX / 2.0;
    const double y0 = MESA_FOCO_PIE_DY - fuente_alto(montserrat_texto_24) / 2.0;
    const double y1 = MESA_FOCO_PIE_DY + fuente_alto(montserrat_texto_24) / 2.0;
    const double r = std::fmax(std::hypot(medio, y0), std::hypot(medio, y1));
    COMPROBAR(r < 145 && y1 <= MESA_FRANJA_ABAJO);
    std::printf("prueba_pagina_foco: el pie de COMANDANTE, hasta %d px (r %.1f)\n",
                PAGINA_FOCO_PIE_MAX, r);
  }
  // Letal (21 de J1 a J2): la tarjeta, el pie y el aro en rojo.
  p.sumar(1, Contador{MAGIC_COMANDANTE, 0}, 15);
  x = pagina_foco(p, n, 0, Idioma::Es);
  k = colores_foco(x, t);
  COMPROBAR(x.tarjeta[0].letal && k.tarjeta[0].numero == t.letal);
  COMPROBAR(x.pie_tono == TonoContador::Letal && k.pie == t.letal && k.aro == t.letal);
  COMPROBAR(k.tarjeta[1].numero == t.contador_comandante);
  // El de arriba ha perdido: su nombre y su número en rojo, pero el aro mide el daño (ámbar).
  Partida q(juego_magic(), c);
  q.sumar(0, Contador{MAGIC_VIDAS}, -40);
  x = pagina_foco(q, n, 0, Idioma::Es);
  k = colores_foco(x, t);
  COMPROBAR(x.perdido && k.nombre == t.letal && k.numero == t.letal);
  COMPROBAR(k.aro == t.contador_comandante && k.pie == t.contador_comandante);
  // La cápsula: una, la del daño, sobre el nombre de la víctima; el pie, a la vista.
  const Partida r(juego_magic(), c);
  x = pagina_foco(r, n, 0, Idioma::Es, capsulas_cambio(r, n, 3, -3));
  COMPROBAR(!x.pie_oculto && igual(x.capsulas[0].texto, "+3") && x.capsulas[0].malo);
  COMPROBAR(x.capsulas[0].x == x.tarjeta[0].caja.cx);
  COMPROBAR(x.capsulas[0].y == x.tarjeta[0].caja.cy + PAGINA_FOCO_ELEGIDA_NOMBRE_DY);
  COMPROBAR(igual(x.capsulas[1].texto, ""));
}

// Paso 70.8: FOCO con marcas: las del de arriba a la derecha de su nombre, dentro del cristal y sin
// pisarlo; la primera de cada tarjeta, a 14 px en su esquina de arriba a la derecha, dentro de la
// tarjeta (con su esquina redonda) y lejos de su nombre y su número.
static void prueba_marcas() {
  const DefinicionJuego &d = juego_magic();
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Foco;
  const Partida p(d, c);
  const Navegacion nav(d, c);
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  for (int m : {0, 1}) marcadores_pasar(d, e, m, 0);   // J1, arriba: MONARCA e INICIATIVA
  marcadores_alternar(d, e, 3, 0);                      // y BENDICION
  marcadores_alternar(d, e, 3, 2);                      // J3: BENDICION
  marcadores_pasar(d, e, 1, 0);
  PaginaFoco x = pagina_foco(p, nav, 0, ES, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho);
  pagina_foco_poner_marcas(x, p, e, s_ancho);
  const int w = s_ancho(x.nombre, 24);
  COMPROBAR(x.marcas.n >= 1 && x.marcas.y == MESA_FOCO_NOMBRE_DY);
  COMPROBAR(x.marcas.x[0] - 10 >= w / 2 + 4);
  for (int k = 0; k < x.marcas.n; k++) {
    COMPROBAR(std::hypot(x.marcas.x[k] + 10, x.marcas.y - 10) <= PAGINA_FOCO_MARCAS_RADIO_MAX + 1);
  }
  std::printf("prueba_pagina_foco: con \"%s\" arriba caben %d marcas a su derecha\n", x.nombre,
              x.marcas.n);
  // Las tarjetas: la de J3, con BENDICION; las demás, sin.
  for (int k = 0; k < x.tarjetas; k++) {
    const TarjetaFoco &t = x.tarjeta[k];
    const FilaMarcas &f = x.marcas_tarjeta[k];
    COMPROBAR(f.n == (t.jugador == 2 ? 1 : 0));
    if (f.n == 0) continue;
    COMPROBAR(f.talla == FILA_MARCAS_PEQUENA);
    // Dentro de la tarjeta: la tinta (r 8,7), por dentro de su esquina redonda.
    const double ex = t.caja.cx + t.caja.ancho / 2.0 - t.caja.radio;
    const double ey = t.caja.cy - t.caja.alto / 2.0 + t.caja.radio;
    COMPROBAR(std::hypot(f.x[0] - ex, f.y - ey) + 8.7 <= t.caja.radio + 1);
    // Sin pisar el nombre (en la 14, centrado en PAGINA_FOCO_TARJETA_NOMBRE_DY).
    const int wn = s_ancho(t.nombre, 14);
    const double nombre_der = t.caja.cx + wn / 2.0;
    const double nombre_arriba = t.caja.cy + PAGINA_FOCO_TARJETA_NOMBRE_DY - 5;
    COMPROBAR(f.x[0] - 7 >= nombre_der + 2 || f.y + 7 <= nombre_arriba - 2);
  }
  // Sin ancho, sin la fila de arriba; las de las tarjetas, igual.
  PaginaFoco z = pagina_foco(p, nav, 0, ES);
  pagina_foco_poner_marcas(z, p, e, nullptr);
  COMPROBAR(z.marcas.n == 0);
}

// Paso 85.5, SOLO: un jugador. Sin tarjetas, el anillo entero de aro, el número, el nombre y el pie
// en MESA_SOLO_*_DY dentro del cristal (r <= 160 el número; el nombre y el pie, a r <= 163), sin
// pisarse (8 px entre ellos), y todo por encima del botón (y 115) salvo el pie, que acaba antes.
static void prueba_solo() {
  static JuegoCargado juego;
  juego_de_fichero("pruebas/juegos/solitario.json", juego);
  const DefinicionJuego &d = juego.def;
  ConfigPartida c = config_de_serie(d);
  COMPROBAR(c.jugadores == 1 && c.disposicion == Disposicion::Solo);
  const Partida p(d, c);
  const Navegacion nav(d, c);
  const PaginaFoco x = pagina_foco(p, nav, 0, Idioma::Es);
  COMPROBAR(x.solo && x.jugadores == 1 && x.arriba == 0 && x.tarjetas == 0 && !x.atenuada);
  COMPROBAR(x.aro.inicio == MESA_ANILLO_INICIO && x.aro.fin == MESA_ANILLO_FIN);
  COMPROBAR(igual(x.numero, "40") && igual(x.pie, "VIDAS") && x.llenado == 1000 && x.boton.visible);
  COMPROBAR(igual(x.nombre, "JUGADOR 1") && x.color == c.colores[0]);
  COMPROBAR(!x.flecha.visible);
  // Distinta de la de FOCO con 2.
  ConfigPartida f = config_foco(2);
  COMPROBAR(!(x == pagina_foco(Partida(juego_magic(), f), nav_en(f, 0, 0), 0, Idioma::Es)));
  // Tocar a quien no hay: ningún "otro" al que apuntar.
  COMPROBAR(mesa_tarjeta_en(1, 0, 0, 100) == -1);

  const lv_font_t &f96 = montserrat_foco_96, &f24 = montserrat_texto_24;
  const Caja nombre = caja(f24, "JUGADOR Q", 0, MESA_SOLO_NOMBRE_DY);
  const Caja pie = caja(f24, "QOMANDANTE", 0, MESA_SOLO_PIE_DY);
  COMPROBAR(radio(nombre) <= 163 && radio(pie) <= 163);
  COMPROBAR(pie.y1 <= PARTIDA_BOTON_DY - PARTIDA_BOTON_RADIO - 4);
  double peor_r = 0, peor_nombre = 1e9, peor_pie = 1e9;
  for (int v = JUEGO_VALOR_MIN; v <= JUEGO_VALOR_MAX; v++) {
    char t[FORMATO_CONTADOR_TAM];
    formato_contador_texto(v, t);
    const Caja k = caja(f96, t, 0, MESA_SOLO_NUMERO_DY);
    peor_r = std::fmax(peor_r, radio(k));
    peor_nombre = std::fmin(peor_nombre, k.y0 - nombre.y1);
    peor_pie = std::fmin(peor_pie, pie.y0 - k.y1);
  }
  COMPROBAR(peor_r <= 160 && peor_nombre >= 8 && peor_pie >= 8);
  // El nombre medido con SitioNombre::Foco cabe en el cristal también a MESA_SOLO_NOMBRE_DY: a esa
  // altura la cuerda, con el hueco de FOCO (222), queda a r <= 163 (la tinta con 'Q' arriba).
  const int hueco = nombre_hueco(SitioNombre::Foco, 24, 2);
  const double dy = std::fmax(std::fabs(nombre.y0), std::fabs(nombre.y1));
  COMPROBAR(std::hypot(hueco / 2.0, dy) <= 163);
  std::printf("prueba_pagina_foco: SOLO, numero hasta r %.1f, a %.1f del nombre y %.1f del pie\n",
              peor_r, peor_nombre, peor_pie);
  // Con 1, el nombre del jugador sale del de la config (todos o ninguno), y la cápsula del cambio
  // va en el sitio del pie de SOLO.
  CapsulasCambio cap;
  cap.n = 1;
  cap.c[0].jugador = 0;
  snprintf(cap.c[0].texto, sizeof cap.c[0].texto, "-3");
  const PaginaFoco y = pagina_foco(p, nav, 0, Idioma::Es, cap);
  COMPROBAR(y.pie_oculto && y.capsulas[0].y == MESA_SOLO_PIE_DY);
}

int main() {
  prueba_solo();
  prueba_marcas();
  prueba_geometria();
  prueba_numeros();
  prueba_nombres();
  prueba_colores();
  prueba_capsulas();
  prueba_contadores();
  prueba_comandante();
  return comprobar_resumen("prueba_pagina_foco");
}
