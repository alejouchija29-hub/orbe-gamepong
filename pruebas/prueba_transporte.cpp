// prueba_transporte.cpp — Qué transporte lee y cuál contesta (app/transporte, paso 77): el
// cambio solo entre líneas, que contesta el último, la salida a medias que no cambia y qué se
// limpia al perderse el BLE.

#include <string>

#include "comprobar.h"
#include "app/transporte.h"

// Mete un texto de v, byte a byte, mientras v pueda leer (como el .ino). Devuelve cuántos ha leído.
static size_t leer(Transporte &t, Via v, const std::string &texto, uint32_t ahora = 0) {
  size_t n = 0;
  for (char c : texto) {
    if (!t.acepta(v)) break;
    t.byte(v, c, ahora);
    n++;
  }
  return n;
}

static void prueba_turnos() {
  Transporte t;
  // Al empezar, los dos pueden leer y se contesta por el USB.
  COMPROBAR(t.acepta(Via::Usb) && t.acepta(Via::Ble));
  COMPROBAR(t.via_salida(0) == Via::Usb);

  // Una línea del BLE a medias: el USB espera; el BLE sigue.
  COMPROBAR(leer(t, Via::Ble, "{\"a\":") == 5);
  COMPROBAR(!t.acepta(Via::Usb) && t.acepta(Via::Ble));
  COMPROBAR(leer(t, Via::Usb, "xx") == 0);
  COMPROBAR(leer(t, Via::Ble, "1}\n") == 3);
  // Acabada: los dos pueden y se contesta por el BLE.
  COMPROBAR(t.acepta(Via::Usb) && t.ultimo() == Via::Ble);
  COMPROBAR(t.via_salida(0) == Via::Ble);

  // Ahora el USB habla, a medias: el BLE espera. Contesta el USB al acabar.
  COMPROBAR(leer(t, Via::Usb, "abc") == 3);
  COMPROBAR(!t.acepta(Via::Ble));
  COMPROBAR(t.via_salida(0) == Via::Ble);   // aún no ha completado ninguna: sigue el BLE
  COMPROBAR(leer(t, Via::Usb, "\n") == 1);
  COMPROBAR(t.via_salida(0) == Via::Usb);

  // '\r' y líneas vacías no dejan nada a medias.
  COMPROBAR(leer(t, Via::Ble, "\r") == 1 && t.acepta(Via::Usb));
  COMPROBAR(leer(t, Via::Ble, "\n") == 1);   // una línea vacía también «completa»
  COMPROBAR(t.acepta(Via::Usb));
}

static void prueba_salida_a_medias() {
  Transporte t;
  leer(t, Via::Ble, "a\n");
  COMPROBAR(t.via_salida(0) == Via::Ble);   // empieza una línea por BLE
  leer(t, Via::Usb, "b\n");                 // el USB completa otra mientras tanto
  COMPROBAR(t.ultimo() == Via::Usb);
  // Con la línea de delante a medias (hecho > 0) sigue por el BLE...
  COMPROBAR(t.via_salida(100) == Via::Ble);
  // ...y al acabarla (hecho == 0) la siguiente ya sale por el USB.
  COMPROBAR(t.via_salida(0) == Via::Usb);
}

static void prueba_perdida() {
  // Línea de entrada a medias del BLE: se descarta, y el USB puede leer.
  Transporte t;
  leer(t, Via::Ble, "{\"ab");
  Transporte::Perdida p = t.perdido_ble();
  COMPROBAR(p.entrada_a_medias && !p.era_el_ultimo && !p.salida_suya);
  COMPROBAR(t.acepta(Via::Usb));

  // El BLE era el último y su salida iba por él: vuelve todo al USB.
  leer(t, Via::Ble, "x\n");
  COMPROBAR(t.via_salida(0) == Via::Ble);
  p = t.perdido_ble();
  COMPROBAR(!p.entrada_a_medias && p.era_el_ultimo && p.salida_suya);
  COMPROBAR(t.via_salida(0) == Via::Usb && t.ultimo() == Via::Usb);

  // Si el USB habla a medias y se pierde el BLE, el USB conserva su línea.
  leer(t, Via::Usb, "abc");
  p = t.perdido_ble();
  COMPROBAR(!p.entrada_a_medias && !p.era_el_ultimo && !p.salida_suya);
  COMPROBAR(t.a_medias(Via::Usb));
}

// Una línea a medias que no avanza caduca a los TRANSPORTE_LINEA_MS y el otro transporte toma el
// turno; cada byte nuevo reinicia la cuenta; con la vuelta de millis().
static void prueba_caducidad() {
  Via v = Via::Usb;
  Transporte t;
  COMPROBAR(!t.caduca(100000, v));   // sin línea a medias, nada
  leer(t, Via::Ble, "{\"a", 1000);
  COMPROBAR(!t.acepta(Via::Usb));
  COMPROBAR(!t.caduca(1000 + TRANSPORTE_LINEA_MS - 1, v));
  leer(t, Via::Ble, "b", 2500);   // un byte nuevo reinicia la cuenta
  COMPROBAR(!t.caduca(2500 + TRANSPORTE_LINEA_MS - 1, v));
  COMPROBAR(t.caduca(2500 + TRANSPORTE_LINEA_MS, v) && v == Via::Ble);
  COMPROBAR(t.acepta(Via::Usb) && !t.a_medias(Via::Ble));
  COMPROBAR(!t.caduca(99999, v));   // una vez
  // Del USB, al revés.
  leer(t, Via::Usb, "x", 10000);
  COMPROBAR(t.caduca(10000 + TRANSPORTE_LINEA_MS, v) && v == Via::Usb && t.acepta(Via::Ble));
  // Una línea completa no caduca.
  leer(t, Via::Ble, "ok\n", 20000);
  COMPROBAR(!t.caduca(20000 + 10 * TRANSPORTE_LINEA_MS, v));
  // Con la vuelta de millis().
  const uint32_t casi = 0xFFFFFFFFu - 500;
  leer(t, Via::Usb, "{", casi);
  COMPROBAR(!t.caduca(casi + 1000, v));
  COMPROBAR(t.caduca(casi + TRANSPORTE_LINEA_MS, v) && v == Via::Usb);
}

int main() {
  prueba_caducidad();
  prueba_turnos();
  prueba_salida_a_medias();
  prueba_perdida();
  return comprobar_resumen("prueba_transporte");
}
