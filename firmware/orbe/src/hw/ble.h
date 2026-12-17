// ble.h — El Bluetooth (BLE) como segundo «cable» del protocolo (paso 77). El único sitio que
// toca el BLE (ejecutar.sh vigila que BLEDevice.h y host/ble_* no se incluyan en otro lado).
//
// La placa se anuncia como "ORBE-XXXX" (los dos últimos bytes de la MAC de BT) con un servicio
// propio y dos características, como un puerto serie:
// - RX: lo que escribe el ordenador (con respuesta: sin ella Chrome en macOS pierde datos sin
//   avisar). Los bytes entran en un anillo; ble_leer() los saca desde loop().
// - TX: lo que manda la placa, por notificaciones de como mucho MTU − 3 bytes.
// Por encima va el mismo protocolo que por el USB (líneas JSON-RPC con "\n"): ni el protocolo
// ni su formato cambian, solo el transporte (app/transporte decide cuál lee y por cuál contesta).
// Los UUID se copian a mano en la web (static/comun/codigo/ble.js) y en docs/protocol.md; este
// fichero está en PORTADOS de sincronizar_firmware.py: si cambia, hay que mirarlos.
//
// Qué es «conectada»: hay dos cosas distintas. ENLAZADO es el enlace GATT (alguien se ha
// conectado): manda para la pregunta de la placa, la política (app/enlace_ble) y el sueño. SUSCRITO
// es que ese alguien ha pedido las notificaciones de TX: hace falta para escribirle. La web puede
// soltar las notificaciones entre operación y operación sin dejar de estar enlazada.
//
// Encender y apagar en marcha (el ajuste BLUETOOTH de DISPOSITIVO):
// - ble_encender() hace BLEDevice::init() y crea el servicio SOLO la primera vez; después solo
//   vuelve a aceptar enlaces (anunciarse lo decide el .ino). ble_apagar() calla: deja de
//   anunciarse y corta el enlace, sin BLEDevice::deinit() (0.77.1: en el core 3.3.12 deinit()
//   borra el servidor antes de parar NimBLE y el DISCONNECT entra en él ya liberado; además perdía
//   ~1,7 KB por vuelta). La memoria del BLE (~75 KB de RAM interna tras el primer SÍ) vuelve al
//   reiniciar. Los ~35 KB del controlador no vuelven nunca: el core no los libera si la librería
//   BLE está enlazada (esp32-hal-alloc-ble-mem.h).
// - init() BLOQUEA unos 250 ms (espera a que NimBLE sincronice y hace un vTaskDelay(200)), solo el
//   primer SÍ: quien llama lo hace desde loop() y con antirrebote (app/enlace_ble, AjusteBle),
//   nunca en cada giro. Los callbacks son objetos estáticos (sin new).
//
// Los callbacks de NimBLE corren en su propia tarea, no en loop(): ahí solo se copian bytes y se
// apuntan estados (con sección crítica). Todo lo demás, desde loop().
// Dormida la placa no se anuncia (ui/sueno.h): quien lo decide es el .ino con ble_anunciar().

#pragma once

#include <stddef.h>
#include <stdint.h>

// UUID del servicio y de las características (inventados para Orbe, versión 4 aleatoria).
#define BLE_SERVICIO_UUID "6f72be00-5d1a-4c3e-9b8e-0a1c2d3e4f50"
#define BLE_RX_UUID       "6f72be01-5d1a-4c3e-9b8e-0a1c2d3e4f50"
#define BLE_TX_UUID       "6f72be02-5d1a-4c3e-9b8e-0a1c2d3e4f50"

// Lo que entra por RX y aún no se ha leído (una petición es de hasta 512 bytes y el ordenador
// espera la respuesta antes de mandar la siguiente).
constexpr size_t BLE_ANILLO = 2048;

// Lo que mide "ORBE-XXXX" con su '\0'.
constexpr size_t BLE_NOMBRE_TAM = 10;

// Escribe en nombre "ORBE-XXXX" (de la MAC de BT: esp_read_mac, que no inicia nada), para que la
// página del menú lo pueda enseñar antes de encender.
void ble_nombre(char (&nombre)[BLE_NOMBRE_TAM]);

// La primera vez inicia el BLE con ese nombre, crea el servicio y deja listo el anuncio (bloquea
// ~250 ms); las siguientes solo vuelve a aceptar enlaces. Sin anunciar: eso es ble_anunciar().
// false si no se pudo (queda apagado). Solo desde loop().
bool ble_encender(const char *nombre);

// Calla: deja de anunciarse, corta el enlace (si lo hay) y tira lo recibido; un enlace que se
// cruce después se corta solo. La librería sigue viva y su memoria vuelve al reiniciar. No hace
// nada si ya está apagado.
void ble_apagar();

// El ajuste en SÍ (ble_encender() hecho y sin ble_apagar() después).
bool ble_encendido();

// Empieza (true) o deja de (false) anunciarse. No hace nada apagado o si ya está así. Con alguien
// enlazado no se anuncia (NimBLE lo para solo al aceptar un enlace).
void ble_anunciar(bool si);
bool ble_anunciando();

// Corta el enlace con quien esté conectado (el nombre del log: rechazar o plazo vencido).
void ble_desconectar();

// Tira lo que haya en el anillo de RX sin leerlo.
void ble_vaciar();

struct EstadoBle {
  bool enlazado;          // hay un ordenador enlazado (GATT)
  bool suscrito;          // y suscrito a TX: ya se le puede escribir
  uint16_t mtu;           // el negociado (23 si aún no), o 0 sin enlace
  uint32_t conexiones;    // cuántos enlaces se han hecho desde el arranque: una reconexión
                          // rápida entre dos vueltas cambia este número aunque enlazado siga true
};
EstadoBle ble_estado();

// El siguiente byte recibido, o −1 si no hay. Solo desde loop().
int ble_leer();
// Lo mismo sin sacarlo del anillo (app/transporte decide si ese transporte puede leer ahora).
int ble_ver();

// Manda hasta n bytes en una notificación (como mucho MTU − 3). Devuelve cuántos ha aceptado
// NimBLE: 0 si ahora no caben (se reintenta en la vuelta siguiente) o si no hay nadie suscrito.
// Solo desde loop().
size_t ble_escribir(const uint8_t *p, size_t n);

// Cuentas para el log: bytes recibidos, bytes enviados, bytes perdidos porque el anillo estaba
// lleno, y veces que un trozo no cupo.
struct CuentasBle {
  uint32_t recibidos;
  uint32_t enviados;
  uint32_t perdidos;
  uint32_t llenos;
};
CuentasBle ble_cuentas();
