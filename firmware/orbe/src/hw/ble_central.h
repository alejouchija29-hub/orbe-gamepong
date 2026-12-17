// ble_central.h — La placa como central BLE (Scrolls, fase 2): buscar un aparato, conectarse a él,
// descubrir un servicio con dos características, suscribirse a una, escribir sin respuesta en la
// otra y soltarlo. Solo mueve bytes: no sabe de impresoras (los UUID y el filtro del nombre los da
// quien llama: app/impresora y el .ino). Es, con hw/ble.cpp, el único sitio que incluye la
// librería BLE (ejecutar.sh, ble_suelto).
//
// Depende de hw/ble_pila (la librería arrancada una vez, compartida con el periférico de hw/ble).
// El periférico y el central no se pisan: NimBLE manda los eventos de cada conexión al callback con
// el que se abrió, así que el enlace con la impresora no lo ve hw/ble (ble_estado() sigue hablando
// solo de la web).
//
// Reglas (las trampas del core 3.3.12, plan de la fase 2):
// - Solo desde loop(). Los callbacks de NimBLE corren en su tarea: ahí solo se copian cosas (con
//   sección crítica). Todo estático, sin new propio.
// - Buscar va por BLEScan (sin bloquear). Sus resultados se guardan con new en la RAM interna y
//   sin tope: se borran al acabar (ble_central_parar_busqueda()). Los que valen, además, en una
//   tabla estática de CANDIDATAS_MAX (desde la fase 4: se busca el tiempo entero y quien llama
//   elige, app/impresora_recordada).
// - Conectar NO va por BLEClient (ejecutar.sh, cliente_core): su connect() ignora el plazo (30 s)
//   y pide el MTU en el CONNECT; si el aparato ya lo pidió, da EALREADY y deja una conexión viva
//   sin registrar (fantasma). Aquí es NimBLE directo y sin bloquear: ble_central_empezar() lanza
//   el intento y ble_central_atender(), en cada vuelta de loop(), lo lleva paso a paso (conectar,
//   servicio, características, CCCD, suscribirse, MTU) con plazos propios. El MTU lo puede
//   empezar cualquiera de los dos (EALREADY = ya lo empezó el otro: bien). Cada intento tiene su
//   «generación», que viaja como cb_arg: los callbacks de un intento abandonado se ignoran.
// - Los UUID, de 16 bits (ble_uuid_cmp no iguala la forma de 16 con la de 128).
// - Nunca BLEDevice::deinit().
// - Cada escritura es de como mucho MTU − 3 bytes: ble_central_escribir() no la parte, lo hace
//   quien llama (más larga da Fallo con BLE_HS_EMSGSIZE).

#pragma once

#include <stddef.h>
#include <stdint.h>

// --- Buscar ---

// Un aparato que vale, visto al buscar. mac en el orden en que se escribe (mac[0] es el primer byte
// de "7a:19:3f:10:25:cc"); tipo, el de la dirección (0 pública, 1 aleatoria); rssi, la mejor señal
// vista en la búsqueda.
struct EncontradaBle {
  bool hay = false;
  uint8_t mac[6] = {};
  uint8_t tipo = 0;
  int rssi = 0;
  char nombre[24] = {};
  bool con_servicio = false;   // anunciaba el servicio (si no, valió el nombre)
};

// Los aparatos distintos que se apuntan en una búsqueda, como mucho (los demás se ignoran).
constexpr int CANDIDATAS_MAX = 8;

enum class EstadoBusqueda : uint8_t {
  Quieta,      // sin buscar (o ya parada)
  Buscando,
  Encontrada,  // pasó el tiempo y vio alguno: leerlos (ble_central_candidatas()) y pararla
  Acabada,     // pasó el tiempo sin ninguno: pararla igual (borra los resultados)
};

// Empieza a buscar durante segundos (escaneo activo, sin bloquear), y busca todo ese tiempo
// (Scrolls, fases 4 y 5: para elegir la de mejor señal). Vale lo que anuncie el servicio
// uuid_servicio (texto de 128 bits; casa también con su forma de 16) o cuyo nombre dé true en
// nombre_vale (puede ser nullptr). false si la librería no está arrancada o no empezó.
bool ble_central_buscar(uint32_t segundos, const char *uuid_servicio,
                        bool (*nombre_vale)(const char *));

// Cómo va la búsqueda.
EstadoBusqueda ble_central_busqueda();

// Copia en dest (hasta max) los que valen de la búsqueda en curso o recién acabada, en el orden en
// que se vieron. Cuántos.
int ble_central_candidatas(EncontradaBle *dest, int max);

// Para la búsqueda y borra sus resultados. Devuelve cuántos aparatos distintos se vieron.
int ble_central_parar_busqueda();

// --- Conectar (sin bloquear) ---

enum class EstadoCentral : uint8_t {
  Libre,
  Previa,         // cortando una conexión anterior con esa dirección antes de conectar
  Conectando,
  Descubriendo,   // el servicio, sus características y el CCCD de la de avisos
  Suscribiendo,   // escribiendo el CCCD (con respuesta)
  Mtu,
  Lista,          // se puede escribir y llegan los avisos
  Cerrando,       // se ha pedido el corte; falta que llegue
  Fallo,          // no se llegó a Lista (InfoCentral dice dónde y por qué)
  Cortada,        // estaba Lista y se cortó (InfoCentral::codigo, el motivo)
};

// En qué paso falló.
enum class PasoCentral : uint8_t {
  Ninguno, Pila, Previa, Conectar, Servicio, Caracteristicas, Descriptor, Suscribir, Mtu, Plazo
};

struct UuidsCentral {
  uint16_t servicio, datos, avisos;   // de 16 bits
};

// Lo que se sabe del intento en curso (o del último), para el log.
struct InfoCentral {
  EstadoCentral estado = EstadoCentral::Libre;
  PasoCentral fallo_en = PasoCentral::Ninguno;
  EstadoCentral fallo_estado = EstadoCentral::Libre;   // en qué estado estaba al fallar
  int codigo = 0;          // el código NimBLE del fallo, o el motivo del corte (Cortada)
  int motivo_corte = 0;    // el último corte del enlace (0x200 + código HCI), 0 si no hubo
  uint16_t conn = 0xFFFF;
  uint16_t mtu = 0;
  uint16_t svc_ini = 0, svc_fin = 0, h_datos = 0, h_avisos = 0, h_cccd = 0;
  uint8_t props_datos = 0, props_avisos = 0;
  bool mtu_pedido = false;   // false: lo empezó el aparato
  uint32_t avisos_ajenos = 0;   // notificaciones de otros atributos (no van a la cola)
  uint32_t conectar_ms = 0, descubrir_ms = 0, suscribir_ms = 0, mtu_ms = 0;
};

// Empieza a conectar con mac/tipo (sin bloquear: para la búsqueda si la hay). plazo_conectar_ms,
// para que el aparato conteste; plazo_gatt_ms, de conectado a Lista. false si ya hay un intento en
// curso; si no, true, y lo que pase lo dice ble_central_atender() (también un fallo inmediato).
bool ble_central_empezar(const uint8_t mac[6], uint8_t tipo, const UuidsCentral &u,
                         uint32_t plazo_conectar_ms, uint32_t plazo_gatt_ms, uint32_t ahora);

// En cada vuelta de loop(): recoge lo que apuntaron los callbacks, da un paso y vigila los plazos.
EstadoCentral ble_central_atender(uint32_t ahora);

InfoCentral ble_central_info();

// Hay un intento o un enlace en marcha (también un corte pedido que aún no ha llegado).
bool ble_central_ocupada();

// Un código de ble_central_info() en palabras («plazo», «cancelada», «cortado local»…).
const char *ble_central_codigo_texto(int codigo);

// El MTU del enlace (0 si no está Lista).
uint16_t ble_central_mtu();
// Está Lista (según el último ble_central_atender()).
bool ble_central_conectada();

// El siguiente aviso recibido (hasta cap bytes; un aviso mide como mucho 20): cuántos bytes, o 0
// si no hay. Los que no cupieron en la cola se cuentan en ble_central_avisos_perdidos().
size_t ble_central_aviso(uint8_t *dest, size_t cap);
uint32_t ble_central_avisos_perdidos();

enum class EscrituraBle : uint8_t {
  Hecho,
  Lleno,     // no quedaban búferes: repetir la misma más tarde
  Cortado,   // ya no hay enlace
  Fallo,     // otro error (ble_central_ultimo_error() dice cuál)
};
// Escribe n bytes (≤ MTU − 3) en la característica de datos, sin respuesta.
EscrituraBle ble_central_escribir(const uint8_t *p, size_t n);
int ble_central_ultimo_error();

// Suelta el aparato: conectando, cancela; de Descubriendo a Lista, corta y pasa a Cerrando (el
// corte llega después: ble_central_ocupada() dice cuándo). En los demás estados no hace nada.
void ble_central_desconectar();

// Diagnóstico (fase 2): los eventos GAP de todas las conexiones (conectado y su estado, corte y su
// motivo, MTU, cifrado, emparejamiento…), como texto corto, en una cola pequeña que llena un
// oyente de NimBLE (ble_gap_event_listener). El siguiente, en dest: false si no hay.
bool ble_central_evento(char *dest, size_t cap);

// Paso 2.7 (solo si el envío va lento; aún no se llama): pide intervalo corto (7,5–15 ms) y
// paquetes largos (Data Length Extension), como hace el periférico con la web.
void ble_central_acelerar();
