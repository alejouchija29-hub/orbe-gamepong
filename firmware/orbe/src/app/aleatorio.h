// aleatorio.h — Números al azar dentro de un rango, sin sesgo, a partir de una fuente
// que da 32 bits al azar (en la placa, esp_random(); en las pruebas, una falsa).
// La fuente llega como parámetro en vez de llamar aquí a esp_random(): así app/ no
// depende de ESP-IDF, se puede probar en el PC (pruebas/) y las pruebas pueden darle
// una secuencia conocida para saber qué tiene que salir.

#pragma once

#include <stdint.h>

// Una función que devuelve 32 bits al azar: la misma firma que esp_random().
using FuenteAleatoria = uint32_t (*)();

// Cuántas veces, como mucho, se pide un número a la fuente en aleatorio_menor_que().
constexpr int ALEATORIO_INTENTOS_MAX = 16;

// Devuelve un número en [0, n), todos con la misma probabilidad (ver el .cpp).
// Casos límite: si n <= 1 devuelve 0 sin llamar a f (solo hay un resultado posible, o
// ninguno); si f es nullptr, devuelve 0.
uint32_t aleatorio_menor_que(FuenteAleatoria f, uint32_t n);
