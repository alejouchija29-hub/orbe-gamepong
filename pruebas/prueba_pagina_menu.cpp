// prueba_pagina_menu.cpp — Pruebas de ui/pagina_menu en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "app/partida.h"   // VIDAS_MAX
#include "ui/carrusel.h"
#include "ui/herramientas.h"   // moneda_rotulo(), dado_textos() y moneda_textos()
#include "ui/mesa.h"           // MESA_BATERIA_ARRIBA
#include "ui/formato_turno.h"
#include "ui/pagina_menu.h"
#include "ui/pose_tirada.h"   // POSE_DADO_RADIO_LIBRE, POSE_DADO_NUMERO_DY y _EJE_SOBRE_BASE
#include "ui/tema.h"
#include "app/version.h"   // ORBE_VERSION
#include "ui/textos.h"   // idioma_nombre()

#include "medida_fuente.h"
#include "juego_magic.h"
#include "comprobar.h"

// true si p es una página con subtítulo de esa sección, icono, rótulo y texto.
static bool es_pagina(const PaginaMenu &p, SeccionMenu s, IconoMenu i, const char *rotulo,
                      const char *subtitulo) {
  return p.seccion == s && p.icono == i && igual(p.rotulo, rotulo) &&
         p.detalle == DetallePagina::Subtitulo && igual(p.texto, subtitulo);
}

// La definición d sin modos (paso 82.2: el subtítulo de NUEVA PARTIDA es entonces el resumen).
static DefinicionJuego sin_modos(DefinicionJuego d) {
  d.n_presets = 0;
  return d;
}

// Las páginas de NUEVA PARTIDA (paso 82.2): las de FORMATO en el oro de NUEVA PARTIDA, con su
// valor, sus flechas y, en la última, "TOCA: EMPEZAR"; en las demás, "TOCA: SIGUIENTE" (84.4).
static void prueba_nueva_partida() {
  const DefinicionJuego &magic = juego_magic();
  const Carrusel c(2, 0, false);
  const ConfigPartida cmdr = config_commander(magic);
  PaginaMenu p = pagina_nueva_partida(magic, {TipoFilaFormato::Modo}, cmdr, c, ES);
  COMPROBAR(p.seccion == SeccionMenu::NuevaPartida && p.icono == IconoMenu::Varita);
  COMPROBAR(igual(p.rotulo, "MODO") && p.detalle == DetallePagina::Nombre);
  COMPROBAR(igual(p.texto, "COMMANDER") && igual(p.aviso, "TOCA: SIGUIENTE"));
  // Sin puntos (0.84.1): aquí no se desliza.
  COMPROBAR(p.opciones == 1 && p.seleccion == 0);
  // Las flechas, las de FORMATO: COMMANDER es el primero (atrás, el tope).
  PaginaMenu f = pagina_formato(magic, {TipoFilaFormato::Modo}, cmdr, c, ES);
  COMPROBAR(p.flecha_menos == f.flecha_menos && p.flecha_mas == f.flecha_mas);
  COMPROBAR(p.flecha_menos == FlechaGiro::Apagada && p.flecha_mas == FlechaGiro::Encendida);
  // Lo demás, igual que en FORMATO.
  f.seccion = SeccionMenu::NuevaPartida;
  std::snprintf(f.aviso, sizeof f.aviso, "%s", "TOCA: SIGUIENTE");
  f.opciones = 1;
  f.seleccion = 0;
  COMPROBAR(p == f);
  // Con una sola página (sin modos, o solo MODO), la primera es la última: TOCA: EMPEZAR.
  COMPROBAR(igual(pagina_nueva_partida(magic, {TipoFilaFormato::Modo}, cmdr, Carrusel(1, 0, false),
                                       ES).aviso,
                  "TOCA: EMPEZAR"));
  // Sin ningún modo, PERSONALIZADO.
  ConfigPartida otra = cmdr;
  otra.jugadores = 3;
  COMPROBAR(igual(pagina_nueva_partida(magic, {TipoFilaFormato::Modo}, otra, c, ES).texto,
                  "PERSONALIZADO"));
  // JUGADORES: el número, con sus flechas.
  p = pagina_nueva_partida(magic, {TipoFilaFormato::Jugadores}, otra, Carrusel(2, 1, false), EN);
  COMPROBAR(p.seccion == SeccionMenu::NuevaPartida && p.icono == IconoMenu::Jugadores);
  COMPROBAR(igual(p.rotulo, "PLAYERS") && p.detalle == DetallePagina::Valor);
  COMPROBAR(igual(p.texto, "3") && igual(p.aviso, "TAP: START"));
  COMPROBAR(p.flecha_menos == FlechaGiro::Encendida && p.flecha_mas == FlechaGiro::Encendida);
  COMPROBAR(p.opciones == 1 && p.seleccion == 0);
}

// La página de NUEVA PARTIDA del menú (paso 84.3): el juego de subtítulo y el modo debajo.
static bool es_nueva(const PaginaMenu &p, const char *rotulo, const char *juego, const char *modo) {
  return es_pagina(p, SeccionMenu::NuevaPartida, IconoMenu::Mas, rotulo, juego) &&
         igual(p.texto2, modo);
}

static void prueba_principal() {
  const Carrusel c(5, 0);
  const ConfigPartida commander = magic_commander();
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Continuar, commander, c, ES),
                      SeccionMenu::Continuar, IconoMenu::Play, "CONTINUAR",
                      "PARTIDA A MEDIAS"));
  // Paso 84.3: el juego y, debajo, con modos, el del config (magic_commander() va sin IMPUESTO:
  // ninguno, PERSONALIZADO); sin modos, nada debajo.
  COMPROBAR(es_nueva(pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, commander, c, ES),
                     "NUEVA PARTIDA", "MAGIC", "PERSONALIZADO"));
  COMPROBAR(es_nueva(pagina_principal(juego_magic(), OpcionMenu::NuevaPartida,
                                      config_commander(juego_magic()), c, ES),
                     "NUEVA PARTIDA", "MAGIC", "COMMANDER"));
  COMPROBAR(es_nueva(pagina_principal(sin_modos(juego_magic()), OpcionMenu::NuevaPartida,
                                      commander, c, ES),
                     "NUEVA PARTIDA", "MAGIC", ""));
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Herramientas, commander, c, ES),
                      SeccionMenu::Herramientas, IconoMenu::D20, "HERRAMIENTAS",
                      "DADOS Y SORTEOS"));
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Formato, commander, c, ES),
                      SeccionMenu::Formato, IconoMenu::Cartas, "FORMATO",
                      "JUGADORES Y VIDAS"));
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Dispositivo, commander, c, ES),
                      SeccionMenu::Dispositivo, IconoMenu::Deslizadores, "DISPOSITIVO",
                      "PANTALLA E IDIOMA"));
  // FORMATO no cambia con la config: dice qué se elige en ella, no su valor.
  COMPROBAR(pagina_principal(juego_magic(), OpcionMenu::Formato, magic_estandar(), c, ES) ==
            pagina_principal(juego_magic(), OpcionMenu::Formato, commander, c, ES));
  // El subtítulo sigue a la config que se le pasa.
  COMPROBAR(igual(pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, magic_estandar(), c,
                                   ES).texto2,
                  "ESTANDAR"));
  COMPROBAR(igual(pagina_principal(sin_modos(juego_magic()), OpcionMenu::NuevaPartida,
                                   magic_estandar(), c, ES).texto2,
                  ""));
  // Una opción que no es del menú principal: sin icono ni subtítulo, con su rótulo.
  const PaginaMenu otra = pagina_principal(juego_magic(), OpcionMenu::Dado, commander, c, ES);
  COMPROBAR(otra.icono == IconoMenu::Ninguno && igual(otra.texto, ""));
  COMPROBAR(igual(otra.rotulo, "DADO"));
}

static void prueba_herramientas() {
  const Carrusel c(2, 0);
  COMPROBAR(es_pagina(pagina_herramientas(OpcionMenu::Dado, TipoDado::D20, 4, c, ES),
                      SeccionMenu::Herramientas, IconoMenu::D6, "DADO", "D20"));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Dado, TipoDado::D4, 4, c, ES).texto, "D4"));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Dado, TipoDado::D12, 4, c, ES).texto, "D12"));
  COMPROBAR(es_pagina(pagina_herramientas(OpcionMenu::Moneda, TipoDado::D20, 4, c, ES),
                      SeccionMenu::Herramientas, IconoMenu::Moneda, "MONEDA",
                      "CARA O CRUZ"));
  // El dado no cambia la página de la moneda.
  COMPROBAR(pagina_herramientas(OpcionMenu::Moneda, TipoDado::D4, 4, c, ES) ==
            pagina_herramientas(OpcionMenu::Moneda, TipoDado::D20, 4, c, ES));
  // QUIÉN EMPIEZA (paso 56): entre J1 y J4, con la ruleta.
  COMPROBAR(es_pagina(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 4, c, ES),
                      SeccionMenu::Herramientas, IconoMenu::Ruleta, "QUIÉN EMPIEZA", "J1 A J4"));
  // 0.56.1: el subtítulo, con los jugadores de la ruleta; fuera de rango, acotados.
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 2, c, ES).texto,
                  "J1 A J2"));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 3, c, ES).texto,
                  "J1 A J3"));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 1, c, ES).texto,
                  "J1 A J2"));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 9, c, ES).texto,
                  "J1 A J4"));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 3, c, EN).texto,
                  "P1 TO P3"));
  const PaginaMenu otra = pagina_herramientas(OpcionMenu::Continuar, TipoDado::D20, 4, c, ES);
  COMPROBAR(otra.icono == IconoMenu::Ninguno && igual(otra.texto, ""));
}

static void prueba_pausa() {
  const Carrusel c(3, 1);
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Seguir, c, ES), SeccionMenu::Continuar,
                      IconoMenu::Play, "SEGUIR", "A LA PARTIDA"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Reiniciar, c, ES), SeccionMenu::Continuar,
                      IconoMenu::Reiniciar, "REINICIAR", "DESDE CERO"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::SalirAlMenu, c, ES), SeccionMenu::Continuar,
                      IconoMenu::Casa, "SALIR AL MENÚ", "SE GUARDA"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Descartar, c, ES), SeccionMenu::Continuar,
                      IconoMenu::Papelera, "DESCARTAR", "SE BORRA"));
  COMPROBAR(pagina_pausa(OpcionMenu::Descartar, c, ES).jugador == -1);
  // CONTADORES (paso 72.6): el icono y la sección de FORMATO › CONTADORES; dice que es de esta
  // partida. El rótulo y el subtítulo caben (280) en la 32 y la 24, en los dos idiomas.
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Contadores, c, ES), SeccionMenu::Formato,
                      IconoMenu::Contadores, "CONTADORES", "EN ESTA PARTIDA"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Contadores, c, EN), SeccionMenu::Formato,
                      IconoMenu::Contadores, "COUNTERS", "THIS GAME"));
  // TURNO ATRÁS (paso 59): a quién vuelve; el rótulo y el subtítulo caben (280) en los dos.
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::TurnoAnterior, c, ES, 1, 6), SeccionMenu::Continuar,
                      IconoMenu::Deshacer, "TURNO ATRÁS", "A J2 (T6)"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::TurnoAnterior, c, EN, 3, 999),
                      SeccionMenu::Continuar, IconoMenu::Deshacer, "PREVIOUS TURN", "TO P4 (T999)"));
  for (Idioma i : IDIOMAS_TODOS) {
    const int w = fuente_ancho(montserrat_texto_32, menu_rotulo(OpcionMenu::TurnoAnterior, i));
    COMPROBAR(w > 0 && w <= 280);
    const PaginaMenu t = pagina_pausa(OpcionMenu::TurnoAnterior, c, i, 3, 999);
    const int ws = fuente_ancho(montserrat_texto_24, t.texto);
    COMPROBAR(ws > 0 && ws <= 280);
    // Paso 60 (decisión 8b): con lo que se deshace, "A J4 · 999 CAMBIOS", el más largo.
    const PaginaMenu d = pagina_pausa(OpcionMenu::TurnoAnterior, c, i, 3, 999, 5000);
    const int wd = fuente_ancho(montserrat_texto_24, d.texto);
    COMPROBAR(wd > 0 && wd <= 280);
    std::printf("prueba_pagina_menu: \"%s\" mide %d (de 280)\n", d.texto, wd);
  }
  COMPROBAR(igual(pagina_pausa(OpcionMenu::TurnoAnterior, c, ES, 1, 6, 3).texto,
                  "A J2 \xC2\xB7 3 CAMBIOS"));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::TurnoAnterior, c, ES, 1, 6, 1).texto,
                  "A J2 \xC2\xB7 1 CAMBIO"));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::TurnoAnterior, c, EN, 1, 6, 3).texto,
                  "TO P2 \xC2\xB7 3 CHANGES"));
  const PaginaMenu p = pagina_pausa(OpcionMenu::Reiniciar, c, ES);
  COMPROBAR(p.opciones == 3 && p.seleccion == 1);
  const PaginaMenu otra = pagina_pausa(OpcionMenu::Dado, c, ES);
  COMPROBAR(otra.icono == IconoMenu::Ninguno && igual(otra.texto, ""));
  COMPROBAR(otra.seccion == SeccionMenu::Continuar && igual(otra.rotulo, "DADO"));
}

// true si p es una página del fin de la partida con ese rótulo, icono, subtítulo y
// jugador (-1: sin jugador), en la sección Neutro.
// La config de la partida del fin, con los colores de serie (J1..J4 = 0..3).
static const ConfigPartida s_cfg = magic_commander();

// Con jugador -1 (sin ganador), tampoco color; con ganador, el de serie (= jugador, la
// config de s_cfg).
static bool es_fin(const PaginaMenu &p, const char *rotulo, IconoMenu i, const char *subtitulo,
                   int jugador) {
  return es_pagina(p, SeccionMenu::Neutro, i, rotulo, subtitulo) && p.jugador == jugador &&
         p.color == jugador;
}

// La duración en el fin (paso 59.10): la segunda línea en las cuatro (o la primera, si no hay
// subtítulo); cabe en los dos idiomas con lo más largo ("999 TURNOS · 99:59:59").
static void prueba_fin_duracion() {
  const Carrusel c(4, 0);
  ResultadoPartida gana;
  gana.estado = EstadoPartida::Gana;
  gana.ganador = 1;
  for (Idioma i : IDIOMAS_TODOS) {
    char d[FORMATO_TURNOS_FIN_TAM];
    formato_turnos_fin(true, TURNOS_NUMERO_MAX, 0xFFFFFFFFu, i, d);
    for (OpcionMenu o : {OpcionMenu::Resultado, OpcionMenu::Reiniciar, OpcionMenu::Terminar,
                         OpcionMenu::Corregir}) {
      const PaginaMenu p = pagina_fin(o, gana, magic_commander(), c, i, d);
      COMPROBAR(igual(p.texto2, d));
      const int w = fuente_ancho(montserrat_texto_24, p.texto2);
      COMPROBAR(w > 0 && w <= 280);
    }
  }
  ResultadoPartida meta;
  meta.estado = EstadoPartida::Empate;
  meta.causa = CausaFin::Meta;
  const PaginaMenu m = pagina_fin(OpcionMenu::Resultado, meta, magic_commander(), c, ES, "34:12");
  COMPROBAR(igual(m.texto, "34:12") && igual(m.texto2, ""));
  COMPROBAR(igual(pagina_fin(OpcionMenu::Corregir, gana, magic_commander(), c, ES).texto2, ""));
}

static void prueba_fin() {
  const Carrusel c(4, 2);
  ResultadoPartida gana;
  gana.estado = EstadoPartida::Gana;
  // Con ganador, todas en sus colores (jugador) y RESULTADO dice quién.
  for (int j = 0; j < JUGADORES_MAX; j++) {
    gana.ganador = j;
    char rotulo[24];
    std::snprintf(rotulo, sizeof rotulo, "JUGADOR %d", j + 1);
    COMPROBAR(es_fin(pagina_fin(OpcionMenu::Resultado, gana, s_cfg, c, ES), rotulo, IconoMenu::Corona,
                     "GANA LA PARTIDA", j));
    COMPROBAR(es_fin(pagina_fin(OpcionMenu::Reiniciar, gana, s_cfg, c, ES), "REINICIAR",
                     IconoMenu::Reiniciar, "DESDE CERO", j));
    COMPROBAR(es_fin(pagina_fin(OpcionMenu::Terminar, gana, s_cfg, c, ES), "TERMINAR", IconoMenu::Casa,
                     "VOLVER AL MENÚ", j));
    COMPROBAR(es_fin(pagina_fin(OpcionMenu::Corregir, gana, s_cfg, c, ES), "CORREGIR", IconoMenu::Atras,
                     "SEGUIR JUGANDO", j));
  }
  const PaginaMenu p = pagina_fin(OpcionMenu::Terminar, gana, s_cfg, c, ES);
  COMPROBAR(p.opciones == 4 && p.seleccion == 2);
  // HISTORIAL (paso 60): la lista, los cambios y, debajo, lo que ha durado; en los colores del
  // ganador; caben en la 24 en los dos idiomas.
  for (Idioma i : IDIOMAS_TODOS) {
    const PaginaMenu h = pagina_fin(OpcionMenu::Historial, gana, s_cfg, c, i,
                                    "999 TURNOS \xC2\xB7 9:59:59", 9999);
    COMPROBAR(h.icono == IconoMenu::Lista && h.jugador == gana.ganador);
    COMPROBAR(igual(h.texto2, "999 TURNOS \xC2\xB7 9:59:59"));
    COMPROBAR(fuente_ancho(montserrat_texto_24, h.texto) <= 280);
    COMPROBAR(fuente_ancho(montserrat_texto_32, h.rotulo) <= 280);
    const PaginaMenu q = pagina_pausa(OpcionMenu::Historial, c, i, 0, 1, 0);
    COMPROBAR(q.icono == IconoMenu::Lista && fuente_ancho(montserrat_texto_24, q.texto) > 0);
  }
  COMPROBAR(igual(pagina_fin(OpcionMenu::Historial, gana, s_cfg, c, ES, "", 87).texto, "87 CAMBIOS"));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Historial, c, EN, 0, 1, 1).texto, "1 CHANGE"));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Historial, c, EN, 0, 1, 0).texto, "NO CHANGES"));

  // Empate: sin jugador, en Neutro (gris).
  ResultadoPartida empate;
  empate.estado = EstadoPartida::Empate;
  COMPROBAR(es_fin(pagina_fin(OpcionMenu::Resultado, empate, s_cfg, c, ES), "EMPATE",
                   IconoMenu::Jugadores, "NADIE EN PIE", -1));
  COMPROBAR(es_fin(pagina_fin(OpcionMenu::Reiniciar, empate, s_cfg, c, ES), "REINICIAR",
                   IconoMenu::Reiniciar, "DESDE CERO", -1));
  COMPROBAR(es_fin(pagina_fin(OpcionMenu::Corregir, empate, s_cfg, c, ES), "CORREGIR", IconoMenu::Atras,
                   "SEGUIR JUGANDO", -1));

  // En curso (no debería llegar aquí): sin texto en RESULTADO ni jugador.
  const ResultadoPartida en_curso;
  COMPROBAR(es_fin(pagina_fin(OpcionMenu::Resultado, en_curso, s_cfg, c, ES), "", IconoMenu::Jugadores,
                   "", -1));
  // Una opción que no es del fin: sin icono ni subtítulo.
  const PaginaMenu otra = pagina_fin(OpcionMenu::Seguir, empate, s_cfg, c, ES);
  COMPROBAR(otra.icono == IconoMenu::Ninguno && igual(otra.texto, ""));
  COMPROBAR(igual(otra.rotulo, "SEGUIR"));

  // Cambiar de ganador cambia la página (la vista repinta los colores).
  ResultadoPartida otro = gana;
  otro.ganador = 0;
  gana.ganador = 1;
  COMPROBAR(pagina_fin(OpcionMenu::Reiniciar, gana, s_cfg, c, ES) !=
            pagina_fin(OpcionMenu::Reiniciar, otro, s_cfg, c, ES));
}

// Los colores de una página: los del jugador si lo tiene, si no los de su sección.
static void prueba_colores() {
  const Tema &t = tema_oscuro();
  const Carrusel c(4, 0);
  const PaginaMenu menu = pagina_principal(juego_magic(), OpcionMenu::Formato, magic_commander(),
                                           c, ES);
  COMPROBAR(pagina_colores(t, menu).acento == tema_seccion(t, SeccionMenu::Formato).acento);
  COMPROBAR(pagina_colores(t, menu).fondo == tema_seccion(t, SeccionMenu::Formato).fondo);
  ResultadoPartida r;
  r.estado = EstadoPartida::Gana;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    r.ganador = j;
    const PaginaMenu p = pagina_fin(OpcionMenu::Resultado, r, s_cfg, c, ES);
    COMPROBAR(pagina_colores(t, p).acento == tema_color(t, j).acento);
    COMPROBAR(pagina_colores(t, p).fondo == tema_color(t, j).fondo);
  }
  // Con los colores de la partida permutados (paso 32), los del color del ganador en su
  // config, no los de su número.
  ConfigPartida permutada = config_de_serie(juego_magic());
  const uint8_t colores[JUGADORES_MAX] = {7, 4, 5, 6};
  for (int j = 0; j < JUGADORES_MAX; j++) permutada.colores[j] = colores[j];
  for (int j = 0; j < JUGADORES_MAX; j++) {
    r.ganador = j;
    const PaginaMenu p = pagina_fin(OpcionMenu::Reiniciar, r, permutada, c, ES);
    COMPROBAR(p.jugador == j && p.color == colores[j]);
    COMPROBAR(pagina_colores(t, p).acento == tema_color(t, colores[j]).acento);
    COMPROBAR(pagina_colores(t, p).fondo == tema_color(t, colores[j]).fondo);
  }
  // Mismo ganador con otro color: otra página (la vista repinta los colores).
  r.ganador = 0;
  COMPROBAR(pagina_fin(OpcionMenu::Reiniciar, r, permutada, c, ES) !=
            pagina_fin(OpcionMenu::Reiniciar, r, s_cfg, c, ES));
  r.estado = EstadoPartida::Empate;
  r.ganador = -1;
  const PaginaMenu e = pagina_fin(OpcionMenu::Resultado, r, permutada, c, ES);
  COMPROBAR(e.color == -1);
  COMPROBAR(pagina_colores(t, e).acento == tema_seccion(t, SeccionMenu::Neutro).acento);
  COMPROBAR(pagina_colores(t, e).fondo == tema_seccion(t, SeccionMenu::Neutro).fondo);
}

// true si p es una página con un valor (DetallePagina::Valor) de esa sección, icono,
// rótulo y valor.
static bool es_valor(const PaginaMenu &p, SeccionMenu s, IconoMenu i, const char *rotulo,
                     const char *valor) {
  return p.seccion == s && p.icono == i && igual(p.rotulo, rotulo) &&
         p.detalle == DetallePagina::Valor && igual(p.texto, valor);
}

// true si p es una página con barra de niveles de esa sección, icono y rótulo, con nivel
// de niveles segmentos llenos.
static bool es_nivel(const PaginaMenu &p, SeccionMenu s, IconoMenu i, const char *rotulo,
                     int nivel, int niveles) {
  return p.seccion == s && p.icono == i && igual(p.rotulo, rotulo) &&
         p.detalle == DetallePagina::Nivel && p.nivel == nivel && p.niveles == niveles;
}

static void prueba_formato() {
  const Carrusel c(MAGIC_FORMATO_FILAS, 0);
  const ConfigPartida commander = magic_commander();
  // Cada fila, con su valor en grande.
  COMPROBAR(es_valor(pagina_formato(juego_magic(), FilaMagic::Jugadores, commander, c, ES),
                     SeccionMenu::Formato, IconoMenu::Jugadores, "JUGADORES", "4"));
  COMPROBAR(es_valor(pagina_formato(juego_magic(), FilaMagic::Vidas, commander, c, ES),
                     SeccionMenu::Formato,
                     IconoMenu::Corazon, "VIDAS", "40"));
  COMPROBAR(es_valor(pagina_formato(juego_magic(), FilaMagic::Veneno, commander, c, ES),
                     SeccionMenu::Formato,
                     IconoMenu::Gota, "VENENO", "SÍ"));
  COMPROBAR(es_valor(pagina_formato(juego_magic(), FilaMagic::Comandante, commander, c, ES),
                     SeccionMenu::Formato, IconoMenu::Corona, "COMANDANTE", "SÍ"));
  COMPROBAR(es_valor(pagina_formato(juego_magic(), FilaMagic::Vista, commander, c, ES),
                     SeccionMenu::Formato,
                     IconoMenu::Rejilla, "VISTA", "FRENTE"));
  ConfigPartida uno = commander;
  uno.disposicion = Disposicion::Uno;
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Vista, uno, c, ES).texto, "FOCO"));   // UNO, reservada
  ConfigPartida lista = commander;
  lista.disposicion = Disposicion::Lista;
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Vista, lista, c, ES).texto, "LISTA"));
  ConfigPartida foco = commander;
  foco.disposicion = Disposicion::Foco;
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Vista, foco, c, ES).texto, "FOCO"));
  ConfigPartida alrededor = commander;
  alrededor.disposicion = Disposicion::Alrededor;
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Vista, alrededor, c, ES).texto,
                  "MESA"));
  // Cambiar la vista cambia la página (y la vista repinta el valor).
  COMPROBAR(pagina_formato(juego_magic(), FilaMagic::Vista, uno, c, ES) !=
            pagina_formato(juego_magic(), FilaMagic::Vista, commander, c, ES));
  const ConfigPartida estandar = magic_estandar();
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Jugadores, estandar, c, ES).texto,
                  "2"));
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Vidas, estandar, c, ES).texto, "20"));
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Comandante, estandar, c, ES).texto,
                  "NO"));
  ConfigPartida e = commander;
  e.ajustes[MAGIC_VIDAS] = VIDAS_MAX;
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Vidas, e, c, ES).texto, "999"));

  // Las de valor no llevan círculos ni paleta, ni van en los colores de nadie.
  for (int f = 0; f < MAGIC_FORMATO_FILAS; f++) {
    const FilaFormato a = config_fila(juego_magic(), f);
    if (a == FilaMagic::GrupoJugadores) continue;
    const PaginaMenu p = pagina_formato(juego_magic(), a, commander, c, ES);
    COMPROBAR(p.circulos == 0 && !p.paleta && p.color == -1 && p.jugador == -1);
  }

  // JUGADORES (paso 62; antes, COLORES): sin valor de texto, un círculo por jugador con su
  // color de la config.
  const PaginaMenu colores = pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, commander, c, ES);
  COMPROBAR(colores.seccion == SeccionMenu::Formato && colores.icono == IconoMenu::Jugadores &&
            igual(colores.rotulo, "JUGADORES") && colores.detalle == DetallePagina::Circulos &&
            igual(colores.texto, ""));
  COMPROBAR(colores.color == -1 && colores.jugador == -1);   // en los de FORMATO
  COMPROBAR(colores.circulos == 4 && !colores.paleta);
  for (int j = 0; j < 4; j++) COMPROBAR(colores.circulo_color[j] == j);   // los de serie
  const char *const jn[] = {"J1", "J2", "J3", "J4"};
  for (int j = 0; j < 4; j++) COMPROBAR(igual(colores.circulo_rotulo[j], jn[j]));
  // Con 2 jugadores, 2 círculos (los que sobran, a 0); con otros colores, otra página.
  ConfigPartida dos = commander;
  dos.jugadores = 2;
  dos.colores[0] = 6;
  dos.colores[1] = 3;
  dos.colores[2] = 0;
  dos.colores[3] = 1;
  const PaginaMenu colores_dos = pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, dos, c, ES);
  COMPROBAR(colores_dos.circulos == 2);
  COMPROBAR(colores_dos.circulo_color[0] == 6 && colores_dos.circulo_color[1] == 3);
  COMPROBAR(colores_dos.circulo_color[2] == 0 && colores_dos.circulo_color[3] == 0);
  COMPROBAR(igual(colores_dos.circulo_rotulo[1], "J2"));
  COMPROBAR(igual(colores_dos.circulo_rotulo[2], "") && igual(colores_dos.circulo_rotulo[3], ""));
  COMPROBAR(colores_dos != colores);
  ConfigPartida tres = commander;
  tres.jugadores = 3;
  COMPROBAR(pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, tres, c, ES).circulos == 3);
  COMPROBAR(pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, tres, c, ES) != colores);
  // Con nombre (paso 62), la inicial en su círculo; sin él, "Jn".
  ConfigPartida con_nombres = commander;
  nombre_copiar(con_nombres.nombres[0], "ANA");
  nombre_copiar(con_nombres.nombres[2], "7 MARES");
  const PaginaMenu iniciales =
      pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, con_nombres, c, ES);
  COMPROBAR(igual(iniciales.circulo_rotulo[0], "A") && igual(iniciales.circulo_rotulo[1], "J2") &&
            igual(iniciales.circulo_rotulo[2], "7") && igual(iniciales.circulo_rotulo[3], "J4"));
  // CUÁNTOS: la página del número, con sus flechas, como la de JUGADORES de antes.
  const PaginaMenu cuantos = pagina_cuantos(juego_magic(), commander, c, ES);
  COMPROBAR(es_valor(cuantos, SeccionMenu::Formato, IconoMenu::Jugadores, "CUÁNTOS", "4"));
  COMPROBAR(cuantos.flecha_menos == FlechaGiro::Encendida &&
            cuantos.flecha_mas == FlechaGiro::Apagada);
  COMPROBAR(igual(pagina_cuantos(juego_magic(), commander, c, EN).rotulo, "HOW MANY"));
  // JUGADOR n (paso 64): su nombre de rótulo, si lo tiene, y su ficha (la inicial o "Jn"),
  // sin icono, con su color de subtítulo y sin flechas: lleva a otra (NOMBRE y COLOR).
  const PaginaMenu ana = pagina_jugador(0, con_nombres, Carrusel(5, 1), ES);
  COMPROBAR(igual(ana.rotulo, "ANA") && igual(ana.ficha, "A") && ana.icono == IconoMenu::Ninguno);
  COMPROBAR(ana.detalle == DetallePagina::Subtitulo && igual(ana.texto, "AZUL"));
  COMPROBAR(ana.flecha_menos == FlechaGiro::Ninguna && ana.flecha_mas == FlechaGiro::Ninguna);
  COMPROBAR(ana.jugador == 0 && ana.color == 0 && !ana.paleta && ana.opciones == 5);
  const PaginaMenu j2 = pagina_jugador(1, con_nombres, Carrusel(5, 2), ES);
  COMPROBAR(igual(j2.rotulo, "JUGADOR 2") && igual(j2.ficha, "J2"));
  COMPROBAR(igual(pagina_jugador(1, con_nombres, Carrusel(5, 2), EN).ficha, "P2"));
  // COLOR (dentro del jugador): "COLOR" de rótulo, se llame como se llame.
  COMPROBAR(igual(pagina_color_jugador(0, con_nombres, Carrusel(2, 1), ES).rotulo, "COLOR"));
  COMPROBAR(pagina_color_jugador(0, con_nombres, Carrusel(2, 1), ES).ficha[0] == '\0');

  // CONTADORES (paso 39): su icono y, en el subtítulo, el resumen de lo que hay dentro.
  const PaginaMenu cont = pagina_formato(juego_magic(), FilaMagic::Contadores, commander, c, ES);
  COMPROBAR(cont.icono == IconoMenu::Contadores && cont.detalle == DetallePagina::Subtitulo);
  COMPROBAR(igual(cont.rotulo, "CONTADORES") && igual(cont.texto, "40 / 2 ACTIVOS"));
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Contadores, commander, c, EN).texto,
                  "40 / 2 ACTIVE"));
  COMPROBAR(igual(pagina_formato(juego_magic(), FilaMagic::Contadores, e, c, ES).texto,
                  "999 / 2 ACTIVOS"));

  // TURNOS (paso 59): el reloj, SÍ/NO con flechas, como VENENO.
  const PaginaMenu tn = pagina_formato(juego_magic(), FilaMagic::Turnos, commander, c, ES);
  COMPROBAR(es_valor(tn, SeccionMenu::Formato, IconoMenu::Reloj, "TURNOS", "NO"));
  COMPROBAR(tn.flecha_menos == FlechaGiro::Apagada && tn.flecha_mas == FlechaGiro::Encendida);
  ConfigPartida con_turnos = commander;
  con_turnos.turnos = true;
  const PaginaMenu ts = pagina_formato(juego_magic(), FilaMagic::Turnos, con_turnos, c, EN);
  COMPROBAR(es_valor(ts, SeccionMenu::Formato, IconoMenu::Reloj, "TURNS", "YES"));
  COMPROBAR(ts.flecha_menos == FlechaGiro::Encendida && ts.flecha_mas == FlechaGiro::Apagada);

  // Los puntos: 4 (paso 62: sin COLORES), con la elegida (caben: MENU_OPCIONES_MAX es 9).
  COMPROBAR(MAGIC_FORMATO_FILAS == 5 && MAGIC_FORMATO_FILAS <= MENU_OPCIONES_MAX);   // con MODO (65)
  for (int sel = 0; sel < MAGIC_FORMATO_FILAS; sel++) {
    const PaginaMenu p = pagina_formato(juego_magic(), config_fila(juego_magic(), sel), commander,
                                        Carrusel(MAGIC_FORMATO_FILAS, sel), ES);
    COMPROBAR(p.opciones == MAGIC_FORMATO_FILAS);
    COMPROBAR(p.seleccion == sel);
    COMPROBAR(p.seccion == SeccionMenu::Formato);
  }
}

// JUGADOR n (paso 62; desde el 32, COLOR Jn): una página por jugador, en su color, con la
// fila de la paleta.
// Un contador con un icono del catálogo de la web (paso 44) lo lleva en su página de
// FORMATO: "skull" la calavera y "sun" el sol de BRILLO.
static void prueba_icono_catalogo() {
  const Carrusel c(MAGIC_FORMATO_FILAS, 0);
  const ConfigPartida commander = magic_commander();
  DefinicionJuego d = juego_magic();
  d.contadores[MAGIC_VIDAS].icono = "skull";
  d.contadores[MAGIC_VENENO].icono = "sun";
  COMPROBAR(es_valor(pagina_formato(d, FilaMagic::Vidas, commander, c, ES), SeccionMenu::Formato,
                     IconoMenu::Calavera, "VIDAS", "40"));
  COMPROBAR(es_valor(pagina_formato(d, FilaMagic::Veneno, commander, c, ES), SeccionMenu::Formato,
                     IconoMenu::Sol, "VENENO", "SÍ"));
}

// La ficha de cada jugador (paso 64): lo más ancho que puede llevar ("J4", "P4" o una inicial:
// A-Z o una cifra) cabe en su círculo con aire (la cuerda a media altura del texto), y el círculo,
// en el hueco del icono (96 px).
static void prueba_ficha_cabe() {
  COMPROBAR(2 * PAGINA_FICHA_R <= 96);
  int mas_ancho = std::max(fuente_ancho(montserrat_texto_40, "J4"), fuente_ancho(montserrat_texto_40, "P4"));
  for (char c = 'A'; c <= 'Z'; c++) {
    const char t[2] = {c, '\0'};
    mas_ancho = std::max(mas_ancho, fuente_ancho(montserrat_texto_40, t));
  }
  // Con 6 px de aire a cada lado dentro del diámetro.
  COMPROBAR(mas_ancho + 12 <= 2 * PAGINA_FICHA_R);
}

// COLOR (paso 64; en el 62, JUGADOR n; desde el 32, COLOR Jn), dentro de cada jugador, en su
// color, con la fila de la paleta.
static void prueba_color_jugador() {
  const Tema &t = tema_oscuro();
  const ConfigPartida commander = magic_commander();   // 4 jugadores, colores 0..3
  const char *const nombres[] = {"AZUL", "ROSA", "TURQUESA", "VIOLETA"};
  for (int j = 0; j < 4; j++) {
    const PaginaMenu p = pagina_color_jugador(j, commander, Carrusel(2, 1), ES);
    COMPROBAR(es_valor(p, SeccionMenu::Formato, IconoMenu::Paleta, "COLOR", nombres[j]));
    COMPROBAR(p.jugador == j && p.color == j);
    COMPROBAR(p.opciones == 2 && p.seleccion == 1);
    COMPROBAR(p.circulos == 0);
    COMPROBAR(p.paleta && p.paleta_actual == j);
    // Ocupados, los de los otros 3; el suyo no (es el actual) ni los libres.
    for (int i = 0; i < CONFIG_COLORES; i++) {
      COMPROBAR(p.paleta_ocupado[i] == (i < 4 && i != j));
    }
    // Toda la página en su color: fondo, anillo, icono y valor salen de pagina_colores().
    COMPROBAR(pagina_colores(t, p).acento == tema_color(t, j).acento);
    COMPROBAR(pagina_colores(t, p).fondo == tema_color(t, j).fondo);
  }

  // Con otros colores y 3 jugadores: el de J4 (que no juega) no cuenta como ocupado.
  ConfigPartida c = commander;
  c.jugadores = 3;
  const uint8_t colores[JUGADORES_MAX] = {5, 7, 2, 4};
  for (int j = 0; j < JUGADORES_MAX; j++) c.colores[j] = colores[j];
  const PaginaMenu p = pagina_color_jugador(1, c, Carrusel(2, 1), ES);
  COMPROBAR(igual(p.rotulo, "COLOR") && igual(p.texto, "FUCSIA"));
  COMPROBAR(p.jugador == 1 && p.color == 7 && p.paleta_actual == 7);
  for (int i = 0; i < CONFIG_COLORES; i++) {
    COMPROBAR(p.paleta_ocupado[i] == (i == 5 || i == 2));
  }
  COMPROBAR(pagina_colores(t, p).fondo == tema_color(t, 7).fondo);
  COMPROBAR(pagina_colores(t, p).acento == tema_color(t, 7).acento);

  // Otro color: otra página (la vista repinta).
  ConfigPartida otro = c;
  otro.colores[1] = 6;
  COMPROBAR(pagina_color_jugador(1, otro, Carrusel(3, 1), ES) != p);
  COMPROBAR(igual(pagina_color_jugador(1, otro, Carrusel(3, 1), ES).texto, "LIMA"));

  // Un jugador fuera de rango se acota a los que juegan; la config se normaliza.
  COMPROBAR(pagina_color_jugador(-1, c, Carrusel(3, 0), ES) ==
            pagina_color_jugador(0, c, Carrusel(3, 0), ES));
  COMPROBAR(pagina_color_jugador(3, c, Carrusel(3, 2), ES) ==
            pagina_color_jugador(2, c, Carrusel(3, 2), ES));
  ConfigPartida repetida = commander;
  repetida.colores[1] = 0;   // como J1, y ROSA (1) a J3: normalizada, J2 pasa al
  repetida.colores[2] = 1;   // primer libre, TURQUESA (2)
  const PaginaMenu r = pagina_color_jugador(1, repetida, Carrusel(4, 1), ES);
  COMPROBAR(r.color == 2 && igual(r.texto, "TURQUESA"));
}

static void prueba_ajustes() {
  const Carrusel c(AJUSTES_FILAS, 0);
  const AjustesPantalla defecto;
  // BRILLO es una barra de 5 (de 1 a 5): el de serie, 4, llena 4; el resto, valores.
  COMPROBAR(es_nivel(pagina_ajustes(AjustePantalla::Brillo, defecto, c, ES), SeccionMenu::Dispositivo,
                     IconoMenu::Sol, "BRILLO", 4, 5));
  COMPROBAR(igual(pagina_ajustes(AjustePantalla::Brillo, defecto, c, ES).texto, "4"));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Atenuar, defecto, c, ES),
                     SeccionMenu::Dispositivo, IconoMenu::Luna, "ATENUAR", "30 S"));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Apagar, defecto, c, ES), SeccionMenu::Dispositivo,
                     IconoMenu::Encendido, "APAGAR", "2 MIN"));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Bateria, defecto, c, ES),
                     SeccionMenu::Dispositivo, IconoMenu::Bateria, "BATERÍA", "SÍ"));
  // VIBRACIÓN (paso 82.1): un sí/no como BATERÍA, de serie SÍ, con su icono.
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Vibracion, defecto, c, ES),
                     SeccionMenu::Dispositivo, IconoMenu::Vibracion, "VIBRACIÓN", "SÍ"));
  {
    AjustesPantalla v;
    v.vibracion = false;
    const PaginaMenu pv = pagina_ajustes(AjustePantalla::Vibracion, v, c, ES);
    COMPROBAR(igual(pv.texto, "NO") && pv.detalle == DetallePagina::Valor);
    // En NO, la flecha de bajar en tope y la de subir libre (y al revés en SÍ).
    COMPROBAR(pv.flecha_menos != pagina_ajustes(AjustePantalla::Vibracion, defecto, c, ES).flecha_menos);
  }
  AjustesPantalla a;
  a.brillo = AJUSTES_BRILLO_MAX;
  a.atenuar = AJUSTES_ATENUAR_OPCIONES - 1;
  a.apagar = 3;
  a.bateria_porcentaje = false;
  COMPROBAR(igual(pagina_ajustes(AjustePantalla::Brillo, a, c, ES).texto, "5"));
  COMPROBAR(igual(pagina_ajustes(AjustePantalla::Atenuar, a, c, ES).texto, "NUNCA"));
  COMPROBAR(igual(pagina_ajustes(AjustePantalla::Apagar, a, c, ES).texto, "10 MIN"));
  COMPROBAR(igual(pagina_ajustes(AjustePantalla::Bateria, a, c, ES).texto, "NO"));
  COMPROBAR(pagina_ajustes(AjustePantalla::Atenuar, a, c, ES).detalle == DetallePagina::Valor);
  COMPROBAR(pagina_ajustes(AjustePantalla::Apagar, a, c, ES).detalle == DetallePagina::Valor);
  COMPROBAR(pagina_ajustes(AjustePantalla::Bateria, a, c, ES).detalle == DetallePagina::Valor);

  // La barra del BRILLO en el mínimo (un segmento lleno, nunca ninguno), en el máximo
  // (todos) y en medio; los niveles salen del rango, no de un 5 escrito a mano.
  constexpr int niveles = AJUSTES_BRILLO_MAX - AJUSTES_BRILLO_MIN + 1;
  COMPROBAR(niveles == 5);
  a.brillo = AJUSTES_BRILLO_MIN;
  COMPROBAR(es_nivel(pagina_ajustes(AjustePantalla::Brillo, a, c, ES), SeccionMenu::Dispositivo,
                     IconoMenu::Sol, "BRILLO", 1, niveles));
  a.brillo = AJUSTES_BRILLO_MAX;
  COMPROBAR(es_nivel(pagina_ajustes(AjustePantalla::Brillo, a, c, ES), SeccionMenu::Dispositivo,
                     IconoMenu::Sol, "BRILLO", niveles, niveles));
  a.brillo = 3;
  COMPROBAR(es_nivel(pagina_ajustes(AjustePantalla::Brillo, a, c, ES), SeccionMenu::Dispositivo,
                     IconoMenu::Sol, "BRILLO", 3, niveles));
  COMPROBAR(igual(pagina_ajustes(AjustePantalla::Brillo, a, c, ES).texto, "3"));
  // Fuera de rango, la barra se acota: ni vacía ni con más llenos de los que hay.
  a.brillo = AJUSTES_BRILLO_MIN - 1;
  COMPROBAR(pagina_ajustes(AjustePantalla::Brillo, a, c, ES).nivel == 1);
  a.brillo = AJUSTES_BRILLO_MAX + 7;
  COMPROBAR(pagina_ajustes(AjustePantalla::Brillo, a, c, ES).nivel == niveles);
  // Subir un nivel cambia la página (y la vista repinta la barra).
  AjustesPantalla b = defecto;
  b.brillo = defecto.brillo + 1;
  COMPROBAR(pagina_ajustes(AjustePantalla::Brillo, b, c, ES) !=
            pagina_ajustes(AjustePantalla::Brillo, defecto, c, ES));

  for (int sel = 0; sel < AJUSTES_FILAS; sel++) {
    const PaginaMenu p = pagina_ajustes(static_cast<AjustePantalla>(sel), defecto,
                                        Carrusel(AJUSTES_FILAS, sel), ES);
    COMPROBAR(p.opciones == AJUSTES_FILAS);
    COMPROBAR(p.seleccion == sel);
  }
  // VERSIÓN (paso 60.1): pagina_ajustes da la de pagina_version() sin
  // juego (la del gestor lleva el activo: prueba_pagina_version).
  COMPROBAR(pagina_ajustes(AjustePantalla::Version, defecto, c, ES) ==
            pagina_version(nullptr, 0, c, ES));
  COMPROBAR(pagina_ajustes(AjustePantalla::Version, defecto, c, EN) ==
            pagina_version("", 7, c, EN));
}

// VERSIÓN (paso 60.1): el icono Info, "VERSIÓN" y dos líneas, "ORBE <ORBE_VERSION>" y
// "MAGIC V2"; sin juego, solo la primera (y no sube). Sin flechas ni pista. Las líneas, en
// los dos idiomas, caben en los 280 px y por dentro del anillo (como SIN JUEGOS).
static void prueba_pagina_version() {
  const Carrusel c(AJUSTES_FILAS, AJUSTES_FILAS - 1);
  PaginaMenu p = pagina_version("MAGIC", 2, c, ES);
  COMPROBAR(p.seccion == SeccionMenu::Dispositivo && p.icono == IconoMenu::Info);
  COMPROBAR(p.jugador == -1 && p.color == -1);
  COMPROBAR(p.opciones == AJUSTES_FILAS && p.seleccion == AJUSTES_FILAS - 1);
  COMPROBAR(igual(p.rotulo, "VERSIÓN") && p.detalle == DetallePagina::Subtitulo);
  COMPROBAR(igual(p.texto, "ORBE " ORBE_VERSION) && igual(p.texto2, "MAGIC V2"));
  COMPROBAR(p.flecha_menos == FlechaGiro::Ninguna && p.flecha_mas == FlechaGiro::Ninguna);
  pagina_poner_pista(p);
  COMPROBAR(!p.pista);   // sin flechas, sin el arco "gira el borde"
  const PaginaMenu en = pagina_version("MAGIC", 2, c, EN);
  COMPROBAR(igual(en.rotulo, "VERSION") && igual(en.texto, "ORBE " ORBE_VERSION) &&
            igual(en.texto2, "MAGIC V2"));
  // Sin juego: una sola línea.
  for (const char *sin : {static_cast<const char *>(nullptr), ""}) {
    const PaginaMenu q = pagina_version(sin, 3, c, ES);
    COMPROBAR(igual(q.texto, "ORBE " ORBE_VERSION) && igual(q.texto2, ""));
  }
  // El nombre y la versión más largos que caben en los bytes: 10 bytes y un int.
  const PaginaMenu largo = pagina_version("WWWWWWWWWW", -2147483647 - 1, c, ES);
  COMPROBAR(igual(largo.texto2, "WWWWWWWWWW V-2147483648"));

  // Las medidas, como SIN JUEGOS (con texto2 sube PAGINA_DOS_LINEAS_SUBIR).
  const int subir = PAGINA_DOS_LINEAS_SUBIR;
  const double radio_max = 168 - 7;
  for (Idioma i : IDIOMAS_TODOS) {
    for (const PaginaMenu &v : {pagina_version("MAGIC", 2, c, i), pagina_version(nullptr, 0, c, i)}) {
      const int s = v.texto2[0] != '\0' ? subir : 0;
      const struct {
        const lv_font_t &fuente;
        const char *texto;
        double eje;
      } lineas[] = {
          {montserrat_texto_32, v.rotulo, 180.0 - (190 - s)},
          {montserrat_texto_24, v.texto, 180.0 - (232 - s)},
          {montserrat_texto_24, v.texto2, 180.0 - (232 + PAGINA_DETALLE_LINEA - s)},
      };
      for (const auto &l : lineas) {
        if (l.texto[0] == '\0') continue;
        const int ancho = fuente_ancho(l.fuente, l.texto);
        const double r = fuente_radio_tinta(l.fuente, l.texto, 280, l.eje);
        if (ancho <= 0 || ancho > 280 || r < 0 || r > radio_max) {
          std::printf("  VERSIÓN: \"%s\" %d px, tinta a %.1f px del centro\n", l.texto, ancho,
                      r);
          COMPROBAR(false);
        }
      }
    }
  }
}

// Los textos de las páginas se miden al momento con las fuentes que los pintan
// (medida_fuente, sobre los .c de src/terceros/montserrat; prueba_fuentes comprueba que
// miden lo mismo que las Montserrat integradas de LVGL): el rótulo en la 32, el subtítulo
// en la 24, el valor en la 40 y el "Jn" de los círculos de COLORES en la 14. Un texto
// cabe si la fuente tiene todos sus glifos (fuente_ancho da -1 si falta alguno, como una
// minúscula, o el UTF-8 no es válido) y no pasa de los 280 px (pagina_menu.h).
static constexpr int TEXTO_ANCHO_MAX = 280;

static bool s_cabe_texto(const lv_font_t &f, const char *texto) {
  const int px = fuente_ancho(f, texto);
  return px > 0 && px <= TEXTO_ANCHO_MAX;
}

// Lo que se deja entre la tinta del número y la del dado, en px.
static constexpr int DADO_NUMERO_MARGEN = 3;

// El rótulo y el detalle de p tienen todos sus glifos y caben en 280. Una barra de niveles
// no tiene texto que medir: cabe si no pasa de PAGINA_NIVELES_MAX (sus 204 px, en
// pagina_menu.h). Los círculos de COLORES, tampoco (no llevan texto de detalle): caben si
// hay de 2 a 4 y el "Jn" de cada uno (circulo_rotulo, "J1" o "P1"), en la Montserrat 14,
// cabe por dentro de su borde; los que sobran, sin texto.
// Además, ni el rótulo ni el texto se han recortado: snprintf corta a los bytes del búfer
// menos uno, así que uno que lo llena podría estar cortado (con tildes, paso 33, cada
// letra acentuada ocupa 2 bytes: "SALIR AL MENÚ", 15 de 16). Un corte a mitad de una
// letra deja UTF-8 inválido, que fuente_ancho tampoco acepta.
static bool s_cabe(const PaginaMenu &p) {
  // Con las flechas del valor (paso 53.5), el valor cabe entre ellas en su tope. Un
  // nombre de juego no hace falta: su etiqueta ya mide el hueco (PAGINA_NOMBRE_ANCHO) y
  // LVGL corta con "..." uno más ancho (decisión 9).
  if (p.flecha_menos != FlechaGiro::Ninguna && p.detalle == DetallePagina::Valor) {
    const int px = fuente_ancho(montserrat_texto_40, p.texto);
    if (px <= 0 || px > PAGINA_RUEDA_VALOR_MAX) return false;
  }
  if (std::strlen(p.rotulo) + 1 >= sizeof p.rotulo) return false;
  if (std::strlen(p.texto) + 1 >= sizeof p.texto) return false;
  // El rótulo, en su talla (Scrolls, fases 4 y 5: un nombre o un motivo largos bajan).
  const lv_font_t &f_rotulo = p.talla_rotulo == 14   ? montserrat_texto_14
                              : p.talla_rotulo == 20 ? montserrat_texto_20
                              : p.talla_rotulo == 24 ? montserrat_texto_24
                                                     : montserrat_texto_32;
  if (!s_cabe_texto(f_rotulo, p.rotulo)) return false;
  // El pie (la 24) y el aviso (la 14), si los hay.
  if (p.pie[0] != '\0' && !s_cabe_texto(montserrat_texto_24, p.pie)) return false;
  if (p.aviso[0] != '\0' && !s_cabe_texto(montserrat_texto_14, p.aviso)) return false;
  if (p.texto2[0] != '\0' && !s_cabe_texto(montserrat_texto_24, p.texto2)) return false;
  if (p.detalle == DetallePagina::Nivel) {
    return p.niveles >= 1 && p.niveles <= PAGINA_NIVELES_MAX && p.nivel >= 1 &&
           p.nivel <= p.niveles;
  }
  if (p.detalle == DetallePagina::Circulos) {
    if (p.texto[0] != '\0') return false;
    if (p.circulos < MESA_JUGADORES_MIN || p.circulos > JUGADORES_MAX) return false;
    for (int j = 0; j < JUGADORES_MAX; j++) {
      const char *jn = p.circulo_rotulo[j];
      if (std::strlen(jn) + 1 >= sizeof p.circulo_rotulo[j]) return false;   // recortado
      if (j >= p.circulos) {
        if (jn[0] != '\0') return false;   // los que sobran, sin texto
        continue;
      }
      const int ancho = fuente_ancho(montserrat_texto_14, jn);
      if (ancho <= 0 || ancho > 2 * (PAGINA_CIRCULO_R - PAGINA_CIRCULO_BORDE)) return false;
    }
    return true;
  }
  return s_cabe_texto(p.detalle == DetallePagina::Valor ? montserrat_texto_40
                                                        : montserrat_texto_24,
                      p.texto);
}

// El eje del dado en la línea de la etiqueta del número (de 120 de ancho y tan alta como
// la línea): POSE_DADO_EJE_SOBRE_BASE (14) px por encima de la línea base, donde lo dejaba
// la Montserrat 40 integrada (línea de 44 y base 8, centrada en el eje). La 40 de hoy
// (montserrat_texto_40) tiene los mismos glifos, la misma base y una línea de 45, y
// vista_tirada la sube 1 px para que la base quede ahí: con la tinta medida desde ese eje
// sale lo de antes (prueba_fuentes lo comprueba con las medidas de la integrada). Sin
// subirlo también cabría: "20" llegaría a 27,6 px (28, en el límite del D20) y "9", a
// 17,1 (18).

// Cada número que puede salir en cada dado (todos en la Montserrat 40) cabe en la
// etiqueta de 120 y en el disco libre del centro de su silueta (POSE_DADO_RADIO_LIBRE,
// el que mide el script): lo lejos que llega su tinta desde el eje (el centro del píxel
// más alejado, redondeado hacia arriba: una caja no sirve, sus esquinas, vacías en estas
// cifras redondas, no caben en el triángulo del D20) más lo que se aparta del eje
// (POSE_DADO_NUMERO_DY) más el margen no pasa del radio. "4" en el D4: 16 + 3 = 19 de
// 31; "6" en el D6: 17 + 3 = 20 de 31; "8" en el D8: 16 + 3 = 19 de 36; "10", "14" y
// "18" en el D10: 26 + 4 + 3 = 33 de 33; "10" en el D12: 26 + 3 = 29 de 36; "20" en el
// D20: 28 + 3 = 31 de 31.
static void prueba_numero_dado();

// BLUETOOTH (paso 77): el valor (la 40), el nombre (la 24) y CONECTADA (la 14) van uno debajo del
// otro en sitios fijos, sin pisarse, por encima de la batería (+142) y dentro del anillo.
static void prueba_bluetooth_sitios() {
  const int alto40 = fuente_alto(montserrat_texto_40);
  const int alto24 = fuente_alto(montserrat_texto_24);
  const int alto14 = fuente_alto(montserrat_texto_14);
  COMPROBAR(PAGINA_VALOR_ARRIBA + alto40 <= PAGINA_OK_ARRIBA);
  COMPROBAR(PAGINA_OK_ARRIBA + alto24 <= PAGINA_CASILLAS_AVISO_ARRIBA);
  COMPROBAR(PAGINA_CASILLAS_AVISO_ARRIBA + alto14 <= 142);
  // La esquina de abajo de CONECTADA (la 14, la más ancha en inglés) cae dentro del anillo (168).
  for (Idioma i : IDIOMAS_TODOS) {
    const double x = fuente_ancho(montserrat_texto_14, texto(Texto::BluetoothConectada, i)) / 2.0;
    COMPROBAR(std::sqrt(x * x + std::pow(PAGINA_CASILLAS_AVISO_ARRIBA + alto14, 2)) < 168);
    const double n = fuente_ancho(montserrat_texto_24, "ORBE-FFFF") / 2.0;
    COMPROBAR(std::sqrt(n * n + std::pow(PAGINA_OK_ARRIBA + alto24, 2)) < 168);
  }
}

static void prueba_numero_dado() {
  const lv_font_t &f = montserrat_texto_40;
  const double eje_y = fuente_alto(f) - fuente_base(f) - POSE_DADO_EJE_SOBRE_BASE;
  for (int i = 0; i < DADO_TIPOS; i++) {
    const TipoDado d = dado_tipo(i);
    const int dy = POSE_DADO_NUMERO_DY[i];
    const int libre = POSE_DADO_RADIO_LIBRE[i] - (dy < 0 ? -dy : dy) - DADO_NUMERO_MARGEN;
    for (int n = 1; n <= dado_caras(d); n++) {
      char texto[12];
      std::snprintf(texto, sizeof texto, "%d", n);
      const int ancho = fuente_ancho(f, texto);
      const int tinta = static_cast<int>(std::ceil(fuente_radio_tinta(f, texto, 120, eje_y)));
      COMPROBAR(ancho > 0 && ancho <= 120);
      COMPROBAR(tinta > 0 && tinta <= libre);
    }
  }
  // Los de la cuenta de arriba.
  COMPROBAR(std::ceil(fuente_radio_tinta(f, "20", 120, eje_y)) == 28);
  COMPROBAR(std::ceil(fuente_radio_tinta(f, "10", 120, eje_y)) == 26);
}

// Todas las páginas de todos los menús, en el idioma idioma: se llama con los dos.
static void prueba_anchos(Idioma idioma) {
  // Cada idioma con su Magic (paso 63: un juego está en un idioma); con la placa en el otro,
  // lo mide prueba_juegos_publicados.
  const DefinicionJuego &magic = idioma == Idioma::En ? juego_magic_en() : juego_magic();
  const Carrusel c(5, 0);
  const ConfigPartida commander = magic_commander();
  for (OpcionMenu o : {OpcionMenu::Continuar, OpcionMenu::NuevaPartida,
                       OpcionMenu::Herramientas, OpcionMenu::Formato,
                       OpcionMenu::Dispositivo}) {
    COMPROBAR(s_cabe(pagina_principal(magic, o, commander, c, idioma)));
  }
  COMPROBAR(s_cabe(pagina_herramientas(OpcionMenu::Moneda, TipoDado::D20, 4, c, idioma)));
  COMPROBAR(s_cabe(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 4, c, idioma)));
  for (int i = 0; i < DADO_TIPOS; i++) {
    for (int n = 1; n <= DADOS_MAX; n++) {   // "D20" o "4D20" (paso 74.2)
      COMPROBAR(s_cabe(pagina_herramientas(OpcionMenu::Dado, dado_tipo(i), 4, c, idioma, n)));
    }
  }
  // La pantalla de tirada (vista_tirada): el pie, en la Montserrat 24, deja en su línea
  // una cuerda de ~246 px dentro del anillo, y el título ("MONEDA"/"COIN"), ~215. Cabe
  // el lado de la moneda y el aviso de cada una (las últimas tiradas, paso 74.3, miden aparte).
  for (LadoMoneda l : {LadoMoneda::Cara, LadoMoneda::Cruz}) {
    const int px = fuente_ancho(montserrat_texto_24, moneda_rotulo(l, idioma));
    COMPROBAR(px > 0 && px <= 246);
    const TextosTirada t = moneda_textos(true, l, UltimasTiradas(), 0, idioma);
    const int titulo = fuente_ancho(montserrat_texto_24, t.titulo);
    COMPROBAR(titulo > 0 && titulo <= 215);
  }
  {
    const int px = fuente_ancho(montserrat_texto_24,
                                moneda_textos(false, LadoMoneda::Cara, UltimasTiradas(), 0, idioma).pie);
    COMPROBAR(px > 0 && px <= 246);
  }
  for (int i = 0; i < DADO_TIPOS; i++) {
    const TipoDado d = dado_tipo(i);
    const int px = fuente_ancho(montserrat_texto_24,
                                dado_textos(d, 1, nullptr, UltimasTiradas(), 0, idioma).pie);
    COMPROBAR(px > 0 && px <= 246);
  }
  for (OpcionMenu o : {OpcionMenu::Seguir, OpcionMenu::Reiniciar, OpcionMenu::SalirAlMenu,
                       OpcionMenu::Descartar}) {
    COMPROBAR(s_cabe(pagina_pausa(o, c, idioma)));
  }
  // El fin, con cada ganador y con empate.
  ResultadoPartida r;
  r.estado = EstadoPartida::Gana;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    r.ganador = j;
    for (OpcionMenu o : {OpcionMenu::Resultado, OpcionMenu::Reiniciar, OpcionMenu::Terminar,
                         OpcionMenu::Corregir}) {
      COMPROBAR(s_cabe(pagina_fin(o, r, s_cfg, c, idioma)));
    }
  }
  r.estado = EstadoPartida::Empate;
  r.ganador = -1;
  COMPROBAR(s_cabe(pagina_fin(OpcionMenu::Resultado, r, s_cfg, c, idioma)));

  // FORMATO, con los valores de siempre y con los más anchos.
  ConfigPartida largo = commander;
  largo.ajustes[MAGIC_VIDAS] = VIDAS_MAX;
  largo.ajustes[MAGIC_VENENO] = false;
  largo.ajustes[MAGIC_COMANDANTE] = false;
  for (int f = 0; f < MAGIC_FORMATO_FILAS; f++) {
    COMPROBAR(s_cabe(pagina_formato(magic, config_fila(magic, f), commander, c,
                                    idioma)));
    COMPROBAR(s_cabe(pagina_formato(magic, config_fila(magic, f), largo, c,
                                    idioma)));
  }
  // Dentro de CONTADORES, igual; el resumen, con los SÍ (YES) más anchos que los NO.
  for (int f = 0; f < MAGIC_CONTADORES_AJUSTE; f++) {
    const FilaFormato a = config_contador_fila(magic, f);
    COMPROBAR(s_cabe(pagina_formato(magic, a, commander, c, idioma)));
    COMPROBAR(s_cabe(pagina_formato(magic, a, largo, c, idioma)));
  }
  ConfigPartida resumen_ancho = commander;
  resumen_ancho.ajustes[MAGIC_VIDAS] = VIDAS_MAX;
  COMPROBAR(s_cabe(pagina_formato(magic, FilaMagic::Contadores, resumen_ancho, c, idioma)));
  // Con los CONTADORES_MAX, también: VIDAS y 5 activables.
  DefinicionJuego seis = magic;
  seis.n_contadores = CONTADORES_MAX;
  for (int k = 0; k < CONTADORES_MAX; k++) {
    if (k == MAGIC_VIDAS) continue;
    seis.contadores[k] = magic.contadores[MAGIC_VENENO];
    resumen_ancho.ajustes[k] = 1;
  }
  COMPROBAR(s_cabe(pagina_formato(seis, FilaMagic::Contadores, resumen_ancho, c, idioma)));
  // VISTA, con cada disposición.
  ConfigPartida vista = commander;
  for (int d = 0; d < DISPOSICIONES; d++) {
    vista.disposicion = static_cast<Disposicion>(d);
    COMPROBAR(s_cabe(pagina_formato(magic, FilaMagic::Vista, vista, c, idioma)));
  }
  // COLORES con 2, 3 y 4 jugadores, y COLOR Jn de cada uno con cada color.
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    ConfigPartida cc = commander;
    cc.jugadores = n;
    COMPROBAR(s_cabe(pagina_formato(magic, FilaMagic::GrupoJugadores, cc, c, idioma)));
  }
  for (int j = 0; j < JUGADORES_MAX; j++) {
    for (int color = 0; color < CONFIG_COLORES; color++) {
      ConfigPartida cc = commander;
      for (int k = 0; k < JUGADORES_MAX; k++) {
        cc.colores[k] = static_cast<uint8_t>(k == j ? color : 99);
      }
      cc = config_normalizada(magic, cc);   // los demás, a uno libre
      const PaginaMenu p = pagina_color_jugador(j, cc, Carrusel(4, j), idioma);
      COMPROBAR(p.color == color);
      COMPROBAR(s_cabe(p));
    }
  }
  // El subtítulo de NUEVA PARTIDA (paso 82.2): con modos, cada uno y PERSONALIZADO; sin ellos,
  // el resumen, del más ancho ("4 JUG / 999 VIDAS") al más corto.
  for (int m = 0; m < magic.n_presets; m++) {
    ConfigPartida cm = commander;
    config_poner_modo(magic, cm, m);
    COMPROBAR(s_cabe(pagina_principal(magic, OpcionMenu::NuevaPartida, cm, c, idioma)));
  }
  COMPROBAR(s_cabe(pagina_principal(magic, OpcionMenu::NuevaPartida, largo, c, idioma)));
  const DefinicionJuego magic_sin_modos = sin_modos(magic);
  COMPROBAR(s_cabe(pagina_principal(magic_sin_modos, OpcionMenu::NuevaPartida, largo, c, idioma)));
  largo.jugadores = MESA_JUGADORES_MIN;
  COMPROBAR(s_cabe(pagina_principal(magic_sin_modos, OpcionMenu::NuevaPartida, largo, c, idioma)));
  largo.ajustes[MAGIC_VIDAS] = 1;
  COMPROBAR(s_cabe(pagina_principal(magic_sin_modos, OpcionMenu::NuevaPartida, largo, c,
                                    idioma)));   // "2 JUG / 1 VIDA"
  // Las páginas de NUEVA PARTIDA (paso 82.2): MODO con cada modo y PERSONALIZADO, y JUGADORES
  // con cada número, con su aviso "TOCA: EMPEZAR" en la 14.
  const Carrusel dos(2, 0, false);
  for (int m = -1; m < magic.n_presets; m++) {
    ConfigPartida cm = commander;
    if (m >= 0) config_poner_modo(magic, cm, m);
    COMPROBAR(s_cabe(pagina_nueva_partida(magic, {TipoFilaFormato::Modo}, cm, dos, idioma)));
  }
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    ConfigPartida cn = commander;
    cn.jugadores = n;
    COMPROBAR(s_cabe(pagina_nueva_partida(magic, {TipoFilaFormato::Jugadores}, cn, dos, idioma)));
  }

  // DISPOSITIVO, con todas las opciones de cada uno.
  AjustesPantalla a;
  for (int b = AJUSTES_BRILLO_MIN; b <= AJUSTES_BRILLO_MAX; b++) {
    a.brillo = b;
    COMPROBAR(s_cabe(pagina_ajustes(AjustePantalla::Brillo, a, c, idioma)));
  }
  for (int i = 0; i < AJUSTES_ATENUAR_OPCIONES; i++) {
    a.atenuar = i;
    COMPROBAR(s_cabe(pagina_ajustes(AjustePantalla::Atenuar, a, c, idioma)));
  }
  for (int i = 0; i < AJUSTES_APAGAR_OPCIONES; i++) {
    a.apagar = i;
    COMPROBAR(s_cabe(pagina_ajustes(AjustePantalla::Apagar, a, c, idioma)));
  }
  for (bool si : {true, false}) {
    a.bateria_porcentaje = si;
    COMPROBAR(s_cabe(pagina_ajustes(AjustePantalla::Bateria, a, c, idioma)));
    // VIBRACIÓN (paso 82.1): el rótulo (con la Ó en la 32) y SÍ/YES o NO, en los dos idiomas.
    a.vibracion = si;
    COMPROBAR(s_cabe(pagina_ajustes(AjustePantalla::Vibracion, a, c, idioma)));
  }
  a.vibracion = true;
  // BLUETOOTH (paso 77), en SÍ y NO, con y sin CONECTADA: lo que cabe, y lo que va debajo.
  for (bool si : {true, false}) {
    for (bool conectada : {true, false}) {
      a.bluetooth = si;
      const PaginaMenu pb = pagina_ajustes(AjustePantalla::Bluetooth, a, c, idioma, "ORBE-FFFF", conectada);
      COMPROBAR(s_cabe(pb));
      COMPROBAR(pb.icono == (si && conectada ? IconoMenu::BluetoothConectada : IconoMenu::Bluetooth));
      COMPROBAR((pb.pie[0] != '\0') == si && (pb.aviso[0] != '\0') == (si && conectada));
      if (si) COMPROBAR(s_cabe_texto(montserrat_texto_24, pb.pie));
      if (si && conectada) COMPROBAR(s_cabe_texto(montserrat_texto_14, pb.aviso));
    }
  }
  a.bluetooth = false;
  // VERSIÓN (paso 60.1): el rótulo y "ORBE 0.60.1" (la línea del juego la mide
  // prueba_pagina_version).
  COMPROBAR(s_cabe(pagina_ajustes(AjustePantalla::Version, a, c, idioma)));
  // La pregunta de Bluetooth (paso 77): sus líneas y su sitio los mide prueba_conectar().
  {
    const PaginaMenu pc = pagina_conectar(idioma);
    COMPROBAR(s_cabe_texto(montserrat_texto_32, pc.rotulo));
  }
  COMPROBAR(s_cabe(pagina_version("MAGIC", 2, c, idioma)));
  // IDIOMA (paso 34.7), con cada idioma de valor: rótulo, endónimo y su bandera.
  for (int k = 0; k < IDIOMAS; k++) {
    a.idioma = static_cast<Idioma>(k);
    const PaginaMenu p = pagina_ajustes(AjustePantalla::Idioma, a, c, idioma);
    COMPROBAR(s_cabe(p));
    COMPROBAR(p.detalle == DetallePagina::Valor && igual(p.texto, idioma_nombre(a.idioma)));
    COMPROBAR(p.icono == icono_bandera(a.idioma));
    COMPROBAR(p.seccion == SeccionMenu::Dispositivo);
  }
}

// Las páginas en inglés (paso 34): los textos salen de la tabla de ui/textos, y lo
// demás (sección, icono, colores, puntos, círculos) es igual que en español.
static void prueba_ingles() {
  const Carrusel c(5, 0);
  const ConfigPartida cmdr = magic_commander();
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Continuar, cmdr, c, EN),
                      SeccionMenu::Continuar, IconoMenu::Play, "CONTINUE", "GAME IN PROGRESS"));
  // Con el Magic en inglés (paso 63: el nombre del contador es el del juego).
  // El juego (paso 84.3) y, con modos, el nombre del modo, en el idioma del juego; PERSONALIZADO,
  // en el de la placa.
  COMPROBAR(es_nueva(pagina_principal(sin_modos(juego_magic_en()), OpcionMenu::NuevaPartida, cmdr,
                                      c, EN),
                     "NEW GAME", "MAGIC", ""));
  COMPROBAR(es_nueva(pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, magic_estandar(),
                                      c, EN),
                     "NEW GAME", "MAGIC", "ESTANDAR"));
  COMPROBAR(es_nueva(pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, cmdr, c, EN),
                     "NEW GAME", "MAGIC", "CUSTOM"));
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Herramientas, cmdr, c, EN),
                      SeccionMenu::Herramientas, IconoMenu::D20, "TOOLS", "DICE AND DRAWS"));
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Formato, cmdr, c, EN),
                      SeccionMenu::Formato,
                      IconoMenu::Cartas, "FORMAT", "PLAYERS AND LIFE"));
  COMPROBAR(es_pagina(pagina_principal(juego_magic(), OpcionMenu::Dispositivo, cmdr, c, EN),
                      SeccionMenu::Dispositivo, IconoMenu::Deslizadores, "DEVICE",
                      "SCREEN & LANGUAGE"));
  COMPROBAR(es_pagina(pagina_herramientas(OpcionMenu::Dado, TipoDado::D12, 4, c, EN),
                      SeccionMenu::Herramientas, IconoMenu::D6, "DICE", "D12"));
  COMPROBAR(es_pagina(pagina_herramientas(OpcionMenu::Moneda, TipoDado::D20, 4, c, EN),
                      SeccionMenu::Herramientas, IconoMenu::Moneda, "COIN", "HEADS OR TAILS"));
  COMPROBAR(es_pagina(pagina_herramientas(OpcionMenu::Sorteo, TipoDado::D20, 4, c, EN),
                      SeccionMenu::Herramientas, IconoMenu::Ruleta, "WHO STARTS", "P1 TO P4"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Seguir, c, EN), SeccionMenu::Continuar,
                      IconoMenu::Play, "RESUME", "BACK TO THE GAME"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Reiniciar, c, EN), SeccionMenu::Continuar,
                      IconoMenu::Reiniciar, "RESTART", "START OVER"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::SalirAlMenu, c, EN), SeccionMenu::Continuar,
                      IconoMenu::Casa, "EXIT TO MENU", "GAME IS SAVED"));
  COMPROBAR(es_pagina(pagina_pausa(OpcionMenu::Descartar, c, EN), SeccionMenu::Continuar,
                      IconoMenu::Papelera, "DISCARD", "GAME IS DELETED"));

  // El fin: "PLAYER n" en los colores del ganador, y el empate.
  ResultadoPartida r;
  r.estado = EstadoPartida::Gana;
  const char *const jugadores[] = {"PLAYER 1", "PLAYER 2", "PLAYER 3", "PLAYER 4"};
  for (int j = 0; j < JUGADORES_MAX; j++) {
    r.ganador = j;
    COMPROBAR(es_fin(pagina_fin(OpcionMenu::Resultado, r, s_cfg, c, EN), jugadores[j],
                     IconoMenu::Corona, "WINS THE GAME", j));
    COMPROBAR(es_fin(pagina_fin(OpcionMenu::Terminar, r, s_cfg, c, EN), "FINISH",
                     IconoMenu::Casa, "BACK TO MENU", j));
    COMPROBAR(es_fin(pagina_fin(OpcionMenu::Corregir, r, s_cfg, c, EN), "CORRECT",
                     IconoMenu::Atras, "KEEP PLAYING", j));
  }
  r.estado = EstadoPartida::Empate;
  r.ganador = -1;
  COMPROBAR(es_fin(pagina_fin(OpcionMenu::Resultado, r, s_cfg, c, EN), "DRAW",
                   IconoMenu::Jugadores, "NO ONE STANDING", -1));

  // FORMATO, COLORES y COLOR Pn.
  const Carrusel f(MAGIC_FORMATO_FILAS, 0);
  COMPROBAR(es_valor(pagina_formato(juego_magic(), FilaMagic::Jugadores, cmdr, f, EN),
                     SeccionMenu::Formato,
                     IconoMenu::Jugadores, "PLAYERS", "4"));
  COMPROBAR(es_valor(pagina_formato(juego_magic_en(), FilaMagic::Veneno, cmdr, f, EN),
                     SeccionMenu::Formato,
                     IconoMenu::Gota, "POISON", "YES"));
  COMPROBAR(es_valor(pagina_formato(juego_magic(), FilaMagic::Vista, cmdr, f, EN),
                     SeccionMenu::Formato,
                     IconoMenu::Rejilla, "LAYOUT", "SPLIT"));
  const PaginaMenu colores = pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, cmdr, f, EN);
  COMPROBAR(igual(colores.rotulo, "PLAYERS") && colores.detalle == DetallePagina::Circulos);
  const char *const pn[] = {"P1", "P2", "P3", "P4"};
  for (int j = 0; j < JUGADORES_MAX; j++) {
    COMPROBAR(igual(colores.circulo_rotulo[j], pn[j]));
    COMPROBAR(colores.circulo_color[j] == j);
  }
  // Solo cambian los textos: el resto de la página es la misma que en español.
  PaginaMenu es = pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, cmdr, f, ES);
  std::snprintf(es.rotulo, sizeof es.rotulo, "%s", colores.rotulo);
  for (int j = 0; j < JUGADORES_MAX; j++) {
    std::snprintf(es.circulo_rotulo[j], sizeof es.circulo_rotulo[j], "%s", pn[j]);
  }
  COMPROBAR(es == colores);
  const char *const color_pn[] = {"PLAYER 1", "PLAYER 2", "PLAYER 3", "PLAYER 4"};
  const char *const nombres[] = {"BLUE", "PINK", "TURQUOISE", "VIOLET"};
  for (int j = 0; j < JUGADORES_MAX; j++) {
    const PaginaMenu p = pagina_color_jugador(j, cmdr, Carrusel(2, 1), EN);
    COMPROBAR(es_valor(p, SeccionMenu::Formato, IconoMenu::Paleta, "COLOR", nombres[j]));
    COMPROBAR(p.jugador == j && p.color == j && p.paleta && p.paleta_actual == j);
    // La página del jugador (paso 64), en inglés: "PLAYER n" y su color de subtítulo.
    const PaginaMenu q = pagina_jugador(j, cmdr, Carrusel(5, j + 1), EN);
    COMPROBAR(igual(q.rotulo, color_pn[j]) && igual(q.texto, nombres[j]));
  }

  // DISPOSITIVO.
  const Carrusel d(AJUSTES_FILAS, 0);
  AjustesPantalla a;
  COMPROBAR(es_nivel(pagina_ajustes(AjustePantalla::Brillo, a, d, EN), SeccionMenu::Dispositivo,
                     IconoMenu::Sol, "BRIGHTNESS", 4, 5));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Atenuar, a, d, EN), SeccionMenu::Dispositivo,
                     IconoMenu::Luna, "DIM", "30 S"));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Apagar, a, d, EN), SeccionMenu::Dispositivo,
                     IconoMenu::Encendido, "SLEEP", "2 MIN"));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Bateria, a, d, EN), SeccionMenu::Dispositivo,
                     IconoMenu::Bateria, "BATTERY", "YES"));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Vibracion, a, d, EN), SeccionMenu::Dispositivo,
                     IconoMenu::Vibracion, "VIBRATION", "YES"));
  a.atenuar = AJUSTES_ATENUAR_OPCIONES - 1;
  COMPROBAR(igual(pagina_ajustes(AjustePantalla::Atenuar, a, d, EN).texto, "NEVER"));
  // IDIOMA: "LANGUAGE" y el endónimo, con la bandera del valor.
  a.idioma = Idioma::Es;
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Idioma, a, d, EN), SeccionMenu::Dispositivo,
                     IconoMenu::BanderaEs, "LANGUAGE", "ESPAÑOL"));
  a.idioma = Idioma::En;
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Idioma, a, d, EN), SeccionMenu::Dispositivo,
                     IconoMenu::BanderaEn, "LANGUAGE", "ENGLISH"));
  COMPROBAR(es_valor(pagina_ajustes(AjustePantalla::Idioma, a, d, ES), SeccionMenu::Dispositivo,
                     IconoMenu::BanderaEn, "IDIOMA", "ENGLISH"));
  COMPROBAR(icono_bandera(static_cast<Idioma>(IDIOMAS)) == IconoMenu::BanderaEs);

  // Un idioma desconocido, como el español (el de serie).
  COMPROBAR(pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, cmdr, c,
                             static_cast<Idioma>(IDIOMAS)) ==
            pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, cmdr, c, ES));
}

// Los textos con tilde (paso 33), medidos con las fuentes que los pintan: la tilde no
// cambia el avance (Í, Ú como I, U), y ¿ suma lo suyo. Todos con sus glifos en la fuente.
static void prueba_anchos_tildes() {
  const Carrusel c(4, 0);
  COMPROBAR(fuente_ancho(montserrat_texto_32, menu_rotulo(OpcionMenu::SalirAlMenu, ES)) == 258);
  COMPROBAR(fuente_ancho(montserrat_texto_32, texto(Texto::Si, ES)) == 30);
  COMPROBAR(fuente_ancho(montserrat_texto_32, fila_ajustes_rotulo(AjustePantalla::Bateria, ES)) ==
            142);
  AjustesPantalla a;
  a.bateria_porcentaje = true;
  const PaginaMenu bateria = pagina_ajustes(AjustePantalla::Bateria, a, c, ES);
  COMPROBAR(igual(bateria.texto, "SÍ"));
  COMPROBAR(fuente_ancho(montserrat_texto_40, bateria.texto) == 37);
  // ¿ con su avance (el texto ya no sale en pantalla desde el paso 36: queda como muestra).
  COMPROBAR(fuente_ancho(montserrat_texto_24, "¿BORRAR PARTIDA?") == 249);
  // El subtítulo de DESCARTAR (paso 36), en los dos idiomas.
  COMPROBAR(fuente_ancho(montserrat_texto_24, pagina_pausa(OpcionMenu::Descartar, c, ES).texto) ==
            127);   // SE BORRA
  COMPROBAR(fuente_ancho(montserrat_texto_24, pagina_pausa(OpcionMenu::Descartar, c, EN).texto) ==
            226);   // GAME IS DELETED
  ResultadoPartida r;
  r.estado = EstadoPartida::Empate;
  const PaginaMenu terminar = pagina_fin(OpcionMenu::Terminar, r, s_cfg, c, ES);
  COMPROBAR(fuente_ancho(montserrat_texto_24, terminar.texto) == 222);   // VOLVER AL MENÚ
  const PaginaMenu dispositivo =
      pagina_principal(juego_magic(), OpcionMenu::Dispositivo, magic_commander(), c, ES);
  COMPROBAR(fuente_ancho(montserrat_texto_24, dispositivo.texto) == 254);   // PANTALLA E IDIOMA
  // IDIOMA (paso 34.7): la Ñ de "ESPAÑOL" en la 40 avanza lo mismo que la N.
  AjustesPantalla es;
  const PaginaMenu idioma = pagina_ajustes(AjustePantalla::Idioma, es, c, ES);
  COMPROBAR(igual(idioma.texto, "ESPAÑOL"));
  COMPROBAR(fuente_ancho(montserrat_texto_40, idioma.texto) == 199);
  COMPROBAR(fuente_ancho(montserrat_texto_40, "ESPANOL") == 199);
  // La 14 no tiene tildes ("Jn" y "VIDAS" no las llevan): una letra con tilde no se mide.
  COMPROBAR(fuente_ancho(montserrat_texto_14, "SÍ") == -1);
}

static void prueba_puntos_del_carrusel() {
  const ConfigPartida commander = magic_commander();
  for (int sel = 0; sel < 5; sel++) {
    const Carrusel c(5, sel);
    const PaginaMenu p = pagina_principal(juego_magic(), OpcionMenu::Herramientas, commander, c,
                                          ES);
    COMPROBAR(p.opciones == 5);
    COMPROBAR(p.seleccion == sel);
  }
  const PaginaMenu p = pagina_herramientas(OpcionMenu::Moneda, TipoDado::D20, 4, Carrusel(2, 1), ES);
  COMPROBAR(p.opciones == 2 && p.seleccion == 1);
}

static void prueba_comparar() {
  const Carrusel c(3, 1);
  const PaginaMenu a = pagina_principal(juego_magic(), OpcionMenu::NuevaPartida, magic_commander(),
                                        c, ES);
  PaginaMenu b = a;
  COMPROBAR(a == b);
  COMPROBAR(!(a != b));
  b.seleccion = 2;
  COMPROBAR(a != b);
  b = a;
  std::snprintf(b.texto, sizeof b.texto, "%s", "2 JUG / 20 VIDAS");
  COMPROBAR(a != b);
  b = a;
  b.icono = IconoMenu::Ninguno;
  COMPROBAR(a != b);
  b = a;
  b.jugador = 2;   // otros colores
  COMPROBAR(a != b);
  // Los círculos y la paleta (paso 32) también cuentan.
  b = a;
  b.circulos = 3;
  COMPROBAR(a != b);
  b = a;
  b.circulo_color[3] = 5;
  COMPROBAR(a != b);
  b = a;
  std::snprintf(b.circulo_rotulo[1], sizeof b.circulo_rotulo[1], "%s", "P2");   // paso 34
  COMPROBAR(a != b);
  b = a;
  b.paleta = true;
  COMPROBAR(a != b);
  b = a;
  b.paleta_actual = 2;
  COMPROBAR(a != b);
  b = a;
  b.paleta_ocupado[CONFIG_COLORES - 1] = true;
  COMPROBAR(a != b);
  b = a;
  std::snprintf(b.texto2, sizeof b.texto2, "%s", "ORBE");   // paso 48.6
  COMPROBAR(a != b);
  // Lo que hay tras el '\0' no cuenta: compara textos, no bytes.
  b = a;
  b.rotulo[sizeof b.rotulo - 1] = 'X';
  COMPROBAR(a == b);
  b = a;
  b.circulo_rotulo[2][PAGINA_CIRCULO_ROTULO_TAM - 1] = 'X';
  COMPROBAR(a == b);
}

// Comprueba la columna de n puntos con seleccion activa: simétrica respecto a la de la
// selección contraria, cada punto debajo del anterior sin solaparse (con su hueco
// exacto) y dentro de ±limite (bordes, no centros).
static void comprobar_columna(int n, int seleccion, int limite) {
  for (int i = 0; i < n; i++) {
    const int alto_i = i == seleccion ? PAGINA_PUNTO_ACTIVO : PAGINA_PUNTO;
    const int y = pagina_punto_y(i, n, seleccion);
    COMPROBAR(y == -pagina_punto_y(n - 1 - i, n, n - 1 - seleccion));
    COMPROBAR(y - alto_i / 2 >= -limite);
    COMPROBAR(y + alto_i / 2 <= limite);
    if (i > 0) {
      const int alto_antes = i - 1 == seleccion ? PAGINA_PUNTO_ACTIVO : PAGINA_PUNTO;
      const int y_antes = pagina_punto_y(i - 1, n, seleccion);
      COMPROBAR((y - alto_i / 2) - (y_antes + alto_antes / 2) == PAGINA_PUNTO_HUECO);
    }
  }
  // Los extremos tocan los bordes de la columna.
  const int alto_0 = seleccion == 0 ? PAGINA_PUNTO_ACTIVO : PAGINA_PUNTO;
  COMPROBAR(pagina_punto_y(0, n, seleccion) - alto_0 / 2 == -pagina_puntos_alto(n) / 2);
}

// Paso 84.1: la ventana de 5. Con 5 o menos, los mismos puntos de siempre; con más, 5 visibles,
// el elegido en el medio mientras puede, y el de un extremo con más detrás, pequeño y tenue.
static void prueba_puntos_ventana() {
  COMPROBAR(pagina_puntos_visibles(0) == 1);
  COMPROBAR(pagina_puntos_visibles(3) == 3);
  COMPROBAR(pagina_puntos_visibles(5) == 5);
  COMPROBAR(pagina_puntos_visibles(9) == 5);
  COMPROBAR(pagina_puntos_visibles(16) == 5);
  // Con 5 o menos: igual que antes (sitio, tamaño, opacidad) y ninguno de borde.
  for (int n = 1; n <= 5; n++) {
    for (int s = 0; s < n; s++) {
      COMPROBAR(pagina_puntos_primero(n, s) == 0);
      for (int j = 0; j < n; j++) {
        const PuntoColumna p = pagina_punto(j, n, s);
        COMPROBAR(p.indice == j);
        COMPROBAR(p.y == pagina_punto_y(j, n, s));
        COMPROBAR(p.activo == (j == s));
        COMPROBAR(!p.borde);
        COMPROBAR(p.ancho == PAGINA_PUNTO);
        COMPROBAR(p.alto == (j == s ? PAGINA_PUNTO_ACTIVO : PAGINA_PUNTO));
        COMPROBAR(pagina_punto_opa(p, 71) == (j == s ? 255 : 71));
      }
    }
  }
  // Con más: la ventana sigue a la elegida (en el medio salvo en los extremos).
  COMPROBAR(pagina_puntos_primero(9, 0) == 0);
  COMPROBAR(pagina_puntos_primero(9, 2) == 0);
  COMPROBAR(pagina_puntos_primero(9, 3) == 1);
  COMPROBAR(pagina_puntos_primero(9, 6) == 4);
  COMPROBAR(pagina_puntos_primero(9, 8) == 4);
  COMPROBAR(pagina_puntos_primero(16, 15) == 11);
  COMPROBAR(pagina_puntos_primero(9, 99) == 4);   // acotada
  for (int n = 6; n <= 16; n++) {
    for (int s = 0; s < n; s++) {
      const int primero = pagina_puntos_primero(n, s);
      int activos = 0;
      for (int j = 0; j < 5; j++) {
        const PuntoColumna p = pagina_punto(j, n, s);
        COMPROBAR(p.indice == primero + j);
        COMPROBAR(p.y == pagina_punto_y(j, 5, s - primero));   // dentro de la columna de 5
        if (p.activo) activos++;
        // De borde: solo un extremo con algo detrás, y nunca la elegida.
        const bool borde = (j == 0 && primero > 0) || (j == 4 && primero + 5 < n);
        COMPROBAR(p.borde == borde);
        COMPROBAR(!(p.borde && p.activo));
        if (p.borde) {
          COMPROBAR(p.ancho == PAGINA_PUNTO_BORDE && p.alto == PAGINA_PUNTO_BORDE);
          COMPROBAR(pagina_punto_opa(p, 71) == 42);   // 60 % de 71
        }
      }
      COMPROBAR(activos == 1);
      // En medio de la lista, la elegida va en el centro de la ventana.
      if (s >= 2 && s <= n - 3) COMPROBAR(s - primero == 2);
    }
  }
  // DISPOSITIVO (9) en la cuarta (VIBRACIÓN): de la 1 a la 5, los dos extremos de borde.
  COMPROBAR(pagina_punto(0, 9, 3).borde && pagina_punto(4, 9, 3).borde);
  // En la primera: arriba no hay nada detrás; abajo sí.
  COMPROBAR(!pagina_punto(0, 9, 0).borde && pagina_punto(4, 9, 0).borde);
  COMPROBAR(pagina_punto(0, 9, 0).y == -28);   // la píldora, arriba de la columna de 5
}

static void prueba_puntos_y() {
  COMPROBAR(pagina_puntos_alto(5) == 78);
  COMPROBAR(pagina_puntos_alto(8) == 120);
  COMPROBAR(pagina_puntos_alto(9) == 134);   // DISPOSITIVO desde VIBRACIÓN (paso 82.1)
  // La columna más alta (MENU_OPCIONES_MAX) cabe dentro del anillo (r interior 168): la esquina
  // redondeada de su punta (radio PAGINA_PUNTO / 2) queda por dentro. En enteros: el centro de esa
  // esquina, a menos de 168 - 4 del centro de la pantalla.
  {
    const int r = PAGINA_PUNTO / 2;
    const int x = PAGINA_PUNTOS_X + PAGINA_PUNTO / 2 - r;
    const int y = pagina_puntos_alto(MENU_OPCIONES_MAX) / 2 - r;
    COMPROBAR(x * x + y * y <= (168 - r) * (168 - r));
  }
  COMPROBAR(pagina_puntos_alto(1) == PAGINA_PUNTO_ACTIVO);
  for (int s = 0; s < 5; s++) comprobar_columna(5, s, 39);
  for (int s = 0; s < 8; s++) comprobar_columna(8, s, 60);
  for (int n = 1; n <= MENU_OPCIONES_MAX; n++) {
    for (int s = 0; s < n; s++) comprobar_columna(n, s, pagina_puntos_alto(n) / 2);
  }

  // Valores concretos con 5, la primera elegida: la píldora de -39 a -17 (centro -28),
  // y los demás cada 14 px a partir de -11 (el primero de -11 a -3, centro -7).
  COMPROBAR(pagina_punto_y(0, 5, 0) == -28);
  COMPROBAR(pagina_punto_y(1, 5, 0) == -7);
  COMPROBAR(pagina_punto_y(4, 5, 0) == 35);
  // Con 5 y la del medio elegida, la del medio queda en 0.
  COMPROBAR(pagina_punto_y(2, 5, 2) == 0);
  // Una sola opción: la píldora en el centro.
  COMPROBAR(pagina_punto_y(0, 1, 0) == 0);

  // Lo que está fuera de rango se acota.
  COMPROBAR(pagina_punto_y(-3, 5, 0) == pagina_punto_y(0, 5, 0));
  COMPROBAR(pagina_punto_y(9, 5, 0) == pagina_punto_y(4, 5, 0));
  COMPROBAR(pagina_punto_y(0, 5, 7) == pagina_punto_y(0, 5, 4));
  COMPROBAR(pagina_punto_y(0, 0, 0) == 0);
}

static void prueba_segmentos_x() {
  // Con 5: 36 de ancho y 6 de hueco, cada 42 y centrados en 0.
  const int esperado[] = {-84, -42, 0, 42, 84};
  for (int i = 0; i < 5; i++) COMPROBAR(pagina_segmento_x(i, 5) == esperado[i]);
  // La fila entera, de borde a borde, mide 204 (de -102 a +102).
  COMPROBAR(pagina_segmento_x(4, 5) + PAGINA_SEGMENTO_ANCHO / 2 == 102);
  COMPROBAR(pagina_segmento_x(0, 5) - PAGINA_SEGMENTO_ANCHO / 2 == -102);
  // Con menos se recentra: 1 en el centro; 2 en ±21; 4 en ±21 y ±63.
  COMPROBAR(pagina_segmento_x(0, 1) == 0);
  COMPROBAR(pagina_segmento_x(0, 2) == -21);
  COMPROBAR(pagina_segmento_x(1, 2) == 21);
  COMPROBAR(pagina_segmento_x(0, 4) == -63);
  COMPROBAR(pagina_segmento_x(3, 4) == 63);
  // Fuera de rango se acota.
  COMPROBAR(pagina_segmento_x(9, 5) == 84);
  COMPROBAR(pagina_segmento_x(-1, 5) == -84);
  COMPROBAR(pagina_segmento_x(0, 0) == 0);
  COMPROBAR(pagina_segmento_x(0, 99) == -84);
}

// Distancia del centro de la pantalla a la esquina más lejana de un círculo de radio r en
// (x, y): la de su centro más r.
static double s_lejos(int x, int y, int r) { return std::hypot(x, y) + r; }

// Los círculos de COLORES y la fila de la paleta: centrados, sin solaparse, dentro del
// anillo (r ≤ 168), lejos de la columna de puntos (x ≤ 140, como los textos) y por
// encima de la batería (MESA_BATERIA_ARRIBA, con 4 px de aire).
static void prueba_circulos_y_paleta() {
  // Círculos: con 4, -78, -26, 26 y 78; con 3, -52, 0 y 52; con 2, ±26.
  const int cuatro[] = {-78, -26, 26, 78};
  for (int i = 0; i < 4; i++) COMPROBAR(pagina_circulo_x(i, 4) == cuatro[i]);
  COMPROBAR(pagina_circulo_x(0, 3) == -52 && pagina_circulo_x(1, 3) == 0 &&
            pagina_circulo_x(2, 3) == 52);
  COMPROBAR(pagina_circulo_x(0, 2) == -26 && pagina_circulo_x(1, 2) == 26);
  COMPROBAR(pagina_circulo_x(0, 1) == 0);
  // Fuera de rango se acota.
  COMPROBAR(pagina_circulo_x(9, 4) == 78 && pagina_circulo_x(-1, 4) == -78);
  COMPROBAR(pagina_circulo_x(0, 0) == 0 && pagina_circulo_x(0, 99) == -78);
  for (int n = 1; n <= JUGADORES_MAX; n++) {
    for (int i = 0; i < n; i++) {
      const int x = pagina_circulo_x(i, n);
      COMPROBAR(x == -pagina_circulo_x(n - 1 - i, n));   // simétricos
      COMPROBAR(s_lejos(x, PAGINA_CIRCULOS_Y, PAGINA_CIRCULO_R) <= 168);
      COMPROBAR(x + PAGINA_CIRCULO_R <= 140 && x - PAGINA_CIRCULO_R >= -140);
      if (i > 0) {
        // Sin tocarse: 10 px de hueco.
        COMPROBAR(x - pagina_circulo_x(i - 1, n) - 2 * PAGINA_CIRCULO_R == 10);
      }
    }
  }
  COMPROBAR(PAGINA_CIRCULOS_Y + PAGINA_CIRCULO_R <= MESA_BATERIA_ARRIBA - 4);
  COMPROBAR(PAGINA_CIRCULO_BORDE < PAGINA_CIRCULO_R);

  // Paleta: de -70 a +70, cada 20.
  for (int i = 0; i < CONFIG_COLORES; i++) {
    const int x = pagina_paleta_x(i);
    COMPROBAR(x == (2 * i - 7) * 10);
    COMPROBAR(x == -pagina_paleta_x(CONFIG_COLORES - 1 - i));
    COMPROBAR(s_lejos(x, PAGINA_PALETA_Y, PAGINA_PALETA_R_ACTUAL) <= 168);
    if (i > 0) {
      // Ni el actual al lado de uno normal se tocan.
      COMPROBAR(x - pagina_paleta_x(i - 1) > PAGINA_PALETA_R_ACTUAL + PAGINA_PALETA_R);
    }
  }
  COMPROBAR(pagina_paleta_x(-1) == -70 && pagina_paleta_x(CONFIG_COLORES) == 70);
  COMPROBAR(PAGINA_PALETA_Y + PAGINA_PALETA_R_ACTUAL <= MESA_BATERIA_ARRIBA - 4);
  // Debajo del valor (Montserrat 40, que acaba en +94) y de los círculos.
  COMPROBAR(PAGINA_PALETA_Y - PAGINA_PALETA_R_ACTUAL >= 94);
  COMPROBAR(pagina_paleta_r(false, false) == PAGINA_PALETA_R);
  COMPROBAR(pagina_paleta_r(true, false) == PAGINA_PALETA_R_ACTUAL);
  COMPROBAR(pagina_paleta_r(false, true) == PAGINA_PALETA_R_OCUPADO);
  COMPROBAR(pagina_paleta_r(true, true) == PAGINA_PALETA_R_ACTUAL);   // gana el actual
  COMPROBAR(PAGINA_PALETA_R_OCUPADO < PAGINA_PALETA_R && PAGINA_PALETA_R < PAGINA_PALETA_R_ACTUAL);
}

// Los colores de los círculos y de los puntos de la paleta, del tema.
static void prueba_colores_circulos_y_paleta() {
  const Tema &t = tema_oscuro();
  for (int color = 0; color < CONFIG_COLORES; color++) {
    const ColoresCirculo cc = colores_circulo(t, color);
    COMPROBAR(cc.fondo == t.paleta[color].fondo);
    COMPROBAR(cc.borde == t.paleta[color].acento);
    COMPROBAR(cc.texto == t.paleta[color].acento);

    const ColoresPaleta normal = colores_paleta(t, color, false, false);
    COMPROBAR(normal.relleno == t.paleta[color].acento && normal.relleno_opa == 255);
    COMPROBAR(normal.borde_ancho == 0);
    const ColoresPaleta actual = colores_paleta(t, color, true, false);
    COMPROBAR(actual.relleno == t.paleta[color].acento && actual.relleno_opa == 255);
    COMPROBAR(actual.borde == t.texto && actual.borde_ancho == PAGINA_PALETA_BORDE_ACTUAL);
    const ColoresPaleta ocupado = colores_paleta(t, color, false, true);
    COMPROBAR(ocupado.relleno == t.paleta[color].acento);
    COMPROBAR(ocupado.relleno_opa == t.opa_punto_inactivo && ocupado.borde_ancho == 0);
  }
  // Fuera de rango, el primero (como tema_color()).
  COMPROBAR(colores_circulo(t, 99).fondo == t.paleta[0].fondo);
  COMPROBAR(colores_paleta(t, -1, false, false).relleno == t.paleta[0].acento);
}

// SIN JUEGOS (paso 48.6): la página, y que sus tres textos caben en los dos idiomas con
// las fuentes de verdad, con la página subida PAGINA_DOS_LINEAS_SUBIR (vista_pagina.cpp):
// de ancho, en los 280 de las etiquetas; y de radio, la tinta a 7 px o más por dentro del
// anillo (r = 168), como el detalle de las demás páginas (vista_pagina.cpp).
static void prueba_sin_juegos() {
  const PaginaMenu es = pagina_sin_juegos(ES);
  COMPROBAR(es.seccion == SeccionMenu::Neutro && es.icono == IconoMenu::Cartas);
  COMPROBAR(es.jugador == -1 && es.color == -1 && es.opciones == 1);
  COMPROBAR(igual(es.rotulo, "SIN JUEGOS") && es.detalle == DetallePagina::Subtitulo);
  COMPROBAR(igual(es.texto, "CONÉCTALA EN") && igual(es.texto2, "ORBE.DEIMIAN86.DEV"));
  const PaginaMenu en = pagina_sin_juegos(EN);
  COMPROBAR(igual(en.rotulo, "NO GAMES") && igual(en.texto, "CONNECT IT AT"));
  COMPROBAR(igual(en.texto2, "ORBE.DEIMIAN86.DEV"));
  // Las demás páginas no llevan segunda línea (no suben).
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Seguir, Carrusel(4, 0), ES).texto2, ""));

  // Las medidas de vista_pagina.cpp, desde arriba de la pantalla (centro en 180).
  COMPROBAR(PAGINA_DETALLE_LINEA == fuente_alto(montserrat_texto_24));
  const int subir = PAGINA_DOS_LINEAS_SUBIR;
  const double rotulo_eje = 180 - (190 - subir);
  const double linea1_eje = 180 - (232 - subir);
  const double linea2_eje = 180 - (232 + PAGINA_DETALLE_LINEA - subir);
  const double radio_max = 168 - 7;
  for (Idioma i : IDIOMAS_TODOS) {
    const PaginaMenu p = pagina_sin_juegos(i);
    const struct {
      const lv_font_t &fuente;
      const char *texto;
      double eje;
    } lineas[] = {
        {montserrat_texto_32, p.rotulo, rotulo_eje},
        {montserrat_texto_24, p.texto, linea1_eje},
        {montserrat_texto_24, p.texto2, linea2_eje},
    };
    for (const auto &l : lineas) {
      const int ancho = fuente_ancho(l.fuente, l.texto);
      const double r = fuente_radio_tinta(l.fuente, l.texto, 280, l.eje);
      if (ancho <= 0 || ancho > 280 || r < 0 || r > radio_max) {
        std::printf("  SIN JUEGOS: \"%s\" %d px, tinta a %.1f px del centro\n", l.texto,
                    ancho, r);
        COMPROBAR(false);
      }
    }
  }
  // Sin subir, la segunda línea pisaría el anillo: por eso sube.
  COMPROBAR(fuente_radio_tinta(montserrat_texto_24, "ORBE.DEIMIAN86.DEV", 280,
                               180 - (232 + PAGINA_DETALLE_LINEA)) > radio_max);
  // El icono (96 de lado, de y = 64 - subir), con su esquina lejos del anillo.
  const double x = 48, y = 180 - (64 - subir);
  COMPROBAR(std::sqrt(x * x + y * y) < radio_max);
}

// JUEGO (paso 48.8) y GUARDADO (paso 48.7): las dos páginas con el nombre de un juego, y
// que caben en los dos idiomas con el nombre más ancho que deja pasar la regla
// NombreJuego (10 "W", JUEGO_NOMBRE_MAX): de ancho, en los 280 de la etiqueta; y de
// radio, la tinta a 7 px o más por dentro del anillo, en la línea del detalle
// (vista_pagina.cpp).
static void prueba_juego_y_recibido() {
  const Carrusel c(MAGIC_FORMATO_FILAS + 1, 0);
  PaginaMenu p = pagina_juego("MAGIC", c, Carrusel(2, 0, false), ES);
  COMPROBAR(p.seccion == SeccionMenu::Formato && p.icono == IconoMenu::Cartas);
  COMPROBAR(igual(p.rotulo, "JUEGO") && p.detalle == DetallePagina::Nombre);
  COMPROBAR(igual(p.texto, "MAGIC") && p.opciones == MAGIC_FORMATO_FILAS + 1);
  COMPROBAR(p.seleccion == 0 && p.jugador == -1 && p.color == -1);
  COMPROBAR(igual(pagina_juego("MAGIC", c, Carrusel(2, 0, false), EN).rotulo, "GAME"));
  COMPROBAR(igual(pagina_juego(nullptr, c, Carrusel(2, 0, false), ES).texto, ""));

  // CAMBIANDO (paso 53.2): las flechas de CAMBIAR, en azul, con el nombre debajo, sin
  // puntos y con el tramo que gira; ninguna otra de estas gira.
  p = pagina_cambiando("CATAN", ES);
  COMPROBAR(p.seccion == SeccionMenu::Formato && p.icono == IconoMenu::Reiniciar);
  COMPROBAR(igual(p.rotulo, "CAMBIANDO") && p.detalle == DetallePagina::Nombre);
  COMPROBAR(igual(p.texto, "CATAN") && p.opciones == 1 && p.giro);
  COMPROBAR(igual(pagina_cambiando("CATAN", EN).rotulo, "SWITCHING"));
  COMPROBAR(igual(pagina_cambiando(nullptr, ES).texto, ""));
  COMPROBAR(!pagina_recibido("CATAN", ES).giro && !pagina_juego("CATAN", c, Carrusel(2, 0, false), ES).giro);
  {
    PaginaMenu quieta = p;
    quieta.giro = false;
    COMPROBAR(!(quieta == p));   // la vista lo enseña o lo oculta al cambiar
  }
  // El tramo: en 0, centrado arriba (240..300); una vuelta por PAGINA_GIRO_VUELTA_MS,
  // en el sentido de las agujas del reloj, siempre de 0 a 359.
  COMPROBAR(pagina_giro_inicio(0) == 270 - PAGINA_GIRO_TRAMO / 2);
  COMPROBAR(pagina_giro_inicio(PAGINA_GIRO_VUELTA_MS / 4) == (240 + 90) % 360);
  COMPROBAR(pagina_giro_inicio(PAGINA_GIRO_VUELTA_MS / 2) == (240 + 180) % 360);
  COMPROBAR(pagina_giro_inicio(PAGINA_GIRO_VUELTA_MS) == pagina_giro_inicio(0));
  COMPROBAR(pagina_giro_inicio(3 * PAGINA_GIRO_VUELTA_MS + 100) == pagina_giro_inicio(100));
  COMPROBAR(pagina_giro_inicio(0xFFFFFFFFu) >= 0 && pagina_giro_inicio(0xFFFFFFFFu) < 360);
  {
    int antes = pagina_giro_inicio(0);
    bool avanza = true, en_rango = true;
    for (uint32_t ms = 1; ms < PAGINA_GIRO_VUELTA_MS; ms++) {
      const int a = pagina_giro_inicio(ms);
      en_rango = en_rango && a >= 0 && a < 360;
      avanza = avanza && (a - antes + 360) % 360 <= 1;   // nunca hacia atrás ni a saltos
      antes = a;
    }
    COMPROBAR(avanza && en_rango);
  }

  p = pagina_recibido("CATAN", ES);
  COMPROBAR(p.seccion == SeccionMenu::Dispositivo && p.icono == IconoMenu::Cartas);
  COMPROBAR(igual(p.rotulo, "GUARDADO") && p.detalle == DetallePagina::Nombre);
  COMPROBAR(igual(p.texto, "CATAN") && p.opciones == 1 && p.texto2[0] == '\0');
  COMPROBAR(igual(pagina_recibido("CATAN", EN).rotulo, "SAVED"));
  // Se distinguen al comparar (la vista repinta al pasar de un detalle a otro).
  PaginaMenu valor = p;
  valor.detalle = DetallePagina::Subtitulo;
  COMPROBAR(!(valor == p));

  char ancho[JUEGO_NOMBRE_MAX + 1];
  std::memset(ancho, 'W', JUEGO_NOMBRE_MAX);
  ancho[JUEGO_NOMBRE_MAX] = '\0';
  const double radio_max = 168 - 7;
  for (Idioma i : IDIOMAS_TODOS) {
    for (const char *nombre : {"MAGIC", "CATAN", static_cast<const char *>(ancho)}) {
      const PaginaMenu paginas[] = {pagina_juego(nombre, c, Carrusel(2, 0, false), i),
                                    pagina_recibido(nombre, i),
                                    pagina_cambiando(nombre, i)};
      for (const PaginaMenu &q : paginas) {
        COMPROBAR(s_cabe(q));
        COMPROBAR(igual(q.texto, nombre));   // sin recortar
        const double r = fuente_radio_tinta(montserrat_texto_24, q.texto, 280, 180 - 232);
        const double r_rotulo =
            fuente_radio_tinta(montserrat_texto_32, q.rotulo, 280, 180 - 190);
        if (r < 0 || r > radio_max || r_rotulo < 0 || r_rotulo > radio_max) {
          std::printf("  \"%s\" / \"%s\": tinta a %.1f y %.1f px del centro\n", q.rotulo,
                      q.texto, r_rotulo, r);
          COMPROBAR(false);
        }
      }
    }
  }
}

// La pregunta de FORMATO › JUEGO (paso 53.2): sus campos con cada respuesta, y que cabe en
// los dos idiomas con el nombre más ancho (10 "W"), la página subida
// PAGINA_DOS_LINEAS_SUBIR: cada línea en los 280 de su etiqueta y con la tinta a 7 px o
// más por dentro del anillo; las líneas, una debajo de otra sin pisarse, y el aviso por
// encima de la batería.
static void prueba_pregunta() {
  const Carrusel tres(PAGINA_PREGUNTA_RESPUESTAS_MAX, 0, false);
  const Carrusel dos(2, 1, false);
  PaginaMenu p = pagina_pregunta(RespuestaJuego::Volver, "CATAN", false, tres, ES);
  COMPROBAR(p.seccion == SeccionMenu::Formato && p.icono == IconoMenu::Cartas);
  COMPROBAR(igual(p.rotulo, "JUEGO") && p.detalle == DetallePagina::Pregunta);
  COMPROBAR(igual(p.texto, "VOLVER") && igual(p.texto2, "CATAN") && p.aviso[0] == '\0');
  p = pagina_pregunta(RespuestaJuego::Volver, "CATAN", false, tres, EN);
  COMPROBAR(igual(p.texto, "BACK"));
  p = pagina_pregunta(RespuestaJuego::Volver, "CATAN", false, tres, ES);
  COMPROBAR(p.opciones == 3 && p.seleccion == 0 && p.jugador == -1 && p.color == -1);
  p = pagina_pregunta(RespuestaJuego::Cambiar, "CATAN", false, tres, ES);
  COMPROBAR(p.seccion == SeccionMenu::Formato && p.icono == IconoMenu::Reiniciar);
  COMPROBAR(igual(p.texto, "CAMBIAR") && p.aviso[0] == '\0');
  p = pagina_pregunta(RespuestaJuego::Cambiar, "CATAN", true, tres, EN);
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && igual(p.texto, "SWITCH"));
  COMPROBAR(igual(p.rotulo, "GAME") && igual(p.aviso, "GAME WILL BE LOST"));
  p = pagina_pregunta(RespuestaJuego::Borrar, "MAGIC", false, dos, EN);
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && p.icono == IconoMenu::Papelera);
  COMPROBAR(igual(p.texto, "DELETE") && p.opciones == 2 && p.seleccion == 1);
  COMPROBAR(igual(p.texto2, "MAGIC"));
  p = pagina_pregunta(RespuestaJuego::Borrar, nullptr, false, dos, ES);
  COMPROBAR(igual(p.texto2, "") && igual(p.texto, "BORRAR"));
  // El aviso cuenta al comparar (la vista lo repinta), y la respuesta también.
  COMPROBAR(!(pagina_pregunta(RespuestaJuego::Borrar, "MAGIC", true, dos, ES) ==
              pagina_pregunta(RespuestaJuego::Borrar, "MAGIC", false, dos, ES)));
  COMPROBAR(!(pagina_pregunta(RespuestaJuego::Volver, "MAGIC", false, tres, ES) ==
              pagina_pregunta(RespuestaJuego::Cambiar, "MAGIC", false, tres, ES)));

  // Las líneas, sin pisarse: el rótulo subido, el nombre, la respuesta y el aviso, y este
  // por encima de la batería.
  const int subir = PAGINA_DOS_LINEAS_SUBIR;
  const int rotulo_y = 190 - 180 - subir;
  COMPROBAR(rotulo_y + fuente_alto(montserrat_texto_32) <= PAGINA_PREGUNTA_NOMBRE_Y);
  COMPROBAR(PAGINA_PREGUNTA_NOMBRE_Y + fuente_alto(montserrat_texto_24) <=
            PAGINA_PREGUNTA_VALOR_Y);
  COMPROBAR(PAGINA_PREGUNTA_VALOR_Y + fuente_alto(montserrat_texto_40) <=
            PAGINA_PREGUNTA_AVISO_Y);
  COMPROBAR(PAGINA_PREGUNTA_AVISO_Y + fuente_alto(montserrat_texto_14) <=
            MESA_BATERIA_ARRIBA - 4);

  char ancho[JUEGO_NOMBRE_MAX + 1];
  std::memset(ancho, 'W', JUEGO_NOMBRE_MAX);
  ancho[JUEGO_NOMBRE_MAX] = '\0';
  const double radio_max = 168 - 7;
  for (Idioma i : IDIOMAS_TODOS) {
    for (RespuestaJuego q :
         {RespuestaJuego::Cambiar, RespuestaJuego::Borrar, RespuestaJuego::Volver}) {
      for (const Carrusel &c : {tres, dos}) {
        const PaginaMenu x = pagina_pregunta(q, ancho, true, c, i);
        COMPROBAR(igual(x.texto2, ancho));   // sin recortar
        const struct {
          const lv_font_t &fuente;
          const char *texto;
          int arriba;   // borde de arriba de la línea, desde el centro
        } lineas[] = {
            {montserrat_texto_32, x.rotulo, rotulo_y},
            {montserrat_texto_24, x.texto2, PAGINA_PREGUNTA_NOMBRE_Y},
            {montserrat_texto_40, x.texto, PAGINA_PREGUNTA_VALOR_Y},
            {montserrat_texto_14, x.aviso, PAGINA_PREGUNTA_AVISO_Y},
        };
        for (const auto &l : lineas) {
          const int px = fuente_ancho(l.fuente, l.texto);
          const double r = fuente_radio_tinta(l.fuente, l.texto, 280, -l.arriba);
          if (px <= 0 || px > 280 || r < 0 || r > radio_max) {
            std::printf("  pregunta: \"%s\" %d px, tinta a %.1f px del centro\n", l.texto,
                        px, r);
            COMPROBAR(false);
          }
        }
      }
    }
  }
}

// La confirmación del borrado (paso 53.2): otra Pregunta, con sus mismas líneas y su
// misma altura. Sus campos con NO y con SÍ, siempre la papelera, "BORRAR" y en coral, con
// la respuesta en forma de pregunta; y que cabe en los dos idiomas con el nombre más
// ancho (10 "W") y el aviso: cada línea en los 280 de su etiqueta y con la tinta a 7 px o
// más por dentro del anillo (las líneas sin pisarse y el aviso sobre la batería, ya en
// prueba_pregunta).
static void prueba_confirmacion() {
  const Carrusel no(PAGINA_CONFIRMACION_OPCIONES, 0, false);
  const Carrusel si(PAGINA_CONFIRMACION_OPCIONES, PAGINA_CONFIRMACION_SI, false);
  PaginaMenu p = pagina_confirmacion("CATAN", false, no, ES);
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && p.icono == IconoMenu::Papelera);
  COMPROBAR(igual(p.rotulo, "BORRAR") && p.detalle == DetallePagina::Pregunta);
  COMPROBAR(igual(p.texto2, "CATAN") && igual(p.texto, "¿NO?") && p.aviso[0] == '\0');
  COMPROBAR(p.opciones == 2 && p.seleccion == 0 && p.jugador == -1 && p.color == -1);
  p = pagina_confirmacion("CATAN", true, si, ES);
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && p.icono == IconoMenu::Papelera);
  COMPROBAR(igual(p.texto, "¿SÍ?") && p.seleccion == 1);
  COMPROBAR(igual(p.aviso, "SE PIERDE LA PARTIDA"));
  p = pagina_confirmacion("MAGIC", true, si, EN);
  COMPROBAR(igual(p.rotulo, "DELETE") && igual(p.texto, "YES?"));
  COMPROBAR(igual(p.aviso, "GAME WILL BE LOST"));
  COMPROBAR(igual(pagina_confirmacion("MAGIC", false, no, EN).texto, "NO?"));
  COMPROBAR(igual(pagina_confirmacion(nullptr, false, no, ES).texto2, ""));
  COMPROBAR(!(pagina_confirmacion("MAGIC", false, no, ES) ==
              pagina_confirmacion("MAGIC", false, si, ES)));

  const int rotulo_y = 190 - 180 - PAGINA_DOS_LINEAS_SUBIR;
  char ancho[JUEGO_NOMBRE_MAX + 1];
  std::memset(ancho, 'W', JUEGO_NOMBRE_MAX);
  ancho[JUEGO_NOMBRE_MAX] = '\0';
  const double radio_max = 168 - 7;
  for (Idioma i : IDIOMAS_TODOS) {
    for (const Carrusel &c : {no, si}) {
      const PaginaMenu x = pagina_confirmacion(ancho, true, c, i);
      COMPROBAR(igual(x.texto2, ancho));   // sin recortar
      const struct {
        const lv_font_t &fuente;
        const char *texto;
        int arriba;   // borde de arriba de la línea, desde el centro
      } lineas[] = {
          {montserrat_texto_32, x.rotulo, rotulo_y},
          {montserrat_texto_24, x.texto2, PAGINA_PREGUNTA_NOMBRE_Y},
          {montserrat_texto_40, x.texto, PAGINA_PREGUNTA_VALOR_Y},
          {montserrat_texto_14, x.aviso, PAGINA_PREGUNTA_AVISO_Y},
      };
      for (const auto &l : lineas) {
        const int px = fuente_ancho(l.fuente, l.texto);
        const double r = fuente_radio_tinta(l.fuente, l.texto, 280, -l.arriba);
        if (px <= 0 || px > 280 || r < 0 || r > radio_max) {
          std::printf("  confirmacion: \"%s\" %d px, tinta a %.1f px del centro\n",
                      l.texto, px, r);
          COMPROBAR(false);
        }
      }
    }
  }
}

// El fin por la meta (paso 49.3). Ganar por la meta da la misma página que quedar en pie
// (la corona, "JUGADOR n" y "GANA LA PARTIDA" en sus colores). El empate por la meta,
// "EMPATE" solo: sin subtítulo ni segunda línea (la página no sube: el rótulo queda en el
// sitio de las demás del fin, centrado en x como todos), y el rótulo cabe en los dos
// idiomas. Las demás páginas del fin, como en cualquier empate.
static void prueba_fin_meta() {
  const Carrusel c(4, 0);
  for (int j = 0; j < JUGADORES_MAX; j++) {
    ResultadoPartida en_pie;
    en_pie.estado = EstadoPartida::Gana;
    en_pie.ganador = j;
    ResultadoPartida meta = en_pie;
    meta.causa = CausaFin::Meta;
    for (OpcionMenu o : {OpcionMenu::Resultado, OpcionMenu::Reiniciar,
                         OpcionMenu::Terminar, OpcionMenu::Corregir}) {
      for (Idioma i : IDIOMAS_TODOS) {
        COMPROBAR(pagina_fin(o, meta, s_cfg, c, i) == pagina_fin(o, en_pie, s_cfg, c, i));
      }
    }
  }
  ResultadoPartida empate;
  empate.estado = EstadoPartida::Empate;
  empate.causa = CausaFin::Meta;
  const char *const rotulos[] = {"EMPATE", "DRAW"};
  int k = 0;
  for (Idioma i : IDIOMAS_TODOS) {
    const PaginaMenu p = pagina_fin(OpcionMenu::Resultado, empate, s_cfg, c, i);
    COMPROBAR(k < 2 && igual(p.rotulo, rotulos[k]));
    COMPROBAR(p.icono == IconoMenu::Jugadores && p.detalle == DetallePagina::Subtitulo);
    COMPROBAR(igual(p.texto, "") && igual(p.texto2, ""));
    COMPROBAR(p.seccion == SeccionMenu::Neutro && p.jugador == -1 && p.color == -1);
    COMPROBAR(s_cabe_texto(montserrat_texto_32, p.rotulo));
    COMPROBAR(std::strlen(p.rotulo) + 1 < sizeof p.rotulo);
    // Las demás, como en el empate de siempre.
    ResultadoPartida nadie;
    nadie.estado = EstadoPartida::Empate;
    for (OpcionMenu o :
         {OpcionMenu::Reiniciar, OpcionMenu::Terminar, OpcionMenu::Corregir}) {
      COMPROBAR(pagina_fin(o, empate, s_cfg, c, i) == pagina_fin(o, nadie, s_cfg, c, i));
    }
    // Y el de siempre (nadie en pie) sigue con su subtítulo.
    const PaginaMenu q = pagina_fin(OpcionMenu::Resultado, nadie, s_cfg, c, i);
    COMPROBAR(igual(q.rotulo, p.rotulo) && !igual(q.texto, "") && s_cabe(q));
    k++;
  }
}

// Las flechas ‹ › del valor (paso 53.5): en qué páginas van, cuándo se apagan (el tope,
// lo que diría la rueda en una copia) y dónde se pintan.
static bool s_flechas(const PaginaMenu &p, FlechaGiro menos, FlechaGiro mas) {
  return p.flecha_menos == menos && p.flecha_mas == mas;
}

static void prueba_flechas_giro() {
  constexpr FlechaGiro NO = FlechaGiro::Ninguna;
  constexpr FlechaGiro AP = FlechaGiro::Apagada;
  constexpr FlechaGiro EN_ = FlechaGiro::Encendida;
  const Carrusel c(5, 1);
  const DefinicionJuego &def = juego_magic();
  ConfigPartida cfg = magic_commander();   // 4 jugadores, 40 vidas, veneno y comandante sí
  // JUGADORES: con 4 (el máximo), la de sumar apagada; con 2, la de restar.
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Jugadores, cfg, c, ES), EN_, AP));
  cfg.jugadores = 3;
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Jugadores, cfg, c, ES), EN_, EN_));
  cfg.jugadores = MESA_JUGADORES_MIN;
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Jugadores, cfg, c, ES), AP, EN_));
  // Pedir la página no cambia la config (las cuentas van en copias).
  COMPROBAR(cfg.jugadores == MESA_JUGADORES_MIN);
  // Un contador: las vidas, en medio y en sus topes; un sí/no, por su lado.
  cfg = magic_commander();
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Vidas, cfg, c, ES), EN_, EN_));
  cfg.ajustes[MAGIC_VIDAS] = VIDAS_MAX;
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Vidas, cfg, c, ES), EN_, AP));
  cfg.ajustes[MAGIC_VIDAS] = 1;
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Vidas, cfg, c, ES), AP, EN_));
  cfg = magic_commander();
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Veneno, cfg, c, ES), EN_, AP));   // SÍ
  cfg.ajustes[MAGIC_VENENO] = 0;
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Veneno, cfg, c, ES), AP, EN_));   // NO
  // VISTA: la primera y la última disposición, en su tope.
  cfg = magic_commander();
  cfg.disposicion = static_cast<Disposicion>(0);
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Vista, cfg, c, ES), AP, EN_));
  cfg.disposicion = Disposicion::DosYDos;   // la última de las que valen con 4 (SOLO, solo con 1)
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Vista, cfg, c, ES), EN_, AP));
  // CONTADORES y COLORES llevan a otra pantalla: la rueda no hace nada, sin flechas.
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::Contadores, cfg, c, ES), NO, NO));
  COMPROBAR(s_flechas(pagina_formato(def, FilaMagic::GrupoJugadores, cfg, c, ES), NO, NO));
  // COLOR Jn: la paleta da la vuelta, siempre encendidas.
  for (int j = 0; j < JUGADORES_MAX; j++) {
    COMPROBAR(s_flechas(pagina_color_jugador(j, magic_commander(), Carrusel(4, j), ES), EN_,
                        EN_));
  }
  // JUEGO: las del carrusel de los juegos (con tope), en sus puntas; con uno, las dos.
  COMPROBAR(s_flechas(pagina_juego("MAGIC", c, Carrusel(3, 0, false), ES), AP, EN_));
  COMPROBAR(s_flechas(pagina_juego("MAGIC", c, Carrusel(3, 1, false), ES), EN_, EN_));
  COMPROBAR(s_flechas(pagina_juego("MAGIC", c, Carrusel(3, 2, false), ES), EN_, AP));
  COMPROBAR(s_flechas(pagina_juego("MAGIC", c, Carrusel(1, 0, false), ES), AP, AP));
  // DISPOSITIVO: todas, con su tope (los de serie: BRILLO 4 de 5, BATERÍA sí, ESPAÑOL).
  AjustesPantalla a;
  const Carrusel d(AJUSTES_FILAS, 0);
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Brillo, a, d, ES), EN_, EN_));
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Bateria, a, d, ES), EN_, AP));
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Idioma, a, d, ES), AP, EN_));
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Idioma, a, d, EN), AP, EN_));   // es el
  a.idioma = Idioma::En;                                                              // de a
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Idioma, a, d, ES), EN_, AP));
  a.brillo = AJUSTES_BRILLO_MAX;
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Brillo, a, d, ES), EN_, AP));
  a.brillo = AJUSTES_BRILLO_MIN;
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Brillo, a, d, ES), AP, EN_));
  // VERSIÓN (paso 60.1) no es un ajuste: sin flechas.
  COMPROBAR(s_flechas(pagina_ajustes(AjustePantalla::Version, a, d, ES), NO, NO));
  // Los menús, la pausa, el fin, las preguntas y GUARDADO: sin flechas.
  COMPROBAR(s_flechas(pagina_principal(def, OpcionMenu::NuevaPartida, cfg, c, ES), NO, NO));
  COMPROBAR(s_flechas(pagina_herramientas(OpcionMenu::Dado, TipoDado::D20, 4, c, ES), NO, NO));
  COMPROBAR(s_flechas(pagina_pausa(OpcionMenu::Seguir, c, ES), NO, NO));
  COMPROBAR(s_flechas(pagina_pregunta(RespuestaJuego::Cambiar, "MAGIC", false, c, ES), NO,
                      NO));
  COMPROBAR(s_flechas(pagina_confirmacion("MAGIC", false, c, ES), NO, NO));
  COMPROBAR(s_flechas(pagina_recibido("MAGIC", ES), NO, NO));
  COMPROBAR(s_flechas(pagina_cambiando("MAGIC", ES), NO, NO));
  // Sus colores, para pintar opacos (paso 53): el acento y sus mezclas con el fondo de la
  // página (en COLOR Jn, el de su color).
  {
    const Tema &t = tema_oscuro();
    const PaginaMenu q = pagina_color_jugador(1, magic_commander(), Carrusel(4, 1), ES);
    const ColoresSeccion cs = pagina_colores(t, q);
    const ColoresFlechas cf = pagina_colores_flechas(t, q);
    COMPROBAR(cf.encendida == cs.acento);
    COMPROBAR(cf.apagada == tema_mezcla(cs.acento, cs.fondo, t.opa_punto_inactivo));
    COMPROBAR(cf.pista == tema_mezcla(cs.acento, cs.fondo, t.opa_secundario));
    COMPROBAR(cf.apagada != cf.encendida && cf.pista != cf.apagada);
  }
  // Cambian la página: dos que solo difieren en una flecha no son iguales (se repinta).
  PaginaMenu x = pagina_ajustes(AjustePantalla::Brillo, a, d, ES);
  PaginaMenu y = x;
  y.flecha_mas = FlechaGiro::Apagada;
  COMPROBAR(!(x == y));

  // Dónde van: en medio de la tinta de las mayúsculas del valor (la 40, desde
  // PAGINA_VALOR_ARRIBA) y del nombre (la 24, desde PAGINA_DETALLE_ARRIBA), a 1 px.
  COMPROBAR(pagina_rueda_y(DetallePagina::Valor) == PAGINA_RUEDA_Y_VALOR);
  COMPROBAR(pagina_rueda_y(DetallePagina::Nombre) == PAGINA_RUEDA_Y_NOMBRE);
  COMPROBAR(pagina_rueda_y(DetallePagina::Nivel) == PAGINA_SEGMENTOS_Y);
  const TintaFuente v = fuente_tinta(montserrat_texto_40, "JUGADORES");
  const TintaFuente n = fuente_tinta(montserrat_texto_24, "MAGIC");
  COMPROBAR(v.hay && n.hay);
  const double cv = PAGINA_VALOR_ARRIBA + (v.arriba + v.abajo) / 2.0;
  const double cn = PAGINA_DETALLE_ARRIBA + (n.arriba + n.abajo) / 2.0;
  COMPROBAR(std::fabs(cv - PAGINA_RUEDA_Y_VALOR) <= 1.0);
  COMPROBAR(std::fabs(cn - PAGINA_RUEDA_Y_NOMBRE) <= 1.0);
  // La punta de fuera (con su trazo), en el tope (lo más lejos que van), por dentro del
  // anillo (168) con 3 px de aire, y a la izquierda de la columna de puntos; por arriba,
  // por debajo de la barra de niveles no hace falta: van a los lados.
  const int fuera_x = PAGINA_RUEDA_X + PAGINA_RUEDA_FONDO / 2 + PAGINA_RUEDA_TRAZO / 2;
  for (DetallePagina det : {DetallePagina::Valor, DetallePagina::Nombre, DetallePagina::Nivel}) {
    const int abajo = pagina_rueda_y(det) + PAGINA_RUEDA_ALTO / 2 + PAGINA_RUEDA_TRAZO / 2;
    COMPROBAR(std::hypot(fuera_x, abajo) <= 168 - 3);
    COMPROBAR(abajo <= MESA_BATERIA_ARRIBA);
  }
  COMPROBAR(fuera_x < PAGINA_PUNTOS_X - PAGINA_PUNTO / 2);
  // "TURQUOISE", el valor más ancho con flechas, cabe; "TWO BY TWO" no cabía.
  COMPROBAR(fuente_ancho(montserrat_texto_40, "TURQUOISE") <= PAGINA_RUEDA_VALOR_MAX);
  COMPROBAR(fuente_ancho(montserrat_texto_40, "TWO BY TWO") > PAGINA_RUEDA_VALOR_MAX);
  std::printf("prueba_pagina_menu: flechas hasta x = %d, punta a %.1f px del centro\n",
              PAGINA_RUEDA_X,
              std::hypot(fuera_x, PAGINA_RUEDA_Y_VALOR + PAGINA_RUEDA_ALTO / 2 +
                                      PAGINA_RUEDA_TRAZO / 2));
}

// Lo que va del borde de un texto de ancho px, centrado como lo centra LVGL en una
// etiqueta de 280 ((280 - px) / 2 hacia abajo), al trazo de la flecha de cada lado
// (retoque del 53.5). En x desde el centro de la pantalla.
struct AireFlechas {
  int izquierda = 0, derecha = 0;
};
static AireFlechas s_aire_flechas(int px) {
  const int x = pagina_rueda_x(px);
  const int texto_izq = (280 - px) / 2 - 140;
  const int texto_der = texto_izq + px;
  const int trazo = PAGINA_RUEDA_FONDO / 2 + PAGINA_RUEDA_TRAZO / 2;   // del centro, 7
  AireFlechas a;
  a.izquierda = texto_izq - (-x + trazo);
  a.derecha = (x - trazo) - texto_der;
  return a;
}

// Las flechas siguen al texto (retoque del 53.5): a PAGINA_RUEDA_HUECO de su borde, a los
// dos lados por igual, y como mucho en PAGINA_RUEDA_X (el tope, donde iban fijas).
static void prueba_flechas_x() {
  const int trazo = PAGINA_RUEDA_FONDO / 2 + PAGINA_RUEDA_TRAZO / 2;
  // Sin texto (o un ancho sin sentido), pegadas al centro con el hueco.
  COMPROBAR(pagina_rueda_x(0) == PAGINA_RUEDA_HUECO + trazo);
  COMPROBAR(pagina_rueda_x(-5) == pagina_rueda_x(0));
  // Pequeños y medios: el hueco justo (el ancho impar redondea hacia arriba).
  COMPROBAR(pagina_rueda_x(40) == 20 + PAGINA_RUEDA_HUECO + trazo);
  COMPROBAR(pagina_rueda_x(41) == 21 + PAGINA_RUEDA_HUECO + trazo);
  COMPROBAR(pagina_rueda_x(150) == 75 + PAGINA_RUEDA_HUECO + trazo);
  // El último que lleva el hueco entero y, desde ahí, el tope.
  const int hasta = 2 * (PAGINA_RUEDA_X - PAGINA_RUEDA_HUECO - trazo);   // 222
  COMPROBAR(pagina_rueda_x(hasta) == PAGINA_RUEDA_X);
  COMPROBAR(pagina_rueda_x(hasta - 2) == PAGINA_RUEDA_X - 1);
  COMPROBAR(pagina_rueda_x(PAGINA_RUEDA_VALOR_MAX) == PAGINA_RUEDA_X);
  COMPROBAR(pagina_rueda_x(1000) == PAGINA_RUEDA_X);
  // De 0 a 400 px: nunca más allá del tope, nunca se acercan al abrirse el texto, y a los
  // dos lados el mismo hueco (o 1 px más a la derecha, con un ancho impar), al menos
  // PAGINA_RUEDA_HUECO mientras no llegan al tope y al menos 2 hasta
  // PAGINA_RUEDA_VALOR_MAX.
  int antes = 0;
  for (int px = 0; px <= 400; px++) {
    const int x = pagina_rueda_x(px);
    COMPROBAR(x > 0 && x <= PAGINA_RUEDA_X);
    COMPROBAR(x >= antes);
    antes = x;
    if (px > PAGINA_RUEDA_VALOR_MAX) continue;
    const AireFlechas a = s_aire_flechas(px);
    COMPROBAR(a.derecha >= a.izquierda && a.derecha - a.izquierda <= 1);
    COMPROBAR(a.izquierda >= (x < PAGINA_RUEDA_X ? PAGINA_RUEDA_HUECO : 2));
  }
  // Con textos de verdad, medidos con las tablas de las fuentes: los valores en la 40 y los
  // nombres de juego en la 24 (cortado con "...", la etiqueta: PAGINA_NOMBRE_ANCHO).
  struct Caso {
    const lv_font_t *fuente;
    const char *texto;
  };
  const Caso casos[] = {
      {&montserrat_texto_40, "4"},         {&montserrat_texto_40, "SÍ"},
      {&montserrat_texto_40, "999"},       {&montserrat_texto_40, "FRENTE"},
      {&montserrat_texto_40, "TURQUOISE"}, {&montserrat_texto_40, "2 BY 2"},
      {&montserrat_texto_24, "MAGIC"},     {&montserrat_texto_24, "WWWWWWWWWW"},
  };
  for (const Caso &k : casos) {
    int px = fuente_ancho(*k.fuente, k.texto);
    COMPROBAR(px > 0);
    if (k.fuente == &montserrat_texto_24 && px > PAGINA_NOMBRE_ANCHO) px = PAGINA_NOMBRE_ANCHO;
    const int x = pagina_rueda_x(px);
    const AireFlechas a = s_aire_flechas(px);
    COMPROBAR(a.izquierda >= (x < PAGINA_RUEDA_X ? PAGINA_RUEDA_HUECO : 2));
    COMPROBAR(a.derecha >= a.izquierda);
    std::printf("prueba_pagina_menu: \"%s\" %d px, flechas en x = ±%d (aire %d/%d)\n",
                k.texto, px, x, a.izquierda, a.derecha);
  }
  // Los cortos, con el hueco entero; los anchos, en el tope.
  COMPROBAR(pagina_rueda_x(fuente_ancho(montserrat_texto_40, "4")) < PAGINA_RUEDA_X);
  COMPROBAR(pagina_rueda_x(fuente_ancho(montserrat_texto_40, "FRENTE")) < PAGINA_RUEDA_X);
  COMPROBAR(pagina_rueda_x(fuente_ancho(montserrat_texto_40, "TURQUOISE")) == PAGINA_RUEDA_X);
  // La barra del BRILLO (5 segmentos, 204 px), con el hueco entero.
  const int barra =
      2 * pagina_segmento_x(PAGINA_NIVELES_MAX - 1, PAGINA_NIVELES_MAX) + PAGINA_SEGMENTO_ANCHO;
  COMPROBAR(barra == 204);
  COMPROBAR(s_aire_flechas(barra).izquierda == PAGINA_RUEDA_HUECO);
}

// La pista "gira el borde" (paso 53.7): en las páginas con flechas, siempre (paso 60.1); sus
// puntas, en los extremos del arco, por dentro del anillo y por encima del icono.
static void prueba_pista_giro() {
  const Carrusel c(5, 1);
  PaginaMenu p = pagina_formato(juego_magic(), FilaMagic::Jugadores, magic_commander(), c, ES);
  COMPROBAR(!p.pista);   // las pagina_*() no la ponen
  PaginaMenu sin = p;
  pagina_poner_pista(p);
  COMPROBAR(p.pista);
  COMPROBAR(!(sin == p));   // la pista cuenta para repintar
  pagina_poner_pista(p);
  COMPROBAR(p.pista);       // ponerla dos veces no cambia nada
  // Sin flechas, nunca.
  PaginaMenu menu = pagina_principal(juego_magic(), OpcionMenu::Formato, magic_commander(), c, ES);
  pagina_poner_pista(menu);
  COMPROBAR(!menu.pista);
  PaginaMenu colores =
      pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, magic_commander(), c, ES);
  pagina_poner_pista(colores);
  COMPROBAR(!colores.pista);
  // Con una flecha apagada (el tope), sí: el gesto es el mismo.
  ConfigPartida dos = magic_commander();
  dos.jugadores = MESA_JUGADORES_MIN;
  PaginaMenu tope = pagina_formato(juego_magic(), FilaMagic::Jugadores, dos, c, ES);
  pagina_poner_pista(tope);
  COMPROBAR(tope.pista && tope.flecha_menos == FlechaGiro::Apagada);

  // Las puntas: el extremo, en el arco; las alas, a PAGINA_PISTA_ALA de él; simétricas.
  constexpr double GRADO = 3.14159265358979323846 / 180.0;
  PuntoPista izq[3], der[3];
  pagina_pista_punta(0, izq);
  pagina_pista_punta(1, der);
  COMPROBAR(std::abs(izq[1].x - std::lround(PAGINA_PISTA_R * std::cos(PAGINA_PISTA_INICIO * GRADO))) == 0);
  COMPROBAR(std::abs(izq[1].y - std::lround(PAGINA_PISTA_R * std::sin(PAGINA_PISTA_INICIO * GRADO))) == 0);
  for (int k = 0; k < 3; k++) {
    COMPROBAR(der[k].x == -izq[2 - k].x || der[k].x == -izq[k].x);
    COMPROBAR(der[k].y == izq[2 - k].y || der[k].y == izq[k].y);
  }
  for (int k : {0, 2}) {
    const double largo = std::hypot(izq[k].x - izq[1].x, izq[k].y - izq[1].y);
    COMPROBAR(std::fabs(largo - PAGINA_PISTA_ALA) <= 1.0);
  }
  // Todo por dentro del anillo (168) con unos 20 px de aire (el arco, 22,5; el ala de fuera,
  // redondeada al px y con su trazo, llega a r = 149: 19) y por encima del icono (y = -116,
  // la página sin subir: las que llevan flechas no suben, abajo), con 6 (rediseño del
  // 53.7, opción A: arco corto y más adentro).
  double r_max = PAGINA_PISTA_R + PAGINA_PISTA_TRAZO / 2.0;
  int y_max = -1000;
  for (const PuntoPista *punta : {izq, der}) {
    for (int k = 0; k < 3; k++) {
      r_max = std::max(r_max, std::hypot(punta[k].x, punta[k].y) + PAGINA_PISTA_TRAZO / 2.0);
      y_max = std::max(y_max, punta[k].y + (PAGINA_PISTA_TRAZO + 1) / 2);
    }
  }
  COMPROBAR(r_max <= 168 - 18.5);   // 149,0: 19 px
  COMPROBAR(y_max <= -116 - 6);
  // Las páginas con flechas (con pista) no suben: el icono empieza en -116 en todas. Sube
  // la que lleva texto2 o es una Pregunta (vista_pagina, s_subir()).
  AjustesPantalla a;
  const Carrusel d(AJUSTES_FILAS, 0);
  std::vector<PaginaMenu> con_flechas;
  for (int f = 0; f < AJUSTES_FILAS; f++) {
    if (static_cast<AjustePantalla>(f) == AjustePantalla::Version) continue;   // sin flechas
    if (static_cast<AjustePantalla>(f) == AjustePantalla::Impresora) continue;   // tampoco
    con_flechas.push_back(pagina_ajustes(static_cast<AjustePantalla>(f), a, d, ES));
  }
  for (FilaFormato f : {FilaMagic::Jugadores, FilaMagic::Vidas, FilaMagic::Veneno,
                        FilaMagic::Vista}) {
    con_flechas.push_back(pagina_formato(juego_magic(), f, magic_commander(), c, ES));
  }
  for (int j = 0; j < JUGADORES_MAX; j++) {
    con_flechas.push_back(pagina_color_jugador(j, magic_commander(), Carrusel(4, j), ES));
  }
  con_flechas.push_back(pagina_juego("MAGIC", c, Carrusel(3, 1, false), ES));
  for (PaginaMenu &q : con_flechas) {
    pagina_poner_pista(q);
    COMPROBAR(q.pista);
    COMPROBAR(q.texto2[0] == '\0' && q.detalle != DetallePagina::Pregunta);
  }
  std::printf("prueba_pagina_menu: pista hasta r %.1f y y = %d (icono en -116)\n", r_max, y_max);
}

// Paso 62: el ganador con su nombre en el fin (la 32), si lo tiene; sin medir, "JUGADOR n".
static int s_ancho_nombres(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : talla == 32 ? montserrat_texto_32
                      : talla == 40 ? montserrat_texto_40 : montserrat_texto_24, t);
}
static void prueba_fin_nombre() {
  ConfigPartida c = magic_commander();
  nombre_copiar(c.nombres[2], "WWWWWMM");   // el peor de la 32: cabe (242 de 280)
  ResultadoPartida r;
  r.estado = EstadoPartida::Gana;
  r.ganador = 2;
  const Carrusel k(5, 0);
  COMPROBAR(igual(pagina_fin(OpcionMenu::Resultado, r, c, k, ES).rotulo, "JUGADOR 3"));
  const PaginaMenu p = pagina_fin(OpcionMenu::Resultado, r, c, k, ES, "", 0, s_ancho_nombres);
  COMPROBAR(igual(p.rotulo, "WWWWWMM") && p.jugador == 2);
  COMPROBAR(s_cabe(p));
  r.ganador = 1;
  COMPROBAR(igual(pagina_fin(OpcionMenu::Resultado, r, c, k, EN, "", 0, s_ancho_nombres).rotulo,
                  "PLAYER 2"));
}

// La pregunta de Bluetooth (paso 77, rediseño «C2», DetallePagina::Conectar): sus campos en los dos
// idiomas (sin «¿?», sin puntos ni flechas, con el plazo); cada línea en los 280 de su etiqueta,
// con sus glifos y la tinta a 7 px o más por dentro del anillo; de arriba abajo sin que se pise la
// tinta de dos líneas (con 4 px de aire como poco) y la última por encima de la batería. Y el
// anillo como plazo: pagina_plazo_grados().
static void prueba_conectar() {
  PaginaMenu p = pagina_conectar(ES);
  COMPROBAR(p.detalle == DetallePagina::Conectar && p.seccion == SeccionMenu::Dispositivo);
  COMPROBAR(p.icono == IconoMenu::Bluetooth && igual(p.rotulo, "BLUETOOTH"));
  COMPROBAR(igual(p.texto2, "UN ORDENADOR") && igual(p.toca, "TOCA PARA") &&
            igual(p.texto, "CONECTAR") && igual(p.mantener, "MANTÉN: NO"));
  COMPROBAR(p.plazo && p.opciones == 1 && p.aviso[0] == '\0' && p.pie[0] == '\0');
  COMPROBAR(p.flecha_menos == FlechaGiro::Ninguna && p.flecha_mas == FlechaGiro::Ninguna);
  p = pagina_conectar(EN);
  COMPROBAR(igual(p.texto2, "A COMPUTER") && igual(p.toca, "TAP TO") &&
            igual(p.texto, "CONNECT") && igual(p.mantener, "HOLD: NO"));
  // El plazo cuenta al comparar (la vista cambia el anillo).
  PaginaMenu sin = p;
  sin.plazo = false;
  COMPROBAR(!(sin == p));

  const int rotulo_y = 190 - 180 - PAGINA_DOS_LINEAS_SUBIR;
  const double radio_max = 168 - 7;
  for (Idioma i : IDIOMAS_TODOS) {
    const PaginaMenu x = pagina_conectar(i);
    const struct {
      const lv_font_t &fuente;
      const char *texto;
      int arriba;   // borde de arriba de la etiqueta, desde el centro
    } lineas[] = {
        {montserrat_texto_32, x.rotulo, rotulo_y},
        {montserrat_texto_20, x.texto2, PAGINA_CONECTAR_SUBTITULO_Y},
        {montserrat_texto_20, x.toca, PAGINA_CONECTAR_TOCA_Y},
        {montserrat_texto_32, x.texto, PAGINA_CONECTAR_ACCION_Y},
        {montserrat_texto_20, x.mantener, PAGINA_CONECTAR_MANTENER_Y},
    };
    int abajo_antes = -1000;   // donde acaba la tinta de la línea de arriba
    for (const auto &l : lineas) {
      const int px = fuente_ancho(l.fuente, l.texto);
      const double r = fuente_radio_tinta(l.fuente, l.texto, 280, -l.arriba);
      const TintaFuente t = fuente_tinta(l.fuente, l.texto);
      if (px <= 0 || px > 280 || r < 0 || r > radio_max || !t.hay) {
        std::printf("  conectar: \"%s\" %d px, tinta a %.1f px del centro\n", l.texto, px, r);
        COMPROBAR(false);
        continue;
      }
      COMPROBAR(l.arriba + t.arriba >= abajo_antes + 4);
      abajo_antes = l.arriba + t.abajo;
      std::printf("prueba_conectar: \"%s\" %d px, tinta de %+d a %+d, a %.1f px del centro\n",
                  l.texto, px, l.arriba + t.arriba, l.arriba + t.abajo, r);
    }
    // La última línea, entera (su caja), por encima de la batería.
    COMPROBAR(PAGINA_CONECTAR_MANTENER_Y + fuente_alto(montserrat_texto_20) <=
              MESA_BATERIA_ARRIBA - 4);
  }

  // El plazo: lleno, vacío, a medias (redondeado al grado) y acotado.
  COMPROBAR(pagina_plazo_grados(1.0f) == PAGINA_PLAZO_GRADOS);
  COMPROBAR(pagina_plazo_grados(0.0f) == 0);
  COMPROBAR(pagina_plazo_grados(0.5f) == PAGINA_PLAZO_GRADOS / 2);
  COMPROBAR(pagina_plazo_grados(0.25f) == 75);
  COMPROBAR(pagina_plazo_grados(1.0f / 600.0f) == 1);    // medio grado: ya cuenta uno
  COMPROBAR(pagina_plazo_grados(1.0f / 1000.0f) == 0);   // menos, vacío
  COMPROBAR(pagina_plazo_grados(-0.5f) == 0 && pagina_plazo_grados(7.0f) == PAGINA_PLAZO_GRADOS);
  COMPROBAR(pagina_plazo_grados(std::nanf("")) == 0);
  // Nunca crece al bajar lo que queda.
  int antes = PAGINA_PLAZO_GRADOS;
  for (int k = 1000; k >= 0; k--) {
    const int g = pagina_plazo_grados(static_cast<float>(k) / 1000.0f);
    COMPROBAR(g <= antes && g >= 0);
    antes = g;
  }
}

// Mide en la talla dada (14, 20, 24, 32 o 40), como ancho_radial() del .ino.
static int s_ancho_talla(const char *t, int talla) {
  const lv_font_t &f = talla == 14   ? montserrat_texto_14
                       : talla == 20 ? montserrat_texto_20
                       : talla == 32 ? montserrat_texto_32
                       : talla == 40 ? montserrat_texto_40
                                     : montserrat_texto_24;
  return fuente_ancho(f, t);
}

// Scrolls, fases 4 y 5: HERRAMIENTAS › SCROLLS, DISPOSITIVO › IMPRESORA y las piezas que comparten
// con ui/pagina_scrolls (la talla del rótulo, el nombre de la impresora, los motivos y el progreso).
static void prueba_scrolls_e_impresora() {
  const Carrusel c(4, 3);
  // SCROLLS en HERRAMIENTAS: "MAGIC · 3"; sin medir o sin juego, "3 SCROLLS"; sin ninguno, dos
  // líneas.
  PaginaMenu p = pagina_herramientas(OpcionMenu::Scrolls, TipoDado::D20, 4, c, ES, 1, "MAGIC", 3,
                                     s_ancho_talla);
  COMPROBAR(es_pagina(p, SeccionMenu::Herramientas, IconoMenu::Scroll, "SCROLLS",
                      "MAGIC \xC2\xB7 3"));
  COMPROBAR(p.opciones == 4 && p.seleccion == 3 && p.texto2[0] == '\0' && s_cabe(p));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Scrolls, TipoDado::D20, 4, c, EN, 1, "MAGIC", 16,
                                      nullptr).texto, "16 SCROLLS"));
  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Scrolls, TipoDado::D20, 4, c, ES, 1, "", 2,
                                      s_ancho_talla).texto, "2 SCROLLS"));
  // El peor nombre de juego (10 "W") con 16 no cabe en la 24: "16 SCROLLS".
  p = pagina_herramientas(OpcionMenu::Scrolls, TipoDado::D20, 4, c, ES, 1, "WWWWWWWWWW", 16,
                          s_ancho_talla);
  COMPROBAR(igual(p.texto, "16 SCROLLS") && s_cabe(p));
  for (Idioma i : IDIOMAS_TODOS) {
    p = pagina_herramientas(OpcionMenu::Scrolls, TipoDado::D20, 4, c, i, 1, "MAGIC", 0,
                            s_ancho_talla);
    COMPROBAR(igual(p.texto, texto(Texto::SinScrolls, i)) &&
              igual(p.texto2, texto(Texto::SinScrollsWeb, i)) && s_cabe(p));
    COMPROBAR(p.flecha_menos == FlechaGiro::Ninguna);
  }

  // IMPRESORA en DISPOSITIVO.
  const Carrusel d(AJUSTES_FILAS, static_cast<int>(AjustePantalla::Impresora));
  const AjustesPantalla a;
  p = pagina_ajustes(AjustePantalla::Impresora, a, d, ES);
  COMPROBAR(p.seccion == SeccionMenu::Dispositivo && p.icono == IconoMenu::Impresora);
  COMPROBAR(igual(p.rotulo, "IMPRESORA") && p.detalle == DetallePagina::Nombre);
  COMPROBAR(igual(p.texto, "NINGUNA") && igual(p.pie, "TOCA: BUSCAR") && igual(p.aviso, ""));
  COMPROBAR(!p.giro && p.flecha_menos == FlechaGiro::Ninguna && p.opciones == AJUSTES_FILAS);
  COMPROBAR(p == pagina_impresora(nullptr, false, FalloTrabajo::Ninguno, d, ES));
  p = pagina_impresora("X6h-197A", false, FalloTrabajo::Ninguno, d, ES);
  COMPROBAR(igual(p.texto, "X6H-197A") && igual(p.pie, "TOCA: BUSCAR"));
  p = pagina_impresora("X6h-197A", true, FalloTrabajo::NoEncontrada, d, EN);
  COMPROBAR(igual(p.rotulo, "PRINTER") && igual(p.texto, "SEARCHING") && p.giro);
  COMPROBAR(igual(p.pie, "") && igual(p.aviso, ""));   // buscando: ni pie ni el fallo de antes
  p = pagina_impresora("", false, FalloTrabajo::NoEncontrada, d, EN);
  COMPROBAR(igual(p.texto, "NONE") && igual(p.pie, "TAP: SEARCH") && igual(p.aviso, "NOT FOUND"));
  for (Idioma i : IDIOMAS_TODOS) {
    for (int f = 0; f <= static_cast<int>(FalloTrabajo::WebConectada); f++) {
      p = pagina_impresora("MXW01", false, static_cast<FalloTrabajo>(f), d, i);
      COMPROBAR(s_cabe(p));
    }
    p = pagina_impresora("WWWWWWWWWWWWWWWW", true, FalloTrabajo::Ninguno, d, i);
    COMPROBAR(s_cabe(p));
  }

  // El nombre de la impresora, en mayúsculas y con lo que no se pinta como '?'.
  char nombre[PAGINA_TEXTO_TAM];
  pagina_nombre_impresora("mx{1}_b", nombre);
  COMPROBAR(igual(nombre, "MX?1?_B"));
  pagina_nombre_impresora(nullptr, nombre);
  COMPROBAR(igual(nombre, ""));
  pagina_nombre_impresora("ABCDEFGHIJKLMNOPQRSTU", nombre);   // hasta 16
  COMPROBAR(igual(nombre, "ABCDEFGHIJKLMNOP"));

  // Los motivos: uno por FalloTrabajo, distintos; Ninguno, "".
  COMPROBAR(igual(pagina_fallo_texto(FalloTrabajo::Ninguno, ES), ""));
  COMPROBAR(igual(pagina_fallo_texto(FalloTrabajo::WebConectada, ES), "WEB CONECTADA"));
  COMPROBAR(igual(pagina_fallo_texto(FalloTrabajo::SinPapel, EN), "NO PAPER"));
  for (Idioma i : IDIOMAS_TODOS) {
    for (int f = 1; f <= static_cast<int>(FalloTrabajo::WebConectada); f++) {
      const char *t = pagina_fallo_texto(static_cast<FalloTrabajo>(f), i);
      COMPROBAR(t[0] != '\0');
      for (int g = 1; g < f; g++) {
        COMPROBAR(!igual(t, pagina_fallo_texto(static_cast<FalloTrabajo>(g), i)));
      }
    }
  }

  // La talla del rótulo: la primera que cabe.
  COMPROBAR(pagina_talla_que_cabe("TESORO", s_ancho_talla) == 32);
  COMPROBAR(pagina_talla_que_cabe("TESORO DEL DRAGO", s_ancho_talla) == 24);   // 345 y 257
  COMPROBAR(pagina_talla_que_cabe("MMMMMMMMMMMMMMMM", s_ancho_talla) == 14);   // 304 en la 20
  COMPROBAR(pagina_talla_que_cabe("WWWWWWWWWWWWWWWW", s_ancho_talla) == 14);   // 256 en la 14
  COMPROBAR(pagina_talla_que_cabe("TESORO", nullptr) == 32);
  COMPROBAR(pagina_talla_que_cabe("\xC3\x81", s_ancho_talla) == 32);    // Á: en la 32, sí
  COMPROBAR(pagina_talla_que_cabe("DIRECTO POR BLUETOOTH", s_ancho_talla) == 20);
  COMPROBAR(pagina_talla_que_cabe("WWWWWWWWWWWWWWWWWWWWWWW", s_ancho_talla) == 14);   // ni la 14

  // El progreso del anillo.
  COMPROBAR(pagina_progreso_grados(0.0f) == 0 && pagina_progreso_grados(-1.0f) == 0);
  COMPROBAR(pagina_progreso_grados(0.5f) == PAGINA_PLAZO_GRADOS / 2);
  COMPROBAR(pagina_progreso_grados(1.0f) == PAGINA_PLAZO_GRADOS);
  COMPROBAR(pagina_progreso_grados(7.0f) == PAGINA_PLAZO_GRADOS);
  COMPROBAR(pagina_progreso_grados(std::nanf("")) == 0);
  // Se compara entero: talla y progreso cuentan.
  PaginaMenu x, y;
  y.talla_rotulo = 24;
  COMPROBAR(!(x == y));
  y = x;
  y.progreso = 10;
  COMPROBAR(!(x == y));
}

int main() {
  prueba_scrolls_e_impresora();
  prueba_bluetooth_sitios();
  prueba_fin_nombre();
  prueba_fin_duracion();
  prueba_flechas_giro();
  prueba_flechas_x();
  prueba_pista_giro();
  prueba_principal();
  prueba_nueva_partida();
  prueba_herramientas();
  prueba_pausa();
  prueba_fin();
  prueba_fin_meta();
  prueba_colores();
  prueba_formato();
  prueba_icono_catalogo();
  prueba_color_jugador();
  prueba_ficha_cabe();
  prueba_ajustes();
  for (Idioma i : IDIOMAS_TODOS) prueba_anchos(i);
  prueba_ingles();
  prueba_anchos_tildes();
  prueba_numero_dado();
  prueba_puntos_del_carrusel();
  prueba_comparar();
  prueba_puntos_y();
  prueba_puntos_ventana();
  prueba_segmentos_x();
  prueba_circulos_y_paleta();
  prueba_colores_circulos_y_paleta();
  prueba_sin_juegos();
  prueba_pagina_version();
  prueba_juego_y_recibido();
  prueba_pregunta();
  prueba_conectar();
  prueba_confirmacion();

  return comprobar_resumen("prueba_pagina_menu");
}
