// ble_central.cpp — La placa como central BLE (Scrolls, fase 2). Ver ble_central.h.

#include "ble_central.h"

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <host/ble_att.h>
#include <host/ble_gap.h>
#include <host/ble_gatt.h>
#include <host/ble_hs.h>
#include <host/ble_hs_id.h>
#include <host/ble_hs_mbuf.h>
#include <host/ble_uuid.h>
#include <string.h>

#include "ble_pila.h"

// Lo que tocan a la vez la tarea de NimBLE (callbacks) y loop(), siempre dentro de s_cerrojo.
static portMUX_TYPE s_cerrojo = portMUX_INITIALIZER_UNLOCKED;

// --- Buscar ---
// La búsqueda dura siempre lo pedido (Scrolls, fases 4 y 5: con varias, se elige la de mejor señal,
// impresora_elegir()): el callback apunta cada aparato que vale, una vez por dirección (con la
// mejor señal vista y el nombre, si llega luego en la respuesta al escaneo), hasta
// CANDIDATAS_MAX.

static bool s_buscando = false;              // solo loop()
static volatile bool s_busqueda_acabada = false;
static EncontradaBle s_candidatas[CANDIDATAS_MAX];   // con s_cerrojo
static int s_n_candidatas = 0;                       // con s_cerrojo
static BLEUUID s_servicio_buscado;           // lo pone loop() antes de empezar; el callback solo lo lee
static bool (*s_nombre_vale)(const char *) = nullptr;

class AlEscanear : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) override {
    const bool servicio = d.isAdvertisingService(s_servicio_buscado);
    const String nombre = d.haveName() ? d.getName() : String();
    const bool nombre_ok = s_nombre_vale != nullptr && nombre.length() > 0 &&
                           s_nombre_vale(nombre.c_str());
    if (!servicio && !nombre_ok) return;
    EncontradaBle e;
    e.hay = true;
    BLEAddress dir = d.getAddress();
    const uint8_t *nativa = dir.getNative();   // NimBLE la guarda al revés
    for (int i = 0; i < 6; i++) e.mac[i] = nativa[5 - i];
    e.tipo = d.getAddressType();
    e.rssi = d.getRSSI();
    strncpy(e.nombre, nombre.c_str(), sizeof(e.nombre) - 1);
    e.con_servicio = servicio;
    portENTER_CRITICAL(&s_cerrojo);
    int k = 0;
    while (k < s_n_candidatas && memcmp(s_candidatas[k].mac, e.mac, 6) != 0) k++;
    if (k < s_n_candidatas) {
      // Ya vista: la mejor señal, el nombre si antes no lo traía y el servicio si ahora sí.
      EncontradaBle &c = s_candidatas[k];
      if (e.rssi > c.rssi) c.rssi = e.rssi;
      if (c.nombre[0] == '\0') memcpy(c.nombre, e.nombre, sizeof c.nombre);
      c.con_servicio = c.con_servicio || e.con_servicio;
    } else if (s_n_candidatas < CANDIDATAS_MAX) {
      s_candidatas[s_n_candidatas++] = e;
    }
    portEXIT_CRITICAL(&s_cerrojo);
  }
};
static AlEscanear s_al_escanear;

static void al_acabar_busqueda(BLEScanResults resultados) {
  (void)resultados;
  s_busqueda_acabada = true;
}

bool ble_central_buscar(uint32_t segundos, const char *uuid_servicio,
                        bool (*nombre_vale)(const char *)) {
  if (!ble_pila_iniciada() || s_buscando) return false;
  s_servicio_buscado = BLEUUID(uuid_servicio);
  s_nombre_vale = nombre_vale;
  portENTER_CRITICAL(&s_cerrojo);
  s_n_candidatas = 0;
  portEXIT_CRITICAL(&s_cerrojo);
  s_busqueda_acabada = false;
  BLEScan *escaner = BLEDevice::getScan();
  escaner->setAdvertisedDeviceCallbacks(&s_al_escanear);
  escaner->setActiveScan(true);   // el nombre suele ir en la respuesta al escaneo
  escaner->setInterval(100);
  escaner->setWindow(100);
  if (!escaner->start(segundos, al_acabar_busqueda, false)) {
    escaner->clearResults();
    return false;
  }
  s_buscando = true;
  return true;
}

EstadoBusqueda ble_central_busqueda() {
  if (!s_buscando) return EstadoBusqueda::Quieta;
  if (!s_busqueda_acabada) return EstadoBusqueda::Buscando;
  portENTER_CRITICAL(&s_cerrojo);
  const int n = s_n_candidatas;
  portEXIT_CRITICAL(&s_cerrojo);
  return n > 0 ? EstadoBusqueda::Encontrada : EstadoBusqueda::Acabada;
}

int ble_central_candidatas(EncontradaBle *dest, int max) {
  portENTER_CRITICAL(&s_cerrojo);
  int n = s_n_candidatas < max ? s_n_candidatas : max;
  if (n < 0) n = 0;
  for (int i = 0; i < n; i++) dest[i] = s_candidatas[i];
  portEXIT_CRITICAL(&s_cerrojo);
  return n;
}

int ble_central_parar_busqueda() {
  if (!s_buscando) return 0;
  BLEScan *escaner = BLEDevice::getScan();
  escaner->stop();   // ya acabada da BLE_HS_EALREADY y no hace nada
  const int n = escaner->getResults()->getCount();
  escaner->clearResults();   // desde loop(), nunca desde el callback
  s_buscando = false;
  return n;
}

// --- Diagnóstico: los eventos GAP ---

static constexpr int EVENTOS_COLA = 12;
static constexpr size_t EVENTO_MAX = 56;
static char s_eventos[EVENTOS_COLA][EVENTO_MAX];
static int s_eventos_cabeza = 0;
static int s_eventos_cola = 0;
static struct ble_gap_event_listener s_oyente;
static bool s_oyente_puesto = false;

static void evento_apuntar(const char *texto) {
  portENTER_CRITICAL(&s_cerrojo);
  const int siguiente = (s_eventos_cabeza + 1) % EVENTOS_COLA;
  if (siguiente != s_eventos_cola) {
    strncpy(s_eventos[s_eventos_cabeza], texto, EVENTO_MAX - 1);
    s_eventos[s_eventos_cabeza][EVENTO_MAX - 1] = '\0';
    s_eventos_cabeza = siguiente;
  }
  portEXIT_CRITICAL(&s_cerrojo);
}

// Corre en la tarea de NimBLE: solo arma el texto y lo copia.
static int al_evento_gap(struct ble_gap_event *e, void *arg) {
  (void)arg;
  char t[EVENTO_MAX];
  switch (e->type) {
    case BLE_GAP_EVENT_CONNECT:
      snprintf(t, sizeof(t), "conectado h=%u estado=%d", e->connect.conn_handle, e->connect.status);
      break;
    case BLE_GAP_EVENT_DISCONNECT:
      snprintf(t, sizeof(t), "cortado h=%u motivo=%d (0x%x)", e->disconnect.conn.conn_handle,
               e->disconnect.reason, e->disconnect.reason & 0xff);
      break;
    case BLE_GAP_EVENT_MTU:
      snprintf(t, sizeof(t), "mtu h=%u %u", e->mtu.conn_handle, e->mtu.value);
      break;
    case BLE_GAP_EVENT_ENC_CHANGE:
      snprintf(t, sizeof(t), "cifrado h=%u estado=%d", e->enc_change.conn_handle, e->enc_change.status);
      break;
    case BLE_GAP_EVENT_PASSKEY_ACTION:
      snprintf(t, sizeof(t), "clave h=%u accion=%u", e->passkey.conn_handle, e->passkey.params.action);
      break;
    case BLE_GAP_EVENT_REPEAT_PAIRING:
      snprintf(t, sizeof(t), "emparejar otra vez h=%u", e->repeat_pairing.conn_handle);
      break;
    case BLE_GAP_EVENT_CONN_UPDATE:
      snprintf(t, sizeof(t), "parametros h=%u estado=%d", e->conn_update.conn_handle, e->conn_update.status);
      break;
    case BLE_GAP_EVENT_CONN_UPDATE_REQ:
      snprintf(t, sizeof(t), "piden parametros h=%u", e->conn_update_req.conn_handle);
      break;
    case BLE_GAP_EVENT_TERM_FAILURE:
      snprintf(t, sizeof(t), "fallo al cortar h=%u estado=%d", e->term_failure.conn_handle,
               e->term_failure.status);
      break;
    default:
      return 0;
  }
  evento_apuntar(t);
  return 0;
}

static void oyente_poner() {
  if (s_oyente_puesto) return;
  if (ble_gap_event_listener_register(&s_oyente, al_evento_gap, nullptr) == 0) s_oyente_puesto = true;
}

bool ble_central_evento(char *dest, size_t cap) {
  bool hay = false;
  portENTER_CRITICAL(&s_cerrojo);
  if (s_eventos_cola != s_eventos_cabeza) {
    strncpy(dest, s_eventos[s_eventos_cola], cap - 1);
    dest[cap - 1] = '\0';
    s_eventos_cola = (s_eventos_cola + 1) % EVENTOS_COLA;
    hay = true;
  }
  portEXIT_CRITICAL(&s_cerrojo);
  return hay;
}


// --- Conectar: NimBLE directo, sin bloquear ---
//
// Los callbacks (tarea de NimBLE) solo apuntan en s_c, dentro de s_cerrojo, y solo si su
// generación (el cb_arg) es la del intento en curso; ble_central_atender() (loop()) lo recoge, da
// el paso siguiente y vigila los plazos. Nunca se pide el MTU en el CONNECT (lo que rompía
// BLEClient): se pide al final, y si ya lo pidió el aparato, vale el suyo.

static constexpr uint32_t PREVIA_MS = 1500;        // para que caiga una conexión anterior
static constexpr uint32_t RED_CONECTAR_MS = 1000;  // tras el plazo de NimBLE, por si no avisa
static constexpr uint32_t MTU_ESPERA_MS = 1000;    // sin respuesta, se sigue con 23
static constexpr uint32_t CORTE_ESPERA_MS = 3000;  // un corte pedido que no llega se da por hecho

// La cola de avisos: pocos y cortos (la impresora manda 9 bytes en cada uno).
static constexpr int AVISOS_COLA = 8;
static constexpr size_t AVISO_MAX = 20;
static uint8_t s_avisos[AVISOS_COLA][AVISO_MAX];
static uint8_t s_avisos_tam[AVISOS_COLA];
static int s_avisos_cabeza = 0;   // dónde escribe el callback
static int s_avisos_cola = 0;     // dónde lee loop()
static uint32_t s_avisos_perdidos = 0;

// Lo que apuntan los callbacks (con s_cerrojo). Los «bool» son avisos que atender() consume.
struct Compartido {
  uint32_t gen = 0;   // la generación del intento en curso
  uint16_t u_datos = 0, u_avisos = 0;
  bool conectado = false;   // llegó CONNECT
  int estado_conectar = 0;
  uint16_t conn = BLE_HS_CONN_HANDLE_NONE;
  bool cortado = false;     // llegó DISCONNECT
  int motivo = 0;
  uint16_t mtu_evento = 0;  // llegó BLE_GAP_EVENT_MTU
  bool paso_hecho = false;  // acabó el procedimiento GATT en curso
  int paso_codigo = 0;      // con qué (BLE_HS_EDONE en los descubrimientos, 0 en las escrituras)
  uint16_t svc_ini = 0, svc_fin = 0, h_datos = 0, h_avisos = 0, fin_avisos = 0, h_cccd = 0;
  bool fin_fijado = false;  // ya se vio la característica que sigue a la de avisos
  uint8_t p_datos = 0, p_avisos = 0;
  uint32_t avisos_ajenos = 0;
};
static Compartido s_c;

// Solo loop().
static InfoCentral s_info;
static uint32_t s_gen = 0;
static ble_uuid16_t s_uuid_servicio;   // estático: BLE_UUID16_DECLARE es un compound literal (C)
static ble_addr_t s_peer;
static uint32_t s_plazo_conectar = 0, s_plazo_gatt = 0;
static uint32_t s_t_estado = 0;   // cuándo empezó el estado
static uint32_t s_t_gatt = 0;     // cuándo se conectó (el plazo GATT cuenta desde ahí)
static uint32_t s_t_corte = 0;    // cuándo se pidió el corte
static bool s_corte_pedido = false;   // hay un corte (terminate o cancel) pedido y sin llegar
static bool s_viva = false;       // hay un enlace abierto (de CONNECT con 0 a DISCONNECT)
static int s_sub = 0;             // Descubriendo: 0 el servicio, 1 las características, 2 el CCCD
static bool s_mtu_esperando = false;
static int s_ultimo_error = 0;

static void *gen_arg() {
  return (void *)(uintptr_t)s_gen;
}

// Dentro de s_cerrojo: el callback es del intento en curso.
static bool es_de_ahora(void *arg) {
  return (uint32_t)(uintptr_t)arg == s_c.gen;
}

static void aviso_meter(const uint8_t *datos, size_t n) {
  const int siguiente = (s_avisos_cabeza + 1) % AVISOS_COLA;
  if (siguiente == s_avisos_cola) {
    s_avisos_perdidos++;
  } else {
    memcpy(s_avisos[s_avisos_cabeza], datos, n);
    s_avisos_tam[s_avisos_cabeza] = (uint8_t)n;
    s_avisos_cabeza = siguiente;
  }
}

// Los eventos de la conexión propia (el periférico tiene los suyos). Solo apunta.
static int al_gap(struct ble_gap_event *e, void *arg) {
  switch (e->type) {
    case BLE_GAP_EVENT_CONNECT:
      portENTER_CRITICAL(&s_cerrojo);
      if (es_de_ahora(arg)) {
        s_c.conectado = true;
        s_c.estado_conectar = e->connect.status;
        s_c.conn = e->connect.conn_handle;
      }
      portEXIT_CRITICAL(&s_cerrojo);
      return 0;
    case BLE_GAP_EVENT_DISCONNECT:
      portENTER_CRITICAL(&s_cerrojo);
      if (es_de_ahora(arg)) {
        s_c.cortado = true;
        s_c.motivo = e->disconnect.reason;
      }
      portEXIT_CRITICAL(&s_cerrojo);
      return 0;
    case BLE_GAP_EVENT_MTU:
      portENTER_CRITICAL(&s_cerrojo);
      if (es_de_ahora(arg)) s_c.mtu_evento = e->mtu.value;
      portEXIT_CRITICAL(&s_cerrojo);
      return 0;
    case BLE_GAP_EVENT_NOTIFY_RX: {
      portENTER_CRITICAL(&s_cerrojo);
      const bool mio = es_de_ahora(arg) && s_c.h_avisos != 0 &&
                       e->notify_rx.conn_handle == s_c.conn &&
                       e->notify_rx.attr_handle == s_c.h_avisos;
      if (!mio) s_c.avisos_ajenos++;
      portEXIT_CRITICAL(&s_cerrojo);
      if (!mio) return 0;
      // Copiar del mbuf (puede venir encadenado) fuera de la sección crítica; el host lo libera
      // al volver. Uno más largo que AVISO_MAX se queda en sus primeros bytes (EMSGSIZE).
      uint8_t tmp[AVISO_MAX];
      uint16_t n = 0;
      ble_hs_mbuf_to_flat(e->notify_rx.om, tmp, sizeof(tmp), &n);
      portENTER_CRITICAL(&s_cerrojo);
      aviso_meter(tmp, n);
      portEXIT_CRITICAL(&s_cerrojo);
      return 0;
    }
    default:
      // CONN_UPDATE_REQ y L2CAP_UPDATE_REQ: 0 acepta lo que pide el aparato.
      return 0;
  }
}

// Dentro de s_cerrojo: el procedimiento GATT en curso acabó con st.
static void paso_acabar(int st) {
  s_c.paso_hecho = true;
  s_c.paso_codigo = st;
}

// Los callbacks GATT devuelven distinto de 0 para que NimBLE aborte un procedimiento viejo.
static int al_svc(uint16_t conn, const struct ble_gatt_error *error,
                  const struct ble_gatt_svc *svc, void *arg) {
  (void)conn;
  const int st = error != nullptr ? error->status : 0;
  int r = 0;
  portENTER_CRITICAL(&s_cerrojo);
  if (!es_de_ahora(arg)) {
    r = 1;
  } else if (st == 0 && svc != nullptr) {
    if (s_c.svc_ini == 0) {
      s_c.svc_ini = svc->start_handle;
      s_c.svc_fin = svc->end_handle;
    }
  } else {
    paso_acabar(st);
  }
  portEXIT_CRITICAL(&s_cerrojo);
  return r;
}

// Llegan en orden de handle: la que sigue a la de avisos marca dónde acaban sus descriptores.
static int al_chr(uint16_t conn, const struct ble_gatt_error *error,
                  const struct ble_gatt_chr *chr, void *arg) {
  (void)conn;
  const int st = error != nullptr ? error->status : 0;
  const uint16_t u = st == 0 && chr != nullptr ? ble_uuid_u16(&chr->uuid.u) : 0;   // 0: no es de 16
  int r = 0;
  portENTER_CRITICAL(&s_cerrojo);
  if (!es_de_ahora(arg)) {
    r = 1;
  } else if (st == 0 && chr != nullptr) {
    if (s_c.h_avisos != 0 && !s_c.fin_fijado) {
      s_c.fin_avisos = (uint16_t)(chr->def_handle - 1);
      s_c.fin_fijado = true;
    }
    if (u != 0 && u == s_c.u_datos && s_c.h_datos == 0) {
      s_c.h_datos = chr->val_handle;
      s_c.p_datos = chr->properties;
    } else if (u != 0 && u == s_c.u_avisos && s_c.h_avisos == 0) {
      s_c.h_avisos = chr->val_handle;
      s_c.p_avisos = chr->properties;
      s_c.fin_avisos = s_c.svc_fin;   // si no hay otra detrás, hasta el final del servicio
    }
  } else {
    paso_acabar(st);
  }
  portEXIT_CRITICAL(&s_cerrojo);
  return r;
}

static int al_dsc(uint16_t conn, const struct ble_gatt_error *error, uint16_t chr_val_handle,
                  const struct ble_gatt_dsc *dsc, void *arg) {
  (void)conn;
  (void)chr_val_handle;
  const int st = error != nullptr ? error->status : 0;
  const uint16_t u = st == 0 && dsc != nullptr ? ble_uuid_u16(&dsc->uuid.u) : 0;
  int r = 0;
  portENTER_CRITICAL(&s_cerrojo);
  if (!es_de_ahora(arg)) {
    r = 1;
  } else if (st == 0 && dsc != nullptr) {
    if (u == BLE_GATT_DSC_CLT_CFG_UUID16 && s_c.h_cccd == 0) s_c.h_cccd = dsc->handle;
  } else {
    paso_acabar(st);
  }
  portEXIT_CRITICAL(&s_cerrojo);
  return r;
}

static int al_escrito(uint16_t conn, const struct ble_gatt_error *error, struct ble_gatt_attr *attr,
                      void *arg) {
  (void)conn;
  (void)attr;
  const int st = error != nullptr ? error->status : 0;
  portENTER_CRITICAL(&s_cerrojo);
  if (es_de_ahora(arg)) paso_acabar(st);
  portEXIT_CRITICAL(&s_cerrojo);
  return 0;
}

static int al_mtu(uint16_t conn, const struct ble_gatt_error *error, uint16_t mtu, void *arg) {
  (void)conn;
  const int st = error != nullptr ? error->status : 0;
  portENTER_CRITICAL(&s_cerrojo);
  if (es_de_ahora(arg)) {
    paso_acabar(st);
    if (st == 0) s_c.mtu_evento = mtu;
  }
  portEXIT_CRITICAL(&s_cerrojo);
  return 0;
}

// --- La máquina (solo loop()) ---

static bool estado_ocupado(EstadoCentral e) {
  return e != EstadoCentral::Libre && e != EstadoCentral::Fallo && e != EstadoCentral::Cortada;
}

static void poner_estado(EstadoCentral e, uint32_t ahora) {
  s_info.estado = e;
  s_t_estado = ahora;
}

// Pide el corte del enlace propio, si lo hay (el DISCONNECT llega después).
static void cortar_viva(uint32_t ahora) {
  if (!s_viva || s_info.conn == BLE_HS_CONN_HANDLE_NONE) return;
  const int rc = ble_gap_terminate(s_info.conn, BLE_ERR_REM_USER_CONN_TERM);
  if (rc == BLE_HS_ENOTCONN) s_viva = false;
  s_t_corte = ahora;
  s_corte_pedido = true;
}

static void fallar(PasoCentral paso, int codigo, uint32_t ahora) {
  s_info.fallo_en = paso;
  s_info.fallo_estado = s_info.estado;
  s_info.codigo = codigo;
  cortar_viva(ahora);
  poner_estado(EstadoCentral::Fallo, ahora);
}

static PasoCentral paso_actual() {
  switch (s_info.estado) {
    case EstadoCentral::Previa: return PasoCentral::Previa;
    case EstadoCentral::Conectando: return PasoCentral::Conectar;
    case EstadoCentral::Descubriendo:
      return s_sub == 0 ? PasoCentral::Servicio
             : s_sub == 1 ? PasoCentral::Caracteristicas
                          : PasoCentral::Descriptor;
    case EstadoCentral::Suscribiendo: return PasoCentral::Suscribir;
    case EstadoCentral::Mtu: return PasoCentral::Mtu;
    default: return PasoCentral::Ninguno;
  }
}

static void conectar(uint32_t ahora) {
  uint8_t propia = 0;
  int rc = ble_hs_id_infer_auto(0, &propia);   // lo que calcula el core en onSync() (privado)
  if (rc == 0) {
    // nullptr: los parámetros de serie de NimBLE (30–50 ms, supervisión 2,56 s).
    rc = ble_gap_connect(propia, &s_peer, (int32_t)s_plazo_conectar, nullptr, al_gap, gen_arg());
  }
  if (rc != 0) {
    poner_estado(EstadoCentral::Conectando, ahora);
    fallar(PasoCentral::Conectar, rc, ahora);
    return;
  }
  poner_estado(EstadoCentral::Conectando, ahora);
}

static void lista(uint32_t ahora) {
  s_info.mtu = ble_att_mtu(s_info.conn);
  s_info.mtu_ms = ahora - s_t_estado;
  s_mtu_esperando = false;
  poner_estado(EstadoCentral::Lista, ahora);
}

static void empezar_mtu(uint32_t ahora) {
  poner_estado(EstadoCentral::Mtu, ahora);
  if (ble_att_mtu(s_info.conn) > BLE_ATT_MTU_DFLT) {   // ya lo pidió el aparato
    s_info.mtu_pedido = false;
    lista(ahora);
    return;
  }
  const int rc = ble_gattc_exchange_mtu(s_info.conn, al_mtu, gen_arg());
  if (rc == 0 || rc == BLE_HS_EALREADY) {   // EALREADY: lo empezó el otro lado; llegará el evento
    s_info.mtu_pedido = rc == 0;
    s_mtu_esperando = true;
    return;
  }
  s_info.mtu_pedido = true;   // no se pudo pedir: se sigue con 23
  lista(ahora);
}

bool ble_central_empezar(const uint8_t mac[6], uint8_t tipo, const UuidsCentral &u,
                         uint32_t plazo_conectar_ms, uint32_t plazo_gatt_ms, uint32_t ahora) {
  if (estado_ocupado(s_info.estado)) return false;
  s_info = InfoCentral();
  s_viva = false;   // un enlace anterior que no acabó de caer lo ve la red de Previa
  s_sub = 0;
  s_mtu_esperando = false;
  s_plazo_conectar = plazo_conectar_ms;
  s_plazo_gatt = plazo_gatt_ms;
  s_uuid_servicio.u.type = BLE_UUID_TYPE_16;
  s_uuid_servicio.value = u.servicio;
  s_gen++;
  portENTER_CRITICAL(&s_cerrojo);
  s_c = Compartido();
  s_c.gen = s_gen;
  s_c.u_datos = u.datos;
  s_c.u_avisos = u.avisos;
  s_avisos_cabeza = s_avisos_cola = 0;
  portEXIT_CRITICAL(&s_cerrojo);
  poner_estado(EstadoCentral::Libre, ahora);

  if (!ble_pila_iniciada() || !ble_hs_synced()) {
    fallar(PasoCentral::Pila, BLE_HS_ENOTSYNCED, ahora);
    return true;
  }
  oyente_poner();
  // ble_gap_connect da EBUSY mientras se busca: primero BLEScan (para que no crea que sigue).
  if (s_buscando) ble_central_parar_busqueda();
  if (ble_gap_disc_active()) ble_gap_disc_cancel();

  for (int i = 0; i < 6; i++) s_peer.val[i] = mac[5 - i];   // NimBLE la guarda al revés
  s_peer.type = tipo;

  // La red contra las conexiones fantasma (con BLEClient fuera no debería salir): una conexión
  // que NimBLE aún tenga con esa dirección se corta, y se espera a que caiga (sin bloquear).
  struct ble_gap_conn_desc desc;
  if (ble_gap_conn_find_by_addr(&s_peer, &desc) == 0) {
    char t[EVENTO_MAX];
    snprintf(t, sizeof(t), "ya habia conexion h=%u: se corta", desc.conn_handle);
    evento_apuntar(t);
    ble_gap_terminate(desc.conn_handle, BLE_ERR_REM_USER_CONN_TERM);
    poner_estado(EstadoCentral::Previa, ahora);
    return true;
  }
  conectar(ahora);
  return true;
}

EstadoCentral ble_central_atender(uint32_t ahora) {
  portENTER_CRITICAL(&s_cerrojo);
  const Compartido c = s_c;
  s_c.conectado = false;
  s_c.cortado = false;
  s_c.paso_hecho = false;
  s_c.mtu_evento = 0;
  portEXIT_CRITICAL(&s_cerrojo);
  s_info.avisos_ajenos = c.avisos_ajenos;

  // 1. CONNECT.
  if (c.conectado) {
    if (c.estado_conectar == 0) {
      s_info.conn = c.conn;
      s_viva = true;
      s_corte_pedido = false;
      if (s_info.estado == EstadoCentral::Conectando) {
        s_info.conectar_ms = ahora - s_t_estado;
        s_t_gatt = ahora;
        s_sub = 0;
        poner_estado(EstadoCentral::Descubriendo, ahora);
        const int rc = ble_gattc_disc_svc_by_uuid(s_info.conn, &s_uuid_servicio.u, al_svc, gen_arg());
        if (rc != 0) fallar(PasoCentral::Servicio, rc, ahora);
      } else {
        cortar_viva(ahora);   // entró tras abandonar el intento (carrera con el plazo o el cancel)
      }
    } else if (s_info.estado == EstadoCentral::Conectando) {
      fallar(PasoCentral::Conectar, c.estado_conectar, ahora);   // 13 plazo, 9 cancelada
    } else if (s_info.estado == EstadoCentral::Cerrando) {
      poner_estado(EstadoCentral::Libre, ahora);   // la cancelación de ble_central_desconectar()
    }
  }

  // 2. DISCONNECT.
  if (c.cortado) {
    s_viva = false;
    s_corte_pedido = false;
    s_info.motivo_corte = c.motivo;
    switch (s_info.estado) {
      case EstadoCentral::Descubriendo:
      case EstadoCentral::Suscribiendo:
      case EstadoCentral::Mtu:
        fallar(paso_actual(), c.motivo, ahora);
        break;
      case EstadoCentral::Lista:
        s_info.codigo = c.motivo;
        poner_estado(EstadoCentral::Cortada, ahora);
        break;
      case EstadoCentral::Cerrando:
        poner_estado(EstadoCentral::Libre, ahora);
        break;
      default:
        break;
    }
  }

  // 3. El estado.
  switch (s_info.estado) {
    case EstadoCentral::Previa:
      if (ble_gap_conn_find_by_addr(&s_peer, nullptr) != 0) {
        conectar(ahora);
      } else if (ahora - s_t_estado >= PREVIA_MS) {
        fallar(PasoCentral::Previa, BLE_HS_EALREADY, ahora);
      }
      break;
    case EstadoCentral::Conectando:
      if (ahora - s_t_estado >= s_plazo_conectar + RED_CONECTAR_MS) {
        ble_gap_conn_cancel();
        fallar(PasoCentral::Plazo, BLE_HS_ETIMEOUT, ahora);
      }
      break;
    case EstadoCentral::Descubriendo:
      if (!c.paso_hecho) break;
      if (c.paso_codigo != BLE_HS_EDONE) {
        fallar(paso_actual(), c.paso_codigo, ahora);
        break;
      }
      if (s_sub == 0) {
        s_info.svc_ini = c.svc_ini;
        s_info.svc_fin = c.svc_fin;
        if (c.svc_ini == 0) {
          fallar(PasoCentral::Servicio, BLE_HS_ENOENT, ahora);
          break;
        }
        s_sub = 1;
        const int rc = ble_gattc_disc_all_chrs(s_info.conn, c.svc_ini, c.svc_fin, al_chr, gen_arg());
        if (rc != 0) fallar(PasoCentral::Caracteristicas, rc, ahora);
      } else if (s_sub == 1) {
        s_info.h_datos = c.h_datos;
        s_info.h_avisos = c.h_avisos;
        s_info.props_datos = c.p_datos;
        s_info.props_avisos = c.p_avisos;
        if (c.h_datos == 0 || c.h_avisos == 0 || !(c.p_datos & BLE_GATT_CHR_PROP_WRITE_NO_RSP) ||
            !(c.p_avisos & BLE_GATT_CHR_PROP_NOTIFY)) {
          fallar(PasoCentral::Caracteristicas, BLE_HS_ENOENT, ahora);
          break;
        }
        s_sub = 2;
        const int rc = ble_gattc_disc_all_dscs(s_info.conn, c.h_avisos, c.fin_avisos, al_dsc, gen_arg());
        if (rc != 0) fallar(PasoCentral::Descriptor, rc, ahora);
      } else {
        s_info.h_cccd = c.h_cccd;
        if (c.h_cccd == 0) {
          fallar(PasoCentral::Descriptor, BLE_HS_ENOENT, ahora);
          break;
        }
        s_info.descubrir_ms = ahora - s_t_gatt;
        poner_estado(EstadoCentral::Suscribiendo, ahora);
        // Activar las notificaciones (little-endian), con respuesta: así se sabe que la aceptó.
        static const uint8_t ON[2] = {0x01, 0x00};
        const int rc = ble_gattc_write_flat(s_info.conn, c.h_cccd, ON, sizeof(ON), al_escrito, gen_arg());
        if (rc != 0) fallar(PasoCentral::Suscribir, rc, ahora);
      }
      break;
    case EstadoCentral::Suscribiendo:
      if (!c.paso_hecho) break;
      if (c.paso_codigo != 0) {
        fallar(PasoCentral::Suscribir, c.paso_codigo, ahora);
        break;
      }
      s_info.suscribir_ms = ahora - s_t_estado;
      empezar_mtu(ahora);
      break;
    case EstadoCentral::Mtu:
      // Vale la respuesta a lo pedido (con o sin error: se queda lo que diga ble_att_mtu), el
      // evento MTU (si lo empezó el aparato) o, pasado MTU_ESPERA_MS, 23.
      if (s_mtu_esperando && ((c.paso_hecho && s_info.mtu_pedido) || c.mtu_evento != 0 ||
                              ahora - s_t_estado >= MTU_ESPERA_MS)) {
        lista(ahora);
      }
      break;
    case EstadoCentral::Cerrando:
      if (ahora - s_t_corte >= CORTE_ESPERA_MS) {
        s_viva = false;
        s_corte_pedido = false;
        poner_estado(EstadoCentral::Libre, ahora);
      }
      break;
    default:
      // Solo un corte PEDIDO que no llega se da por hecho (sin esto, un enlace vivo más de 3 s
      // se daba por caído y al soltar no se cortaba: quedaba la conexión fantasma).
      if (s_viva && s_corte_pedido && ahora - s_t_corte >= CORTE_ESPERA_MS) {
        s_viva = false;
        s_corte_pedido = false;
      }
      break;
  }

  // 4. El plazo GATT (de conectado a Lista).
  if ((s_info.estado == EstadoCentral::Descubriendo || s_info.estado == EstadoCentral::Suscribiendo ||
       s_info.estado == EstadoCentral::Mtu) &&
      ahora - s_t_gatt >= s_plazo_gatt) {
    fallar(PasoCentral::Plazo, BLE_HS_ETIMEOUT, ahora);
  }
  return s_info.estado;
}

InfoCentral ble_central_info() {
  return s_info;
}

bool ble_central_ocupada() {
  return estado_ocupado(s_info.estado) || s_viva;
}

const char *ble_central_codigo_texto(int codigo) {
  switch (codigo) {
    case 0: return "bien";
    case BLE_HS_EALREADY: return "ya en curso";
    case BLE_HS_EMSGSIZE: return "demasiado largo";
    case BLE_HS_ENOENT: return "no esta";
    case BLE_HS_ENOMEM: return "sin memoria";
    case BLE_HS_ENOTCONN: return "sin enlace";
    case BLE_HS_EAPP: return "cancelada";
    case BLE_HS_ECONTROLLER: return "controlador";
    case BLE_HS_ETIMEOUT: return "plazo";
    case BLE_HS_EDONE: return "ya hecho";
    case BLE_HS_EBUSY: return "ocupada";
    case BLE_HS_ENOTSYNCED: return "pila sin sincronizar";
    case BLE_HS_ERR_HCI_BASE + 0x08: return "supervision (se perdio)";
    case BLE_HS_ERR_HCI_BASE + 0x13: return "cortado por el otro";
    case BLE_HS_ERR_HCI_BASE + 0x16: return "cortado local";
    case BLE_HS_ERR_HCI_BASE + 0x22: return "sin respuesta del enlace";
    case BLE_HS_ERR_HCI_BASE + 0x3e: return "no se establecio";
    default: break;
  }
  if (codigo >= BLE_HS_ERR_HCI_BASE && codigo < BLE_HS_ERR_HCI_BASE + 0x100) return "hci";
  if (codigo >= BLE_HS_ERR_ATT_BASE && codigo < BLE_HS_ERR_ATT_BASE + 0x100) return "att";
  return "otro";
}

uint16_t ble_central_mtu() {
  return ble_central_conectada() ? ble_att_mtu(s_info.conn) : 0;
}

bool ble_central_conectada() {
  return s_info.estado == EstadoCentral::Lista;
}

size_t ble_central_aviso(uint8_t *dest, size_t cap) {
  size_t n = 0;
  portENTER_CRITICAL(&s_cerrojo);
  if (s_avisos_cola != s_avisos_cabeza) {
    n = s_avisos_tam[s_avisos_cola];
    if (n > cap) n = cap;
    memcpy(dest, s_avisos[s_avisos_cola], n);
    s_avisos_cola = (s_avisos_cola + 1) % AVISOS_COLA;
  }
  portEXIT_CRITICAL(&s_cerrojo);
  return n;
}

uint32_t ble_central_avisos_perdidos() {
  portENTER_CRITICAL(&s_cerrojo);
  const uint32_t n = s_avisos_perdidos;
  portEXIT_CRITICAL(&s_cerrojo);
  return n;
}

EscrituraBle ble_central_escribir(const uint8_t *p, size_t n) {
  if (!ble_central_conectada() || s_info.h_datos == 0) return EscrituraBle::Cortado;
  const uint16_t mtu = ble_att_mtu(s_info.conn);
  if (mtu == 0) return EscrituraBle::Cortado;
  if (n + 3 > mtu) {   // más larga, NimBLE la rechaza o la trocea mal: lo hace quien llama
    s_ultimo_error = BLE_HS_EMSGSIZE;
    return EscrituraBle::Fallo;
  }
  // Directo a NimBLE: así se distingue «no quedan búferes» de «se ha cortado».
  const int rc = ble_gattc_write_no_rsp_flat(s_info.conn, s_info.h_datos, p, (uint16_t)n);
  if (rc == 0) return EscrituraBle::Hecho;
  s_ultimo_error = rc;
  if (rc == BLE_HS_ENOMEM || rc == BLE_HS_EBUSY) return EscrituraBle::Lleno;
  if (rc == BLE_HS_ENOTCONN) return EscrituraBle::Cortado;
  return EscrituraBle::Fallo;
}

int ble_central_ultimo_error() {
  return s_ultimo_error;
}

void ble_central_desconectar() {
  const uint32_t ahora = millis();
  switch (s_info.estado) {
    case EstadoCentral::Previa:
      poner_estado(EstadoCentral::Libre, ahora);   // el corte de la anterior ya está pedido
      break;
    case EstadoCentral::Conectando:
      s_t_corte = ahora;
      s_corte_pedido = true;
      // Tras cancelar llega CONNECT con EAPP (o con 0 si entró a la vez: se corta).
      poner_estado(ble_gap_conn_cancel() == 0 ? EstadoCentral::Cerrando : EstadoCentral::Libre, ahora);
      break;
    case EstadoCentral::Descubriendo:
    case EstadoCentral::Suscribiendo:
    case EstadoCentral::Mtu:
    case EstadoCentral::Lista:
      cortar_viva(ahora);
      poner_estado(s_viva ? EstadoCentral::Cerrando : EstadoCentral::Libre, ahora);
      break;
    default:
      break;
  }
}

void ble_central_acelerar() {
  if (!ble_central_conectada()) return;
  struct ble_gap_upd_params p = {};
  p.itvl_min = 6;    // × 1,25 ms
  p.itvl_max = 12;
  p.latency = 0;
  p.supervision_timeout = 400;   // × 10 ms
  p.min_ce_len = BLE_GAP_INITIAL_CONN_MIN_CE_LEN;
  p.max_ce_len = BLE_GAP_INITIAL_CONN_MAX_CE_LEN;
  ble_gap_update_params(s_info.conn, &p);
  ble_gap_set_data_len(s_info.conn, 251, 2120);
}
