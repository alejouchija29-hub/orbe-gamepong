// psram.h — Pedir y soltar memoria de la PSRAM (paso 48.4): los búferes grandes que viven
// poco (el JSON de un juego mientras llega por el Serial o se lee de la flash, y la
// definición que se lee de él, JuegoCargado, de más de 8 KB).
// Por qué en la PSRAM y no en la pila ni en el montón interno: la pila de loop() es de
// 8 KB y el montón interno (unos 260 KB libres) lo necesitan LVGL y el USB; la PSRAM
// tiene 8 MB casi sin usar. Se pide explícito (MALLOC_CAP_SPIRAM): un malloc normal de
// más de 4 KB también acabaría ahí, pero depende de una opción del sdkconfig.
// Es el único sitio que usa heap_caps para eso (el búfer de LVGL, hw/lvgl_puerto, es
// aparte: va en la RAM interna, con DMA).

#pragma once

#include <stddef.h>

// n bytes en la PSRAM, sin inicializar; nullptr si no hay.
void *psram_pedir(size_t n);

// Suelta lo de psram_pedir() (nullptr no hace nada).
void psram_soltar(void *p);
