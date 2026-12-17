// pagina_ruleta.h — Qué pinta QUIÉN EMPIEZA (paso 56; fichas en el aro desde el 74.6) y de qué
// color, sin LVGL.
// Una ficha redonda por jugador en el aro (ui/ruleta: J1 abajo a la izquierda y en el sentido de
// las agujas del reloj), con su "Jn" o su nombre (la 24 o la 14, ui/nombre_jugador) en su
// acento y su fondo; sobre negro. Antes de sortear (Pregunta) todas encendidas y, en el centro,
// el disco de "?". Girando, la indicada encendida (borde grueso, su fondo, su acento) con una
// luz de su color detrás y el tramo del anillo (RULETA_TRAMO_ANCHO px) en su acento, y las demás
// apagadas (su fondo atenuado hacia el negro, tema_atenuado, y su nombre mezclado con él,
// opa_atenuado, opacos); sin disco en el centro. A mano (la rueda o tocar una ficha) la
// propuesta se ve como la indicada, sin luz, con el "?" en el centro.
// Con el resultado dado (sorteado, o confirmado a mano): el disco del centro de r 92 en su
// fondo y su acento, con el rótulo (EMPIEZA en QUIÉN EMPIEZA y en los turnos, LE TOCA en AL AZAR),
// su nombre (la 40, 32 o 24) y, solo con TURNOS, "T1"; su ficha ya no se ve en el aro y el anillo
// entero se queda en su acento. En el remate (PoseRuleta::destello) lleva además las rayas.
// Los que no juegan al sorteo (paso 57.9: AL AZAR sin los que han perdido) están siempre
// apagados y no se eligen.
// Fuera del disco y las fichas no se ve nada: el fondo es el negro de la mesa (Tema::mesa_separador).
// La batería crítica, en su hueco (de y +142 a +159), como en el dado y la moneda.
// No depende de LVGL: se prueba en el PC (pruebas/prueba_pagina_ruleta.cpp).

#pragma once

#include <stdint.h>
#include "../app/config_partida.h"
#include "../app/idioma.h"
#include "ancho_texto.h"
#include "animacion_ruleta.h"
#include "ruleta.h"
#include "sorteo.h"
#include "tema.h"

// Bytes de "Jn" ("J4", "P4") o de un nombre (hasta 7) con el '\0'; deja holgura.
constexpr int RULETA_ROTULO_TAM = 8;
// Bytes del rótulo del disco ("EMPIEZA", "LE TOCA") y del turno ("T1").
constexpr int RULETA_DISCO_TEXTO_TAM = 12;
// Cuánto de la luz de la que gira es de su color (de 255), sobre el negro.
constexpr uint8_t RULETA_LUZ_OPA = 90;
// Cuánto de la raya corta del destello es de su color (la larga, entera).
constexpr uint8_t RULETA_RAYA_CORTA_OPA = 115;

struct FichaRuleta {
  PuntoRuleta pos{};        // el centro de la ficha
  char rotulo[RULETA_ROTULO_TAM] = {};   // "J1" / "P1" o el nombre
  int color = 0;            // su color en la paleta (ConfigPartida::colores)
  bool encendida = false;   // en sus colores (todas en Pregunta; si no, la indicada)
  bool visible = false;     // en el aro (no los que no juegan a mesa, ni la elegida: su sitio
                            // lo ocupa el disco)
  bool operator==(const FichaRuleta &o) const;
};

// Qué lleva el centro: el disco de "?" (Pregunta o a mano), nada (girando) o el elegido.
enum class DiscoRuleta { Pregunta, Ninguno, Elegido };

struct PaginaRuleta {
  int jugadores = MESA_JUGADORES_MIN;
  FichaRuleta fichas[JUGADORES_MAX];
  int indicado = -1;          // a quién apunta (-1 en Pregunta)
  bool con_tramo = false;     // si se ve el tramo del anillo
  TramoMesa tramo{};          // el del indicado, o el anillo entero (con anillo)
  bool anillo = false;        // el anillo entero, en el acento del elegido (resultado dado)
  bool con_luz = false;       // si se ve la luz (solo girando)
  TramoMesa luz{};            // su corona (ruleta_luz)
  bool destello = false;      // el remate: las rayas
  DiscoRuleta disco = DiscoRuleta::Pregunta;
  char pregunta[RULETA_ROTULO_TAM] = {};             // "?"
  char rotulo_disco[RULETA_DISCO_TEXTO_TAM] = {};    // "EMPIEZA" / "LE TOCA"
  char nombre[RULETA_ROTULO_TAM] = {};               // el del elegido
  char turno[RULETA_DISCO_TEXTO_TAM] = {};           // "T1" solo en la ruleta de los turnos
  // La talla de los nombres de las fichas (24 con "Jn"; con nombres, la mayor en la que caben
  // todos: 24 o 14) y la del nombre del centro (40 con "Jn"; con nombres, 40, 32 o 24).
  int talla = 24;
  int talla_disco = 40;
  bool operator==(const PaginaRuleta &o) const;
};

// Lo que se pinta con el sorteo s en la pose p (pose_ruleta), con los colores de c (los de
// la partida en curso o los de NUEVA PARTIDA: los mismos jugadores que el sorteo), el idioma i
// ("Jn" o "Pn") y quién ha abierto la ruleta (m: el rótulo del centro y el "T1").
// ancho (paso 62): con nombres que caben todos en alguna talla (ui/nombre_jugador), cada ficha
// lleva su nombre (o "Jn" el que no tiene) en esa talla; si no, o sin ancho, "Jn".
PaginaRuleta pagina_ruleta(const Sorteo &s, const PoseRuleta &p, const ConfigPartida &c,
                           Idioma i, AnchoTexto ancho = nullptr,
                           ModoSorteo m = ModoSorteo::QuienEmpieza);

// Sus colores (0xRRGGBB) en el tema t.
struct ColoresRuleta {
  uint32_t pantalla;            // el negro de la mesa
  uint32_t fondo[JUGADORES_MAX];    // cada ficha
  uint32_t borde[JUGADORES_MAX];
  uint32_t rotulo[JUGADORES_MAX];   // cada "Jn"
  uint32_t luz;                 // la luz de la que gira (su acento sobre el negro)
  uint32_t tramo;               // el del indicado
  uint32_t raya_larga, raya_corta;   // las del destello
  uint32_t disco_fondo, disco_borde;
  uint32_t pregunta;            // el "?"
  uint32_t disco_rotulo;        // EMPIEZA / LE TOCA
  uint32_t disco_nombre;        // el nombre del elegido (su acento)
  uint32_t disco_turno;         // "T1"
  bool operator==(const ColoresRuleta &o) const;
};
ColoresRuleta colores_ruleta(const PaginaRuleta &p, const Tema &t);
