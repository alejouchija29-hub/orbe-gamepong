// prueba_gestor_pantallas.cpp — Pruebas de ui/gestor_pantallas en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "app/partida.h"
#include "app/version.h"   // ORBE_VERSION
#include "ui/pulsacion.h"
#include "ui/gestor_pantallas.h"
#include "ui/mesa.h"
#include "ui/ruleta.h"

#include "juego_magic.h"

#include "comprobar.h"

// Atajos para crear entradas y que las comprobaciones se lean mejor.
static Entrada rueda(int pasos) {
  Entrada e{TipoEntrada::Rueda};
  e.pasos = pasos;
  return e;
}
static Entrada deslizar(Direccion d) {
  Entrada e{TipoEntrada::Deslizar};
  e.direccion = d;
  return e;
}
static const Entrada TOQUE{TipoEntrada::Toque};
static const Entrada LARGA{TipoEntrada::PulsacionLarga};
static constexpr Vibracion NINGUNA = Vibracion::Ninguna;
static constexpr Vibracion CLIC = Vibracion::Clic;
static constexpr Vibracion DOBLE = Vibracion::Doble;
static constexpr Vibracion LARGA_VIB = Vibracion::Larga;

// true si r no ha hecho nada.
static bool nada(const Reaccion &r) {
  return r.vibracion == NINGUNA && !r.pantalla_cambiada && !r.partida_cambiada &&
         !r.guardar_partida_ya && !r.guardar_config && r.suma == ResultadoSuma::SinCambio &&
         !r.tirada && !r.luz_cambiada && !r.guardar_ajustes && !r.borrar_partida &&
         !r.fin_pendiente && !r.fin_cancelado && !r.cambio_acumulado &&
         !r.cambiar_juego && !r.borrar_juego && !r.sorteo;
}

// Fuente fija para el dado y la moneda: siempre s_fijo. Con los valores de
// prueba_tirada: 100 da 1 en un D20 (100 % 20 = 0) y CARA; 119 da 20 (119 % 20 = 19) y
// CRUZ. Ninguno se descarta por el rechazo de aleatorio_menor_que (el mayor umbral, el
// del D20, es 16).
static uint32_t s_fijo = 100;
static uint32_t fuente_fija() { return s_fijo; }

// true si r es la de haber cambiado de pantalla con un clic, sin más.
static bool cambio_con_clic(const Reaccion &r) {
  return r.vibracion == CLIC && r.pantalla_cambiada && !r.partida_cambiada &&
         !r.guardar_partida_ya && !r.guardar_config && !r.tirada && !r.luz_cambiada &&
         !r.guardar_ajustes && !r.borrar_partida && !r.cambiar_juego && !r.borrar_juego;
}

// true si r es la de una tirada: sin vibración (la da la animación del .ino), sin
// cambiar de pantalla ni guardar nada.
static bool es_tirada(const Reaccion &r) {
  return r.tirada && r.vibracion == NINGUNA && !r.pantalla_cambiada && !r.partida_cambiada &&
         !r.guardar_partida_ya && !r.guardar_config && !r.luz_cambiada && !r.guardar_ajustes &&
         !r.borrar_partida;
}

// La página de al lado de la elegida en el carrusel de g: la anterior (paso -1) o la
// siguiente (+1), con el rótulo vacío si no la hay (lo que pintaba vista_menu encima y
// debajo de la elegida): en un carrusel con tope, en el extremo. Desliza el dedo en una
// copia de g, así que g no cambia. Solo en los menús: el principal, HERRAMIENTAS, la pausa
// y el fin de la partida (en la partida, deslizar mueve por la rejilla).
static PaginaMenu s_vecina(GestorPantallas g, int paso) {
  const int antes = g.pagina().seleccion;
  g.atender(deslizar(paso < 0 ? Direccion::Arriba : Direccion::Abajo));
  PaginaMenu p = g.pagina();
  if (p.seleccion == antes) p.rotulo[0] = '\0';   // en un tope: no hay vecina
  return p;
}
static PaginaMenu anterior(const GestorPantallas &g) { return s_vecina(g, -1); }
static PaginaMenu siguiente(const GestorPantallas &g) { return s_vecina(g, 1); }

static bool en_inicio(const GestorPantallas &g) {
  return g.navegacion().jugador() == 0 && g.navegacion().fila() == 0;
}

// En el menú, con NUEVA PARTIDA elegida y sin partida a medias: toca NUEVA PARTIDA, que
// la empieza ya. Devuelve su reacción.
static Entrada toque_en(int x, int y);
static bool es_pareja(const GestorPantallas &g, int victima, int rival);

// Paso 68: tocar a la víctima ya elegida en un contador atribuible pone NADIE (Clic, sin
// moverse); otra vez, vuelve a lo deducido. true si pasa eso con un toque en (x, y).
static bool toca_nadie(GestorPantallas &g, int x, int y) {
  const int j = g.navegacion().jugador(), fila = g.navegacion().fila();
  const Reaccion a = g.atender(toque_en(x, y));
  const bool nadie = a.vibracion == Vibracion::Clic && !a.partida_cambiada &&
                     g.navegacion().modo_atacante() == ModoAtacante::Nadie;
  const Reaccion b = g.atender(toque_en(x, y));
  return nadie && b.vibracion == Vibracion::Clic &&
         g.navegacion().modo_atacante() == ModoAtacante::Deducido &&
         g.navegacion().jugador() == j && g.navegacion().fila() == fila;
}

// Tocar en (x, y) abre el menú radial (paso 57: el botón de la partida) y mantener lo cierra,
// sin cambiar nada de la partida ni de la navegación.
static bool abre_y_cierra_radial(GestorPantallas &g, int x = 0, int y = 0) {
  const int j = g.navegacion().jugador(), f = g.navegacion().fila();
  const Reaccion r = g.atender(toque_en(x, y));
  bool ok = r.vibracion == Vibracion::Clic && r.pantalla_cambiada && !r.partida_cambiada &&
            g.pantalla() == Pantalla::Radial;
  const Reaccion c = g.atender(Entrada{TipoEntrada::PulsacionLarga});
  ok = ok && c.vibracion == Vibracion::Clic && g.pantalla() == Pantalla::Partida &&
       !c.partida_cambiada && !c.guardar_partida_ya;
  return ok && g.navegacion().jugador() == j && g.navegacion().fila() == f;
}

// Va al contador indice con el menú radial (paso 57.13: fuera de UNO, deslizar ya no cambia de
// fila): abre el menú con su botón, marca la entrada del contador y toca el centro.
static void radial_a(GestorPantallas &g, int indice) {
  const ConfigPartida &c = g.partida().config();
  g.atender(toque_en(0, partida_boton_abajo(c) ? PARTIDA_BOTON_DY : 0));
  const ListaRadial &l = g.radial();
  for (int k = 0; k < l.contadores; k++) {
    if (l.op[k].contador != indice) continue;
    const PuntoRadial p = radial_posicion(l, k);
    g.atender(toque_en(p.x, p.y));
  }
  g.atender(toque_en(0, 0));
}

static Entrada arrastre_en(FaseArrastre f, int x, int y, int x0 = 0, int y0 = 0) {
  Entrada e{TipoEntrada::Arrastre};
  e.fase = f;
  e.x = x;
  e.y = y;
  e.x0 = x0;
  e.y0 = y0;
  return e;
}

// Lo que ha pasado en un arrastre de (x0, y0) a (x1, y1) en pasos lecturas: cuántos Clic, si
// algo más ha vibrado o cambiado (antes de soltar) y la reacción de soltar.
struct Arrastrado {
  int clics = 0;
  bool otra = false;
  Reaccion suelta;
};
static Arrastrado arrastrar(GestorPantallas &g, int x0, int y0, int x1, int y1, int pasos = 8) {
  Arrastrado a;
  for (int k = 1; k <= pasos; k++) {
    const int x = x0 + (x1 - x0) * k / pasos, y = y0 + (y1 - y0) * k / pasos;
    const Reaccion r = g.atender(k == 1 ? arrastre_en(FaseArrastre::Empieza, x, y, x0, y0)
                                        : arrastre_en(FaseArrastre::Mueve, x, y));
    if (r.vibracion == CLIC) a.clics++;
    if ((r.vibracion != CLIC && r.vibracion != NINGUNA) || r.pantalla_cambiada ||
        r.partida_cambiada || r.guardar_partida_ya) {
      a.otra = true;
    }
  }
  a.suelta = g.atender(arrastre_en(FaseArrastre::Suelta, x1, y1));
  return a;
}

// Un punto del sector del jugador j de la partida de g, a r px del centro en su ángulo medio.
static PuntoArrastre sitio(const GestorPantallas &g, int j, int r = 110) {
  const ConfigPartida &c = g.partida().config();
  const double a = mesa_angulo(c.disposicion, c.jugadores, j) * 3.14159265358979 / 180.0;
  return {static_cast<int>(lround(r * cos(a))), static_cast<int>(lround(r * sin(a)))};
}

// Va a la celda (jugador, contador) y, en uno por rival, a la pareja con rival (-1: la de serie),
// como lo haría la mano (paso 73.2: UNO ya no está, y con él deslizar por la rejilla): toca el
// sector del jugador, elige el contador con el menú radial y, si hace falta otro rival,
// arrastra de él a la víctima. Pensada para la disposición de serie (FRENTE).
static void ir_a(GestorPantallas &g, int jugador, int contador, int rival = -1) {
  if (g.navegacion().jugador() != jugador) {
    const PuntoArrastre p = sitio(g, jugador);
    g.atender(toque_en(p.x, p.y));
  }
  radial_a(g, contador);
  if (rival >= 0 && g.navegacion().en_por_rival() && g.navegacion().contador().rival != rival) {
    const PuntoArrastre a = sitio(g, rival), b = sitio(g, jugador);
    arrastrar(g, a.x, a.y, b.x, b.y);
  }
}

// Paso 82.2: tocar NUEVA PARTIDA abre sus páginas; paso 84.4: cada toque pasa a la siguiente y,
// en la última, empieza (sin páginas, empieza el primero). La reacción, la del que empieza.
static Reaccion empezar(GestorPantallas &g) {
  Reaccion r = g.atender(TOQUE);   // NUEVA PARTIDA: sus páginas
  for (int i = 0; i < 3 && g.pantalla() == Pantalla::NuevaPartida; i++) r = g.atender(TOQUE);
  return r;
}

static void prueba_nombres() {
  COMPROBAR(igual(pantalla_nombre(Pantalla::MenuPrincipal), "MENU PRINCIPAL"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Partida), "PARTIDA"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Herramientas), "HERRAMIENTAS"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Formato), "FORMATO"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Jugadores), "JUGADORES"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Jugador), "JUGADOR"));   // paso 64
  COMPROBAR(igual(pantalla_nombre(Pantalla::Dispositivo), "DISPOSITIVO"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Pausa), "PAUSA"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::FinPartida), "FIN DE PARTIDA"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Dado), "DADO"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Moneda), "MONEDA"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Sorteo), "QUIEN EMPIEZA"));
}

static void prueba_arranque() {
  GestorPantallas g(juego_magic(), magic_commander());
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  const PaginaMenu t = g.pagina();
  // El menú principal, en NUEVA PARTIDA: su modo (paso 82.2). magic_commander() lleva IMPUESTO en
  // NO, así que no es ninguno: PERSONALIZADO. El Commander del juego sí lo dice.
  COMPROBAR(igual(t.texto2, "PERSONALIZADO"));
  COMPROBAR(igual(GestorPantallas(juego_magic(), config_commander(juego_magic())).pagina().texto2,
                  "COMMANDER"));
  COMPROBAR(igual(anterior(g).rotulo, ""));   // con tope (paso 53.4)
  COMPROBAR(igual(t.rotulo, "NUEVA PARTIDA"));
  COMPROBAR(igual(siguiente(g).rotulo, "HERRAMIENTAS"));
  COMPROBAR(t.opciones == 4);
  COMPROBAR(t.seleccion == 0);
  COMPROBAR(!g.partida_en_curso());   // sin CONTINUAR
  // La partida ya existe, con la config pedida y en J1 VIDAS.
  COMPROBAR(g.partida().jugadores() == 4);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(en_inicio(g));

  // El constructor por defecto es Commander.
  GestorPantallas d(juego_magic(), magic_commander());
  COMPROBAR(d.partida().config().ajustes[MAGIC_VIDAS] == 40);
  // Y otra config se respeta (Estándar: 2 jugadores, 20 vidas).
  GestorPantallas e(juego_magic(), magic_estandar());
  COMPROBAR(e.partida().jugadores() == 2);
  COMPROBAR(e.partida().jugador(1).valor(MAGIC_VIDAS) == 20);
}

static void prueba_menu_mover() {
  GestorPantallas g(juego_magic(), magic_commander());
  // Con la rueda.
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada);
  COMPROBAR(!r.guardar_partida_ya);   // moverse por un menú no guarda nada
  COMPROBAR(igual(g.pagina().rotulo, "HERRAMIENTAS"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "DISPOSITIVO"));
  COMPROBAR(igual(siguiente(g).rotulo, ""));   // la última
  // En la última, seguir es un tope (paso 53.4): Doble y quieto, sin guardar nada.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada);
  COMPROBAR(g.pagina().seleccion == 3);
  COMPROBAR(!r.guardar_partida_ya);
  // Un salto que se pasa se queda en la punta, con Doble: de DISPOSITIVO (3), -7 = 0.
  r = g.atender(rueda(-7));
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 0);
  // Y de la primera hacia atrás, otro tope.
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 0);
  // Pasos 0: nada.
  COMPROBAR(nada(g.atender(rueda(0))));

  // Con el dedo: Abajo = siguiente, Arriba = anterior.
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.guardar_partida_ya);
  COMPROBAR(g.pagina().seleccion == 1);
  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.pagina().seleccion == 0);
  r = g.atender(deslizar(Direccion::Arriba));   // tope
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 0);
  // En horizontal no pasa nada.
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));
  COMPROBAR(g.pagina().seleccion == 0);
  // La pulsación larga no hace nada en NUEVA PARTIDA, donde está (prueba_menu_larga).
  COMPROBAR(nada(g.atender(LARGA)));
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
}

// Un toque lleva dónde ha sido, respecto al centro (entrada.h); sin decirlo, el centro.
// Todavía nadie lo usa: un toque en un borde hace lo mismo que uno en el centro.
static Entrada toque_en(int x, int y) {
  Entrada e{TipoEntrada::Toque};
  e.x = x;
  e.y = y;
  return e;
}

static void prueba_toque_con_posicion() {
  COMPROBAR(TOQUE.x == 0 && TOQUE.y == 0);
  GestorPantallas g(juego_magic(), magic_commander());
  g.atender(toque_en(-150, 90));   // paso 82.2: las páginas de NUEVA PARTIDA
  g.atender(toque_en(-150, 90));   // paso 84.4: MODO, a JUGADORES
  const Reaccion r = g.atender(toque_en(-150, 90));
  COMPROBAR(r.vibracion == DOBLE && r.pantalla_cambiada && r.partida_cambiada);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
}

static void prueba_entrar_nueva_partida() {
  GestorPantallas g(juego_magic(), magic_commander());
  COMPROBAR(!g.partida_en_curso());
  // Paso 82.2: tocar NUEVA PARTIDA abre sus páginas, en MODO; no empieza nada ni guarda.
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::NuevaPartida);
  COMPROBAR(!g.partida_en_curso() && !r.guardar_nombres);
  // Paso 84.4: otro toque pasa a JUGADORES, sin empezar ni guardar.
  r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.pagina_cambiada && !r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada && !r.guardar_config && !g.partida_en_curso());
  COMPROBAR(g.fila_nueva_partida().tipo == TipoFilaFormato::Jugadores);
  // Y otro la empieza, con la config de FORMATO (la de siempre: no hay nada que guardar de la
  // config).
  r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE);   // empezar de cero se nota sin mirar
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(r.partida_cambiada);
  COMPROBAR(r.guardar_partida_ya);   // empieza de cero: se guarda ya
  COMPROBAR(!r.guardar_config && !r.guardar_ajustes && !r.luz_cambiada);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(en_inicio(g));
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(g.partida_en_curso());

  // Con otra config de FORMATO (Estándar), la partida sale con ella: 2 jugadores con 20.
  GestorPantallas e(juego_magic(), magic_estandar());
  r = empezar(e);
  COMPROBAR(r.vibracion == DOBLE && r.guardar_partida_ya && r.partida_cambiada);
  COMPROBAR(e.pantalla() == Pantalla::Partida);
  COMPROBAR(e.partida().config() == magic_estandar());
  COMPROBAR(e.partida().jugadores() == 2);
  COMPROBAR(e.partida().jugador(1).valor(MAGIC_VIDAS) == 20);
  // Y al volver al menú (pausa, SALIR AL MENÚ) ya hay CONTINUAR.
  e.atender(LARGA);
  e.atender(rueda(3));   // SALIR AL MENÚ
  e.atender(TOQUE);
  COMPROBAR(e.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(e.pagina().rotulo, "CONTINUAR"));
  COMPROBAR(e.pagina().opciones == 5);
}

// Magic sin modos (paso 82.2): NUEVA PARTIDA lleva solo JUGADORES. El gestor guarda la definición
// por referencia: vive todo el programa.
static const DefinicionJuego &magic_sin_modos() {
  static const DefinicionJuego d = [] {
    DefinicionJuego x = juego_magic();
    x.n_presets = 0;
    return x;
  }();
  return d;
}

// Magic sin modos y siempre de 2 (como Pokémon): NUEVA PARTIDA no tiene páginas (paso 84.4).
static const DefinicionJuego &magic_duelo_fijo() {
  static const DefinicionJuego d = [] {
    DefinicionJuego x = juego_magic();
    x.n_presets = 0;
    x.jugadores.minimo = 2;
    x.jugadores.maximo = 2;
    return x;
  }();
  return d;
}

// Paso 82.2: las páginas de NUEVA PARTIDA. MODO y JUGADORES editan la config de FORMATO: girar
// cambia el valor (con tope) y mantener guarda y vuelve al menú, en NUEVA PARTIDA. Paso 84.4:
// tocar pasa a la siguiente (TOCA: SIGUIENTE) y, en la última, empieza guardando lo cambiado
// (TOCA: EMPEZAR); deslizar no hace nada; cada página, solo si hay algo que elegir. FORMATO › MODO
// ve lo mismo. En el menú, el juego y, debajo, el modo (paso 84.3).
static void prueba_nueva_partida_paginas() {
  const DefinicionJuego &magic = juego_magic();
  GestorPantallas g(magic, sin_turnos(config_commander(magic)));
  COMPROBAR(igual(g.pagina().texto, "MAGIC") && igual(g.pagina().texto2, "COMMANDER"));
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::NuevaPartida);
  COMPROBAR(g.fila_nueva_partida().tipo == TipoFilaFormato::Modo);
  PaginaMenu p = g.pagina();
  // Sin puntos (0.84.1): aquí se avanza tocando, no deslizando.
  COMPROBAR(igual(p.rotulo, "MODO") && igual(p.texto, "COMMANDER") && p.opciones == 1);
  COMPROBAR(p.seccion == SeccionMenu::NuevaPartida && igual(p.aviso, "TOCA: SIGUIENTE") && p.pista);
  COMPROBAR(igual(pantalla_nombre(Pantalla::NuevaPartida), "NUEVA PARTIDA"));
  // La rueda, por los modos, con tope.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && !r.guardar_config);
  COMPROBAR(igual(g.pagina().texto, "ESTANDAR") && g.config_en_edicion().jugadores == 2);
  COMPROBAR(g.config().jugadores == 4);   // aún no
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);
  // Deslizar no hace nada.
  COMPROBAR(nada(g.atender(deslizar(Direccion::Abajo))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Arriba))));
  COMPROBAR(g.fila_nueva_partida().tipo == TipoFilaFormato::Modo);
  // Tocar: JUGADORES, la última, con TOCA: EMPEZAR; sin empezar ni guardar.
  r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.pagina_cambiada && !r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada && !r.guardar_config && !g.partida_en_curso());
  COMPROBAR(g.fila_nueva_partida().tipo == TipoFilaFormato::Jugadores);
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "JUGADORES") && igual(p.texto, "2") && igual(p.aviso, "TOCA: EMPEZAR"));
  COMPROBAR(p.opciones == 1 && p.seleccion == 0);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && igual(g.pagina().texto, "3"));
  // Mantener guarda y vuelve al menú, en NUEVA PARTIDA, sin empezar nada.
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.guardar_config);
  COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya && !g.partida_en_curso());
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal && g.config().jugadores == 3);
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA") && igual(g.pagina().texto2, "PERSONALIZADO"));
  // Otra vez, en la primera página; mantener sin cambiar nada no guarda.
  g.atender(TOQUE);
  COMPROBAR(g.fila_nueva_partida().tipo == TipoFilaFormato::Modo);
  COMPROBAR(igual(g.pagina().texto, "PERSONALIZADO"));
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && !r.guardar_config);
  // Desde PERSONALIZADO, hacia atrás el último modo (ESTÁNDAR); dos toques empiezan con él y lo
  // guardan.
  g.atender(TOQUE);
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC && igual(g.pagina().texto, "ESTANDAR"));
  g.atender(TOQUE);
  COMPROBAR(igual(g.pagina().rotulo, "JUGADORES") && igual(g.pagina().texto, "2"));
  r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE && r.pantalla_cambiada && r.partida_cambiada);
  COMPROBAR(r.guardar_partida_ya && r.guardar_config);
  COMPROBAR(g.pantalla() == Pantalla::Partida && g.partida_en_curso());
  COMPROBAR(g.partida().jugadores() == 2 && g.partida().jugador(1).valor(MAGIC_VIDAS) == 20);
  COMPROBAR(config_modo(magic, g.config()) == 1);
  // FORMATO › MODO dice lo mismo.
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);      // SALIR AL MENÚ, en CONTINUAR
  COMPROBAR(igual(g.pagina().rotulo, "CONTINUAR"));
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA") && igual(g.pagina().texto2, "ESTANDAR"));
  g.atender(rueda(2));
  g.atender(TOQUE);      // FORMATO, en JUEGO
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Modo && igual(g.pagina().texto, "ESTANDAR"));
  g.atender(LARGA);
  // Con una partida a medias, empezar otra la sustituye (sin preguntar), como antes.
  g.atender(rueda(-2));
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  r = empezar(g);
  COMPROBAR(r.partida_cambiada && !r.guardar_config && g.pantalla() == Pantalla::Partida);

  // Un juego sin modos: el nombre sin segunda línea y solo JUGADORES, con TOCA: EMPEZAR.
  GestorPantallas h(magic_sin_modos(), magic_estandar());
  COMPROBAR(igual(h.pagina().texto, "MAGIC") && h.pagina().texto2[0] == '\0');
  h.atender(TOQUE);
  COMPROBAR(h.pantalla() == Pantalla::NuevaPartida && igual(h.pagina().aviso, "TOCA: EMPEZAR"));
  COMPROBAR(h.fila_nueva_partida().tipo == TipoFilaFormato::Jugadores);
  COMPROBAR(igual(h.pagina().rotulo, "JUGADORES") && igual(h.pagina().texto, "2"));
  COMPROBAR(igual(h.pagina().aviso, "TOCA: EMPEZAR"));
  COMPROBAR(nada(h.atender(deslizar(Direccion::Abajo))));
  COMPROBAR(h.atender(rueda(-1)).vibracion == DOBLE);   // 2 es el mínimo de Magic
  h.atender(rueda(2));
  r = h.atender(TOQUE);
  COMPROBAR(r.guardar_config && h.pantalla() == Pantalla::Partida && h.partida().jugadores() == 4);
  COMPROBAR(h.config().jugadores == 4);

  // Sin modos ni número de jugadores que elegir: tocar NUEVA PARTIDA empieza (como antes de la
  // 0.82), Doble.
  GestorPantallas k(magic_duelo_fijo(), sin_turnos(magic_estandar()));
  COMPROBAR(igual(k.pagina().texto, "MAGIC") && k.pagina().texto2[0] == '\0');
  r = k.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE && r.pantalla_cambiada && r.partida_cambiada && r.guardar_partida_ya);
  COMPROBAR(k.pantalla() == Pantalla::Partida && k.partida().jugadores() == 2);
}

// Del menú principal (desde NUEVA PARTIDA) a HERRAMIENTAS, con la fuente fija.
static GestorPantallas en_herramientas() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  g.atender(rueda(1));
  g.atender(TOQUE);
  return g;
}

static void prueba_herramientas_entrar_y_mover() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  g.atender(rueda(1));
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  PaginaMenu t = g.pagina();
  COMPROBAR(t.seccion == SeccionMenu::Herramientas && igual(t.texto, "D20"));
  COMPROBAR(igual(anterior(g).rotulo, ""));   // con tope (paso 53.4)
  COMPROBAR(igual(t.rotulo, "DADO"));   // la primera vez, DADO
  COMPROBAR(igual(siguiente(g).rotulo, "MONEDA"));
  COMPROBAR(t.opciones == 4);   // DADO, MONEDA, QUIÉN EMPIEZA (paso 56) y SCROLLS
  COMPROBAR(t.seleccion == 0);

  // Rueda y deslizar arriba/abajo mueven con Clic y, en las puntas, Doble (paso 53.4);
  // horizontal, nada.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && !r.tirada);
  COMPROBAR(igual(g.pagina().rotulo, "MONEDA"));
  COMPROBAR(igual(anterior(g).rotulo, "DADO"));
  COMPROBAR(igual(siguiente(g).rotulo, "QUIÉN EMPIEZA"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && igual(g.pagina().rotulo, "QUIÉN EMPIEZA"));
  COMPROBAR(igual(siguiente(g).rotulo, "SCROLLS"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && igual(g.pagina().rotulo, "SCROLLS"));   // Scrolls, fases 4 y 5
  COMPROBAR(g.pagina().icono == IconoMenu::Scroll);
  COMPROBAR(igual(siguiente(g).rotulo, ""));
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);   // de SCROLLS, tope
  COMPROBAR(igual(g.pagina().rotulo, "SCROLLS"));
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE);
  COMPROBAR(igual(g.pagina().rotulo, "SCROLLS"));
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "QUIÉN EMPIEZA"));
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "MONEDA"));
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "DADO"));
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == DOBLE);   // tope
  COMPROBAR(igual(g.pagina().rotulo, "DADO"));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));
  COMPROBAR(nada(g.atender(rueda(0))));
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);

  // La larga vuelve al menú, con HERRAMIENTAS elegida.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "HERRAMIENTAS"));
  COMPROBAR(igual(g.pagina().texto, "DADOS Y SORTEOS"));   // la del menú principal

  // Y la selección de HERRAMIENTAS se conserva entre visitas.
  g.atender(TOQUE);
  g.atender(rueda(1));   // MONEDA
  g.atender(LARGA);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  COMPROBAR(igual(g.pagina().rotulo, "MONEDA"));
}

static void prueba_dado_entrar_y_volver() {
  GestorPantallas g = en_herramientas();
  Reaccion r = g.atender(TOQUE);   // DADO
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Dado);
  COMPROBAR(g.dado() == TipoDado::D20);   // DADO_POR_DEFECTO
  COMPROBAR(g.dado_resultado() == 0);
  COMPROBAR(g.ultimas().cuantas() == 0 && g.dados() == 1);
  // Lo que pinta VistaTirada: sin tirada, las caras (en gris) y el aviso en el pie.
  const TextosTirada t = g.textos_tirada();
  COMPROBAR(igual(t.titulo, "D20"));
  COMPROBAR(igual(t.resultado, "20"));
  COMPROBAR(!t.hay_resultado);
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  COMPROBAR(t.opciones == DADO_TIPOS);
  COMPROBAR(t.seleccion == DADO_TIPOS - 1);
  COMPROBAR(!t.es_moneda);

  // Larga: a Herramientas, en DADO.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  COMPROBAR(igual(g.pagina().rotulo, "DADO"));
}

static void prueba_dado_tirar() {
  GestorPantallas g = en_herramientas();
  g.atender(TOQUE);   // DADO, D20
  s_fijo = 100;
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(es_tirada(r));
  COMPROBAR(g.pantalla() == Pantalla::Dado);
  COMPROBAR(g.dado_resultado() == 1);
  COMPROBAR(igual(g.textos_tirada().resultado, "1"));
  COMPROBAR(g.textos_tirada().hay_resultado);
  // Rodando, el pie no enseña la tirada en curso: sigue el aviso.
  COMPROBAR(g.textos_tirada().n_ultimas == 0);
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));
  g.tirada_vista();   // acaba la animación (lo llama el .ino)
  // Vista, ya está en el pie (la primera) y el aviso se va.
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "1"));
  COMPROBAR(igual(g.textos_tirada().pie, ""));

  s_fijo = 119;
  r = g.atender(TOQUE);
  COMPROBAR(es_tirada(r));
  COMPROBAR(g.dado_resultado() == 20);
  COMPROBAR(igual(g.textos_tirada().resultado, "20"));
  // La que rueda no sale: solo la anterior.
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "1"));
  g.tirada_vista();
  COMPROBAR(g.textos_tirada().n_ultimas == 2);
  COMPROBAR(igual(g.textos_tirada().ultimas[0], "1") && igual(g.textos_tirada().ultimas[1], "20"));

  // Aunque salga lo mismo es una tirada nueva (se anima) y el pie sigue con lo que se vio.
  r = g.atender(TOQUE);
  COMPROBAR(es_tirada(r));
  COMPROBAR(g.dado_resultado() == 20);
  COMPROBAR(g.textos_tirada().n_ultimas == 2 && igual(g.textos_tirada().ultimas[1], "20"));
  g.tirada_vista();
  COMPROBAR(g.textos_tirada().n_ultimas == 3);

  // Tocar otra vez antes de que se vea la que rueda: la nueva la sustituye, sin dejar
  // en el pie algo que nadie ha visto.
  s_fijo = 100;
  g.atender(TOQUE);   // un 1, rodando
  s_fijo = 119;
  g.atender(TOQUE);   // un 20, que sustituye al 1 sin verlo
  COMPROBAR(g.textos_tirada().n_ultimas == 3);
  g.tirada_vista();
  COMPROBAR(g.textos_tirada().n_ultimas == 4);
  COMPROBAR(igual(g.textos_tirada().ultimas[3], "20"));

  // Salir y volver (paso 36): el dado sigue (en la RAM), pero sin tiradas; el pie
  // vuelve al aviso.
  g.atender(LARGA);   // a Herramientas
  g.atender(LARGA);   // al menú
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  g.atender(TOQUE);   // HERRAMIENTAS
  g.atender(TOQUE);   // DADO
  COMPROBAR(g.pantalla() == Pantalla::Dado);
  COMPROBAR(g.dado() == TipoDado::D20);
  COMPROBAR(g.dado_resultado() == 0);
  COMPROBAR(g.ultimas().cuantas() == 0);
  COMPROBAR(!g.textos_tirada().hay_resultado);
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));
  s_fijo = 100;
}

// El pie guarda 5 y la moneda 6 (paso 74.2): al llenarse olvida la más vieja.
static void prueba_ultimas_se_llena() {
  GestorPantallas g = en_herramientas();
  g.atender(TOQUE);   // DADO, D20
  g.atender(rueda(-4));   // D6
  COMPROBAR(g.dado() == TipoDado::D6);
  for (int k = 0; k < 8; k++) {
    s_fijo = static_cast<uint32_t>(k % 6);   // 1, 2, 3, 4, 5, 6, 1, 2
    g.atender(TOQUE);
    g.tirada_vista();
  }
  const TextosTirada t = g.textos_tirada();
  COMPROBAR(t.n_ultimas == ULTIMAS_DADO);
  COMPROBAR(igual(t.ultimas[0], "4") && igual(t.ultimas[1], "5") && igual(t.ultimas[2], "6") &&
            igual(t.ultimas[3], "1") && igual(t.ultimas[4], "2"));
  COMPROBAR(igual(t.pie, ""));
  s_fijo = 100;
}

// Cada visita al dado o a la moneda empieza sin tiradas (paso 36): tirar, salir con la
// pulsación larga y volver deja el resultado y las últimas a 0, el pie con el aviso, la
// moneda sin lanzar y el mismo dado. Las últimas solo cuentan las tiradas de esta visita.
static void prueba_herramientas_sin_memoria() {
  GestorPantallas g = en_herramientas();
  g.atender(TOQUE);        // DADO, D20
  g.atender(rueda(-2));    // D10
  COMPROBAR(g.dado() == TipoDado::D10);
  s_fijo = 100;
  g.atender(TOQUE);        // 100 % 10 = 0: un 1
  g.tirada_vista();
  s_fijo = 119;
  g.atender(TOQUE);        // 119 % 10 = 9: un 10, con el 1 en el pie
  COMPROBAR(g.dado_resultado() == 10 && g.ultimas().cuantas() == 2);
  // Salir a mitad de la animación (sin tirada_vista()) y volver.
  COMPROBAR(cambio_con_clic(g.atender(LARGA)));
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r));   // entrar sigue siendo solo un Clic
  COMPROBAR(g.pantalla() == Pantalla::Dado);
  COMPROBAR(g.dado() == TipoDado::D10);   // el mismo dado
  COMPROBAR(g.dado_resultado() == 0);
  COMPROBAR(g.ultimas().cuantas() == 0);
  TextosTirada t = g.textos_tirada();
  COMPROBAR(!t.hay_resultado);
  COMPROBAR(igual(t.resultado, "10"));   // sus caras, sin tirar
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  // La primera de esta visita no tiene últimas (no hereda el 10 de la otra).
  s_fijo = 100;
  g.atender(TOQUE);
  COMPROBAR(g.dado_resultado() == 1 && g.textos_tirada().n_ultimas == 0);
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));
  g.tirada_vista();
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "1"));

  // La moneda: lanzada, salir, volver: sin lanzar, con la cara y el aviso.
  g.atender(LARGA);
  g.atender(rueda(1));   // MONEDA
  g.atender(TOQUE);
  s_fijo = 119;
  g.atender(TOQUE);      // CRUZ
  COMPROBAR(g.moneda_lanzada() && g.moneda() == LadoMoneda::Cruz);
  g.tirada_vista();
  COMPROBAR(g.textos_tirada().n_monedas == 1);
  g.atender(LARGA);
  g.atender(TOQUE);      // MONEDA otra vez
  COMPROBAR(g.pantalla() == Pantalla::Moneda);
  COMPROBAR(!g.moneda_lanzada());
  COMPROBAR(g.moneda() == LadoMoneda::Cara);
  t = g.textos_tirada();
  COMPROBAR(!t.hay_resultado);
  COMPROBAR(t.cara == LadoMoneda::Cara);
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR") && t.n_monedas == 0);
  // Y la moneda tampoco deja nada en el dado: al volver, sin tiradas y en el D10.
  g.atender(LARGA);
  g.atender(rueda(-1));  // DADO
  g.atender(TOQUE);
  COMPROBAR(g.dado() == TipoDado::D10);
  COMPROBAR(g.dado_resultado() == 0 && g.ultimas().cuantas() == 0);
  s_fijo = 100;
}

static void prueba_dado_cambiar() {
  GestorPantallas g = en_herramientas();
  g.atender(TOQUE);   // DADO, D20
  g.atender(TOQUE);   // tira: 1
  g.tirada_vista();
  g.atender(TOQUE);   // tira: 1, con otro 1 en el pie
  COMPROBAR(g.ultimas().cuantas() == 2);

  // En el D20 (el último), seguir es un tope (paso 53.4): Doble, el mismo dado, y no borra
  // nada (no ha cambiado de dado).
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && !r.tirada && !r.pantalla_cambiada);
  COMPROBAR(g.dado() == TipoDado::D20);
  COMPROBAR(g.dado_resultado() == 1 && g.ultimas().cuantas() == 2);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE);
  COMPROBAR(g.dado() == TipoDado::D20 && g.dado_resultado() == 1);
  COMPROBAR(g.textos_tirada().seleccion == DADO_TIPOS - 1);

  // Cambiar de dado borra el resultado y las últimas.
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC && !r.tirada && !r.pantalla_cambiada);
  COMPROBAR(!r.guardar_partida_ya && !r.guardar_config);
  COMPROBAR(g.dado() == TipoDado::D12);
  COMPROBAR(g.dado_resultado() == 0);
  COMPROBAR(g.ultimas().cuantas() == 0);
  const TextosTirada t = g.textos_tirada();
  COMPROBAR(igual(t.titulo, "D12"));
  COMPROBAR(igual(t.resultado, "12"));
  COMPROBAR(!t.hay_resultado);
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  COMPROBAR(t.seleccion == 4);

  // Deslizar arriba también va hacia atrás; de varios en varios con la rueda.
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(g.dado() == TipoDado::D10);
  r = g.atender(rueda(-3));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.dado() == TipoDado::D4);
  COMPROBAR(igual(g.textos_tirada().titulo, "D4"));
  COMPROBAR(igual(g.textos_tirada().resultado, "4"));   // sus caras, sin tirar
  COMPROBAR(!g.textos_tirada().hay_resultado);
  COMPROBAR(g.textos_tirada().seleccion == 0);
  g.atender(TOQUE);   // 100 % 4 = 0: un 1
  COMPROBAR(g.dado_resultado() == 1);
  COMPROBAR(igual(g.textos_tirada().resultado, "1"));
  COMPROBAR(g.textos_tirada().hay_resultado);
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));   // la primera
  // Del D4 hacia atrás, tope: el mismo dado y no se borra nada.
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == DOBLE);
  COMPROBAR(g.dado() == TipoDado::D4);
  COMPROBAR(g.dado_resultado() == 1);
  // Un salto que se pasa se queda en la punta (el D20), con Doble, y borra: es otro dado.
  COMPROBAR(g.atender(rueda(DADO_TIPOS)).vibracion == DOBLE);
  COMPROBAR(g.dado() == TipoDado::D20);
  COMPROBAR(g.dado_resultado() == 0);
  COMPROBAR(g.atender(rueda(-(DADO_TIPOS - 1))).vibracion == CLIC);
  COMPROBAR(g.dado() == TipoDado::D4);

  // Con un D6: 119 % 6 = 5, un 6.
  g.atender(rueda(1));
  COMPROBAR(g.dado() == TipoDado::D6);
  COMPROBAR(igual(g.textos_tirada().resultado, "6"));   // las caras, en gris
  COMPROBAR(!g.textos_tirada().hay_resultado);
  s_fijo = 119;
  g.atender(TOQUE);
  COMPROBAR(g.dado_resultado() == 6);
  COMPROBAR(igual(g.textos_tirada().resultado, "6"));   // ahora una tirada, en blanco
  COMPROBAR(g.textos_tirada().hay_resultado);
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));
  g.tirada_vista();
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "6"));
  s_fijo = 100;

  // El dado elegido se conserva al salir y volver; las tiradas no (paso 36).
  g.atender(LARGA);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Dado);
  COMPROBAR(g.dado() == TipoDado::D6);
  COMPROBAR(g.dado_resultado() == 0);
}

// HERRAMIENTAS en QUIÉN EMPIEZA (paso 56), dentro con un toque.
static GestorPantallas en_sorteo(const ConfigPartida &c) {
  GestorPantallas g(juego_magic(), c, fuente_fija);
  g.atender(rueda(1));   // HERRAMIENTAS
  g.atender(TOQUE);
  g.atender(rueda(2));   // QUIÉN EMPIEZA
  g.atender(TOQUE);
  return g;
}

// En el "Jn" del jugador j de n (ruleta_ficha).
static Entrada toque_jugador(int n, int j) {
  const PuntoRuleta p = ruleta_ficha(n, j);
  return toque_en(p.x, p.y);
}

static void prueba_sorteo() {
  ConfigPartida c = magic_commander();   // 4 jugadores
  GestorPantallas g(juego_magic(), c, fuente_fija);
  g.atender(rueda(1));
  g.atender(TOQUE);
  g.atender(rueda(2));
  COMPROBAR(igual(g.pagina().rotulo, "QUIÉN EMPIEZA") && g.pagina().icono == IconoMenu::Ruleta);
  COMPROBAR(igual(g.pagina().texto, "J1 A J4"));
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && !r.sorteo);
  COMPROBAR(g.pantalla() == Pantalla::Sorteo);
  const Sorteo &s = g.sorteo();
  COMPROBAR(s.estado() == EstadoSorteo::Pregunta && s.jugadores() == 4 && s.elegido() == -1);
  COMPROBAR(g.sorteo_config().jugadores == 4);

  // La rueda, con tope: de Pregunta, -1 a J4 (Clic); +1 en J4, Doble.
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && s.elegido() == 3);
  COMPROBAR(s.estado() == EstadoSorteo::Propuesto);
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE && s.elegido() == 3);
  COMPROBAR(g.atender(rueda(-5)).vibracion == DOBLE && s.elegido() == 0);
  // Deslizar no hace nada.
  COMPROBAR(nada(g.atender(deslizar(Direccion::Abajo))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));

  // Tocar a otro: lo propone (Clic); al propuesto: confirma (Doble); otra vez: nada.
  r = g.atender(toque_jugador(4, 2));
  COMPROBAR(r.vibracion == CLIC && !r.sorteo && s.elegido() == 2);
  r = g.atender(toque_jugador(4, 2));
  COMPROBAR(r.vibracion == DOBLE && s.estado() == EstadoSorteo::Confirmado);
  // Confirmado a mano (paso 74.6): el resultado ya no se cambia. Las fichas y la rueda no hacen
  // nada, con Doble.
  r = g.atender(toque_jugador(4, 2));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && s.elegido() == 2);
  r = g.atender(toque_jugador(4, 0));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && s.elegido() == 2);
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && s.elegido() == 2);
  COMPROBAR(s.estado() == EstadoSorteo::Confirmado);
  // Entre las fichas, el hueco entre ellas y el botón, o fuera del cristal: nada.
  COMPROBAR(nada(g.atender(toque_en(0, 120))));
  COMPROBAR(nada(g.atender(toque_en(0, 66))));
  COMPROBAR(nada(g.atender(toque_en(179, 0))));

  // El centro sortea: sin vibración y con sorteo; girando, nada responde.
  s_fijo = 101;   // 101 % 4 = 1: J2
  r = g.atender(toque_en(10, -20));   // r < 60: el botón
  COMPROBAR(r.sorteo && r.vibracion == NINGUNA && !r.pantalla_cambiada && !r.tirada);
  COMPROBAR(s.estado() == EstadoSorteo::Girando && s.elegido() == 1 && s.desde() == 2);
  COMPROBAR(nada(g.atender(rueda(1))));
  COMPROBAR(nada(g.atender(toque_jugador(4, 0))));
  COMPROBAR(nada(g.atender(toque_en(0, 0))));
  COMPROBAR(s.elegido() == 1);
  g.sorteo_visto();
  COMPROBAR(s.estado() == EstadoSorteo::Propuesto && s.elegido() == 1 && s.resuelto());
  // Sorteado (paso 74.6): las fichas y la rueda no cambian el resultado, con Doble; tocar la
  // sorteada tampoco la confirma.
  r = g.atender(toque_jugador(4, 1));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && s.estado() == EstadoSorteo::Propuesto);
  r = g.atender(toque_jugador(4, 3));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && s.elegido() == 1);
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && s.elegido() == 1);
  // Y el centro vuelve a sortear (no es una ruleta de turnos).
  s_fijo = 100;
  COMPROBAR(g.atender(toque_en(0, 0)).sorteo);
  COMPROBAR(s.estado() == EstadoSorteo::Girando && s.desde() == 1 && s.elegido() == 0);
  g.sorteo_visto();

  // Mantener: a HERRAMIENTAS en QUIÉN EMPIEZA; al volver a entrar, "?".
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  COMPROBAR(igual(g.pagina().rotulo, "QUIÉN EMPIEZA"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Sorteo);
  COMPROBAR(g.sorteo().estado() == EstadoSorteo::Pregunta && g.sorteo().elegido() == -1);
  // No toca la partida (no hay ninguna en curso).
  COMPROBAR(!g.partida_en_curso());

  // Sin partida: los jugadores y colores de NUEVA PARTIDA.
  c.jugadores = 3;
  c.colores[0] = 6;
  GestorPantallas g3 = en_sorteo(c);
  COMPROBAR(g3.pantalla() == Pantalla::Sorteo && g3.sorteo().jugadores() == 3);
  COMPROBAR(g3.sorteo_config().colores[0] == 6);

  // Con una partida de 2 en curso (y NUEVA PARTIDA en 4): los de la partida.
  ConfigPartida dos = magic_commander();
  dos.jugadores = 2;
  GestorPantallas gp(juego_magic(), dos, fuente_fija);
  empezar(gp);   // NUEVA PARTIDA con 2
  COMPROBAR(gp.pantalla() == Pantalla::Partida && gp.partida_en_curso());
  gp.atender(LARGA);   // la pausa
  COMPROBAR(gp.pantalla() == Pantalla::Pausa);
  gp.atender(rueda(3));   // SALIR AL MENÚ (la segunda desde el 0.56.1)
  gp.atender(TOQUE);
  COMPROBAR(gp.pantalla() == Pantalla::MenuPrincipal);
  gp.atender(rueda(2));   // CONTINUAR, NUEVA PARTIDA, HERRAMIENTAS
  COMPROBAR(igual(gp.pagina().rotulo, "HERRAMIENTAS"));
  gp.atender(TOQUE);
  gp.atender(rueda(2));
  // El subtítulo dice los mismos que tendrá la ruleta (0.56.1): los de la partida.
  COMPROBAR(igual(gp.pagina().texto, "J1 A J2"));
  gp.atender(TOQUE);
  COMPROBAR(gp.pantalla() == Pantalla::Sorteo && gp.sorteo().jugadores() == 2);
  const int vidas = gp.partida().jugador(0).valor(MAGIC_VIDAS);
  s_fijo = 100;
  gp.atender(toque_en(0, 0));
  gp.sorteo_visto();
  gp.atender(toque_jugador(2, 1));
  COMPROBAR(gp.partida().jugador(0).valor(MAGIC_VIDAS) == vidas);
  COMPROBAR(gp.partida_en_curso());
}

static void prueba_moneda() {
  GestorPantallas g = en_herramientas();
  g.atender(rueda(1));
  Reaccion r = g.atender(TOQUE);   // MONEDA
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Moneda);
  COMPROBAR(!g.moneda_lanzada());
  // Lo que pinta VistaTirada: sin lanzar, la moneda sin resultado, con la cara (la
  // corona) en el acento, y el aviso.
  TextosTirada t = g.textos_tirada();
  COMPROBAR(igual(t.titulo, "MONEDA"));
  COMPROBAR(igual(t.resultado, ""));
  COMPROBAR(t.cara == LadoMoneda::Cara);
  COMPROBAR(!t.hay_resultado);
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  COMPROBAR(t.opciones == 1);
  COMPROBAR(t.es_moneda);

  // Rueda y deslizar no hacen nada.
  COMPROBAR(nada(g.atender(rueda(3))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Abajo))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Arriba))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));

  s_fijo = 100;
  r = g.atender(TOQUE);
  COMPROBAR(es_tirada(r));
  COMPROBAR(g.moneda_lanzada());
  COMPROBAR(g.moneda() == LadoMoneda::Cara);
  t = g.textos_tirada();
  COMPROBAR(igual(t.resultado, "CARA"));
  COMPROBAR(t.hay_resultado);
  COMPROBAR(igual(t.pie, "CARA"));   // el pie dice el lado que ha salido
  g.tirada_vista();

  s_fijo = 119;
  r = g.atender(TOQUE);
  COMPROBAR(es_tirada(r));
  COMPROBAR(g.moneda() == LadoMoneda::Cruz);
  COMPROBAR(igual(g.textos_tirada().resultado, "CRUZ"));
  COMPROBAR(igual(g.textos_tirada().pie, "CRUZ"));   // el lado que acaba de salir
  s_fijo = 100;

  // Larga: a Herramientas, en MONEDA; al volver, sin lanzar (paso 36).
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  COMPROBAR(igual(g.pagina().rotulo, "MONEDA"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Moneda);
  COMPROBAR(!g.moneda_lanzada());
  COMPROBAR(igual(g.textos_tirada().resultado, ""));
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));

  // Dado y moneda no se mezclan: el dado sigue sin tirar.
  g.atender(LARGA);
  g.atender(rueda(-1));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Dado);
  COMPROBAR(g.dado_resultado() == 0);
}

// Tocar a mitad de la animación vuelve a tirar, pero lo que no se ha llegado a ver no
// entra en las últimas: la tirada nueva sustituye a la que rodaba.
static void prueba_dado_tocar_a_mitad() {
  GestorPantallas g = en_herramientas();
  g.atender(TOQUE);   // DADO, D20

  // Dos toques sin tirada_vista(): el primero no se vio, así que sigue sin nada en el pie.
  s_fijo = 100;
  g.atender(TOQUE);   // 1, animándose
  s_fijo = 119;
  COMPROBAR(es_tirada(g.atender(TOQUE)));   // vuelve a tirar: 20
  COMPROBAR(g.dado_resultado() == 20);
  COMPROBAR(g.ultimas().cuantas() == 1 && g.textos_tirada().n_ultimas == 0);
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));

  // Se ve el 20; luego tres toques a mitad (1, 20 y 1): en el pie, solo el 20 visto.
  g.tirada_vista();
  s_fijo = 100;
  g.atender(TOQUE);   // 1, animándose
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "20"));
  s_fijo = 119;
  g.atender(TOQUE);   // 20 otra vez, a mitad
  s_fijo = 100;
  g.atender(TOQUE);   // 1, a mitad
  COMPROBAR(g.dado_resultado() == 1);
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "20"));
  // Y en cuanto se ve el 1, entra en el pie.
  g.tirada_vista();
  COMPROBAR(g.textos_tirada().n_ultimas == 2 && igual(g.textos_tirada().ultimas[1], "1"));
  s_fijo = 119;
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_ultimas == 2);

  // Cambiar de dado a mitad: borra todo y no queda nada por ver; la primera tirada del
  // dado nuevo no deja nada en el pie y la segunda (ya vista la primera) sí.
  g.atender(rueda(-1));   // D12, sin tirada_vista()
  COMPROBAR(g.dado_resultado() == 0 && g.ultimas().cuantas() == 0);
  s_fijo = 100;
  g.atender(TOQUE);   // 100 % 12 = 4: un 5
  COMPROBAR(g.textos_tirada().n_ultimas == 0);
  g.tirada_vista();
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "5"));

  // Salir a mitad (paso 36): al volver no queda nada, ni lo que se animaba ni lo de
  // antes; la primera tirada no deja nada en el pie y, vista, la segunda sí.
  s_fijo = 119;
  g.atender(TOQUE);   // 12 (119 % 12 = 11), animándose
  g.atender(LARGA);   // a Herramientas, sin tirada_vista()
  g.atender(TOQUE);   // DADO
  COMPROBAR(g.dado() == TipoDado::D12);
  COMPROBAR(g.dado_resultado() == 0 && g.ultimas().cuantas() == 0);
  s_fijo = 100;
  g.atender(TOQUE);
  COMPROBAR(g.dado_resultado() == 5);
  COMPROBAR(g.textos_tirada().n_ultimas == 0);
  COMPROBAR(igual(g.textos_tirada().pie, "TOCA PARA TIRAR"));
  g.tirada_vista();
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "5"));
}

static void prueba_moneda_tocar_a_mitad() {
  GestorPantallas g = en_herramientas();
  g.atender(rueda(1));
  g.atender(TOQUE);   // MONEDA

  // Dos lanzamientos sin tirada_vista(): el pie dice el último.
  s_fijo = 100;
  g.atender(TOQUE);   // CARA, animándose
  s_fijo = 119;
  COMPROBAR(es_tirada(g.atender(TOQUE)));   // CRUZ
  COMPROBAR(g.moneda() == LadoMoneda::Cruz);
  COMPROBAR(igual(g.textos_tirada().pie, "CRUZ"));

  // Se ve la CRUZ; luego dos a mitad (CARA, CARA): el pie dice el lado que acaba de
  // salir.
  g.tirada_vista();
  s_fijo = 100;
  g.atender(TOQUE);
  g.atender(TOQUE);
  COMPROBAR(g.moneda() == LadoMoneda::Cara);
  COMPROBAR(igual(g.textos_tirada().pie, "CARA"));

  // Salir a mitad y volver: el siguiente lanzamiento se pinta igual.
  g.atender(LARGA);
  g.atender(TOQUE);   // MONEDA
  s_fijo = 119;
  g.atender(TOQUE);
  COMPROBAR(g.moneda() == LadoMoneda::Cruz);
  COMPROBAR(igual(g.textos_tirada().pie, "CRUZ"));

  // Lo que se tira a mitad en la moneda no afecta al dado: su primera tirada (al
  // entrar ya no queda nada por ver) no deja nada en el pie, y la segunda, ya vista, sí.
  g.atender(LARGA);
  g.atender(rueda(-1));
  g.atender(TOQUE);   // DADO
  s_fijo = 100;
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_ultimas == 0);
  g.tirada_vista();
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_ultimas == 1 && igual(g.textos_tirada().ultimas[0], "1"));
}

// Las fichas de la moneda (paso 74.5): las 6 últimas ya vistas, la nueva no sale hasta que cae.
static void prueba_moneda_fichas() {
  GestorPantallas g = en_herramientas();
  g.atender(rueda(1));
  g.atender(TOQUE);   // MONEDA
  COMPROBAR(g.textos_tirada().n_monedas == 0);
  // Cara, cruz, cruz, cara, cara, cruz, cara, cruz (8 lanzamientos): se ven las 6 últimas.
  const uint32_t lados[8] = {100, 119, 119, 100, 100, 119, 100, 119};   // par = cara
  for (int k = 0; k < 8; k++) {
    s_fijo = lados[k];
    g.atender(TOQUE);
    // Rodando, la nueva no está: como mucho las 6 anteriores.
    COMPROBAR(g.textos_tirada().n_monedas == (k < 6 ? k : 6));
    g.tirada_vista();
    COMPROBAR(g.textos_tirada().n_monedas == (k + 1 < 6 ? k + 1 : 6));
  }
  const TextosTirada t = g.textos_tirada();
  // Los 6 últimos: cruz, cara, cara, cruz, cara, cruz (de la 3ª a la 8ª).
  COMPROBAR(t.n_monedas == 6 && t.monedas == 0b010110);
  // Tocar a mitad: la que rodaba no deja ficha, la nueva la sustituye.
  s_fijo = 100;
  g.atender(TOQUE);
  s_fijo = 119;
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_monedas == 6 && g.textos_tirada().monedas == 0b010110);
  g.tirada_vista();
  COMPROBAR(g.textos_tirada().n_monedas == 6 && g.textos_tirada().monedas == 0b001011);
  // Salir lo olvida.
  g.atender(LARGA);
  g.atender(TOQUE);
  COMPROBAR(g.textos_tirada().n_monedas == 0);
  s_fijo = 100;
}

// Varios dados a la vez (paso 74.2): deslizar a los lados cambia cuántos, con tope; borra la
// tirada y el pie; se recuerda al salir; con uno todo es como antes.
static void prueba_dados_a_la_vez() {
  GestorPantallas g = en_herramientas();
  g.atender(TOQUE);   // DADO, D20
  COMPROBAR(g.dados() == 1 && igual(g.textos_tirada().titulo, "D20"));
  // Con el dedo hacia la derecha (Direccion::Izquierda) uno menos: en 1 es el tope.
  Reaccion r = g.atender(deslizar(Direccion::Izquierda));
  COMPROBAR(r.vibracion == DOBLE && !r.tirada && !r.pantalla_cambiada && g.dados() == 1);
  // Hacia la izquierda (Direccion::Derecha) uno más.
  r = g.atender(deslizar(Direccion::Derecha));
  COMPROBAR(r.vibracion == CLIC && g.dados() == 2);
  COMPROBAR(igual(g.textos_tirada().titulo, "2D20") && g.textos_tirada().cuantos == 2);
  g.atender(deslizar(Direccion::Derecha));
  COMPROBAR(g.atender(deslizar(Direccion::Derecha)).vibracion == CLIC && g.dados() == 4);
  COMPROBAR(g.atender(deslizar(Direccion::Derecha)).vibracion == DOBLE && g.dados() == 4);
  // La rueda y arriba/abajo siguen cambiando de dado y no de cuántos.
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC && g.dado() == TipoDado::D12 && g.dados() == 4);
  COMPROBAR(igual(g.textos_tirada().titulo, "4D12"));
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC && g.dado() == TipoDado::D10);
  COMPROBAR(g.dados() == 4);

  // Tirar con 4: cada uno su valor y el total; el D10 con 119: 119 % 10 = 9, un 10, cuatro veces.
  s_fijo = 119;
  COMPROBAR(es_tirada(g.atender(TOQUE)));
  COMPROBAR(g.dado_resultado() == 40);
  for (int i = 0; i < 4; i++) COMPROBAR(g.dado_valor(i) == 10);
  TextosTirada t = g.textos_tirada();
  COMPROBAR(t.cuantos == 4 && igual(t.total, "40") && t.hay_resultado);
  COMPROBAR(igual(t.valores[0], "10") && igual(t.valores[3], "10"));
  COMPROBAR(t.n_ultimas == 0);            // rodando, el pie no lo enseña
  g.tirada_vista();
  t = g.textos_tirada();
  COMPROBAR(t.n_ultimas == 1 && igual(t.ultimas[0], "40"));   // el pie lleva el total

  // Cambiar de cuántos borra la tirada y el pie (y corta la animación: tirada_por_ver_ a false).
  COMPROBAR(g.atender(deslizar(Direccion::Izquierda)).vibracion == CLIC && g.dados() == 3);
  COMPROBAR(g.dado_resultado() == 0 && g.ultimas().cuantas() == 0);
  t = g.textos_tirada();
  COMPROBAR(!t.hay_resultado && igual(t.total, "") && igual(t.titulo, "3D10"));
  COMPROBAR(igual(t.valores[0], "10") && igual(t.valores[2], "10"));   // las caras
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  // Con tope en el mismo valor no se borra nada.
  s_fijo = 100;
  g.atender(TOQUE);   // tres 1
  g.tirada_vista();
  g.atender(deslizar(Direccion::Derecha));   // 4
  g.atender(deslizar(Direccion::Derecha));   // tope
  COMPROBAR(g.dados() == 4 && g.dado_resultado() == 0);
  g.atender(TOQUE);
  g.tirada_vista();
  const Reaccion tope = g.atender(deslizar(Direccion::Derecha));
  COMPROBAR(tope.vibracion == DOBLE && g.dado_resultado() == 4 && g.ultimas().cuantas() == 1);

  // Salir lo olvida todo menos cuántos y qué dado: al volver, 4D10 sin tirar y sin pie.
  g.atender(LARGA);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Dado && g.dados() == 4 && g.dado() == TipoDado::D10);
  COMPROBAR(g.dado_resultado() == 0 && g.ultimas().cuantas() == 0);
  COMPROBAR(igual(g.textos_tirada().titulo, "4D10"));
  // HERRAMIENTAS dice "4D10" (la página del dado) en vez de "D10".
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Herramientas && igual(g.pagina().texto, "4D10"));
  // Con uno otra vez, "D10" y todo como siempre.
  g.atender(TOQUE);
  g.atender(deslizar(Direccion::Izquierda));
  g.atender(deslizar(Direccion::Izquierda));
  g.atender(deslizar(Direccion::Izquierda));
  COMPROBAR(g.dados() == 1 && igual(g.textos_tirada().titulo, "D10"));
  s_fijo = 119;
  g.atender(TOQUE);
  COMPROBAR(g.dado_resultado() == 10 && igual(g.textos_tirada().total, "") &&
            igual(g.textos_tirada().resultado, "10"));
  s_fijo = 100;

  // En la moneda, los lados no hacen nada y cuántos se queda como estaba.
  g.atender(LARGA);
  g.atender(rueda(1));
  g.atender(TOQUE);   // MONEDA
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))) && g.dados() == 1);
}

static void prueba_sin_fuente() {
  // Sin fuente (nullptr, la del constructor por defecto) todo da 1 y CARA: es lo que se
  // vería en la placa si el .ino no pasase aleatorio_u32.
  GestorPantallas g(juego_magic(), magic_commander());
  g.atender(rueda(1));
  g.atender(TOQUE);   // HERRAMIENTAS
  g.atender(TOQUE);   // DADO
  g.atender(TOQUE);
  COMPROBAR(g.dado_resultado() == 1);
  g.atender(LARGA);
  g.atender(rueda(1));
  g.atender(TOQUE);   // MONEDA
  g.atender(TOQUE);
  COMPROBAR(g.moneda() == LadoMoneda::Cara);
}

static void prueba_herramientas_no_tocan_la_partida() {
  // Con una partida a medias, ir a tirar y volver no la cambia ni pide guardar nada.
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  empezar(g);            // NUEVA PARTIDA
  g.atender(rueda(-5));  // J1 a 35
  g.atender(LARGA);      // pausa
  g.atender(rueda(3));
  g.atender(TOQUE);      // SALIR AL MENÚ, en CONTINUAR
  g.atender(rueda(2));   // HERRAMIENTAS
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  g.atender(TOQUE);   // DADO
  COMPROBAR(es_tirada(g.atender(TOQUE)));
  g.atender(LARGA);
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "HERRAMIENTAS"));
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 35);
}

// Llegar a la meta (paso 49) vibra como el letal: Doble. La pantalla del fin con la meta
// llega en el 49.3.
static void prueba_partida_rueda_meta() {
  static JuegoCargado carrera;
  juego_de_fichero("pruebas/juegos/carrera.json", carrera);
  GestorPantallas g(carrera.def, serie_sin_turnos(carrera.def));
  empezar(g);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  Reaccion r = g.atender(rueda(9));
  COMPROBAR(r.suma == ResultadoSuma::Cambio && r.vibracion == CLIC);
  r = g.atender(rueda(1));
  COMPROBAR(r.suma == ResultadoSuma::Meta);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(g.partida().jugador(0).ha_ganado());
}

static void prueba_partida_rueda() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar(g);
  // Un paso: cambia y vibra con un clic.
  Reaccion r = g.atender(rueda(-3));
  COMPROBAR(r.suma == ResultadoSuma::Cambio);
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(r.partida_cambiada);
  COMPROBAR(!r.pantalla_cambiada);
  COMPROBAR(!r.guardar_partida_ya);   // la rueda se guarda al rato (diferido)
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 37);

  // Hasta 0 vidas: letal, doble.
  r = g.atender(rueda(-37));
  COMPROBAR(r.suma == ResultadoSuma::Letal);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.partida_cambiada);
  COMPROBAR(!r.guardar_partida_ya);   // ni siquiera con un letal
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 0);
  // A 4, con uno fuera quedan 3 en pie: la partida sigue.
  COMPROBAR(!r.pantalla_cambiada);
  COMPROBAR(g.pantalla() == Pantalla::Partida);

  // Contra el tope: Doble y, si ya estaba en él, la partida no cambia.
  r = g.atender(rueda(-1000));
  COMPROBAR(r.suma == ResultadoSuma::Tope);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.partida_cambiada);   // ha bajado de 0 a VIDAS_MIN
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == VIDAS_MIN);
  r = g.atender(rueda(-1));
  COMPROBAR(r.suma == ResultadoSuma::Tope);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(!r.partida_cambiada);

  // Pasos 0: nada.
  COMPROBAR(nada(g.atender(rueda(0))));

  // La rueda suma al contador de la celda: veneno del jugador 2.
  ir_a(g, 1, MAGIC_VENENO);
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().contador().indice == MAGIC_VENENO);
  r = g.atender(rueda(2));
  COMPROBAR(r.suma == ResultadoSuma::Cambio);
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VENENO) == 2);
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == 40);

  // El toque en el centro abre el menú radial (paso 57); mantener lo cierra.
  COMPROBAR(abre_y_cierra_radial(g));
  COMPROBAR(g.pantalla() == Pantalla::Partida);
}

// El cambio acumulado (paso 36): suma lo que cambia de verdad el contador en giros
// seguidos (acotado por los topes) y lo olvida cualquier entrada que no sea la rueda.
// El impuesto de comandante (paso 42): la rueda va de 2 en 2, con el cambio acumulado de
// verdad y tope en 0 y en 20; y sin letal, llegar al tope no acaba nada.
static void prueba_impuesto_rueda() {
  ConfigPartida c = magic_commander();
  c.ajustes[MAGIC_IMPUESTO] = true;
  GestorPantallas g(juego_magic(), c);
  empezar(g);
  COMPROBAR(g.navegacion().filas() == MAGIC_FILAS_MAX);
  ir_a(g, 0, MAGIC_IMPUESTO);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_IMPUESTO);
  const auto valor = [&g] { return g.partida().jugador(0).valor(MAGIC_IMPUESTO); };

  Reaccion r = g.atender(rueda(-1));   // ya en 0
  COMPROBAR(r.vibracion == DOBLE && valor() == 0 && g.cambio() == 0);
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && r.partida_cambiada && valor() == 2 && g.cambio() == 2);
  g.atender(rueda(1));
  COMPROBAR(valor() == 4 && g.cambio() == 4);
  g.atender(rueda(-1));
  COMPROBAR(valor() == 2 && g.cambio() == 2);
  g.atender(rueda(3));                 // 3 pasos, 6
  COMPROBAR(valor() == 8 && g.cambio() == 8);
  g.olvidar_cambio();

  // El tope: lo que cambia de verdad, y otro giro no suma pero vuelve a empezar la cuenta.
  r = g.atender(rueda(100));
  COMPROBAR(r.vibracion == DOBLE && valor() == IMPUESTO_MAX && g.cambio() == 12);
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && !r.partida_cambiada && g.cambio() == 12);
  COMPROBAR(r.cambio_acumulado);
  COMPROBAR(!r.fin_pendiente && !g.partida().jugador(0).ha_perdido());
  COMPROBAR(g.pantalla() == Pantalla::Partida);

  // Las vidas no se tocan, y al ir a COMANDANTE ya es la fila de un rival.
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  ir_a(g, 0, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_COMANDANTE && g.navegacion().en_por_rival());
}

static void prueba_cambio_acumulado() {
  COMPROBAR(CAMBIO_ACUMULADO_MS == 2500);
  GestorPantallas g(juego_magic(), magic_commander());   // Commander: 40 vidas
  COMPROBAR(g.cambio() == 0);
  empezar(g);
  COMPROBAR(g.cambio() == 0);
  Reaccion r = g.atender(rueda(-3));
  COMPROBAR(r.cambio_acumulado && g.cambio() == -3);
  r = g.atender(rueda(-2));
  COMPROBAR(r.cambio_acumulado && g.cambio() == -5);
  r = g.atender(rueda(7));
  COMPROBAR(g.cambio() == 2);
  r = g.atender(rueda(-2));   // vuelve a 0: no se pinta, pero sigue contando
  COMPROBAR(r.cambio_acumulado && g.cambio() == 0);
  COMPROBAR(nada(g.atender(rueda(0))));   // 0 pasos: ni cambia ni reinicia la cuenta
  // olvidar_cambio() (el .ino, CAMBIO_ACUMULADO_MS después): a 0, sin tocar la partida.
  g.atender(rueda(-4));
  COMPROBAR(g.cambio() == -4);
  g.olvidar_cambio();
  COMPROBAR(g.cambio() == 0 && g.partida().jugador(0).valor(MAGIC_VIDAS) == 36);

  // Con topes, lo real: de 36 a VIDAS_MIN son 36 - VIDAS_MIN, aunque se pidan más pasos;
  // un giro más contra el tope reinicia la cuenta sin cambiar la cifra.
  r = g.atender(rueda(-2000));
  COMPROBAR(r.suma == ResultadoSuma::Tope && g.cambio() == VIDAS_MIN - 36);
  r = g.atender(rueda(-1));
  COMPROBAR(r.cambio_acumulado && !r.partida_cambiada && g.cambio() == VIDAS_MIN - 36);
  // Y hacia arriba, hasta VIDAS_MAX.
  g.olvidar_cambio();
  r = g.atender(rueda(5000));
  COMPROBAR(g.cambio() == VIDAS_MAX - VIDAS_MIN);
  COMPROBAR(g.cambio() == 1098);   // el más largo: "+1098" o "−1098"
  r = g.atender(rueda(1));
  COMPROBAR(r.cambio_acumulado && g.cambio() == 1098);

  // Lo olvida cualquier entrada que no sea la rueda: un toque en otro jugador, deslizar (que en
  // la partida no hace nada), el menú radial, la pulsación larga (abre la pausa).
  g.olvidar_cambio();
  g.atender(rueda(-1));
  COMPROBAR(g.cambio() == -1);
  const PuntoArrastre j2 = sitio(g, 1);
  g.atender(toque_en(j2.x, j2.y));   // otro jugador: J2 VIDAS
  COMPROBAR(g.cambio() == 0 && g.navegacion().jugador() == 1 && g.pantalla() == Pantalla::Partida);
  g.atender(rueda(-1));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
  COMPROBAR(g.cambio() == 0);
  g.atender(rueda(-1));
  const PuntoArrastre j1 = sitio(g, 0);
  g.atender(toque_en(j1.x, j1.y));   // otro jugador: J1 VIDAS
  COMPROBAR(g.cambio() == 0 && g.navegacion().jugador() == 0);
  g.atender(rueda(-1));
  g.atender(toque_en(0, 0));   // el botón: el menú radial
  COMPROBAR(g.cambio() == 0 && g.pantalla() == Pantalla::Radial);
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  // Veneno y comandante, igual: lo real, con su tope.
  ir_a(g, 1, MAGIC_VENENO);   // J2 VENENO
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().contador().indice == MAGIC_VENENO);
  g.atender(rueda(3));
  COMPROBAR(g.cambio() == 3);
  g.atender(rueda(-10));   // de 3 a 0 (el tope de abajo)
  COMPROBAR(g.cambio() == 0 && g.partida().jugador(1).valor(MAGIC_VENENO) == 0);
  ir_a(g, 1, MAGIC_COMANDANTE, 0);   // J2 COMANDANTE J1
  COMPROBAR(g.navegacion().contador().indice == MAGIC_COMANDANTE &&
            g.navegacion().contador().rival == 0);
  g.atender(rueda(4));
  COMPROBAR(g.cambio() == 4);   // el del comandante, no el de las vidas que resta
  g.atender(rueda(2));
  COMPROBAR(g.cambio() == 6);
  // La pulsación larga: a la pausa (ir_a también lo olvida).
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Pausa && g.cambio() == 0);
  g.atender(TOQUE);   // SEGUIR
  COMPROBAR(g.cambio() == 0);

  // ir_a() lo olvida aunque llegue sin una entrada: confirmar_fin().
  GestorPantallas d(juego_magic(), magic_estandar());
  empezar(d);
  d.atender(rueda(-20));
  COMPROBAR(d.fin_pendiente() && d.cambio() == -20);
  d.confirmar_fin();
  COMPROBAR(d.pantalla() == Pantalla::FinPartida && d.cambio() == 0);
  // La rueda fuera de la partida no suma (en el fin mueve el carrusel).
  d.desbloquear_fin();
  COMPROBAR(!d.atender(rueda(1)).cambio_acumulado && d.cambio() == 0);

  // Empezar y cargar una partida lo olvidan.
  GestorPantallas h(juego_magic(), magic_commander());
  empezar(h);
  h.atender(rueda(-2));
  const Partida p = h.partida();
  h.cargar_partida(p);
  COMPROBAR(h.cambio() == 0);
  h.atender(TOQUE);   // CONTINUAR
  h.atender(rueda(-2));
  COMPROBAR(h.cambio() == -2);
  h.atender(LARGA);
  h.atender(rueda(5));   // REINICIAR
  h.atender(TOQUE);
  COMPROBAR(h.pantalla() == Pantalla::Partida && h.cambio() == 0);
}

// El cambio del contador al que resta el de la celda (paso 54, cambio_efecto()): con el daño de
// comandante, las vidas que pierde la víctima, también con su tope; y que se olvida con
// cambio(). D4: cambiar de pareja (otro rival, otra víctima o tocar a otro) deja los dos a 0.
static void prueba_cambio_efecto() {
  GestorPantallas g(juego_magic(), magic_commander());   // Commander: 40 vidas
  empezar(g);
  // En VIDAS no hay efecto.
  g.atender(rueda(-3));
  COMPROBAR(g.cambio() == -3 && g.cambio_efecto() == 0);
  COMPROBAR(g.capsulas().n == 1 && g.capsulas().c[0].jugador == 0);
  // A COMANDANTE: J1 es la víctima y el rival, el de la fila.
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().en_por_rival() && g.cambio() == 0 && g.cambio_efecto() == 0);
  const int rival = g.navegacion().contador().rival;
  g.atender(rueda(4));
  COMPROBAR(g.cambio() == 4 && g.cambio_efecto() == -4);
  g.atender(rueda(2));
  COMPROBAR(g.cambio() == 6 && g.cambio_efecto() == -6);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 37 - 6);
  CapsulasCambio k = g.capsulas();
  COMPROBAR(k.n == 2 && k.c[0].jugador == rival && !k.c[0].malo);
  COMPROBAR(k.c[1].jugador == 0 && k.c[1].malo);
  // Deshacer en la misma ráfaga: lo que de verdad ha cambiado.
  g.atender(rueda(-2));
  COMPROBAR(g.cambio() == 4 && g.cambio_efecto() == -4);
  g.olvidar_cambio();
  COMPROBAR(g.cambio() == 0 && g.cambio_efecto() == 0 && g.capsulas().n == 0);
  // Bajar de 0 no cambia nada: ni el daño ni las vidas.
  g.atender(rueda(-50));
  COMPROBAR(g.cambio() == -4 && g.cambio_efecto() == 4);
  g.olvidar_cambio();

  // D4: otra pareja (arrastrar a otro rival o a otra víctima, tocar a otro o tocar el centro) los
  // olvida (en FRENTE, tocar a otro en uno por rival elige a ese rival).
  g.atender(rueda(3));
  COMPROBAR(g.cambio() == 3 && g.cambio_efecto() == -3);
  const PuntoArrastre r3 = sitio(g, 2), v0 = sitio(g, 0);
  arrastrar(g, r3.x, r3.y, v0.x, v0.y);   // otro rival: J3 ataca a J1
  COMPROBAR(g.navegacion().contador().rival == 2);
  COMPROBAR(g.cambio() == 0 && g.cambio_efecto() == 0 && g.capsulas().n == 0);
  g.atender(rueda(3));
  COMPROBAR(g.cambio_efecto() == -3);
  const PuntoArrastre r1 = sitio(g, 1), v1 = sitio(g, 1);
  arrastrar(g, r1.x, r1.y, v0.x, v0.y);   // otro rival: J2 ataca a J1
  COMPROBAR(g.navegacion().contador().rival == 1);
  COMPROBAR(g.cambio() == 0 && g.cambio_efecto() == 0);
  g.atender(rueda(3));
  const PuntoArrastre r4 = sitio(g, 3);
  g.atender(toque_en(r4.x, r4.y));   // tocar a otro: ese rival
  COMPROBAR(g.navegacion().contador().rival == 3);
  COMPROBAR(g.cambio() == 0 && g.cambio_efecto() == 0);
  g.atender(rueda(3));
  arrastrar(g, r3.x, r3.y, v1.x, v1.y);   // otra víctima: J3 ataca a J2
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().contador().rival == 2);
  COMPROBAR(g.cambio() == 0 && g.cambio_efecto() == 0);
  g.atender(rueda(1));
  COMPROBAR(g.cambio_efecto() == -1);
  g.atender(TOQUE);   // tocar (en FRENTE con el dedo en el centro: el botón del menú radial)
  COMPROBAR(g.cambio() == 0 && g.cambio_efecto() == 0);
  g.atender(rueda(1));
  g.atender(LARGA);   // la pausa (ir_a)
  COMPROBAR(g.cambio() == 0 && g.cambio_efecto() == 0);

  // Con las vidas de la víctima en su tope (−99), el daño sube pero no le resta nada.
  GestorPantallas h(juego_magic(), magic_commander());
  empezar(h);
  COMPROBAR(h.partida().jugadores() == 4);   // con 4, que pierda J1 no acaba la partida
  h.atender(rueda(-2000));
  COMPROBAR(h.partida().jugador(0).valor(MAGIC_VIDAS) == VIDAS_MIN && !h.fin_pendiente());
  radial_a(h, MAGIC_COMANDANTE);
  COMPROBAR(h.navegacion().en_por_rival());
  h.atender(rueda(3));
  COMPROBAR(h.cambio() == 3 && h.cambio_efecto() == 0);
  COMPROBAR(h.capsulas().n == 1 && h.capsulas().c[0].jugador == h.navegacion().contador().rival);
}

// Del menú recién arrancado a una partida a medias: NUEVA PARTIDA, J1 con 35 vidas y la
// celda en J2 VIDAS. Así se ve si algo toca la partida o la celda.
static void empezar_a_medias(GestorPantallas &g) {
  empezar(g);
  g.atender(rueda(-5));
  ir_a(g, 1, MAGIC_VIDAS);
}

// true si la partida sigue como la deja empezar_a_medias (sin mirar la celda).
static bool sigue_a_medias(const GestorPantallas &g) {
  return g.partida().jugador(0).valor(MAGIC_VIDAS) == 35 &&
         g.partida().jugador(1).valor(MAGIC_VIDAS) == 40;
}

static void prueba_partida_larga_abre_pausa() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  // La pulsación larga abre la pausa con un doble, en SEGUIR, sin tocar la partida.
  const Reaccion r = g.atender(LARGA);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada);
  COMPROBAR(r.guardar_partida_ya);   // se guarda lo que la rueda tuviera pendiente
  COMPROBAR(g.pantalla() == Pantalla::Pausa);
  COMPROBAR(sigue_a_medias(g));
  COMPROBAR(g.navegacion().jugador() == 1);
  const PaginaMenu t = g.pagina();
  COMPROBAR(t.seccion == SeccionMenu::Continuar && igual(t.texto, "A LA PARTIDA"));
  COMPROBAR(igual(anterior(g).rotulo, ""));   // con tope: no da la vuelta (paso 36)
  COMPROBAR(igual(t.rotulo, "SEGUIR"));
  COMPROBAR(igual(siguiente(g).rotulo, "CONTADORES"));   // paso 72.6; REINICIAR, al final (0.56.1)
  COMPROBAR(t.opciones == 6);
  COMPROBAR(t.seleccion == 0);
}

static void prueba_pausa_mover() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(LARGA);
  // Como en el menú (rueda y deslizar arriba/abajo, con Clic), pero con tope (paso 36):
  // en los extremos, Doble y quieto, para no caer sin querer en la otra punta.
  Reaccion r = g.atender(rueda(-1));   // atrás desde SEGUIR
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.pagina().seleccion == 0 && igual(g.pagina().rotulo, "SEGUIR"));
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 0);
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada);
  COMPROBAR(!r.guardar_partida_ya);
  COMPROBAR(igual(g.pagina().rotulo, "CONTADORES"));   // paso 72.6
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "HISTORIAL"));   // paso 60
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "SALIR AL MENÚ"));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "DESCARTAR"));
  COMPROBAR(igual(siguiente(g).rotulo, "REINICIAR"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "REINICIAR"));   // la última desde el 0.56.1
  COMPROBAR(igual(siguiente(g).rotulo, ""));
  r = g.atender(rueda(1));   // adelante desde REINICIAR: tope
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(!r.pantalla_cambiada && !r.guardar_partida_ya && !r.borrar_partida);
  COMPROBAR(g.pagina().seleccion == 5);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 5);
  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.pagina().seleccion == 4);
  r = g.atender(rueda(-9));   // se pasa: se queda en SEGUIR, con Doble
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 0);
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.pagina().seleccion == 1);
  COMPROBAR(nada(g.atender(rueda(0))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));
  // Nada de eso toca la partida ni sale de la pausa.
  COMPROBAR(g.pantalla() == Pantalla::Pausa);
  COMPROBAR(sigue_a_medias(g));

  // Al volver a abrirla, otra vez en SEGUIR.
  g.atender(rueda(2));
  g.atender(LARGA);   // a la partida
  g.atender(LARGA);   // y otra vez a la pausa
  COMPROBAR(g.pantalla() == Pantalla::Pausa);
  COMPROBAR(g.pagina().seleccion == 0);
}

// SEGUIR (con un toque) o la pulsación larga: a la partida, tal cual y en la misma celda.
static void prueba_pausa_seguir(const Entrada &seguir) {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  ir_a(g, 1, MAGIC_VENENO);   // J2 VENENO
  g.atender(LARGA);
  const Reaccion r = g.atender(seguir);
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada);
  COMPROBAR(!r.guardar_partida_ya);   // ya se guardó al abrir la pausa
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(sigue_a_medias(g));
  COMPROBAR(g.navegacion().jugador() == 1);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_VENENO);
}

static void prueba_pausa_reiniciar() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(LARGA);
  g.atender(rueda(5));   // REINICIAR
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(r.partida_cambiada);
  COMPROBAR(r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(en_inicio(g));
  COMPROBAR(g.partida_en_curso());
}

static void prueba_pausa_salir_al_menu() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(LARGA);
  g.atender(rueda(3));   // SALIR AL MENÚ
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada);
  COMPROBAR(r.guardar_partida_ya);   // se sale de la partida
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(sigue_a_medias(g));
  // El menú, con CONTINUAR y elegido.
  const PaginaMenu t = g.pagina();
  COMPROBAR(igual(t.texto, "PARTIDA A MEDIAS"));
  COMPROBAR(igual(anterior(g).rotulo, ""));   // con tope (paso 53.4)
  COMPROBAR(igual(t.rotulo, "CONTINUAR"));
  COMPROBAR(igual(siguiente(g).rotulo, "NUEVA PARTIDA"));
  COMPROBAR(t.opciones == 5);
  COMPROBAR(t.seleccion == 0);
}

static void prueba_menu_con_continuar() {
  // Al empezar la partida aparece CONTINUAR y NUEVA PARTIDA sigue elegida: por
  // identidad, aunque haya pasado de la posición 0 a la 1.
  GestorPantallas g(juego_magic(), magic_commander());
  COMPROBAR(g.pagina().opciones == 4);
  empezar(g);
  COMPROBAR(g.partida_en_curso());
  COMPROBAR(g.pagina().opciones == 5);   // en Partida, pagina() es la del menú
  COMPROBAR(g.pagina().seleccion == 1);
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));

  // Con cinco opciones se recorren las cinco, de CONTINUAR a DISPOSITIVO.
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);   // al menú, en CONTINUAR
  COMPROBAR(igual(g.pagina().rotulo, "CONTINUAR"));
  COMPROBAR(igual(siguiente(g).rotulo, "NUEVA PARTIDA"));   // CONTINUAR va antes
  Reaccion r = g.atender(rueda(3));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "DISPOSITIVO"));
  r = g.atender(rueda(1));   // tope (paso 53.4): no da la vuelta a CONTINUAR
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 4);

  // HERRAMIENTAS, FORMATO y DISPOSITIVO siguen yendo a su sitio y conservan la opción
  // al volver.
  g.atender(rueda(-2));
  r = g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  COMPROBAR(!r.partida_cambiada);
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "HERRAMIENTAS"));
  g.atender(rueda(1));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  g.atender(LARGA);   // atrás, también en JUEGO (paso 53.2)
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  g.atender(rueda(1));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Dispositivo);
  g.atender(LARGA);
  COMPROBAR(igual(g.pagina().rotulo, "DISPOSITIVO"));
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);   // nada de esto toca la partida
}

static void prueba_continuar() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(deslizar(Direccion::Abajo));   // J2 VENENO
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);   // al menú, en CONTINUAR
  // CONTINUAR: a la partida sin tocar los valores, pero en J1 VIDAS (la celda no se
  // recuerda).
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada);
  COMPROBAR(!r.guardar_partida_ya);   // no ha cambiado nada
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(sigue_a_medias(g));
  COMPROBAR(en_inicio(g));
}

// Toca DESCARTAR en la pausa, con una partida a medias. Devuelve su reacción.
static Reaccion descartar(GestorPantallas &g) {
  empezar_a_medias(g);
  g.atender(LARGA);
  g.atender(rueda(4));   // DESCARTAR
  return g.atender(TOQUE);
}

// DESCARTAR (paso 36) borra sin preguntar: sin partida en curso, al menú en NUEVA
// PARTIDA, se borra de la flash y vibra Doble.
static void prueba_descartar() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(LARGA);
  g.atender(rueda(4));
  COMPROBAR(igual(g.pagina().rotulo, "DESCARTAR"));
  COMPROBAR(igual(g.pagina().texto, "SE BORRA"));
  COMPROBAR(sigue_a_medias(g));   // elegirla aún no borra nada
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(r.borrar_partida);
  COMPROBAR(!r.partida_cambiada);
  COMPROBAR(!r.guardar_partida_ya);   // nada que guardar: se borra
  COMPROBAR(!r.guardar_config && !r.guardar_ajustes);
  COMPROBAR(!r.fin_pendiente && !r.fin_cancelado);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(!g.partida_en_curso());
  const PaginaMenu t = g.pagina();
  COMPROBAR(igual(t.rotulo, "NUEVA PARTIDA"));
  COMPROBAR(t.opciones == 4 && t.seleccion == 0);   // sin CONTINUAR
  // NUEVA PARTIDA empieza otra, de cero.
  const Reaccion n = empezar(g);
  COMPROBAR(n.vibracion == DOBLE && n.partida_cambiada && n.guardar_partida_ya);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(g.partida_en_curso());

  // Con el atajo, lo mismo.
  GestorPantallas h(juego_magic(), magic_commander());
  const Reaccion d = descartar(h);
  COMPROBAR(d.borrar_partida && d.vibracion == DOBLE);
  COMPROBAR(h.pantalla() == Pantalla::MenuPrincipal && !h.partida_en_curso());
}

static void prueba_seleccion_conservada() {
  // Del menú a HERRAMIENTAS y de vuelta: la selección se queda donde se dejó. Luego, a
  // la partida: NUEVA PARTIDA sigue elegida, ahora en la posición 1.
  GestorPantallas g(juego_magic(), magic_commander());
  g.atender(rueda(1));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  g.atender(LARGA);
  COMPROBAR(g.pagina().seleccion == 1);
  g.atender(rueda(-1));
  empezar(g);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.pagina().seleccion == 1);
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
}

// Una partida como la que se habría guardado antes de apagar: Estándar (2 jugadores,
// 20 vidas) con J1 a 13 vidas y J2 con 3 de veneno. Otra config que la del gestor
// (Commander), para ver que cada una se usa donde toca.
static Partida partida_guardada() {
  Partida p(juego_magic(), magic_estandar());
  p.sumar(0, Contador{MAGIC_VIDAS}, -7);
  p.sumar(1, Contador{MAGIC_VENENO}, 3);
  return p;
}

// true si g tiene la partida de partida_guardada().
static bool es_la_guardada(const GestorPantallas &g) {
  return g.partida().jugadores() == 2 && g.partida().config().ajustes[MAGIC_VIDAS] == 20 &&
         g.partida().jugador(0).valor(MAGIC_VIDAS) == 13 &&
         g.partida().jugador(1).valor(MAGIC_VENENO) == 3 &&
         g.partida().jugador(1).valor(MAGIC_VIDAS) == 20;
}

static void prueba_cargar_partida() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.cargar_partida(partida_guardada());
  // En el menú, con CONTINUAR y elegido.
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(g.partida_en_curso());
  const PaginaMenu t = g.pagina();
  COMPROBAR(igual(t.texto, "PARTIDA A MEDIAS"));
  COMPROBAR(igual(t.rotulo, "CONTINUAR"));
  COMPROBAR(igual(siguiente(g).rotulo, "NUEVA PARTIDA"));
  COMPROBAR(t.opciones == 5);
  COMPROBAR(t.seleccion == 0);
  COMPROBAR(es_la_guardada(g));
  // La config de NUEVA PARTIDA no cambia.
  COMPROBAR(g.config().jugadores == 4);
  COMPROBAR(g.config().ajustes[MAGIC_VIDAS] == 40);

  // CONTINUAR entra con los valores restaurados, en J1 VIDAS.
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada);
  COMPROBAR(!r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(es_la_guardada(g));
  COMPROBAR(en_inicio(g));
  COMPROBAR(g.partida().valor(0, g.navegacion().contador()) == 13);
  // La rejilla es la de la partida cargada: 2 jugadores (J2 es el último) y, sin
  // comandante, solo VIDAS y VENENO.
  COMPROBAR(g.navegacion().filas() == 2);
  g.atender(toque_en(100, 0));   // J2, a la derecha (la guardada va en FRENTE)
  COMPROBAR(g.navegacion().jugador() == 1);
  COMPROBAR(toca_nadie(g, 100, 0));   // el ya elegido: NADIE (paso 68)
  // Y la rueda sigue desde ahí.
  g.atender(rueda(-2));
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == 18);

  // REINICIAR reinicia la cargada con su config (Estándar), no con la del gestor.
  g.atender(LARGA);
  g.atender(rueda(5));
  g.atender(TOQUE);
  COMPROBAR(g.partida().jugadores() == 2);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 20);
}

static void prueba_nueva_tras_cargar() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.cargar_partida(partida_guardada());
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  // El subtítulo de NUEVA PARTIDA es la config del gestor (la de FORMATO), no la de la
  // cargada. Aunque haya una a medias, no pregunta: empieza una nueva con ella
  // (Commander), y la rejilla con ella.
  COMPROBAR(igual(g.pagina().texto2, "PERSONALIZADO"));   // magic_commander(), sin IMPUESTO
  const Reaccion r = empezar(g);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.partida_cambiada);
  COMPROBAR(r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugadores() == 4);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VENENO) == 0);
  COMPROBAR(g.navegacion().filas() == MAGIC_FILAS_SERIE);
  COMPROBAR(en_inicio(g));
}

// La pulsación larga en el menú principal va a NUEVA PARTIDA (paso 39), sin empezarla ni
// cambiar de pantalla, con Clic; ya en ella, nada. Con partida en curso, igual: no a
// CONTINUAR. Volver de un subnivel sigue siendo una larga más: la que llega al menú lo deja
// en su opción, y la siguiente va a NUEVA PARTIDA.
static void prueba_menu_larga() {
  GestorPantallas g(juego_magic(), magic_commander());
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  COMPROBAR(nada(g.atender(LARGA)));
  g.atender(rueda(2));
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  Reaccion r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && !r.partida_cambiada);
  COMPROBAR(!r.guardar_config && !r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  COMPROBAR(!g.partida_en_curso());

  // De HERRAMIENTAS, una larga vuelve al menú (en HERRAMIENTAS) y otra, a NUEVA PARTIDA.
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "HERRAMIENTAS"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "HERRAMIENTAS"));
  COMPROBAR(g.atender(LARGA).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));

  // Con partida en curso, CONTINUAR va delante, y aun así a NUEVA PARTIDA.
  GestorPantallas h(juego_magic(), magic_commander());
  empezar_a_medias(h);
  h.atender(LARGA);
  h.atender(rueda(3));
  h.atender(TOQUE);      // al menú, en CONTINUAR
  COMPROBAR(igual(h.pagina().rotulo, "CONTINUAR"));
  r = h.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && !r.partida_cambiada);
  COMPROBAR(igual(h.pagina().rotulo, "NUEVA PARTIDA"));
  COMPROBAR(h.partida_en_curso() && sigue_a_medias(h));
  COMPROBAR(h.pagina().opciones == 5);
  COMPROBAR(nada(h.atender(LARGA)));
}

// --- FORMATO ---

// Páginas de FORMATO con Magic: JUEGO (paso 48.8, la primera) y las de la config, que
// van detrás, corridas una.
constexpr int MAGIC_FORMATO_PAGINAS = MAGIC_FORMATO_FILAS + 1;

// En el menú principal: mueve la rueda hasta FORMATO (de uno en uno: hay 4 o 5 opciones,
// según haya CONTINUAR) y entra, en JUEGO. Devuelve la reacción de entrar.
static Reaccion entrar_en_formato(GestorPantallas &g) {
  for (int i = 0; i < MENU_OPCIONES_MAX && !igual(g.pagina().rotulo, "FORMATO"); i++) {
    g.atender(rueda(1));
  }
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
  return r;
}

// Igual, y baja de JUEGO a JUGADORES (el grupo, paso 62), donde empiezan casi todas las
// pruebas de la config. Devuelve la reacción de entrar.
static Reaccion ir_a_formato(GestorPantallas &g) {
  const Reaccion r = entrar_en_formato(g);
  // Pasando por MODO (paso 65) si el juego trae modos.
  for (int i = 0; i < 2 && !(g.fila_formato() == FilaMagic::GrupoJugadores); i++) {
    g.atender(deslizar(Direccion::Abajo));
  }
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  return r;
}

// Ya en FORMATO, en JUGADORES (paso 62): entra en su carrusel, en CUÁNTOS.
static void ir_a_cuantos(GestorPantallas &g) {
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Jugadores && g.jugador_formato() == -1);
}

// Ya en FORMATO, en JUGADORES: cambia el número con la rueda en CUÁNTOS (lo que hasta el paso
// 62 se hacía en la página JUGADORES) y vuelve a FORMATO, en JUGADORES, sin guardar.
static void cambiar_jugadores(GestorPantallas &g, int pasos) {
  ir_a_cuantos(g);
  g.atender(rueda(pasos));
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Formato && g.fila_formato() == FilaMagic::GrupoJugadores);
}

// true si p es la página de FORMATO con ese rótulo, icono y valor.
static bool es_de_formato(const PaginaMenu &p, const char *rotulo, IconoMenu icono,
                          const char *valor) {
  return p.seccion == SeccionMenu::Formato && igual(p.rotulo, rotulo) && p.icono == icono &&
         p.detalle == DetallePagina::Valor && igual(p.texto, valor) &&
         p.opciones == MAGIC_FORMATO_PAGINAS;
}

// true si p es la página de CONTADORES con ese rótulo, icono y valor, una de las de dentro.
static bool es_de_contadores(const PaginaMenu &p, const char *rotulo, IconoMenu icono,
                             const char *valor) {
  return p.seccion == SeccionMenu::Formato && igual(p.rotulo, rotulo) && p.icono == icono &&
         p.detalle == DetallePagina::Valor && igual(p.texto, valor) &&
         p.opciones == MAGIC_CONTADORES_AJUSTE;
}

// Ya en FORMATO, en JUGADORES: entra en CONTADORES y va al contador k-ésimo con ajuste.
static void ir_a_contador(GestorPantallas &g, int k) {
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_formato() == FilaMagic::Contadores);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Contadores);
  for (int i = 0; i < k; i++) g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_contador() == config_contador_fila(juego_magic(), k));
}

static void prueba_formato_entrar_y_mover() {
  GestorPantallas g(juego_magic(), magic_commander());
  Reaccion r = ir_a_formato(g);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  COMPROBAR(g.config_en_edicion() == g.config());
  // JUGADORES (paso 62): los círculos, sin valor (el número está dentro, en CUÁNTOS).
  COMPROBAR(igual(g.pagina().rotulo, "JUGADORES") && g.pagina().icono == IconoMenu::Jugadores);
  COMPROBAR(g.pagina().detalle == DetallePagina::Circulos && g.pagina().circulos == 4);
  COMPROBAR(g.pagina().opciones == MAGIC_FORMATO_PAGINAS);
  COMPROBAR(g.pagina().seleccion == 2);   // la 0 es JUEGO (paso 48.8) y la 1, MODO (65)

  // Deslizar arriba/abajo cambia de página, como en los menús, con tope (paso 53.4).
  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == CLIC && g.fila_formato() == FilaMagic::Modo);   // MODO (paso 65)
  COMPROBAR(igual(g.pagina().rotulo, "MODO") && g.pagina().icono == IconoMenu::Varita);
  // magic_commander() lleva el impuesto en NO (la Commander de antes del paso 65): no es ningún
  // modo, PERSONALIZADO, y se puede girar a los dos lados.
  COMPROBAR(g.pagina().detalle == DetallePagina::Nombre && igual(g.pagina().texto, "PERSONALIZADO"));
  COMPROBAR(g.pagina().seleccion == 1 && g.pagina().pista);
  COMPROBAR(g.pagina().flecha_menos == FlechaGiro::Encendida &&
            g.pagina().flecha_mas == FlechaGiro::Encendida);
  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == CLIC);   // a JUEGO, la primera
  COMPROBAR(!r.pantalla_cambiada && !r.guardar_config);
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
  COMPROBAR(g.pagina().seleccion == 0);
  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == DOBLE);   // de la primera, tope
  COMPROBAR(!r.pantalla_cambiada && !r.guardar_config);
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC);
  COMPROBAR(g.fila_formato() == FilaMagic::Modo);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC);
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.pantalla_cambiada && !r.guardar_config && !r.partida_cambiada);
  COMPROBAR(g.fila_formato() == FilaMagic::Contadores);
  COMPROBAR(igual(g.pagina().rotulo, "CONTADORES") && g.pagina().icono == IconoMenu::Contadores);
  COMPROBAR(g.pagina().detalle == DetallePagina::Subtitulo);
  COMPROBAR(igual(g.pagina().texto, "40 / 2 ACTIVOS"));
  COMPROBAR(g.pagina().seleccion == 3 && g.pagina().opciones == MAGIC_FORMATO_PAGINAS);
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.fila_formato() == FilaMagic::Vista);
  COMPROBAR(es_de_formato(g.pagina(), "VISTA", IconoMenu::Rejilla, "FRENTE"));
  COMPROBAR(g.pagina().seleccion == 4 && g.pagina().seleccion == MAGIC_FORMATO_PAGINAS - 2);
  // TURNOS (paso 59), la última: NO de serie, con el reloj y las flechas (solo la de sumar).
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.fila_formato() == FilaMagic::Turnos);
  COMPROBAR(g.pagina().seleccion == MAGIC_FORMATO_PAGINAS - 1);
  COMPROBAR(es_de_formato(g.pagina(), "TURNOS", IconoMenu::Reloj, "NO"));
  COMPROBAR(g.pagina().flecha_menos == FlechaGiro::Apagada &&
            g.pagina().flecha_mas == FlechaGiro::Encendida);
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == DOBLE);   // de la última, tope
  COMPROBAR(g.fila_formato() == FilaMagic::Turnos);
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);   // ya en NO
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && g.config_en_edicion().turnos);
  COMPROBAR(igual(g.pagina().texto, "SÍ"));
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);    // ya en SÍ
  COMPROBAR(nada(g.atender(TOQUE)));                    // página con valor (paso 53)
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC && !g.config_en_edicion().turnos);
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(g.fila_formato() == FilaMagic::Vista);
  // En horizontal no pasa nada.
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));
  COMPROBAR(g.config_en_edicion() == magic_commander());

  // La pulsación larga vuelve al menú en FORMATO, sin empezar ni guardar nada.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  COMPROBAR(!g.partida_en_curso());
  COMPROBAR(g.pagina().opciones == 4);   // sin CONTINUAR

  // Al volver a entrar, otra vez en JUEGO (se salió desde VISTA).
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
}

static void prueba_formato_rueda() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  // JUGADORES (paso 62): en su página la rueda no hace nada; dentro, CUÁNTOS lo cambia, con
  // Doble en los topes.
  COMPROBAR(nada(g.atender(rueda(1))));
  ir_a_cuantos(g);
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE);   // 4 es el máximo
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_config);
  COMPROBAR(!r.luz_cambiada);        // en FORMATO nunca cambia la luz
  COMPROBAR(r.suma == ResultadoSuma::SinCambio);   // suma es solo de la partida
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada);
  COMPROBAR(igual(g.pagina().texto, "3"));
  r = g.atender(rueda(-5));
  COMPROBAR(r.vibracion == DOBLE);   // llega al mínimo
  COMPROBAR(g.config_en_edicion().jugadores == MESA_JUGADORES_MIN);
  COMPROBAR(nada(g.atender(rueda(0))));
  // Aún no se ha aplicado: la config de NUEVA PARTIDA sigue igual hasta salir.
  COMPROBAR(g.config().jugadores == 4);
  g.atender(LARGA);   // a FORMATO, en JUGADORES

  // CONTADORES: la rueda no hace nada en su página; un toque entra en VIDAS.
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(nada(g.atender(rueda(3))));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Contadores);

  // VIDAS, de 1 en 1, entre 1 y VIDAS_MAX.
  r = g.atender(rueda(-20));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().texto, "20"));
  r = g.atender(rueda(-100));
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(g.config_en_edicion().ajustes[MAGIC_VIDAS] == 1);
  r = g.atender(rueda(2000));
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(igual(g.pagina().texto, "999"));
  r = g.atender(rueda(-979));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().ajustes[MAGIC_VIDAS] == 20);

  // VENENO: + es SÍ y − es NO; repetirlo es su tope.
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC);
  COMPROBAR(!g.config_en_edicion().ajustes[MAGIC_VENENO]);
  COMPROBAR(igual(g.pagina().texto, "NO"));
  COMPROBAR(g.atender(rueda(-3)).vibracion == DOBLE);

  // IMPUESTO, en NO de serie.
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(igual(g.pagina().texto, "NO"));
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().ajustes[MAGIC_IMPUESTO]);
  COMPROBAR(igual(g.pagina().texto, "SÍ"));
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC);

  // COMANDANTE, igual.
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.atender(rueda(-2)).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().texto, "NO"));
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().ajustes[MAGIC_COMANDANTE]);

  // VISTA: de una disposición a la siguiente, con tope (no da la vuelta).
  g.atender(LARGA);                        // a FORMATO, en CONTADORES
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_formato() == FilaMagic::Vista);
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);   // FRENTE es la primera
  COMPROBAR(igual(g.pagina().texto, "FRENTE"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.guardar_config);
  COMPROBAR(igual(g.pagina().texto, "LISTA"));   // sin UNO desde el paso 72.3
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::Lista);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().texto, "FOCO"));
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::Foco);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().texto, "MESA"));
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::Alrededor);
  // Con 2 jugadores (los de aquí) la rueda no llega a DOS Y DOS (paso 72.2): MESA es la última.
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);
  COMPROBAR(igual(g.pagina().texto, "MESA"));
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::Alrededor);
  COMPROBAR(g.atender(rueda(-6)).vibracion == DOBLE);   // vuelve hasta FRENTE, con tope
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::Frente);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(g.config().disposicion == Disposicion::Frente);   // aún no se ha aplicado

  // Nada de esto toca la partida (que ni ha empezado) ni los ajustes de la pantalla.
  COMPROBAR(!g.partida_en_curso());
  COMPROBAR(g.partida().jugadores() == 4);
  COMPROBAR(g.config() == magic_commander());
  COMPROBAR(g.ajustes_en_edicion() == AjustesPantalla{});
}

// Una pulsación larga, en cualquier página, vuelve al menú en FORMATO (un toque no hace
// nada desde el paso 53: prueba_toque_con_valor). Sin cambios no se guarda nada; con alguno, guardar_config, y config() ya es la nueva.
// COLORES y CONTADORES van aparte (prueba_colores_*, prueba_contadores_*): un toque entra
// en sus páginas, y la rueda no cambia nada en ellas.
static void prueba_formato_salir(const Entrada &salir) {
  for (int f = 0; f < MAGIC_FORMATO_FILAS; f++) {
    if (config_fila(juego_magic(), f) == FilaMagic::GrupoJugadores ||
        config_fila(juego_magic(), f) == FilaMagic::Contadores) {
      continue;
    }
    GestorPantallas g(juego_magic(), magic_commander());
    entrar_en_formato(g);   // en JUEGO: una más para llegar a la fila f
    for (int i = 0; i <= f; i++) g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(g.fila_formato() == config_fila(juego_magic(), f));
    Reaccion r = g.atender(salir);
    COMPROBAR(cambio_con_clic(r));   // sin guardar_config
    COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
    COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
    COMPROBAR(g.config() == magic_commander());
    COMPROBAR(!g.partida_en_curso());

    // Con un cambio (JUGADORES baja con -1 desde Commander, a 3; VISTA sube con +1, de
    // FRENTE a UNO). Se entra en JUEGO: una más para llegar.
    g.atender(TOQUE);
    for (int i = 0; i <= f; i++) g.atender(deslizar(Direccion::Abajo));
    // TURNOS (paso 59) sube con +1, de NO a SÍ; MODO (65), de COMMANDER a ESTANDAR.
    const bool es_vista = config_fila(juego_magic(), f) == FilaMagic::Vista ||
                          config_fila(juego_magic(), f) == FilaMagic::Turnos ||
                          config_fila(juego_magic(), f) == FilaMagic::Modo;
    COMPROBAR(g.atender(rueda(es_vista ? 1 : -1)).vibracion == CLIC);
    r = g.atender(salir);
    COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.guardar_config);
    COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya && !r.guardar_ajustes);
    COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
    COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
    COMPROBAR(!(g.config() == magic_commander()));
    COMPROBAR(g.config_en_edicion() == g.config());
    COMPROBAR(!g.partida_en_curso());
    if (config_fila(juego_magic(), f) == FilaMagic::Vista) {
      COMPROBAR(g.config().disposicion == Disposicion::Lista);
    }
    if (config_fila(juego_magic(), f) == FilaMagic::Turnos) COMPROBAR(g.config().turnos);
  }
}

// Cambiar VIDAS en FORMATO y empezar con NUEVA PARTIDA: el resumen y la partida, con la
// config nueva, que ya está guardada (NUEVA PARTIDA no la vuelve a guardar).
static void prueba_formato_y_nueva_partida() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  ir_a_contador(g, 0);                     // VIDAS
  g.atender(rueda(1));                     // 41
  COMPROBAR(g.atender(LARGA).guardar_config == false);   // a FORMATO, aún sin guardar
  COMPROBAR(g.config().ajustes[MAGIC_VIDAS] == 40);      // aún no
  Reaccion r = g.atender(LARGA);
  COMPROBAR(r.guardar_config);
  COMPROBAR(g.config().ajustes[MAGIC_VIDAS] == 41);
  g.atender(rueda(-2));                    // NUEVA PARTIDA
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  COMPROBAR(igual(g.pagina().texto2, "PERSONALIZADO"));   // paso 82.2: ningún modo tiene 41
  r = empezar(g);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.pantalla_cambiada && r.partida_cambiada && r.guardar_partida_ya);
  COMPROBAR(!r.guardar_config && !r.guardar_ajustes);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().config().ajustes[MAGIC_VIDAS] == 41);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 41);
  COMPROBAR(g.partida().jugador(3).valor(MAGIC_VIDAS) == 41);
  COMPROBAR(en_inicio(g));
  COMPROBAR(g.partida_en_curso());
}

// Paso 72.2: con 4 jugadores la rueda de VISTA llega a DOS Y DOS; con él puesto, bajar a 3
// jugadores lo deja en MESA y al volver a 4 no vuelve solo.
static void prueba_formato_vista_dos_y_dos() {
  GestorPantallas g(juego_magic(), magic_commander());   // 4 jugadores
  ir_a_formato(g);
  g.atender(deslizar(Direccion::Abajo));    // CONTADORES
  g.atender(deslizar(Direccion::Abajo));    // VISTA
  COMPROBAR(g.fila_formato() == FilaMagic::Vista);
  COMPROBAR(g.atender(rueda(10)).vibracion == DOBLE);   // hasta la última
  COMPROBAR(igual(g.pagina().texto, "DOS Y DOS"));
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::DosYDos);
  g.atender(deslizar(Direccion::Arriba));   // CONTADORES
  g.atender(deslizar(Direccion::Arriba));   // JUGADORES (su grupo)
  ir_a_cuantos(g);
  g.atender(rueda(-1));
  COMPROBAR(g.config_en_edicion().jugadores == 3);
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::Alrededor);
  g.atender(rueda(1));
  COMPROBAR(g.config_en_edicion().jugadores == 4);
  COMPROBAR(g.config_en_edicion().disposicion == Disposicion::Alrededor);
}

// Cambiar VISTA en FORMATO: la partida que empieza NUEVA PARTIDA la lleva en su config
// (y con ella se guarda; la partida todavía se ve igual con cualquiera).
static void prueba_formato_vista_y_nueva_partida() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  g.atender(deslizar(Direccion::Abajo));    // de JUGADORES a CONTADORES
  g.atender(deslizar(Direccion::Abajo));    // y a VISTA
  COMPROBAR(g.fila_formato() == FilaMagic::Vista);
  g.atender(rueda(1));                      // LISTA
  Reaccion r = g.atender(LARGA);
  COMPROBAR(r.guardar_config);
  COMPROBAR(g.config().disposicion == Disposicion::Lista);
  g.atender(rueda(-2));                     // NUEVA PARTIDA
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  r = empezar(g);
  COMPROBAR(r.partida_cambiada && r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().config().disposicion == Disposicion::Lista);
}

// En FORMATO, en JUGADORES: cambia la config a 2 jugadores y 20 vidas, sin comandante,
// y vuelve al menú con la pulsación larga (en FORMATO), que la guarda.
static void configurar_duelo(GestorPantallas &g) {
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  cambiar_jugadores(g, -2);                // 2 jugadores
  ir_a_contador(g, 0);
  g.atender(rueda(-20));                   // 20 vidas
  g.atender(deslizar(Direccion::Abajo));
  g.atender(deslizar(Direccion::Abajo));
  g.atender(deslizar(Direccion::Abajo));
  g.atender(rueda(-1));                    // sin comandante
  COMPROBAR(!g.atender(LARGA).guardar_config);   // a FORMATO, aún sin guardar
  const Reaccion r = g.atender(LARGA);
  COMPROBAR(r.guardar_config);
  COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
}

// La pulsación larga guarda lo cambiado; volver a entrar y salir sin cambios, o
// cambiando y deshaciendo, no lo vuelve a guardar, y NUEVA PARTIDA empieza con ello.
static void prueba_formato_larga_guarda() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  configurar_duelo(g);
  COMPROBAR(!g.partida_en_curso());
  COMPROBAR(g.config().jugadores == 2 && g.config().ajustes[MAGIC_VIDAS] == 20);
  COMPROBAR(g.config().ajustes[MAGIC_VENENO] && !g.config().ajustes[MAGIC_COMANDANTE]);
  COMPROBAR(g.partida().jugadores() == 4);   // la de antes, sin empezar

  // Volver a entrar: se ve lo guardado, y salir sin tocar nada no guarda otra vez.
  g.atender(TOQUE);
  g.atender(deslizar(Direccion::Abajo));   // de JUEGO a MODO (paso 65)
  COMPROBAR(igual(g.pagina().texto, "ESTANDAR"));   // el duelo es el modo ESTANDAR
  g.atender(deslizar(Direccion::Abajo));   // a JUGADORES
  COMPROBAR(g.config_en_edicion() == g.config());
  COMPROBAR(g.pagina().circulos == 2);
  COMPROBAR(cambio_con_clic(g.atender(LARGA)));

  // Cambiar y deshacer cuenta como nada.
  g.atender(TOQUE);
  g.atender(deslizar(Direccion::Abajo));
  g.atender(deslizar(Direccion::Abajo));
  g.atender(rueda(3));
  g.atender(rueda(-3));
  COMPROBAR(cambio_con_clic(g.atender(LARGA)));

  // NUEVA PARTIDA lo dice y empieza con ello: la partida es la del duelo, y la rejilla
  // con ella (2 jugadores y, sin comandante, VIDAS y VENENO).
  g.atender(rueda(-2));
  COMPROBAR(igual(g.pagina().texto2, "ESTANDAR"));
  const Reaccion r = empezar(g);
  COMPROBAR(r.partida_cambiada && r.guardar_partida_ya && !r.guardar_config);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugadores() == 2);
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == 20);
  COMPROBAR(!g.partida().config().ajustes[MAGIC_COMANDANTE]);
  COMPROBAR(g.navegacion().filas() == 2);
  ir_a(g, 1, MAGIC_VIDAS);   // J2 es el último: con 2 jugadores no hay J3
  COMPROBAR(g.navegacion().jugador() == 1 && g.partida().jugadores() == 2);
}

// Con una partida a medias, cambiar FORMATO la guarda pero no toca la partida: CONTINUAR
// y REINICIAR siguen con la suya. Solo NUEVA PARTIDA la sustituye.
static void prueba_formato_con_partida_en_curso() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);      // al menú, en CONTINUAR
  Reaccion r = ir_a_formato(g);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  configurar_duelo(g);
  COMPROBAR(g.partida_en_curso());
  COMPROBAR(sigue_a_medias(g));
  COMPROBAR(g.partida().jugadores() == 4);
  COMPROBAR(g.partida().config().ajustes[MAGIC_VIDAS] == 40);
  COMPROBAR(g.pagina().opciones == 5);   // CONTINUAR sigue en el menú

  // CONTINUAR: la misma partida, con su config y su rejilla.
  g.atender(rueda(-3));
  COMPROBAR(igual(g.pagina().rotulo, "CONTINUAR"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(sigue_a_medias(g));
  COMPROBAR(g.navegacion().filas() == MAGIC_FILAS_SERIE);

  // REINICIAR: la reinicia con su config (Commander), no con la nueva.
  g.atender(LARGA);
  g.atender(rueda(5));
  g.atender(TOQUE);
  COMPROBAR(g.partida().jugadores() == 4);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(g.partida().config().ajustes[MAGIC_COMANDANTE]);

  // NUEVA PARTIDA dice la nueva y, sin preguntar, empieza con ella.
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);      // al menú, en CONTINUAR
  g.atender(rueda(1));   // NUEVA PARTIDA
  COMPROBAR(igual(g.pagina().texto2, "ESTANDAR"));
  r = empezar(g);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(r.partida_cambiada && r.guardar_partida_ya && !r.guardar_config);
  COMPROBAR(g.partida().jugadores() == 2);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 20);
  COMPROBAR(g.navegacion().filas() == 2);
}

// La config que se edita es la de NUEVA PARTIDA (Commander), no la de la partida
// cargada (Estándar), y cambiarla deja la cargada como estaba.
static void prueba_formato_con_partida_cargada() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.cargar_partida(partida_guardada());
  ir_a_formato(g);
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  COMPROBAR(g.config_en_edicion() == magic_commander());
  COMPROBAR(g.pagina().circulos == 4);
  cambiar_jugadores(g, -1);
  const Reaccion r = g.atender(LARGA);
  COMPROBAR(r.guardar_config && !r.guardar_partida_ya && !r.partida_cambiada);
  COMPROBAR(g.config().jugadores == 3);
  COMPROBAR(es_la_guardada(g));
  COMPROBAR(g.partida_en_curso());
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  g.atender(rueda(-2));
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  COMPROBAR(igual(g.pagina().texto2, "PERSONALIZADO"));   // 3 jugadores: ningún modo
  COMPROBAR(igual(anterior(g).rotulo, "CONTINUAR"));
}

// --- COLORES: el color de cada jugador (paso 32) ---

// CONTADORES (paso 39): la rueda no hace nada en su página; dentro, un carrusel que da la
// vuelta por los contadores con ajuste, con la rueda en cada uno; la larga (no un toque,
// paso 53) vuelve a FORMATO, en CONTADORES, sin guardar. Se guarda al salir de FORMATO.
static void prueba_contadores() {
  {
    const Entrada &volver = LARGA;   // un toque no sale (paso 53: prueba_toque_con_valor)
    GestorPantallas g(juego_magic(), magic_commander());
    ir_a_formato(g);
    g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(g.fila_formato() == FilaMagic::Contadores);
    COMPROBAR(nada(g.atender(rueda(2))));
    Reaccion r = g.atender(TOQUE);
    COMPROBAR(cambio_con_clic(r) && !r.guardar_config);
    COMPROBAR(g.pantalla() == Pantalla::Contadores);
    COMPROBAR(igual(pantalla_nombre(g.pantalla()), "CONTADORES"));
    COMPROBAR(g.fila_contador() == FilaMagic::Vidas);
    COMPROBAR(es_de_contadores(g.pagina(), "VIDAS", IconoMenu::Corazon, "40"));
    COMPROBAR(g.pagina().seleccion == 0);
    // Deslizar pasa de uno a otro, con tope (paso 53.4); en horizontal, nada.
    r = g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada);
    COMPROBAR(es_de_contadores(g.pagina(), "VENENO", IconoMenu::Gota, "SÍ"));
    g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(es_de_contadores(g.pagina(), "IMPUESTO", IconoMenu::Impuesto, "NO"));
    g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(es_de_contadores(g.pagina(), "COMANDANTE", IconoMenu::Corona, "SÍ"));
    // Paso 70.1: detrás, los 4 marcadores de Magic, en NO de serie (el día y la noche, con el
    // icono de su primer valor).
    g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(es_de_contadores(g.pagina(), "MONARCA", IconoMenu::Estrella, "NO"));
    g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(es_de_contadores(g.pagina(), "INICIATIVA", IconoMenu::Torre, "NO"));
    g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(es_de_contadores(g.pagina(), "DIA Y NOCHE", IconoMenu::Sol, "NO"));
    g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(es_de_contadores(g.pagina(), "BENDICION", IconoMenu::Gema, "NO"));
    COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE);
    COMPROBAR(g.fila_contador() == (FilaFormato{TipoFilaFormato::Marcador, -1, 3}));
    COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
    for (int k = 0; k < 4; k++) g.atender(deslizar(Direccion::Arriba));
    COMPROBAR(g.fila_contador() == FilaMagic::Comandante);
    // La rueda cambia su ajuste, con Doble en el tope.
    COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC);
    COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);
    COMPROBAR(!g.config_en_edicion().ajustes[MAGIC_COMANDANTE]);
    COMPROBAR(g.config().ajustes[MAGIC_COMANDANTE]);   // aún no se ha aplicado
    // Vuelve a FORMATO, en CONTADORES, sin guardar; su resumen ya lo dice.
    r = g.atender(volver);
    COMPROBAR(cambio_con_clic(r) && !r.guardar_config);
    COMPROBAR(g.pantalla() == Pantalla::Formato);
    COMPROBAR(g.fila_formato() == FilaMagic::Contadores);
    COMPROBAR(igual(g.pagina().texto, "40 / 1 ACTIVO"));
    // Al entrar otra vez, en el primero, con lo editado.
    g.atender(TOQUE);
    COMPROBAR(g.fila_contador() == FilaMagic::Vidas);
    g.atender(volver);
    // Salir de FORMATO guarda (con Toque, CONTADORES entra: solo la larga sale de aquí).
    r = g.atender(LARGA);
    COMPROBAR(r.guardar_config && r.pantalla_cambiada);
    COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
    COMPROBAR(!g.config().ajustes[MAGIC_COMANDANTE]);
    // Y sin cambios, salir no guarda.
    g.atender(TOQUE);
    g.atender(deslizar(Direccion::Abajo));
    g.atender(TOQUE);
    g.atender(LARGA);
    COMPROBAR(!g.atender(LARGA).guardar_config);
  }
}

// Con un solo contador con ajuste, FORMATO lo lleva directamente, y la rueda lo cambia;
// sin ninguno, no hay fila. Nunca se llega a la pantalla CONTADORES.
static void prueba_contadores_genericos() {
  DefinicionJuego uno = juego_magic();
  uno.n_presets = 0;   // sin modos: sus valores ya no valdrían (y sin MODO)
  uno.contadores[MAGIC_VENENO].ajuste = {};
  uno.contadores[MAGIC_IMPUESTO].ajuste = {};
  uno.contadores[MAGIC_COMANDANTE].ajuste = {};
  for (int m = 0; m < uno.n_marcadores; m++) uno.marcadores[m].ajuste = {};   // paso 70.1
  GestorPantallas g(uno, serie_sin_turnos(uno));
  ir_a_formato(g);
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_formato() == FilaMagic::Vidas);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().ajustes[MAGIC_VIDAS] == 41);
  const Reaccion r = g.atender(LARGA);   // sale de FORMATO y guarda, como las demás
  COMPROBAR(r.guardar_config && g.pantalla() == Pantalla::MenuPrincipal);

  DefinicionJuego ninguno = uno;
  ninguno.contadores[MAGIC_VIDAS].ajuste = {};
  GestorPantallas h(ninguno, serie_sin_turnos(ninguno));
  ir_a_formato(h);
  h.atender(deslizar(Direccion::Abajo));
  COMPROBAR(h.fila_formato() == FilaMagic::Vista);
  COMPROBAR(h.pagina().opciones == 4);   // JUEGO, JUGADORES, VISTA y TURNOS
}

// Ya en FORMATO, en JUGADORES: entra en su carrusel (paso 62; hasta entonces, COLORES) y va
// a la página del jugador j (la 0 es CUÁNTOS).
static void ir_a_jugador(GestorPantallas &g, int j) {
  ir_a_cuantos(g);
  for (int i = 0; i <= j; i++) g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.jugador_formato() == j);
}

// true si p es la página JUGADOR n de FORMATO › JUGADORES (paso 64) del jugador j, sin nombre,
// con el color color: su ficha ("Jn"), su color de subtítulo y sin flechas (lleva a otra).
static bool es_jugador(const PaginaMenu &p, int j, int color, int jugadores) {
  char rotulo[24];
  std::snprintf(rotulo, sizeof rotulo, "JUGADOR %d", j + 1);
  char ficha[16];
  std::snprintf(ficha, sizeof ficha, "J%d", j + 1);
  return igual(p.rotulo, rotulo) && p.icono == IconoMenu::Ninguno && igual(p.ficha, ficha) &&
         p.detalle == DetallePagina::Subtitulo &&
         igual(p.texto, color_nombre(color, Idioma::Es)) && p.jugador == j && p.color == color &&
         !p.paleta && p.flecha_menos == FlechaGiro::Ninguna && p.opciones == jugadores + 1 &&
         p.seleccion == j + 1;
}

// true si p es COLOR, dentro del jugador j (paso 64; en el 62, la página JUGADOR n), con el
// color color: la paleta, su color de valor y los puntos de NOMBRE y COLOR.
static bool es_color(const PaginaMenu &p, int j, int color) {
  return igual(p.rotulo, "COLOR") && p.icono == IconoMenu::Paleta && p.ficha[0] == '\0' &&
         p.detalle == DetallePagina::Valor && igual(p.texto, color_nombre(color, Idioma::Es)) &&
         p.jugador == j && p.color == color && p.paleta && p.paleta_actual == color &&
         p.opciones == JUGADOR_PAGINAS && p.seleccion == JUGADOR_PAGINA_COLOR;
}

// Ya en FORMATO › JUGADORES: entra en el jugador j y pasa a COLOR (paso 64).
static void ir_a_color(GestorPantallas &g, int j) {
  ir_a_jugador(g, j);
  g.atender(TOQUE);
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.pantalla() == Pantalla::Jugador && g.jugador_en_color() && g.nombre_jugador() == j);
}

// En la página JUGADORES de FORMATO la rueda no hace nada; un toque entra en CUÁNTOS, y una
// pulsación larga (no un toque, paso 53) vuelve a FORMATO, en JUGADORES, sin guardar.
static void prueba_colores_entrar_y_salir(const Entrada &salir) {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  COMPROBAR(nada(g.atender(rueda(1))));
  COMPROBAR(nada(g.atender(rueda(-7))));
  COMPROBAR(g.config_en_edicion() == magic_commander());
  COMPROBAR(igual(g.pagina().rotulo, "JUGADORES") && g.pagina().icono == IconoMenu::Jugadores);
  COMPROBAR(g.pagina().detalle == DetallePagina::Circulos && g.pagina().circulos == 4);

  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r));   // sin guardar_config
  COMPROBAR(g.pantalla() == Pantalla::Jugadores);
  COMPROBAR(g.jugador_formato() == -1);
  COMPROBAR(igual(g.pagina().rotulo, "CUÁNTOS") && igual(g.pagina().texto, "4"));
  COMPROBAR(g.pagina().opciones == 5 && g.pagina().seleccion == 0);
  COMPROBAR(g.pagina().seccion == SeccionMenu::Formato);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC);
  COMPROBAR(es_jugador(g.pagina(), 0, 0, 4));
  // En un jugador (paso 64) la rueda no hace nada: su página lleva a otra.
  COMPROBAR(nada(g.atender(rueda(1))));
  COMPROBAR(g.config_en_edicion() == magic_commander());

  r = g.atender(salir);
  COMPROBAR(cambio_con_clic(r));   // sin guardar_config
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  COMPROBAR(igual(g.pagina().rotulo, "JUGADORES"));

  // Al volver a entrar, otra vez en CUÁNTOS aunque se saliera desde otro.
  g.atender(TOQUE);
  g.atender(deslizar(Direccion::Abajo));
  g.atender(deslizar(Direccion::Abajo));
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.jugador_formato() == 2);
  g.atender(salir);
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.jugador_formato() == -1);

  // La pulsación larga en FORMATO (también en JUGADORES) sigue volviendo al menú.
  g.atender(salir);
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  COMPROBAR(g.config() == magic_commander());
}

// CUÁNTOS (paso 62): la rueda cambia el número, con tope; el carrusel se rehace (una página
// por jugador) y se queda en CUÁNTOS. Se guarda al salir de FORMATO, como todo.
static void prueba_jugadores_cuantos() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  ir_a_cuantos(g);
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada && !r.guardar_config);   // 4, el máximo
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC && igual(g.pagina().texto, "3"));
  COMPROBAR(g.pagina().opciones == 4 && g.pagina().seleccion == 0);
  COMPROBAR(g.atender(rueda(-5)).vibracion == DOBLE);
  COMPROBAR(g.config_en_edicion().jugadores == MESA_JUGADORES_MIN && g.pagina().opciones == 3);
  COMPROBAR(nada(g.atender(rueda(0))));
  COMPROBAR(nada(g.atender(TOQUE)));   // página con valor (paso 53)
  COMPROBAR(g.config().jugadores == 4);   // aún no
  g.atender(LARGA);
  COMPROBAR(g.pagina().circulos == 2);
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_config && g.config().jugadores == 2);
}

// Deslizar pasa de un jugador a otro entre los que juegan, con tope (paso 53.4).
static void prueba_colores_deslizar() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  cambiar_jugadores(g, -1);   // 3 jugadores
  COMPROBAR(g.pagina().circulos == 3);
  ir_a_jugador(g, 0);
  COMPROBAR(es_jugador(g.pagina(), 0, 0, 3));
  Reaccion r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == CLIC && g.jugador_formato() == -1);   // a CUÁNTOS
  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada && !r.guardar_config);   // tope
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC);
  COMPROBAR(es_jugador(g.pagina(), 2, 2, 3));   // J3, el último
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE);
  COMPROBAR(g.jugador_formato() == 2);
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(es_jugador(g.pagina(), 1, 1, 3));
  // En horizontal no pasa nada.
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));
  COMPROBAR(g.jugador_formato() == 1);
}

// En COLOR (dentro del jugador, paso 64), la rueda cambia su color, se salta los de los otros
// que juegan y da la vuelta; solo se guarda al salir de FORMATO, y NUEVA PARTIDA sale con ellos.
static void prueba_colores_rueda() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  ir_a_color(g, 0);
  // J1 (AZUL, 0): los otros llevan 1, 2 y 3; +1 va a PLATA (4).
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && !r.guardar_config);
  COMPROBAR(!r.partida_cambiada && !r.luz_cambiada);
  COMPROBAR(g.config_en_edicion().colores[0] == 4);
  COMPROBAR(es_color(g.pagina(), 0, 4));
  COMPROBAR(nada(g.atender(TOQUE)));   // COLOR tiene valor: tocar no hace nada (paso 53)
  COMPROBAR(g.pagina().paleta_ocupado[1] && g.pagina().paleta_ocupado[2] &&
            g.pagina().paleta_ocupado[3] && !g.pagina().paleta_ocupado[4]);
  COMPROBAR(g.config().colores[0] == 0);   // aún no
  // -1 vuelve a AZUL; otro -1 da la vuelta hasta FUCSIA (7).
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().colores[0] == 0);
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().colores[0] == 7);
  COMPROBAR(igual(g.pagina().texto, "FUCSIA"));
  // +1 da la vuelta y vuelve a AZUL; +5 (los 5 que se pueden elegir) deja el mismo.
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().colores[0] == 0);
  COMPROBAR(g.atender(rueda(5)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().colores[0] == 0);
  COMPROBAR(nada(g.atender(rueda(0))));
  // Mantener vuelve a su página de JUGADORES, que ya lo enseña.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && es_jugador(g.pagina(), 0, 0, 4));
  // J2 (ROSA, 1): +1 se salta TURQUESA y VIOLETA (de J3 y J4) y va a PLATA.
  g.atender(deslizar(Direccion::Abajo));
  g.atender(TOQUE);
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(g.config_en_edicion().colores[1] == 4);
  COMPROBAR(es_color(g.pagina(), 1, 4));
  // Nunca coinciden dos que juegan.
  for (int a = 0; a < 4; a++) {
    for (int b = 0; b < a; b++) {
      COMPROBAR(g.config_en_edicion().colores[a] != g.config_en_edicion().colores[b]);
    }
  }

  // Volver a FORMATO no guarda; salir de FORMATO sí, con los colores nuevos.
  g.atender(LARGA);   // a JUGADOR 2
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  COMPROBAR(g.fila_formato() == FilaMagic::GrupoJugadores);
  COMPROBAR(g.pagina().circulo_color[1] == 4);   // la página JUGADORES ya los enseña
  COMPROBAR(g.config().colores[1] == 1);
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.guardar_config);
  COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya && !r.guardar_ajustes);
  COMPROBAR(!r.guardar_nombres);   // los nombres no han cambiado (paso 62)
  COMPROBAR(g.config().colores[0] == 0 && g.config().colores[1] == 4);
  COMPROBAR(g.config().colores[2] == 2 && g.config().colores[3] == 3);
  COMPROBAR(g.config_en_edicion() == g.config());

  // NUEVA PARTIDA sale con ellos.
  g.atender(rueda(-2));
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  r = empezar(g);
  COMPROBAR(r.partida_cambiada && r.guardar_partida_ya && !r.guardar_config);
  COMPROBAR(g.partida().config().colores[1] == 4);
  COMPROBAR(g.partida().config() == g.config());
}

// Entrar y salir de JUGADORES sin cambiar nada, o volviendo al mismo color, no guarda.
static void prueba_colores_sin_cambio() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  ir_a_color(g, 0);
  g.atender(rueda(1));
  g.atender(rueda(-1));   // el mismo de antes
  g.atender(LARGA);       // a JUGADOR 1
  g.atender(LARGA);       // a FORMATO
  const Reaccion r = g.atender(TOQUE);   // en JUGADORES: vuelve a entrar, no sale
  COMPROBAR(g.pantalla() == Pantalla::Jugadores && !r.guardar_config);
  g.atender(LARGA);   // a FORMATO
  const Reaccion s = g.atender(LARGA);
  COMPROBAR(!s.guardar_config && !s.guardar_nombres);   // al menú, sin cambios
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
}

// Con una partida cargada, cambiar los colores de FORMATO no toca los suyos.
static void prueba_colores_con_partida_cargada() {
  GestorPantallas g(juego_magic(), magic_commander());
  Partida guardada = partida_guardada();
  ConfigPartida suya = guardada.config();
  suya.colores[0] = 6;   // LIMA y ARENA, distintos de los de serie
  suya.colores[1] = 5;
  guardada = Partida(juego_magic(), suya);
  g.cargar_partida(guardada);
  ir_a_formato(g);
  COMPROBAR(g.pagina().circulos == 4);   // los de FORMATO (Commander), no los de la partida
  COMPROBAR(g.pagina().circulo_color[0] == 0);
  ir_a_color(g, 0);
  COMPROBAR(es_color(g.pagina(), 0, 0));
  g.atender(rueda(2));   // AZUL → PLATA → ARENA
  COMPROBAR(g.config_en_edicion().colores[0] == 5);
  g.atender(LARGA);   // a JUGADOR 1
  g.atender(LARGA);
  const Reaccion r = g.atender(LARGA);
  COMPROBAR(r.guardar_config && !r.guardar_partida_ya && !r.partida_cambiada);
  COMPROBAR(g.config().colores[0] == 5);
  COMPROBAR(g.partida().config().colores[0] == 6 && g.partida().config().colores[1] == 5);
  COMPROBAR(g.partida_en_curso());
  // CONTINUAR sigue con los suyos.
  g.atender(rueda(-3));
  COMPROBAR(igual(g.pagina().rotulo, "CONTINUAR"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().config().colores[0] == 6);
}

// --- Los nombres de los jugadores (paso 62) ---

// Una medida falsa para la recreativa: 16 px por carácter (en la 14, 106 px: caben 6).
static int s_ancho_falso(const char *t, int) { return 16 * static_cast<int>(std::strlen(t)); }

// Ya en JUGADOR n: entra en él (NOMBRE), escribe n en la recreativa (NUEVO, la última de NOMBRE)
// y toca OK. Devuelve la reacción de OK.
static Reaccion escribir_nombre(GestorPantallas &g, const char *n) {
  COMPROBAR(g.pantalla() == Pantalla::Jugadores && g.jugador_formato() >= 0);
  g.atender(TOQUE);   // dentro del jugador, en NOMBRE
  COMPROBAR(g.pantalla() == Pantalla::Jugador && !g.jugador_en_color());
  g.atender(rueda(20));   // hasta NUEVO, la última (con tope)
  COMPROBAR(g.nombre_opcion() == nullptr);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Escribir && g.escribir().activa() == 0);
  for (int i = 0; n[i] != '\0'; i++) {
    g.atender(rueda(escribir_indice(n[i]) - escribir_indice(' ')));
    g.atender(TOQUE);
  }
  while (!g.escribir().en_ok()) g.atender(TOQUE);
  return g.atender(TOQUE);
}

// NOMBRE (paso 64, dentro del jugador): entrar tocando en JUGADOR n, recorrer sus opciones,
// ponerlas con un toque, pasar a COLOR y volver; la recreativa: letras, OK, REPETIDO, mantener;
// guardar_nombres al salir de FORMATO y los de siempre.
static void prueba_nombres_formato() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.usar_ancho(s_ancho_falso);
  ir_a_formato(g);
  ir_a_jugador(g, 1);
  // Tocar en JUGADOR n entra en él, en NOMBRE (paso 64); sin nombre ni de siempre: SIN NOMBRE
  // y NUEVO, en SIN NOMBRE.
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Jugador && g.nombre_jugador() == 1);
  COMPROBAR(!g.jugador_en_color());
  COMPROBAR(g.nombre_opcion() != nullptr && g.nombre_opcion()[0] == '\0');
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "NOMBRE") && igual(p.texto, "SIN NOMBRE") && p.icono == IconoMenu::Lapiz);
  COMPROBAR(p.detalle == DetallePagina::Nombre && p.jugador == 1 && p.color == 1);
  COMPROBAR(p.opciones == JUGADOR_PAGINAS && p.seleccion == JUGADOR_PAGINA_NOMBRE);
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);   // la primera
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && g.nombre_opcion() == nullptr);
  COMPROBAR(igual(g.pagina().texto, "NUEVO"));
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);    // la última
  // Deslizar pasa a COLOR (y lo elegido sin poner se olvida: al volver, SIN NOMBRE), con tope.
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC && g.jugador_en_color());
  COMPROBAR(es_color(g.pagina(), 1, 1));
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE);
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC && !g.jugador_en_color());
  COMPROBAR(g.nombre_opcion() != nullptr && g.nombre_opcion()[0] == '\0');
  // Mantener vuelve a JUGADOR 2 sin cambiar nada.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Jugadores && g.jugador_formato() == 1);
  COMPROBAR(g.config_en_edicion() == magic_commander());

  // La recreativa: ANA para J2. OK vuelve a NOMBRE, ya con ANA.
  r = escribir_nombre(g, "ANA");
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Jugador && !g.jugador_en_color());
  COMPROBAR(g.nombre_jugador() == 1 && igual(g.config_en_edicion().nombres[1], "ANA"));
  COMPROBAR(igual(g.nombre_opcion(), "ANA") && igual(g.pagina().texto, "ANA"));
  COMPROBAR(nombres_recientes_cuantos(g.recientes()) == 1);
  COMPROBAR(igual(g.config().nombres[1], ""));   // aún no: al salir de FORMATO
  g.atender(LARGA);
  COMPROBAR(g.jugador_formato() == 1 && igual(g.pagina().rotulo, "ANA"));   // ya se llama así
  COMPROBAR(igual(g.pagina().ficha, "A"));

  // J1 no puede llamarse ANA: en NOMBRE no se le ofrece y la recreativa avisa.
  g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(g.jugador_formato() == 0);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Jugador && g.nombre_opcion()[0] == '\0');   // SIN NOMBRE
  g.atender(rueda(-5));
  COMPROBAR(g.nombre_opcion()[0] == '\0');   // no está ANA: SIN NOMBRE es la primera
  g.atender(LARGA);
  r = escribir_nombre(g, "ANA");
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada && g.pantalla() == Pantalla::Escribir);
  COMPROBAR(g.nombre_repetido() && igual(g.pagina().aviso, "REPETIDO"));
  // Mantener vuelve a la casilla anterior (sin borrar), y el aviso se va.
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && g.escribir().activa() == NOMBRE_LETRAS_MAX - 1);
  COMPROBAR(!g.nombre_repetido() && igual(g.pagina().aviso, ""));
  COMPROBAR(igual(g.escribir().casillas(), "ANA    "));
  for (int i = 0; i < NOMBRE_LETRAS_MAX - 1; i++) g.atender(LARGA);
  COMPROBAR(g.escribir().activa() == 0);
  r = g.atender(LARGA);   // desde la primera, a NOMBRE
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Jugador && !g.jugador_en_color());
  g.atender(LARGA);
  COMPROBAR(igual(g.config_en_edicion().nombres[0], ""));

  // La medida: con 6 letras, la séptima se salta todo lo que no sea el espacio (Doble).
  g.atender(TOQUE);
  g.atender(rueda(20));
  g.atender(TOQUE);   // la recreativa
  for (int i = 0; i < 6; i++) {
    g.atender(rueda(1));   // A
    g.atender(TOQUE);
  }
  COMPROBAR(g.escribir().activa() == 6);
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE && g.escribir().casillas()[6] == ' ');
  g.atender(TOQUE);   // a OK
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && igual(g.config_en_edicion().nombres[0], "AAAAAA"));
  COMPROBAR(nombres_recientes_cuantos(g.recientes()) == 2);
  COMPROBAR(igual(g.recientes().n[0], "AAAAAA"));

  // Un nombre de siempre: J3 puede elegir LUIS si se ha escrito antes; vacío en OK = SIN NOMBRE.
  g.atender(LARGA);   // de NOMBRE a JUGADOR 1
  g.atender(deslizar(Direccion::Abajo));
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.jugador_formato() == 2);
  g.atender(TOQUE);
  // Los de siempre: AAAAAA y ANA, pero los llevan J1 y J2: solo SIN NOMBRE y NUEVO.
  COMPROBAR(g.nombre_opcion()[0] == '\0');
  g.atender(rueda(-3));
  COMPROBAR(g.nombre_opcion()[0] == '\0');
  g.atender(LARGA);

  // Al salir de FORMATO: guardar_nombres (y no guardar_config: solo han cambiado los nombres).
  g.atender(LARGA);   // a FORMATO
  r = g.atender(LARGA);   // al menú
  COMPROBAR(r.guardar_nombres && !r.guardar_config);
  COMPROBAR(igual(g.config().nombres[0], "AAAAAA") && igual(g.config().nombres[1], "ANA"));
  // Otra vez sin cambios: nada.
  g.atender(TOQUE);
  r = g.atender(LARGA);
  COMPROBAR(!r.guardar_nombres && !r.guardar_config);

  // NUEVA PARTIDA: la partida lleva los nombres y pide guardarlos (los de siempre, también).
  g.atender(rueda(-2));
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  r = empezar(g);
  COMPROBAR(r.guardar_nombres && r.guardar_partida_ya);
  COMPROBAR(igual(g.partida().config().nombres[0], "AAAAAA"));
  COMPROBAR(igual(g.partida().config().nombres[1], "ANA"));
  COMPROBAR(igual(g.recientes().n[0], "AAAAAA") && igual(g.recientes().n[1], "ANA"));

  // FORMATO no toca los de la partida en curso; REINICIAR los mantiene.
  g.atender(LARGA);       // la pausa
  g.atender(rueda(3));    // SALIR AL MENÚ
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  ir_a_formato(g);
  ir_a_jugador(g, 1);
  g.atender(TOQUE);
  g.atender(rueda(1));   // de ANA a SIN NOMBRE (no hay otros de siempre libres)
  COMPROBAR(g.nombre_opcion() != nullptr && g.nombre_opcion()[0] == '\0');
  r = g.atender(TOQUE);   // se pone y se sigue en NOMBRE
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Jugador && !g.jugador_en_color());
  COMPROBAR(igual(g.config_en_edicion().nombres[1], ""));
  g.atender(LARGA);   // a JUGADOR 2
  g.atender(LARGA);   // a FORMATO
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_nombres && igual(g.config().nombres[1], ""));
  COMPROBAR(igual(g.partida().config().nombres[1], "ANA"));
  g.atender(rueda(-3));   // CONTINUAR
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  g.atender(LARGA);       // la pausa
  g.atender(rueda(5));    // REINICIAR, la última
  r = g.atender(TOQUE);
  COMPROBAR(r.partida_cambiada && igual(g.partida().config().nombres[1], "ANA"));
}

// Con 3 jugadores, J4 lleva el nombre de J1 (no juega); al entrar el J4, se queda sin él.
static void prueba_nombres_al_subir() {
  ConfigPartida c = magic_commander();
  c.jugadores = 3;
  nombre_copiar(c.nombres[0], "ANA");
  nombre_copiar(c.nombres[3], "ANA");
  GestorPantallas g(juego_magic(), c);
  COMPROBAR(igual(g.config().nombres[3], "ANA"));
  ir_a_formato(g);
  cambiar_jugadores(g, 1);
  COMPROBAR(g.config_en_edicion().jugadores == 4 && igual(g.config_en_edicion().nombres[3], ""));
  // Los de siempre los pone el .ino (poner_recientes), y NOMBRE los ofrece.
  NombresRecientes rec;
  nombres_recordar(rec, "LUIS");
  nombres_recordar(rec, "ANA");
  g.poner_recientes(rec);
  ir_a_jugador(g, 3);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Jugador && g.nombre_opcion()[0] == '\0');
  g.atender(rueda(-1));
  COMPROBAR(igual(g.nombre_opcion(), "LUIS"));   // ANA, no: la lleva J1
  g.atender(TOQUE);
  COMPROBAR(igual(g.config_en_edicion().nombres[3], "LUIS") && g.pantalla() == Pantalla::Jugador);
  COMPROBAR(igual(g.nombre_opcion(), "LUIS"));   // ya es el actual: el primero
}

// --- DISPOSITIVO: BRILLO, ATENUAR, APAGAR, BATERÍA e IDIOMA (ajustes de la pantalla) ---

// Del menú recién arrancado (sin partida) a DISPOSITIVO, en BRILLO.
static Reaccion ir_a_ajustes(GestorPantallas &g) {
  g.atender(rueda(3));   // NUEVA PARTIDA, HERRAMIENTAS, FORMATO, DISPOSITIVO
  return g.atender(TOQUE);
}

// Ya en DISPOSITIVO, en BRILLO: desliza hacia abajo hasta la fila f.
static void bajar_hasta(GestorPantallas &g, AjustePantalla f) {
  for (int i = 0; i < static_cast<int>(f); i++) g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_ajustes() == f);
}

// true si p es la página de DISPOSITIVO con ese rótulo, icono y valor.
static bool es_de_ajustes(const PaginaMenu &p, const char *rotulo, IconoMenu icono,
                          const char *valor) {
  return p.seccion == SeccionMenu::Dispositivo && igual(p.rotulo, rotulo) &&
         p.icono == icono && p.detalle == DetallePagina::Valor && igual(p.texto, valor) &&
         p.opciones == AJUSTES_FILAS;
}

static void prueba_ajustes_entrar_y_mover() {
  GestorPantallas g(juego_magic(), magic_commander());
  Reaccion r = ir_a_ajustes(g);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Dispositivo);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Brillo);
  COMPROBAR(g.ajustes_en_edicion() == g.ajustes());
  // BRILLO no lleva valor sino una barra (4 de 5 llenos), con el número en el texto.
  COMPROBAR(g.pagina().seccion == SeccionMenu::Dispositivo);
  COMPROBAR(igual(g.pagina().rotulo, "BRILLO"));
  COMPROBAR(g.pagina().icono == IconoMenu::Sol && g.pagina().opciones == AJUSTES_FILAS);
  COMPROBAR(g.pagina().detalle == DetallePagina::Nivel);
  COMPROBAR(g.pagina().nivel == 4 && g.pagina().niveles == 5);
  COMPROBAR(igual(g.pagina().texto, "4"));
  COMPROBAR(g.pagina().seleccion == 0);

  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Brillo);   // tope (paso 53.4)
  // Elegir una fila no cambia la luz ni pide guardar.
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Atenuar);
  COMPROBAR(es_de_ajustes(g.pagina(), "ATENUAR", IconoMenu::Luna, "30 S"));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(es_de_ajustes(g.pagina(), "APAGAR", IconoMenu::Encendido, "2 MIN"));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Vibracion);   // paso 82.1
  COMPROBAR(es_de_ajustes(g.pagina(), "VIBRACIÓN", IconoMenu::Vibracion, "SÍ"));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Bateria);
  COMPROBAR(es_de_ajustes(g.pagina(), "BATERÍA", IconoMenu::Bateria, "SÍ"));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Idioma);
  COMPROBAR(es_de_ajustes(g.pagina(), "IDIOMA", IconoMenu::BanderaEs, "ESPAÑOL"));
  COMPROBAR(g.pagina().seleccion == AJUSTES_FILAS - 4 && AJUSTES_FILAS == 9);
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Bluetooth);   // paso 77
  COMPROBAR(es_de_ajustes(g.pagina(), "BLUETOOTH", IconoMenu::Bluetooth, "NO"));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Impresora);   // Scrolls, fases 4 y 5
  COMPROBAR(igual(g.pagina().rotulo, "IMPRESORA") && g.pagina().icono == IconoMenu::Impresora &&
            igual(g.pagina().texto, "NINGUNA"));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Version);   // paso 60.1
  COMPROBAR(igual(g.pagina().rotulo, "VERSIÓN") && g.pagina().icono == IconoMenu::Info &&
            g.pagina().opciones == AJUSTES_FILAS);
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Version);   // de la última, tope
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));
  COMPROBAR(g.ajustes_en_edicion() == AjustesPantalla{});

  // Al volver a entrar, otra vez en BRILLO.
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "DISPOSITIVO"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Dispositivo);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Brillo);
}

static void prueba_brillo_rueda() {
  GestorPantallas g(juego_magic(), magic_commander());
  COMPROBAR(g.ajustes() == AjustesPantalla{});   // sin cargar_ajustes(): los de por defecto
  ir_a_ajustes(g);
  COMPROBAR(g.ajustes_en_edicion().brillo == AJUSTES_BRILLO_DEFECTO);
  // La rueda cambia el brillo de 1 en 1, con Doble en los topes (1 y 5).
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(r.luz_cambiada);   // el .ino lo pone ya en la luz
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_config);
  COMPROBAR(!r.guardar_ajustes);   // se guarda al salir, no a cada paso
  COMPROBAR(g.ajustes_en_edicion().brillo == 5);
  COMPROBAR(igual(g.pagina().texto, "5"));
  COMPROBAR(g.pagina().nivel == 5);   // la barra sube con la rueda
  // Aún no se ha aplicado: ajustes() sigue igual hasta salir.
  COMPROBAR(g.ajustes().brillo == AJUSTES_BRILLO_DEFECTO);
  // Contra el tope: Doble y, como no cambia, la luz tampoco.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(!r.luz_cambiada);
  COMPROBAR(g.ajustes_en_edicion().brillo == AJUSTES_BRILLO_MAX);
  // Llegar al otro tope desde lejos: Doble, pero sí ha cambiado (de 5 a 1).
  r = g.atender(rueda(-10));
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.luz_cambiada);
  COMPROBAR(g.ajustes_en_edicion().brillo == AJUSTES_BRILLO_MIN);
  COMPROBAR(igual(g.pagina().texto, "1"));
  COMPROBAR(g.pagina().nivel == 1);   // el mínimo llena un segmento
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(!r.luz_cambiada);
  COMPROBAR(nada(g.atender(rueda(0))));
  r = g.atender(rueda(2));
  COMPROBAR(r.vibracion == CLIC && r.luz_cambiada);
  COMPROBAR(g.ajustes_en_edicion().brillo == 3);
  // La rueda en BRILLO no toca la config, ni los otros ajustes de la pantalla.
  COMPROBAR(g.config_en_edicion() == magic_commander());
  COMPROBAR(g.ajustes_en_edicion().atenuar == AJUSTES_ATENUAR_DEFECTO);
  COMPROBAR(g.ajustes_en_edicion().apagar == AJUSTES_APAGAR_DEFECTO);
}

// Salir sin haber cambiado los ajustes: no se pide guardarlos.
static void prueba_brillo_salir_sin_cambios(const Entrada &salir) {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  g.atender(rueda(-2));
  g.atender(rueda(2));   // vuelve a 4: lo que cuenta es cómo queda
  const Reaccion r = g.atender(salir);
  COMPROBAR(cambio_con_clic(r));   // ni guardar_config ni guardar_ajustes
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "DISPOSITIVO"));   // en la opción de la que se vino
  COMPROBAR(g.ajustes() == AjustesPantalla{});
  COMPROBAR(g.ajustes_en_edicion() == g.ajustes());
}

// Salir con el brillo cambiado: se aplica a ajustes() y se pide guardarlos, sin la config.
static void prueba_brillo_salir_con_cambios(const Entrada &salir) {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  g.atender(rueda(-2));   // brillo 2
  const Reaccion r = g.atender(salir);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada);
  COMPROBAR(r.guardar_ajustes);
  COMPROBAR(!r.guardar_config);   // la config no ha cambiado: no se reescribe
  COMPROBAR(!r.luz_cambiada);     // el brillo ya se puso al girar
  COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(igual(g.pagina().rotulo, "DISPOSITIVO"));
  COMPROBAR(g.ajustes().brillo == 2);
  COMPROBAR(g.ajustes().atenuar == AJUSTES_ATENUAR_DEFECTO);
  COMPROBAR(g.config() == magic_commander());

  // Volver a entrar: se ve el brillo nuevo, y salir sin tocar nada no guarda otra vez.
  g.atender(TOQUE);
  COMPROBAR(g.ajustes_en_edicion().brillo == 2);
  COMPROBAR(igual(g.pagina().texto, "2"));
  COMPROBAR(cambio_con_clic(g.atender(salir)));
}

// DISPOSITIVO y FORMATO van cada uno por su lado: cambiar el brillo no guarda la config,
// ni cambiar la config guarda los ajustes.
static void prueba_ajustes_y_config() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  COMPROBAR(g.atender(rueda(1)).luz_cambiada);   // brillo 5
  Reaccion r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && !r.guardar_config);
  COMPROBAR(g.ajustes().brillo == 5);
  COMPROBAR(g.config() == magic_commander());
  COMPROBAR(g.config_en_edicion() == magic_commander());

  g.atender(rueda(-1));   // FORMATO
  g.atender(TOQUE);       // en JUEGO
  g.atender(deslizar(Direccion::Abajo));   // en MODO (paso 65)
  g.atender(deslizar(Direccion::Abajo));   // en JUGADORES
  cambiar_jugadores(g, -1);   // 3 jugadores
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_config && !r.guardar_ajustes && !r.luz_cambiada);
  COMPROBAR(g.config().jugadores == 3);
  COMPROBAR(g.ajustes().brillo == 5);
  COMPROBAR(g.ajustes_en_edicion() == g.ajustes());
}

// cargar_ajustes(): son los que se ven al entrar, normalizados, y se conservan enteros.
static void prueba_cargar_ajustes() {
  GestorPantallas g(juego_magic(), magic_commander());
  AjustesPantalla a;
  a.brillo = 2;
  a.atenuar = 0;
  a.apagar = 3;
  g.cargar_ajustes(a);
  COMPROBAR(g.ajustes() == a);
  COMPROBAR(g.ajustes_en_edicion() == a);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);   // no cambia de pantalla
  COMPROBAR(g.config() == magic_commander());          // ni la config
  ir_a_ajustes(g);
  COMPROBAR(igual(g.pagina().texto, "2"));
  g.atender(rueda(1));   // brillo 3
  COMPROBAR(g.atender(LARGA).guardar_ajustes);
  // Lo que no se ha tocado (atenuar y apagar) sigue como se cargó.
  COMPROBAR(g.ajustes().brillo == 3);
  COMPROBAR(g.ajustes().atenuar == 0);
  COMPROBAR(g.ajustes().apagar == 3);

  // Fuera de rango se acota, como en ajustes_normalizados.
  a.brillo = 9;
  g.cargar_ajustes(a);
  COMPROBAR(g.ajustes().brillo == AJUSTES_BRILLO_MAX);

  // Con una partida cargada, en cualquier orden: una no pisa a la otra.
  GestorPantallas h(juego_magic(), magic_commander());
  a.brillo = 1;
  h.cargar_ajustes(a);
  h.cargar_partida(partida_guardada());
  COMPROBAR(h.ajustes().brillo == 1);
  COMPROBAR(es_la_guardada(h));
}

// El idioma (paso 34): el de los ajustes en edición, español de serie. Con inglés, todas
// las páginas de pagina() salen en inglés (la de cada pantalla la prueba
// prueba_pagina_menu); lo que hace cada entrada no cambia.
static void prueba_idioma() {
  GestorPantallas g(juego_magic(), magic_commander());
  COMPROBAR(g.idioma() == Idioma::Es);
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  AjustesPantalla a;
  a.idioma = Idioma::En;
  g.cargar_ajustes(a);
  COMPROBAR(g.idioma() == Idioma::En);
  COMPROBAR(g.ajustes_en_edicion().idioma == Idioma::En);
  PaginaMenu p = g.pagina();
  // La interfaz en inglés (paso 82.2: PERSONALIZADO es de la placa, "CUSTOM").
  COMPROBAR(igual(p.rotulo, "NEW GAME") && igual(p.texto2, "CUSTOM"));
  COMPROBAR(p == pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, g.config(),
                                  Carrusel(4, 0),
                                  Idioma::En));

  // HERRAMIENTAS.
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "TOOLS") && igual(g.pagina().texto, "DICE AND DRAWS"));
  g.atender(TOQUE);
  COMPROBAR(igual(g.pagina().rotulo, "DICE") && igual(g.pagina().texto, "D20"));
  // Las pantallas de tirada (textos_tirada(), paso 34.5).
  g.atender(TOQUE);   // DADO
  COMPROBAR(g.pantalla() == Pantalla::Dado);
  COMPROBAR(igual(g.textos_tirada().titulo, "D20") &&
            igual(g.textos_tirada().pie, "TAP TO ROLL"));
  g.atender(LARGA);      // a HERRAMIENTAS, en DADO
  g.atender(rueda(1));   // MONEDA
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Moneda);
  COMPROBAR(igual(g.textos_tirada().titulo, "COIN") &&
            igual(g.textos_tirada().pie, "TAP TO FLIP"));
  g.atender(LARGA);   // a HERRAMIENTAS, en MONEDA
  g.atender(LARGA);   // al menú, en HERRAMIENTAS

  // FORMATO y COLORES: los círculos con "P1".."P4" y COLOR P1.
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "FORMAT") && igual(g.pagina().texto, "PLAYERS AND LIFE"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  COMPROBAR(igual(g.pagina().rotulo, "GAME"));
  COMPROBAR(g.pagina().detalle == DetallePagina::Nombre);
  g.atender(deslizar(Direccion::Abajo));
  // MODE (paso 65): el rótulo, en inglés; el nombre, el del juego (en español).
  COMPROBAR(igual(g.pagina().rotulo, "MODE") && igual(g.pagina().texto, "CUSTOM"));   // sin impuesto
  g.atender(deslizar(Direccion::Abajo));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "PLAYERS") && p.circulos == 4);
  COMPROBAR(igual(p.circulo_rotulo[0], "P1") && igual(p.circulo_rotulo[3], "P4"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Jugadores);
  COMPROBAR(igual(g.pagina().rotulo, "HOW MANY") && igual(g.pagina().texto, "4"));
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(igual(g.pagina().rotulo, "PLAYER 1") && igual(g.pagina().texto, "BLUE"));
  g.atender(LARGA);   // a FORMATO
  g.atender(LARGA);   // al menú, en FORMATO
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);

  // DISPOSITIVO: el idioma se conserva al entrar y al salir (sin cambios, no se guarda).
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "DEVICE"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Dispositivo);
  COMPROBAR(igual(g.pagina().rotulo, "BRIGHTNESS"));
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(igual(g.pagina().rotulo, "DIM") && igual(g.pagina().texto, "30 S"));
  COMPROBAR(!g.atender(LARGA).guardar_ajustes);
  COMPROBAR(g.idioma() == Idioma::En && g.ajustes().idioma == Idioma::En);

  // IDIOMA (paso 34.7), la última página de DISPOSITIVO: la rueda cambia el idioma, que se
  // ve al momento (pagina() ya sale en el nuevo), con tope (Doble) en los extremos, y se
  // guarda al salir.
  GestorPantallas k(juego_magic(), magic_commander());
  ir_a_ajustes(k);
  bajar_hasta(k, AjustePantalla::Idioma);
  PaginaMenu q = k.pagina();
  COMPROBAR(igual(q.rotulo, "IDIOMA") && igual(q.texto, "ESPAÑOL") &&
            q.icono == IconoMenu::BanderaEs && q.detalle == DetallePagina::Valor);
  COMPROBAR(q.opciones == AJUSTES_FILAS && q.seleccion == AJUSTES_FILAS - 4);
  COMPROBAR(k.atender(rueda(-1)).vibracion == Vibracion::Doble);   // tope: ya es el primero
  Reaccion rk = k.atender(rueda(1));
  COMPROBAR(rk.vibracion == Vibracion::Clic && !rk.guardar_ajustes && !rk.luz_cambiada);
  COMPROBAR(k.idioma() == Idioma::En && k.ajustes().idioma == Idioma::Es);   // en edición
  q = k.pagina();
  COMPROBAR(igual(q.rotulo, "LANGUAGE") && igual(q.texto, "ENGLISH") &&
            q.icono == IconoMenu::BanderaEn);
  COMPROBAR(k.atender(rueda(1)).vibracion == Vibracion::Doble);   // tope: el último
  k.atender(deslizar(Direccion::Arriba));   // BATERÍA, ya en inglés
  COMPROBAR(igual(k.pagina().rotulo, "BATTERY") && igual(k.pagina().texto, "YES"));
  rk = k.atender(LARGA);   // sale y lo guarda
  COMPROBAR(rk.guardar_ajustes && k.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(k.ajustes().idioma == Idioma::En && k.idioma() == Idioma::En);
  COMPROBAR(igual(k.pagina().rotulo, "DEVICE") && igual(k.pagina().texto, "SCREEN & LANGUAGE"));
  // Y de vuelta a español, igual.
  k.atender(TOQUE);
  bajar_hasta(k, AjustePantalla::Idioma);
  k.atender(rueda(-1));
  COMPROBAR(igual(k.pagina().rotulo, "IDIOMA") && igual(k.pagina().texto, "ESPAÑOL"));
  COMPROBAR(k.atender(LARGA).guardar_ajustes && k.ajustes().idioma == Idioma::Es);

  // La pausa.
  GestorPantallas h(juego_magic(), magic_commander());
  h.cargar_ajustes(a);
  empezar_a_medias(h);
  h.atender(LARGA);
  h.atender(rueda(4));   // DESCARTAR
  COMPROBAR(h.pantalla() == Pantalla::Pausa);
  COMPROBAR(igual(h.pagina().rotulo, "DISCARD") && igual(h.pagina().texto, "GAME IS DELETED"));

  // Volver a español lo cambia todo al momento.
  a.idioma = Idioma::Es;
  h.cargar_ajustes(a);
  COMPROBAR(igual(h.pagina().rotulo, "DESCARTAR") && igual(h.pagina().texto, "SE BORRA"));
}

// Los ajustes de la pantalla no tocan la partida en curso ni la de NUEVA PARTIDA.
static void prueba_brillo_no_toca_la_partida() {
  // Con una partida a medias: cambiar el brillo y CONTINUAR, la misma partida.
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);      // al menú, en CONTINUAR
  g.atender(rueda(4));   // DISPOSITIVO
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Dispositivo);
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Brillo);
  Reaccion r = g.atender(rueda(-3));   // brillo 1
  COMPROBAR(r.luz_cambiada && !r.partida_cambiada && !r.guardar_partida_ya);
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && !r.guardar_config);
  COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(sigue_a_medias(g));
  g.atender(rueda(-4));   // CONTINUAR
  COMPROBAR(igual(g.pagina().rotulo, "CONTINUAR"));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(sigue_a_medias(g));

  // Sin partida: NUEVA PARTIDA empieza con la config de siempre (Commander).
  GestorPantallas n(juego_magic(), magic_commander());
  ir_a_ajustes(n);
  n.atender(rueda(1));
  COMPROBAR(n.atender(LARGA).guardar_ajustes);
  n.atender(rueda(-3));   // NUEVA PARTIDA
  COMPROBAR(igual(n.pagina().rotulo, "NUEVA PARTIDA"));
  r = empezar(n);
  COMPROBAR(r.partida_cambiada && r.guardar_partida_ya);
  COMPROBAR(!r.guardar_ajustes && !r.luz_cambiada && !r.guardar_config);
  COMPROBAR(n.partida().config() == magic_commander());
  COMPROBAR(n.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(n.ajustes().brillo == 5);
}

// ATENUAR: la rueda salta de opción en opción (15 S, 30 S, 1 MIN, NUNCA), con Doble en
// los dos extremos, y nunca pide cambiar la luz: no hay vista previa del tiempo.
static void prueba_atenuar_rueda() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  bajar_hasta(g, AjustePantalla::Atenuar);
  COMPROBAR(g.ajustes_en_edicion().atenuar == AJUSTES_ATENUAR_DEFECTO);   // 30 S
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.luz_cambiada);   // solo el brillo tiene vista previa
  COMPROBAR(!r.guardar_ajustes && !r.guardar_config && !r.pantalla_cambiada);
  COMPROBAR(g.ajustes_en_edicion().atenuar == 2);
  COMPROBAR(igual(g.pagina().texto, "1 MIN"));
  COMPROBAR(g.ajustes().atenuar == AJUSTES_ATENUAR_DEFECTO);   // aún sin aplicar
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada);
  COMPROBAR(igual(g.pagina().texto, "NUNCA"));
  // NUNCA es el último (el de más tiempo): más allá, tope.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada);
  COMPROBAR(g.ajustes_en_edicion().atenuar == AJUSTES_ATENUAR_OPCIONES - 1);
  // Al otro extremo de golpe: Doble, pero ha llegado a 15 S.
  r = g.atender(rueda(-10));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada);
  COMPROBAR(g.ajustes_en_edicion().atenuar == 0);
  COMPROBAR(igual(g.pagina().texto, "15 S"));
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada);
  COMPROBAR(nada(g.atender(rueda(0))));
  // No toca nada más: ni el brillo, ni APAGAR, ni la config.
  COMPROBAR(g.ajustes_en_edicion().brillo == AJUSTES_BRILLO_DEFECTO);
  COMPROBAR(g.ajustes_en_edicion().apagar == AJUSTES_APAGAR_DEFECTO);
  COMPROBAR(g.config_en_edicion() == magic_commander());

  // Al salir se guarda (cambió de 30 S a 15 S), sin la config ni la luz.
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && !r.guardar_config && !r.luz_cambiada);
  COMPROBAR(g.ajustes().atenuar == 0);
  COMPROBAR(g.ajustes().apagar == AJUSTES_APAGAR_DEFECTO);
}

// APAGAR, igual: 1 MIN, 2 MIN, 5 MIN, 10 MIN, NUNCA.
static void prueba_apagar_rueda() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  bajar_hasta(g, AjustePantalla::Apagar);
  COMPROBAR(g.ajustes_en_edicion().apagar == AJUSTES_APAGAR_DEFECTO);   // 2 MIN
  Reaccion r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada);
  COMPROBAR(igual(g.pagina().texto, "1 MIN"));
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada);   // 1 MIN es el primero
  COMPROBAR(g.ajustes_en_edicion().apagar == 0);
  r = g.atender(rueda(3));
  COMPROBAR(r.vibracion == CLIC && !r.luz_cambiada);
  COMPROBAR(igual(g.pagina().texto, "10 MIN"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(igual(g.pagina().texto, "NUNCA"));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada);
  COMPROBAR(g.ajustes_en_edicion().apagar == AJUSTES_APAGAR_OPCIONES - 1);

  // Cambiar y deshacer: al salir no se guarda nada.
  r = g.atender(rueda(-3));   // de NUNCA a 2 MIN, como estaba
  COMPROBAR(r.vibracion == CLIC);
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));   // ni guardar_config ni guardar_ajustes
  COMPROBAR(g.ajustes() == AjustesPantalla{});

  // Con cambio, sí; y al volver a entrar se ve el nuevo.
  g.atender(TOQUE);
  bajar_hasta(g, AjustePantalla::Apagar);
  g.atender(rueda(2));   // 10 MIN
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && !r.guardar_config && !r.luz_cambiada);
  COMPROBAR(g.ajustes().apagar == 3);
  g.atender(TOQUE);
  bajar_hasta(g, AjustePantalla::Apagar);
  COMPROBAR(igual(g.pagina().texto, "10 MIN"));
}

// BATERÍA (si se ve el % de la batería): un sí/no como VENENO, sin vista previa en la luz.
// El % sí se ve al girar, pero eso lo hace el .ino con ajustes_en_edicion(): el gestor
// no pide nada.
static void prueba_bateria_rueda() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  bajar_hasta(g, AjustePantalla::Bateria);
  COMPROBAR(g.ajustes_en_edicion().bateria_porcentaje == true);   // SÍ por defecto
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada);   // ya en SÍ
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.luz_cambiada);
  COMPROBAR(!r.guardar_ajustes && !r.guardar_config && !r.pantalla_cambiada);
  COMPROBAR(g.ajustes_en_edicion().bateria_porcentaje == false);
  COMPROBAR(igual(g.pagina().texto, "NO"));
  COMPROBAR(g.ajustes().bateria_porcentaje == true);   // aún sin aplicar
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE && !r.luz_cambiada);
  // No toca nada más.
  COMPROBAR(g.ajustes_en_edicion().brillo == AJUSTES_BRILLO_DEFECTO);
  COMPROBAR(g.ajustes_en_edicion().atenuar == AJUSTES_ATENUAR_DEFECTO);
  COMPROBAR(g.ajustes_en_edicion().apagar == AJUSTES_APAGAR_DEFECTO);
  COMPROBAR(g.config_en_edicion() == magic_commander());

  // Al salir se guarda, sin la config.
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && !r.guardar_config && !r.luz_cambiada);
  COMPROBAR(g.ajustes().bateria_porcentaje == false);

  // Al volver a entrar se ve NO; cambiar y deshacer no guarda nada.
  g.atender(TOQUE);
  bajar_hasta(g, AjustePantalla::Bateria);
  COMPROBAR(igual(g.pagina().texto, "NO"));
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);   // SÍ
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC);  // NO otra vez
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r));   // ni guardar_config ni guardar_ajustes
  COMPROBAR(g.ajustes().bateria_porcentaje == false);
}

// ATENUAR no menor que APAGAR (1 MIN y 1 MIN) se puede elegir: el gestor no limita las
// combinaciones (la inactividad apaga sin atenuar, ver menu.h). Y todo junto: brillo y
// tiempos en la misma visita se guardan de una vez, y luz_cambiada solo sale al girar
// BRILLO.
static void prueba_tiempos_juntos() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  COMPROBAR(g.atender(rueda(-1)).luz_cambiada);   // brillo 3
  g.atender(deslizar(Direccion::Abajo));          // ATENUAR
  COMPROBAR(!g.atender(rueda(1)).luz_cambiada);   // 1 MIN
  g.atender(deslizar(Direccion::Abajo));          // APAGAR
  COMPROBAR(!g.atender(rueda(-1)).luz_cambiada);  // 1 MIN
  COMPROBAR(igual(g.pagina().texto, "1 MIN"));
  const Reaccion r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && !r.guardar_config && !r.luz_cambiada);
  COMPROBAR(g.ajustes().brillo == 3);
  COMPROBAR(g.ajustes().atenuar == 2);
  COMPROBAR(g.ajustes().apagar == 0);
  // Los tiempos que pasará el .ino a la inactividad: iguales, así que apaga sin atenuar.
  const TiemposPantalla t = ajustes_tiempos(g.ajustes());
  COMPROBAR(t.atenuar_ms == 60000 && t.apagar_ms == 60000);

  // Solo un tiempo.
  g.atender(TOQUE);
  bajar_hasta(g, AjustePantalla::Atenuar);
  g.atender(rueda(5));   // NUNCA (con tope)
  const Reaccion solo_ajustes = g.atender(LARGA);
  COMPROBAR(solo_ajustes.guardar_ajustes && !solo_ajustes.guardar_config);
  COMPROBAR(g.ajustes().atenuar == AJUSTES_ATENUAR_OPCIONES - 1);
  COMPROBAR(g.ajustes().brillo == 3 && g.ajustes().apagar == 0);
}

// pagina() sigue a la rueda en el menú principal: sin partida en curso (4 opciones) y
// con ella (5, con CONTINUAR). El resumen de NUEVA PARTIDA es el de config().
static void prueba_pagina_menu_principal() {
  GestorPantallas g(juego_magic(), magic_commander());
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "NUEVA PARTIDA"));
  COMPROBAR(p.seccion == SeccionMenu::NuevaPartida && p.icono == IconoMenu::Mas);
  COMPROBAR(igual(p.texto2, "PERSONALIZADO"));   // paso 82.2: el modo (sin IMPUESTO, ninguno)
  COMPROBAR(p.opciones == 4 && p.seleccion == 0);
  g.atender(rueda(1));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "HERRAMIENTAS") && igual(p.texto, "DADOS Y SORTEOS"));
  COMPROBAR(p.seleccion == 1);
  g.atender(deslizar(Direccion::Abajo));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "FORMATO") && igual(p.texto, "JUGADORES Y VIDAS"));
  COMPROBAR(p.seccion == SeccionMenu::Formato && p.icono == IconoMenu::Cartas);
  COMPROBAR(p.opciones == 4 && p.seleccion == 2);
  g.atender(deslizar(Direccion::Abajo));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "DISPOSITIVO") && igual(p.texto, "PANTALLA E IDIOMA"));
  COMPROBAR(p.seccion == SeccionMenu::Dispositivo && p.icono == IconoMenu::Deslizadores);
  COMPROBAR(p.opciones == 4 && p.seleccion == 3);

  // Tras cambiar la config en FORMATO, el resumen de NUEVA PARTIDA es el de la nueva.
  g.atender(rueda(-1));
  g.atender(TOQUE);   // FORMATO, en JUEGO
  g.atender(deslizar(Direccion::Abajo));   // MODO (paso 65)
  g.atender(deslizar(Direccion::Abajo));
  configurar_duelo(g);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().texto, "JUGADORES Y VIDAS"));   // FORMATO no cambia
  g.atender(rueda(-2));
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
  COMPROBAR(igual(g.pagina().texto2, "ESTANDAR"));

  // Con una partida a medias sale CONTINUAR, y NUEVA PARTIDA sigue elegida.
  empezar(g);
  g.atender(LARGA);   // pausa
  g.atender(rueda(3));
  g.atender(TOQUE);   // SALIR AL MENÚ, en CONTINUAR
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "CONTINUAR") && igual(p.texto, "PARTIDA A MEDIAS"));
  COMPROBAR(p.seccion == SeccionMenu::Continuar && p.icono == IconoMenu::Play);
  COMPROBAR(p.opciones == 5 && p.seleccion == 0);
  g.atender(rueda(1));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "NUEVA PARTIDA") && p.seleccion == 1);
  COMPROBAR(p == pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, g.config(),
                                  Carrusel(5, 1), Idioma::Es));
  // En la partida no hay página propia: la del menú principal, a donde se vuelve.
  g.atender(rueda(-1));
  g.atender(TOQUE);   // CONTINUAR
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(igual(g.pagina().rotulo, "CONTINUAR"));
}

// pagina() sigue a la rueda en HERRAMIENTAS, y la de DADO dice el dado elegido.
static void prueba_pagina_herramientas() {
  GestorPantallas g = en_herramientas();
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "DADO") && igual(p.texto, "D20"));
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && p.icono == IconoMenu::D6);
  COMPROBAR(p.opciones == 4 && p.seleccion == 0);
  g.atender(rueda(1));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "MONEDA") && igual(p.texto, "CARA O CRUZ"));
  COMPROBAR(p.icono == IconoMenu::Moneda && p.seleccion == 1);
  g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(g.pagina().seleccion == 0);

  // Se cambia de dado y se vuelve: el subtítulo es el nuevo.
  g.atender(TOQUE);        // DADO
  g.atender(rueda(-2));    // D12, D10
  g.atender(LARGA);        // Herramientas, en DADO
  COMPROBAR(g.pantalla() == Pantalla::Herramientas);
  COMPROBAR(igual(g.pagina().texto, "D10"));

  // Al volver al menú, la de HERRAMIENTAS.
  g.atender(LARGA);
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "HERRAMIENTAS") && p.seccion == SeccionMenu::Herramientas);
}

// pagina() sigue a la rueda en la pausa (verde, 4 puntos) y vuelve a SEGUIR al abrirla.
static void prueba_pagina_pausa() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.atender(LARGA);
  PaginaMenu p = g.pagina();
  COMPROBAR(p.seccion == SeccionMenu::Continuar && p.icono == IconoMenu::Play);
  COMPROBAR(igual(p.rotulo, "SEGUIR") && igual(p.texto, "A LA PARTIDA"));
  COMPROBAR(p.detalle == DetallePagina::Subtitulo);
  COMPROBAR(p.opciones == 6 && p.seleccion == 0);
  // 0.56.1: SEGUIR, SALIR AL MENÚ, DESCARTAR y, al final, REINICIAR; desde el paso 60, HISTORIAL
  // (sin historial, "SIN CAMBIOS") y desde el 72.6, CONTADORES delante, con el icono y la sección
  // de FORMATO › CONTADORES y el subtítulo de esta partida.
  g.atender(rueda(1));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "CONTADORES") && igual(p.texto, "EN ESTA PARTIDA"));
  COMPROBAR(p.icono == IconoMenu::Contadores && p.seccion == SeccionMenu::Formato && p.seleccion == 1);
  COMPROBAR(p.detalle == DetallePagina::Subtitulo);
  g.atender(rueda(1));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "HISTORIAL") && igual(p.texto, "SIN CAMBIOS"));
  COMPROBAR(p.icono == IconoMenu::Lista && p.seleccion == 2);
  g.atender(rueda(1));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "SALIR AL MENÚ") && igual(p.texto, "SE GUARDA"));
  COMPROBAR(p.icono == IconoMenu::Casa && p.seleccion == 3);
  COMPROBAR(p.seccion == SeccionMenu::Continuar);
  g.atender(deslizar(Direccion::Abajo));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "DESCARTAR") && igual(p.texto, "SE BORRA"));
  COMPROBAR(p.icono == IconoMenu::Papelera && p.seleccion == 4);
  COMPROBAR(p.seccion == SeccionMenu::Continuar);
  g.atender(rueda(1));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "REINICIAR") && igual(p.texto, "DESDE CERO"));
  COMPROBAR(p.icono == IconoMenu::Reiniciar && p.seleccion == 5);
  g.atender(rueda(1));   // con tope: sigue en REINICIAR
  COMPROBAR(g.pagina().seleccion == 5 && igual(g.pagina().rotulo, "REINICIAR"));
  g.atender(rueda(-2));  // y vuelve a SALIR AL MENÚ
  COMPROBAR(g.pagina().seleccion == 3);

  // Lo que dice "SE GUARDA": salir pide guardarla y el menú la ofrece (CONTINUAR).
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.guardar_partida_ya);
  COMPROBAR(igual(g.pagina().rotulo, "CONTINUAR"));

  // Al volver a abrirla, otra vez en SEGUIR.
  g.atender(TOQUE);   // CONTINUAR
  g.atender(LARGA);
  COMPROBAR(igual(g.pagina().rotulo, "SEGUIR") && g.pagina().seleccion == 0);
}

// --- Fin de la partida ---

// Un duelo recién empezado (Estándar: 2 jugadores a 20 vidas), en J1 VIDAS.
static GestorPantallas duelo() {
  GestorPantallas g(juego_magic(), magic_estandar());
  empezar(g);
  return g;
}

// true si p es la página del fin con ese rótulo, icono, subtítulo y colores (jugador; con
// -1, la sección Neutro).
static bool es_de_fin(const PaginaMenu &p, const char *rotulo, IconoMenu icono,
                      const char *subtitulo, int jugador) {
  return igual(p.rotulo, rotulo) && p.icono == icono && igual(p.texto, subtitulo) &&
         p.detalle == DetallePagina::Subtitulo && p.jugador == jugador &&
         p.seccion == SeccionMenu::Neutro && p.opciones == 5;
}

// Gira la rueda pasos (el giro que deja la partida acabada) y, como el .ino al acabar
// la espera, confirma el fin; luego, como el .ino FIN_BLOQUEO_MS después, lo desbloquea
// (si no ha llegado al fin, no hace nada). Devuelve la reacción de confirmar_fin().
static Reaccion acabar(GestorPantallas &g, int pasos) {
  g.atender(rueda(pasos));
  const Reaccion r = g.confirmar_fin();
  g.desbloquear_fin();
  return r;
}

// A 2, uno a 0 vidas: gana el otro. El giro solo empieza la espera (sigue en la partida,
// con el Doble del letal); confirmar_fin() salta al fin con la vibración larga.
static void prueba_fin_gana() {
  GestorPantallas g = duelo();
  Reaccion r = g.atender(rueda(-19));
  COMPROBAR(g.pantalla() == Pantalla::Partida && !r.pantalla_cambiada);
  COMPROBAR(!r.fin_pendiente && !g.fin_pendiente());
  r = g.atender(rueda(-1));   // J1 a 0
  COMPROBAR(r.suma == ResultadoSuma::Letal);
  COMPROBAR(r.vibracion == DOBLE);       // la del letal: el fin vibra después
  COMPROBAR(!r.pantalla_cambiada);
  COMPROBAR(r.partida_cambiada);
  COMPROBAR(r.fin_pendiente && !r.fin_cancelado);
  COMPROBAR(!r.guardar_partida_ya);
  COMPROBAR(g.fin_pendiente());
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 0);

  // Acaba la espera: al fin.
  r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB);
  COMPROBAR(r.pantalla_cambiada);
  COMPROBAR(!r.partida_cambiada);
  COMPROBAR(r.guardar_partida_ya);       // por si se apaga aquí
  COMPROBAR(!r.borrar_partida);
  COMPROBAR(!r.fin_pendiente && !r.fin_cancelado);
  COMPROBAR(!g.fin_pendiente());
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(g.partida_en_curso());       // aún no se ha terminado
  // Una segunda confirmación no hace nada.
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  // Llega bloqueado; el .ino lo desbloquea FIN_BLOQUEO_MS después (prueba_fin_bloqueo).
  COMPROBAR(g.fin_bloqueado());
  g.desbloquear_fin();
  COMPROBAR(!g.fin_bloqueado());
  // En RESULTADO, en los colores de J2.
  PaginaMenu p = g.pagina();
  COMPROBAR(es_de_fin(p, "JUGADOR 2", IconoMenu::Corona, "GANA LA PARTIDA", 1));
  COMPROBAR(p.seleccion == 0);
  COMPROBAR(igual(anterior(g).rotulo, ""));   // con tope (paso 36)
  COMPROBAR(igual(siguiente(g).rotulo, "HISTORIAL"));   // paso 60

  // Atrás desde RESULTADO: tope, Doble y quieto.
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada && g.pagina().seleccion == 0);
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == DOBLE);
  COMPROBAR(g.pagina().seleccion == 0);
  // Se mueve como cualquier carrusel, todas en los colores del ganador.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada);
  COMPROBAR(es_de_fin(g.pagina(), "HISTORIAL", IconoMenu::Lista, "SIN CAMBIOS", 1));
  g.atender(rueda(1));
  COMPROBAR(es_de_fin(g.pagina(), "REINICIAR", IconoMenu::Reiniciar, "DESDE CERO", 1));
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(es_de_fin(g.pagina(), "TERMINAR", IconoMenu::Casa, "VOLVER AL MENÚ", 1));
  g.atender(rueda(1));
  COMPROBAR(es_de_fin(g.pagina(), "CORREGIR", IconoMenu::Atras, "SEGUIR JUGANDO", 1));
  COMPROBAR(g.pagina().seleccion == 4);
  COMPROBAR(igual(siguiente(g).rotulo, ""));   // la última
  r = g.atender(rueda(1));   // adelante desde CORREGIR: tope
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada && g.pagina().seleccion == 4);
  r = g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(r.vibracion == DOBLE && g.pagina().seleccion == 4);
  r = g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(r.vibracion == CLIC && g.pagina().seleccion == 3);
  COMPROBAR(nada(g.atender(deslizar(Direccion::Izquierda))));
  COMPROBAR(nada(g.atender(rueda(0))));
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 0);   // la rueda ya no toca la partida
}

// En RESULTADO, un toque hace lo mismo que TERMINAR (paso 36): se borra y al menú en NUEVA
// PARTIDA, sin partida, con Clic. La pulsación larga, en cualquier página, es CORREGIR
// (paso 53.3): vuelve a la partida, en la misma celda, sin terminar ni borrar nada.
static void prueba_fin_toque_y_larga() {
  {
    GestorPantallas g = duelo();
    acabar(g, -20);
    COMPROBAR(g.pantalla() == Pantalla::FinPartida && g.pagina().seleccion == 0);
    const Reaccion r = g.atender(TOQUE);
    COMPROBAR(r.vibracion == CLIC);
    COMPROBAR(r.pantalla_cambiada && r.borrar_partida);
    COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya);
    COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
    COMPROBAR(!g.partida_en_curso());
    COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA") && g.pagina().opciones == 4);
  }
  // La larga en RESULTADO, REINICIAR, TERMINAR y CORREGIR: CORREGIR.
  for (int i = 0; i < 4; i++) {
    GestorPantallas g = duelo();
    ir_a(g, 1, MAGIC_VIDAS);   // J2: la celda tiene que conservarse
    ir_a(g, 0, MAGIC_VIDAS);
    acabar(g, -20);
    COMPROBAR(g.pantalla() == Pantalla::FinPartida);
    g.atender(rueda(i));
    COMPROBAR(g.pagina().seleccion == i);
    const Reaccion r = g.atender(LARGA);
    COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada);
    COMPROBAR(!r.borrar_partida && !r.partida_cambiada && !r.guardar_partida_ya);
    COMPROBAR(g.pantalla() == Pantalla::Partida && g.partida_en_curso());
    COMPROBAR(g.navegacion().jugador() == 0);
    COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 0);   // la partida, igual
    // Y como CORREGIR: seguir con el mismo resultado no vuelve a esperar.
    COMPROBAR(!g.atender(rueda(0)).fin_pendiente);
  }
}

// Al llegar al fin está bloqueado (fin_bloqueado()): ninguna entrada hace nada hasta
// desbloquear_fin() (el .ino, FIN_BLOQUEO_MS después). Fuera del fin, desbloquear_fin()
// no hace nada.
static void prueba_fin_bloqueo() {
  COMPROBAR(FIN_BLOQUEO_MS == 1200);
  COMPROBAR(FIN_BLOQUEO_MS > 1000);   // más que la pulsación larga de lvgl_puerto
  GestorPantallas g = duelo();
  COMPROBAR(!g.fin_bloqueado());
  g.atender(rueda(-20));
  COMPROBAR(!g.fin_bloqueado());   // la espera no bloquea: aún en la partida
  const Reaccion llegar = g.confirmar_fin();
  COMPROBAR(llegar.pantalla_cambiada && g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(g.fin_bloqueado());
  // Bloqueado: nada hace nada, tampoco en RESULTADO (que terminaría la partida).
  COMPROBAR(nada(g.atender(TOQUE)));
  COMPROBAR(nada(g.atender(LARGA)));
  COMPROBAR(nada(g.atender(rueda(1))));
  COMPROBAR(nada(g.atender(rueda(-1))));
  const Direccion direcciones[] = {Direccion::Arriba, Direccion::Abajo,
                                   Direccion::Izquierda, Direccion::Derecha};
  for (Direccion d : direcciones) COMPROBAR(nada(g.atender(deslizar(d))));
  COMPROBAR(nada(g.atender(toque_en(50, -50))));
  COMPROBAR(g.pantalla() == Pantalla::FinPartida && g.pagina().seleccion == 0);
  COMPROBAR(g.partida_en_curso() && g.fin_bloqueado());

  // Desbloqueado: en RESULTADO, un toque termina.
  g.desbloquear_fin();
  COMPROBAR(!g.fin_bloqueado());
  COMPROBAR(g.atender(rueda(3)).vibracion == CLIC);   // CORREGIR
  COMPROBAR(g.atender(rueda(-3)).vibracion == CLIC);  // RESULTADO
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.borrar_partida);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal && !g.partida_en_curso());
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));

  // Y la larga (CORREGIR, paso 53.3): bloqueada, nada; desbloqueada, a la partida.
  GestorPantallas h = duelo();
  h.atender(rueda(-20));
  h.confirmar_fin();
  COMPROBAR(nada(h.atender(LARGA)));   // bloqueado
  h.desbloquear_fin();
  r = h.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && !r.borrar_partida);
  COMPROBAR(h.pantalla() == Pantalla::Partida && h.partida_en_curso());

  // Cada vez que se llega al fin, bloqueado otra vez (tras CORREGIR, cae el último).
  GestorPantallas k = duelo();
  acabar(k, -20);
  k.atender(rueda(4));   // CORREGIR
  k.atender(TOQUE);
  ir_a(k, 1, MAGIC_VIDAS);                   // J2
  k.atender(rueda(-20));                     // nadie en pie: empate
  k.confirmar_fin();
  COMPROBAR(k.pantalla() == Pantalla::FinPartida && k.fin_bloqueado());
  COMPROBAR(nada(k.atender(TOQUE)));

  // Fuera del fin, desbloquear_fin() no hace nada: ni cambia de pantalla ni desbloquea
  // un fin al que aún no se ha llegado.
  GestorPantallas m(juego_magic(), magic_commander());
  m.desbloquear_fin();
  COMPROBAR(m.pantalla() == Pantalla::MenuPrincipal && !m.fin_bloqueado());
  GestorPantallas p = duelo();
  p.atender(rueda(-20));   // en espera, aún en la partida
  p.desbloquear_fin();
  COMPROBAR(p.pantalla() == Pantalla::Partida && p.fin_pendiente());
  p.confirmar_fin();
  COMPROBAR(p.fin_bloqueado());   // sigue llegando bloqueado
}

// Las tres causas: vidas (prueba_fin_gana), veneno y comandante.
static void prueba_fin_causas() {
  ConfigPartida c = magic_commander();
  c.jugadores = 2;
  GestorPantallas g(juego_magic(), c);
  empezar(g);
  ir_a(g, 0, MAGIC_VENENO);   // J1 VENENO
  COMPROBAR(g.navegacion().contador().indice == MAGIC_VENENO);
  Reaccion r = g.atender(rueda(VENENO_LETAL - 1));
  COMPROBAR(g.pantalla() == Pantalla::Partida && !g.fin_pendiente());
  r = g.atender(rueda(1));
  COMPROBAR(r.fin_pendiente && r.vibracion == DOBLE && g.pantalla() == Pantalla::Partida);
  r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(es_de_fin(g.pagina(), "JUGADOR 2", IconoMenu::Corona, "GANA LA PARTIDA", 1));

  GestorPantallas h(juego_magic(), c);
  empezar(h);
  ir_a(h, 1, MAGIC_COMANDANTE, 0);   // J2 COMANDANTE J1
  COMPROBAR(h.navegacion().contador().indice == MAGIC_COMANDANTE &&
            h.navegacion().contador().rival == 0);
  r = h.atender(rueda(COMANDANTE_LETAL));
  COMPROBAR(h.partida().jugador(1).valor(MAGIC_VIDAS) > 0);   // le quedan vidas, pero ha perdido
  COMPROBAR(r.fin_pendiente && h.pantalla() == Pantalla::Partida);
  r = h.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && h.pantalla() == Pantalla::FinPartida);
  COMPROBAR(es_de_fin(h.pagina(), "JUGADOR 1", IconoMenu::Corona, "GANA LA PARTIDA", 0));
}

// CORREGIR vuelve a la partida, en la misma celda. Con los mismos en pie no vuelve a
// esperar; sí si vuelve a haber dos y cae uno (2 → 1) o si cae el último (1 → 0: empate).
static void prueba_fin_corregir() {
  GestorPantallas g = duelo();
  ir_a(g, 1, MAGIC_VIDAS);   // J2 VIDAS
  acabar(g, -20);
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(es_de_fin(g.pagina(), "JUGADOR 1", IconoMenu::Corona, "GANA LA PARTIDA", 0));
  g.atender(rueda(4));   // CORREGIR
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().fila() == 0);   // misma celda
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == 0);   // la partida, intacta
  COMPROBAR(g.partida_en_curso());
  COMPROBAR(!g.fin_pendiente());

  // Sigue con uno en pie: no vuelve a esperar.
  r = g.atender(rueda(-1));
  COMPROBAR(r.partida_cambiada && !r.pantalla_cambiada);
  COMPROBAR(!r.fin_pendiente && !r.fin_cancelado && !g.fin_pendiente());
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  // Resucita (2 en pie) y vuelve a caer: espera otra vez.
  r = g.atender(rueda(5));
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == 4);
  COMPROBAR(!r.fin_pendiente && !g.fin_pendiente());
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  r = acabar(g, -4);
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(g.pagina().seleccion == 0);   // otra vez en RESULTADO

  // Corrige otra vez y cae J1 también: nadie en pie, empate.
  g.atender(rueda(4));     // CORREGIR
  g.atender(TOQUE);
  ir_a(g, 0, MAGIC_VIDAS);   // J1 VIDAS
  r = g.atender(rueda(-19));
  COMPROBAR(g.pantalla() == Pantalla::Partida && !g.fin_pendiente());
  r = acabar(g, -1);
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(es_de_fin(g.pagina(), "EMPATE", IconoMenu::Jugadores, "NADIE EN PIE", -1));
  g.atender(rueda(2));
  COMPROBAR(es_de_fin(g.pagina(), "REINICIAR", IconoMenu::Reiniciar, "DESDE CERO", -1));

  // Y con empate, CORREGIR y seguir con nadie en pie no vuelve a esperar.
  g.atender(rueda(2));   // CORREGIR
  g.atender(TOQUE);
  r = g.atender(rueda(-1));
  COMPROBAR(r.partida_cambiada && g.pantalla() == Pantalla::Partida);
  COMPROBAR(!r.fin_pendiente && !g.fin_pendiente());
}

// REINICIAR desde el fin: la misma config, de cero, y vuelve a poder acabar.
static void prueba_fin_reiniciar() {
  GestorPantallas g = duelo();
  acabar(g, -20);
  g.atender(rueda(2));   // REINICIAR
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE);
  COMPROBAR(r.pantalla_cambiada && r.partida_cambiada && r.guardar_partida_ya);
  COMPROBAR(!r.borrar_partida);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugadores() == 2);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 20);
  COMPROBAR(en_inicio(g));
  COMPROBAR(g.partida_en_curso());
  // El mismo jugador vuelve a caer con los mismos en pie que antes: espera otra vez.
  r = acabar(g, -20);
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
}

// TERMINAR: se da por acabada, se borra y al menú en NUEVA PARTIDA, sin CONTINUAR.
static void prueba_fin_terminar() {
  GestorPantallas g = duelo();
  acabar(g, -20);
  g.atender(rueda(3));   // TERMINAR
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(r.pantalla_cambiada && r.borrar_partida);
  COMPROBAR(!r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(!g.partida_en_curso());
  const PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "NUEVA PARTIDA"));
  COMPROBAR(p.opciones == 4 && p.seleccion == 0);   // sin CONTINUAR
  COMPROBAR(p.jugador == -1);   // el menú vuelve a sus colores
  // NUEVA PARTIDA empieza otra.
  empezar(g);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 20);
}

// cargar_partida() olvida el aviso: con la partida corregida (uno en pie) cargada, el
// próximo cambio con uno en pie vuelve a esperar.
static void prueba_fin_tras_cargar() {
  GestorPantallas g = duelo();
  acabar(g, -20);
  g.atender(rueda(4));   // CORREGIR
  g.atender(TOQUE);
  const Partida corregida = g.partida();
  g.cargar_partida(corregida);
  g.atender(TOQUE);   // CONTINUAR
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  const Reaccion r = acabar(g, -1);
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
}

// cargar_partida() y empezar de cero también quitan una espera en marcha.
static void prueba_fin_espera_olvidada() {
  GestorPantallas g = duelo();
  g.atender(rueda(-20));
  COMPROBAR(g.fin_pendiente());
  GestorPantallas h = duelo();
  h.cargar_partida(g.partida());
  COMPROBAR(!h.fin_pendiente());
  g.cargar_partida(duelo().partida());
  COMPROBAR(!g.fin_pendiente());
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
}

// Durante la espera, un giro que vuelve a dejar dos en pie la quita (fin_cancelado) y
// la partida sigue como si nada; confirmar_fin() ya no hace nada.
static void prueba_fin_cancelar() {
  GestorPantallas g = duelo();
  Reaccion r = g.atender(rueda(-20));
  COMPROBAR(r.fin_pendiente && g.fin_pendiente());
  r = g.atender(rueda(1));   // J1 a 1: vuelve a haber dos en pie
  COMPROBAR(r.fin_cancelado && !r.fin_pendiente);
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && r.partida_cambiada);
  COMPROBAR(!g.fin_pendiente());
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == 1);
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  // Un giro más, con dos en pie y sin espera: nada que cancelar.
  r = g.atender(rueda(1));
  COMPROBAR(!r.fin_cancelado && !r.fin_pendiente);
  // Y si vuelve a caer, vuelve a esperar.
  r = g.atender(rueda(-2));
  COMPROBAR(r.fin_pendiente && g.fin_pendiente());
  r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
}

// Durante la espera, deslizar y la pulsación larga no hacen nada (ni moverse por la
// rejilla ni abrir la pausa); el toque tampoco, como siempre en la partida.
static void prueba_fin_espera_ignora() {
  GestorPantallas g = duelo();
  g.atender(rueda(-20));
  COMPROBAR(g.fin_pendiente());
  const Direccion direcciones[] = {Direccion::Arriba, Direccion::Abajo,
                                   Direccion::Izquierda, Direccion::Derecha};
  for (Direccion d : direcciones) {
    COMPROBAR(nada(g.atender(deslizar(d))));
    COMPROBAR(en_inicio(g));
  }
  COMPROBAR(nada(g.atender(LARGA)));
  COMPROBAR(nada(g.atender(TOQUE)));
  COMPROBAR(g.pantalla() == Pantalla::Partida && g.fin_pendiente());
  // La espera sigue: al confirmarla, al fin.
  const Reaccion r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
}

// confirmar_fin() sin espera no hace nada, en ninguna pantalla.
static void prueba_fin_confirmar_sin_espera() {
  GestorPantallas g = duelo();
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  g.atender(rueda(-5));
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  g.atender(LARGA);   // pausa
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.pantalla() == Pantalla::Pausa);
  GestorPantallas m(juego_magic(), magic_commander());
  COMPROBAR(nada(m.confirmar_fin()));
  COMPROBAR(m.pantalla() == Pantalla::MenuPrincipal);
}

// Otro giro con la partida aún acabada vuelve a pedir la espera (el .ino la reinicia):
// las vidas pueden seguir bajando de 0 (VIDAS_MIN). Al confirmar, el fin es el de ahora.
static void prueba_fin_reinicia_espera() {
  GestorPantallas g = duelo();
  Reaccion r = g.atender(rueda(-20));
  COMPROBAR(r.fin_pendiente);
  r = g.atender(rueda(-3));   // J1 a -3: sigue con uno en pie
  COMPROBAR(r.partida_cambiada && r.fin_pendiente && !r.fin_cancelado);
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada);
  COMPROBAR(g.fin_pendiente() && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == -3);
  // Sin girar (0 pasos) no cambia nada: nada que reiniciar.
  COMPROBAR(nada(g.atender(rueda(0))));
  COMPROBAR(g.fin_pendiente());
  r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(es_de_fin(g.pagina(), "JUGADOR 2", IconoMenu::Corona, "GANA LA PARTIDA", 1));
}

// --- Fin por la meta (paso 49.3) ---

// Los juegos de prueba con meta: CARRERA (PUNTOS de 0 a 30, gana con 10 o más; VIDAS de 5
// a 0, letales) y PREMIOS (de 6 a 0, gana con 0), los dos a 2 jugadores.
static const DefinicionJuego &s_carrera() {
  static JuegoCargado j;
  static bool leido = false;
  if (!leido) juego_de_fichero("pruebas/juegos/carrera.json", j);
  leido = true;
  return j.def;
}
static const DefinicionJuego &s_premios() {
  static JuegoCargado j;
  static bool leido = false;
  if (!leido) juego_de_fichero("pruebas/juegos/premios.json", j);
  leido = true;
  return j.def;
}

// Llegar a la meta acaba la partida aunque sigan los dos en pie: la misma espera, la
// Larga y la pantalla de siempre del ganador. Tras CORREGIR, seguir en la meta no vuelve
// a avisar; que otro llegue (empate: "EMPATE" solo), sí; y que vuelva a ganar uno,
// también.
static void prueba_fin_meta() {
  GestorPantallas g(s_carrera(), serie_sin_turnos(s_carrera()));
  empezar(g);
  COMPROBAR(g.navegacion().contador().indice == 0);   // J1 PUNTOS
  Reaccion r = g.atender(rueda(9));
  COMPROBAR(!r.fin_pendiente && !g.fin_pendiente());
  r = g.atender(rueda(1));   // J1 a 10: en la meta
  COMPROBAR(r.suma == ResultadoSuma::Meta && r.vibracion == DOBLE);
  COMPROBAR(r.fin_pendiente && !r.pantalla_cambiada && g.pantalla() == Pantalla::Partida);
  COMPROBAR(partida_en_pie(g.partida()) == 2);
  r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && r.pantalla_cambiada && r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  g.desbloquear_fin();
  COMPROBAR(es_de_fin(g.pagina(), "JUGADOR 1", IconoMenu::Corona, "GANA LA PARTIDA", 0));
  COMPROBAR(g.pagina().color == 0);

  // CORREGIR: sigue sumando en la meta (el mismo resultado) sin volver a esperar.
  g.atender(rueda(4));   // CORREGIR
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Partida && g.navegacion().jugador() == 0);
  r = g.atender(rueda(2));   // J1 a 12
  COMPROBAR(r.partida_cambiada && !r.fin_pendiente && !r.fin_cancelado);
  COMPROBAR(nada(g.confirmar_fin()) && g.pantalla() == Pantalla::Partida);

  // Llega J2 también: dos en la meta, empate, y vuelve a avisar.
  ir_a(g, 1, 0);   // J2 PUNTOS
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().contador().indice == 0);
  r = g.atender(rueda(9));
  COMPROBAR(!r.fin_pendiente && !g.fin_pendiente());   // aún gana J1, ya avisado
  r = g.atender(rueda(1));
  COMPROBAR(r.suma == ResultadoSuma::Meta && r.fin_pendiente);
  r = acabar(g, 0);   // sin girar: solo confirma
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
  // Sin subtítulo: en su sitio, lo que ha durado (paso 59.10; sin tic(), 0:00).
  COMPROBAR(es_de_fin(g.pagina(), "EMPATE", IconoMenu::Jugadores, "0:00", -1));
  g.atender(rueda(2));
  COMPROBAR(es_de_fin(g.pagina(), "REINICIAR", IconoMenu::Reiniciar, "DESDE CERO", -1));
  COMPROBAR(igual(g.pagina().texto2, "0:00"));

  // CORREGIR el empate: J2 baja de la meta y vuelve a ganar solo J1 (otro resultado):
  // avisa.
  g.atender(rueda(2));   // CORREGIR
  g.atender(TOQUE);
  COMPROBAR(g.navegacion().jugador() == 1);
  r = g.atender(rueda(-1));   // J2 a 9
  COMPROBAR(r.fin_pendiente);
  acabar(g, 0);
  COMPROBAR(es_de_fin(g.pagina(), "JUGADOR 1", IconoMenu::Corona, "GANA LA PARTIDA", 0));

  // Y si nadie queda en la meta (J1 baja a 9), la partida sigue: se olvida el aviso y la
  // espera se quita; volver a llegar avisa otra vez.
  g.atender(rueda(4));   // CORREGIR
  g.atender(TOQUE);
  ir_a(g, 0, 0);   // J1 PUNTOS
  r = g.atender(rueda(-3));   // J1 a 9
  COMPROBAR(r.partida_cambiada && !r.fin_pendiente && !g.fin_pendiente());
  r = g.atender(rueda(1));
  COMPROBAR(r.fin_pendiente);
  r = g.atender(rueda(-1));   // se corrige durante la espera: la quita
  COMPROBAR(r.fin_cancelado && !g.fin_pendiente());
  COMPROBAR(nada(g.confirmar_fin()) && g.pantalla() == Pantalla::Partida);
}

// Perder sigue acabando la partida como siempre en un juego con meta (CARRERA: vidas).
// Y la meta en el extremo del rango (PREMIOS, 0) da Tope al llegar, pero acaba igual.
static void prueba_fin_meta_otros() {
  GestorPantallas g(s_carrera(), serie_sin_turnos(s_carrera()));
  empezar(g);
  ir_a(g, 0, 1);   // J1 VIDAS
  COMPROBAR(g.navegacion().contador().indice == 1);
  Reaccion r = g.atender(rueda(-5));   // a 0: letal y el mínimo del rango (Tope)
  COMPROBAR(r.suma == ResultadoSuma::Tope && r.fin_pendiente);
  acabar(g, 0);
  COMPROBAR(es_de_fin(g.pagina(), "JUGADOR 2", IconoMenu::Corona, "GANA LA PARTIDA", 1));

  GestorPantallas h(s_premios(), serie_sin_turnos(s_premios()));
  empezar(h);
  r = h.atender(rueda(-5));
  COMPROBAR(!r.fin_pendiente);
  r = h.atender(rueda(-1));   // J1 a 0: la meta, y el mínimo del rango
  COMPROBAR(r.suma == ResultadoSuma::Tope && r.vibracion == DOBLE && r.fin_pendiente);
  r = h.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && h.pantalla() == Pantalla::FinPartida);
  h.desbloquear_fin();
  COMPROBAR(es_de_fin(h.pagina(), "JUGADOR 1", IconoMenu::Corona, "GANA LA PARTIDA", 0));
}

// La mesa (FRENTE, en VIDAS): tocar el sector de otro jugador lo elige, con Clic.
static void prueba_mesa_toque() {
  GestorPantallas g(juego_magic(), magic_commander());   // Commander: 4 jugadores, FRENTE
  empezar(g);
  COMPROBAR(g.partida().config().disposicion == Disposicion::Frente);
  // J3, abajo a la izquierda.
  Reaccion r = g.atender(toque_en(-80, 80));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().fila() == 0);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  // Tocar al ya elegido pone NADIE (paso 68), sin moverse.
  COMPROBAR(toca_nadie(g, -60, 100));
  COMPROBAR(g.navegacion().jugador() == 2);
  // Una raya y fuera del cristal, tampoco; el centro abre el menú radial (paso 57).
  COMPROBAR(abre_y_cierra_radial(g));
  COMPROBAR(nada(g.atender(toque_en(100, 2))));   // la raya de 0°
  COMPROBAR(nada(g.atender(toque_en(170, -100))));
  COMPROBAR(g.navegacion().jugador() == 2);
  // J2, arriba a la derecha.
  r = g.atender(toque_en(80, -80));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 1);
  // Los valores no se tocan.
  for (int j = 0; j < 4; j++) COMPROBAR(g.partida().jugador(j).valor(MAGIC_VIDAS) == 40);
}

// MESA (Disposicion::Alrededor, en VIDAS): como FRENTE, con sus sectores alrededor de
// la mesa. Con 4: J1 abajo, J2 a la izquierda, J3 arriba y J4 a la derecha, con las
// rayas en diagonal (ui/mesa).
static void prueba_alrededor_toque() {
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Alrededor;
  GestorPantallas g(juego_magic(), c);
  empezar(g);
  COMPROBAR(g.partida().config().disposicion == Disposicion::Alrededor);
  // J2, a la izquierda.
  Reaccion r = g.atender(toque_en(-120, 0));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().fila() == 0);
  // Tocar al ya elegido pone NADIE (paso 68).
  COMPROBAR(toca_nadie(g, -100, 20));
  // La raya de 45° (abajo a la derecha) y fuera del cristal, tampoco; el centro abre el menú.
  COMPROBAR(abre_y_cierra_radial(g));
  COMPROBAR(nada(g.atender(toque_en(100, 100))));
  COMPROBAR(nada(g.atender(toque_en(170, -100))));
  COMPROBAR(g.navegacion().jugador() == 1);
  // J3 arriba, J4 a la derecha y J1 abajo.
  r = g.atender(toque_en(0, -120));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 2);
  r = g.atender(toque_en(120, 0));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 3);
  r = g.atender(toque_en(0, 120));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 0);
  for (int j = 0; j < 4; j++) COMPROBAR(g.partida().jugador(j).valor(MAGIC_VIDAS) == 40);

  // En VENENO, igual, conservando la fila (paso 38).
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.navegacion().fila() == 1);
  r = g.atender(toque_en(-120, 0));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().fila() == 1);

  // Con 2, en un duelo: J1 abajo y J2 arriba (la raya, horizontal).
  ConfigPartida e = magic_estandar();
  e.disposicion = Disposicion::Alrededor;
  GestorPantallas d(juego_magic(), e);
  empezar(d);
  COMPROBAR(nada(d.atender(toque_en(100, 4))));   // la raya de 0°
  r = d.atender(toque_en(0, -100));
  COMPROBAR(r.vibracion == CLIC && d.navegacion().jugador() == 1);
  r = d.atender(toque_en(0, 100));
  COMPROBAR(r.vibracion == CLIC && d.navegacion().jugador() == 0);
}

// DOS Y DOS (paso 51, en VIDAS): con 4, los cuadrantes en el sentido de las agujas desde abajo
// a la derecha (J1), con las rayas en cruz. En COMANDANTE, tocar a otro elige el rival.
static void prueba_dos_y_dos_toque() {
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::DosYDos;
  GestorPantallas g(juego_magic(), c);
  empezar(g);
  COMPROBAR(g.partida().config().disposicion == Disposicion::DosYDos);
  Reaccion r = g.atender(toque_en(-90, 90));   // J2, abajo a la izquierda
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && !r.partida_cambiada);
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().fila() == 0);
  COMPROBAR(toca_nadie(g, -60, 120));   // el ya elegido: NADIE (paso 68)
  COMPROBAR(abre_y_cierra_radial(g));               // el centro: el menú radial
  COMPROBAR(nada(g.atender(toque_en(0, 100))));     // la raya vertical
  COMPROBAR(nada(g.atender(toque_en(-100, 3))));    // la horizontal
  r = g.atender(toque_en(-90, -90));                // J3, arriba a la izquierda
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 2);
  r = g.atender(toque_en(90, -90));                 // J4, arriba a la derecha
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 3);
  r = g.atender(toque_en(90, 90));                  // J1, abajo a la derecha
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 0);
  // COMANDANTE: J1 es la víctima; tocar a J3 lo elige de rival, sin cambiar de víctima.
  radial_a(g, MAGIC_VENENO);
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().fila() == 2);
  r = g.atender(toque_en(-90, -90));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.navegacion().jugador() == 0 && g.navegacion().contador().rival == 2);
  for (int j = 0; j < 4; j++) COMPROBAR(g.partida().jugador(j).valor(MAGIC_VIDAS) == 40);
}

// La lista (LISTA, en VIDAS): tocar la fila de otro jugador lo elige, con Clic. Las filas
// con 4: centradas en y = -72, -20, +32 y +84 (ui/mesa, paso 69).
static void prueba_lista_toque() {
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Lista;
  GestorPantallas g(juego_magic(), c);
  empezar(g);
  COMPROBAR(g.partida().config().disposicion == Disposicion::Lista);
  // J3, a cualquier x de su fila.
  Reaccion r = g.atender(toque_en(-100, 32));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().fila() == 0);
  // Tocar al ya elegido pone NADIE (paso 68).
  COMPROBAR(toca_nadie(g, 80, 32));
  // Entre dos filas (el punto medio de J2 y J3, y = 6) y fuera del cristal, tampoco.
  COMPROBAR(nada(g.atender(toque_en(0, 6))));
  COMPROBAR(nada(g.atender(toque_en(170, -72))));
  COMPROBAR(g.navegacion().jugador() == 2);
  // Sin centro muerto: (0, 0), 6 px por encima del punto medio de J2 y J3, es de J2.
  r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 1);
  // J1 y J4, arriba y abajo.
  r = g.atender(toque_en(0, -72));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 0);
  r = g.atender(toque_en(30, 100));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 3);
  // Paso 69: la última fila (de 58 a 110) se mete en el toque del botón (de r 34 en (0, 140)):
  // en el centro, abajo, el botón; a los lados, J4.
  COMPROBAR(abre_y_cierra_radial(g, 0, 110));
  r = g.atender(toque_en(0, -72));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 0);
  r = g.atender(toque_en(-90, 108));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 3);
  r = g.atender(toque_en(0, -72));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 0);
  r = g.atender(toque_en(90, 108));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 3);
  for (int j = 0; j < 4; j++) COMPROBAR(g.partida().jugador(j).valor(MAGIC_VIDAS) == 40);

  // En VENENO, igual, conservando la fila (paso 38).
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.navegacion().fila() == 1);
  r = g.atender(toque_en(0, -72));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.navegacion().jugador() == 0 && g.navegacion().fila() == 1);
  // En COMANDANTE (paso 69.5; desde el 41, al revés), quien ataca va arriba y las filas son sus
  // víctimas: tocar una cambia de víctima, con el mismo atacante. Sin TURNOS, J1 víctima de J2
  // (el primero): las filas, J1 (−46), J3 (+14) y J4 (+74).
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().jugador() == 0 && g.navegacion().contador().rival == 1);
  r = g.atender(toque_en(0, 74));   // la fila de J4
  COMPROBAR(r.vibracion == CLIC && !r.partida_cambiada);
  COMPROBAR(g.navegacion().jugador() == 3 && g.navegacion().contador().rival == 1);
  // La víctima ya elegida, nada (en uno por rival no hay NADIE); entre dos filas, tampoco.
  COMPROBAR(nada(g.atender(toque_en(0, 74))));
  COMPROBAR(nada(g.atender(toque_en(0, (14 + 74) / 2))));
  COMPROBAR(g.navegacion().jugador() == 3 && g.navegacion().contador().rival == 1);
  // J1, arriba.
  r = g.atender(toque_en(-90, -46));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 0 && g.navegacion().contador().rival == 1);
  // La rueda, a esa pareja: J2 le hace 3 a J1.
  g.atender(rueda(3));
  g.olvidar_cambio();
  COMPROBAR(g.partida().valor(0, Contador{MAGIC_COMANDANTE, 1}) == 3);
  // Con otro atacante, las mismas filas son de otros. Paso 57.13: sin deslizar, a VIDAS (J2
  // sigue de atacante elegido: el rival de COMANDANTE), se toca a J3 y de vuelta a COMANDANTE:
  // entra con J2 de rival (69.4). Las filas, J1, J3 y J4.
  radial_a(g, MAGIC_VIDAS);
  COMPROBAR(g.atacante() == (GestorPantallas::Atacante{1, false}));
  g.atender(toque_en(0, 32));   // J3
  COMPROBAR(g.navegacion().jugador() == 2 && g.atacante() == (GestorPantallas::Atacante{1, false}));
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().contador().rival == 1);
  r = g.atender(toque_en(0, -46));   // J1
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 0 && g.navegacion().contador().rival == 1);
  // Una víctima que ha perdido se puede elegir.
  ConfigPartida c2 = magic_commander();
  c2.disposicion = Disposicion::Lista;
  GestorPantallas h(juego_magic(), c2);
  empezar(h);
  h.atender(rueda(-40));   // J1 pierde
  COMPROBAR(h.partida().jugador(0).ha_perdido());
  h.atender(toque_en(0, -16));   // J2
  radial_a(h, MAGIC_VENENO);
  radial_a(h, MAGIC_COMANDANTE);
  COMPROBAR(h.navegacion().jugador() == 1 && h.navegacion().contador().rival == 0);
  // Quien ataca es J1 (ha perdido): las filas, J2, J3 y J4.
  COMPROBAR(h.atender(toque_en(0, 74)).vibracion == CLIC);   // J4
  COMPROBAR(h.navegacion().jugador() == 3 && h.navegacion().contador().rival == 0);
  COMPROBAR(h.atender(toque_en(0, -46)).vibracion == CLIC);  // J2
  COMPROBAR(h.navegacion().jugador() == 1 && h.navegacion().contador().rival == 0);
}

// En VENENO y COMANDANTE (FRENTE), el toque conserva la fila; en un contador por rival,
// elige al rival (paso 38).
static void prueba_mesa_toque_filas() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar(g);
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.navegacion().fila() == 1);
  // J3, abajo a la izquierda: sigue en VENENO y la rueda le suma a él.
  Reaccion r = g.atender(toque_en(-80, 80));
  COMPROBAR(r.vibracion == CLIC && !r.partida_cambiada);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().fila() == 1);
  g.atender(rueda(3));
  COMPROBAR(g.partida().valor(2, Contador{MAGIC_VENENO}) == 3);
  // Al ya elegido, NADIE (paso 68: VENENO es atribuible).
  COMPROBAR(toca_nadie(g, -60, 100));
  // En COMANDANTE: J3 es la víctima y su primer rival, J1. Tocar a J4 cambia de rival.
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().contador().rival == 0);
  r = g.atender(toque_en(80, 80));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().contador().rival == 3);
  // La rueda le suma ese daño a la víctima.
  g.atender(rueda(2));
  COMPROBAR(g.partida().valor(2, Contador{MAGIC_COMANDANTE, 3}) == 2);
  // La víctima y el rival ya elegido, nada.
  COMPROBAR(nada(g.atender(toque_en(-80, 80))));
  COMPROBAR(nada(g.atender(toque_en(80, 80))));
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().contador().rival == 3);
}

// Un rival fuera de la pareja (apagado, paso 41) se elige tocándolo, también si ha perdido.
static void prueba_mesa_toque_apagado() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar(g);
  g.atender(rueda(-40));   // J1 pierde
  COMPROBAR(g.partida().jugador(0).ha_perdido());
  g.atender(toque_en(80, -80));   // J2 será la víctima
  radial_a(g, MAGIC_VENENO);
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().contador().rival == 0);
  COMPROBAR(g.atender(toque_en(80, 80)).vibracion == CLIC);
  COMPROBAR(g.navegacion().contador().rival == 3);   // J1 ya está apagado
  COMPROBAR(g.atender(toque_en(-80, -80)).vibracion == CLIC);
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().contador().rival == 0);
}

// Con la espera del fin, el toque no elige a nadie.
static void prueba_mesa_toque_ignorado() {
  // Con la espera del fin, tampoco: la celda no se mueve mientras se espera.
  GestorPantallas d = duelo();
  d.atender(rueda(-20));
  COMPROBAR(d.fin_pendiente());
  COMPROBAR(nada(d.atender(toque_en(100, 0))));   // J2, a la derecha
  COMPROBAR(nada(d.atender(toque_en(-100, 0))));   // J1, a la izquierda
  COMPROBAR(en_inicio(d) && d.fin_pendiente());
}

// Paso 69.6, FOCO: tocar una tarjeta la sube arriba (sin víctima), con Clic, conservando la fila;
// la franja sin víctima, lo de entre ella y las tarjetas y lo de fuera del cristal no hacen nada;
// el botón abre el radial. Con 4 y J1 arriba, las tarjetas (y +79): J2 (x −84), J3 (0) y J4 (+84).
// En COMANDANTE (paso 69.7), el de arriba ataca: al entrar, a la primera en pie; tocar otra
// tarjeta la sube y ataca a la misma víctima; tocar la de la víctima la sube también (como en
// todos los contadores) y la víctima pasa a ser la primera en pie que no es ella.
static Entrada s_tarjeta(int n, int k) {
  const TarjetaMesa t = mesa_tarjeta(n, k);
  return toque_en(t.cx, t.cy);
}
static void prueba_foco_toque() {
  using A = GestorPantallas::Atacante;
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Foco;
  GestorPantallas g(juego_magic(), c);
  empezar(g);
  COMPROBAR(partida_vista(g.partida().config()) == ModoPartida::Foco);
  COMPROBAR(g.arriba() == 0 && g.navegacion().jugador() == 0 && g.atacante() == A{});
  // La de J4 sube.
  Reaccion r = g.atender(s_tarjeta(4, 3));
  COMPROBAR(r.vibracion == CLIC);
  COMPROBAR(!r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.arriba() == 3 && g.navegacion().jugador() == 3 && g.navegacion().fila() == 0);
  COMPROBAR(g.atacante() == A{});
  // Con J4 arriba, la primera tarjeta es J1.
  r = g.atender(s_tarjeta(4, 1));
  COMPROBAR(r.vibracion == CLIC && g.arriba() == 0 && g.navegacion().jugador() == 0);
  // La franja sin víctima, la flecha, fuera del cristal y entre dos tarjetas: nada.
  COMPROBAR(nada(g.atender(toque_en(0, MESA_FOCO_NUMERO_DY))));
  COMPROBAR(nada(g.atender(toque_en(0, 40))));
  COMPROBAR(nada(g.atender(toque_en(170, -100))));
  COMPROBAR(nada(g.atender(toque_en(-42, MESA_TARJETA_CY))));
  COMPROBAR(abre_y_cierra_radial(g, 0, PARTIDA_BOTON_DY));   // el botón de abajo (paso 57)
  COMPROBAR(g.arriba() == 0);
  // En VENENO, igual: la de J3 sube, en su VENENO, y la rueda le cambia el suyo.
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.navegacion().fila() == 1 && g.arriba() == 0);
  r = g.atender(s_tarjeta(4, 2));
  COMPROBAR(r.vibracion == CLIC && g.arriba() == 2);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().fila() == 1);
  g.atender(rueda(1));
  g.olvidar_cambio();
  COMPROBAR(g.partida().jugador(2).valor(MAGIC_VENENO) == 1 && g.atacante() == A{});
  // COMANDANTE: J3 arriba ataca a la primera en pie (J1).
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(es_pareja(g, 0, 2) && g.arriba() == 2);
  // Con J3 arriba, la primera tarjeta es J4: pasa a atacar a J1.
  r = g.atender(s_tarjeta(4, 1));
  COMPROBAR(r.vibracion == CLIC && es_pareja(g, 0, 3) && g.arriba() == 3);
  // La de la víctima (J1, la primera con J4 arriba): sube, y ataca a la primera en pie (J2); no
  // da la vuelta a la pareja (hasta el 69.6, J1 atacaba a J4).
  r = g.atender(s_tarjeta(4, 1));
  COMPROBAR(r.vibracion == CLIC && es_pareja(g, 1, 0) && g.arriba() == 0);
  // La franja no suelta nada en COMANDANTE (siempre hay víctima).
  COMPROBAR(nada(g.atender(toque_en(0, MESA_FOCO_NUMERO_DY))));
  // Al volver a VIDAS, sin víctima: arriba el que atacaba.
  radial_a(g, MAGIC_VIDAS);
  COMPROBAR(g.arriba() == 0 && g.navegacion().jugador() == 0 && g.atacante() == A{});
  // Deslizar no hace nada (paso 57.13).
  COMPROBAR(nada(g.atender(deslizar(Direccion::Derecha))));
  for (int j = 0; j < 4; j++) COMPROBAR(g.partida().jugador(j).valor(MAGIC_VIDAS) == 40);

  // Con la espera del fin, nada: un duelo en FOCO, con J1 a 0.
  ConfigPartida e = magic_estandar();
  e.disposicion = Disposicion::Foco;
  GestorPantallas d(juego_magic(), e);
  empezar(d);
  d.atender(rueda(-20));
  COMPROBAR(d.fin_pendiente());
  COMPROBAR(nada(d.atender(s_tarjeta(2, 1))));   // la de J2
  COMPROBAR(en_inicio(d) && d.fin_pendiente() && d.arriba() == 0);
}

// Deslizar en la partida no hace nada, en ninguna disposición.
static void prueba_mesa_deslizar() {
  // Deslizar en la partida no hace nada ni vibra (paso 73: sin UNO, ya no mueve por ninguna
  // rejilla): los contadores, en el menú radial; los jugadores y los rivales, tocándolos.
  for (Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos,
                        Disposicion::Lista, Disposicion::Foco}) {
    ConfigPartida c = magic_commander();
    c.disposicion = d;
    GestorPantallas g(juego_magic(), c);
    empezar(g);
    for (Direccion dir : {Direccion::Abajo, Direccion::Arriba, Direccion::Izquierda,
                          Direccion::Derecha}) {
      COMPROBAR(nada(g.atender(deslizar(dir))));
    }
    COMPROBAR(g.navegacion().jugador() == 0 && g.navegacion().fila() == 0);
    COMPROBAR(g.pantalla() == Pantalla::Partida);
  }
}

// Cada paso de la rueda suma el paso de su contador (paso 37): con 5, de 5 en 5.
static void prueba_paso_rueda() {
  static DefinicionJuego cinco = juego_magic();   // vive más que el gestor
  cinco.contadores[MAGIC_VIDAS].paso_rueda = 5;
  GestorPantallas g(cinco, serie_sin_turnos(cinco));
  empezar(g);
  const Reaccion r = g.atender(rueda(-2));
  COMPROBAR(g.partida().valor(0, g.partida().principal()) == 30);
  COMPROBAR(r.partida_cambiada && g.cambio() == -10);
  GestorPantallas m(juego_magic(), magic_commander());
  empezar(m);
  m.atender(rueda(-2));
  COMPROBAR(m.partida().valor(0, m.partida().principal()) == 38);
}

// Con una definición vacía (DefinicionJuego{}, paso 48.5): el gestor del .ino nace así,
// antes de setup(), cuando aún no se ha leído el juego de LittleFS, y así se queda en
// SIN JUEGOS (paso 48.6). Construirlo, mirarlo y hasta tocarlo no puede leer fuera de
// nada (lo vigila SANEAR=1), y luego se sustituye por uno con el juego de verdad.
static void prueba_definicion_vacia() {
  static const DefinicionJuego vacia{};
  // Con la vacía (minimo y maximo a 0), los jugadores no pueden quedar en 0: Partida::jugador()
  // acota con jugadores() - 1 y leería fuera del array.
  COMPROBAR(serie_sin_turnos(vacia).jugadores == MESA_JUGADORES_MIN);
  GestorPantallas g(vacia, serie_sin_turnos(vacia), nullptr);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(!g.partida_en_curso());
  COMPROBAR(!g.fin_pendiente());
  (void)g.pagina();
  // Las entradas no rompen nada (en la placa, en SIN JUEGOS, no llegan al gestor).
  for (int pasos : {1, -1, 3}) {
    Entrada e{TipoEntrada::Rueda};
    e.pasos = pasos;
    (void)g.atender(e);
  }
  (void)g.atender(Entrada{TipoEntrada::Toque});
  (void)g.pagina();
  // Una Partida sola, igual.
  Partida p(vacia);
  COMPROBAR(p.jugadores() >= 0);
  (void)partida_resultado(p);

  // Y se sustituye por uno con Magic, como hace setup().
  g = GestorPantallas(juego_magic(), magic_commander(), nullptr);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(g.config() == magic_commander());
  COMPROBAR(igual(g.pagina().rotulo, "NUEVA PARTIDA"));
}

// --- GUARDADO (paso 48.7) y FORMATO › JUEGO (paso 48.8) ---

// Una entrada del catálogo que vale (o no, con fallo), con su id y su nombre (paso 63:
// uno, el del juego en su idioma).
static EntradaCatalogo entrada_juego(const char *id, const char *nombre,
                                     const char *fallo = "") {
  EntradaCatalogo e;
  std::snprintf(e.id, sizeof e.id, "%s", id);
  std::snprintf(e.nombre, sizeof e.nombre, "%s", nombre);
  std::snprintf(e.fallo, sizeof e.fallo, "%s", fallo);
  return e;
}

// Un catálogo con catan, magic (el de las pruebas), un juego que no vale y zombis, en
// orden por id, como lo deja catalogo_poner().
static CatalogoJuegos catalogo_de_prueba() {
  CatalogoJuegos c;
  c.entradas[0] = entrada_juego("catan", "CATAN");
  c.entradas[1] = entrada_juego("magic", "MAGIC");
  c.entradas[2] = entrada_juego("roto", "ROTO", "Shape");
  c.entradas[3] = entrada_juego("zombis", "ZOMBIS");
  c.n = 4;
  return c;
}

// true si p es la página GUARDADO con ese nombre (y ese rótulo, por el idioma).
static bool es_recibido(const PaginaMenu &p, const char *nombre, const char *rotulo) {
  return p.seccion == SeccionMenu::Dispositivo && p.icono == IconoMenu::Cartas &&
         igual(p.rotulo, rotulo) && p.detalle == DetallePagina::Nombre &&
         igual(p.texto, nombre) && p.opciones == 1 && p.jugador == -1 && p.color == -1;
}

// Desde el menú: entra, se ve el nombre, vuelve sola (cerrar_recibido, lo que hace el
// .ino tras RECIBIDO_MS) o con un toque, siempre a la de antes y como estaba.
static void prueba_recibido_menu() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.atender(rueda(1));   // HERRAMIENTAS: que se vea que vuelve a la misma opción
  const PaginaMenu antes = g.pagina();
  COMPROBAR(igual(pantalla_nombre(Pantalla::Recibido), "GUARDADO"));
  Reaccion r = g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(g.pantalla() == Pantalla::Recibido);
  COMPROBAR(es_recibido(g.pagina(), "CATAN", "GUARDADO"));
  // La rueda y deslizar no hacen nada (ni mueven lo de debajo).
  COMPROBAR(nada(g.atender(rueda(3))));
  COMPROBAR(nada(g.atender(deslizar(Direccion::Abajo))));
  COMPROBAR(g.pantalla() == Pantalla::Recibido);
  // Vuelve sola.
  r = g.cerrar_recibido();
  COMPROBAR(r.pantalla_cambiada && !r.partida_cambiada && !r.guardar_config);
  COMPROBAR(!r.fin_pendiente);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal && g.pagina() == antes);
  COMPROBAR(nada(g.cerrar_recibido()));   // ya no está: nada
  // Con un toque, y con la pulsación larga, igual.
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(cambio_con_clic(g.atender(TOQUE)));
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal && g.pagina() == antes);
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(cambio_con_clic(g.atender(LARGA)));
  COMPROBAR(g.pagina() == antes);
  // Otro mientras se ve: cambia el nombre y se sigue volviendo a la de antes.
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  r = g.mostrar_recibido(entrada_juego("zombis", "ZOMBIS"));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada);
  COMPROBAR(es_recibido(g.pagina(), "ZOMBIS", "GUARDADO"));
  g.cerrar_recibido();
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal && g.pagina() == antes);
}

// En inglés: "SAVED", con el nombre del juego tal cual (paso 63: el del juego, en su
// idioma; la placa no lo traduce).
static void prueba_recibido_ingles() {
  GestorPantallas g(juego_magic(), magic_commander());
  AjustesPantalla a;
  a.idioma = Idioma::En;
  g.cargar_ajustes(a);
  g.mostrar_recibido(entrada_juego("zombis", "ZOMBIS"));
  COMPROBAR(es_recibido(g.pagina(), "ZOMBIS", "SAVED"));
}

// Desde FORMATO (en CONTADORES, con un cambio sin guardar) y desde DISPOSITIVO: vuelve a
// la misma página, con lo editado intacto y sin guardar nada.
static void prueba_recibido_formato() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_formato(g);
  cambiar_jugadores(g, -1);                 // 3 jugadores, sin guardar
  g.atender(deslizar(Direccion::Abajo));    // CONTADORES
  const PaginaMenu antes = g.pagina();
  const ConfigPartida edicion = g.config_en_edicion();
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(g.pantalla() == Pantalla::Recibido);
  Reaccion r = g.cerrar_recibido();
  COMPROBAR(r.pantalla_cambiada && !r.guardar_config);
  COMPROBAR(g.pantalla() == Pantalla::Formato && g.pagina() == antes);
  COMPROBAR(g.fila_formato() == FilaMagic::Contadores);
  COMPROBAR(g.config_en_edicion() == edicion && g.config() == magic_commander());
  // Y sigue funcionando: al salir, guarda los 3 jugadores.
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_config && g.config().jugadores == 3);

  // DISPOSITIVO, con el brillo cambiado sin guardar.
  GestorPantallas h(juego_magic(), magic_commander());
  h.atender(rueda(3));   // DISPOSITIVO
  h.atender(TOQUE);
  h.atender(rueda(1));
  const AjustesPantalla ajustes = h.ajustes_en_edicion();
  h.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(cambio_con_clic(h.atender(TOQUE)));
  COMPROBAR(h.pantalla() == Pantalla::Dispositivo);
  COMPROBAR(h.ajustes_en_edicion() == ajustes && !(h.ajustes() == ajustes));
}

// Desde la partida: no se pierde ni se altera (valores, celda, en curso), y no pide
// guardar nada.
static void prueba_recibido_partida() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);   // J1 con 35, en J2 VIDAS
  const int jugador = g.navegacion().jugador();
  Reaccion r = g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(cambio_con_clic(r));
  COMPROBAR(nada(g.atender(rueda(-3))));   // la rueda no llega a la partida
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && !r.fin_pendiente);
  COMPROBAR(g.pantalla() == Pantalla::Partida && g.partida_en_curso());
  COMPROBAR(sigue_a_medias(g) && g.navegacion().jugador() == jugador);
  // Y se sigue jugando.
  COMPROBAR(g.atender(rueda(-1)).partida_cambiada);
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == 39);
}

// Con la espera del fin en marcha: confirmar_fin() no hace nada viendo GUARDADO (ni la
// pierde) y, al volver, se pide otra vez (fin_pendiente). En el fin bloqueado, el
// bloqueo se puede quitar viendo GUARDADO.
static void prueba_recibido_fin() {
  GestorPantallas g = duelo();
  g.atender(rueda(-20));   // J1 a 0: espera del fin
  COMPROBAR(g.fin_pendiente());
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.fin_pendiente() && g.pantalla() == Pantalla::Recibido);
  Reaccion r = g.cerrar_recibido();
  COMPROBAR(r.pantalla_cambiada && r.fin_pendiente);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(g.fin_bloqueado());

  // En el fin, aún bloqueado: GUARDADO, el desbloqueo llega y al volver ya responde.
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  g.desbloquear_fin();
  COMPROBAR(!g.fin_bloqueado());
  g.cerrar_recibido();
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);   // ya no está bloqueado
}

// FORMATO › JUEGO: la primera página, con el nombre del activo; la rueda pasa por los
// que valen (con tope); deslizar o salir vuelven al activo; tocar con otro, la pregunta
// (paso 48.9, en prueba_pregunta_cambiar).
static void prueba_formato_juego() {
  GestorPantallas g(juego_magic(), magic_commander());
  // Sin catálogo, solo el activo, con los nombres de la definición.
  COMPROBAR(g.juegos() == 1 && g.juego_activo() == 0 && igual(g.juego_id(0), "magic"));
  g.cargar_catalogo(catalogo_de_prueba());
  COMPROBAR(g.juegos() == 3);   // el que no vale no está
  COMPROBAR(igual(g.juego_id(0), "catan") && igual(g.juego_id(1), "magic") &&
            igual(g.juego_id(2), "zombis"));
  COMPROBAR(g.juego_activo() == 1 && g.juego_elegido() == 1 && !g.juego_cambiado());
  COMPROBAR(igual(g.juego_nombre(2), "ZOMBIS") && igual(g.juego_id(3), ""));

  Reaccion r = entrar_en_formato(g);
  COMPROBAR(cambio_con_clic(r));
  PaginaMenu p = g.pagina();
  COMPROBAR(p.seccion == SeccionMenu::Formato && p.icono == IconoMenu::Cartas);
  COMPROBAR(igual(p.rotulo, "JUEGO") && p.detalle == DetallePagina::Nombre);
  COMPROBAR(igual(p.texto, "MAGIC") && p.opciones == MAGIC_FORMATO_PAGINAS);
  COMPROBAR(p.seleccion == 0);
  // La rueda: a ZOMBIS, tope, y de vuelta hasta CATAN, tope.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && !r.guardar_config);
  COMPROBAR(igual(g.pagina().texto, "ZOMBIS") && g.juego_cambiado());
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);
  COMPROBAR(g.atender(rueda(-5)).vibracion == DOBLE);
  COMPROBAR(igual(g.pagina().texto, "CATAN") && g.juego_elegido() == 0);
  COMPROBAR(g.config_en_edicion() == magic_commander());   // la config, igual
  // Tocar con otro elegido: la pregunta (pasos 48.9 y 53.2); VOLVER (la tercera) vuelve
  // con CATAN elegido.
  COMPROBAR(cambio_con_clic(g.atender(TOQUE)) && g.pantalla() == Pantalla::Pregunta);
  g.atender(rueda(2));
  COMPROBAR(cambio_con_clic(g.atender(TOQUE)));
  COMPROBAR(g.pantalla() == Pantalla::Formato && igual(g.pagina().texto, "CATAN"));
  // Deslizar a otra página y volver: otra vez el activo.
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_formato() == FilaMagic::Modo && !g.juego_cambiado());   // MODO (paso 65)
  g.atender(deslizar(Direccion::Arriba));
  COMPROBAR(igual(g.pagina().texto, "MAGIC"));
  // Con el activo, mantener sale (sin guardar: nada cambió); tocar pregunta (paso 53.2).
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && !r.guardar_config);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  // Salir desde otra página con otro elegido tampoco lo deja elegido.
  g.atender(TOQUE);
  g.atender(rueda(1));
  COMPROBAR(g.juego_cambiado());
  g.atender(deslizar(Direccion::Abajo));
  g.atender(LARGA);
  COMPROBAR(!g.juego_cambiado() && g.pantalla() == Pantalla::MenuPrincipal);
  g.atender(TOQUE);
  COMPROBAR(igual(g.pagina().texto, "MAGIC"));

  // En inglés, "GAME".
  AjustesPantalla a;
  a.idioma = Idioma::En;
  g.cargar_ajustes(a);
  COMPROBAR(igual(g.pagina().rotulo, "GAME"));
}

// Con un solo juego, la rueda no cambia nada: el tope. Y el activo que ya no está en el
// catálogo (borrado por el USB) se sigue ofreciendo, en su sitio por id.
static void prueba_formato_juego_casos() {
  GestorPantallas g(juego_magic(), magic_commander());
  entrar_en_formato(g);
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);
  COMPROBAR(!g.juego_cambiado() && igual(g.pagina().texto, "MAGIC"));

  CatalogoJuegos c;
  c.entradas[0] = entrada_juego("catan", "CATAN");
  c.entradas[1] = entrada_juego("zombis", "ZOMBIS");
  c.n = 2;
  g.cargar_catalogo(c);
  COMPROBAR(g.juegos() == 3 && g.juego_activo() == 1 && igual(g.juego_id(1), "magic"));
  COMPROBAR(igual(g.juego_nombre(1), "MAGIC"));

  // Lleno de otros (8): el activo cabe igual (sale el último).
  CatalogoJuegos lleno;
  for (int k = 0; k < JUEGOS_MAX; k++) {
    const char id[] = {'a', static_cast<char>('0' + k), '\0'};
    lleno.entradas[k] = entrada_juego(id, "A");
  }
  lleno.n = JUEGOS_MAX;
  g.cargar_catalogo(lleno);
  COMPROBAR(g.juegos() == JUEGOS_MAX && igual(g.juego_id(g.juego_activo()), "magic"));

  // La definición vacía (SIN JUEGOS): ninguno, y no se rompe.
  static const DefinicionJuego vacia{};
  GestorPantallas v(vacia, serie_sin_turnos(vacia), nullptr);
  COMPROBAR(v.juegos() == 0 && igual(v.juego_nombre(0), ""));
  v.cargar_catalogo(catalogo_de_prueba());
  COMPROBAR(v.juegos() == 3);
}

// true si p es la página de la pregunta sobre nombre (en español), con n respuestas y la
// respuesta r elegida (la k-ésima), en la sección seccion y con o sin aviso.
static bool es_pregunta(const PaginaMenu &p, const char *nombre, int n, int k,
                        RespuestaJuego r, SeccionMenu seccion, bool aviso) {
  const char *respuesta = "VOLVER";
  IconoMenu icono = IconoMenu::Cartas;
  if (r == RespuestaJuego::Cambiar) {
    respuesta = "CAMBIAR";
    icono = IconoMenu::Reiniciar;
  } else if (r == RespuestaJuego::Borrar) {
    respuesta = "BORRAR";
    icono = IconoMenu::Papelera;
  }
  return p.detalle == DetallePagina::Pregunta && p.seccion == seccion &&
         p.icono == icono && igual(p.rotulo, "JUEGO") && igual(p.texto2, nombre) &&
         igual(p.texto, respuesta) && p.opciones == n && p.seleccion == k &&
         igual(p.aviso, aviso ? "SE PIERDE LA PARTIDA" : "");
}

// true si p es la página de la confirmación del borrado de nombre (en español), con SÍ o
// NO elegido y con o sin aviso: siempre la papelera, "BORRAR" y en coral, con la
// respuesta en forma de pregunta.
static bool es_confirmacion(const PaginaMenu &p, const char *nombre, bool si, bool aviso) {
  return p.detalle == DetallePagina::Pregunta && p.seccion == SeccionMenu::Herramientas &&
         p.icono == IconoMenu::Papelera && igual(p.rotulo, "BORRAR") &&
         igual(p.texto2, nombre) && igual(p.texto, si ? "¿SÍ?" : "¿NO?") && p.opciones == PAGINA_CONFIRMACION_OPCIONES &&
         p.seleccion == (si ? PAGINA_CONFIRMACION_SI : 0) &&
         igual(p.aviso, aviso ? "SE PIERDE LA PARTIDA" : "");
}

// La pregunta de FORMATO › JUEGO con otro elegido (pasos 48.9 y 53.2): tocar la abre, en
// CAMBIAR y en azul (sin partida), con tres respuestas: CAMBIAR, BORRAR y VOLVER. La
// rueda (o deslizar) las recorre con tope, sin dar la vuelta. CAMBIAR pide cambiar_juego,
// sin salir de la pregunta ni pedir nada más (el resto es del .ino). VOLVER o la
// pulsación larga vuelven a FORMATO › JUEGO, con lo que hubiera elegido.
static void prueba_pregunta_cambiar() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.cargar_catalogo(catalogo_de_prueba());
  entrar_en_formato(g);
  g.atender(rueda(1));   // ZOMBIS
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Pregunta);
  COMPROBAR(!r.cambiar_juego && !r.borrar_juego);
  COMPROBAR(igual(pantalla_nombre(g.pantalla()), "PREGUNTA"));
  COMPROBAR(g.respuestas() == 3 && g.respuesta() == RespuestaJuego::Cambiar);
  COMPROBAR(igual(g.juego_preguntado(), "zombis") && !g.juego_preguntado_es_activo());
  COMPROBAR(!g.pregunta_con_aviso());
  COMPROBAR(es_pregunta(g.pagina(), "ZOMBIS", 3, 0, RespuestaJuego::Cambiar,
                        SeccionMenu::Formato, false));
  // Atrás desde CAMBIAR: tope, sin dar la vuelta a VOLVER.
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE && g.respuesta() == RespuestaJuego::Cambiar);
  // La rueda: BORRAR (coral, sin aviso), VOLVER (azul, las cartas) y tope.
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada);
  COMPROBAR(es_pregunta(g.pagina(), "ZOMBIS", 3, 1, RespuestaJuego::Borrar,
                        SeccionMenu::Herramientas, false));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && g.respuesta() == RespuestaJuego::Volver);
  COMPROBAR(es_pregunta(g.pagina(), "ZOMBIS", 3, 2, RespuestaJuego::Volver,
                        SeccionMenu::Formato, false));
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == DOBLE && g.respuesta() == RespuestaJuego::Volver);
  // Deslizar, igual que la rueda.
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(g.respuesta() == RespuestaJuego::Borrar);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && g.respuesta() == RespuestaJuego::Volver);
  // VOLVER: a FORMATO › JUEGO, con ZOMBIS aún elegido.
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Formato);
  COMPROBAR(!r.cambiar_juego && !r.borrar_juego);
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
  COMPROBAR(igual(g.pagina().texto, "ZOMBIS") && g.juego_cambiado());
  // Se vuelve a abrir en CAMBIAR, aunque la última vez se llegase a otra.
  g.atender(TOQUE);
  COMPROBAR(g.respuesta() == RespuestaJuego::Cambiar && g.pagina().seleccion == 0);
  // La pulsación larga en la pregunta vuelve, esté donde esté (CAMBIAR, BORRAR o VOLVER).
  for (int k = 0; k < 3; k++) {
    if (k > 0) {
      g.atender(TOQUE);
      g.atender(rueda(k));
    }
    COMPROBAR(g.pantalla() == Pantalla::Pregunta && g.pagina().seleccion == k);
    r = g.atender(LARGA);
    COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Formato);
    COMPROBAR(!r.cambiar_juego && !r.borrar_juego);
    COMPROBAR(igual(g.pagina().texto, "ZOMBIS"));
  }
  // CAMBIAR: cambiar_juego, con Doble, y se queda en la pregunta.
  g.atender(TOQUE);
  r = g.atender(TOQUE);
  COMPROBAR(r.cambiar_juego && !r.borrar_juego && r.vibracion == DOBLE);
  COMPROBAR(!r.pantalla_cambiada && !r.borrar_partida && !r.guardar_config);
  COMPROBAR(g.pantalla() == Pantalla::Pregunta && igual(g.juego_preguntado(), "zombis"));
  // Si el .ino no puede, cancelar_pregunta() vuelve a FORMATO › JUEGO, en el activo.
  r = g.cancelar_pregunta();
  COMPROBAR(r.pantalla_cambiada && r.vibracion == NINGUNA);
  COMPROBAR(g.pantalla() == Pantalla::Formato && igual(g.pagina().texto, "MAGIC"));
  COMPROBAR(nada(g.cancelar_pregunta()));   // fuera de la pregunta, nada

  // Con una partida en curso: CAMBIAR, en coral y con el aviso; BORRAR uno que no es el
  // activo, sin aviso; VOLVER, sin aviso y en azul. En inglés, sus textos.
  GestorPantallas h(juego_magic(), magic_commander());
  h.cargar_catalogo(catalogo_de_prueba());
  empezar_a_medias(h);
  h.atender(LARGA);       // la pausa
  h.atender(rueda(3));    // SALIR AL MENÚ
  h.atender(TOQUE);
  entrar_en_formato(h);
  h.atender(rueda(-1));   // CATAN
  h.atender(TOQUE);
  COMPROBAR(h.pregunta_con_aviso());
  COMPROBAR(es_pregunta(h.pagina(), "CATAN", 3, 0, RespuestaJuego::Cambiar,
                        SeccionMenu::Herramientas, true));
  h.atender(rueda(1));
  COMPROBAR(!h.pregunta_con_aviso());
  COMPROBAR(es_pregunta(h.pagina(), "CATAN", 3, 1, RespuestaJuego::Borrar,
                        SeccionMenu::Herramientas, false));
  h.atender(rueda(1));
  COMPROBAR(!h.pregunta_con_aviso());
  COMPROBAR(es_pregunta(h.pagina(), "CATAN", 3, 2, RespuestaJuego::Volver,
                        SeccionMenu::Formato, false));
  AjustesPantalla a;
  a.idioma = Idioma::En;
  h.cargar_ajustes(a);
  COMPROBAR(igual(h.pagina().texto, "BACK"));
  h.atender(rueda(-2));
  const PaginaMenu en = h.pagina();
  COMPROBAR(igual(en.rotulo, "GAME") && igual(en.texto, "SWITCH"));
  COMPROBAR(igual(en.aviso, "GAME WILL BE LOST") && igual(en.texto2, "CATAN"));
  // CAMBIAR no toca la partida: la borra el .ino al reiniciar.
  r = h.atender(TOQUE);
  COMPROBAR(r.cambiar_juego && !r.borrar_partida);
  COMPROBAR(h.partida_en_curso() && sigue_a_medias(h));
}

// BORRAR (pasos 48.10 y 53.2): la segunda respuesta con otro elegido; con el activo
// elegido, la pregunta solo tiene BORRAR y VOLVER (CAMBIAR al que ya se juega no tiene
// sentido) y llega en BORRAR. Tocar BORRAR no borra: abre la confirmación, en NO. NO o la
// pulsación larga vuelven a FORMATO › JUEGO con el mismo elegido, sin borrar; SÍ pide
// borrar_juego: si no es el activo, vuelve a FORMATO › JUEGO; si lo es, se queda (el
// .ino reinicia con el siguiente), con el aviso si hay partida. Con un solo juego, tocar
// da un tope y nada más (no se borra el último). Mantener en JUEGO vuelve al menú: ya no
// pregunta nada (paso 53.2: mantener nunca borra).
static void prueba_pregunta_borrar() {
  GestorPantallas g(juego_magic(), magic_commander());
  entrar_en_formato(g);
  Reaccion r = g.atender(TOQUE);   // solo MAGIC
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada && !r.borrar_juego);
  COMPROBAR(g.pantalla() == Pantalla::Formato && !r.guardar_config);

  g.cargar_catalogo(catalogo_de_prueba());
  g.atender(rueda(-1));   // CATAN
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Pregunta);
  COMPROBAR(igual(g.juego_preguntado(), "catan"));
  COMPROBAR(!g.juego_preguntado_es_activo());
  g.atender(rueda(1));   // BORRAR
  COMPROBAR(g.respuesta() == RespuestaJuego::Borrar && !g.pregunta_con_aviso());
  COMPROBAR(es_pregunta(g.pagina(), "CATAN", 3, 1, RespuestaJuego::Borrar,
                        SeccionMenu::Herramientas, false));
  // BORRAR: la confirmación, en NO, sin borrar todavía.
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Confirmacion);
  COMPROBAR(!r.borrar_juego && !r.cambiar_juego && !r.guardar_config);
  COMPROBAR(igual(pantalla_nombre(g.pantalla()), "CONFIRMAR BORRADO"));
  COMPROBAR(!g.confirmacion_si() && !g.confirmacion_con_aviso());
  COMPROBAR(es_confirmacion(g.pagina(), "CATAN", false, false));
  // La rueda: tope atrás desde NO, SÍ, tope; deslizar, igual.
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE && !g.confirmacion_si());
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && g.confirmacion_si());
  COMPROBAR(es_confirmacion(g.pagina(), "CATAN", true, false));
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE && g.confirmacion_si());
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC);
  COMPROBAR(!g.confirmacion_si());
  // NO: a FORMATO › JUEGO, con CATAN aún elegido, sin borrar.
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Formato);
  COMPROBAR(!r.borrar_juego && !r.cambiar_juego);
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
  COMPROBAR(igual(g.pagina().texto, "CATAN") && g.juego_cambiado());
  // Mantener en la confirmación, también con SÍ elegido: vuelve igual, sin borrar.
  g.atender(TOQUE);
  g.atender(rueda(1));
  g.atender(TOQUE);      // la confirmación, otra vez en NO
  COMPROBAR(g.pantalla() == Pantalla::Confirmacion && !g.confirmacion_si());
  g.atender(rueda(1));   // SÍ
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Formato);
  COMPROBAR(!r.borrar_juego && igual(g.pagina().texto, "CATAN"));
  // SÍ: borrar_juego, con Doble, y a FORMATO › JUEGO (sin cambiar_juego ni guardar nada).
  g.atender(TOQUE);
  g.atender(rueda(1));
  g.atender(TOQUE);
  g.atender(rueda(1));
  r = g.atender(TOQUE);
  COMPROBAR(r.borrar_juego && !r.cambiar_juego && r.vibracion == DOBLE);
  COMPROBAR(r.pantalla_cambiada && !r.borrar_partida && !r.guardar_config);
  COMPROBAR(g.pantalla() == Pantalla::Formato && igual(g.juego_preguntado(), "catan"));
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
  // El .ino carga el catálogo sin él: lo elegido vuelve al activo.
  CatalogoJuegos c = catalogo_de_prueba();
  catalogo_quitar(c, "catan");
  g.cargar_catalogo(c);
  COMPROBAR(g.juegos() == 2 && igual(g.pagina().texto, "MAGIC"));
  COMPROBAR(g.juego_activo() == 0 && igual(g.juego_id(1), "zombis"));

  // Con el activo elegido: BORRAR y VOLVER, sin CAMBIAR, en BORRAR.
  r = g.atender(TOQUE);   // MAGIC
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Pregunta);
  COMPROBAR(g.juego_preguntado_es_activo() && g.respuestas() == 2);
  COMPROBAR(es_pregunta(g.pagina(), "MAGIC", 2, 0, RespuestaJuego::Borrar,
                        SeccionMenu::Herramientas, false));
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);   // tope, sin dar la vuelta
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);
  COMPROBAR(es_pregunta(g.pagina(), "MAGIC", 2, 1, RespuestaJuego::Volver,
                        SeccionMenu::Formato, false));
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);   // tope
  COMPROBAR(g.respuesta() == RespuestaJuego::Volver);
  // VOLVER: vuelve, en MAGIC.
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && !r.borrar_juego && g.pantalla() == Pantalla::Formato);
  COMPROBAR(igual(g.pagina().texto, "MAGIC"));

  // Mantener en JUEGO: al menú, en FORMATO, como en las demás páginas; nunca pregunta.
  g.atender(rueda(1));   // ZOMBIS, sin confirmar
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(!r.borrar_juego && !r.cambiar_juego);
  COMPROBAR(g.juego_elegido() == g.juego_activo());
  entrar_en_formato(g);
  r = g.atender(LARGA);   // con el activo elegido, igual
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(!r.borrar_juego);

  // El activo, con una partida en curso: BORRAR, sin aviso en la pregunta; la
  // confirmación lo lleva (con NO y con SÍ), y SÍ se queda en ella.
  GestorPantallas h(juego_magic(), magic_commander());
  h.cargar_catalogo(catalogo_de_prueba());
  empezar_a_medias(h);
  h.atender(LARGA);
  h.atender(rueda(3));   // SALIR AL MENÚ
  h.atender(TOQUE);
  entrar_en_formato(h);
  h.atender(TOQUE);      // MAGIC, el activo
  COMPROBAR(h.juego_preguntado_es_activo() && !h.pregunta_con_aviso());
  COMPROBAR(es_pregunta(h.pagina(), "MAGIC", 2, 0, RespuestaJuego::Borrar,
                        SeccionMenu::Herramientas, false));
  h.atender(TOQUE);      // la confirmación
  COMPROBAR(h.pantalla() == Pantalla::Confirmacion && h.confirmacion_con_aviso());
  COMPROBAR(es_confirmacion(h.pagina(), "MAGIC", false, true));
  h.atender(rueda(1));
  COMPROBAR(es_confirmacion(h.pagina(), "MAGIC", true, true));
  // En inglés, sus textos.
  AjustesPantalla a;
  a.idioma = Idioma::En;
  h.cargar_ajustes(a);
  const PaginaMenu en = h.pagina();
  COMPROBAR(igual(en.rotulo, "DELETE") && igual(en.texto, "YES?"));
  COMPROBAR(igual(en.aviso, "GAME WILL BE LOST"));
  h.cargar_ajustes(AjustesPantalla{});
  r = h.atender(TOQUE);
  COMPROBAR(r.borrar_juego && r.vibracion == DOBLE && !r.pantalla_cambiada);
  COMPROBAR(h.pantalla() == Pantalla::Confirmacion);
  COMPROBAR(h.partida_en_curso() && sigue_a_medias(h));
  // Mientras tanto llega otro catálogo (el USB): la confirmación sigue siendo de MAGIC.
  h.cargar_catalogo(c);
  COMPROBAR(igual(h.juego_preguntado(), "magic") && igual(h.pagina().texto2, "MAGIC"));
  // GUARDADO encima de la confirmación vuelve a ella, con lo elegido.
  h.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(h.pantalla() == Pantalla::Recibido);
  h.cerrar_recibido();
  COMPROBAR(h.pantalla() == Pantalla::Confirmacion && h.confirmacion_si());
  // Si el .ino no puede borrar, cancelar_pregunta() también vuelve desde aquí.
  r = h.cancelar_pregunta();
  COMPROBAR(r.pantalla_cambiada && h.pantalla() == Pantalla::Formato);
  COMPROBAR(igual(h.pagina().texto, "MAGIC"));
}

// CAMBIANDO (paso 53.2): tras CAMBIAR (o SÍ al borrar el activo) el .ino apunta el
// juego siguiente y llama a mostrar_cambiando(): se ve "CAMBIANDO" con el nombre del
// siguiente y el tramo que gira, y ahí se queda hasta el reinicio, sin atender nada (ni
// GUARDADO). Solo se llega desde la pregunta o la confirmación; si el .ino no puede,
// cancelar_pregunta() también vuelve desde aquí.
static bool es_cambiando(const PaginaMenu &p, const char *nombre, const char *rotulo) {
  return p.seccion == SeccionMenu::Formato && p.icono == IconoMenu::Reiniciar &&
         igual(p.rotulo, rotulo) && p.detalle == DetallePagina::Nombre &&
         igual(p.texto, nombre) && p.opciones == 1 && p.giro && p.texto2[0] == '\0' &&
         p.aviso[0] == '\0' && p.jugador == -1 && p.color == -1;
}

static void prueba_cambiando() {
  const CatalogoJuegos c = catalogo_de_prueba();
  GestorPantallas g(juego_magic(), magic_commander());
  g.cargar_catalogo(c);
  // Fuera de la pregunta, nada (tampoco en FORMATO).
  COMPROBAR(nada(g.mostrar_cambiando(&c.entradas[3])));
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  entrar_en_formato(g);
  COMPROBAR(nada(g.mostrar_cambiando(&c.entradas[3])));
  COMPROBAR(!g.pagina().giro);   // ninguna otra página gira
  g.atender(rueda(1));   // ZOMBIS
  g.atender(TOQUE);      // la pregunta, en CAMBIAR
  COMPROBAR(!g.pagina().giro);
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.cambiar_juego && g.pantalla() == Pantalla::Pregunta);
  // El .ino ya lo ha apuntado: CAMBIANDO, sin vibrar (ya vibró Doble al confirmar).
  r = g.mostrar_cambiando(&c.entradas[3]);
  COMPROBAR(r.pantalla_cambiada && r.vibracion == NINGUNA && !r.cambiar_juego);
  COMPROBAR(g.pantalla() == Pantalla::Cambiando);
  COMPROBAR(igual(pantalla_nombre(g.pantalla()), "CAMBIANDO"));
  COMPROBAR(es_cambiando(g.pagina(), "ZOMBIS", "CAMBIANDO"));
  AjustesPantalla a;
  a.idioma = Idioma::En;
  g.cargar_ajustes(a);
  COMPROBAR(es_cambiando(g.pagina(), "ZOMBIS", "SWITCHING"));   // el nombre, sin traducir
  g.cargar_ajustes(AjustesPantalla{});
  // Nada lo saca de ahí: ni la rueda, ni deslizar, ni tocar, ni mantener, ni GUARDADO,
  // ni otro mostrar_cambiando().
  const Entrada entradas[] = {rueda(1), rueda(-1), deslizar(Direccion::Abajo),
                              deslizar(Direccion::Arriba), TOQUE, LARGA};
  for (const Entrada &e : entradas) {
    COMPROBAR(nada(g.atender(e)));
    COMPROBAR(g.pantalla() == Pantalla::Cambiando);
  }
  COMPROBAR(nada(g.mostrar_recibido(entrada_juego("catan", "CATAN"))));
  COMPROBAR(nada(g.cerrar_recibido()));
  COMPROBAR(nada(g.mostrar_cambiando(&c.entradas[0])));
  COMPROBAR(g.pantalla() == Pantalla::Cambiando && igual(g.pagina().texto, "ZOMBIS"));
  // Si el .ino no puede reiniciar, de vuelta a FORMATO › JUEGO, en el activo.
  r = g.cancelar_pregunta();
  COMPROBAR(r.pantalla_cambiada && g.pantalla() == Pantalla::Formato);
  COMPROBAR(igual(g.pagina().texto, "MAGIC") && !g.pagina().giro);

  // Borrar el activo (con SÍ): CAMBIANDO con el siguiente; sin siguiente (nullptr: no
  // queda ninguno que valga), sin nombre.
  GestorPantallas h(juego_magic(), magic_commander());
  h.cargar_catalogo(c);
  entrar_en_formato(h);
  h.atender(TOQUE);      // MAGIC, el activo: BORRAR
  h.atender(TOQUE);      // la confirmación, en NO
  h.atender(rueda(1));   // SÍ
  r = h.atender(TOQUE);
  COMPROBAR(r.borrar_juego && h.pantalla() == Pantalla::Confirmacion);
  r = h.mostrar_cambiando(nullptr);
  COMPROBAR(r.pantalla_cambiada && h.pantalla() == Pantalla::Cambiando);
  COMPROBAR(es_cambiando(h.pagina(), "", "CAMBIANDO"));
}

// La espera antes del reinicio deja ver CAMBIANDO girando (medido en la placa, paso
// 53.2): unos 50 ms el primer fotograma y luego uno cada 33 ms. Lo que gira el tramo en
// el resto tiene que verse (al menos su largo), sin que la espera crezca de más.
static void prueba_espera_reinicio() {
  constexpr uint32_t primer_fotograma_ms = 50;
  const uint32_t girando = REINICIO_ESPERA_MS - primer_fotograma_ms;
  COMPROBAR(girando * 360 / PAGINA_GIRO_VUELTA_MS >= PAGINA_GIRO_TRAMO);
  COMPROBAR(girando / 33 >= 6);   // varios fotogramas, no uno o dos
  COMPROBAR(REINICIO_ESPERA_MS <= 500);
}

// Paso 53: en las páginas con un valor que se gira (FORMATO salvo JUEGO, CONTADORES y
// COLORES; los contadores y COLOR Jn por dentro; todas las de DISPOSITIVO) tocar no hace
// nada: ni cambia de pantalla ni vibra ni guarda, aunque haya algo editado. Mantener sale
// como antes.
static void prueba_toque_con_valor() {
  // FORMATO: cada página con valor, con algo editado para que salir tuviera que guardar.
  for (int f = 0; f < MAGIC_FORMATO_FILAS; f++) {
    const FilaFormato fila = config_fila(juego_magic(), f);
    if (fila == FilaMagic::GrupoJugadores || fila == FilaMagic::Contadores) continue;
    GestorPantallas g(juego_magic(), magic_commander());
    entrar_en_formato(g);   // en JUEGO: una más para llegar a la fila f
    for (int i = 0; i <= f; i++) g.atender(deslizar(Direccion::Abajo));
    COMPROBAR(g.fila_formato() == fila);
    const bool subir = fila == FilaMagic::Vista || fila == FilaMagic::Turnos || fila == FilaMagic::Modo;
    g.atender(rueda(subir ? 1 : -1));
    const ConfigPartida editada = g.config_en_edicion();
    COMPROBAR(!(editada == magic_commander()));
    COMPROBAR(nada(g.atender(TOQUE)));
    COMPROBAR(nada(g.atender(TOQUE)));
    COMPROBAR(g.pantalla() == Pantalla::Formato && g.fila_formato() == fila);
    COMPROBAR(g.config_en_edicion() == editada && g.config() == magic_commander());
    const Reaccion r = g.atender(LARGA);
    COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.guardar_config);
    COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
    COMPROBAR(igual(g.pagina().rotulo, "FORMATO"));
  }

  // CONTADORES, en cada uno de dentro.
  for (int k = 0; k < MAGIC_CONTADORES_AJUSTE; k++) {
    GestorPantallas g(juego_magic(), magic_commander());
    ir_a_formato(g);
    ir_a_contador(g, k);
    g.atender(rueda(-1));
    COMPROBAR(nada(g.atender(TOQUE)));
    COMPROBAR(g.pantalla() == Pantalla::Contadores);
    COMPROBAR(g.fila_contador() == config_contador_fila(juego_magic(), k));
    const Reaccion r = g.atender(LARGA);
    COMPROBAR(cambio_con_clic(r));   // a FORMATO, sin guardar
    COMPROBAR(g.pantalla() == Pantalla::Formato);
    COMPROBAR(g.fila_formato() == FilaMagic::Contadores);
  }

  // CUÁNTOS (paso 62).
  {
    GestorPantallas g(juego_magic(), magic_commander());
    ir_a_formato(g);
    ir_a_cuantos(g);
    g.atender(rueda(-1));
    COMPROBAR(nada(g.atender(TOQUE)));
    COMPROBAR(g.pantalla() == Pantalla::Jugadores && g.jugador_formato() == -1);
  }

  // DISPOSITIVO, en cada página de ajuste (VERSIÓN, que no lo es: prueba_version; IMPRESORA
  // tampoco, y tocar busca: el gestor la atiende en F5).
  for (int f = 0; f < AJUSTES_FILAS; f++) {
    if (static_cast<AjustePantalla>(f) == AjustePantalla::Version) continue;
    if (static_cast<AjustePantalla>(f) == AjustePantalla::Impresora) continue;
    GestorPantallas g(juego_magic(), magic_commander());
    ir_a_ajustes(g);
    bajar_hasta(g, static_cast<AjustePantalla>(f));
    // Uno que cambie: −1, o +1 si ya está en su tope de abajo (IDIOMA, en ESPAÑOL).
    if (g.atender(rueda(-1)).vibracion != CLIC) g.atender(rueda(1));
    const AjustesPantalla editados = g.ajustes_en_edicion();
    COMPROBAR(!(editados == AjustesPantalla{}));
    COMPROBAR(nada(g.atender(TOQUE)));
    COMPROBAR(g.pantalla() == Pantalla::Dispositivo);
    COMPROBAR(g.fila_ajustes() == static_cast<AjustePantalla>(f));
    COMPROBAR(g.ajustes_en_edicion() == editados && g.ajustes() == AjustesPantalla{});
    const Reaccion r = g.atender(LARGA);
    COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.guardar_ajustes);
    COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
    // En IDIOMA ya ha cambiado a inglés al guardarse.
    COMPROBAR(igual(g.pagina().rotulo, "DISPOSITIVO") || igual(g.pagina().rotulo, "DEVICE"));
  }

  // En JUEGO con el activo, tocar es "adelante": la pregunta, en BORRAR, sin salir de
  // FORMATO (con dos o más juegos; con uno solo, prueba_pregunta_borrar).
  GestorPantallas g(juego_magic(), magic_commander());
  g.cargar_catalogo(catalogo_de_prueba());
  ir_a_formato(g);
  g.atender(deslizar(Direccion::Arriba));   // MODO (paso 65)
  g.atender(deslizar(Direccion::Arriba));   // JUEGO
  COMPROBAR(g.fila_formato().tipo == TipoFilaFormato::Juego);
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && !r.guardar_config);
  COMPROBAR(g.pantalla() == Pantalla::Pregunta && g.respuesta() == RespuestaJuego::Borrar);
}

// Una placa sin Bluetooth (el P4, plan_placa_p4 P13): DISPOSITIVO salta de IDIOMA a VERSIÓN, sin
// BLUETOOTH ni IMPRESORA, y los puntos cuentan 7 páginas (desde VIBRACIÓN, paso 82.1, que va antes
// de BLUETOOTH y no cambia la cuenta de lo que se salta).
static void prueba_dispositivo_sin_ble() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.usar_ble(false);
  ir_a_ajustes(g);
  const AjustePantalla orden[] = {AjustePantalla::Brillo,    AjustePantalla::Atenuar,
                                  AjustePantalla::Apagar,    AjustePantalla::Vibracion,
                                  AjustePantalla::Bateria,   AjustePantalla::Idioma,
                                  AjustePantalla::Version};
  static_assert(sizeof orden / sizeof orden[0] == 7);
  COMPROBAR(AJUSTES_FILAS - 2 == 7);
  for (int f = 0; f < 7; f++) {
    COMPROBAR(g.fila_ajustes() == orden[f]);
    COMPROBAR(g.pagina().seleccion == f && g.pagina().opciones == AJUSTES_FILAS - 2);
    g.atender(deslizar(Direccion::Abajo));
  }
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Version);   // con tope: no hay octava
  // Con BLE (la S3, el de serie), las 9.
  COMPROBAR(AJUSTES_FILAS == 9);
  g.usar_ble(true);
  for (int f = 0; f < AJUSTES_FILAS; f++) g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Version);
  COMPROBAR(g.pagina().seleccion == AJUSTES_FILAS - 1);
}

// VIBRACIÓN (paso 82.1): SÍ de serie; la rueda la pasa a NO y a SÍ con un clic, y con tope un doble
// (el gestor pide la vibración como en cualquier ajuste: quien la calla con NO es vibrar() del .ino,
// que mira ajustes_en_edicion(), así que el clic de pasar a NO no suena y el de pasar a SÍ sí).
// Mantener guarda; tocar no hace nada.
static void prueba_dispositivo_vibracion() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  bajar_hasta(g, AjustePantalla::Vibracion);
  COMPROBAR(g.pagina().seleccion == 3 && g.pagina().opciones == AJUSTES_FILAS);
  COMPROBAR(es_de_ajustes(g.pagina(), "VIBRACIÓN", IconoMenu::Vibracion, "SÍ"));
  COMPROBAR(g.ajustes_en_edicion().vibracion);
  Reaccion r = g.atender(rueda(1));   // ya en SÍ: tope
  COMPROBAR(r.vibracion == DOBLE && g.ajustes_en_edicion().vibracion && !r.guardar_ajustes);
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC && !g.ajustes_en_edicion().vibracion && !r.luz_cambiada);
  COMPROBAR(es_de_ajustes(g.pagina(), "VIBRACIÓN", IconoMenu::Vibracion, "NO"));
  COMPROBAR(g.ajustes().vibracion);   // aún sin guardar
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == DOBLE && !g.ajustes_en_edicion().vibracion);
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && g.ajustes_en_edicion().vibracion);
  r = g.atender(rueda(-1));
  COMPROBAR(nada(g.atender(TOQUE)));
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(!g.ajustes().vibracion);
  // Lo demás, sin tocar.
  AjustesPantalla esperado;
  esperado.vibracion = false;
  COMPROBAR(g.ajustes() == esperado);
  // En inglés, su rótulo.
  GestorPantallas e(juego_magic(), magic_commander());
  AjustesPantalla en;
  en.idioma = Idioma::En;
  e.cargar_ajustes(en);
  ir_a_ajustes(e);
  bajar_hasta(e, AjustePantalla::Vibracion);
  COMPROBAR(es_de_ajustes(e.pagina(), "VIBRATION", IconoMenu::Vibracion, "YES"));
}

// La pista "gira el borde" (53.7): desde el paso 60.1 sale siempre en las páginas con
// flechas (antes dependía de un ajuste), y nunca en las que no las tienen (VERSIÓN, los menús,
// CONTADORES).
static void prueba_pista_siempre() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  for (int f = 0; f < AJUSTES_FILAS; f++) {
    const PaginaMenu p = g.pagina();
    COMPROBAR(p.pista == (g.fila_ajustes() != AjustePantalla::Version &&
                          g.fila_ajustes() != AjustePantalla::Impresora));
    COMPROBAR(p.pista == (p.flecha_mas != FlechaGiro::Ninguna));
    g.atender(deslizar(Direccion::Abajo));
  }
  g.atender(LARGA);
  // En el menú no hay flechas ni pista; en FORMATO, sí en las páginas con flechas.
  COMPROBAR(!g.pagina().pista);
  g.atender(rueda(-1));   // de DISPOSITIVO a FORMATO
  ir_a_formato(g);
  COMPROBAR(g.pantalla() == Pantalla::Formato);
  // JUGADORES (paso 62): sin flechas ni pista (los círculos); en CUÁNTOS, sí.
  COMPROBAR(g.pagina().flecha_mas == FlechaGiro::Ninguna && !g.pagina().pista);
  ir_a_cuantos(g);
  COMPROBAR(g.pagina().flecha_mas != FlechaGiro::Ninguna && g.pagina().pista);
  g.atender(deslizar(Direccion::Abajo));             // JUGADOR 1: lleva a otra (paso 64)
  COMPROBAR(g.pagina().flecha_mas == FlechaGiro::Ninguna && !g.pagina().pista);
  g.atender(TOQUE);                                  // su NOMBRE
  COMPROBAR(g.pagina().flecha_mas != FlechaGiro::Ninguna && g.pagina().pista);
  g.atender(deslizar(Direccion::Abajo));             // su COLOR
  COMPROBAR(g.pagina().flecha_mas != FlechaGiro::Ninguna && g.pagina().pista);
  g.atender(LARGA);
  g.atender(LARGA);
  g.atender(deslizar(Direccion::Abajo));             // CONTADORES
  COMPROBAR(g.pagina().flecha_menos == FlechaGiro::Ninguna && !g.pagina().pista);
  g.atender(deslizar(Direccion::Abajo));             // VISTA
  COMPROBAR(g.pagina().flecha_mas != FlechaGiro::Ninguna && g.pagina().pista);
  g.atender(deslizar(Direccion::Arriba));
  g.atender(deslizar(Direccion::Arriba));
  g.atender(deslizar(Direccion::Arriba));            // JUEGO
  COMPROBAR(g.pagina().detalle == DetallePagina::Nombre && g.pagina().pista);
}

// VERSIÓN (paso 60.1), la última de DISPOSITIVO: "ORBE <ORBE_VERSION>" y el juego activo con
// su versión ("MAGIC V4"), en el idioma de los ajustes en edición. Girar no cambia nada ni
// vibra, tocar no hace nada y mantener vuelve al menú, guardando si cambió otro ajuste.
static void prueba_version() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  Reaccion r = g.atender(rueda(-1));   // BRILLO 3: un cambio sin guardar
  COMPROBAR(r.vibracion == CLIC && r.luz_cambiada);
  bajar_hasta(g, AjustePantalla::Version);
  PaginaMenu p = g.pagina();
  COMPROBAR(p.seccion == SeccionMenu::Dispositivo && p.detalle == DetallePagina::Subtitulo);
  COMPROBAR(igual(p.texto, "ORBE " ORBE_VERSION) && igual(p.texto2, "MAGIC V7"));
  COMPROBAR(juego_magic().version == 7);
  COMPROBAR(!p.pista && p.flecha_menos == FlechaGiro::Ninguna);
  for (int pasos : {1, -1, 4}) {
    COMPROBAR(nada(g.atender(rueda(pasos))));
    COMPROBAR(g.pagina() == p);
  }
  COMPROBAR(nada(g.atender(TOQUE)));
  COMPROBAR(g.pantalla() == Pantalla::Dispositivo && g.pagina() == p);
  // En inglés (el idioma en edición), "VERSION" y las mismas líneas.
  g.atender(deslizar(Direccion::Arriba));   // IMPRESORA
  g.atender(deslizar(Direccion::Arriba));   // BLUETOOTH
  g.atender(deslizar(Direccion::Arriba));   // IDIOMA
  COMPROBAR(g.fila_ajustes() == AjustePantalla::Idioma);
  g.atender(rueda(1));   // ENGLISH
  g.atender(deslizar(Direccion::Abajo));   // BLUETOOTH
  g.atender(deslizar(Direccion::Abajo));   // IMPRESORA
  g.atender(deslizar(Direccion::Abajo));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "VERSION") && igual(p.texto, "ORBE " ORBE_VERSION) &&
            igual(p.texto2, "MAGIC V7"));
  // Mantener vuelve guardando lo que cambió (BRILLO e IDIOMA).
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(g.ajustes().brillo == AJUSTES_BRILLO_DEFECTO - 1 && g.ajustes().idioma == Idioma::En);
  // Sin cambiar nada, mantener no pide guardar.
  ir_a_ajustes(g);
  bajar_hasta(g, AjustePantalla::Version);
  r = g.atender(LARGA);
  COMPROBAR(!r.guardar_ajustes && g.pantalla() == Pantalla::MenuPrincipal);
}

// GUARDADO a mitad del giro de QUIÉN EMPIEZA (paso 56): el .ino corta la animación y el gestor
// da el sorteo por visto; al volver, el elegido, y todo responde.
static void prueba_sorteo_recibido() {
  GestorPantallas g = en_sorteo(magic_commander());
  s_fijo = 102;   // J3
  COMPROBAR(g.atender(toque_en(0, 0)).sorteo);
  COMPROBAR(g.sorteo().estado() == EstadoSorteo::Girando);
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(g.pantalla() == Pantalla::Recibido);
  g.cerrar_recibido();
  COMPROBAR(g.pantalla() == Pantalla::Sorteo);
  COMPROBAR(g.sorteo().estado() == EstadoSorteo::Propuesto && g.sorteo().elegido() == 2);
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE && g.sorteo().elegido() == 2);   // sorteado
  s_fijo = 100;
}

// El menú radial (paso 57): se abre tocando el centro de la mesa (FRENTE) con la marca en el
// contador de la fila; la rueda la mueve con vuelta (Clic, nunca Doble); tocar una opción la
// marca (la marcada, nada); el centro ejecuta: un contador (a su fila), MENÚ (la pausa), DADO y
// AL AZAR (y mantener vuelve a la partida); mantener cierra; deslizar no hace nada; con la espera
// del fin no se abre; GUARDADO encima vuelve a él.
static void prueba_radial() {
  GestorPantallas g(juego_magic(), con_marcadores(magic_commander()), fuente_fija);   // FRENTE 4
  empezar(g);
  Reaccion r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && g.pantalla() == Pantalla::Radial);
  COMPROBAR(!r.guardar_partida_ya && !r.partida_cambiada);
  const ListaRadial &l = g.radial();
  // Paso 70: en un solo anillo, VIDAS, VENENO, COMANDANTE, los 4 marcadores de Magic, DADO,
  // AL AZAR y MENÚ (el último, el 9).
  COMPROBAR(l.n == 10 && l.contadores == 3 && l.marcadores == 4 && g.radial_marca() == 0);
  // La rueda: con vuelta, Clic.
  r = g.atender(rueda(-1));
  COMPROBAR(r.vibracion == CLIC && g.radial_marca() == 9);
  r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && g.radial_marca() == 0);
  r = g.atender(rueda(11));
  COMPROBAR(r.vibracion == CLIC && g.radial_marca() == 1);
  // Deslizar: nada.
  COMPROBAR(nada(g.atender(deslizar(Direccion::Abajo))));
  COMPROBAR(g.pantalla() == Pantalla::Radial);
  // Tocar una opción la marca; la marcada, nada; entre el centro y el anillo, nada.
  const PuntoRadial menu = radial_posicion(l, 9);
  r = g.atender(toque_en(menu.x, menu.y));
  COMPROBAR(r.vibracion == CLIC && g.radial_marca() == 9 && !r.pantalla_cambiada);
  COMPROBAR(nada(g.atender(toque_en(menu.x, menu.y))));
  COMPROBAR(nada(g.atender(toque_en(0, 88))));
  // Ejecutar VENENO: a su fila, en el mismo jugador.
  const PuntoRadial veneno = radial_posicion(l, 1);
  g.atender(toque_en(veneno.x, veneno.y));
  r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_VENENO && g.navegacion().jugador() == 0);
  // Al volver a abrir, marcado VENENO (la fila).
  g.atender(toque_en(0, 0));
  COMPROBAR(g.radial_marca() == 1);
  // MENÚ: la pausa, en SEGUIR, con Doble y guardando.
  g.atender(rueda(8));
  COMPROBAR(g.radial_marca() == 9);
  r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == DOBLE && r.guardar_partida_ya && g.pantalla() == Pantalla::Pausa);
  g.atender(LARGA);   // SEGUIR
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_VENENO);
  // Mantener cierra sin cambiar nada.
  COMPROBAR(abre_y_cierra_radial(g));
  // Un toque a r 38 (fuera del círculo) sigue eligiendo jugador: J3, abajo a la izquierda.
  r = g.atender(toque_en(-27, 27));
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida &&
            g.navegacion().jugador() == 2);

  // DADO: entra sin tiradas; mantener vuelve a la partida, en la misma celda.
  g.atender(toque_en(0, 0));
  g.atender(rueda(l.contadores + l.marcadores - g.radial_marca()));
  COMPROBAR(g.radial().op[g.radial_marca()].tipo == TipoOpcionRadial::Dado);
  r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Dado && g.dado_resultado() == 0);
  g.atender(TOQUE);   // tira
  COMPROBAR(g.dado_resultado() > 0);
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().contador().indice == MAGIC_VENENO);

  // AL AZAR: la ruleta con los de la partida; mantener vuelve a ella.
  g.atender(toque_en(0, 0));
  g.atender(rueda(l.contadores + l.marcadores + 1 - g.radial_marca()));
  COMPROBAR(g.radial().op[g.radial_marca()].tipo == TipoOpcionRadial::AlAzar);
  r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Sorteo);
  COMPROBAR(g.sorteo().jugadores() == 4 && g.sorteo().estado() == EstadoSorteo::Pregunta);
  for (int j = 0; j < 4; j++) COMPROBAR(g.sorteo().en_juego(j));
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida);
  // Confirmar al propuesto: Doble y de vuelta a la partida, sin tocar la navegación.
  g.atender(toque_en(0, 0));
  g.atender(rueda(l.contadores + l.marcadores + 1 - g.radial_marca()));
  g.atender(toque_en(0, 0));
  g.atender(rueda(1));   // propone a J1
  COMPROBAR(g.sorteo().elegido() == 0);
  const PuntoRuleta j1 = ruleta_ficha(4, 0);
  r = g.atender(toque_en(j1.x, j1.y));
  COMPROBAR(r.vibracion == DOBLE && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.navegacion().jugador() == 2 && g.navegacion().contador().indice == MAGIC_VENENO);

  // DADO desde HERRAMIENTAS sigue volviendo a HERRAMIENTAS.
  GestorPantallas h(juego_magic(), magic_commander());
  h.atender(rueda(1));   // HERRAMIENTAS
  h.atender(TOQUE);
  COMPROBAR(h.pantalla() == Pantalla::Herramientas);
  h.atender(TOQUE);      // DADO
  COMPROBAR(h.pantalla() == Pantalla::Dado);
  h.atender(LARGA);
  COMPROBAR(h.pantalla() == Pantalla::Herramientas);

  // GUARDADO encima del menú radial vuelve a él.
  GestorPantallas k(juego_magic(), magic_commander());
  empezar(k);
  k.atender(toque_en(0, 0));
  k.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(k.pantalla() == Pantalla::Recibido);
  k.cerrar_recibido();
  COMPROBAR(k.pantalla() == Pantalla::Radial);

  // Con la espera del fin no se abre.
  ConfigPartida dos = magic_estandar();
  GestorPantallas d(juego_magic(), dos);
  empezar(d);
  d.atender(rueda(-100));
  COMPROBAR(d.fin_pendiente());
  COMPROBAR(nada(d.atender(toque_en(0, 0))));
  COMPROBAR(d.pantalla() == Pantalla::Partida);
}

// AL AZAR sin los que han perdido (paso 57.9): J2 sin vidas no entra en el sorteo.
static void prueba_radial_al_azar_sin_perdidos() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  empezar(g);
  g.atender(toque_en(80, -80));   // J2
  COMPROBAR(g.navegacion().jugador() == 1);
  g.atender(rueda(-40));
  COMPROBAR(g.partida().jugador(1).ha_perdido() && !g.fin_pendiente());
  g.atender(toque_en(0, 0));
  g.atender(rueda(g.radial().contadores + g.radial().marcadores + 1 - g.radial_marca()));
  g.atender(toque_en(0, 0));
  COMPROBAR(g.pantalla() == Pantalla::Sorteo);
  COMPROBAR(g.sorteo().en_juego(0) && !g.sorteo().en_juego(1) && g.sorteo().en_juego(2));
  g.atender(rueda(2));   // de "?" a J1 y J3 (se salta a J2)
  COMPROBAR(g.sorteo().elegido() == 2);
  const PuntoRuleta j2 = ruleta_ficha(4, 1);
  COMPROBAR(nada(g.atender(toque_en(j2.x, j2.y))));   // J2 no se elige
  // Desde HERRAMIENTAS (con la partida en curso), todos.
  g.atender(LARGA);
  g.atender(LARGA);   // la pausa
  g.atender(rueda(3));
  g.atender(TOQUE);   // SALIR AL MENÚ (en CONTINUAR)
  g.atender(rueda(2));   // HERRAMIENTAS
  g.atender(TOQUE);
  g.atender(rueda(2));   // QUIÉN EMPIEZA
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Sorteo && g.sorteo().en_juego(1));
}

// --- Turnos (paso 59) ---

// Commander con TURNOS en SÍ (y en FRENTE).
static ConfigPartida con_turnos(ConfigPartida c = magic_commander()) {
  c.turnos = true;
  return c;
}

// Empieza una partida con TURNOS y confirma a j en la ruleta de quién empieza (a mano, con la
// rueda: de "?" a J1 son +1; luego tocarlo).
static void empezar_con_turno(GestorPantallas &g, int j) {
  empezar(g);
  g.atender(rueda(1 + j));
  g.atender(toque_jugador(g.sorteo().jugadores(), j));
}

// Con TURNOS, NUEVA PARTIDA (y REINICIAR) abren la ruleta de quién empieza; confirmar pone el
// T1 y abre la partida en las VIDAS del elegido. Con TURNOS en NO, todo como antes.
static void prueba_turnos_quien_empieza() {
  GestorPantallas sin(juego_magic(), magic_commander(), fuente_fija);
  Reaccion r = empezar(sin);
  COMPROBAR(sin.pantalla() == Pantalla::Partida && !r.turno && !sin.turnos().empezado());
  COMPROBAR(!sin.sorteo_de_turno());

  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  g.tic(1000);
  r = empezar(g);
  COMPROBAR(r.vibracion == DOBLE && r.pantalla_cambiada && r.partida_cambiada &&
            r.guardar_partida_ya && !r.turno);
  COMPROBAR(g.pantalla() == Pantalla::Sorteo && g.sorteo_de_turno() && g.partida_en_curso());
  COMPROBAR(g.sorteo().jugadores() == 4 && g.sorteo().estado() == EstadoSorteo::Pregunta);
  COMPROBAR(!g.turnos().empezado());
  // En la ruleta del principio el reloj no corre (decisión 9).
  g.tic(5000);
  COMPROBAR(!g.turnos().corriendo() && g.turnos().partida_ms(5000) == 0);
  // La rueda propone (con tope) y tocar al propuesto confirma: el T1, en sus VIDAS.
  COMPROBAR(g.atender(rueda(-1)).vibracion == CLIC && g.sorteo().elegido() == 3);
  r = g.atender(toque_jugador(4, 3));
  COMPROBAR(r.vibracion == DOBLE && r.turno && r.guardar_partida_ya && r.pantalla_cambiada);
  COMPROBAR(g.pantalla() == Pantalla::Partida && !g.sorteo_de_turno());
  COMPROBAR(g.turnos().juega() == 3 && g.turnos().empezo() == 3 && g.turnos().numero() == 1);
  COMPROBAR(g.navegacion().jugador() == 3 && g.navegacion().fila() == 0);
  // Ya en la partida, el reloj corre: la partida y el turno.
  g.tic(8000);
  COMPROBAR(g.turnos().corriendo() && g.turnos().partida_ms(8000) == 3000);
  COMPROBAR(g.turnos().turno_ms(8000) == 3000);
  COMPROBAR(g.turnos_estado().juega == 3 && g.turnos_estado().partida_s == 3);
  // También en la pausa; no en el menú.
  g.atender(LARGA);
  g.tic(9000);
  COMPROBAR(g.pantalla() == Pantalla::Pausa && g.turnos().corriendo());
  g.atender(rueda(3));
  g.atender(TOQUE);   // SALIR AL MENÚ
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal && !g.turnos().corriendo());
  g.tic(60000);
  COMPROBAR(g.turnos().partida_ms(60000) == 4000);
  // CONTINUAR, con turno: a las VIDAS del que juega (J4), y el reloj sigue.
  r = g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Partida && !r.turno);
  COMPROBAR(g.navegacion().jugador() == 3 && g.navegacion().fila() == 0);
  g.tic(61000);
  COMPROBAR(g.turnos().partida_ms(61000) == 5000);
  // REINICIAR (al final de la pausa): otra vez la ruleta, sin turno y con los relojes a 0.
  g.atender(LARGA);
  g.atender(rueda(5));
  r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE && g.pantalla() == Pantalla::Sorteo && g.sorteo_de_turno());
  COMPROBAR(!g.turnos().empezado() && g.turnos().partida_ms(70000) == 0);
  COMPROBAR(g.sorteo().estado() == EstadoSorteo::Pregunta);
  // Mantener en la ruleta (decisión 6a): en "?", empieza J1, con Clic.
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && r.turno && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.turnos().juega() == 0 && g.navegacion().jugador() == 0);
  // Con uno propuesto (girando o no), ese.
  GestorPantallas h(juego_magic(), con_turnos(), fuente_fija);
  empezar(h);
  s_fijo = 102;   // 102 % 4 = 2: J3
  COMPROBAR(h.atender(toque_en(0, 0)).sorteo);
  r = h.atender(LARGA);   // girando: el que va a salir
  COMPROBAR(r.turno && h.turnos().juega() == 2 && h.pantalla() == Pantalla::Partida);
  s_fijo = 100;
}

// Los gestos de la ruleta con fichas (paso 74.6) en cada pantalla donde se abre: antes de sortear,
// el centro sortea y las fichas y la rueda eligen a mano (volver a tocar la ficha confirma);
// después de sortear, el resultado no se cambia (Doble). Con TURNOS el centro confirma y empieza;
// en QUIÉN EMPIEZA y AL AZAR vuelve a sortear.
static void prueba_ruleta_gestos() {
  // TURNOS: sorteada, el centro confirma y empieza el T1 del elegido.
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  empezar(g);
  COMPROBAR(g.pantalla() == Pantalla::Sorteo && g.sorteo_modo() == ModoSorteo::Turnos);
  // A mano, antes de sortear: tocar una ficha la propone; el centro sortea aunque haya una.
  COMPROBAR(g.atender(toque_jugador(4, 3)).vibracion == CLIC && g.sorteo().elegido() == 3);
  s_fijo = 101;   // J2
  Reaccion r = g.atender(toque_en(0, 0));
  COMPROBAR(r.sorteo && g.sorteo().elegido() == 1 && g.sorteo().desde() == 3);
  // Girando: nada responde.
  COMPROBAR(nada(g.atender(toque_en(0, 0))) && nada(g.atender(toque_jugador(4, 0))));
  g.sorteo_visto();
  // Sorteada: fichas y rueda, Doble sin cambiar nada.
  r = g.atender(toque_jugador(4, 0));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && !r.turno && g.sorteo().elegido() == 1);
  r = g.atender(toque_jugador(4, 1));   // ni confirmarla tocando su ficha
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && !r.turno && g.pantalla() == Pantalla::Sorteo);
  r = g.atender(rueda(2));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && g.sorteo().elegido() == 1);
  // El centro confirma y empieza: el T1 es de J2.
  r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == DOBLE && r.turno && r.guardar_partida_ya && !r.sorteo);
  COMPROBAR(g.pantalla() == Pantalla::Partida && g.turnos().juega() == 1 &&
            g.turnos().numero() == 1);
  s_fijo = 100;

  // AL AZAR: sorteada, el centro vuelve a sortear; mantener vuelve a la partida.
  GestorPantallas a(juego_magic(), magic_commander(), fuente_fija);
  empezar(a);
  a.atender(toque_en(0, 0));
  a.atender(rueda(a.radial().contadores + a.radial().marcadores + 1 - a.radial_marca()));
  a.atender(toque_en(0, 0));
  COMPROBAR(a.pantalla() == Pantalla::Sorteo && a.sorteo_modo() == ModoSorteo::AlAzar);
  s_fijo = 102;
  COMPROBAR(a.atender(toque_en(0, 0)).sorteo);
  a.sorteo_visto();
  COMPROBAR(a.sorteo().elegido() == 2 && a.sorteo().resuelto());
  r = a.atender(toque_jugador(4, 0));
  COMPROBAR(r.vibracion == DOBLE && r.sorteo_cerrado && a.pantalla() == Pantalla::Sorteo);
  s_fijo = 100;
  r = a.atender(toque_en(0, 0));
  COMPROBAR(r.sorteo && r.vibracion == NINGUNA && a.pantalla() == Pantalla::Sorteo);
  COMPROBAR(a.sorteo().elegido() == 0 && a.sorteo().desde() == 2);
  a.sorteo_visto();
  r = a.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && a.pantalla() == Pantalla::Partida);

  // QUIÉN EMPIEZA (HERRAMIENTAS): su modo.
  GestorPantallas h = en_sorteo(magic_commander());
  COMPROBAR(h.sorteo_modo() == ModoSorteo::QuienEmpieza);
}

// CONTINUAR con TURNOS y sin turno (se apagó en la ruleta) vuelve a la ruleta (decisión 16); y
// cargar_partida() trae el turno y la duración, parados hasta volver a la partida.
static void prueba_turnos_cargar() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  EstadoTurnos sin;
  sin.partida_s = 12;
  g.cargar_partida(Partida(juego_magic(), con_turnos()), sin);
  Reaccion r = g.atender(TOQUE);   // CONTINUAR
  COMPROBAR(g.pantalla() == Pantalla::Sorteo && g.sorteo_de_turno() && !r.partida_cambiada);
  COMPROBAR(g.turnos().partida_ms(0) == 12000);
  g.atender(rueda(2));
  g.atender(toque_jugador(4, 1));
  COMPROBAR(g.turnos().juega() == 1 && g.pantalla() == Pantalla::Partida);

  GestorPantallas h(juego_magic(), magic_commander(), fuente_fija);
  EstadoTurnos t;
  t.empezo = 0;
  t.juega = 2;
  t.numero = 7;
  t.partida_s = 600;
  t.turno_s = 30;
  h.tic(1000);
  h.cargar_partida(Partida(juego_magic(), con_turnos()), t);
  COMPROBAR(h.turnos_estado() == t && !h.turnos().corriendo());
  h.tic(50000);
  COMPROBAR(h.turnos_estado() == t);
  h.atender(TOQUE);   // CONTINUAR: en J3
  COMPROBAR(h.pantalla() == Pantalla::Partida && h.navegacion().jugador() == 2);
  h.tic(52000);
  COMPROBAR(h.turnos().partida_ms(52000) == 602000 && h.turnos().turno_ms(52000) == 32000);
  // Sin TURNOS, CONTINUAR va a J1 como siempre, y la duración cuenta igual (decisión 10).
  GestorPantallas k(juego_magic(), magic_commander(), fuente_fija);
  EstadoTurnos d;
  d.partida_s = 100;
  k.cargar_partida(Partida(juego_magic(), magic_commander()), d);
  k.atender(TOQUE);
  COMPROBAR(k.pantalla() == Pantalla::Partida && k.navegacion().jugador() == 0);
  k.tic(3000);
  COMPROBAR(k.turnos().partida_ms(3000) == 103000 && !k.turnos().empezado());
}

// PASAR (paso 59): en el radial con TURNOS, marcado al abrir; tocar el centro da el turno al
// siguiente en pie (J1 -> Jn), lo lleva a sus VIDAS, con Doble, "Tn" y el guardado diferido.
static void prueba_turnos_pasar() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  empezar_con_turno(g, 0);
  g.tic(10000);
  radial_a(g, MAGIC_VENENO);   // de VIDAS a VENENO, para ver que PASAR vuelve a VIDAS
  COMPROBAR(g.navegacion().fila() != 0);
  Reaccion r = g.atender(toque_en(0, 0));   // abre el radial
  COMPROBAR(g.pantalla() == Pantalla::Radial);
  COMPROBAR(g.radial().op[g.radial_marca()].tipo == TipoOpcionRadial::Pasar);
  g.tic(14000);
  r = g.atender(toque_en(0, 0));            // PASAR
  COMPROBAR(r.vibracion == DOBLE && r.turno && r.partida_cambiada && !r.guardar_partida_ya);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.turnos().juega() == 1 && g.turnos().numero() == 2 && g.turnos().puede_deshacer());
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().fila() == 0);
  COMPROBAR(g.turnos().anterior_ms() == 14000 && g.turnos().turno_ms(14000) == 0);
  // Se salta a los eliminados: J3 fuera, de J2 a J4.
  g.atender(toque_en(-80, 80));   // J3 (abajo a la izquierda en FRENTE con 4)
  COMPROBAR(g.navegacion().jugador() == 2);
  g.atender(rueda(-40));
  COMPROBAR(g.partida().jugador(2).ha_perdido() && !g.fin_pendiente());
  g.atender(toque_en(0, 0));
  r = g.atender(toque_en(0, 0));
  COMPROBAR(r.turno && g.turnos().juega() == 3 && g.navegacion().jugador() == 3);
  g.atender(toque_en(0, 0));
  g.atender(toque_en(0, 0));
  COMPROBAR(g.turnos().juega() == 0 && g.turnos().numero() == 4);
  // El aro (paso 59.6): el color del que juega, de la partida.
  COMPROBAR(g.turno_color() == g.partida().config().colores[0]);
  // Sin TURNOS, el radial no lo lleva (ni hay aro).
  GestorPantallas h(juego_magic(), magic_commander(), fuente_fija);
  empezar(h);
  COMPROBAR(h.turno_color() == -1);
  h.atender(toque_en(0, 0));
  for (int k = 0; k < h.radial().n; k++) {
    COMPROBAR(h.radial().op[k].tipo != TipoOpcionRadial::Pasar);
  }
}

// TURNO ATRÁS (paso 59.9): en la pausa, la segunda, solo con TURNOS y un PASAR que deshacer;
// vuelve el turno anterior (con su reloj sumado), a sus VIDAS, con Clic y "Tn"; una vez.
static void prueba_turnos_anterior() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  empezar_con_turno(g, 0);
  // En T1, la pausa de siempre (6 páginas con CONTADORES, paso 72.6).
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Pausa && g.pagina().opciones == 6);
  g.atender(LARGA);   // SEGUIR
  g.tic(1000);
  g.atender(toque_en(0, 0));
  g.atender(toque_en(0, 0));   // PASAR: a J2, T2
  COMPROBAR(g.turnos().juega() == 1);
  g.tic(3000);
  g.atender(LARGA);
  COMPROBAR(g.pagina().opciones == 7);
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "TURNO ATRÁS") && g.pagina().icono == IconoMenu::Deshacer);
  COMPROBAR(igual(g.pagina().texto, "A J1 (T1)"));
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.turno && r.partida_cambiada && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.turnos().juega() == 0 && g.turnos().numero() == 1);
  COMPROBAR(g.navegacion().jugador() == 0 && g.navegacion().fila() == 0);
  COMPROBAR(g.turnos().turno_ms(3000) == 3000);   // 1 s suyo + 2 s del deshecho
  // Una vez: ya no está.
  g.atender(LARGA);
  COMPROBAR(g.pagina().opciones == 6);
  g.atender(rueda(3));   // tras HISTORIAL
  COMPROBAR(igual(g.pagina().rotulo, "SALIR AL MENÚ"));
  // Sin TURNOS, nunca.
  GestorPantallas h(juego_magic(), magic_commander(), fuente_fija);
  empezar(h);
  h.atender(LARGA);
  COMPROBAR(h.pagina().opciones == 6);
}

// El fin (paso 59.10): el reloj se para; las páginas llevan los turnos y lo que ha durado; CORREGIR
// lo reanuda y REINICIAR lo pone a 0. Sin TURNOS, solo la duración (decisión 10).
static void prueba_turnos_fin() {
  ConfigPartida c = con_turnos(magic_estandar());   // 2 jugadores
  GestorPantallas g(juego_magic(), c, fuente_fija);
  empezar_con_turno(g, 0);
  g.tic(0);
  for (int k = 0; k < 11; k++) {   // de T1 a T12
    g.atender(toque_en(0, 0));
    g.atender(toque_en(0, 0));
  }
  COMPROBAR(g.turnos().numero() == 12);
  g.tic(2052000);   // 34:12
  g.atender(rueda(-100));   // J1 a -80: el fin
  COMPROBAR(g.fin_pendiente());
  g.confirmar_fin();
  COMPROBAR(g.pantalla() == Pantalla::FinPartida && !g.turnos().corriendo());
  COMPROBAR(igual(g.pagina().texto2, "12 TURNOS \xC2\xB7 34:12"));
  g.tic(3000000);
  COMPROBAR(igual(g.pagina().texto2, "12 TURNOS \xC2\xB7 34:12"));   // parado
  g.desbloquear_fin();
  g.atender(LARGA);   // CORREGIR: sigue
  COMPROBAR(g.pantalla() == Pantalla::Partida && g.turnos().corriendo());
  g.tic(3001000);
  COMPROBAR(g.turnos().partida_ms(3001000) == 2053000);
  // Sin TURNOS: solo lo que ha durado.
  GestorPantallas h(juego_magic(), magic_estandar(), fuente_fija);
  empezar(h);
  h.tic(65000);
  h.atender(rueda(-100));
  h.confirmar_fin();
  COMPROBAR(igual(h.pagina().texto2, "1:05"));
  h.atender(deslizar(Direccion::Abajo));
}

// La pantalla apagada (paso 59.11, decisión 9c): hasta 10 min seguidos cuentan; lo de más, no. Y
// parado (en el menú), nada.
static void prueba_turnos_apagada() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  empezar_con_turno(g, 0);
  g.tic(0);
  g.tic(5 * 60000);
  g.pantalla_apagada(5 * 60000);   // 5 min: cuentan
  COMPROBAR(g.turnos().partida_ms(5 * 60000) == 5u * 60000u);
  g.tic(30 * 60000);
  g.pantalla_apagada(25 * 60000);   // 25 min: cuentan 10
  COMPROBAR(g.turnos().partida_ms(30 * 60000) == 15u * 60000u);
  COMPROBAR(g.turnos().turno_ms(30 * 60000) == 15u * 60000u);
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);   // SALIR AL MENÚ: parado
  g.tic(90 * 60000);
  g.pantalla_apagada(60 * 60000);
  COMPROBAR(g.turnos().partida_ms(90 * 60000) == 15u * 60000u);
}

// AL AZAR (el menú radial) con TURNOS no toca el turno (decisión 7) y el reloj sigue (decisión
// 9: es una herramienta abierta desde la partida); el DADO, igual.
static void prueba_turnos_al_azar() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  empezar_con_turno(g, 1);
  COMPROBAR(g.turnos().juega() == 1);
  g.tic(0);
  g.atender(toque_en(0, 0));   // el radial
  COMPROBAR(g.pantalla() == Pantalla::Radial && g.turnos().corriendo());
  // AL AZAR: de los atajos, el que lo es.
  int azar = -1;
  for (int k = 0; k < g.radial().n; k++) {
    if (g.radial().op[k].tipo == TipoOpcionRadial::AlAzar) azar = k;
  }
  COMPROBAR(azar >= 0);
  g.atender(rueda(azar - g.radial_marca()));
  g.atender(toque_en(0, 0));
  COMPROBAR(g.pantalla() == Pantalla::Sorteo && !g.sorteo_de_turno() && g.turnos().corriendo());
  g.atender(rueda(4));
  const Reaccion r = g.atender(toque_jugador(4, g.sorteo().elegido()));
  COMPROBAR(r.vibracion == DOBLE && !r.turno && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.turnos().juega() == 1 && g.turnos().numero() == 1);
  g.tic(4000);
  COMPROBAR(g.turnos().partida_ms(4000) == 4000);
}

// --- Apuntar arrastrando (paso 58) ---

static bool es_pareja(const GestorPantallas &g, int victima, int rival) {
  return g.navegacion().jugador() == victima &&
         g.navegacion().contador().indice == MAGIC_COMANDANTE &&
         g.navegacion().contador().rival == rival;
}

// Solo en una fila por rival o (paso 68) atribuible: en IMPUESTO no hay arrastre (decisión 1).
static void prueba_arrastre_solo_por_rival() {
  ConfigPartida con_impuesto = magic_commander();
  con_impuesto.ajustes[MAGIC_IMPUESTO] = 1;
  GestorPantallas g(juego_magic(), con_impuesto);
  empezar(g);
  radial_a(g, MAGIC_IMPUESTO);
  COMPROBAR(!g.arrastre_posible());
  const Arrastrado a = arrastrar(g, 80, -80, -80, 80);
  COMPROBAR(a.clics == 0 && !a.otra && nada(a.suelta) && g.navegacion().jugador() == 0);
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.arrastre_posible());
  radial_a(g, MAGIC_VIDAS);
  COMPROBAR(g.arrastre_posible());
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.arrastre_posible());
  COMPROBAR(es_pareja(g, 0, 1));
}

// J2 -> J3 en COMANDANTE (FRENTE 4): la víctima, J3; el rival, J2; Clic al engancharse y Doble.
static void prueba_arrastre_fija_pareja() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar(g);
  radial_a(g, MAGIC_COMANDANTE);
  const Arrastrado a = arrastrar(g, 80, -80, -80, 80);   // por el centro
  COMPROBAR(a.clics == 1 && !a.otra);
  COMPROBAR(a.suelta.vibracion == DOBLE && !a.suelta.pantalla_cambiada &&
            !a.suelta.partida_cambiada && !a.suelta.guardar_partida_ya);
  COMPROBAR(es_pareja(g, 2, 1) && !g.arrastre().activo());
  COMPROBAR(g.arrastre().origen() == 1 && g.arrastre().candidato() == 2);
  COMPROBAR(g.arrastre_contador() == MAGIC_COMANDANTE);
  // La misma pareja otra vez: Clic al engancharse, pero soltar no vibra.
  const Arrastrado b = arrastrar(g, 80, -80, -80, 80);
  COMPROBAR(b.clics == 1 && b.suelta.vibracion == NINGUNA && es_pareja(g, 2, 1));
  // La rueda suma el daño a la nueva pareja.
  g.atender(rueda(3));
  COMPROBAR(g.partida().valor(2, Contador{MAGIC_COMANDANTE, 1}) == 3);
  // Cualquier pareja, también al revés.
  COMPROBAR(arrastrar(g, -80, 80, 80, -80).suelta.vibracion == DOBLE && es_pareja(g, 1, 2));
  COMPROBAR(arrastrar(g, 80, 80, -80, -80).suelta.vibracion == DOBLE && es_pareja(g, 0, 3));
  // Un Clic por candidato nuevo; temblar dentro del mismo, ninguno.
  Reaccion r = g.atender(arrastre_en(FaseArrastre::Empieza, 90, 70, 80, 80));   // J4
  COMPROBAR(nada(r) && g.arrastre().activo());
  COMPROBAR(g.atender(arrastre_en(FaseArrastre::Mueve, -80, 80)).vibracion == CLIC);   // J3
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Mueve, -83, 77))));
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Mueve, -78, 84))));
  COMPROBAR(g.atender(arrastre_en(FaseArrastre::Mueve, 80, -80)).vibracion == CLIC);   // J2
  COMPROBAR(g.atender(arrastre_en(FaseArrastre::Mueve, -80, 80)).vibracion == CLIC);   // J3
  COMPROBAR(g.atender(arrastre_en(FaseArrastre::Suelta, -80, 80)).vibracion == DOBLE);
  COMPROBAR(es_pareja(g, 2, 3));
  // Un Mueve o un Suelta sin arrastre: nada.
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Mueve, 80, -80))));
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Suelta, 80, -80))));
  COMPROBAR(es_pareja(g, 2, 3));
}

// Lo que cancela: soltar en el propio sector, el centro, una raya o fuera; empezar en el
// centro (que no abre el radial), en una raya o en un eliminado.
static void prueba_arrastre_cancela() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar(g);
  radial_a(g, MAGIC_COMANDANTE);
  const int x[] = {60, 0, 2, 150};
  const int y[] = {100, 0, 100, 150};
  for (int k = 0; k < 4; k++) {
    const Arrastrado a = arrastrar(g, 80, 80, x[k], y[k]);   // de J4
    COMPROBAR(!a.otra && nada(a.suelta) && es_pareja(g, 0, 1) && !g.arrastre().activo());
  }
  // Pasar por J3 y volver a soltar en el centro: el Clic, pero nada al soltar.
  g.atender(arrastre_en(FaseArrastre::Empieza, 80, 60, 80, 80));
  COMPROBAR(g.atender(arrastre_en(FaseArrastre::Mueve, -80, 80)).vibracion == CLIC);
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Mueve, 0, 0))));
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Suelta, 0, 0))));
  COMPROBAR(es_pareja(g, 0, 1));
  // Empezar en el centro o en una raya: nada (ni se abre el radial).
  const Arrastrado c = arrastrar(g, 0, 0, -80, 80);
  COMPROBAR(c.clics == 0 && nada(c.suelta) && g.pantalla() == Pantalla::Partida);
  const Arrastrado d = arrastrar(g, 2, 100, -80, 80);
  COMPROBAR(d.clics == 0 && nada(d.suelta) && es_pareja(g, 0, 1));
}

// Los eliminados no son ni origen ni destino (como AL AZAR).
static void prueba_arrastre_eliminado() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar(g);
  g.atender(rueda(-40));   // J1 pierde (siguen tres: sin fin)
  COMPROBAR(g.partida().jugador(0).ha_perdido() && !g.fin_pendiente());
  g.atender(toque_en(80, -80));   // J2
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(es_pareja(g, 1, 0));
  const Arrastrado a = arrastrar(g, -80, -80, -80, 80);   // de J1: nada
  COMPROBAR(a.clics == 0 && nada(a.suelta) && es_pareja(g, 1, 0));
  const Arrastrado b = arrastrar(g, 80, 80, -80, -80);   // a J1: nada
  COMPROBAR(b.clics == 0 && nada(b.suelta) && es_pareja(g, 1, 0));
  COMPROBAR(arrastrar(g, 80, 80, -80, 80).suelta.vibracion == DOBLE && es_pareja(g, 2, 3));
}

// Con la espera del fin, en el radial, en LISTA, en Catan y sin COMANDANTE: nada.
static void prueba_arrastre_donde_no() {
  // La espera del fin (dos jugadores, 21 de comandante: letal).
  ConfigPartida dos = serie_sin_turnos(juego_magic());
  dos.jugadores = 2;
  GestorPantallas g(juego_magic(), dos);
  empezar(g);
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(g.arrastre_posible());
  // Empieza un arrastre y la rueda (que sigue sumando) acaba la partida: se cancela.
  g.atender(arrastre_en(FaseArrastre::Empieza, 100, 20, 100, 0));
  COMPROBAR(g.arrastre().activo());
  const Reaccion f = g.atender(rueda(21));
  COMPROBAR(f.fin_pendiente && g.fin_pendiente());
  COMPROBAR(!g.arrastre().activo() && !g.arrastre_posible());
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Suelta, -100, 0))));
  COMPROBAR(nada(arrastrar(g, 100, 0, -100, 0).suelta));
  // El radial abierto: nada.
  GestorPantallas h(juego_magic(), magic_commander());
  empezar(h);
  radial_a(h, MAGIC_COMANDANTE);
  h.atender(toque_en(0, 0));
  COMPROBAR(h.pantalla() == Pantalla::Radial && !h.arrastre_posible());
  const Arrastrado a = arrastrar(h, 80, -80, -80, 80);
  COMPROBAR(a.clics == 0 && !a.otra && nada(a.suelta) && h.pantalla() == Pantalla::Radial);
  // LISTA: nada. En LISTA, en uno por rival las filas son de los rivales (paso 68.a: solo
  // arrastra en uno atribuible); FOCO, sí.
  {
    ConfigPartida c = serie_sin_turnos(juego_magic());
    c.disposicion = Disposicion::Lista;
    GestorPantallas k(juego_magic(), c);
    empezar(k);
    radial_a(k, MAGIC_COMANDANTE);
    COMPROBAR(k.navegacion().en_por_rival() && !k.arrastre_posible());
    const int jugador = k.navegacion().jugador(), fila = k.navegacion().fila();
    COMPROBAR(nada(arrastrar(k, 80, -80, -80, 80).suelta));
    COMPROBAR(k.navegacion().jugador() == jugador && k.navegacion().fila() == fila);
  }
  // Sin COMANDANTE (Magic con él apagado): ninguna fila por rival, pero VIDAS y VENENO son
  // atribuibles (paso 68); IMPUESTO, no.
  ConfigPartida sin = serie_sin_turnos(juego_magic());
  sin.ajustes[MAGIC_COMANDANTE] = false;
  sin.ajustes[MAGIC_IMPUESTO] = true;
  GestorPantallas m(juego_magic(), sin);
  empezar(m);
  COMPROBAR(m.arrastre_posible());
  radial_a(m, MAGIC_IMPUESTO);
  COMPROBAR(!m.arrastre_posible());
  // Catan: un solo contador, no por rival.
  static JuegoCargado catan;
  juego_de_fichero("pruebas/juegos/es/catan.json", catan);
  GestorPantallas n(catan.def, serie_sin_turnos(catan.def));
  empezar(n);
  COMPROBAR(n.pantalla() == Pantalla::Partida && !n.arrastre_posible());
  COMPROBAR(nada(arrastrar(n, 80, -80, -80, 80).suelta));
}

// MESA 3 y DOS Y DOS 4: de cualquiera a cualquiera.
static void prueba_arrastre_mesas() {
  const Disposicion ds[] = {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos};
  for (Disposicion d : ds) {
    for (int n = 2; n <= 4; n++) {
      ConfigPartida c = serie_sin_turnos(juego_magic());
      c.disposicion = d;
      c.jugadores = n;
      GestorPantallas g(juego_magic(), c);
      empezar(g);
      radial_a(g, MAGIC_COMANDANTE);
      COMPROBAR(g.arrastre_posible());
      for (int o = 0; o < n; o++) {
        for (int v = 0; v < n; v++) {
          if (v == o) continue;
          const PuntoArrastre a = sitio(g, o), b = sitio(g, v);
          const bool misma = es_pareja(g, v, o);
          const Arrastrado r = arrastrar(g, a.x, a.y, b.x, b.y);
          COMPROBAR(r.clics >= 1 && !r.otra);
          COMPROBAR(r.suelta.vibracion == (misma ? NINGUNA : DOBLE));
          COMPROBAR(es_pareja(g, v, o));
        }
      }
    }
  }
}

// GUARDADO a mitad cancela el arrastre; el arrastre olvida el cambio acumulado; la rueda sigue
// sumando a la celda de antes (decisión 13).
static void prueba_arrastre_otros() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar(g);
  radial_a(g, MAGIC_COMANDANTE);
  g.atender(rueda(2));
  COMPROBAR(g.cambio() == 2);
  g.atender(arrastre_en(FaseArrastre::Empieza, 80, -60, 80, -80));
  COMPROBAR(g.cambio() == 0 && g.arrastre().activo());
  g.atender(rueda(1));   // a J1 recibe de J2, la de antes
  COMPROBAR(g.partida().valor(0, Contador{MAGIC_COMANDANTE, 1}) == 3 && g.arrastre().activo());
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(g.pantalla() == Pantalla::Recibido && !g.arrastre().activo());
  g.cerrar_recibido();
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Suelta, -80, 80))));
  COMPROBAR(es_pareja(g, 0, 1));
  // La pausa a mitad, también.
  g.atender(arrastre_en(FaseArrastre::Empieza, 80, -60, 80, -80));
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Pausa && !g.arrastre().activo());
}

// --- El historial (paso 60) ---

static Evento s_hev[HISTORIAL_EVENTOS_MAX];
static int s_hcierres = 0;
static EstadoCierre s_hultimo = EstadoCierre::SinAcabar;
static int s_heventos_al_cerrar = 0;
static Cierre s_hcierre;   // paso 71: el último cierre entero (empezar() lo olvida en el historial)
static void s_hal_cerrar(void *ctx) {
  const Historial *h = static_cast<const Historial *>(ctx);
  s_hcierres++;
  s_hcierre = h->cierre();
  s_hultimo = h->cierre().estado;
  s_heventos_al_cerrar = h->eventos();
}

// Un historial con búfer, conectado a g.
static Historial s_historial;
static void con_historial(GestorPantallas &g) {
  s_historial.usar_bufer(s_hev, HISTORIAL_EVENTOS_MAX);
  s_historial.al_cerrar(s_hal_cerrar, &s_historial);
  s_hcierres = 0;
  g.usar_historial(&s_historial);
}

static int s_cuantos(TipoEvento t) {
  int n = 0;
  for (int i = 0; i < s_historial.eventos(); i++) n += s_historial.evento(i).tipo == t;
  return n;
}

// Los giros seguidos son un evento; +3 −3, nada; la pareja de COMANDANTE, Cambio y Efecto; quién
// cae y vuelve; el fin y CORREGIR.
static void prueba_historial_giros() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  con_historial(g);
  empezar(g);
  COMPROBAR(s_historial.activo() && s_historial.eventos() == 0);
  COMPROBAR(igual(s_historial.cabecera().juego, "magic") && s_historial.cabecera().jugadores == 4);
  g.tic(5000);
  g.atender(rueda(-2));
  g.atender(rueda(-3));
  COMPROBAR(s_historial.eventos() == 0);   // aún abierto
  g.olvidar_cambio();                      // los 2,5 s del .ino
  COMPROBAR(s_historial.eventos() == 1);
  const Evento &e = s_historial.evento(0);
  COMPROBAR(e.tipo == TipoEvento::Cambio && e.jugador == 0 && e.contador == MAGIC_VIDAS);
  COMPROBAR(e.delta == -5 && e.valor == 35 && e.rival == -1 && e.t_s == 5 && e.turno == 0);
  COMPROBAR(g.cambio() == 0);
  // +3 −3: nada.
  g.atender(rueda(3));
  g.atender(rueda(-3));
  ir_a(g, 1, MAGIC_VIDAS);   // otra entrada (tocar a J2) lo cierra
  COMPROBAR(s_historial.eventos() == 1);
  // En J2, a COMANDANTE (con el rival de serie): la víctima es J2, el atacante el rival.
  ir_a(g, 1, MAGIC_COMANDANTE);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_COMANDANTE);
  const int victima = g.navegacion().jugador(), atacante = g.navegacion().contador().rival;
  g.atender(rueda(4));
  g.atender(LARGA);   // la pausa lo cierra
  COMPROBAR(s_historial.eventos() == 3);
  const Evento &c = s_historial.evento(1);
  const Evento &f = s_historial.evento(2);
  COMPROBAR(c.tipo == TipoEvento::Cambio && c.contador == MAGIC_COMANDANTE && c.jugador == victima);
  COMPROBAR(c.rival == atacante && c.delta == 4 && c.valor == 4);
  COMPROBAR(f.tipo == TipoEvento::Efecto && f.contador == MAGIC_VIDAS && f.jugador == victima);
  COMPROBAR(f.delta == -4 && f.valor == 36);
  g.atender(LARGA);   // SEGUIR
  // J2 cae (sus vidas a 0) y el grupo apunta el Fuera detrás del Cambio.
  ir_a(g, 1, MAGIC_VIDAS);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_VIDAS);
  g.atender(rueda(-36));
  g.olvidar_cambio();
  COMPROBAR(s_cuantos(TipoEvento::Fuera) == 1);
  COMPROBAR(s_historial.evento(s_historial.eventos() - 1).tipo == TipoEvento::Fuera);
  COMPROBAR(s_historial.eliminado_en(victima) == s_historial.eventos() - 1);
  // Vuelve (+1): Vuelve.
  g.atender(rueda(1));
  g.olvidar_cambio();
  COMPROBAR(s_cuantos(TipoEvento::Vuelve) == 1 && s_historial.eliminado_en(victima) == -1);
  COMPROBAR(s_hcierres == 0);
}

// Paso 73.5: sin tope de filas, un juego de 10 filas (pruebas/juegos/diez_filas.json: 6 contadores,
// dos por rival, con 4 jugadores) se juega en FOCO y en LISTA: el radial lleva los 6 contadores y
// llega al último (por rival), la rueda suma a la casilla de la pareja, y el historial apunta el
// cambio con su cabecera. (El guardado, en prueba_guardado; el "state", en prueba_protocolo.)
static void prueba_diez_filas() {
  static JuegoCargado juego;
  juego_de_fichero("pruebas/juegos/diez_filas.json", juego);
  const DefinicionJuego &d = juego.def;
  for (Disposicion disp : {Disposicion::Foco, Disposicion::Lista}) {
    ConfigPartida c = serie_sin_turnos(d);
    c.disposicion = disp;
    GestorPantallas g(d, c, fuente_fija);
    con_historial(g);
    empezar(g);
    COMPROBAR(g.partida().jugadores() == 4 && g.navegacion().filas() == 10);
    // El radial lleva los 6 contadores.
    g.atender(toque_en(0, PARTIDA_BOTON_DY));
    COMPROBAR(g.pantalla() == Pantalla::Radial && g.radial().contadores == 6);
    g.atender(LARGA);
    // Al último, por rival: una víctima y un rival que no es ella.
    radial_a(g, 5);
    COMPROBAR(g.pantalla() == Pantalla::Partida && g.navegacion().en_por_rival());
    COMPROBAR(g.navegacion().contador().indice == 5);
    const int victima = g.navegacion().jugador(), rival = g.navegacion().contador().rival;
    COMPROBAR(rival >= 0 && rival <= 3 && rival != victima);
    g.atender(rueda(4));
    g.olvidar_cambio();
    COMPROBAR(g.partida().valor(victima, Contador{5, rival}) == 4);
    // El otro por rival, COMANDANTE (con su efecto en las vidas), y de vuelta al último.
    radial_a(g, 4);
    COMPROBAR(g.navegacion().contador().indice == 4 && g.navegacion().en_por_rival());
    g.atender(rueda(2));
    g.olvidar_cambio();
    COMPROBAR(g.partida().valor(g.navegacion().jugador(), Contador{4, g.navegacion().contador().rival}) == 2);
    COMPROBAR(g.partida().valor(g.navegacion().jugador(), g.partida().principal()) == 38);
    radial_a(g, 5);
    COMPROBAR(g.navegacion().contador().indice == 5);
    // El historial: el cambio de PACTO (sin efecto), el de COMANDANTE y su efecto en las vidas.
    COMPROBAR(s_historial.eventos() == 3);
    const Evento e = s_historial.evento(0);
    COMPROBAR(e.tipo == TipoEvento::Cambio && e.contador == 5 && e.jugador == victima &&
              e.rival == rival && e.delta == 4 && e.valor == 4);
    COMPROBAR(s_historial.evento(1).tipo == TipoEvento::Cambio && s_historial.evento(1).contador == 4);
    COMPROBAR(s_historial.evento(2).tipo == TipoEvento::Efecto && s_historial.evento(2).delta == -2);
    // La cabecera lleva los 6 contadores y cuáles van por rival.
    const CabeceraHistorial &h = s_historial.cabecera();
    COMPROBAR(h.jugadores == 4 && h.n_contadores == 6 && igual(h.juego, "diez_filas"));
    COMPROBAR(igual(h.contadores[4], "commander") && igual(h.contadores[5], "pact"));
    COMPROBAR(!h.por_rival[3] && h.por_rival[4] && h.por_rival[5] && h.principal == 0);
  }
}

// Paso 68: quién hace cada cambio en VIDAS y VENENO (atribuibles). De serie, el que juega
// (deducido, "by":"turn") y solo hacia el letal; tocar a la víctima elegida, NADIE para un grupo;
// arrastrar, el elegido (también lo que da); cambiar de contador lo conserva; COMANDANTE entra con
// él de rival; y quién cae lleva quién lo tumba.
static void prueba_atacante() {
  ConfigPartida c = con_turnos();
  c.ajustes[MAGIC_IMPUESTO] = 1;
  GestorPantallas g(juego_magic(), c, fuente_fija);
  con_historial(g);
  empezar_con_turno(g, 1);   // juega J2
  COMPROBAR(g.turnos().juega() == 1 && g.navegacion().jugador() == 1);
  using A = GestorPantallas::Atacante;
  COMPROBAR(g.atacante() == A{});   // la víctima es el que juega: nadie
  const auto toca = [&](int j) {
    const PuntoArrastre p = sitio(g, j);
    return g.atender(toque_en(p.x, p.y));
  };
  toca(0);   // J1
  COMPROBAR(g.navegacion().jugador() == 0 && g.atacante() == (A{1, true}));
  const int antes = s_historial.eventos();
  g.atender(rueda(-3));
  g.olvidar_cambio();
  const Evento e1 = s_historial.evento(antes);
  COMPROBAR(e1.tipo == TipoEvento::Cambio && e1.jugador == 0 && e1.rival == 1 && e1.por_turno == 1);
  // Lo deducido no cuenta lo que gana (D2).
  g.atender(rueda(2));
  g.olvidar_cambio();
  const Evento e2 = s_historial.evento(antes + 1);
  COMPROBAR(e2.delta == 2 && e2.rival == -1 && e2.por_turno == 0);
  // NADIE, para un grupo: luego, otra vez lo deducido.
  toca(0);
  COMPROBAR(g.navegacion().modo_atacante() == ModoAtacante::Nadie && g.atacante() == A{});
  g.atender(rueda(-1));
  g.olvidar_cambio();
  COMPROBAR(s_historial.evento(antes + 2).rival == -1);
  COMPROBAR(g.navegacion().modo_atacante() == ModoAtacante::Deducido && g.atacante() == (A{1, true}));
  // Arrastrar de J3 a J1: elegido, también lo que da.
  const PuntoArrastre de = sitio(g, 2), a = sitio(g, 0);
  const Arrastrado ar = arrastrar(g, de.x, de.y, a.x, a.y);
  COMPROBAR(ar.suelta.vibracion == Vibracion::Doble);
  COMPROBAR(g.navegacion().jugador() == 0 && g.atacante() == (A{2, false}));
  g.atender(rueda(3));
  g.olvidar_cambio();
  const Evento e4 = s_historial.evento(antes + 3);
  COMPROBAR(e4.delta == 3 && e4.rival == 2 && e4.por_turno == 0);
  // Otro contador, el mismo atacante (D1); COMANDANTE entra con él de rival.
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.atacante() == (A{2, false}));
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(es_pareja(g, 0, 2));
  // Tocar a J4 en COMANDANTE lo elige: de vuelta en VIDAS, es el atacante.
  toca(3);
  COMPROBAR(es_pareja(g, 0, 3));
  radial_a(g, MAGIC_VIDAS);
  COMPROBAR(g.atacante() == (A{3, false}));
  // Otra víctima: otra vez lo deducido. En COMANDANTE, el rival de serie es el que juega.
  toca(2);
  COMPROBAR(g.navegacion().jugador() == 2 && g.atacante() == (A{1, true}));
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(es_pareja(g, 2, 1));
  radial_a(g, MAGIC_VIDAS);
  // J3 cae en el turno de J2: el Fuera lleva quién lo tumba (D8).
  g.atender(rueda(-40));
  g.olvidar_cambio();
  const Evento &fuera = s_historial.evento(s_historial.eventos() - 1);
  COMPROBAR(fuera.tipo == TipoEvento::Fuera && fuera.jugador == 2);
  COMPROBAR(fuera.rival == 1 && fuera.por_turno == 1);
  // IMPUESTO no es atribuible: nadie, y tocar al elegido no hace nada.
  radial_a(g, MAGIC_IMPUESTO);
  COMPROBAR(g.atacante() == A{});
  COMPROBAR(nada(toca(2)));
}

// PASAR con el menú radial (paso 59): lo abre con su botón, marca PASAR y toca el centro.
static void pasar(GestorPantallas &g) {
  const ConfigPartida &c = g.partida().config();
  g.atender(toque_en(0, partida_boton_abajo(c) ? PARTIDA_BOTON_DY : 0));
  const ListaRadial &l = g.radial();
  for (int k = 0; k < l.n; k++) {
    if (l.op[k].tipo != TipoOpcionRadial::Pasar || k == g.radial_marca()) continue;
    const PuntoRadial p = radial_posicion(l, k);
    g.atender(toque_en(p.x, p.y));
  }
  g.atender(toque_en(0, 0));
}

// Paso 69.6: FOCO con TURNOS (juega J1, arriba). Arrastrar del de arriba a una tarjeta la hace
// víctima (crece; la rueda le cambia lo suyo y el historial apunta o = el de arriba, elegido, sin
// "by"); tocar la franja la suelta; sin víctima, la rueda es del de arriba, sin atacante. De una
// tarjeta a otra, el origen sube y ataca al destino; de una tarjeta a la franja, el origen sube y
// el de antes es la víctima. Tocar la tarjeta de la víctima la sube (y se suelta). Soltar en el
// propio origen antes de PULSACION_UMBRAL_MS es tocarlo (D10); después, nada. PASAR y TURNO ATRÁS
// suben al que juega, sin víctima. En COMANDANTE, de una tarjeta a otra: la pareja.
static void prueba_atacante_foco(const ConfigPartida &c) {
  using A = GestorPantallas::Atacante;
  GestorPantallas f(juego_magic(), c, fuente_fija);
  con_historial(f);
  empezar_con_turno(f, 0);
  COMPROBAR(f.arriba() == 0 && f.arrastre_posible() && f.atacante() == A{});
  const TarjetaMesa k1 = mesa_tarjeta(4, 1), k2 = mesa_tarjeta(4, 2), k3 = mesa_tarjeta(4, 3);
  // Del de arriba (J1) a la tarjeta de J3 (la del medio).
  Arrastrado a = arrastrar(f, 0, -60, k2.cx, k2.cy);
  COMPROBAR(a.suelta.vibracion == DOBLE && a.clics == 1 && !a.otra);
  COMPROBAR(f.arriba() == 0 && f.navegacion().jugador() == 2 && f.atacante() == (A{0, false}));
  int antes = s_historial.eventos();
  f.atender(rueda(-3));
  f.olvidar_cambio();
  COMPROBAR(f.partida().jugador(2).valor(MAGIC_VIDAS) == 37);
  COMPROBAR(f.partida().jugador(0).valor(MAGIC_VIDAS) == 40);
  Evento e = s_historial.evento(antes);
  COMPROBAR(e.tipo == TipoEvento::Cambio && e.jugador == 2 && e.rival == 0 && e.por_turno == 0);
  COMPROBAR(e.delta == -3);
  // Tocar la franja la suelta: la rueda vuelve al de arriba, sin atacante (también en su turno).
  Reaccion r = f.atender(toque_en(0, MESA_FOCO_NUMERO_DY));
  COMPROBAR(r.vibracion == CLIC && f.navegacion().jugador() == 0 && f.atacante() == A{});
  antes = s_historial.eventos();
  f.atender(rueda(-2));
  f.olvidar_cambio();
  e = s_historial.evento(antes);
  COMPROBAR(f.partida().jugador(0).valor(MAGIC_VIDAS) == 38);
  COMPROBAR(e.tipo == TipoEvento::Cambio && e.jugador == 0 && e.rival == -1);
  // De la tarjeta de J2 (k1) a la de J4 (k3): J2 sube y ataca a J4.
  a = arrastrar(f, k1.cx, k1.cy, k3.cx, k3.cy);
  COMPROBAR(a.suelta.vibracion == DOBLE && f.arriba() == 1 && f.navegacion().jugador() == 3);
  COMPROBAR(f.atacante() == (A{1, false}));
  // Con J2 arriba: J3, J4 y J1. De la de J3 a la franja: J3 sube y J2 es la víctima.
  a = arrastrar(f, k1.cx, k1.cy, 0, -60);
  COMPROBAR(a.suelta.vibracion == DOBLE && f.arriba() == 2 && f.navegacion().jugador() == 1);
  COMPROBAR(f.atacante() == (A{2, false}));
  // Con J3 arriba: J4, J1 y J2. Tocar la de la víctima (J2, k3): sube y se suelta.
  r = f.atender(toque_en(k3.cx, k3.cy));
  COMPROBAR(r.vibracion == CLIC && f.arriba() == 1 && f.navegacion().jugador() == 1);
  COMPROBAR(f.atacante() == A{});
  // Soltar en la propia tarjeta enseguida es tocarla (D10): con J2 arriba, k1 es J3.
  a = arrastrar(f, k1.cx, k1.cy, k1.cx + 20, k1.cy + 6);
  COMPROBAR(a.suelta.vibracion == CLIC && f.arriba() == 2 && f.navegacion().jugador() == 2);
  // Y en la franja propia, con víctima, la suelta.
  arrastrar(f, 0, -60, k1.cx, k1.cy);   // J3 ataca a J4 (k1 con J3 arriba)
  COMPROBAR(f.navegacion().jugador() == 3 && f.atacante() == (A{2, false}));
  a = arrastrar(f, 0, -60, 30, -40);
  COMPROBAR(a.suelta.vibracion == CLIC && f.navegacion().jugador() == 2 && f.atacante() == A{});
  // Pasado el umbral, nada.
  f.tic(1000);
  f.atender(arrastre_en(FaseArrastre::Empieza, k1.cx + 10, k1.cy, k1.cx, k1.cy));
  f.tic(1000 + PULSACION_UMBRAL_MS);
  COMPROBAR(nada(f.atender(arrastre_en(FaseArrastre::Suelta, k1.cx + 4, k1.cy))));
  COMPROBAR(f.arriba() == 2);
  // Soltar entre la franja y las tarjetas, nada.
  COMPROBAR(nada(arrastrar(f, k1.cx, k1.cy, 0, 40).suelta) && f.arriba() == 2);
  // PASAR: sube el siguiente al que juega (J1 -> J2), sin víctima.
  arrastrar(f, 0, -60, k1.cx, k1.cy);
  COMPROBAR(f.navegacion().jugador() == 3);
  pasar(f);
  COMPROBAR(f.turnos().juega() == 1 && f.arriba() == 1 && f.navegacion().jugador() == 1);
  COMPROBAR(f.atacante() == A{});
  // TURNO ATRÁS: vuelve a subir J1.
  f.atender(Entrada{TipoEntrada::PulsacionLarga});   // la pausa
  COMPROBAR(f.pantalla() == Pantalla::Pausa);
  f.atender(rueda(1));                              // TURNO ATRÁS, la segunda
  f.atender(toque_en(0, 0));
  COMPROBAR(f.turnos().juega() == 0 && f.arriba() == 0 && f.navegacion().jugador() == 0);
  // En COMANDANTE, de la tarjeta de J3 (k2) a la de J2 (k1): J3 ataca a J2.
  radial_a(f, MAGIC_COMANDANTE);
  COMPROBAR(f.arrastre_posible() && es_pareja(f, 1, 0));
  a = arrastrar(f, k2.cx, k2.cy, k1.cx, k1.cy);
  COMPROBAR(a.suelta.vibracion == DOBLE && es_pareja(f, 1, 2) && f.arriba() == 2);
}

// Paso 69.7: FOCO en COMANDANTE. Siempre hay víctima: arriba ataca (el rival de la fila) y la
// tarjeta elegida es la víctima. Al entrar desde el radial, ataca el de arriba (con TURNOS, el que
// juega; sin él, el último que se subió) a la primera en pie que no es él (o a la víctima que se
// eligió en VIDAS, si sigue en pie). Tocar una tarjeta la sube (ataca a la misma víctima; si era
// ella, a la primera en pie que no es ella); la franja no hace nada; arrastrar de A a B: A sube y
// ataca a B (también de una tarjeta a la franja); soltar en el propio origen enseguida es un
// toque (D10). La rueda cambia el daño de la víctima y el historial apunta p = víctima y o = quien
// ataca, sin "by"; la cápsula, una, en la víctima. Al volver a VIDAS, arriba se queda quien
// atacaba, sin víctima. En IMPUESTO (sin atacante), tocar sube y arrastrar no hace nada.
static int s_primera_en_pie(int atacante) { return atacante == 0 ? 1 : 0; }
static void prueba_foco_comandante() {
  using A = GestorPantallas::Atacante;
  ConfigPartida c = con_turnos();
  c.disposicion = Disposicion::Foco;
  // Con TURNOS, en el turno de cada uno: ataca el que juega a la primera en pie.
  for (int j = 0; j < 4; j++) {
    GestorPantallas t(juego_magic(), c, fuente_fija);
    empezar_con_turno(t, j);
    COMPROBAR(t.arriba() == j);
    radial_a(t, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(t, s_primera_en_pie(j), j) && t.arriba() == j);
    COMPROBAR(t.atacante() == (A{j, false}));
  }
  // Con TURNOS, tras PASAR (juega J2): J2 ataca a J1.
  {
    GestorPantallas t(juego_magic(), c, fuente_fija);
    empezar_con_turno(t, 0);
    pasar(t);
    COMPROBAR(t.turnos().juega() == 1 && t.arriba() == 1);
    radial_a(t, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(t, 0, 1));
  }
  // Sin TURNOS: arriba J1 (ataca a J2); tras subir a J3 en VIDAS, ataca J3 a J1.
  ConfigPartida sin = magic_commander();
  sin.disposicion = Disposicion::Foco;
  {
    GestorPantallas t(juego_magic(), sin, fuente_fija);
    empezar(t);
    radial_a(t, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(t, 1, 0) && t.arriba() == 0);
    radial_a(t, MAGIC_VIDAS);
    t.atender(s_tarjeta(4, 2));   // J3 sube
    COMPROBAR(t.arriba() == 2);
    radial_a(t, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(t, 0, 2) && t.arriba() == 2);
  }
  // La víctima elegida en VIDAS se conserva si sigue en pie; si no, la primera en pie.
  {
    GestorPantallas t(juego_magic(), sin, fuente_fija);
    empezar(t);
    const TarjetaMesa k2 = mesa_tarjeta(4, 2);
    arrastrar(t, 0, -60, k2.cx, k2.cy);   // J1 ataca a J3
    COMPROBAR(t.navegacion().jugador() == 2 && t.arriba() == 0);
    radial_a(t, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(t, 2, 0));
    radial_a(t, MAGIC_VIDAS);
    COMPROBAR(t.arriba() == 0 && t.navegacion().jugador() == 0);
    arrastrar(t, 0, -60, k2.cx, k2.cy);
    t.atender(rueda(-40));   // J3, fuera
    t.olvidar_cambio();
    COMPROBAR(t.partida().jugador(2).ha_perdido() && t.navegacion().jugador() == 2);
    radial_a(t, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(t, 1, 0));
  }

  GestorPantallas g(juego_magic(), sin, fuente_fija);
  con_historial(g);
  empezar(g);
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(es_pareja(g, 1, 0) && g.arrastre_posible());
  const TarjetaMesa k1 = mesa_tarjeta(4, 1), k2 = mesa_tarjeta(4, 2), k3 = mesa_tarjeta(4, 3);
  // La rueda: el daño de J1 a J2; el historial, p = J2 y o = J1, sin "by"; una cápsula, en J2.
  int antes = s_historial.eventos();
  g.atender(rueda(3));
  const CapsulasCambio cap = g.capsulas();
  COMPROBAR(cap.n == 1 && cap.c[0].jugador == 1 && igual(cap.c[0].texto, "+3"));
  g.olvidar_cambio();
  COMPROBAR(g.partida().valor(1, {MAGIC_COMANDANTE, 0}) == 3);
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == 37);
  Evento e = s_historial.evento(antes);
  COMPROBAR(e.tipo == TipoEvento::Cambio && e.contador == MAGIC_COMANDANTE && e.jugador == 1);
  COMPROBAR(e.rival == 0 && e.por_turno == 0 && e.delta == 3);
  e = s_historial.evento(antes + 1);
  COMPROBAR(e.tipo == TipoEvento::Efecto && e.contador == MAGIC_VIDAS && e.jugador == 1);
  COMPROBAR(e.rival == 0 && e.por_turno == 0 && e.delta == -3);
  // La franja: nada (no se suelta la víctima).
  COMPROBAR(nada(g.atender(toque_en(0, MESA_FOCO_NUMERO_DY))));
  COMPROBAR(es_pareja(g, 1, 0));
  // Con J1 arriba: J2 (k1), J3 (k2) y J4 (k3). Tocar J4: sube y ataca a la misma víctima (J2).
  Reaccion r = g.atender(toque_en(k3.cx, k3.cy));
  COMPROBAR(r.vibracion == CLIC && es_pareja(g, 1, 3) && g.arriba() == 3);
  // Con J4 arriba: J1 (k1), J2 (k2) y J3 (k3). Tocar la de la víctima (J2): sube y ataca a J1.
  r = g.atender(toque_en(k2.cx, k2.cy));
  COMPROBAR(r.vibracion == CLIC && es_pareja(g, 0, 1) && g.arriba() == 1);
  // Con J2 arriba: J3 (k1), J4 (k2) y J1 (k3). Arrastrar de arriba a J4: la víctima.
  Arrastrado a = arrastrar(g, 0, -60, k2.cx, k2.cy);
  COMPROBAR(a.suelta.vibracion == DOBLE && a.clics == 1 && !a.otra);
  COMPROBAR(es_pareja(g, 3, 1) && g.arriba() == 1);
  // A la misma víctima, nada.
  COMPROBAR(nada(arrastrar(g, 0, -60, k2.cx, k2.cy).suelta) && es_pareja(g, 3, 1));
  // De la tarjeta de J3 (k1) a la de J1 (k3): J3 sube y ataca a J1.
  a = arrastrar(g, k1.cx, k1.cy, k3.cx, k3.cy);
  COMPROBAR(a.suelta.vibracion == DOBLE && es_pareja(g, 0, 2) && g.arriba() == 2);
  // Con J3 arriba: J4 (k1), J1 (k2) y J2 (k3). De la de J4 a la franja: J4 sube y ataca a J3.
  a = arrastrar(g, k1.cx, k1.cy, 0, -60);
  COMPROBAR(a.suelta.vibracion == DOBLE && es_pareja(g, 2, 3) && g.arriba() == 3);
  // De la víctima (con J4 arriba, J3 es k3) a otra (J1, k1): J3 sube y ataca a J1.
  a = arrastrar(g, k3.cx, k3.cy, k1.cx, k1.cy);
  COMPROBAR(a.suelta.vibracion == DOBLE && es_pareja(g, 0, 2) && g.arriba() == 2);
  // D10: soltar enseguida en la propia tarjeta (con J3 arriba, k1 es J4) es tocarla: sube y ataca
  // a la misma víctima.
  a = arrastrar(g, k1.cx, k1.cy, k1.cx + 20, k1.cy + 6);
  COMPROBAR(a.suelta.vibracion == CLIC && es_pareja(g, 0, 3) && g.arriba() == 3);
  // En la franja propia, es tocar la franja: nada.
  COMPROBAR(nada(arrastrar(g, 0, -60, 30, -40).suelta) && es_pareja(g, 0, 3));
  // Pasado el umbral, en la propia tarjeta: nada.
  g.tic(5000);
  g.atender(arrastre_en(FaseArrastre::Empieza, k1.cx + 10, k1.cy, k1.cx, k1.cy));
  g.tic(5000 + PULSACION_UMBRAL_MS);
  COMPROBAR(nada(g.atender(arrastre_en(FaseArrastre::Suelta, k1.cx + 4, k1.cy))));
  COMPROBAR(es_pareja(g, 0, 3) && g.arriba() == 3);
  // Al volver a VIDAS: arriba sigue J4, sin víctima (la rueda es suya).
  radial_a(g, MAGIC_VIDAS);
  COMPROBAR(g.arriba() == 3 && g.navegacion().jugador() == 3 && g.atacante() == A{});

  // IMPUESTO (sin atacante): tocar sube; arrastrar no hace nada.
  ConfigPartida ci = sin;
  ci.ajustes[MAGIC_IMPUESTO] = 1;
  GestorPantallas m(juego_magic(), ci, fuente_fija);
  empezar(m);
  radial_a(m, MAGIC_IMPUESTO);
  COMPROBAR(m.navegacion().contador().indice == MAGIC_IMPUESTO && !m.arrastre_posible());
  COMPROBAR(nada(arrastrar(m, 0, -60, k2.cx, k2.cy).suelta));
  COMPROBAR(nada(arrastrar(m, k1.cx, k1.cy, k3.cx, k3.cy).suelta));
  COMPROBAR(m.arriba() == 0 && m.navegacion().jugador() == 0 && m.atacante() == A{});
  r = m.atender(toque_en(k2.cx, k2.cy));
  COMPROBAR(r.vibracion == CLIC && m.arriba() == 2 && m.navegacion().jugador() == 2);
  COMPROBAR(m.atacante() == A{});
  // De IMPUESTO a COMANDANTE: J3 ataca a J1.
  radial_a(m, MAGIC_COMANDANTE);
  COMPROBAR(es_pareja(m, 0, 2));
}

// Paso 68.a: arrastrar en LISTA (de fila a fila, solo en uno atribuible) y, desde el paso 69.6, en
// FOCO (prueba_atacante_foco). Con 4, las filas de LISTA en y −72, −20, 32 y 84.
static void prueba_atacante_lista_foco() {
  using A = GestorPantallas::Atacante;
  ConfigPartida c = con_turnos();
  c.disposicion = Disposicion::Lista;
  GestorPantallas l(juego_magic(), c, fuente_fija);
  empezar_con_turno(l, 1);   // juega J2, en sus VIDAS
  COMPROBAR(l.arrastre_posible());
  // De la fila de J3 a la de J1: J1 es la víctima y J3, el elegido.
  Arrastrado a = arrastrar(l, 0, 32, 0, -72);
  COMPROBAR(a.suelta.vibracion == DOBLE && !a.otra && a.clics >= 1);
  COMPROBAR(l.navegacion().jugador() == 0 && l.atacante() == (A{2, false}));
  // Soltar en la propia fila o fuera de las filas: nada.
  COMPROBAR(nada(arrastrar(l, 0, 84, 0, 92).suelta));
  COMPROBAR(nada(arrastrar(l, 0, 84, 0, 6).suelta));   // entre dos filas
  COMPROBAR(l.atacante() == (A{2, false}));
  // Tocar la fila de la víctima: NADIE; otra vez, lo deducido (el que juega, J2).
  COMPROBAR(toca_nadie(l, 0, -72));
  COMPROBAR(l.atacante() == (A{1, true}));
  // En COMANDANTE las filas son de los rivales: no arrastra.
  radial_a(l, MAGIC_COMANDANTE);
  COMPROBAR(l.navegacion().en_por_rival() && !l.arrastre_posible());

  c.disposicion = Disposicion::Foco;
  prueba_atacante_foco(c);
}

// Paso 69.3: el selector de quién ataca (¿QUIÉN ATACA?): NADIE y los rivales en pie; el círculo
// k de la fila que lo pinta (hasta el paso 73 lo abría también la píldora de UNO).
static Entrada s_opcion(const GestorPantallas &g, int k) {
  const PuntoSelector c = selector_centro(g.selector().n, k);
  return toque_en(c.x, c.y);
}
// Paso 69.4: en LISTA, en un contador atribuible, la cabecera (la píldora "J2 ATACA", o el título
// sin atacante) elige quién ataca: con dos o más rivales en pie abre el
// selector, que vuelve a LISTA; con uno solo, alterna ese rival y NADIE. Tocar otra fila con un
// atacante elegido cambia de víctima y lo conserva; la del atacante pasa a ser la víctima y vuelve
// lo deducido. El arrastre, igual. Con 4, las filas en y −72, −20, 32 y 84 y la cabecera de −150 a
// −107.
static void prueba_atacante_lista_cabecera() {
  using A = GestorPantallas::Atacante;
  ConfigPartida c = con_turnos();
  c.disposicion = Disposicion::Lista;
  GestorPantallas g(juego_magic(), c, fuente_fija);
  empezar_con_turno(g, 1);   // juega J2
  g.atender(toque_en(0, -72));   // J1: lo deducido, J2
  COMPROBAR(g.navegacion().jugador() == 0 && g.atacante() == (A{1, true}));
  // La cabecera (también el borde de abajo de su banda) abre el selector.
  Reaccion r = g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Selector);
  COMPROBAR(g.selector_proposito() == PropositoSelector::Atacante);
  ListaSelector l = g.selector();
  COMPROBAR(l.n == 4 && l.op[1].jugador == 1 && l.op[1].deducida && l.op[3].jugador == 3);
  // Mantener cierra: de vuelta en la partida, en LISTA.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().config().disposicion == Disposicion::Lista && g.atacante() == (A{1, true}));
  // Elegir a J4 vuelve a LISTA con él.
  g.atender(toque_en(-60, MESA_LISTA_PILDORA_TOQUE_ABAJO));
  COMPROBAR(g.pantalla() == Pantalla::Selector);
  r = g.atender(s_opcion(g, 3));
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.navegacion().jugador() == 0 && g.atacante() == (A{3, false}));
  // Justo debajo de la banda, la primera fila (J1, la víctima: NADIE y otra vez lo deducido)…
  COMPROBAR(toca_nadie(g, 0, MESA_LISTA_PILDORA_TOQUE_ABAJO + 1));
  COMPROBAR(g.atacante() == (A{1, true}));
  // …y fuera de la banda a los lados, nada.
  COMPROBAR(nada(g.atender(toque_en(MESA_LISTA_PILDORA_TOQUE_X + 1, -120))));
  // Sin atacante (NADIE: se ve el título), la cabecera también abre el selector.
  g.atender(toque_en(0, -72));
  COMPROBAR(g.navegacion().modo_atacante() == ModoAtacante::Nadie && g.atacante() == A{});
  g.atender(toque_en(0, -130));
  COMPROBAR(g.pantalla() == Pantalla::Selector && g.selector().op[0].elegida);
  g.atender(s_opcion(g, 3));   // J4
  COMPROBAR(g.atacante() == (A{3, false}));
  // Otra fila con J4 elegido: J3 es la víctima y J4 sigue atacando.
  r = g.atender(toque_en(0, 32));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 2 && g.atacante() == (A{3, false}));
  // La fila del atacante: J4 pasa a ser la víctima, con lo deducido (J2).
  r = g.atender(toque_en(-90, 84));
  COMPROBAR(r.vibracion == CLIC && g.navegacion().jugador() == 3 && g.atacante() == (A{1, true}));
  // Con lo deducido, otra fila es como siempre: la elige, con lo deducido.
  g.atender(toque_en(0, -20));   // J2, el que juega: nadie
  COMPROBAR(g.navegacion().jugador() == 1 && g.atacante() == A{});
  g.atender(toque_en(0, 32));    // J3: J2
  COMPROBAR(g.navegacion().jugador() == 2 && g.atacante() == (A{1, true}));
  // La fila del atacante deducido, también: J2 es la víctima (y el que juega: nadie).
  g.atender(toque_en(0, -20));
  COMPROBAR(g.navegacion().jugador() == 1 && g.atacante() == A{});
  // El arrastre, igual: de J3 a J1, J3 ataca a J1.
  const Arrastrado a = arrastrar(g, 0, 32, 0, -72);
  COMPROBAR(a.suelta.vibracion == DOBLE && g.navegacion().jugador() == 0 &&
            g.atacante() == (A{2, false}));
  // En VENENO, igual (el atacante se conserva).
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.atacante() == (A{2, false}));
  g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
  COMPROBAR(g.pantalla() == Pantalla::Selector);
  g.atender(LARGA);
  // En COMANDANTE (por rival), la cabecera abre el selector sin NADIE (paso 69.5: el detalle, en
  // prueba_lista_comandante).
  radial_a(g, MAGIC_COMANDANTE);
  g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
  COMPROBAR(g.pantalla() == Pantalla::Selector);
  COMPROBAR(g.selector_proposito() == PropositoSelector::AtacanteRival);
  g.atender(LARGA);
  radial_a(g, MAGIC_VIDAS);
  // Con un solo rival en pie (J3 y J4 fuera), alterna sin selector, aunque sean 4.
  {
    GestorPantallas h(juego_magic(), c, fuente_fija);
    empezar_con_turno(h, 1);   // juega J2
    for (int y : {32, 84}) {
      h.atender(toque_en(-90, y));
      h.atender(rueda(-40));
      h.olvidar_cambio();
    }
    COMPROBAR(h.partida().jugador(2).ha_perdido() && h.partida().jugador(3).ha_perdido());
    h.atender(toque_en(0, -72));   // J1: lo deducido, J2
    COMPROBAR(h.atacante() == (A{1, true}));
    r = h.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
    COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && h.pantalla() == Pantalla::Partida);
    COMPROBAR(h.atacante() == A{});
    COMPROBAR(h.atender(toque_en(0, MESA_LISTA_PILDORA_CY)).vibracion == CLIC);
    COMPROBAR(h.atacante() == (A{1, false}));
  }
  // Con J3 fuera y tres en pie, el selector lleva NADIE y los dos rivales en pie (paso 69.3).
  {
    GestorPantallas h(juego_magic(), c, fuente_fija);
    empezar_con_turno(h, 0);   // juega J1
    h.atender(toque_en(-90, 32));
    h.atender(rueda(-40));
    h.olvidar_cambio();
    COMPROBAR(h.partida().jugador(2).ha_perdido());
    h.atender(toque_en(0, -20));   // J2: lo deducido, J1
    COMPROBAR(h.navegacion().jugador() == 1 && h.atacante() == (A{0, true}));
    h.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
    const ListaSelector m = h.selector();
    COMPROBAR(m.n == 3 && m.op[1].jugador == 0 && m.op[2].jugador == 3);
    h.atender(s_opcion(h, 2));
    COMPROBAR(h.atacante() == (A{3, false}));
  }
}

// Paso 69.5: LISTA·COMANDANTE al revés: quien ataca arriba (la píldora) y sus víctimas en las
// filas (con 4, en y −46, 14 y 74). Entrar desde el radial en el turno de la víctima (lo normal
// tras PASAR) pone al que juega de atacante y a la primera en pie de víctima (también en FOCO; en
// las mesas, como siempre). La cabecera abre el selector sin NADIE (cualquiera en pie,
// también la víctima) o, con dos en pie, da la vuelta a la pareja. El historial apunta la
// víctima y quien ataca.
static void prueba_lista_comandante() {
  ConfigPartida c = con_turnos();
  c.disposicion = Disposicion::Lista;
  // La entrada, en el turno de cada uno: J1 ataca a J2; los demás, a J1.
  for (int j = 0; j < 4; j++) {
    GestorPantallas g(juego_magic(), c, fuente_fija);
    empezar_con_turno(g, j);
    COMPROBAR(g.navegacion().jugador() == j && g.turnos().juega() == j);
    radial_a(g, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(g, j == 0 ? 1 : 0, j));
    COMPROBAR(g.atacante() == (GestorPantallas::Atacante{j, false}));
    // Volver a entrar en el mismo contador no cambia nada.
    g.atender(toque_en(0, 14));   // otra víctima
    const int v = g.navegacion().jugador();
    radial_a(g, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(g, v, j));
  }
  // Con la víctima en pie siguiente si la primera ha perdido: juega J1 y J2 está fuera.
  {
    GestorPantallas g(juego_magic(), c, fuente_fija);
    empezar_con_turno(g, 0);
    g.atender(toque_en(0, -20));   // J2
    g.atender(rueda(-40));
    g.olvidar_cambio();
    COMPROBAR(g.partida().jugador(1).ha_perdido());
    g.atender(toque_en(0, -72));   // J1, el que juega
    radial_a(g, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(g, 2, 0));
  }
  // Fuera del turno de la víctima, como antes: el que juega es el rival de serie.
  {
    GestorPantallas g(juego_magic(), c, fuente_fija);
    empezar_con_turno(g, 1);       // juega J2
    g.atender(toque_en(0, 32));    // J3
    radial_a(g, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(g, 2, 1));
  }
  // Con un atacante elegido en VIDAS (en el turno de la víctima), ese manda (69.4).
  {
    GestorPantallas g(juego_magic(), c, fuente_fija);
    empezar_con_turno(g, 0);       // juega J1, en sus VIDAS
    g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
    COMPROBAR(g.pantalla() == Pantalla::Selector && g.selector().op[3].jugador == 3);
    g.atender(s_opcion(g, 3));     // J4 ataca a J1
    radial_a(g, MAGIC_COMANDANTE);
    COMPROBAR(es_pareja(g, 0, 3));
  }
  // FOCO, igual; las mesas, como siempre (el primer rival de la víctima).
  for (Disposicion d : {Disposicion::Foco, Disposicion::Frente, Disposicion::Alrededor}) {
    ConfigPartida cd = c;
    cd.disposicion = d;
    GestorPantallas g(juego_magic(), cd, fuente_fija);
    empezar_con_turno(g, 2);       // juega J3
    radial_a(g, MAGIC_COMANDANTE);
    const bool nueva = d == Disposicion::Foco;
    COMPROBAR(nueva ? es_pareja(g, 0, 2) : es_pareja(g, 2, 0));
  }

  // Las filas y el historial: J1 ataca a J2; tocar J4 (74) lo hace víctima, la rueda le suma el
  // daño y se apunta con p = J4 y o = J1 (elegido, no por turno).
  GestorPantallas g(juego_magic(), c, fuente_fija);
  con_historial(g);
  empezar_con_turno(g, 0);
  radial_a(g, MAGIC_COMANDANTE);
  COMPROBAR(es_pareja(g, 1, 0));
  Reaccion r = g.atender(toque_en(60, 74));
  COMPROBAR(r.vibracion == CLIC && es_pareja(g, 3, 0));
  const int antes = s_historial.eventos();
  g.atender(rueda(4));
  g.olvidar_cambio();
  COMPROBAR(g.partida().valor(3, Contador{MAGIC_COMANDANTE, 0}) == 4);
  COMPROBAR(g.partida().jugador(3).valor(MAGIC_VIDAS) == 36);
  const Evento e = s_historial.evento(antes);
  COMPROBAR(e.tipo == TipoEvento::Cambio && e.jugador == 3 && e.rival == 0 && e.por_turno == 0);
  COMPROBAR(e.delta == 4);
  // La víctima ya elegida, nada; las filas no arrastran (quien ataca no tiene fila).
  COMPROBAR(nada(g.atender(toque_en(0, 74))) && !g.arrastre_posible());

  // La cabecera, con 4 en pie: el selector, sin NADIE, con los cuatro y quien ataca elegido.
  r = g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Selector);
  COMPROBAR(g.selector_proposito() == PropositoSelector::AtacanteRival);
  ListaSelector l = g.selector();
  COMPROBAR(l.n == 4);
  for (int k = 0; k < 4; k++) COMPROBAR(l.op[k].jugador == k && l.op[k].elegida == (k == 0));
  COMPROBAR(!l.op[0].deducida);
  // El rótulo de encima (−142) también abre; mantener cierra sin cambiar nada.
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Partida && es_pareja(g, 3, 0));
  g.atender(toque_en(30, MESA_LISTA_ETIQUETA_DY));
  COMPROBAR(g.pantalla() == Pantalla::Selector);
  // Quien ataca ya elegido: nada, a la partida.
  r = g.atender(s_opcion(g, 0));
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Partida && es_pareja(g, 3, 0));
  // Otro (J3): ataca a la misma víctima.
  g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
  r = g.atender(s_opcion(g, 2));
  COMPROBAR(cambio_con_clic(r) && es_pareja(g, 3, 2));
  // La víctima (J4): ataca a la primera en pie que no es ella, J1.
  g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
  g.atender(s_opcion(g, 3));
  COMPROBAR(g.pantalla() == Pantalla::Partida && es_pareja(g, 0, 3));
  // Con J2 y J3 fuera (dos en pie), sin selector: la pareja al revés, cada vez.
  for (int j : {1, 2}) {
    g.atender(toque_en(0, j == 1 ? 14 : 74));   // con J4 atacando: J2 (14) y J3 (74)
    radial_a(g, MAGIC_VIDAS);
    g.atender(rueda(-40));
    g.olvidar_cambio();
    radial_a(g, MAGIC_COMANDANTE);
  }
  COMPROBAR(g.partida().jugador(1).ha_perdido() && g.partida().jugador(2).ha_perdido());
  g.atender(toque_en(0, -46));   // J1, víctima de J4
  COMPROBAR(es_pareja(g, 0, 3));
  r = g.atender(toque_en(0, MESA_LISTA_PILDORA_CY));
  COMPROBAR(r.vibracion == CLIC && !r.pantalla_cambiada && g.pantalla() == Pantalla::Partida);
  COMPROBAR(es_pareja(g, 3, 0));
  COMPROBAR(g.atender(toque_en(0, MESA_LISTA_PILDORA_CY)).vibracion == CLIC && es_pareja(g, 0, 3));
  // Con 2 jugadores, igual.
  ConfigPartida c2 = con_turnos(magic_estandar());
  c2.ajustes[MAGIC_COMANDANTE] = true;
  c2.disposicion = Disposicion::Lista;
  GestorPantallas d(juego_magic(), c2, fuente_fija);
  empezar_con_turno(d, 1);   // juega J2
  radial_a(d, MAGIC_COMANDANTE);
  COMPROBAR(d.partida().jugadores() == 2 && es_pareja(d, 0, 1));
  COMPROBAR(d.atender(toque_en(0, MESA_LISTA_PILDORA_CY)).vibracion == CLIC && es_pareja(d, 1, 0));
  COMPROBAR(d.pantalla() == Pantalla::Partida);
}

static void prueba_historial_fin() {
  GestorPantallas g(juego_magic(), magic_estandar(), fuente_fija);
  con_historial(g);
  empezar(g);
  g.atender(rueda(-20));   // J1 cae: gana J2
  g.confirmar_fin();       // el grupo se cierra al llegar al fin, antes del Fin
  const int n = s_historial.eventos();
  COMPROBAR(n == 3);
  COMPROBAR(s_historial.evento(0).tipo == TipoEvento::Cambio);
  COMPROBAR(s_historial.evento(1).tipo == TipoEvento::Fuera);
  COMPROBAR(s_historial.evento(2).tipo == TipoEvento::Fin && s_historial.evento(2).jugador == 1);
  g.desbloquear_fin();
  g.atender(LARGA);   // CORREGIR
  COMPROBAR(s_historial.evento(3).tipo == TipoEvento::Corregir);
  g.atender(rueda(1));
  g.confirmar_fin();   // no ha acabado: nada
  // Otra vez al fin y TERMINAR: ACABADA.
  g.atender(rueda(-1));
  g.confirmar_fin();
  g.desbloquear_fin();
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  g.atender(TOQUE);   // RESULTADO: como TERMINAR
  COMPROBAR(s_hcierres == 1 && s_hultimo == EstadoCierre::Acabada);
  COMPROBAR(!s_historial.activo());
  COMPROBAR(s_historial.cierre().resultado.ganador == 1 && s_historial.cierre().n_fuera == 1);
}

static void prueba_historial_cierres() {
  // NUEVA PARTIDA a medias: SIN ACABAR, y empieza otro.
  GestorPantallas g(juego_magic(), magic_estandar(), fuente_fija);
  con_historial(g);
  empezar(g);
  g.atender(rueda(-2));
  g.atender(LARGA);
  g.atender(rueda(3));
  g.atender(TOQUE);   // SALIR AL MENÚ
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal && s_hcierres == 0);
  g.atender(rueda(1));   // NUEVA PARTIDA
  empezar(g);
  COMPROBAR(s_hcierres == 1 && s_hultimo == EstadoCierre::SinAcabar && s_heventos_al_cerrar == 1);
  COMPROBAR(s_historial.activo() && s_historial.eventos() == 0);
  // DESCARTAR: DESCARTADA.
  g.atender(LARGA);
  g.atender(rueda(4));
  g.atender(TOQUE);
  COMPROBAR(!g.partida_en_curso());
  COMPROBAR(s_hcierres == 2 && s_hultimo == EstadoCierre::Descartada && !s_historial.activo());
  // REINICIAR desde el fin: ACABADA y otro.
  empezar(g);
  acabar(g, -20);
  g.atender(rueda(2));   // REINICIAR
  g.atender(TOQUE);
  COMPROBAR(s_hcierres == 3 && s_hultimo == EstadoCierre::Acabada && s_historial.activo());
  // Sin historial, todo igual que en el 59.
  GestorPantallas h(juego_magic(), magic_estandar(), fuente_fija);
  empezar(h);
  h.atender(rueda(-2));
  h.olvidar_cambio();
  COMPROBAR(h.historial() == nullptr && h.partida().valor(0, h.partida().principal()) == 18);
}

// Con TURNOS: Empieza, PASAR (con lo que duró el turno) y TURNO ATRÁS, que deshace los cambios
// (decisión 8b).
static void prueba_historial_turnos() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  con_historial(g);
  g.tic(0);
  empezar_con_turno(g, 0);
  COMPROBAR(s_historial.eventos() == 1 && s_historial.evento(0).tipo == TipoEvento::Empieza);
  COMPROBAR(s_historial.evento(0).jugador == 0 && s_historial.evento(0).turno == 1);
  // En T1 no hay TURNO ATRÁS.
  g.atender(LARGA);
  COMPROBAR(g.pagina().opciones == 6);
  g.atender(LARGA);
  g.tic(30000);
  g.atender(rueda(-3));   // J1: 37
  g.atender(toque_en(0, 0));
  g.atender(toque_en(0, 0));   // PASAR a J2 (cierra el grupo antes: el toque)
  COMPROBAR(s_historial.eventos() == 3);
  const Evento &p = s_historial.evento(2);
  COMPROBAR(p.tipo == TipoEvento::Pasar && p.jugador == 1 && p.turno == 2 && p.delta == 30);
  COMPROBAR(g.cambios_turno() == 0);
  // En T2: J3 cae y J2 pierde 5, con la cápsula abierta al abrir la pausa.
  g.atender(toque_en(-80, 80));   // J3
  g.atender(rueda(-40));
  g.atender(toque_en(80, -80));   // J2 (arriba a la derecha)
  COMPROBAR(g.navegacion().jugador() == 1);
  g.atender(rueda(-5));
  COMPROBAR(g.partida().jugador(2).ha_perdido() && g.cambio() == -5);
  g.atender(LARGA);   // la pausa: cierra el grupo
  COMPROBAR(g.cambio() == 0 && g.cambios_turno() == 2);
  COMPROBAR(s_cuantos(TipoEvento::Fuera) == 1);
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "TURNO ATRÁS"));
  COMPROBAR(igual(g.pagina().texto, "A J1 \xC2\xB7 2 CAMBIOS"));
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.turno && r.partida_cambiada && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.turnos().juega() == 0 && g.turnos().numero() == 1);
  // Los valores, como al PASAR: J1 a 37, J2 y J3 a 40 y J3 en pie otra vez.
  COMPROBAR(g.partida().valor(0, g.partida().principal()) == 37);
  COMPROBAR(g.partida().valor(1, g.partida().principal()) == 40);
  COMPROBAR(g.partida().valor(2, g.partida().principal()) == 40);
  COMPROBAR(!g.partida().jugador(2).ha_perdido());
  // Del historial, el Pasar y lo de detrás: quedan Empieza y el Cambio de J1.
  COMPROBAR(s_historial.eventos() == 2 && s_cuantos(TipoEvento::Pasar) == 0);
  COMPROBAR(s_cuantos(TipoEvento::Fuera) == 0);
  // Dos veces, no.
  g.atender(LARGA);
  COMPROBAR(g.pagina().opciones == 6);
  // Sin cambios tras PASAR, el de siempre: "A J1 (T1)".
  g.atender(LARGA);
  g.atender(toque_en(0, 0));
  g.atender(toque_en(0, 0));
  g.atender(LARGA);
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().texto, "A J1 (T1)"));
  // En inglés, con 1: "TO P1 · 1 CHANGE" (en pagina_pausa).
  Carrusel c(5, 1, false);
  COMPROBAR(igual(pagina_pausa(OpcionMenu::TurnoAnterior, c, EN, 0, 1, 1).texto,
                  "TO P1 \xC2\xB7 1 CHANGE"));
}

// HISTORIAL (paso 60.6): la segunda de la pausa (la tercera con TURNO ATRÁS) y del fin; la rueda
// fila a fila con tope, deslizar de 4 en 4, tocar alterna turno y tiempo (solo con TURNOS),
// mantener vuelve; el reloj corre desde la pausa y no desde el fin.
static void prueba_historial_pantalla() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  con_historial(g);
  empezar_con_turno(g, 0);
  for (int k = 0; k < 7; k++) {   // 7 cambios
    g.atender(rueda(-1));
    g.olvidar_cambio();
  }
  g.atender(LARGA);
  g.atender(rueda(2));
  COMPROBAR(igual(g.pagina().rotulo, "HISTORIAL") && igual(g.pagina().texto, "7 CAMBIOS"));
  COMPROBAR(g.pagina().icono == IconoMenu::Lista);
  g.tic(10000);
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && g.pantalla() == Pantalla::Historial);
  COMPROBAR(g.historial_seleccion() == 0 && !g.historial_tiempo() && !g.historial_resumen());
  COMPROBAR(g.historial_total() == 8);   // empieza y 7 cambios
  COMPROBAR(g.turnos().corriendo());     // desde la pausa, corre
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE && g.historial_seleccion() == 0);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && g.historial_seleccion() == 1);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC && g.historial_seleccion() == 5);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE && g.historial_seleccion() == 7);
  COMPROBAR(g.atender(deslizar(Direccion::Arriba)).vibracion == CLIC && g.historial_seleccion() == 3);
  r = g.atender(TOQUE);
  COMPROBAR(r.historial_modo && r.vibracion == CLIC && g.historial_tiempo());
  r = g.atender(TOQUE);
  COMPROBAR(r.historial_modo && !g.historial_tiempo());
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Pausa);
  COMPROBAR(igual(g.pagina().rotulo, "HISTORIAL"));
  // Sin TURNOS: el tiempo, y tocar no hace nada.
  GestorPantallas h(juego_magic(), magic_commander(), fuente_fija);
  con_historial(h);
  empezar(h);
  h.atender(LARGA);
  h.atender(rueda(2));
  h.atender(TOQUE);
  COMPROBAR(h.pantalla() == Pantalla::Historial && h.historial_tiempo() && h.historial_total() == 0);
  COMPROBAR(nada(h.atender(TOQUE)));
  // Desde el fin: con el resumen delante y el reloj parado.
  GestorPantallas f(juego_magic(), magic_estandar(), fuente_fija);
  con_historial(f);
  empezar(f);
  acabar(f, -20);
  // RESULTADO con la mini gráfica (paso 60.9): de subtítulo, solo la duración.
  COMPROBAR(f.pagina().grafica && igual(f.pagina().texto, "0:00") && igual(f.pagina().texto2, ""));
  COMPROBAR(f.grafica(nullptr).hay && f.grafica(nullptr).series == 2);
  f.atender(rueda(1));
  COMPROBAR(!f.pagina().grafica);
  COMPROBAR(igual(f.pagina().rotulo, "HISTORIAL") && igual(f.pagina().texto, "1 CAMBIO"));
  f.atender(TOQUE);
  COMPROBAR(f.pantalla() == Pantalla::Historial && f.historial_resumen());
  COMPROBAR(f.historial_total() == 2 + 3);   // 2 jugadores; cambio, fuera y fin
  COMPROBAR(!f.turnos().corriendo());
  f.atender(LARGA);
  COMPROBAR(f.pantalla() == Pantalla::FinPartida && igual(f.pagina().rotulo, "HISTORIAL"));
}

// Paso 66 (names.set por el USB): poner_nombre cambia el de NUEVA PARTIDA (config() y la copia
// en edición), lo apunta en los de siempre si no es "" y quitarlo no los toca.
static void prueba_poner_nombre_usb() {
  GestorPantallas g(juego_magic(), magic_commander());
  g.poner_nombre(0, "ANA");
  g.poner_nombre(2, "LUIS");
  COMPROBAR(igual(g.config().nombres[0], "ANA") && igual(g.config().nombres[2], "LUIS"));
  COMPROBAR(igual(g.config_en_edicion().nombres[2], "LUIS"));
  COMPROBAR(nombres_recientes_cuantos(g.recientes()) == 2 && igual(g.recientes().n[0], "LUIS"));
  g.poner_nombre(0, "");
  COMPROBAR(igual(g.config().nombres[0], "") && nombres_recientes_cuantos(g.recientes()) == 2);
  // Fuera de rango, nada.
  g.poner_nombre(4, "EVA");
  g.poner_nombre(-1, "EVA");
  COMPROBAR(nombres_recientes_cuantos(g.recientes()) == 2);
}

// Paso 75 (colors.set por el USB): poner_color cambia el de NUEVA PARTIDA (config() y la copia
// en edición), intercambia con quien lo lleva y no admite fuera de rango.
static void prueba_poner_color_usb() {
  GestorPantallas g(juego_magic(), magic_commander());
  COMPROBAR(g.poner_color(0, 5));
  COMPROBAR(g.config().colores[0] == 5 && g.config_en_edicion().colores[0] == 5);
  COMPROBAR(g.poner_color(1, 5));
  COMPROBAR(g.config().colores[1] == 5 && g.config().colores[0] == 1);
  COMPROBAR(g.config_nueva_en_edicion().colores[0] == 1);
  COMPROBAR(!g.poner_color(4, 0) && !g.poner_color(0, 8) && !g.poner_color(0, -1));
  COMPROBAR(g.config().colores[0] == 1 && g.config().colores[1] == 5);
}

// Marca en el radial la opción del marcador m (paso 70) tocando su icono.
static void radial_a_marcador(GestorPantallas &g, int m) {
  const ListaRadial &l = g.radial();
  for (int k = 0; k < l.n; k++) {
    if (l.op[k].tipo != TipoOpcionRadial::Marcador || l.op[k].marcador != m) continue;
    const PuntoRadial p = radial_posicion(l, k);
    g.atender(toque_en(p.x, p.y));
  }
}

// Abre el radial (con su botón), marca el marcador m y toca el centro (paso 70.5: el selector).
static Reaccion abrir_marcador(GestorPantallas &g, int m) {
  const ConfigPartida &c = g.partida().config();
  g.atender(toque_en(0, partida_boton_abajo(c) ? PARTIDA_BOTON_DY : 0));
  radial_a_marcador(g, m);
  return g.atender(toque_en(0, 0));
}

// Toca la opción del jugador j (-1, NADIE) en el selector.
static Reaccion elegir_en_selector(GestorPantallas &g, int j) {
  const ListaSelector l = g.selector();
  for (int k = 0; k < l.n; k++) {
    if (l.op[k].jugador != j) continue;
    const PuntoSelector q = selector_centro(l.n, k);
    return g.atender(toque_en(q.x, q.y));
  }
  return {};
}

// Toca en el selector de un estado (paso 72.4) el valor v (-1, NADA).
static Reaccion elegir_valor(GestorPantallas &g, int v) {
  const ListaSelector l = g.selector();
  for (int k = 0; k < l.n; k++) {
    if (l.op[k].valor != v) continue;
    const PuntoSelector q = selector_centro(l.n, k);
    return g.atender(toque_en(q.x, q.y));
  }
  return {};
}

// Pone el estado m en el valor v desde el radial: abre su selector y toca el valor.
static Reaccion poner_estado(GestorPantallas &g, int m, int v) {
  abrir_marcador(g, m);
  return elegir_valor(g, v);
}

// Los marcadores en el radial (paso 70.3, selector del estado desde el 72.4): el estado de Magic
// (DIA Y NOCHE, el 2) abre su selector al tocar el centro (Clic, encima de la partida) con un
// círculo por valor y NADA; elegir uno lo pone (Clic, a la partida, con aviso), NADA lo quita (sin
// aviso) y el mismo no hace nada. Mantener solo cierra, en el radial y en el selector. Se vacían al
// empezar y REINICIAR; TURNO ATRÁS los deja como al PASAR; cargar_marcadores() pone los guardados
// si valen.
static void prueba_marcadores_radial() {
  constexpr int DIA_NOCHE = 2;
  GestorPantallas g(juego_magic(), con_marcadores(magic_commander()), fuente_fija);
  empezar(g);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == -1);
  g.atender(toque_en(0, 0));
  radial_a_marcador(g, DIA_NOCHE);
  COMPROBAR(g.radial().op[g.radial_marca()].marcador == DIA_NOCHE);
  Reaccion r = g.atender(toque_en(0, 0));
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Selector &&
            g.selector_proposito() == PropositoSelector::Estado && !r.partida_cambiada);
  COMPROBAR(igual(g.selector_titulo(), "DIA Y NOCHE"));
  // DIA, NOCHE y NADA, este el de ahora.
  COMPROBAR(g.selector().n == 3 && g.selector().op[2].valor == -1 && g.selector().op[2].elegida &&
            !g.selector().op[0].elegida && igual(g.selector().op[0].nombre, "DIA") &&
            igual(g.selector().op[1].nombre, "NOCHE"));
  // Fuera de los círculos (con 3, en fila en y 0), nada.
  COMPROBAR(nada(g.atender(toque_en(0, -130))) && nada(g.atender(toque_en(0, 120))) &&
            g.pantalla() == Pantalla::Selector);
  r = elegir_valor(g, 0);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && r.marcador == DIA_NOCHE &&
            r.partida_cambiada && !r.guardar_partida_ya && r.aviso_marcador);   // 70.4: el aviso
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == 0);   // DIA
  r = poner_estado(g, DIA_NOCHE, 1);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == 1 && r.aviso_marcador);   // NOCHE
  abrir_marcador(g, DIA_NOCHE);
  COMPROBAR(g.selector().op[1].elegida && !g.selector().op[0].elegida && !g.selector().op[2].elegida);
  // El mismo valor: nada (vuelve igual).
  r = elegir_valor(g, 1);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && r.marcador == -1 &&
            !r.partida_cambiada && !r.aviso_marcador);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == 1);
  r = poner_estado(g, DIA_NOCHE, 0);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == 0);   // DIA otra vez
  // Mantener en el radial con él marcado ya no lo quita: solo cierra.
  g.atender(toque_en(0, 0));
  radial_a_marcador(g, DIA_NOCHE);
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && r.marcador == -1 &&
            !r.partida_cambiada && !r.aviso_marcador);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == 0);
  // Mantener en su selector, también: cierra sin cambiar nada.
  abrir_marcador(g, DIA_NOCHE);
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && !r.partida_cambiada);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == 0);
  // NADA lo quita, sin aviso; con él ya sin valor, nada.
  r = poner_estado(g, DIA_NOCHE, -1);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && r.marcador == DIA_NOCHE &&
            r.partida_cambiada && !r.aviso_marcador);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == -1);
  r = poner_estado(g, DIA_NOCHE, -1);
  COMPROBAR(r.vibracion == CLIC && r.marcador == -1 && !r.partida_cambiada);
  // Con una marca marcada (el monarca, el 0), mantener cierra y tocar el centro, por ahora nada
  // (el selector llega en el 70.5)… salvo que ya esté: lo mira prueba_marcadores_selector.
  COMPROBAR(abre_y_cierra_radial(g));

  // REINICIAR (y NUEVA PARTIDA) los vacía.
  poner_estado(g, DIA_NOCHE, 0);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == 0);
  g.atender(LARGA);                  // la pausa
  g.atender(rueda(10));              // la última: REINICIAR
  COMPROBAR(igual(g.pagina().rotulo, "REINICIAR"));
  g.atender(TOQUE);
  COMPROBAR(marcadores_valor(juego_magic(), g.marcadores(), DIA_NOCHE) == -1);

  // cargar_marcadores(): los que valen, sí; los que no, vacíos.
  EstadoMarcadores e;
  marcadores_reiniciar(juego_magic(), e);
  marcadores_pasar(juego_magic(), e, 0, 2);
  g.cargar_marcadores(e);
  COMPROBAR(g.marcadores() == e);
  e.v[0] = 9;
  g.cargar_marcadores(e);
  COMPROBAR(marcadores_dueno(juego_magic(), g.marcadores(), 0) == -1);
  // Paso 70.1: en una partida con el monarca en NO (Magic de serie), un monarca guardado no vale.
  GestorPantallas no(juego_magic(), magic_commander(), fuente_fija);
  empezar(no);
  marcadores_pasar(juego_magic(), e, 0, 2);
  e.v[0] = 2;
  no.cargar_marcadores(e);
  COMPROBAR(marcadores_dueno(juego_magic(), no.marcadores(), 0) == -1);
  // Y el radial no lleva ninguno.
  no.atender(toque_en(0, 0));
  COMPROBAR(no.pantalla() == Pantalla::Radial && no.radial().marcadores == 0);

  // TURNO ATRÁS: los marcadores vuelven a como estaban al PASAR.
  GestorPantallas t(juego_magic(), con_marcadores(con_turnos()), fuente_fija);
  empezar_con_turno(t, 0);
  t.atender(toque_en(0, 0));
  t.atender(toque_en(0, 0));   // PASAR: a J2
  poner_estado(t, DIA_NOCHE, 0);
  COMPROBAR(marcadores_valor(juego_magic(), t.marcadores(), DIA_NOCHE) == 0);
  t.atender(LARGA);
  t.atender(rueda(1));
  COMPROBAR(igual(t.pagina().rotulo, "TURNO ATRÁS"));
  t.atender(TOQUE);
  COMPROBAR(marcadores_valor(juego_magic(), t.marcadores(), DIA_NOCHE) == -1);
}

// El selector de un marcador (paso 70.5): una marca (MONARCA) pasa al tocar a alguien y vuelve a la
// partida; NADIE se la quita; un sí/no (BENDICION) se marca y desmarca y se queda; mantener vuelve.
static void prueba_marcadores_selector() {
  const DefinicionJuego &d = juego_magic();
  GestorPantallas g(d, con_marcadores(magic_commander()), fuente_fija);
  empezar(g);
  Reaccion r = abrir_marcador(g, 0);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Selector);
  COMPROBAR(g.selector_proposito() == PropositoSelector::Marca && igual(g.selector_titulo(), "MONARCA"));
  COMPROBAR(g.selector().n == 5);
  r = elegir_en_selector(g, 2);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && r.marcador == 0 &&
            r.partida_cambiada);
  COMPROBAR(marcadores_dueno(d, g.marcadores(), 0) == 2);
  // Al mismo, nada cambia (vuelve igual).
  abrir_marcador(g, 0);
  r = elegir_en_selector(g, 2);
  COMPROBAR(g.pantalla() == Pantalla::Partida && r.marcador == -1 && !r.partida_cambiada);
  // NADIE.
  abrir_marcador(g, 0);
  elegir_en_selector(g, -1);
  COMPROBAR(marcadores_dueno(d, g.marcadores(), 0) == -1);
  // El sí/no: se cierra al tocar (paso 72.2); para marcar a dos jugadores se abre dos veces.
  r = abrir_marcador(g, 3);
  COMPROBAR(g.pantalla() == Pantalla::Selector && g.selector_proposito() == PropositoSelector::SiNo);
  COMPROBAR(g.selector().n == 4);
  r = elegir_en_selector(g, 1);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && r.marcador == 3 &&
            r.partida_cambiada);
  abrir_marcador(g, 3);
  COMPROBAR(g.selector().op[1].marcada && !g.selector().op[3].marcada);
  elegir_en_selector(g, 3);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  COMPROBAR(marcadores_tiene(d, g.marcadores(), 3, 1) && marcadores_tiene(d, g.marcadores(), 3, 3));
  abrir_marcador(g, 3);
  r = elegir_en_selector(g, 1);   // desmarca y cierra
  COMPROBAR(g.pantalla() == Pantalla::Partida && r.marcador == 3);
  COMPROBAR(!marcadores_tiene(d, g.marcadores(), 3, 1) && marcadores_tiene(d, g.marcadores(), 3, 3));
  // Mantener cierra sin cambiar nada.
  abrir_marcador(g, 3);
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Partida && !r.partida_cambiada);
  // Mantener en el selector de una marca vuelve sin cambiar nada.
  abrir_marcador(g, 1);
  r = g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Partida && !r.partida_cambiada);
  COMPROBAR(marcadores_dueno(d, g.marcadores(), 1) == -1);
}

// Las marcas que suman (paso 70.6, Catán): pasar el ejército resta 2 al que lo pierde y suma 2 al
// que lo gana, con sus cápsulas y un Cambio de historial por cada lado (que al reanudar cuadran);
// la rueda no baja de lo que suman las marcas; J4 llega a 10 con una marca y gana (con la espera
// del fin); TURNO ATRÁS lo deshace todo.
static void prueba_marcadores_suman() {
  static JuegoCargado s_catan;
  juego_de_fichero("pruebas/juegos/es/catan.json", s_catan);
  const DefinicionJuego &d = s_catan.def;
  const int puntos = juego_contador(d, "points"), ejercito = 0, ruta = 1;
  GestorPantallas g(d, con_turnos(serie_sin_turnos(d)), fuente_fija);
  con_historial(g);
  empezar_con_turno(g, 0);
  const Contador pc{puntos, -1};
  COMPROBAR(g.partida().valor(0, pc) == 2 && g.partida().jugadores() == 4);
  // J1 consigue el ejército: 4 puntos.
  abrir_marcador(g, ejercito);
  Reaccion r = elegir_en_selector(g, 0);
  COMPROBAR(g.pantalla() == Pantalla::Partida && r.marcador == ejercito && r.cambio_acumulado);
  COMPROBAR(g.partida().valor(0, pc) == 4 && marcadores_dueno(d, g.marcadores(), ejercito) == 0);
  CapsulasCambio k = g.capsulas();
  COMPROBAR(k.n == 1 && k.c[0].jugador == 0 && igual(k.c[0].texto, "+2") && !k.c[0].malo);
  COMPROBAR(s_cuantos(TipoEvento::Cambio) == 1);
  g.olvidar_cambio();   // los 2,5 s del .ino
  COMPROBAR(g.capsulas().n == 0);
  // La rueda no baja de 2 (el mínimo, 0, más los 2 del ejército).
  r = g.atender(rueda(-10));
  COMPROBAR(g.partida().valor(0, pc) == 2 && r.vibracion == DOBLE);
  r = g.atender(rueda(-1));
  COMPROBAR(g.partida().valor(0, pc) == 2 && r.suma == ResultadoSuma::Tope && !r.partida_cambiada);
  g.atender(rueda(2));   // 4 otra vez
  g.olvidar_cambio();
  // El ejército pasa a J3: J1 −2, J3 +2.
  abrir_marcador(g, ejercito);
  elegir_en_selector(g, 2);
  COMPROBAR(g.partida().valor(0, pc) == 2 && g.partida().valor(2, pc) == 4);
  k = g.capsulas();
  COMPROBAR(k.n == 2 && k.c[0].jugador == 0 && igual(k.c[0].texto, "\xE2\x88\x92" "2") &&
            k.c[0].malo && k.c[1].jugador == 2 && igual(k.c[1].texto, "+2"));
  // Al reanudar, lo apuntado cuadra con la partida: ningún Valor que corregir.
  COMPROBAR(historial_valor(s_historial, 0, puntos, -1, 2) == 2);
  COMPROBAR(historial_valor(s_historial, 2, puntos, -1, 2) == 4);
  g.olvidar_cambio();

  // PASAR a J2 y, en su turno, J4 llega a 8 con la rueda y la ruta lo deja en 10: gana.
  g.atender(toque_en(0, 0));
  g.atender(toque_en(0, 0));   // PASAR
  COMPROBAR(g.turnos().juega() == 1);
  g.atender(toque_en(80, 80));   // J4 (abajo a la derecha, en FRENTE)
  COMPROBAR(g.navegacion().jugador() == 3);
  g.atender(rueda(6));
  g.olvidar_cambio();
  COMPROBAR(g.partida().valor(3, pc) == 8 && !g.fin_pendiente());
  abrir_marcador(g, ruta);
  r = elegir_en_selector(g, 3);
  COMPROBAR(g.partida().valor(3, pc) == 10 && r.fin_pendiente && g.fin_pendiente());
  // TURNO ATRÁS (antes del fin: la espera se quita con otra entrada que vuelve a dejarla en curso)
  // deshace la rueda y la marca.
  g.confirmar_fin();
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(partida_resultado(g.partida()).estado == EstadoPartida::Gana &&
            partida_resultado(g.partida()).ganador == 3);
  g.desbloquear_fin();
  g.atender(LARGA);   // CORREGIR
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  g.atender(LARGA);   // la pausa
  g.atender(rueda(1));
  COMPROBAR(igual(g.pagina().rotulo, "TURNO ATRÁS"));
  g.atender(TOQUE);
  COMPROBAR(g.partida().valor(3, pc) == 2 && g.partida().valor(2, pc) == 4);
  COMPROBAR(marcadores_dueno(d, g.marcadores(), ruta) == -1 &&
            marcadores_dueno(d, g.marcadores(), ejercito) == 2);
  COMPROBAR(partida_resultado(g.partida()).estado == EstadoPartida::EnCurso);
}

// Paso 71: los marcadores en el historial. En Catán, pasar el ejército apunta su "marker" detrás
// del grupo de giros que hubiera abierto y delante de los ±2, con el mismo t. En Magic, el sí/no
// (1 y 0), el estado (el valor y, al quitarlo, sin él), TURNO ATRÁS los quita con lo demás, la
// reserva llena no los deja, y el cierre lleva cómo acabaron.
static void prueba_marcadores_historial() {
  static JuegoCargado s_catan;
  juego_de_fichero("pruebas/juegos/es/catan.json", s_catan);
  const DefinicionJuego &d = s_catan.def;
  const int puntos = juego_contador(d, "points"), ejercito = 0;
  GestorPantallas g(d, con_turnos(serie_sin_turnos(d)), fuente_fija);
  con_historial(g);
  empezar_con_turno(g, 0);
  g.atender(rueda(1));   // J1 +1: un grupo abierto
  abrir_marcador(g, ejercito);
  elegir_en_selector(g, 0);
  int n = s_historial.eventos();
  COMPROBAR(n >= 3);
  const Evento &giro = s_historial.evento(n - 3);
  const Evento &marca = s_historial.evento(n - 2);
  const Evento &suma = s_historial.evento(n - 1);
  COMPROBAR(giro.tipo == TipoEvento::Cambio && giro.contador == puntos && giro.delta == 1);
  COMPROBAR(marca.tipo == TipoEvento::Marcador && marca.contador == ejercito && marca.jugador == 0 &&
            marca.rival == -1 && marca.valor == -1);
  COMPROBAR(suma.tipo == TipoEvento::Cambio && suma.jugador == 0 && suma.delta == 2 && suma.valor == 5);
  COMPROBAR(marca.t_s == suma.t_s && giro.t_s <= marca.t_s);
  g.olvidar_cambio();
  // A J3: marker, −2 a J1 y +2 a J3, los tres con el mismo t.
  abrir_marcador(g, ejercito);
  elegir_en_selector(g, 2);
  n = s_historial.eventos();
  const Evento &m2 = s_historial.evento(n - 3);
  COMPROBAR(m2.tipo == TipoEvento::Marcador && m2.jugador == 2 && m2.rival == 0);
  COMPROBAR(s_historial.evento(n - 2).tipo == TipoEvento::Cambio && s_historial.evento(n - 2).jugador == 0 &&
            s_historial.evento(n - 2).delta == -2);
  COMPROBAR(s_historial.evento(n - 1).tipo == TipoEvento::Cambio && s_historial.evento(n - 1).jugador == 2 &&
            s_historial.evento(n - 1).delta == 2);
  COMPROBAR(m2.t_s == s_historial.evento(n - 1).t_s && m2.t_s == s_historial.evento(n - 2).t_s);
  // La que ya la tiene: nada.
  abrir_marcador(g, ejercito);
  elegir_en_selector(g, 2);
  COMPROBAR(s_historial.eventos() == n);
  // Lo que dicen los eventos es lo que tiene la partida.
  COMPROBAR(historial_estado_marcadores(s_historial, d) == g.marcadores());

  constexpr int DIA_NOCHE = 2, BENDICION = 3;
  GestorPantallas t(juego_magic(), con_marcadores(con_turnos()), fuente_fija);
  con_historial(t);
  empezar_con_turno(t, 0);
  // La bendición: J3 sí y luego no (el selector se cierra al tocar: se abre otra vez).
  abrir_marcador(t, BENDICION);
  elegir_en_selector(t, 2);
  const Evento &si = s_historial.evento(s_historial.eventos() - 1);
  COMPROBAR(si.tipo == TipoEvento::Marcador && si.contador == BENDICION && si.jugador == 2 && si.valor == 1);
  abrir_marcador(t, BENDICION);
  elegir_en_selector(t, 2);
  const Evento &no = s_historial.evento(s_historial.eventos() - 1);
  COMPROBAR(no.tipo == TipoEvento::Marcador && no.jugador == 2 && no.valor == 0);
  COMPROBAR(t.pantalla() == Pantalla::Partida);
  // El día y quitarlo con NADA (paso 72.4).
  poner_estado(t, DIA_NOCHE, 0);
  const Evento &dia = s_historial.evento(s_historial.eventos() - 1);
  COMPROBAR(dia.tipo == TipoEvento::Marcador && dia.contador == DIA_NOCHE && dia.jugador == -1 && dia.valor == 0);
  poner_estado(t, DIA_NOCHE, -1);
  const Evento &quita = s_historial.evento(s_historial.eventos() - 1);
  COMPROBAR(quita.tipo == TipoEvento::Marcador && quita.contador == DIA_NOCHE && quita.valor == -1);
  const int antes = s_cuantos(TipoEvento::Marcador);
  COMPROBAR(antes == 4);
  // TURNO ATRÁS: lo de detrás del PASAR, también los marcadores.
  t.atender(toque_en(0, 0));
  t.atender(toque_en(0, 0));   // PASAR: a J2
  poner_estado(t, DIA_NOCHE, 0);   // DIA (estaba sin valor)
  COMPROBAR(s_cuantos(TipoEvento::Marcador) == antes + 1);
  t.atender(LARGA);
  t.atender(rueda(1));
  COMPROBAR(igual(t.pagina().rotulo, "TURNO ATRÁS"));
  t.atender(TOQUE);
  COMPROBAR(s_cuantos(TipoEvento::Marcador) == antes);
  COMPROBAR(historial_estado_marcadores(s_historial, juego_magic()) == t.marcadores());
  // Con la reserva llena, no se apunta (como un cambio).
  while (s_historial.apuntar(Evento{})) {
  }
  COMPROBAR(s_historial.lleno());
  const int lleno = s_historial.eventos();
  poner_estado(t, DIA_NOCHE, 0);
  COMPROBAR(marcadores_valor(juego_magic(), t.marcadores(), DIA_NOCHE) == 0 && s_historial.eventos() == lleno);
  // El monarca a J4, y el cierre (REINICIAR) lleva cómo acaban (lo del gestor, aunque no se
  // haya podido apuntar).
  abrir_marcador(t, 0);
  elegir_en_selector(t, 3);
  t.atender(LARGA);                  // la pausa
  t.atender(rueda(10));              // la última: REINICIAR
  COMPROBAR(igual(t.pagina().rotulo, "REINICIAR"));
  t.atender(TOQUE);
  COMPROBAR(s_hcierres == 1 && s_hcierre.n_marcadores == 4 && s_hcierre.marcas[0] == 3 &&
            s_hcierre.marcas[DIA_NOCHE] == 0 && s_hcierre.marcas[BENDICION] == 0);
}


// --- CONTADORES en la pausa (paso 72.6) ---

// Abre la pausa y entra en CONTADORES (la página de la pausa, no la de FORMATO).
static void entrar_en_contadores_pausa(GestorPantallas &g) {
  g.atender(LARGA);
  for (int i = 0; i < MENU_OPCIONES_MAX && !igual(g.pagina().rotulo, "CONTADORES"); i++) {
    g.atender(rueda(1));
  }
  COMPROBAR(igual(g.pagina().rotulo, "CONTADORES") && g.pantalla() == Pantalla::Pausa);
  const Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && !r.partida_cambiada);
  COMPROBAR(g.pantalla() == Pantalla::Contadores && g.contadores_en_partida());
}

// Mantener: se aplica y se vuelve a la pausa, con CONTADORES elegido.
static Reaccion salir_de_contadores_pausa(GestorPantallas &g) {
  const Reaccion r = g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Pausa && igual(g.pagina().rotulo, "CONTADORES"));
  return r;
}

// De Magic, VENENO, IMPUESTO, COMANDANTE, MONARCA, INICIATIVA, DIA Y NOCHE y BENDICION, en ese
// orden: baja a la página k.
static void a_activable(GestorPantallas &g, int k) {
  for (int i = 0; i < k; i++) g.atender(deslizar(Direccion::Abajo));
}

static bool activable_es(GestorPantallas &g, const char *t) {
  const PaginaMenu p = g.pagina();
  return igual(p.texto, t);
}

// Encender el MONARCA a mitad de partida: la config de la partida solo cambia al salir; sale en
// el radial y su marcador se apunta; config() (la de NUEVA PARTIDA) solo cambia en esa fila.
static void prueba_activables_pausa_encender() {
  const DefinicionJuego &d = juego_magic();
  GestorPantallas g(d, magic_commander(), fuente_fija);
  con_historial(g);
  empezar(g);
  const ConfigPartida antes = g.config();
  COMPROBAR(!config_marcador_activo(d, g.partida().config(), 0));
  entrar_en_contadores_pausa(g);
  COMPROBAR(g.pagina().opciones == 7 && igual(g.pagina().rotulo, "VENENO"));
  COMPROBAR(g.pagina().seccion == SeccionMenu::Formato && g.pagina().icono != IconoMenu::Contadores);
  a_activable(g, 3);
  COMPROBAR(igual(g.pagina().rotulo, "MONARCA") && activable_es(g, "NO"));
  const Reaccion giro = g.atender(rueda(1));
  COMPROBAR(giro.vibracion == CLIC && !giro.partida_cambiada && !giro.guardar_config);
  COMPROBAR(activable_es(g, "S\xC3\x8D"));
  // Aún no: se aplica al salir.
  COMPROBAR(!config_marcador_activo(d, g.partida().config(), 0) && g.config() == antes);
  const Reaccion r = salir_de_contadores_pausa(g);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.activables_cambiados);
  COMPROBAR(r.partida_cambiada && r.guardar_partida_ya && r.guardar_config);
  COMPROBAR(config_marcador_activo(d, g.partida().config(), 0));
  ConfigPartida esperada = antes;
  esperada.marcadores = static_cast<uint8_t>(esperada.marcadores | 1u);
  COMPROBAR(g.config() == esperada);   // solo esa fila
  COMPROBAR(marcadores_validos(d, g.partida().config(), g.marcadores()));
  COMPROBAR(g.pagina().opciones == 6);   // sin TURNOS, ni TURNO ATRÁS
  // Vuelve a la partida: el radial lo trae y su marcador se apunta.
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Partida);
  const Reaccion m = abrir_marcador(g, 0);
  COMPROBAR(m.vibracion == CLIC && g.pantalla() == Pantalla::Selector);
  const Reaccion e = elegir_en_selector(g, 2);
  COMPROBAR(e.marcador == 0 && marcadores_dueno(d, g.marcadores(), 0) == 2);
  const Evento &ev = s_historial.evento(s_historial.eventos() - 1);
  COMPROBAR(ev.tipo == TipoEvento::Marcador && ev.contador == 0 && ev.jugador == 2);
  // Mantener sin cambiar nada: no hay nada que guardar.
  entrar_en_contadores_pausa(g);
  const int n = s_historial.eventos();
  const Reaccion nada_que_guardar = salir_de_contadores_pausa(g);
  COMPROBAR(!nada_que_guardar.activables_cambiados && !nada_que_guardar.guardar_config &&
            !nada_que_guardar.guardar_partida_ya && !nada_que_guardar.partida_cambiada);
  COMPROBAR(s_historial.eventos() == n);
  // Y girar de más y volver al principio: sin cambio real, tampoco.
  g.atender(LARGA);   // SEGUIR
  entrar_en_contadores_pausa(g);
  g.atender(rueda(-1));   // VENENO a NO…
  g.atender(rueda(1));    // …y otra vez a SÍ
  COMPROBAR(!salir_de_contadores_pausa(g).activables_cambiados);
}

// Apagar VENENO con 10 en J2: su cambio a 0 se apunta sin atacante, J2 vuelve a estar en pie
// (Vuelve) y no hay fin; la rejilla se rehace y el contador desaparecido pasa al principal.
// Apagar COMANDANTE no devuelve las vidas que quitó. Encenderlo otra vez empieza en el inicio.
static void prueba_activables_pausa_apagar_contador() {
  const DefinicionJuego &d = juego_magic();
  GestorPantallas g(d, magic_commander(), fuente_fija);
  con_historial(g);
  empezar(g);
  g.atender(toque_en(80, -80));   // J2
  COMPROBAR(g.navegacion().jugador() == 1);
  radial_a(g, MAGIC_VENENO);
  COMPROBAR(g.navegacion().contador().indice == MAGIC_VENENO);
  g.atender(rueda(10));
  COMPROBAR(g.partida().jugador(1).ha_perdido() && !g.fin_pendiente());
  // Y J1 recibe 5 de comandante: sus vidas bajan con él.
  g.atender(toque_en(-80, -80));   // J1
  const int vidas_j1 = g.partida().jugador(0).valor(MAGIC_VIDAS);
  radial_a(g, MAGIC_COMANDANTE);
  g.atender(rueda(5));
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_COMANDANTE, 1) == 5 ||
            g.partida().jugador(0).valor(MAGIC_COMANDANTE, 2) == 5 ||
            g.partida().jugador(0).valor(MAGIC_COMANDANTE, 3) == 5);
  const int vidas_con_cmdr = g.partida().jugador(0).valor(MAGIC_VIDAS);
  COMPROBAR(vidas_con_cmdr == vidas_j1 - 5);
  radial_a(g, MAGIC_VIDAS);
  g.atender(toque_en(80, -80));   // J2, otra vez en su VENENO
  radial_a(g, MAGIC_VENENO);

  const int antes_eventos = s_historial.eventos();
  const int vuelven = s_cuantos(TipoEvento::Vuelve);
  entrar_en_contadores_pausa(g);
  COMPROBAR(igual(g.pagina().rotulo, "VENENO") && activable_es(g, "S\xC3\x8D"));
  g.atender(rueda(-1));
  a_activable(g, 2);   // COMANDANTE
  COMPROBAR(igual(g.pagina().rotulo, "COMANDANTE"));
  g.atender(rueda(-1));
  const Reaccion r = salir_de_contadores_pausa(g);
  COMPROBAR(r.activables_cambiados && !r.fin_pendiente && !g.fin_pendiente());
  COMPROBAR(!g.partida().contador_activo(MAGIC_VENENO) && !g.partida().contador_activo(MAGIC_COMANDANTE));
  // A su inicio, y J2 en pie otra vez.
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VENENO) == 0 && !g.partida().jugador(1).ha_perdido());
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_COMANDANTE, 1) == 0 &&
            g.partida().jugador(0).valor(MAGIC_COMANDANTE, 2) == 0 &&
            g.partida().jugador(0).valor(MAGIC_COMANDANTE, 3) == 0);
  COMPROBAR(g.partida().jugador(0).valor(MAGIC_VIDAS) == vidas_con_cmdr);   // sin devolver las vidas
  COMPROBAR(partida_resultado(g.partida()).estado == EstadoPartida::EnCurso);
  // Apuntado: Cambio a 0 sin atacante (el de VENENO y el de COMANDANTE con su rival) y Vuelve.
  bool veneno = false, comandante = false;
  for (int i = antes_eventos; i < s_historial.eventos(); i++) {
    const Evento &e = s_historial.evento(i);
    if (e.tipo == TipoEvento::Cambio && e.contador == MAGIC_VENENO) {
      veneno = e.jugador == 1 && e.delta == -10 && e.valor == 0 && e.rival == -1 && !e.por_turno;
    }
    if (e.tipo == TipoEvento::Cambio && e.contador == MAGIC_COMANDANTE) {
      comandante = e.jugador == 0 && e.delta == -5 && e.valor == 0 && e.rival >= 1 && !e.por_turno;
    }
  }
  COMPROBAR(veneno && comandante);
  COMPROBAR(s_cuantos(TipoEvento::Vuelve) == vuelven + 1);
  COMPROBAR(s_cuantos(TipoEvento::Fuera) == 1);   // J2 había caído al llegar a 10
  // La rejilla: el mismo jugador, en el principal (su VENENO ya no está).
  COMPROBAR(g.navegacion().jugador() == 1 && g.navegacion().contador().indice == MAGIC_VIDAS);
  // Encenderlo otra vez: empieza en su inicio, sin cambios que apuntar.
  const int n = s_historial.eventos();
  g.atender(LARGA);   // SEGUIR
  entrar_en_contadores_pausa(g);
  g.atender(rueda(1));
  COMPROBAR(salir_de_contadores_pausa(g).activables_cambiados);
  COMPROBAR(g.partida().contador_activo(MAGIC_VENENO) && g.partida().valor(1, {MAGIC_VENENO, -1}) == 0);
  COMPROBAR(s_historial.eventos() == n);
}

// Apagar la RUTA en Catán con dueño le resta 2 (como pasarla a NADIE) y apunta su marker; un sí/no
// y un estado de Magic se quitan con su marker; lo apagado queda vacío (marcadores_validos) y
// config() solo cambia en esa fila.
static void prueba_activables_pausa_apagar_marcador() {
  static JuegoCargado s_catan;
  juego_de_fichero("pruebas/juegos/es/catan.json", s_catan);
  const DefinicionJuego &d = s_catan.def;
  const int puntos = juego_contador(d, "points"), ruta = 1;
  GestorPantallas g(d, serie_sin_turnos(d), fuente_fija);
  con_historial(g);
  empezar(g);
  const Contador pc{puntos, -1};
  abrir_marcador(g, ruta);
  elegir_en_selector(g, 3);
  COMPROBAR(g.partida().valor(3, pc) == 4 && marcadores_dueno(d, g.marcadores(), ruta) == 3);
  const ConfigPartida antes = g.config();
  entrar_en_contadores_pausa(g);
  COMPROBAR(g.pagina().opciones == 2 && igual(g.pagina().rotulo, "EJERCITO"));
  a_activable(g, 1);
  COMPROBAR(igual(g.pagina().rotulo, "RUTA LARGA"));
  g.atender(rueda(-1));
  const int n = s_historial.eventos();
  const Reaccion r = salir_de_contadores_pausa(g);
  COMPROBAR(r.activables_cambiados && r.guardar_config && r.guardar_partida_ya);
  COMPROBAR(g.partida().valor(3, pc) == 2);
  COMPROBAR(g.marcadores().v[ruta] == MARCADOR_NADIE && !config_marcador_activo(d, g.partida().config(), ruta));
  COMPROBAR(marcadores_validos(d, g.partida().config(), g.marcadores()));
  COMPROBAR(s_historial.eventos() == n + 2);
  const Evento &m = s_historial.evento(n), &c = s_historial.evento(n + 1);
  COMPROBAR(m.tipo == TipoEvento::Marcador && m.contador == ruta && m.jugador == -1 && m.rival == 3);
  COMPROBAR(c.tipo == TipoEvento::Cambio && c.jugador == 3 && c.delta == -2 && c.valor == 2 && c.rival == -1);
  COMPROBAR(m.t_s == c.t_s);
  ConfigPartida esperada = antes;
  esperada.marcadores = static_cast<uint8_t>(esperada.marcadores & ~(1u << ruta));
  COMPROBAR(g.config() == esperada);
  // Lo que dicen los eventos es lo que tiene la partida.
  COMPROBAR(historial_estado_marcadores(s_historial, d) == g.marcadores());

  // Magic: un sí/no con dos jugadores y un estado con valor, apagados a la vez.
  constexpr int DIA_NOCHE = 2, BENDICION = 3;
  GestorPantallas t(juego_magic(), con_marcadores(magic_commander()), fuente_fija);
  con_historial(t);
  empezar(t);
  abrir_marcador(t, BENDICION);
  elegir_en_selector(t, 0);
  abrir_marcador(t, BENDICION);
  elegir_en_selector(t, 2);
  poner_estado(t, DIA_NOCHE, 1);
  const int m0 = s_cuantos(TipoEvento::Marcador);
  entrar_en_contadores_pausa(t);
  a_activable(t, 5);
  t.atender(rueda(-1));
  t.atender(deslizar(Direccion::Abajo));   // BENDICION
  t.atender(rueda(-1));
  COMPROBAR(salir_de_contadores_pausa(t).activables_cambiados);
  COMPROBAR(s_cuantos(TipoEvento::Marcador) == m0 + 3);   // J1 y J3 (sí/no) y el estado
  COMPROBAR(marcadores_valor(juego_magic(), t.marcadores(), DIA_NOCHE) == MARCADOR_SIN_VALOR);
  COMPROBAR(!marcadores_tiene(juego_magic(), t.marcadores(), BENDICION, 0) &&
            !marcadores_tiene(juego_magic(), t.marcadores(), BENDICION, 2));
  COMPROBAR(marcadores_validos(juego_magic(), t.partida().config(), t.marcadores()));
  COMPROBAR(historial_estado_marcadores(s_historial, juego_magic()) == t.marcadores());
  COMPROBAR(t.config().marcadores == 0x03);   // MONARCA e INICIATIVA siguen donde estaban (de serie: no)
}

// Tras cambiar los activables, TURNO ATRÁS desaparece hasta el próximo PASAR.
static void prueba_activables_pausa_turno_atras() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  con_historial(g);
  empezar_con_turno(g, 0);
  g.atender(toque_en(0, 0));
  g.atender(toque_en(0, 0));   // PASAR: a J2, T2
  COMPROBAR(g.turnos().juega() == 1 && g.turnos().puede_deshacer());
  g.atender(LARGA);
  COMPROBAR(g.pagina().opciones == 7);
  g.atender(LARGA);   // SEGUIR
  entrar_en_contadores_pausa(g);
  a_activable(g, 3);   // MONARCA
  g.atender(rueda(1));
  COMPROBAR(salir_de_contadores_pausa(g).activables_cambiados);
  COMPROBAR(!g.turnos().puede_deshacer() && g.pagina().opciones == 6);
  COMPROBAR(g.turnos().juega() == 1 && g.turnos().numero() == 2);   // el turno sigue
  g.atender(LARGA);   // SEGUIR
  g.atender(toque_en(0, 0));
  g.atender(toque_en(0, 0));   // PASAR: a J3, T3
  COMPROBAR(g.turnos().juega() == 2 && g.turnos().puede_deshacer());
  g.atender(LARGA);
  COMPROBAR(g.pagina().opciones == 7);
  // Mantener sin cambios no la quita.
  g.atender(LARGA);   // SEGUIR
  entrar_en_contadores_pausa(g);
  COMPROBAR(!salir_de_contadores_pausa(g).activables_cambiados && g.turnos().puede_deshacer());
  // El reloj corre mientras se está en CONTADORES, como en la pausa.
  g.atender(LARGA);   // SEGUIR
  entrar_en_contadores_pausa(g);
  COMPROBAR(g.turnos().corriendo());
}

// Un juego sin activables (Flesh and Blood) no lleva CONTADORES en la pausa.
static void prueba_activables_pausa_sin_activables() {
  static JuegoCargado s_fab;
  juego_de_fichero("pruebas/juegos/es/fab.json", s_fab);
  const DefinicionJuego &d = s_fab.def;
  COMPROBAR(config_activables(d) == 0);
  GestorPantallas g(d, serie_sin_turnos(d), fuente_fija);
  empezar(g);
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Pausa && g.pagina().opciones == 5);
  for (int i = 0; i < 5; i++) {
    COMPROBAR(!igual(g.pagina().rotulo, "CONTADORES"));
    g.atender(rueda(1));
  }
}

// Paso 74.1: la batería, en cada pantalla. Solo la crítica en DADO, MONEDA y QUIÉN EMPIEZA;
// nada en la partida y sus capas; completa en el resto.
// La pregunta de Bluetooth (paso 77, Pantalla::Conectar): desde cualquier pantalla (Doble al llegar),
// sin tocar nada de la de antes; tocar acepta y mantener rechaza (Clic, y vuelve a la de antes); la
// rueda y deslizar no hacen nada; desde CAMBIANDO no hace nada; el fin y los relojes de los turnos
// no se alteran; pantalla_de_fondo() dice lo de debajo, también con GUARDADO encima.
static void prueba_conectar() {
  COMPROBAR(igual(pantalla_nombre(Pantalla::Conectar), "CONECTAR"));
  // Desde el menú.
  GestorPantallas g(juego_magic(), magic_commander());
  Reaccion r = g.mostrar_conectar();
  COMPROBAR(r.vibracion == DOBLE && r.pantalla_cambiada && g.pantalla() == Pantalla::Conectar);
  COMPROBAR(g.pantalla_de_fondo() == Pantalla::MenuPrincipal);
  COMPROBAR(nada(g.mostrar_conectar()) && g.pantalla() == Pantalla::Conectar);   // ya preguntando
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "BLUETOOTH") && igual(p.texto, "CONECTAR") &&
            igual(p.texto2, "UN ORDENADOR") && p.detalle == DetallePagina::Conectar && p.plazo &&
            p.icono == IconoMenu::Bluetooth && p.seccion == SeccionMenu::Dispositivo);
  COMPROBAR(p.flecha_menos == FlechaGiro::Ninguna && !p.pista);
  // La rueda y deslizar no hacen nada.
  COMPROBAR(nada(g.atender(rueda(2))) && nada(g.atender(deslizar(Direccion::Abajo))));
  COMPROBAR(g.pantalla() == Pantalla::Conectar);
  // Tocar acepta y vuelve; mantener rechaza y vuelve.
  r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.pantalla_cambiada && r.ble_respuesta == RespuestaBle::Aceptar);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  g.mostrar_conectar();
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && r.ble_respuesta == RespuestaBle::Rechazar);
  COMPROBAR(g.pantalla() == Pantalla::MenuPrincipal);
  // Sin respuesta (el plazo): cerrar_conectar() vuelve sin ble_respuesta; fuera de Conectar, nada.
  COMPROBAR(nada(g.cerrar_conectar()));
  g.mostrar_conectar();
  r = g.cerrar_conectar();
  COMPROBAR(r.pantalla_cambiada && r.ble_respuesta == RespuestaBle::Ninguna &&
            g.pantalla() == Pantalla::MenuPrincipal);

  // Desde la partida: nada de ella cambia, y los relojes de los turnos siguen como estaban.
  GestorPantallas h(juego_magic(), magic_commander());
  empezar_a_medias(h);
  const int jugador = h.navegacion().jugador();
  h.mostrar_conectar();
  COMPROBAR(h.pantalla_de_fondo() == Pantalla::Partida && nada(h.atender(rueda(-3))));
  COMPROBAR(h.atender(TOQUE).ble_respuesta == RespuestaBle::Aceptar);
  COMPROBAR(h.pantalla() == Pantalla::Partida && sigue_a_medias(h) &&
            h.navegacion().jugador() == jugador);
  COMPROBAR(h.atender(rueda(-1)).partida_cambiada);   // y se sigue jugando
  // La pausa y el radial.
  h.atender(LARGA);   // la pausa
  COMPROBAR(h.pantalla() == Pantalla::Pausa);
  h.mostrar_conectar();
  COMPROBAR(h.pantalla_de_fondo() == Pantalla::Pausa);
  h.atender(LARGA);
  COMPROBAR(h.pantalla() == Pantalla::Pausa);
  GestorPantallas k(juego_magic(), con_marcadores(magic_commander()), fuente_fija);
  empezar(k);
  k.atender(toque_en(0, 0));
  COMPROBAR(k.pantalla() == Pantalla::Radial);
  k.mostrar_conectar();
  COMPROBAR(k.pantalla_de_fondo() == Pantalla::Radial);
  k.atender(TOQUE);
  COMPROBAR(k.pantalla() == Pantalla::Radial);

  // Desde DISPOSITIVO: lo editado se conserva.
  GestorPantallas d(juego_magic(), magic_commander());
  ir_a_ajustes(d);
  d.atender(rueda(-1));   // BRILLO 3, sin guardar
  d.mostrar_conectar();
  d.atender(LARGA);
  COMPROBAR(d.pantalla() == Pantalla::Dispositivo && d.ajustes_en_edicion().brillo == 3);

  // La tirada y el sorteo que giraban se dan por vistos.
  GestorPantallas e = en_sorteo(magic_commander());
  s_fijo = 102;
  COMPROBAR(e.atender(toque_en(0, 0)).sorteo);
  e.mostrar_conectar();
  e.cerrar_conectar();
  COMPROBAR(e.pantalla() == Pantalla::Sorteo && e.sorteo().estado() == EstadoSorteo::Propuesto);
  s_fijo = 100;

  // CAMBIANDO no se interrumpe.
  GestorPantallas c(juego_magic(), magic_commander());
  const CatalogoJuegos cat = catalogo_de_prueba();
  c.cargar_catalogo(cat);
  entrar_en_formato(c);
  c.atender(rueda(1));   // ZOMBIS
  c.atender(TOQUE);      // la pregunta, en CAMBIAR
  c.atender(TOQUE);      // CAMBIAR
  c.mostrar_cambiando(&cat.entradas[3]);
  COMPROBAR(c.pantalla() == Pantalla::Cambiando);
  COMPROBAR(nada(c.mostrar_conectar()) && c.pantalla() == Pantalla::Cambiando);
}

// La pregunta con la espera del fin en marcha: el fin se aplaza y, al volver, se pide otra vez; con
// el fin bloqueado, el bloqueo se quita también viendo la pregunta.
static void prueba_conectar_fin() {
  GestorPantallas g = duelo();
  g.atender(rueda(-20));   // J1 a 0: espera del fin
  COMPROBAR(g.fin_pendiente());
  g.mostrar_conectar();
  COMPROBAR(nada(g.confirmar_fin()));
  COMPROBAR(g.fin_pendiente() && g.pantalla() == Pantalla::Conectar);
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.pantalla_cambiada && r.fin_pendiente && g.pantalla() == Pantalla::Partida);
  r = g.confirmar_fin();
  COMPROBAR(r.vibracion == LARGA_VIB && g.pantalla() == Pantalla::FinPartida && g.fin_bloqueado());
  g.mostrar_conectar();
  g.desbloquear_fin();
  COMPROBAR(!g.fin_bloqueado());
  g.cerrar_conectar();
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC);   // ya no está bloqueado
}

// GUARDADO y la pregunta, una encima de otra: con GUARDADO debajo, la pregunta sustituye a GUARDADO
// y vuelve a la pantalla de antes de GUARDADO; con la pregunta debajo, GUARDADO devuelve a la
// pregunta, y si esta caduca debajo, GUARDADO vuelve a la de antes de preguntar.
static void prueba_conectar_con_recibido() {
  GestorPantallas g(juego_magic(), magic_commander());
  empezar_a_medias(g);
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  g.mostrar_conectar();
  COMPROBAR(g.pantalla() == Pantalla::Conectar && g.pantalla_de_fondo() == Pantalla::Partida);
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Partida && sigue_a_medias(g));

  g.mostrar_conectar();
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(g.pantalla() == Pantalla::Recibido && g.pantalla_de_fondo() == Pantalla::Partida);
  g.cerrar_recibido();
  COMPROBAR(g.pantalla() == Pantalla::Conectar);
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Partida);

  g.mostrar_conectar();
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(nada(g.cerrar_conectar()) && g.pantalla() == Pantalla::Recibido);   // caduca debajo
  g.cerrar_recibido();
  COMPROBAR(g.pantalla() == Pantalla::Partida);
}

// BLUETOOTH (paso 77, la antepenúltima fila de DISPOSITIVO): la rueda lo cambia en edición con
// bluetooth_cambiado (no luz_cambiada), con tope; la página lleva el icono, el nombre y CONECTADA; y
// mantener guarda.
static void prueba_bluetooth_ajuste() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  bajar_hasta(g, AjustePantalla::Bluetooth);
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "BLUETOOTH") && igual(p.texto, "NO") && p.icono == IconoMenu::Bluetooth);
  COMPROBAR(p.detalle == DetallePagina::Valor && igual(p.pie, "") && igual(p.aviso, ""));
  COMPROBAR(p.opciones == AJUSTES_FILAS && p.seleccion == AJUSTES_FILAS - 3);
  COMPROBAR(p.flecha_menos == FlechaGiro::Apagada && p.flecha_mas == FlechaGiro::Encendida);
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);   // tope: ya está en NO
  Reaccion r = g.atender(rueda(1));
  COMPROBAR(r.vibracion == CLIC && r.bluetooth_cambiado && !r.luz_cambiada && !r.guardar_ajustes);
  COMPROBAR(g.ajustes_en_edicion().bluetooth && !g.ajustes().bluetooth);
  COMPROBAR(igual(g.pagina().texto, "SÍ"));
  // El nombre y CONECTADA, solo con SÍ, y repinta solo si se ve esta página.
  COMPROBAR(g.poner_ble("ORBE-1A2B", false));
  p = g.pagina();
  COMPROBAR(igual(p.pie, "ORBE-1A2B") && igual(p.aviso, "") && p.icono == IconoMenu::Bluetooth);
  COMPROBAR(!g.poner_ble("ORBE-1A2B", false));   // sin cambios
  COMPROBAR(g.poner_ble("ORBE-1A2B", true));
  p = g.pagina();
  COMPROBAR(igual(p.aviso, "CONECTADA") && p.icono == IconoMenu::BluetoothConectada);
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);
  r = g.atender(rueda(-1));
  COMPROBAR(r.bluetooth_cambiado);
  p = g.pagina();
  COMPROBAR(igual(p.pie, "") && igual(p.aviso, "") && p.icono == IconoMenu::Bluetooth &&
            igual(p.texto, "NO"));
  // Los otros ajustes no mueven bluetooth_cambiado.
  g.atender(deslizar(Direccion::Arriba));   // IDIOMA
  COMPROBAR(!g.atender(rueda(1)).bluetooth_cambiado);
  COMPROBAR(!g.poner_ble("ORBE-1A2B", false));   // no se ve BLUETOOTH: no hay que repintar
  COMPROBAR(g.poner_ble("ORBE-FFFF", false) == false);
  // Mantener guarda (bluetooth cambiado de verdad).
  g.atender(deslizar(Direccion::Abajo));
  g.atender(rueda(1));
  r = g.atender(LARGA);
  COMPROBAR(r.guardar_ajustes && g.ajustes().bluetooth);
  // La pregunta lleva el nombre del idioma de la pantalla.
  g.mostrar_conectar();
  COMPROBAR(igual(g.pagina().texto2, "UN ORDENADOR") || igual(g.pagina().texto2, "A COMPUTER"));
}

static void prueba_bateria_en_pantalla() {
  COMPROBAR(bateria_en_pantalla(Pantalla::Dado) == BateriaPantalla::SoloCritica);
  COMPROBAR(bateria_en_pantalla(Pantalla::Moneda) == BateriaPantalla::SoloCritica);
  COMPROBAR(bateria_en_pantalla(Pantalla::Sorteo) == BateriaPantalla::SoloCritica);
  COMPROBAR(bateria_en_pantalla(Pantalla::Partida) == BateriaPantalla::Oculta);
  COMPROBAR(bateria_en_pantalla(Pantalla::Radial) == BateriaPantalla::Oculta);
  COMPROBAR(bateria_en_pantalla(Pantalla::Selector) == BateriaPantalla::Oculta);
  for (Pantalla p : {Pantalla::MenuPrincipal, Pantalla::Herramientas, Pantalla::Formato,
                     Pantalla::Dispositivo, Pantalla::Pausa, Pantalla::FinPartida,
                     Pantalla::Historial, Pantalla::Jugador, Pantalla::Escribir, Pantalla::Conectar}) {
    COMPROBAR(bateria_en_pantalla(p) == BateriaPantalla::Completa);
  }
}

// --- Scrolls (fases 4 y 5): HERRAMIENTAS › SCROLLS, la lista, las copias, IMPRIMIENDO y
// DISPOSITIVO › IMPRESORA ---

// Una lista de n scrolls: "UNO", "DOS"… de 200 filas (25 MM), con ids s1, s2…
static ListaScrolls lista_scrolls(int n) {
  static const char *nombres[] = {"UNO", "DOS", "TRES", "CUATRO"};
  ListaScrolls l;
  for (int i = 0; i < n && i < 4; i++) {
    FichaScroll &f = l.s[i];
    snprintf(f.id, sizeof f.id, "s%d", i + 1);
    f.vale = true;
    snprintf(f.cab.nombre, sizeof f.cab.nombre, "%s", nombres[i]);
    f.cab.alto = 200;
    f.cab.orden = (uint8_t)i;
  }
  l.n = n;
  return l;
}

// En HERRAMIENTAS › SCROLLS.
static void a_scrolls(GestorPantallas &g) {
  g.atender(rueda(1));
  g.atender(TOQUE);        // HERRAMIENTAS
  g.atender(rueda(3));     // SCROLLS
  COMPROBAR(igual(g.pagina().rotulo, "SCROLLS"));
}

static void prueba_scrolls_entrar() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  a_scrolls(g);
  // Sin lista: SIN SCROLLS, y tocar no entra (Doble).
  COMPROBAR(igual(g.pagina().texto, "SIN SCROLLS"));
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == DOBLE && !r.pantalla_cambiada && g.pantalla() == Pantalla::Herramientas);
  // Con tres: la página lo dice (sin medir, "3 SCROLLS") y poner_scrolls() pide repintarla.
  static ListaScrolls l = lista_scrolls(3);
  r = g.poner_scrolls(&l);
  COMPROBAR(r.pagina_cambiada && !r.pantalla_cambiada && g.scrolls() == 3);
  COMPROBAR(igual(g.pagina().texto, "3 SCROLLS"));
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Scrolls && !g.scroll_abierto());
  COMPROBAR(igual(pantalla_nombre(Pantalla::Scrolls), "SCROLLS"));
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "UNO") && igual(p.texto, "25 MM"));
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && p.icono == IconoMenu::Scroll);
  COMPROBAR(p.opciones == 3 && p.seleccion == 0);   // paso 84.2: un punto por scroll
  // Girar y deslizar cambian de scroll, con tope.
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE);
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && igual(g.pagina().rotulo, "DOS"));
  COMPROBAR(g.pagina().seleccion == 1);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC);
  COMPROBAR(igual(g.pagina().rotulo, "TRES") && g.scroll_elegido() == 2);
  COMPROBAR(g.pagina().opciones == 3 && g.pagina().seleccion == 2);
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE);
  // Mantener: a HERRAMIENTAS, en SCROLLS. Volver a entrar empieza en el primero.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Herramientas);
  COMPROBAR(igual(g.pagina().rotulo, "SCROLLS"));
  g.atender(TOQUE);
  COMPROBAR(g.scroll_elegido() == 0);
  // Los relojes no corren y la batería se ve entera.
  COMPROBAR(bateria_en_pantalla(Pantalla::Scrolls) == BateriaPantalla::Completa);
  COMPROBAR(bateria_en_pantalla(Pantalla::Imprimiendo) == BateriaPantalla::Completa);
}

static void prueba_scrolls_copias() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  static ListaScrolls l = lista_scrolls(2);
  g.poner_scrolls(&l);
  a_scrolls(g);
  g.atender(TOQUE);
  g.atender(rueda(1));   // DOS
  // Tocar abre sus copias, en 1, con flechas y la pista.
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.vibracion == CLIC && r.pagina_cambiada && !r.pantalla_cambiada);
  COMPROBAR(g.pantalla() == Pantalla::Scrolls && g.scroll_abierto() && g.copias() == 1);
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "DOS") && p.detalle == DetallePagina::Valor && igual(p.texto, "1"));
  COMPROBAR(igual(p.pie, "COPIAS") && igual(p.aviso, "TOCA: IMPRIMIR") && p.pista);
  COMPROBAR(p.flecha_menos == FlechaGiro::Apagada && p.flecha_mas == FlechaGiro::Encendida);
  // La rueda, de 1 a 9 con tope; deslizar no hace nada.
  COMPROBAR(g.atender(rueda(-1)).vibracion == DOBLE && g.copias() == 1);
  COMPROBAR(g.atender(rueda(2)).vibracion == CLIC && g.copias() == 3);
  COMPROBAR(g.atender(rueda(20)).vibracion == DOBLE && g.copias() == 9);   // llega al tope
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE && g.copias() == 9);
  COMPROBAR(nada(g.atender(deslizar(Direccion::Abajo))) && g.copias() == 9);
  g.atender(rueda(-6));   // 3
  // Mantener vuelve a la lista, en el mismo; y entrar otra vez vuelve a 1 copia.
  r = g.atender(LARGA);
  COMPROBAR(r.vibracion == CLIC && r.pagina_cambiada && !g.scroll_abierto());
  COMPROBAR(g.pantalla() == Pantalla::Scrolls && igual(g.pagina().rotulo, "DOS"));
  g.atender(TOQUE);
  COMPROBAR(g.copias() == 1);
  g.atender(rueda(2));   // 3
  // Tocar imprime: el índice y las copias, a IMPRIMIENDO.
  r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && r.imprimir == 1 && r.copias == 3);
  COMPROBAR(g.pantalla() == Pantalla::Imprimiendo && igual(g.scroll_impreso().id, "s2"));
  COMPROBAR(igual(pantalla_nombre(Pantalla::Imprimiendo), "IMPRIMIENDO"));
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "DOS") && igual(p.texto, "CONECTANDO") && igual(p.texto2, "1 DE 3"));
  COMPROBAR(p.giro && p.progreso == -1 && igual(p.pie, "MANTÉN: PARAR"));
}

// 0.83.0: un scroll con campos. El segundo de dos lleva un número que se elige (0 a 1000 de 100 en
// 100, empieza en 300), una lista al azar (sin página) y, en otra prueba, una lista que se elige.
static CamposScroll campos_ejemplo(bool lista_elegida) {
  CamposScroll cs;
  cs.n = 2;
  CampoScroll &a = cs.c[0];
  a.id = 1;
  snprintf(a.nombre, sizeof a.nombre, "%s", "Daño");
  a.minimo = 0;
  a.maximo = 1000;
  a.paso = 100;
  a.inicio = 300;
  CampoScroll &b = cs.c[1];
  b.id = 2;
  b.tipo = TipoCampo::Lista;
  b.azar = !lista_elegida;
  b.n_opciones = 3;
  snprintf(b.opciones[0], SCROLL_OPCION_TAM, "%s", "oro");
  snprintf(b.opciones[1], SCROLL_OPCION_TAM, "%s", "plata");
  snprintf(b.opciones[2], SCROLL_OPCION_TAM, "%s", "Ñu");
  b.maximo = 2;
  b.inicio = 1;
  return cs;
}

static void prueba_scrolls_campos() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  static ListaScrolls l = lista_scrolls(2);
  l.s[1].cab.crc = 0xAAAA;
  static CamposScroll campos[SCROLLS_MAX];
  campos[1] = campos_ejemplo(false);
  g.poner_scrolls(&l, campos);
  a_scrolls(g);
  g.atender(TOQUE);
  // El primero no tiene campos: solo COPIAS, sin puntos; deslizar no hace nada.
  g.atender(TOQUE);
  COMPROBAR(g.paginas_scroll() == 1 && g.pagina().opciones == 1);
  COMPROBAR(nada(g.atender(deslizar(Direccion::Abajo))));
  g.atender(LARGA);
  g.atender(rueda(1));   // DOS
  g.atender(TOQUE);
  // COPIAS y el número (la lista al azar no tiene página), con dos puntos.
  COMPROBAR(g.scroll_abierto() && g.paginas_scroll() == 2 && g.pagina_scroll() == 0);
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.pie, "COPIAS") && p.opciones == 2 && p.seleccion == 0);
  COMPROBAR(g.valor_elegido(0) == 300);
  // Deslizar: a la página del campo, con tope en las puntas.
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == CLIC && g.pagina_scroll() == 1);
  COMPROBAR(g.atender(deslizar(Direccion::Abajo)).vibracion == DOBLE);
  p = g.pagina();
  COMPROBAR(igual(p.rotulo, "DOS") && igual(p.texto, "300") && igual(p.pie, "DAÑO"));
  COMPROBAR(p.seleccion == 1 && igual(p.aviso, "TOCA: IMPRIMIR") && p.pista);
  // La rueda: de paso en paso; un giro rápido, varios; con tope.
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && g.valor_elegido(0) == 400);
  COMPROBAR(g.atender(rueda(3)).vibracion == CLIC && g.valor_elegido(0) == 700);
  COMPROBAR(g.atender(rueda(9)).vibracion == CLIC && g.valor_elegido(0) == 1000);
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE && g.valor_elegido(0) == 1000);
  g.atender(rueda(-3));   // 700
  COMPROBAR(igual(g.pagina().texto, "700") && g.copias() == 1);
  // Tocar imprime desde aquí, con lo elegido.
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(cambio_con_clic(r) && r.imprimir == 1 && r.copias == 1 && r.valores[0] == 700);
  // Mantener (para) vuelve al scroll, en la misma página y con el mismo valor.
  g.atender(LARGA);
  COMPROBAR(g.scroll_abierto() && g.pagina_scroll() == 1 && g.valor_elegido(0) == 700);
  // Salir a la lista y volver: sigue en 700 (y en COPIAS).
  g.atender(LARGA);
  g.atender(TOQUE);
  COMPROBAR(g.pagina_scroll() == 0 && g.valor_elegido(0) == 700);
  // Salir de SCROLLS del todo y volver: también.
  g.atender(LARGA);
  g.atender(LARGA);
  g.atender(TOQUE);
  g.atender(rueda(1));
  g.atender(TOQUE);
  COMPROBAR(g.valor_elegido(0) == 700);
  // Llega otra vez cambiado (otro CRC) con el scroll abierto: vuelve a «empieza en».
  l.s[1].cab.crc = 0xBBBB;
  g.poner_scrolls(&l, campos);
  COMPROBAR(g.scroll_abierto() && g.valor_elegido(0) == 300);
  // Con la lista elegida: tres páginas; la lista va de opción en opción, sin dar la vuelta.
  campos[1] = campos_ejemplo(true);
  g.poner_scrolls(&l, campos);
  COMPROBAR(g.paginas_scroll() == 3 && g.valor_elegido(1) == 1);
  g.atender(deslizar(Direccion::Abajo));
  g.atender(deslizar(Direccion::Abajo));
  COMPROBAR(igual(g.pagina().texto, "PLATA") && igual(g.pagina().pie, "CAMPO 2"));
  COMPROBAR(g.atender(rueda(1)).vibracion == CLIC && igual(g.pagina().texto, "ÑU"));
  COMPROBAR(g.atender(rueda(1)).vibracion == DOBLE && g.valor_elegido(1) == 2);
  r = g.atender(TOQUE);
  COMPROBAR(r.imprimir == 1 && r.valores[0] == 300 && r.valores[1] == 2);
  // IMPRIMIENDO con lo sorteado.
  EstadoImpresion e;
  e.fase = FaseTrabajo::Enviando;
  e.copias = 3;
  e.copia = 2;
  snprintf(e.valor, sizeof e.valor, "%s", "700");
  COMPROBAR(g.poner_impresion(e).pagina_cambiada);
  COMPROBAR(igual(g.pagina().texto2, "2 DE 3 · 700"));
  snprintf(e.valor, sizeof e.valor, "%s", "800");
  COMPROBAR(g.poner_impresion(e).pagina_cambiada);
}

// En IMPRIMIENDO con el segundo de dos, 3 copias.
static GestorPantallas imprimiendo() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  static ListaScrolls l = lista_scrolls(2);
  g.poner_scrolls(&l);
  a_scrolls(g);
  g.atender(TOQUE);
  g.atender(rueda(1));
  g.atender(TOQUE);
  g.atender(rueda(2));
  g.atender(TOQUE);
  COMPROBAR(g.pantalla() == Pantalla::Imprimiendo);
  return g;
}

static void prueba_imprimiendo() {
  GestorPantallas g = imprimiendo();
  // Tocar, girar y deslizar no hacen nada.
  COMPROBAR(nada(g.atender(TOQUE)) && nada(g.atender(rueda(1))) &&
            nada(g.atender(deslizar(Direccion::Abajo))));
  // El progreso: enviando, el anillo se llena; solo pide repintar si cambia lo que se ve.
  EstadoImpresion e;
  e.fase = FaseTrabajo::Enviando;
  e.copias = 3;
  e.copia = 2;
  e.progreso = 0.5f;
  Reaccion r = g.poner_impresion(e);
  COMPROBAR(r.pagina_cambiada && !r.pantalla_cambiada && r.vibracion == NINGUNA);
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.texto, "IMPRIMIENDO") && igual(p.texto2, "2 DE 3") && !p.giro);
  COMPROBAR(p.progreso == pagina_progreso_grados(0.5f));
  e.progreso = 0.5001f;
  COMPROBAR(!g.poner_impresion(e).pagina_cambiada);   // el mismo grado
  // Hecho: a las copias del mismo, con Clic.
  e.fin = FinTrabajo::Hecho;
  e.fase = FaseTrabajo::Cerrando;
  r = g.poner_impresion(e);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Scrolls && g.scroll_abierto());
  COMPROBAR(igual(g.pagina().rotulo, "DOS") && g.copias() == 3);
  // Fuera de IMPRIMIENDO, poner_impresion() no hace nada.
  COMPROBAR(nada(g.poner_impresion(EstadoImpresion{})));

  // Mantener en marcha: para y vuelve a las copias.
  GestorPantallas h = imprimiendo();
  r = h.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && r.parar_impresion && r.imprimir == -1);
  COMPROBAR(h.pantalla() == Pantalla::Scrolls && h.scroll_abierto());
}

static void prueba_imprimiendo_fallo() {
  GestorPantallas g = imprimiendo();
  COMPROBAR(!g.poner_impresora("X6h-197A", false, FalloTrabajo::Ninguno));   // no se ve el nombre
  EstadoImpresion e;
  e.fase = FaseTrabajo::Cerrando;
  e.fin = FinTrabajo::Fallo;
  e.fallo = FalloTrabajo::SinPapel;
  e.copias = 3;
  Reaccion r = g.poner_impresion(e);
  COMPROBAR(r.vibracion == DOBLE && r.pagina_cambiada && !r.pantalla_cambiada);
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "SIN PAPEL") && p.icono == IconoMenu::Alerta);
  COMPROBAR(igual(p.texto, "X6H-197A") && igual(p.aviso, "TOCA: REPETIR"));
  // El mismo fallo otra vez: nada.
  r = g.poner_impresion(e);
  COMPROBAR(r.vibracion == NINGUNA && !r.pagina_cambiada);
  // Con el fallo a la vista, el nombre de la impresora sí se ve.
  COMPROBAR(g.poner_impresora("MXW01", false, FalloTrabajo::Ninguno));
  // Tocar repite: el mismo scroll y las mismas copias, sin cambiar de pantalla.
  r = g.atender(TOQUE);
  COMPROBAR(r.imprimir == 1 && r.copias == 3 && r.pagina_cambiada && !r.pantalla_cambiada);
  COMPROBAR(r.vibracion == CLIC && g.pantalla() == Pantalla::Imprimiendo);
  COMPROBAR(igual(g.pagina().texto, "CONECTANDO"));
  // Si el trabajo aún dice el fallo de antes (pendiente), el .ino manda Preparando: nada nuevo.
  EstadoImpresion pendiente;
  pendiente.copias = 3;
  COMPROBAR(!g.poner_impresion(pendiente).pagina_cambiada);
  // Otro fallo; mantener vuelve a las copias sin parar nada (ya ha acabado).
  e.fallo = FalloTrabajo::Directo;
  e.fin = FinTrabajo::Fallo;
  COMPROBAR(g.poner_impresion(e).vibracion == DOBLE);
  COMPROBAR(igual(g.pagina().rotulo, "DIRECTO POR BLUETOOTH"));
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && !r.parar_impresion && g.pantalla() == Pantalla::Scrolls);
  COMPROBAR(g.scroll_abierto());
}

static void prueba_imprimiendo_con_recibido() {
  // GUARDADO encima de IMPRIMIENDO: al acabar bien, cerrarlo lleva a las copias.
  GestorPantallas g = imprimiendo();
  g.mostrar_recibido(entrada_juego("catan", "CATAN"));
  COMPROBAR(g.pantalla() == Pantalla::Recibido);
  EstadoImpresion e;
  e.fin = FinTrabajo::Hecho;
  e.fase = FaseTrabajo::Cerrando;
  COMPROBAR(nada(g.poner_impresion(e)) && g.pantalla() == Pantalla::Recibido);
  g.cerrar_recibido();
  COMPROBAR(g.pantalla() == Pantalla::Scrolls && g.scroll_abierto());
  // Con un fallo debajo, al cerrar se ve el fallo.
  GestorPantallas h = imprimiendo();
  h.mostrar_recibido(entrada_juego("catan", "CATAN"));
  e.fin = FinTrabajo::Fallo;
  e.fallo = FalloTrabajo::NoEncontrada;
  h.poner_impresion(e);
  h.cerrar_recibido();
  COMPROBAR(h.pantalla() == Pantalla::Imprimiendo && igual(h.pagina().rotulo, "NO LA ENCUENTRO"));
}

static void prueba_scrolls_cambian() {
  GestorPantallas g(juego_magic(), magic_commander(), fuente_fija);
  static ListaScrolls tres = lista_scrolls(3);
  static ListaScrolls uno = lista_scrolls(1);
  static ListaScrolls ninguno = lista_scrolls(0);
  g.poner_scrolls(&tres);
  a_scrolls(g);
  g.atender(TOQUE);
  g.atender(rueda(2));   // TRES
  // Quedan menos: el elegido se acota y se repinta.
  Reaccion r = g.poner_scrolls(&uno);
  COMPROBAR(r.pagina_cambiada && !r.pantalla_cambiada && g.scroll_elegido() == 0);
  COMPROBAR(igual(g.pagina().rotulo, "UNO") && igual(g.pagina().texto, "25 MM"));
  // Ninguno: a HERRAMIENTAS, en SCROLLS.
  g.atender(TOQUE);   // abierto
  r = g.poner_scrolls(&ninguno);
  COMPROBAR(r.pantalla_cambiada && g.pantalla() == Pantalla::Herramientas && !g.scroll_abierto());
  COMPROBAR(igual(g.pagina().rotulo, "SCROLLS") && igual(g.pagina().texto, "SIN SCROLLS"));
  // En otra pantalla, solo se apunta.
  r = g.poner_scrolls(nullptr);
  COMPROBAR(r.pagina_cambiada && g.scrolls() == 0);   // se ve SCROLLS
  g.atender(rueda(-1));
  COMPROBAR(!g.poner_scrolls(&uno).pagina_cambiada && g.scrolls() == 1);
}

// Paso 80: SCROLLS en el menú radial, solo con scrolls e impresora recordada; tocar abre la lista
// (siempre, aunque haya uno) y mantener en ella vuelve a la partida, igual que estaba. Con TURNOS, el
// reloj sigue (como el DADO).
static int opcion_radial(const GestorPantallas &g, TipoOpcionRadial t) {
  for (int k = 0; k < g.radial().n; k++) {
    if (g.radial().op[k].tipo == t) return k;
  }
  return -1;
}

static void prueba_scrolls_radial() {
  GestorPantallas g(juego_magic(), con_turnos(), fuente_fija);
  empezar_con_turno(g, 1);
  g.tic(0);
  // Sin scrolls ni impresora; con scrolls y sin impresora; sin scrolls y con impresora: no sale.
  static ListaScrolls uno = lista_scrolls(1);
  static ListaScrolls ninguno = lista_scrolls(0);
  g.atender(toque_en(0, 0));
  COMPROBAR(g.pantalla() == Pantalla::Radial && opcion_radial(g, TipoOpcionRadial::Scrolls) < 0);
  g.atender(LARGA);
  g.poner_scrolls(&uno);
  g.atender(toque_en(0, 0));
  COMPROBAR(opcion_radial(g, TipoOpcionRadial::Scrolls) < 0);
  g.atender(LARGA);
  g.poner_scrolls(&ninguno);
  g.poner_impresora("X6h-197A", false, FalloTrabajo::Ninguno);
  g.atender(toque_en(0, 0));
  COMPROBAR(opcion_radial(g, TipoOpcionRadial::Scrolls) < 0);
  g.atender(LARGA);
  // Con los dos: sale, y tocar el centro abre la lista (con uno solo, también), en el primero.
  g.poner_scrolls(&uno);
  const int vidas = g.partida().jugador(1).valor(MAGIC_VIDAS);
  g.atender(toque_en(0, 0));
  const int k = opcion_radial(g, TipoOpcionRadial::Scrolls);
  COMPROBAR(k >= 0 && g.radial().op[g.radial_marca()].tipo != TipoOpcionRadial::Scrolls);
  g.atender(rueda(k - g.radial_marca()));
  Reaccion r = g.atender(toque_en(0, 0));
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Scrolls && !g.scroll_abierto());
  COMPROBAR(g.scroll_elegido() == 0 && igual(g.pagina().rotulo, "UNO") && g.turnos().corriendo());
  // A las copias y vuelta a la lista; mantener en la lista: a la partida, como estaba.
  g.atender(TOQUE);
  COMPROBAR(g.scroll_abierto());
  g.atender(LARGA);
  COMPROBAR(g.pantalla() == Pantalla::Scrolls && !g.scroll_abierto());
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && g.pantalla() == Pantalla::Partida);
  COMPROBAR(g.partida().jugador(1).valor(MAGIC_VIDAS) == vidas && g.turnos().juega() == 1);
  g.tic(3000);
  COMPROBAR(g.turnos().partida_ms(3000) == 3000);
  // Si la lista se vacía estando en ella (desde el radial), a la partida.
  g.atender(toque_en(0, 0));
  g.atender(rueda(opcion_radial(g, TipoOpcionRadial::Scrolls) - g.radial_marca()));
  g.atender(toque_en(0, 0));
  COMPROBAR(g.pantalla() == Pantalla::Scrolls);
  r = g.poner_scrolls(&ninguno);
  COMPROBAR(r.pantalla_cambiada && g.pantalla() == Pantalla::Partida);
  // Y desde HERRAMIENTAS sigue volviendo a HERRAMIENTAS.
  GestorPantallas h(juego_magic(), magic_commander(), fuente_fija);
  h.poner_scrolls(&uno);
  a_scrolls(h);
  h.atender(TOQUE);
  COMPROBAR(h.pantalla() == Pantalla::Scrolls);
  h.atender(LARGA);
  COMPROBAR(h.pantalla() == Pantalla::Herramientas && igual(h.pagina().rotulo, "SCROLLS"));
}

static void prueba_impresora_dispositivo() {
  GestorPantallas g(juego_magic(), magic_commander());
  ir_a_ajustes(g);
  bajar_hasta(g, AjustePantalla::Impresora);
  PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "IMPRESORA") && igual(p.texto, "NINGUNA") && igual(p.pie, "TOCA: BUSCAR"));
  COMPROBAR(p.icono == IconoMenu::Impresora && p.opciones == AJUSTES_FILAS);
  // La rueda no hace nada.
  COMPROBAR(nada(g.atender(rueda(1))));
  // Tocar busca (una vez: ya buscando, nada).
  Reaccion r = g.atender(TOQUE);
  COMPROBAR(r.buscar_impresora && r.vibracion == CLIC && !r.pantalla_cambiada);
  COMPROBAR(igual(g.pagina().texto, "BUSCANDO") && g.pagina().giro);
  r = g.atender(TOQUE);
  COMPROBAR(!r.buscar_impresora && r.vibracion == NINGUNA);
  // Lo que cuenta el .ino: la encontrada, ya sin buscar.
  COMPROBAR(g.poner_impresora("X6h-197A", false, FalloTrabajo::Ninguno));
  COMPROBAR(!g.poner_impresora("X6h-197A", false, FalloTrabajo::Ninguno));
  p = g.pagina();
  COMPROBAR(igual(p.texto, "X6H-197A") && !p.giro && igual(p.aviso, ""));
  // Otra búsqueda que no encuentra: la recordada se queda y el motivo va en el aviso.
  g.atender(TOQUE);
  COMPROBAR(g.poner_impresora("X6h-197A", false, FalloTrabajo::NoEncontrada));
  COMPROBAR(igual(g.pagina().texto, "X6H-197A") && igual(g.pagina().aviso, "NO LA ENCUENTRO"));
  // Mantener nunca borra: vuelve al menú, y la recordada sigue.
  r = g.atender(LARGA);
  COMPROBAR(cambio_con_clic(r) && !r.buscar_impresora && g.pantalla() == Pantalla::MenuPrincipal);
  COMPROBAR(!g.poner_impresora("X6h-197A", false, FalloTrabajo::Ninguno));   // no se ve
}

// Paso 85.4, la partida de uno (pruebas/juegos/solitario.json: de 1 a 4 jugadores, de serie 1):
// HERRAMIENTAS sin QUIÉN EMPIEZA; con TURNOS, sin ruleta (empieza el 0); PASAR vuelve al mismo y
// sube la ronda; el radial sin AL AZAR; nadie ataca ni se arrastra; y al caer, HAS PERDIDO.
static void prueba_un_jugador() {
  static JuegoCargado juego;
  juego_de_fichero("pruebas/juegos/solitario.json", juego);
  const DefinicionJuego &d = juego.def;
  ConfigPartida c = config_de_serie(d);
  c.turnos = true;
  COMPROBAR(c.jugadores == 1);

  // HERRAMIENTAS: DADO, MONEDA y SCROLLS (3), y de vuelta de DADO se mantiene.
  GestorPantallas h(d, c, fuente_fija);
  h.atender(rueda(1));
  h.atender(TOQUE);
  COMPROBAR(h.pantalla() == Pantalla::Herramientas && h.pagina().opciones == 3);
  COMPROBAR(igual(h.pagina().rotulo, "DADO") && igual(siguiente(h).rotulo, "MONEDA"));
  h.atender(rueda(1));
  COMPROBAR(igual(h.pagina().rotulo, "MONEDA") && igual(siguiente(h).rotulo, "SCROLLS"));
  h.atender(TOQUE);   // a MONEDA y, con mantener, de vuelta en ella
  COMPROBAR(h.pantalla() == Pantalla::Moneda);
  h.atender(LARGA);
  COMPROBAR(h.pantalla() == Pantalla::Herramientas && igual(h.pagina().rotulo, "MONEDA"));
  h.atender(rueda(1));
  COMPROBAR(igual(h.pagina().rotulo, "SCROLLS") && h.pagina().opciones == 3);

  // NUEVA PARTIDA con TURNOS: sin ruleta, empieza el único.
  GestorPantallas g(d, c, fuente_fija);
  const Reaccion r = empezar(g);
  COMPROBAR(g.pantalla() == Pantalla::Partida && r.turno && !g.sorteo_de_turno());
  COMPROBAR(g.turnos().empezado() && g.turnos().juega() == 0 && g.turnos().numero() == 1);
  COMPROBAR(g.partida().jugadores() == 1 && g.partida().config().disposicion == Disposicion::Solo);
  COMPROBAR(g.atacante() == GestorPantallas::Atacante{} && !g.arrastre_posible());
  // En un contador atribuible, ni deducido ni arrastrando.
  g.atender(rueda(-3));
  COMPROBAR(g.atacante() == GestorPantallas::Atacante{});
  g.olvidar_cambio();
  // El radial: sin AL AZAR y con PASAR.
  g.atender(toque_en(0, PARTIDA_BOTON_DY));
  COMPROBAR(g.pantalla() == Pantalla::Radial);
  bool hay_azar = false;
  for (int k = 0; k < g.radial().n; k++) hay_azar = hay_azar || g.radial().op[k].tipo == TipoOpcionRadial::AlAzar;
  COMPROBAR(!hay_azar && g.radial().op[g.radial_marca()].tipo == TipoOpcionRadial::Pasar);
  g.atender(LARGA);
  // PASAR: el mismo, una ronda más.
  g.tic(5000);
  pasar(g);
  COMPROBAR(g.pantalla() == Pantalla::Partida && g.turnos().juega() == 0 && g.turnos().numero() == 2);
  COMPROBAR(g.turnos().puede_deshacer());
  // Hasta el letal: la partida acaba y lo dice la página de RESULTADO.
  const int vidas = g.partida().valor(0, g.partida().principal());
  g.atender(rueda(-vidas));
  COMPROBAR(g.fin_pendiente());
  g.confirmar_fin();
  g.desbloquear_fin();
  COMPROBAR(g.pantalla() == Pantalla::FinPartida);
  COMPROBAR(partida_resultado(g.partida()).estado == EstadoPartida::Pierde);
  const PaginaMenu p = g.pagina();
  COMPROBAR(igual(p.rotulo, "HAS PERDIDO") && p.icono == IconoMenu::Calavera);

  // Sin TURNOS: NUEVA PARTIDA va directa a la partida.
  c.turnos = false;
  GestorPantallas s(d, c, fuente_fija);
  empezar(s);
  COMPROBAR(s.pantalla() == Pantalla::Partida && !s.turnos().empezado());
  // Un juego de 1 a 4, con 2 jugadores: la ruleta vuelve y HERRAMIENTAS tiene QUIÉN EMPIEZA.
  c = config_de_serie(d);
  c.jugadores = 2;
  c.turnos = true;
  GestorPantallas dos(d, c, fuente_fija);
  empezar(dos);
  COMPROBAR(dos.pantalla() == Pantalla::Sorteo && dos.sorteo_de_turno());
  GestorPantallas h2(d, c, fuente_fija);
  h2.atender(rueda(1));
  h2.atender(TOQUE);
  COMPROBAR(h2.pantalla() == Pantalla::Herramientas && h2.pagina().opciones == 4);
}

int main() {
  prueba_un_jugador();
  prueba_conectar();
  prueba_conectar_fin();
  prueba_conectar_con_recibido();
  prueba_bluetooth_ajuste();
  prueba_activables_pausa_encender();
  prueba_activables_pausa_apagar_contador();
  prueba_activables_pausa_apagar_marcador();
  prueba_activables_pausa_turno_atras();
  prueba_activables_pausa_sin_activables();
  prueba_marcadores_historial();
  prueba_marcadores_selector();
  prueba_marcadores_suman();
  prueba_marcadores_radial();
  prueba_poner_nombre_usb();
  prueba_poner_color_usb();
  prueba_historial_pantalla();
  prueba_historial_giros();
  prueba_diez_filas();
  prueba_historial_fin();
  prueba_historial_cierres();
  prueba_historial_turnos();
  prueba_radial();
  prueba_radial_al_azar_sin_perdidos();
  prueba_turnos_quien_empieza();
  prueba_turnos_cargar();
  prueba_turnos_al_azar();
  prueba_turnos_pasar();
  prueba_turnos_anterior();
  prueba_turnos_fin();
  prueba_turnos_apagada();
  prueba_pista_siempre();
  prueba_dispositivo_sin_ble();
  prueba_dispositivo_vibracion();
  prueba_version();
  prueba_definicion_vacia();
  prueba_recibido_menu();
  prueba_recibido_ingles();
  prueba_recibido_formato();
  prueba_recibido_partida();
  prueba_recibido_fin();
  prueba_formato_juego();
  prueba_formato_juego_casos();
  prueba_pregunta_cambiar();
  prueba_pregunta_borrar();
  prueba_cambiando();
  prueba_espera_reinicio();
  prueba_paso_rueda();
  prueba_nombres();
  prueba_arranque();
  prueba_menu_mover();
  prueba_entrar_nueva_partida();
  prueba_nueva_partida_paginas();
  prueba_toque_con_posicion();
  prueba_herramientas_entrar_y_mover();
  prueba_scrolls_entrar();
  prueba_scrolls_copias();
  prueba_scrolls_campos();
  prueba_imprimiendo();
  prueba_imprimiendo_fallo();
  prueba_imprimiendo_con_recibido();
  prueba_scrolls_cambian();
  prueba_scrolls_radial();
  prueba_impresora_dispositivo();
  prueba_dado_entrar_y_volver();
  prueba_dado_tirar();
  prueba_herramientas_sin_memoria();
  prueba_dado_cambiar();
  prueba_moneda();
  prueba_sorteo();
  prueba_sorteo_recibido();
  prueba_ruleta_gestos();
  prueba_dado_tocar_a_mitad();
  prueba_moneda_tocar_a_mitad();
  prueba_sin_fuente();
  prueba_herramientas_no_tocan_la_partida();
  prueba_menu_larga();
  prueba_contadores();
  prueba_contadores_genericos();
  prueba_formato_entrar_y_mover();
  prueba_formato_rueda();
  prueba_formato_salir(LARGA);
  prueba_toque_con_valor();
  prueba_formato_y_nueva_partida();
  prueba_formato_vista_y_nueva_partida();
  prueba_formato_vista_dos_y_dos();
  prueba_formato_larga_guarda();
  prueba_formato_con_partida_en_curso();
  prueba_formato_con_partida_cargada();
  prueba_colores_entrar_y_salir(LARGA);
  prueba_jugadores_cuantos();
  prueba_nombres_formato();
  prueba_nombres_al_subir();
  prueba_colores_deslizar();
  prueba_colores_rueda();
  prueba_colores_sin_cambio();
  prueba_colores_con_partida_cargada();
  prueba_ajustes_entrar_y_mover();
  prueba_brillo_rueda();
  prueba_brillo_salir_sin_cambios(LARGA);
  prueba_brillo_salir_con_cambios(LARGA);
  prueba_ajustes_y_config();
  prueba_cargar_ajustes();
  prueba_idioma();
  prueba_brillo_no_toca_la_partida();
  prueba_atenuar_rueda();
  prueba_apagar_rueda();
  prueba_bateria_rueda();
  prueba_tiempos_juntos();
  prueba_bateria_en_pantalla();
  prueba_ultimas_se_llena();
  prueba_moneda_fichas();
  prueba_dados_a_la_vez();
  prueba_partida_rueda();
  prueba_partida_rueda_meta();
  prueba_cambio_acumulado();
  prueba_cambio_efecto();
  prueba_impuesto_rueda();
  prueba_partida_larga_abre_pausa();
  prueba_pausa_mover();
  prueba_pausa_seguir(TOQUE);
  prueba_pausa_seguir(LARGA);
  prueba_pausa_reiniciar();
  prueba_pausa_salir_al_menu();
  prueba_menu_con_continuar();
  prueba_continuar();
  prueba_descartar();
  prueba_seleccion_conservada();
  prueba_cargar_partida();
  prueba_nueva_tras_cargar();
  prueba_pagina_menu_principal();
  prueba_pagina_herramientas();
  prueba_pagina_pausa();
  prueba_fin_gana();
  prueba_fin_toque_y_larga();
  prueba_fin_bloqueo();
  prueba_fin_causas();
  prueba_fin_corregir();
  prueba_fin_reiniciar();
  prueba_fin_terminar();
  prueba_fin_tras_cargar();
  prueba_fin_espera_olvidada();
  prueba_fin_cancelar();
  prueba_fin_espera_ignora();
  prueba_fin_confirmar_sin_espera();
  prueba_fin_reinicia_espera();
  prueba_fin_meta();
  prueba_fin_meta_otros();
  prueba_mesa_toque();
  prueba_alrededor_toque();
  prueba_dos_y_dos_toque();
  prueba_mesa_toque_filas();
  prueba_mesa_toque_ignorado();
  prueba_foco_toque();
  prueba_lista_toque();
  prueba_mesa_toque_apagado();
  prueba_mesa_deslizar();
  prueba_arrastre_solo_por_rival();
  prueba_atacante();
  prueba_atacante_lista_foco();
  prueba_foco_comandante();
  prueba_atacante_lista_cabecera();
  prueba_lista_comandante();
  prueba_arrastre_fija_pareja();
  prueba_arrastre_cancela();
  prueba_arrastre_eliminado();
  prueba_arrastre_donde_no();
  prueba_arrastre_mesas();
  prueba_arrastre_otros();

  return comprobar_resumen("prueba_gestor_pantallas");
}
