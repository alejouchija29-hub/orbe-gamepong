// usb.cpp (P4) — El protocolo va por el UART0, que llega al ordenador por el puente CH343 (el
// USB-C, del lado del P4). Un UART no sabe si hay alguien al otro lado ni se suelta del bus: el
// CH343 sigue enumerado aunque la placa duerma (lo alimenta el propio USB).

#include "../placa.h"
#if PLACA_P4  // todo el fichero: solo se compila para el P4

#include "../usb.h"
#include "bateria_p4.h"

#include <Arduino.h>
#include "esp_log.h"

void usb_serie_iniciar(size_t bufer_rx, size_t bufer_tx) {
  Serial.setRxBufferSize(bufer_rx);
  Serial.setTxBufferSize(bufer_tx);
  Serial.begin(115200);
  // Los avisos de ESP-IDF (ESP_LOGx) salen por el UART0, que aquí es el del protocolo: se colarían a
  // mitad de una línea JSON (p. ej. «E lcd.dsi: … underrun», 60 por segundo). Callados: lo nuestro
  // va por app/log.h.
  esp_log_level_set("*", ESP_LOG_NONE);
}

// Sin SOF, lo más parecido: si entra el VBUS (el AXP2101, en la última lectura de la batería). Con un
// cargador también dice que sí: con cualquier USB puesto el P4 no duerme, y dormido no se perdería
// lo que llegue por el UART. El S3 sí distingue el cargador.
bool usb_hay_ordenador() { return bateria_p4_hay_vbus(); }
void usb_soltar_bus() {}
void usb_volver_bus() {}

#endif  // PLACA_P4
