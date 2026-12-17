// prueba_pagina_ruleta.cpp — Pruebas de ui/pagina_ruleta (QUIÉN EMPIEZA, paso 56) en el PC:
// qué se resalta y qué lleva el centro en cada estado, "Jn"/"Pn" y los colores, con 2, 3 y 4
// jugadores y colores que no son los de serie. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstring>

#include "ui/pagina_ruleta.h"

#include "comprobar.h"

static uint32_t s_fijo = 0;
static const char *es_jn(int j) {
  static const char *const jn[] = {"J1", "J2", "J3", "J4"};
  return jn[j];
}
static uint32_t fuente_fija() { return s_fijo; }

static ConfigPartida s_config(int n) {
  ConfigPartida c{};
  c.jugadores = n;
  const uint8_t colores[JUGADORES_MAX] = {5, 2, 7, 0};   // no los de serie
  for (int j = 0; j < JUGADORES_MAX; j++) c.colores[j] = colores[j];
  return c;
}

static void prueba_pregunta() {
  const Tema &t = tema_oscuro();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    Sorteo s;
    s.empezar(n);
    const ConfigPartida c = s_config(n);
    const PaginaRuleta p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES);
    COMPROBAR(p.jugadores == n);
    COMPROBAR(p.disco == DiscoRuleta::Pregunta && p.indicado == -1);
    COMPROBAR(!p.con_tramo && !p.con_luz && !p.anillo && !p.destello);
    COMPROBAR(igual(p.pregunta, "?") && p.rotulo_disco[0] == 0 && p.turno[0] == 0);
    const ColoresRuleta k = colores_ruleta(p, t);
    COMPROBAR(k.pantalla == t.mesa_separador);
    COMPROBAR(k.disco_fondo == t.mesa_separador && k.disco_borde == t.mesa_centro_borde);
    COMPROBAR(k.pregunta == t.texto);
    for (int j = 0; j < n; j++) {
      const FichaRuleta &x = p.fichas[j];
      COMPROBAR(x.encendida && x.visible);
      COMPROBAR(x.color == c.colores[j]);
      COMPROBAR(x.pos.x == ruleta_ficha(n, j).x && x.pos.y == ruleta_ficha(n, j).y);
      COMPROBAR(k.fondo[j] == tema_color(t, c.colores[j]).fondo);
      COMPROBAR(k.borde[j] == tema_color(t, c.colores[j]).acento);
      COMPROBAR(k.rotulo[j] == tema_color(t, c.colores[j]).acento);
    }
    const char *es[] = {"J1", "J2", "J3", "J4"};
    for (int j = 0; j < n; j++) COMPROBAR(igual(p.fichas[j].rotulo, es[j]));
    COMPROBAR(p.talla == 24 && p.talla_disco == 40);
    const PaginaRuleta en = pagina_ruleta(s, PoseRuleta{}, c, EN);
    const char *pn[] = {"P1", "P2", "P3", "P4"};
    for (int j = 0; j < n; j++) COMPROBAR(igual(en.fichas[j].rotulo, pn[j]));
    // Los que no juegan, vacíos.
    for (int j = n; j < JUGADORES_MAX; j++) COMPROBAR(p.fichas[j].rotulo[0] == 0);
  }
}

// Todo lo de un giro: girando (luz, sin disco), el remate (disco, rayas, anillo entero), el reposo
// (sin rayas) y la confirmación.
static void prueba_estados() {
  const Tema &t = tema_oscuro();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = s_config(n);
    Sorteo s;
    s.empezar(n);
    s_fijo = static_cast<uint32_t>(n - 1);   // el último
    s.sortear(fuente_fija);
    AnimacionRuleta a;
    a.empezar(0, n, s.desde(), s.elegido());
    // Girando: el indicado del paso (el 1 cae en J1), con su luz y su tramo; sin disco.
    PaginaRuleta p = pagina_ruleta(s, pose_ruleta(a, 0, s), c, ES);
    COMPROBAR(p.indicado == 0 && p.disco == DiscoRuleta::Ninguno);
    COMPROBAR(p.con_luz && p.luz.inicio == ruleta_luz(n, 0).inicio);
    COMPROBAR(p.con_tramo && !p.anillo && !p.destello);
    COMPROBAR(p.tramo.inicio == ruleta_tramo(n, 0).inicio && p.tramo.fin == ruleta_tramo(n, 0).fin);
    ColoresRuleta k = colores_ruleta(p, t);
    const ColoresJugador c0 = tema_color(t, c.colores[0]);
    COMPROBAR(k.tramo == c0.acento);
    COMPROBAR(k.luz == tema_mezcla(c0.acento, t.mesa_separador, RULETA_LUZ_OPA));
    COMPROBAR(k.luz != c0.acento && k.luz != t.mesa_separador);
    for (int j = 0; j < n; j++) {
      const ColoresJugador cj = tema_color(t, c.colores[j]);
      COMPROBAR(p.fichas[j].encendida == (j == 0) && p.fichas[j].visible);
      if (j == 0) {
        COMPROBAR(k.fondo[j] == cj.fondo && k.rotulo[j] == cj.acento && k.borde[j] == cj.acento);
      } else {
        COMPROBAR(k.fondo[j] == tema_atenuado(t, cj.fondo));
        COMPROBAR(k.rotulo[j] == tema_mezcla(cj.acento, tema_atenuado(t, cj.fondo),
                                             t.opa_atenuado));
        COMPROBAR(k.borde[j] == k.rotulo[j]);
        COMPROBAR(k.fondo[j] != cj.fondo);
      }
    }
    // El final: el elegido de golpe en el disco, con las rayas; su ficha ya no está en el aro, y
    // el anillo, entero.
    COMPROBAR(a.termina(a.duracion()));
    s.visto();
    const int e = n - 1;
    const ColoresJugador ce = tema_color(t, c.colores[e]);
    p = pagina_ruleta(s, pose_ruleta(a, a.duracion(), s), c, ES);
    COMPROBAR(p.indicado == e && p.destello && p.disco == DiscoRuleta::Elegido);
    COMPROBAR(!p.con_luz && p.con_tramo && p.anillo && p.tramo.inicio == 0 && p.tramo.fin == 359);
    COMPROBAR(!p.fichas[e].visible);
    for (int j = 0; j < n; j++) COMPROBAR(j == e || p.fichas[j].visible);
    COMPROBAR(igual(p.nombre, es_jn(e)) && igual(p.rotulo_disco, "EMPIEZA") && p.turno[0] == 0);
    k = colores_ruleta(p, t);
    COMPROBAR(k.tramo == ce.acento && k.raya_larga == ce.acento);
    COMPROBAR(k.raya_corta == tema_mezcla(ce.acento, t.mesa_separador, RULETA_RAYA_CORTA_OPA));
    COMPROBAR(k.disco_fondo == ce.fondo && k.disco_borde == ce.acento && k.disco_nombre == ce.acento);
    COMPROBAR(k.disco_rotulo == tema_mezcla(t.texto, ce.fondo, t.opa_secundario));
    // Tras el remate, sin rayas pero con el disco y el anillo entero (el destello es solo del remate).
    COMPROBAR(a.termina_remate(a.duracion() + ANIMACION_TIRADA_REMATE_MS));
    p = pagina_ruleta(s, pose_ruleta(a, a.duracion() + 200, s), c, ES);
    COMPROBAR(!p.destello && p.disco == DiscoRuleta::Elegido && p.anillo && p.indicado == e);
    COMPROBAR(!p.fichas[e].visible);
    // Confirmado (turnos): lo mismo.
    COMPROBAR(s.confirmar());
    const PaginaRuleta q = pagina_ruleta(s, pose_ruleta(a, a.duracion() + 300, s), c, ES);
    COMPROBAR(q == p);
    // Una ruleta nueva ("?"): sin nada.
    s.empezar(n);
    p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES);
    COMPROBAR(p.disco == DiscoRuleta::Pregunta && !p.anillo && !p.destello);
  }
}

// A mano (la rueda o tocar una ficha): la propuesta, encendida, con su tramo, sin luz, sin disco
// del elegido (el "?" sigue en el centro); confirmada, el disco.
static void prueba_a_mano() {
  const Tema &t = tema_oscuro();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = s_config(n);
    Sorteo s;
    s.empezar(n);
    COMPROBAR(s.elegir(1));
    PaginaRuleta p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES);
    COMPROBAR(p.indicado == 1 && p.disco == DiscoRuleta::Pregunta);
    COMPROBAR(p.con_tramo && !p.anillo && !p.con_luz && !p.destello);
    for (int j = 0; j < n; j++) {
      COMPROBAR(p.fichas[j].encendida == (j == 1) && p.fichas[j].visible);
    }
    COMPROBAR(colores_ruleta(p, t).disco_fondo == t.mesa_separador);
    COMPROBAR(s.confirmar());
    p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES);
    COMPROBAR(p.disco == DiscoRuleta::Elegido && p.anillo && !p.destello && !p.fichas[1].visible);
    COMPROBAR(igual(p.nombre, "J2"));
  }
}

// El rótulo del centro y el "T1" según quién abrió la ruleta, en los dos idiomas.
static void prueba_modos() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = s_config(n);
    Sorteo s;
    s.empezar(n);
    s_fijo = 1;
    s.sortear(fuente_fija);
    s.visto();
    PoseRuleta pose;
    pose.indicado = s.elegido();
    struct Caso {
      ModoSorteo m;
      const char *es, *en;
      bool turno;
    };
    const Caso casos[] = {{ModoSorteo::QuienEmpieza, "EMPIEZA", "STARTS", false},
                          {ModoSorteo::Turnos, "EMPIEZA", "STARTS", true},
                          {ModoSorteo::AlAzar, "LE TOCA", "PICKED", false}};
    for (const Caso &x : casos) {
      PaginaRuleta p = pagina_ruleta(s, pose, c, ES, nullptr, x.m);
      COMPROBAR(igual(p.rotulo_disco, x.es) && igual(p.turno, x.turno ? "T1" : ""));
      p = pagina_ruleta(s, pose, c, EN, nullptr, x.m);
      COMPROBAR(igual(p.rotulo_disco, x.en) && igual(p.turno, x.turno ? "T1" : ""));
      COMPROBAR(igual(p.nombre, "P2"));
    }
  }
}

// Paso 57.9: el que no juega al sorteo va apagado siempre (también en "?") y no sale elegido.
static void prueba_mascara() {
  const Tema &t = tema_oscuro();
  Sorteo s;
  s.empezar(4, 0b1101);
  const ConfigPartida c = s_config(4);
  PaginaRuleta p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES);
  COMPROBAR(p.fichas[0].encendida && !p.fichas[1].encendida && p.fichas[2].encendida);
  COMPROBAR(p.fichas[1].visible && colores_ruleta(p, t).fondo[1] ==
                                       tema_atenuado(t, tema_color(t, c.colores[1]).fondo));
  s.mover(1);
  p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES);
  COMPROBAR(p.fichas[0].encendida && !p.fichas[1].encendida && !p.fichas[2].encendida);
  // Girando por los que quedan: nunca se enciende el de fuera.
  s.empezar(4, 0b1101);
  s_fijo = 1;
  s.sortear(fuente_fija);
  AnimacionRuleta a;
  a.empezar(0, 4, s.desde(), s.elegido(), s.mascara());
  for (uint32_t ms = 0; ms < a.duracion(); ms += 20) {
    p = pagina_ruleta(s, pose_ruleta(a, ms, s), c, ES);
    COMPROBAR(!p.fichas[1].encendida);
  }
}

// Paso 62: los nombres, todos en la misma talla (la mayor en que caben) o ninguno. Una medida
// falsa: 7/10 de la talla por carácter.
static int s_ancho_falso(const char *t, int talla) {
  return static_cast<int>(std::strlen(t)) * talla * 7 / 10;
}
static void prueba_nombres() {
  Sorteo s;
  s.empezar(2);
  ConfigPartida c = s_config(2);
  nombre_copiar(c.nombres[0], "ANA");
  PaginaRuleta p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES);
  COMPROBAR(p.talla == 24 && igual(p.fichas[0].rotulo, "J1"));   // sin medir
  p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES, s_ancho_falso);
  COMPROBAR(p.talla == 24 && igual(p.fichas[0].rotulo, "ANA") && igual(p.fichas[1].rotulo, "J2"));
  nombre_copiar(c.nombres[1], "MARTA");   // 84 en la 24, 49 en la 14: en la ficha, la 14
  p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, EN, s_ancho_falso);
  COMPROBAR(p.talla == 14 && igual(p.fichas[1].rotulo, "MARTA"));
  // El elegido, en el disco: con nombre, en la talla del disco.
  s.elegir(1);
  s.confirmar();
  p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES, s_ancho_falso);
  COMPROBAR(p.disco == DiscoRuleta::Elegido && igual(p.nombre, "MARTA") && p.talla_disco == 40);
  // Uno que cabe en la ficha (14) pero no en el disco en la 40: el disco, en la 32.
  nombre_copiar(c.nombres[1], "MARTINA");   // 68 en la 14 (la ficha: 64): "Jn" todos
  p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES, s_ancho_falso);
  COMPROBAR(p.talla == 24 && igual(p.nombre, "J2"));
  nombre_copiar(c.nombres[1], "MARTA");
  nombre_copiar(c.nombres[1], "luis");   // no vale (minúsculas): fuera al normalizar
  c = config_normalizada_comun(c);
  p = pagina_ruleta(s, pose_ruleta(AnimacionRuleta{}, 0, s), c, ES, s_ancho_falso);
  COMPROBAR(p.talla == 24 && igual(p.fichas[1].rotulo, "J2") && igual(p.nombre, "J2"));
  COMPROBAR(p.talla_disco == 40 || p.talla_disco == 24);
}

int main() {
  prueba_nombres();
  prueba_pregunta();
  prueba_estados();
  prueba_a_mano();
  prueba_modos();
  prueba_mascara();
  return comprobar_resumen("prueba_pagina_ruleta");
}
