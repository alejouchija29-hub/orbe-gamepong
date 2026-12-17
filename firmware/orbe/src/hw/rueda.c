// rueda.c — Lectura de la rueda por muestreo periódico.
//
// La rueda NO es un encoder en cuadratura: es un interruptor bidireccional
// (Alps SSCM110100). Al girar hacia un lado se cierra el contacto A y hacia
// el otro el B (PIN_RUEDA_A/B de placa.h). Ambas líneas son activas en bajo y tienen pull-up
// en la placa, en la S3 y en el P4 (esquemáticos de Waveshare). Algoritmo de la demo
// 04_Encoder_Test (bidi_switch_knob.c).

#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rueda.h"
#include "placa.h"

// Pines PIN_RUEDA_A (+1) y PIN_RUEDA_B (−1) en placa.h.
#define RUEDA_INVERTIR      0      // ponlo a 1 si la rueda cuenta al revés
#define RUEDA_PERIODO_US    3000   // la demo muestrea cada 3 ms
#define RUEDA_MUESTRAS_BAJO 2      // lecturas bajas seguidas para aceptar un paso (antirrebote)

// Estado de una línea: último nivel leído y cuántas muestras seguidas lleva en bajo.
typedef struct {
  int pin;
  int sentido;
  int previo;
  uint8_t bajos;
} linea_t;

static linea_t s_lineas[2] = {
  {PIN_RUEDA_A, RUEDA_INVERTIR ? -1 : +1, 1, 0},
  {PIN_RUEDA_B, RUEDA_INVERTIR ? +1 : -1, 1, 0},
};

// Lo escribe la tarea del esp_timer y lo lee loop(): hay que protegerlo.
static int s_pasos = 0;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static esp_timer_handle_t s_timer = NULL;

// Un paso cuenta al SOLTAR (la línea vuelve a alto) y solo si estuvo baja al menos
// RUEDA_MUESTRAS_BAJO lecturas: así un rebote corto del contacto no suma nada.
static void procesar(linea_t *l) {
  int nivel = gpio_get_level(l->pin);
  if (nivel == 0) {
    if (l->bajos < 255) l->bajos++;   // saturado para que no dé la vuelta
  } else {
    if (l->previo == 0 && l->bajos >= RUEDA_MUESTRAS_BAJO) {
      taskENTER_CRITICAL(&s_mux);
      s_pasos += l->sentido;
      taskEXIT_CRITICAL(&s_mux);
    }
    l->bajos = 0;
  }
  l->previo = nivel;
}

// Callback del esp_timer. Con ESP_TIMER_TASK corre en la tarea del timer, no en una
// interrupción, así que funciona aunque loop() esté ocupado pintando la pantalla.
static void muestrear(void *arg) {
  (void)arg;
  procesar(&s_lineas[0]);
  procesar(&s_lineas[1]);
}

esp_err_t rueda_iniciar(void) {
  // Entradas con pull-up interna además de la externa: no estorba y evita líneas flotando.
  gpio_config_t cfg = {
    .pin_bit_mask = (1ULL << PIN_RUEDA_A) | (1ULL << PIN_RUEDA_B),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE,
  };
  esp_err_t err = gpio_config(&cfg);
  if (err != ESP_OK) return err;

  for (int i = 0; i < 2; i++) {
    s_lineas[i].previo = gpio_get_level(s_lineas[i].pin);
    s_lineas[i].bajos = 0;
  }

  // El core de Arduino solo admite ESP_TIMER_TASK (no ESP_TIMER_ISR).
  const esp_timer_create_args_t args = {
    .callback = muestrear,
    .arg = NULL,
    .dispatch_method = ESP_TIMER_TASK,
    .name = "rueda",
    .skip_unhandled_events = true,
  };
  err = esp_timer_create(&args, &s_timer);
  if (err != ESP_OK) return err;
  return esp_timer_start_periodic(s_timer, RUEDA_PERIODO_US);
}

int rueda_tomar_pasos(void) {
  taskENTER_CRITICAL(&s_mux);
  int pasos = s_pasos;
  s_pasos = 0;
  taskEXIT_CRITICAL(&s_mux);
  return pasos;
}

bool rueda_en_reposo(void) {
  // Primero las líneas tal como están ahora (el muestreador las mira cada 3 ms).
  if (gpio_get_level(PIN_RUEDA_A) == 0 || gpio_get_level(PIN_RUEDA_B) == 0) return false;
  // Lo que lleva el muestreador: previo y bajos solo los escribe la tarea del esp_timer
  // y son de un byte o una palabra (se leen de una vez); s_pasos, dentro del mux, como
  // en rueda_tomar_pasos().
  bool reposo = true;
  for (int i = 0; i < 2; i++) {
    if (s_lineas[i].previo != 1 || s_lineas[i].bajos != 0) reposo = false;
  }
  taskENTER_CRITICAL(&s_mux);
  if (s_pasos != 0) reposo = false;
  taskEXIT_CRITICAL(&s_mux);
  return reposo;
}
