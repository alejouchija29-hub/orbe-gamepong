// sueno.cpp — Light sleep con despertar por la rueda o por tiempo (paso 43).
//
// El core de Arduino no trae CONFIG_PM_ENABLE (no hay sueño automático): se duerme a
// mano con esp_light_sleep_start(), con dos fuentes de despertar:
// - GPIO por nivel bajo en las dos líneas de la rueda (gpio_wakeup_enable() con
//   GPIO_INTR_LOW_LEVEL y esp_sleep_enable_gpio_wakeup()). En light sleep solo vale por
//   nivel, no por flanco; por eso hay que entrar con las dos en alto.
// - El temporizador del RTC (esp_sleep_enable_timer_wakeup(), en µs), para volver de
//   vez en cuando a leer la batería.
// Al salir se quitan las dos: así el resto del programa no ve nada distinto.

#include "sueno.h"

#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_timer.h>

#include "placa.h"

static bool s_alguna_baja() {
  return gpio_get_level((gpio_num_t)PIN_RUEDA_A) == 0 ||
         gpio_get_level((gpio_num_t)PIN_RUEDA_B) == 0;
}

Despertar sueno_dormir(uint32_t max_ms) {
  Despertar d;
  // Una placa en la que aún no se ha probado el light sleep (el P4: DSI y PSRAM) no duerme:
  // como si el chip lo rechazara. Allí además usb_hay_ordenador() siempre dice que sí.
  if (!PLACA_PUEDE_DORMIR) return d;
  gpio_wakeup_enable((gpio_num_t)PIN_RUEDA_A, GPIO_INTR_LOW_LEVEL);
  gpio_wakeup_enable((gpio_num_t)PIN_RUEDA_B, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((uint64_t)max_ms * 1000ULL);
  // esp_timer_get_time() (µs desde el arranque, en 64 bits) sigue contando dormida: ESP-IDF
  // le suma lo dormido al volver, con el reloj del RTC.
  const int64_t antes = esp_timer_get_time();
  const esp_err_t err = esp_light_sleep_start();
  if (err == ESP_OK) {
    d.dormido_ms = (uint32_t)((esp_timer_get_time() - antes) / 1000);
    // Por tiempo, pero con una línea ya baja: se está girando justo ahora. Cuenta como
    // la rueda (el paso lo recoge el muestreador al soltar).
    const bool tiempo = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
    d.causa = tiempo && !s_alguna_baja() ? CausaDespertar::Tiempo : CausaDespertar::Rueda;
  }
  // Rechazado (ESP_ERR_SLEEP_REJECT, o un tiempo demasiado corto): d sigue en Rechazado.
  gpio_wakeup_disable((gpio_num_t)PIN_RUEDA_A);
  gpio_wakeup_disable((gpio_num_t)PIN_RUEDA_B);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  return d;
}
