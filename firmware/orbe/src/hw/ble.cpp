// ble.cpp — El Bluetooth (BLE) como segundo «cable» del protocolo. Ver ble.h. Aquí vive también
// ble_pila (ble_pila.h, Scrolls fase 2): arrancar la librería una vez, para el periférico o el
// central (hw/ble_central), lo que llegue primero.

#include "ble.h"
#include "ble_pila.h"
#include "placa.h"

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <esp_mac.h>
#include <host/ble_gap.h>
#include <host/ble_gatt.h>
#include <host/ble_hs.h>
#include <host/ble_hs_mbuf.h>

// Lo que tocan a la vez la tarea de NimBLE (callbacks) y loop(), siempre dentro de s_cerrojo.
static portMUX_TYPE s_cerrojo = portMUX_INITIALIZER_UNLOCKED;
static uint8_t s_anillo[BLE_ANILLO];
static size_t s_cabeza = 0;   // dónde escribe el callback
static size_t s_cola = 0;     // dónde lee loop()
static volatile uint16_t s_conexion = BLE_HS_CONN_HANDLE_NONE;
static volatile bool s_suscrito = false;
static volatile uint16_t s_mtu = 0;
static volatile uint32_t s_conexiones = 0;
static volatile bool s_anunciando = false;
static CuentasBle s_cuentas = {};

// Tres cosas distintas: s_pila es que la librería está viva (BLEDevice::init() ya hecho, por el
// periférico o por el central: ble_pila_iniciar()); s_iniciado, que el servidor y su servicio ya
// están creados (el primer SÍ); s_activo, que el ajuste está en SÍ (se anuncia y se aceptan
// enlaces). s_activo lo lee también el callback de conexión (tarea de NimBLE).
static bool s_pila = false;
static bool s_iniciado = false;
static volatile bool s_activo = false;
static BLECharacteristic *s_tx = nullptr;

// El MTU que se pide (el máximo de ATT). Lo que salga lo decide también el ordenador.
static constexpr uint16_t BLE_MTU_PEDIDO = 517;

class AlServidor : public BLEServerCallbacks {
  void onConnect(BLEServer *servidor, ble_gap_conn_desc *desc) override {
    (void)servidor;
    if (!s_activo) {
      // Un enlace que se ha cruzado con el NO (llegó justo cuando se dejaba de anunciar): se corta
      // y no se apunta. NimBLE ya ha dejado de anunciarse al aceptarlo.
      s_anunciando = false;
      ble_gap_terminate(desc->conn_handle, BLE_ERR_REM_USER_CONN_TERM);
      return;
    }
    portENTER_CRITICAL(&s_cerrojo);
    s_conexion = desc->conn_handle;
    s_suscrito = false;
    s_mtu = 23;
    s_cabeza = s_cola = 0;
    s_conexiones = s_conexiones + 1;
    s_anunciando = false;   // NimBLE deja de anunciarse al aceptar un enlace
    portEXIT_CRITICAL(&s_cerrojo);
    // Paquetes largos (Data Length Extension: 251 bytes por paquete del enlace en vez de 27)
    // e intervalo corto (7,5–15 ms): lo que más sube la velocidad. El ordenador puede no
    // aceptarlo; da igual, solo va más lento.
    ble_gap_set_data_len(desc->conn_handle, 251, 2120);
    struct ble_gap_upd_params p = {};
    p.itvl_min = 6;              // × 1,25 ms
    p.itvl_max = 12;
    p.latency = 0;
    p.supervision_timeout = 400; // × 10 ms
    ble_gap_update_params(desc->conn_handle, &p);
  }

  void onDisconnect(BLEServer *servidor, ble_gap_conn_desc *desc) override {
    (void)servidor;
    portENTER_CRITICAL(&s_cerrojo);
    // Solo si es el enlace apuntado: el que se cortó en onConnect (cruzado con un NO) no lo es.
    if (desc->conn_handle == s_conexion) {
      s_conexion = BLE_HS_CONN_HANDLE_NONE;
      s_suscrito = false;
      s_mtu = 0;
    }
    portEXIT_CRITICAL(&s_cerrojo);
    // Sin volver a anunciarse: lo decide el .ino (ble_anunciar()), según el ajuste, el sueño y
    // la espera tras un NO.
  }

  void onMtuChanged(BLEServer *servidor, ble_gap_conn_desc *desc, uint16_t mtu) override {
    (void)servidor;
    (void)desc;
    s_mtu = mtu;
  }
};

class AlRx : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c, ble_gap_conn_desc *desc) override {
    (void)desc;
    const String v = c->getValue();
    const size_t n = v.length();
    const uint8_t *p = reinterpret_cast<const uint8_t *>(v.c_str());
    portENTER_CRITICAL(&s_cerrojo);
    for (size_t i = 0; i < n; i++) {
      const size_t siguiente = (s_cabeza + 1) % BLE_ANILLO;
      if (siguiente == s_cola) {
        s_cuentas.perdidos += (uint32_t)(n - i);
        break;
      }
      s_anillo[s_cabeza] = p[i];
      s_cabeza = siguiente;
      s_cuentas.recibidos++;
    }
    portEXIT_CRITICAL(&s_cerrojo);
  }
};

class AlTx : public BLECharacteristicCallbacks {
  void onSubscribe(BLECharacteristic *c, ble_gap_conn_desc *desc, uint16_t valor) override {
    (void)c;
    (void)desc;
    s_suscrito = (valor & 1) != 0;   // 1 = notificaciones
  }
};

// Sin new: BLEServer no los libera (y cada encendido pediría otros).
static AlServidor s_al_servidor;
static AlRx s_al_rx;
static AlTx s_al_tx;

void ble_nombre(char (&nombre)[BLE_NOMBRE_TAM]) {
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_BT);
  snprintf(nombre, sizeof(nombre), "ORBE-%02X%02X", mac[4], mac[5]);
}

bool ble_pila_iniciar(const char *nombre) {
  if (s_pila) return true;
  // Una placa sin BLE (PLACA_TIENE_BLE 0, el P4) nunca arranca la librería: el periférico y el
  // central fallan como si init() fallara (el .ino lo apunta en el log) y la placa sigue igual. El
  // gestor esconde BLUETOOTH e IMPRESORA, así que solo llega aquí con un ajuste viejo.
  if (!PLACA_TIENE_BLE) return false;
  // Solo la primera vez: la librería se inicia una vez y se reutiliza (ver ble_apagar()). Si la
  // arranca el central (la impresora), el nombre es el mismo "ORBE-XXXX": el anuncio de un SÍ
  // posterior sale con él.
  if (!BLEDevice::init(nombre)) return false;
  BLEDevice::setMTU(BLE_MTU_PEDIDO);
  s_pila = true;
  return true;
}

bool ble_pila_iniciada() {
  return s_pila;
}

bool ble_encender(const char *nombre) {
  if (s_activo) return true;
  if (!s_iniciado) {
    // Solo la primera vez: la librería (si el central no la ha arrancado ya) y el servidor.
    if (!ble_pila_iniciar(nombre)) return false;

    BLEServer *servidor = BLEDevice::createServer();
    if (servidor == nullptr) {
      // Sin servidor no hay enlace, pero la librería se queda viva: sin deinit(), que con el
      // central en marcha mataría su cliente (y en el core 3.3.12 no es seguro, ver ble_apagar()).
      return false;
    }
    servidor->setCallbacks(&s_al_servidor);
    BLEService *servicio = servidor->createService(BLE_SERVICIO_UUID);
    BLECharacteristic *rx = servicio->createCharacteristic(
        BLE_RX_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
    rx->setCallbacks(&s_al_rx);
    s_tx = servicio->createCharacteristic(BLE_TX_UUID, BLECharacteristic::PROPERTY_NOTIFY);
    s_tx->setCallbacks(&s_al_tx);
    servicio->start();

    BLEAdvertising *anuncio = BLEDevice::getAdvertising();
    anuncio->addServiceUUID(BLE_SERVICIO_UUID);
    anuncio->setScanResponse(true);   // el nombre va en la respuesta (el UUID de 128 bits llena el anuncio)
    s_iniciado = true;
  }

  // El enlace (s_conexion, s_suscrito, s_mtu) no se toca: lo llevan los callbacks, y uno que
  // cortó el NO anterior puede no haber caído aún (su DISCONNECT lo limpia).
  portENTER_CRITICAL(&s_cerrojo);
  s_cabeza = s_cola = 0;
  portEXIT_CRITICAL(&s_cerrojo);
  s_activo = true;
  return true;
}

void ble_apagar() {
  if (!s_activo) return;
  // NO calla, pero NO para la librería: sin BLEDevice::deinit() (0.77.1). Dos motivos:
  // - En el core 3.3.12, deinit() borra m_pServer ANTES de nimble_port_stop(). Con alguien
  //   enlazado, nimble_port_stop() corta el enlace y espera su DISCONNECT, que entra en
  //   BLEServer::handleGATTServerEvent con el servidor ya borrado (el arg de ble_gap_adv_start):
  //   uso tras liberar y doble free en removePeerDevice(), el heap queda corrupto y la placa cae
  //   más tarde, en otro desenlace (Guru con 0xbaad5678, el canario del heap).
  // - Cada vuelta init/deinit pierde ~1,7 KB de RAM interna (BLEServiceMap no borra los servicios).
  // El precio: tras el primer SÍ, la RAM del BLE (~75 KB) no vuelve hasta reiniciar, aunque el
  // ajuste pase a NO. Es el régimen de siempre con SÍ, y el SÍ siguiente es instantáneo.
  ble_anunciar(false);
  s_activo = false;   // desde aquí, onConnect corta cualquier enlace que se cruce
  const uint16_t c = s_conexion;
  if (c != BLE_HS_CONN_HANDLE_NONE) ble_gap_terminate(c, BLE_ERR_REM_USER_CONN_TERM);
  ble_vaciar();
}

bool ble_encendido() {
  return s_activo;
}

void ble_anunciar(bool si) {
  if (!s_activo || si == s_anunciando) return;
  if (si) {
    if (s_conexion != BLE_HS_CONN_HANDLE_NONE) return;   // con alguien enlazado no se anuncia
    BLEDevice::startAdvertising();
  } else {
    BLEDevice::stopAdvertising();
  }
  s_anunciando = si;
}

bool ble_anunciando() {
  return s_anunciando;
}

void ble_desconectar() {
  const uint16_t c = s_conexion;
  if (!s_iniciado || c == BLE_HS_CONN_HANDLE_NONE) return;
  ble_gap_terminate(c, BLE_ERR_REM_USER_CONN_TERM);
}

void ble_vaciar() {
  portENTER_CRITICAL(&s_cerrojo);
  s_cola = s_cabeza;
  portEXIT_CRITICAL(&s_cerrojo);
}

EstadoBle ble_estado() {
  EstadoBle e;
  portENTER_CRITICAL(&s_cerrojo);
  e.enlazado = s_conexion != BLE_HS_CONN_HANDLE_NONE;
  e.suscrito = e.enlazado && s_suscrito;
  e.mtu = s_mtu;
  e.conexiones = s_conexiones;
  portEXIT_CRITICAL(&s_cerrojo);
  return e;
}

int ble_leer() {
  int c = -1;
  portENTER_CRITICAL(&s_cerrojo);
  if (s_cola != s_cabeza) {
    c = s_anillo[s_cola];
    s_cola = (s_cola + 1) % BLE_ANILLO;
  }
  portEXIT_CRITICAL(&s_cerrojo);
  return c;
}

int ble_ver() {
  int c = -1;
  portENTER_CRITICAL(&s_cerrojo);
  if (s_cola != s_cabeza) c = s_anillo[s_cola];
  portEXIT_CRITICAL(&s_cerrojo);
  return c;
}

size_t ble_escribir(const uint8_t *p, size_t n) {
  if (!s_activo || s_tx == nullptr || n == 0) return 0;
  const EstadoBle e = ble_estado();
  if (!e.suscrito) return 0;
  const size_t max = e.mtu > 3 ? (size_t)(e.mtu - 3) : 20;
  if (n > max) n = max;
  os_mbuf *om = ble_hs_mbuf_from_flat(p, (uint16_t)n);
  if (om == nullptr) {
    s_cuentas.llenos++;
    return 0;
  }
  // ble_gatts_notify_custom libera om tanto si va bien como si falla.
  const int rc = ble_gatts_notify_custom(s_conexion, s_tx->getHandle(), om);
  if (rc != 0) {
    s_cuentas.llenos++;
    return 0;
  }
  s_cuentas.enviados += (uint32_t)n;
  return n;
}

CuentasBle ble_cuentas() {
  portENTER_CRITICAL(&s_cerrojo);
  const CuentasBle c = s_cuentas;
  portEXIT_CRITICAL(&s_cerrojo);
  return c;
}
