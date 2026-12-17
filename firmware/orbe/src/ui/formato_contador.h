// formato_contador.h — Reglas de cómo se presentan los contadores, sin LVGL.
// Las usan las páginas de la partida y, como no dependen de nada, se prueban en el PC (pruebas/).
// Los rótulos van en mayúsculas ("VIDAS", "COMANDANTE J1", "JUGADOR 2"); ninguno lleva
// tilde, aunque la fuente (montserrat_texto_24) las tiene desde el paso 33. Salen, en el
// idioma que se pasa (paso 34), de la definición del juego los nombres de los contadores
// (paso 37) y de la tabla de ui/textos el resto: "LIFE", "COMMANDER P1", "PLAYER 2".

#pragma once

#include <stddef.h>
#include "../app/idioma.h"
#include "../app/partida.h"
#include "tema.h"

// Bytes que necesita formato_contador_texto() para cualquier int (signo, 10 cifras y '\0').
constexpr size_t FORMATO_CONTADOR_TAM = 12;

// Bytes de los rótulos: "COMANDANTE J4" ocupa 14 con el '\0' ("COMMANDER P4", 13).
constexpr size_t FORMATO_ROTULO_TAM = 16;

// Escribe el valor de un contador en texto ("20", "-5"…) en texto[FORMATO_CONTADOR_TAM].
void formato_contador_texto(int valor, char (&texto)[FORMATO_CONTADOR_TAM]);

// Rótulo del contador en el idioma i, con su nombre en la definición del juego: "VIDAS",
// "VENENO" o, en uno por rival, "COMANDANTE J3" (rival índice 2 → J3; en inglés,
// "COMMANDER P3"). Un rival fuera de [0, JUGADORES_MAX) se acota a ese intervalo; un
// contador que no existe da "".
void formato_contador_rotulo(const DefinicionJuego &def, Contador c, Idioma i,
                             char (&texto)[FORMATO_ROTULO_TAM]);

// Rótulo del jugador en el idioma i: "JUGADOR 1" ("PLAYER 1") para el índice 0 (fuera
// de rango se acota igual).
void formato_jugador_rotulo(int jugador, Idioma i, char (&texto)[FORMATO_ROTULO_TAM]);

// Bytes de "Jn": "J4" ("P4" en inglés) y el '\0'.
constexpr size_t FORMATO_JN_TAM = 4;

// "Jn" en el idioma i: "J1" ("P1") para el índice 0 (fuera de rango se acota igual).
void formato_jn(int jugador, Idioma i, char (&texto)[FORMATO_JN_TAM]);

// Bytes del cambio acumulado (formato_cambio()): "−999" (el signo menos U+2212 ocupa 3
// bytes en UTF-8, más 3 cifras y el '\0') ocupa 7; deja holgura.
constexpr size_t FORMATO_CAMBIO_TAM = 10;

// Hasta dónde llega la cifra de la cápsula: en el contador no cabe más que 1098 de golpe
// (de 999 a -99 sin soltar la rueda 2,5 s, mil clics seguidos), y "−1098" no cabe en los
// sectores de FRENTE con su fondo (prueba_pagina_mesa). Más allá, se queda en 999.
constexpr int FORMATO_CAMBIO_MAX = 999;

// La cápsula del cambio acumulado (paso 38): una etiqueta en la Montserrat 24 (su línea de
// 27 px de alto, la única fuente con el signo menos) con un fondo de esquinas redondas y
// este margen a cada lado del texto.
constexpr int FORMATO_CAPSULA_PAD = 10;
constexpr int FORMATO_CAPSULA_ALTO = 27;

// El signo menos tipográfico (U+2212, en UTF-8), el del cambio acumulado: más ancho que
// el guion "-" y a la altura del "+", para que "+3" y "−3" se lean igual. Solo lo tiene la
// montserrat_texto_24 (paso 36).
#define FORMATO_MENOS "\xE2\x88\x92"

// Escribe el cambio acumulado de la rueda (paso 36, GestorPantallas::cambio()) en
// texto[FORMATO_CAMBIO_TAM]: "+3", "−3" (con U+2212) o "" con 0 (no se pinta nada). Más
// allá de ±FORMATO_CAMBIO_MAX se acota.
void formato_cambio(int cambio, char (&texto)[FORMATO_CAMBIO_TAM]);

// Si un cambio del contador d es malo (paso 39), lo que da el color de la cápsula: si acerca
// a perder. Lo dice su letal: con uno por arriba (veneno, comandante), subir; con uno por
// abajo (vidas), bajar. Con meta (paso 49), si aleja de ganar: con una por abajo (los
// premios), subir; con una por arriba (los puntos), bajar. Sin letal ni meta no hay nada
// que acercar y queda lo normal, bajar es lo malo, salvo que el JSON diga lo contrario
// (DefContador::subir_es_malo, paso 42: el impuesto de comandante). No sale del medidor,
// que solo es presentación (una experiencia sin letal puede llenarse y ser buena). Con 0,
// false.
bool formato_cambio_malo(const DefContador &d, int cambio);

// El tono del contador en la definición (DefContador::tono, por su nombre: ver
// ui/aspecto_contador), Letal si el valor es letal (ver contador_es_letal) o Meta si está
// en su meta (paso 49, contador_en_meta). El color de cada tono lo da el tema
// (TonoContador y tema_tono, en ui/tema.h).
TonoContador formato_contador_tono(const DefinicionJuego &def, Contador c, int valor);

// Su medidor (paso 37): cuánto le queda o lleva del contador d con valor valor, en
// milésimas (0..1000), de su inicio inicio a su meta (paso 49) o a su letal según
// DefContador::medidor:
// - SeVacia (las vidas): 1000 en inicio (o por encima), 0 en el umbral letal (o por
//   debajo): (valor − umbral) · 1000 / (inicio − umbral). En Magic, vidas · 1000 /
//   inicio, el tramo de LISTA.
// - SeLlena (veneno, comandante): 0 en inicio, 1000 en el letal: (valor − inicio) · 1000
//   / (umbral − inicio).
// Con meta, lo mismo con la meta en vez del umbral: lleno en la meta si se llena (los
// puntos), vacío si se vacía (los premios). Sin letal ni meta, hasta el final del rango
// (el mínimo si se vacía, el máximo si se llena).
// Redondea hacia abajo (hacia 0) y se acota a 0..1000; con inicio y fin iguales, 1000 si
// se vacía y 0 si se llena (no divide por 0).
int formato_medidor(const DefContador &d, int inicio, int valor);

// Lo lleno del medidor del contador c del jugador en la partida p, en milésimas: el de
// formato_medidor, con el inicio de la config de p. Quien ha perdido (por lo que sea), un
// contador que se vacía lo da en 0 (con 10 de veneno y 40 vidas, sus vidas dicen que está
// fuera); uno que se llena, su valor real (coincide con el número que se ve). Un contador
// que no existe, 0.
int formato_llenado(const Partida &p, int jugador, Contador c);
