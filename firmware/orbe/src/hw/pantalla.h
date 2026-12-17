// pantalla.h — La pantalla, igual en todas las placas, sin LVGL: arrancarla, dibujar una franja,
// encenderla y dormirla. Cada placa la implementa en su carpeta (la S3, el ST77916 por QSPI, en C:
// hw/s3/pantalla.c); extern "C" permite llamarla desde C++. PANTALLA_ANCHO × PANTALLA_ALTO es lo
// que dibuja LVGL (la interfaz), aunque el panel de otra placa sea mayor.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PANTALLA_ANCHO 360
#define PANTALLA_ALTO  360

// Filas máximas por envío. Un búfer de pantalla entera (360x360x2 = 253 KB) no cabe
// en la RAM interna con DMA; una franja de 40 filas ocupa solo 28,8 KB.
#define PANTALLA_FRANJA_ALTO 40

// Inicializa el bus y el panel (en la S3: QSPI, reset y tabla de init) y lo deja listo.
// No toca la retroiluminación: eso va en retroiluminacion.cpp.
esp_err_t pantalla_iniciar(void);

// Una línea para el log: el panel, su bus y su tamaño (tras pantalla_iniciar()).
void pantalla_describir(char *texto, size_t tam);

// Envía un rectángulo [x0, x1) x [y0, y1) de píxeles RGB565 (bytes ya intercambiados).
// Espera a que el DMA termine, así el búfer se puede reutilizar al volver.
// El controlador quiere coordenadas pares: x0, y0, x1 e y1 deben serlo.
esp_err_t pantalla_dibujar(int x0, int y0, int x1, int y1, const uint16_t *pixeles);

// Enciende (true) o apaga (false) la imagen del panel con DISPON/DISPOFF. Apagada, el
// panel deja de sacar la imagen a los píxeles (menos consumo), pero sigue despierto: la
// GRAM se conserva y se puede seguir dibujando en ella, así que al encender sale la
// imagen al día. No toca la retroiluminación: apágala antes y enciéndela después.
esp_err_t pantalla_encender(bool encender);

// Duerme (true: SLPIN, 0x10) o despierta (false: SLPOUT, 0x11) el panel. Dormido gasta
// aún menos que con DISPOFF: para el oscilador y la fuente interna de los píxeles. La
// GRAM se conserva, pero no conviene fiarse de ella: al despertar, repintar todo.
// No espera nada: tras SLPOUT hay que dejar PANTALLA_SLPOUT_MS antes de DISPON (y antes
// de otro SLPIN), y tras SLPIN 5 ms antes de otro comando; eso lo cuenta quien llama, sin
// delay(). Llamar con la imagen ya apagada (DISPOFF) y la luz a 0.
esp_err_t pantalla_dormir(bool dormir);

// Lo que pide el panel tras SLPOUT antes de DISPON: los 120 ms que lleva el 0x11 en la
// tabla de init de Waveshare (terceros/waveshare/st77916_init.c, {0x11, ..., 120}).
#define PANTALLA_SLPOUT_MS 120

#ifdef __cplusplus
}
#endif
