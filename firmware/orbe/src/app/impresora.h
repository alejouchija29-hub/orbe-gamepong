// impresora.h — La impresora térmica de bolsillo («cat printer»: GB01, X6…; la del autor es una
// X6h-197A) sin Bluetooth (Scrolls, fase 2): el CRC, los comandos, la secuencia que imprime una
// imagen de 1 bit, qué dice un aviso de AE02 y la máquina del envío (EnvioImpresora: trozos,
// pausa, parar y seguir, la espera del estado y los plazos). Portado de la parte pura de
// webs/orbe/static/comun/codigo/impresora.js, que ya ha impreso bien en la fase 1: los bytes salen
// iguales (pruebas/prueba_impresora.cpp los compara con los del JS).
//
// Quién mueve los bytes es otro (hw/ble_central, que no sabe de impresoras) y quién decide cuándo
// se imprime, app/trabajo_impresion y el .ino (atender_impresora()). Aquí no hay Arduino ni NimBLE: el tiempo
// llega como un número (millis() en la placa), como en Espera. Se prueba en el PC.
//
// Un comando: 51 78 cmd 00 lenL lenH datos crc FF, con len de 16 bits (little-endian) y el CRC-8
// (polinomio 0x07, inicio 0) solo de los datos. Una imagen va fila a fila (0xA2), 48 bytes por fila
// de 384 puntos, el bit 0 de cada byte el punto de la izquierda y 1 = negro. Se escribe en AE01 sin
// respuesta y en trozos de como mucho MTU − 3 (más largo, el core lo pasaría en silencio a una
// escritura larga con respuesta, que AE01 no admite).

#pragma once

#include <stddef.h>
#include <stdint.h>

// --- Medidas y valores (los del JS; en la X6h, confirmados en la fase 1 con la energía media) ---

constexpr int IMPRESORA_ANCHO = 384;
constexpr int IMPRESORA_BYTES_FILA = IMPRESORA_ANCHO / 8;
constexpr uint16_t IMPRESORA_ENERGIA_BAJA = 0x1F40;
constexpr uint16_t IMPRESORA_ENERGIA_MEDIA = 0x2EE0;
constexpr uint16_t IMPRESORA_ENERGIA_ALTA = 0x3A98;
constexpr uint8_t IMPRESORA_VELOCIDAD = 0x23;     // la de las imágenes
constexpr uint16_t IMPRESORA_AVANCE = 0x30;       // líneas de papel tras la imagen
constexpr uint16_t IMPRESORA_AVANCE_FINAL = 0x30; // y al acabar, para poder cortar
constexpr size_t IMPRESORA_TROZO = 128;           // bytes por escritura, como mucho
constexpr uint32_t IMPRESORA_PAUSA_MS = 10;       // entre escritura y escritura
constexpr uint32_t IMPRESORA_ESPERA_SEGUIR_MS = 15000;   // tras «parar», hasta que diga seguir
constexpr uint32_t IMPRESORA_ESPERA_ESTADO_MS = 400;     // la respuesta al estado, antes de seguir

// Los comandos.
constexpr uint8_t IMPRESORA_CMD_FILA = 0xA2;
constexpr uint8_t IMPRESORA_CMD_AVANZAR = 0xA1;
constexpr uint8_t IMPRESORA_CMD_ESTADO = 0xA3;
constexpr uint8_t IMPRESORA_CMD_CALIDAD = 0xA4;
constexpr uint8_t IMPRESORA_CMD_LATTICE = 0xA6;
constexpr uint8_t IMPRESORA_CMD_FLUJO = 0xAE;
constexpr uint8_t IMPRESORA_CMD_VELOCIDAD = 0xBD;
constexpr uint8_t IMPRESORA_CMD_APLICAR_ENERGIA = 0xBE;
constexpr uint8_t IMPRESORA_CMD_ENERGIA = 0xAF;

constexpr size_t IMPRESORA_LATTICE_TAM = 11;
constexpr uint8_t IMPRESORA_LATTICE_INICIO[IMPRESORA_LATTICE_TAM] = {
    0xAA, 0x55, 0x17, 0x38, 0x44, 0x5F, 0x5F, 0x5F, 0x44, 0x38, 0x2C};
constexpr uint8_t IMPRESORA_LATTICE_FIN[IMPRESORA_LATTICE_TAM] = {
    0xAA, 0x55, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x17};

// Los UUID (vistos en la X6h-197A, fase 0): el servicio, AE01 (los comandos, escritura sin
// respuesta) y AE02 (los avisos: estado y control de flujo, por notificaciones). Para conectar,
// los de 16 bits (hw/ble_central compara así: NimBLE no iguala la forma de 16 con la de 128); el
// texto de 128 bits del servicio, solo para buscar (BLEScan).
constexpr uint16_t IMPRESORA_SERVICIO_16 = 0xAE30;
constexpr uint16_t IMPRESORA_DATOS_16 = 0xAE01;
constexpr uint16_t IMPRESORA_AVISOS_16 = 0xAE02;
#define IMPRESORA_SERVICIO_UUID "0000ae30-0000-1000-8000-00805f9b34fb"

// Lo que mide un comando sin datos (cabecera, CRC y FF) y el primero de la secuencia, A3 (el estado),
// que se manda aparte para esperar su respuesta.
constexpr size_t IMPRESORA_COMANDO_EXTRA = 8;
constexpr size_t IMPRESORA_ESTADO_TAM = IMPRESORA_COMANDO_EXTRA + 1;

// --- Los bytes ---

// CRC-8, polinomio 0x07, inicio 0, sin reflejar ni XOR final.
uint8_t impresora_crc8(const uint8_t *d, size_t n);

// Escribe en dest el comando cmd con n bytes de datos: 8 + n bytes. Devuelve lo escrito, o 0 si
// no cabe en cap.
size_t impresora_comando(uint8_t cmd, const uint8_t *datos, uint16_t n, uint8_t *dest, size_t cap);

// Lo que mide la secuencia de una imagen de alto filas: 104 + 56 · alto.
size_t impresora_secuencia_tam(int alto);

// Los comandos para imprimir una imagen de 1 bit (bits: alto × 48 bytes, fila a fila), todos
// seguidos y en el orden de secuencia_impresion() del JS: estado, calidad, energía, aplicarla,
// velocidad, lattice de inicio, las filas, avance, lattice de fin y avance final. Devuelve lo
// escrito (impresora_secuencia_tam(alto)), o 0 si no cabe en cap o alto < 1.
size_t impresora_secuencia(const uint8_t *bits, int alto, uint16_t energia, uint8_t *dest,
                           size_t cap);

// Si un nombre anunciado parece de una de estas impresoras (empieza por X6, GB0, GT0 o MX).
bool impresora_nombre_valido(const char *nombre);

// --- Los avisos de AE02 ---

struct AvisoImpresora {
  enum class Tipo : uint8_t { Parar, Seguir, Estado, Otro };
  Tipo tipo = Tipo::Otro;
  uint8_t valor = 0;   // Estado: el byte de estado; Otro bien formado: el comando; si no, 0
};

// Qué dice una notificación de AE02 (como interpretar_aviso() del JS): AE con 0x10 es parar, AE
// con 0x00 seguir, A3 el estado; lo demás (o mal formado), Otro.
AvisoImpresora impresora_aviso(const uint8_t *d, size_t n);

// Los bits del byte de estado según la comunidad: SIN CONFIRMAR en la X6h (la prueba g de la
// fase 2 apunta el byte con y sin papel). Se usa solo el de sin papel, como el JS.
constexpr uint8_t IMPRESORA_ESTADO_SIN_PAPEL = 0x01;
inline bool impresora_sin_papel(uint8_t valor) {
  return (valor & IMPRESORA_ESTADO_SIN_PAPEL) != 0;
}

// --- El envío ---

enum class MotivoImpresora : uint8_t {
  Ninguno,
  SinPapel,      // el estado dice sin papel: no se manda el resto
  SinSeguir,     // pidió parar y en IMPRESORA_ESPERA_SEGUIR_MS no dijo seguir
  Desconectada,  // se cortó el enlace
  Fallo,         // la escritura falló por otra cosa (ni llena ni cortada)
};
const char *impresora_motivo_nombre(MotivoImpresora m);

struct PasoImpresora {
  enum class Tipo : uint8_t { Esperar, Escribir, Hecho, Error };
  Tipo tipo = Tipo::Esperar;
  size_t desde = 0;   // Escribir: de qué byte de la secuencia
  size_t n = 0;       // y cuántos
  MotivoImpresora motivo = MotivoImpresora::Ninguno;   // Error
};

// Lo que hace Impresora.imprimir() del JS, sin Bluetooth ni promesas: quien lo usa pregunta en
// cada vuelta qué toca (siguiente()), escribe, y cuenta lo que pasó (escrito(), lleno(), aviso(),
// cortada()). Las reglas:
// - Primero solo el comando A3 (IMPRESORA_ESTADO_TAM bytes); luego espera hasta
//   IMPRESORA_ESPERA_ESTADO_MS el aviso de estado (vale también uno que llegue antes de acabar de
//   escribir A3): sin papel da Error(SinPapel); sin respuesta, sigue.
// - Luego el resto, en trozos de min(IMPRESORA_TROZO, mtu − 3) y con IMPRESORA_PAUSA_MS entre
//   escritura y escritura (contada desde la anterior, también tras A3).
// - Con «parar» no escribe; si en IMPRESORA_ESPERA_SEGUIR_MS (desde el aviso) no llega «seguir»,
//   Error(SinSeguir).
// - lleno() (no quedaban búferes): el mismo trozo se repite en la vuelta siguiente.
// - cortada() da Error(Desconectada) y fallo() Error(Fallo), salvo que ya estuviera Hecho.
// Las restas de tiempo son sin signo: vale cuando millis() da la vuelta.
class EnvioImpresora {
public:
  // Empieza un envío de total bytes (la secuencia entera, A3 incluido). Borra las cuentas.
  void empezar(size_t total, uint32_t ahora);

  void aviso(const AvisoImpresora &a, uint32_t ahora);
  void cortada();
  void fallo();

  // Qué toca ahora. Sin empezar(), Hecho.
  PasoImpresora siguiente(uint32_t ahora, uint16_t mtu);

  // Se escribieron n bytes (los del último Escribir) en el instante ahora.
  void escrito(size_t n, uint32_t ahora);
  // El último Escribir no cupo: se reintenta igual.
  void lleno() { llenos_++; }

  // Para el log.
  size_t enviados() const { return enviados_; }
  size_t total() const { return total_; }
  uint32_t paradas() const { return paradas_; }
  uint32_t llenos() const { return llenos_; }
  uint32_t escrituras() const { return escrituras_; }
  bool estado_visto() const { return estado_visto_; }
  uint8_t estado() const { return estado_; }
  // El trozo que da siguiente() con ese MTU.
  static size_t trozo(uint16_t mtu);

private:
  enum class Fase : uint8_t { Quieto, Estado, EsperaEstado, Cuerpo, Hecho, Error };
  Fase fase_ = Fase::Quieto;
  MotivoImpresora motivo_ = MotivoImpresora::Ninguno;
  size_t total_ = 0;
  size_t enviados_ = 0;
  bool escrito_alguno_ = false;
  uint32_t ultimo_ms_ = 0;          // la última escritura (la pausa)
  uint32_t estado_desde_ = 0;       // cuándo acabó de escribirse A3
  bool parada_ = false;
  uint32_t parada_desde_ = 0;
  bool estado_visto_ = false;
  uint8_t estado_ = 0;
  uint32_t paradas_ = 0;
  uint32_t llenos_ = 0;
  uint32_t escrituras_ = 0;
};
