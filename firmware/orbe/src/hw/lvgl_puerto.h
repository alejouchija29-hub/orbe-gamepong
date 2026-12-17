// lvgl_puerto.h — Puente entre LVGL 9.6 y la pantalla ST77916 (pantalla.c).
// LVGL dibuja en un búfer de franja y este módulo lo envía al panel.
// Todas las llamadas a lv_* se hacen desde loop() (un solo hilo): LVGL no es
// seguro con varios hilos y así no hacen falta mutex.

#pragma once

#include <stdint.h>
#include "esp_err.h"

// Arranca LVGL y registra la pantalla. Llamar después de pantalla_iniciar().
// Reserva el búfer de dibujo (una franja) en RAM interna con DMA.
// Devuelve false si no hay memoria para el búfer o LVGL no puede crear la
// pantalla. Si ya estaba iniciado, no hace nada y devuelve true.
bool lvgl_puerto_iniciar();

// Dibuja ya todo lo pendiente (lv_refr_now). Sirve para tener el primer
// fotograma en el panel antes de encender la retroiluminación.
void lvgl_puerto_refrescar_ya();

// Atiende a LVGL (lv_timer_handler): redibuja lo que haya cambiado, animaciones…
// Hay que llamarlo en cada vuelta de loop(). Devuelve los ms hasta la próxima tarea.
// Con LVGL_PUERTO_MEDIR_REFRESCO a 1 (lvgl_puerto.cpp), al acabar cada racha de
// refrescos escribe por el Serial cuántos ha habido, a cuántos FPS y cuánto ha tardado
// cada uno en dibujar y en enviarse al panel.
uint32_t lvgl_puerto_atender();

// Marca para repintar entera la pantalla activa y lv_layer_top() (la batería): el
// siguiente refresco lo manda todo al panel. Para cuando el panel sale de SLPIN y su
// imagen puede no estar al día. Desde loop().
void lvgl_puerto_invalidar_todo();

// Con el panel dormido (SLPIN) o despertando (dormido = true), lo que LVGL pinte no se
// manda al panel. Al volver a false, invalidar todo y refrescar: lo pintado mientras
// tanto no ha llegado. Desde loop().
void lvgl_puerto_panel_dormido(bool dormido);

// Registra el táctil (tactil.h) como puntero de LVGL: LVGL lo lee solo, desde
// lvgl_puerto_atender(), y con eso ya funcionan los toques, las pulsaciones largas…
// Llamar después de lvgl_puerto_iniciar() y de un tactil_iniciar() que haya ido bien.
// Devuelve false si LVGL no está iniciado o lv_indev_create() falla (sin memoria).
// Si ya estaba registrado, no hace nada y devuelve true.
bool lvgl_puerto_registrar_tactil();

// true si desde la última llamada se ha leído al menos una vez el dedo apoyado, haya
// llegado a LVGL o no (también mientras está dormido o ignorando un toque). Es la
// "actividad" del táctil para apagar la pantalla por inactividad: mantener el dedo
// apoyado también cuenta. LVGL lee el táctil cada LV_DEF_REFR_PERIOD ms (33), dentro de
// lvgl_puerto_atender(): llamar después de él. Sin táctil registrado, siempre false.
bool lvgl_puerto_tomar_toque();

// Con la pantalla apagada (dormido = true) LVGL no ve ningún toque: el primer dedo que
// se apoye la despierta y, hasta que se levante de verdad, a LVGL le llega "suelto".
// Así ese toque no acaba en un clic, un gesto ni una pulsación larga, aunque entretanto
// se vuelva a poner dormido = false (la pantalla ya se ha encendido) con el dedo aún
// apoyado. El toque sí cuenta en lvgl_puerto_tomar_toque(). Desde loop().
void lvgl_puerto_tactil_dormido(bool dormido);

// Lo que hay que mantener el dedo para que LVGL lo cuente como pulsación larga, en ms
// (LVGL_PUERTO_PULSACION_LARGA_MS): hasta ahí se llena el anillo de mantener (paso 53.8).
uint32_t lvgl_puerto_pulsacion_larga_ms();

// Último error de pantalla_dibujar() durante el volcado, o ESP_OK si no hubo.
// Al leerlo se vuelve a poner a ESP_OK.
esp_err_t lvgl_puerto_tomar_error();
