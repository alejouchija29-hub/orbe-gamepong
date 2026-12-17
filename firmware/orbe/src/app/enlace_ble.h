// enlace_ble.h — La política del Bluetooth (paso 77), sin Arduino ni NimBLE: todo con millis()
// como parámetro, así se prueba en el PC (pruebas/prueba_enlace_ble.cpp). hw/ble mueve los bytes;
// aquí se decide cuándo.
//
// - AjusteBle: el ajuste BLUETOOTH de DISPOSITIVO se gira con la rueda, pero encender la radio
//   (BLEDevice::init()) bloquea unos 250 ms y apagarla cuesta tiempo: solo se aplica cuando el
//   valor lleva BLE_ANTIRREBOTE_MS sin cambiar (un SÍ-NO-SÍ rápido no hace nada).
// - EnlaceBle: en qué fase está la conexión con un ordenador.
//     Apagado   el ajuste está en NO (o no hay radio): nadie se enlaza.
//     Libre     encendida y sin nadie (anunciándose, o dormida/en espera: eso lo decide el .ino).
//     Pregunta  alguien se ha enlazado y la placa le pregunta «¿CONECTAR?» (ui/gestor_pantallas,
//               Pantalla::Conectar): tocar acepta, mantener rechaza. Hasta aceptar, lo que llega
//               se retiene y no se atiende (retiene()).
//     Aceptada  se atiende el protocolo por BLE (atiende()).
//   Cortan: contestar que no, que pasen BLE_PREGUNTA_MS sin contestar (desde el enlace), que
//   pasen BLE_INACTIVA_MS sin una línea completa recibida por BLE (lo que manda la placa no cuenta;
//   con el directo en marcha para el BLE no se corta, y la cuenta empieza al pararlo) o que no se
//   pueda preguntar ahora (SIN JUEGOS, reinicio pendiente, CAMBIANDO: se rechaza al momento).
//   Tras un NO, un plazo vencido o un «ahora no», la placa no se anuncia en BLE_ESPERA_TRAS_NO_MS:
//   alguien cerca que insiste enciende la pantalla y vibra cada vez, y una persona de verdad tarda
//   más en volver a pulsar.
// - ble_anunciar_ahora(): cuándo se anuncia: ajuste en SÍ, nadie enlazado y la placa sin ciclo de
//   sueño (dormida no puede: el sdkconfig del core no trae el modem sleep del controlador, ver
//   ui/sueno.h).

#pragma once

#include <stdint.h>

// 1 = plazos cortos para probar la pregunta en la placa sin esperar: 10 s para contestar y 30 s
// de inactividad. Dejarlo siempre en 0 (pruebas/ejecutar.sh lo vigila).
#define ENLACE_BLE_PRUEBA_RAPIDA 0

#if ENLACE_BLE_PRUEBA_RAPIDA
constexpr uint32_t BLE_PREGUNTA_MS = 10000;
constexpr uint32_t BLE_INACTIVA_MS = 30000;
#else
constexpr uint32_t BLE_PREGUNTA_MS = 30000;     // para contestar, desde el enlace
constexpr uint32_t BLE_INACTIVA_MS = 600000;    // 10 min sin una línea completa por BLE
#endif
constexpr uint32_t BLE_ESPERA_TRAS_NO_MS = 10000;   // sin anunciarse tras un NO o un plazo vencido
constexpr uint32_t BLE_ANTIRREBOTE_MS = 1000;       // el ajuste, sin cambiar, antes de aplicarlo

class AjusteBle {
public:
  // Al arrancar: lo que ya está puesto (el ajuste guardado), sin esperar.
  void iniciar(bool puesto) {
    puesto_ = quiere_ = puesto;
  }
  // En cada vuelta: lo que pide el ajuste en edición. Un cambio reinicia la espera.
  void querer(bool si, uint32_t ahora) {
    if (si == quiere_) return;
    quiere_ = si;
    cambio_ms_ = ahora;
  }
  // true si hay que aplicar quiere() (es distinto de lo puesto y lleva BLE_ANTIRREBOTE_MS igual).
  bool toca(uint32_t ahora) const {
    return quiere_ != puesto_ && ahora - cambio_ms_ >= BLE_ANTIRREBOTE_MS;
  }
  // Tras aplicarlo.
  void aplicado() { puesto_ = quiere_; }
  bool quiere() const { return quiere_; }
  bool puesto() const { return puesto_; }

private:
  bool puesto_ = false;
  bool quiere_ = false;
  uint32_t cambio_ms_ = 0;
};

enum class FaseBle { Apagado, Libre, Pregunta, Aceptada };

enum class AccionBle { Nada, Preguntar, Cortar };
enum class MotivoCorte { Ninguno, Plazo, Inactiva, NoAhora };

struct TicBle {
  AccionBle accion = AccionBle::Nada;
  MotivoCorte motivo = MotivoCorte::Ninguno;   // solo con Cortar
};

class EnlaceBle {
public:
  FaseBle fase() const { return fase_; }

  // Se aplica el ajuste: la radio queda encendida (Libre) o apagada (Apagado, desde cualquier fase).
  void encendido(bool si);

  // Alguien se ha enlazado: id distingue un enlace de otro (hw/ble, EstadoBle::conexiones: una
  // reconexión rápida entre dos vueltas vuelve a preguntar). Pasa a Pregunta; el mismo id otra
  // vez no hace nada. Apagado, tampoco.
  void enlazada(uint32_t id, uint32_t ahora);
  // El enlace ya no está (se ha ido el ordenador o se ha cortado): Libre, sin esperar para
  // anunciarse (la espera tras un NO la pone rechazar() o un corte por plazo).
  void desenlazada();

  // La respuesta a la pregunta, desde la pantalla. aceptar() pasa a Aceptada (la cuenta de
  // inactividad empieza ahora); rechazar() corta con la espera tras un NO. Fuera de Pregunta, nada.
  void aceptar(uint32_t ahora);
  void rechazar(uint32_t ahora);

  // Una línea completa recibida por BLE estando aceptada: reinicia la cuenta de inactividad.
  void linea(uint32_t ahora);

  // En cada vuelta. puede_preguntar: la placa puede enseñar la pregunta (no en SIN JUEGOS, ni con
  // un reinicio pendiente, ni en CAMBIANDO). directo_ble: el directo está en marcha para el BLE.
  // Preguntar se devuelve una vez por enlace; Cortar, una vez (la fase pasa a Libre: quien llama
  // hace ble_desconectar(), y el desenlace real llega después sin efecto).
  TicBle tic(uint32_t ahora, bool puede_preguntar, bool directo_ble);

  // Se atiende el protocolo por BLE (solo Aceptada) y se retiene lo que llega (solo Pregunta).
  bool atiende() const { return fase_ == FaseBle::Aceptada; }
  bool retiene() const { return fase_ == FaseBle::Pregunta; }

  // Lo que queda del plazo para contestar (paso 77, rediseño de la pregunta): 1 al enlazarse, 0 al
  // vencer BLE_PREGUNTA_MS, en línea recta entre medias; fuera de Pregunta, 0. Lo pinta el anillo
  // de la página (VistaPagina::plazo()), que se vacía mientras la placa pregunta. Se cuenta desde
  // el enlace, como el corte de tic(): así el anillo llega a vacío justo cuando se corta.
  float fraccion_restante(uint32_t ahora) const;

  // Ha pasado la espera tras un NO (o no hubo): ya se puede volver a anunciar.
  bool puede_anunciar(uint32_t ahora) const {
    return !espera_ || ahora - espera_desde_ >= BLE_ESPERA_TRAS_NO_MS;
  }

private:
  void esperar(uint32_t ahora) {
    espera_ = true;
    espera_desde_ = ahora;
  }

  FaseBle fase_ = FaseBle::Apagado;
  uint32_t id_ = 0;
  bool preguntada_ = false;   // ya se ha devuelto Preguntar para este enlace
  uint32_t enlace_ms_ = 0;    // cuándo se enlazó (el plazo de contestar)
  uint32_t linea_ms_ = 0;     // la última línea completa (la inactividad)
  bool espera_ = false;
  uint32_t espera_desde_ = 0;
};

// Cuándo la placa se anuncia: el ajuste en SÍ, nadie enlazado (enlazado: el enlace físico, no
// la fase) y sin ciclo de sueño (en_sueno: s_usb_suelto del .ino).
bool ble_anunciar_ahora(bool ajuste, bool enlazado, bool en_sueno);
