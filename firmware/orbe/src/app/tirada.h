// tirada.h — Tirar un dado, lanzar una moneda o sortear quién empieza (pantalla
// HERRAMIENTAS).
// La aleatoriedad llega como una FuenteAleatoria (ver aleatorio.h): en la placa será
// esp_random() y en las pruebas una fuente conocida.
// Los rótulos ("D20", "CARA"…) no van aquí sino en ui/: esto solo dice qué ha salido.
// No depende de Arduino ni de ESP-IDF: así se puede probar en el PC (pruebas/).

#pragma once

#include "aleatorio.h"

// Los dados de rol habituales, en el orden en que se eligen.
enum class TipoDado { D4, D6, D8, D10, D12, D20 };
constexpr int DADO_TIPOS = 6;                             // cuántos hay (para el carrusel)
constexpr TipoDado DADO_POR_DEFECTO = TipoDado::D20;      // el más usado en Magic

// Número de caras del dado (4, 6, 8, 10, 12 o 20).
int dado_caras(TipoDado t);

// Tira el dado: un número en [1, dado_caras(t)], todos con la misma probabilidad.
// Con f == nullptr da 1 (aleatorio_menor_que devuelve 0).
int dado_tirar(TipoDado t, FuenteAleatoria f);

// Cuántos dados iguales se tiran a la vez como mucho (paso 74.2: de 1 a 4).
constexpr int DADOS_MAX = 4;

// Tira n dados t (n se lleva a 1..DADOS_MAX), uno tras otro con la misma fuente: en out[i]
// el de cada uno, de 1 a las caras (out debe tener sitio para DADOS_MAX). Devuelve el total.
int dados_tirar(TipoDado t, int n, FuenteAleatoria f, int *out);

// Posición del dado en TipoDado (0..DADO_TIPOS-1) y al revés, para elegirlo con la
// rueda. dado_tipo() acota el índice: fuera de rango da el primero o el último.
int dado_indice(TipoDado t);
TipoDado dado_tipo(int indice);

enum class LadoMoneda { Cara, Cruz };

// Lanza la moneda: cara o cruz, al 50 %. Con f == nullptr da Cara.
LadoMoneda moneda_lanzar(FuenteAleatoria f);

// Sortea un jugador (paso 56, QUIÉN EMPIEZA): un número en [0, jugadores), todos con la
// misma probabilidad. Con jugadores <= 1 o f == nullptr da 0 (el primero).
int jugador_sortear(int jugadores, FuenteAleatoria f);
