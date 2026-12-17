// herramientas.h — Rótulos y textos de las pantallas DADO y MONEDA, sin LVGL.
// app/tirada dice qué ha salido (un número, Cara o Cruz); aquí se dice cómo se escribe
// ("D20", "17", "CARA") y qué textos tiene que pintar la vista. Como menu.h, los textos
// van en mayúsculas; ninguno de estos lleva tilde. Salen de la tabla de ui/textos en el
// idioma que se pasa (paso 34): "HEADS", "LAST: 12", "TAP TO ROLL"… Los rótulos de los
// dados ("D20") son iguales en todos.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/idioma.h"
#include "../app/tirada.h"
#include "menu.h"
#include "ultimas_tiradas.h"

// Rótulo de un dado: "D4", "D6"… "D20" ("" si no existe).
const char *dado_rotulo(TipoDado t);

// El rótulo de cuantos dados t a la vez (paso 74.2): "D20" con uno, "3D6" con tres. cuantos
// se lleva a 1..DADOS_MAX. Cabe en 5 bytes con el '\0' ("4D20"). No hay '×' en las
// fuentes: es lo que se ve de título y en HERRAMIENTAS.
void dado_rotulo_n(TipoDado t, int cuantos, char *out, size_t tam);

// Rótulo de un lado de la moneda en el idioma i: "CARA" o "CRUZ" ("HEADS" o "TAILS"; ""
// si no existe).
const char *moneda_rotulo(LadoMoneda l, Idioma i);

// Los bytes de un número del dado ("20", "80") o de un total, con el '\0'.
constexpr int TIRADA_VALOR_TAM = 4;

// Lo que pinta una pantalla de tirada (DADO o MONEDA). Va aparte de PaginaMenu
// (pagina_menu.h) porque no es una página de menú: arriba qué se tira, en grande lo que ha
// salido y debajo, en DADO las últimas tiradas y en MONEDA sus fichas. Qué texto va en cada
// sitio se decide aquí (y se prueba en el PC): la vista (VistaTirada, la misma para las
// dos) solo pinta cada campo en su sitio.
struct TextosTirada {
  char titulo[MENU_TITULO_TAM];      // "D20", "3D6" o "MONEDA"
  char resultado[MENU_ROTULO_TAM];   // "17" o "CARA"; sin tirar, las caras en DADO
                                     // ("20") y "" en MONEDA. En MONEDA la vista no
                                     // lo pinta (lo dice la cara), pero dice el lado.
                                     // Con varios dados, el total ("" sin tirar y
                                     // mientras ruedan)
  char pie[MENU_ROTULO_TAM];         // el aviso "TOCA PARA TIRAR" mientras no haya nada
                                     // que contar (DADO: ninguna última; MONEDA: sin
                                     // lanzar) y, en MONEDA, el lado que ha salido ("CRUZ";
                                     // mientras gira, ""). En DADO, con últimas, "": van en
                                     // ultimas
  int opciones;                      // en DADO, cuántos dados hay y cuál es (para los
  int seleccion;                     // puntos de posición); en MONEDA, 1 y 0
  bool hay_resultado;                // false mientras no se ha tirado (las caras del
                                     // dado, la moneda sin lanzar o un valor falso);
                                     // la vista no lo mira: todo va en el acento
  bool es_moneda;                    // para que la vista sepa qué dibujar
  LadoMoneda cara;                   // en MONEDA, qué cara de la moneda se dibuja: el
                                     // lado que ha salido (Cara sin lanzar) o, en la
                                     // animación, el falso; en DADO, Cara (no se mira)
  TipoDado dado;                     // en DADO, qué dado es (qué silueta dibuja la
                                     // vista); en MONEDA, DADO_POR_DEFECTO (no se mira)
  // Paso 74.2
  int cuantos;                       // en DADO, cuántos dados a la vez (1..DADOS_MAX); en
                                     // MONEDA, 1
  char valores[DADOS_MAX][TIRADA_VALOR_TAM];   // el número de cada dado (cuantos; sin tirar,
                                     // las caras; mientras ruedan, uno falso por dado)
  char total[TIRADA_VALOR_TAM];      // la suma, solo con 2 o más dados y con resultado
                                     // (sin tirar y mientras ruedan, "")
  char rotulo_total[MENU_ROTULO_TAM];   // "TOTAL" en el idioma, con 2 o más dados ("" con uno)
  char ultimas[ULTIMAS_DADO][TIRADA_VALOR_TAM];   // en DADO, el total de las últimas
                                     // tiradas ya vistas, la más vieja primero (n_ultimas)
  int n_ultimas;
  uint8_t monedas;                   // en MONEDA, las últimas ya vistas (n_monedas, hasta
  int n_monedas;                     // ULTIMAS_MAX): el bit i, la i-ésima (0 = la más
                                     // vieja), vale 1 si salió CARA y 0 si CRUZ
};

// Textos de la pantalla DADO con cuantos dados t a la vez (se lleva a 1..DADOS_MAX).
// valores son sus resultados (cuantos, de 1 a las caras) o nullptr si aún no se ha tirado
// (o uno vale fuera de ese rango): sin ellos, en cada dado van las caras ("20" en el D20,
// con hay_resultado false para que la vista lo pinte en el acento), sin total, y la fuente
// grande solo tiene dígitos y '-', así que el aviso va en el pie ("TOCA PARA TIRAR").
// ultimas son las tiradas contadas (el total de cada una): se enseñan las 5 últimas sin
// contar las ocultas últimas (la tirada en curso, que aún no se ve). Mientras no haya
// ninguna, el pie es el aviso; luego van en ultimas y el pie queda vacío. Los textos, en el
// idioma i ("TAP TO ROLL").
TextosTirada dado_textos(TipoDado t, int cuantos, const int *valores,
                         const UltimasTiradas &ultimas, int ocultas, Idioma i);

// Textos de la pantalla MONEDA. Con lanzada false, la moneda con la cara (la corona) y
// sin resultado (""; hay_resultado false: la vista la pinta en el acento) y el aviso
// "TOCA PARA TIRAR" en el pie si no hay fichas que enseñar; lado no se mira. Con lanzada,
// el pie dice el lado que ha salido ("CARA" o "CRUZ"; la vista lo pone bajo la moneda). Las
// fichas (monedas, n_monedas) son las últimas ya vistas (ultimas: 1 = CARA, 0 = CRUZ), sin
// contar las ocultas últimas, como en el dado. Cada visita a MONEDA empieza sin lanzar
// (paso 36). Los textos, en el idioma i ("COIN", "TAP TO FLIP", "HEADS").
TextosTirada moneda_textos(bool lanzada, LadoMoneda lado, const UltimasTiradas &ultimas,
                           int ocultas, Idioma i);

// --- Animación de la tirada (ver animacion_tirada.h) ---
// Mientras dura, en vez del resultado salen valores falsos, uno por fotograma
// (0..ANIMACION_TIRADA_FOTOGRAMAS-1). No son al azar: salen siempre los mismos para el
// mismo resultado (así se prueban en el PC y no gastan esp_random()), pero saltan de
// forma irregular y parecen al azar. Van "hacia atrás" desde el resultado: el que
// vendría tras el último fotograma es el resultado de verdad.

// Número falso del dado t en el fotograma: en [1, caras], nunca igual al del fotograma
// anterior y, en el último, distinto de resultado (para que se note cuando sale el de
// verdad). Fuera de 0..ANIMACION_TIRADA_FOTOGRAMAS-1, resultado.
int dado_falso(TipoDado t, int resultado, int fotograma);

// Lado falso de la moneda en el fotograma: alterna CARA y CRUZ, y en el último es el
// contrario de lado. Fuera de 0..ANIMACION_TIRADA_FOTOGRAMAS-1, lado (también en
// ANIMACION_TIRADA_FOTOGRAMAS, el "fotograma" que vendría tras el último: la moneda que
// gira cambia a esa cara a mitad del último, ver pose_tirada.h).
LadoMoneda moneda_falsa(LadoMoneda lado, int fotograma);

// Textos que se pintan en el fotograma, a partir de los finales (los de dado_textos()
// o moneda_textos(), con el resultado ya decidido): el valor falso (con varios dados, uno
// por dado, cada uno con su desfase de la animación, y sin total), en el acento
// (hay_resultado false, como antes de tirar: todavía no es el resultado; al salir el de
// verdad se pone en blanco), y el título, el pie y los puntos igual que los finales,
// para que no parpadeen. En MONEDA el valor falso es la cara que se dibuja (cara =
// moneda_falsa()), sin resultado ("") y con el pie vacío mientras gira (el lado sale en
// el pie al acabar, con el resultado). Si fotograma está fuera de la animación (-1: no hay; ver
// AnimacionTirada::fotograma()) o final no tiene resultado, devuelve final tal cual.
TextosTirada tirada_fotograma(const TextosTirada &final, int fotograma);
