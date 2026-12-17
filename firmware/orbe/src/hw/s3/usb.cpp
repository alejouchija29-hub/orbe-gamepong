// usb.cpp — Si hay un ordenador al otro lado del USB, y soltar y volver al bus.
//
// Con "USB CDC On Boot" el Serial es el HWCDC del core (el USB Serial/JTAG del S3), y
// Serial.isPlugged() devuelve usb_serial_jtag_is_connected() de ESP-IDF: un bool que un
// tick hook del sistema pone a false si no han llegado SOF en ~3 ms. No lee registros ni
// espera; por eso es barato y, a la vez, puede parpadear (ver usb.h).
// Soltar y volver tocan el pull override del PHY interno (los pull-up y pull-down de D+
// y D-), con las funciones de bajo nivel (hal/usb_serial_jtag_ll.h) de ESP-IDF.

#include "../placa.h"
#if PLACA_S3  // todo el fichero: solo se compila para la S3

#include "../usb.h"

#include <Arduino.h>
#include <hal/usb_serial_jtag_ll.h>   // pull override del PHY (soltar y volver al bus)

void usb_serie_iniciar(size_t bufer_rx, size_t bufer_tx) {
  Serial.setRxBufferSize(bufer_rx);
  Serial.setTxBufferSize(bufer_tx);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);   // solo existe en el HWCDC (y en el USBCDC), no en un UART
}

bool usb_hay_ordenador() {
  return Serial.isPlugged();
}

void usb_soltar_bus() {
  // Ninguna resistencia en D+ ni en D-: sin el pull-up de D+ (el que dice "hay un
  // dispositivo de full speed"), el ordenador ve las dos líneas abajo por sus pull-down
  // de 15 kΩ y da el dispositivo por desconectado. Lo pendiente de enviar se pierde.
  const usb_serial_jtag_pull_override_vals_t sueltas = {
      .dp_pu = false, .dm_pu = false, .dp_pd = false, .dm_pd = false};
  usb_serial_jtag_ll_phy_enable_pull_override(&sueltas);
}

void usb_volver_bus() {
  // Quitar el override no basta (probado en placa): el bit del pull-up de D+ se queda a
  // 0 y el ordenador no la vuelve a ver. Primero los valores de serie (pull-up en D+,
  // nada más) y el pad activo; después, el control vuelve al hardware.
  const usb_serial_jtag_pull_override_vals_t de_serie = {
      .dp_pu = true, .dm_pu = false, .dp_pd = false, .dm_pd = false};
  usb_serial_jtag_ll_phy_enable_pull_override(&de_serie);
  usb_serial_jtag_ll_phy_enable_pad(true);
  usb_serial_jtag_ll_phy_disable_pull_override();
}

#endif  // PLACA_S3
