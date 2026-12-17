// ruleta.h — Dónde se sienta cada jugador en QUIÉN EMPIEZA (paso 56, rehecho en el 74.6), sin
// LVGL: una ficha redonda por jugador en el aro (RULETA_FICHA_R), su luz, su tramo del anillo y
// a quién (o al centro) se ha tocado. Igual en todas las disposiciones: no depende de la de la
// partida.
// Las fichas empiezan abajo a la izquierda y siguen en el sentido de las agujas del reloj (J1
// abajo a la izquierda, como su sitio en la mesa). Los ángulos, con la convención de ui/mesa
// (los de LVGL: 0° a las 3, 90° abajo); cada ficha, en la mitad de su parte (360 / n grados,
// desde RULETA_ARRANQUE):
//   2: J1 en 180° (-118, 0), J2 en 0° (118, 0).
//   3: J1 en 150° (-102, 59), J2 en 270° (0, -118), J3 en 30° (102, 59).
//   4: J1 en 135° (-83, 83), J2 en 225° (-83, -83), J3 en 315° (83, -83), J4 en 45° (83, 83).
// Nada de lo que se pinta baja de y 137 dentro de x ±50 (ahí va la batería crítica,
// MESA_BATERIA_ARRIBA - 4): la ficha de abajo llega a y 123 y la luz se corta a RULETA_LUZ_SEMI.
// No depende de nada más que de ui/mesa: se prueba en el PC (pruebas/prueba_ruleta.cpp).

#pragma once

#include "mesa.h"

constexpr int RULETA_ARRANQUE = 90;       // donde acaba la primera parte: J1 sigue desde abajo
constexpr int RULETA_FICHA_R = 118;       // el centro de cada ficha, en px desde el centro
constexpr int RULETA_FICHA_RADIO = 40;    // el radio de la ficha (con su borde)
constexpr int RULETA_FICHA_BORDE = 4;     // el borde de la encendida (la apagada, la mitad)
constexpr int RULETA_FICHA_TOQUE = 44;    // un toque a menos de esto del centro de una ficha es suyo
constexpr int RULETA_CENTRO_TOQUE = 60;   // un toque a menos de esto del centro es el botón
constexpr int RULETA_TRAMO_ANCHO = 8;     // el tramo del anillo del indicado (MESA_TRAMO_ANCHO)
constexpr int RULETA_TRAMO_SEMI = 24;     // lo que se aparta a cada lado de la ficha, en grados
constexpr int RULETA_LUZ_SEMI = 24;       // la luz de la que gira, en grados a cada lado
constexpr int RULETA_LUZ_R_INT = 72;      // y su corona, de r 72 a r 162 (centrada en la ficha)
constexpr int RULETA_LUZ_R_EXT = 162;
constexpr int RULETA_CENTRO = -2;         // ruleta_toque: el botón del centro
// El disco del centro: con "?" (Pregunta), de r 40 con su borde; con el elegido, de r 92 con
// el rótulo (EMPIEZA / LE TOCA, la 14), su nombre (la 40, 32 o 24) y, con TURNOS, "T1" (la 20),
// centrados a estas alturas (dy respecto al centro de la pantalla). Sin "T1" el bloque baja
// un poco, para quedar en el medio.
constexpr int RULETA_PREGUNTA_RADIO = 40;
constexpr int RULETA_PREGUNTA_BORDE = 3;
constexpr int RULETA_DISCO_RADIO = 92;
constexpr int RULETA_DISCO_BORDE = 5;
constexpr int RULETA_DISCO_ROTULO_DY = -26;
constexpr int RULETA_DISCO_NOMBRE_DY = 8;
constexpr int RULETA_DISCO_TURNO_DY = 46;
constexpr int RULETA_DISCO_ROTULO_DY_SOLO = -22;
constexpr int RULETA_DISCO_NOMBRE_DY_SOLO = 12;
// Las rayas del destello del remate (8, a 45° unas de otras desde 22,5°): de RULETA_RAYA_DESDE
// a RULETA_RAYA_LARGA (las pares) o RULETA_RAYA_CORTA (las impares), con su ancho.
constexpr int RULETA_RAYAS = 8;
constexpr int RULETA_RAYA_DESDE = 104;
constexpr int RULETA_RAYA_LARGA = 128;
constexpr int RULETA_RAYA_CORTA = 118;
constexpr int RULETA_RAYA_ANCHO = 3;

// El ángulo del centro de la ficha del jugador j (0..n-1) con n jugadores (acotados a
// [MESA_JUGADORES_MIN, JUGADORES_MAX]), en [0, 360): hacia dónde apunta. -1 fuera de rango.
int ruleta_angulo(int jugadores, int j);

// El mismo ángulo, continuo desde RULETA_ARRANQUE (de 90 a 450: J1 el primero; el 45° de J4 es
// 405). Con él se cuentan los tramos y la luz. -1 fuera de rango.
int ruleta_angulo_continuo(int jugadores, int j);

// El centro de su ficha (x, y respecto al centro de la pantalla): a RULETA_FICHA_R en su
// ángulo, redondeado. (0, 0) fuera de rango.
struct PuntoRuleta {
  int x, y;
};
PuntoRuleta ruleta_ficha(int jugadores, int j);

// Su tramo del anillo: RULETA_TRAMO_SEMI grados a cada lado de su ángulo continuo, centrado en
// la ficha como la luz (sin recortar: la ruleta no lleva el anillo abierto). {0, 0} fuera de
// rango.
TramoMesa ruleta_tramo(int jugadores, int j);

// Su luz (la corona de la que gira): RULETA_LUZ_SEMI grados a cada lado de su ángulo continuo.
// {0, 0} fuera de rango.
TramoMesa ruleta_luz(int jugadores, int j);

// Los extremos de la raya k (0..RULETA_RAYAS-1) del destello, en px desde el centro: dentro y
// fuera ({x0, y0, x1, y1}). Todo ceros fuera de rango.
struct RayaRuleta {
  int x0, y0, x1, y1;
};
RayaRuleta ruleta_raya(int k);

// A qué corresponde un toque en (x, y) (px respecto al centro, como Entrada): el jugador cuya
// ficha tiene el centro a menos de RULETA_FICHA_TOQUE px (el más cerca si hubiera dos); si no,
// RULETA_CENTRO a menos de RULETA_CENTRO_TOQUE px del centro (el botón, más grande que su disco
// para el dedo); si no, -1 (también fuera del cristal, r > MESA_RADIO_CRISTAL).
int ruleta_toque(int jugadores, int x, int y);
