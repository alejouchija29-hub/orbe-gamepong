// aleatorio.h — La fuente de números al azar de la placa: 32 bits de esp_random().
// Es la FuenteAleatoria (app/aleatorio.h) que el .ino le pasa al gestor de pantallas
// para el dado y la moneda. Es el único sitio del firmware que llama a esp_random():
// app/ y ui/ solo reciben la función, así que se prueban en el PC con una fuente falsa.

#pragma once

#include <stdint.h>

// 32 bits al azar (ver aleatorio.cpp para cómo de "al azar"). Tiene la misma firma que
// FuenteAleatoria: se pasa tal cual, aleatorio_u32, sin paréntesis.
uint32_t aleatorio_u32();
