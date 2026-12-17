// enlace_ble.cpp — La política del Bluetooth. Ver enlace_ble.h.

#include "enlace_ble.h"

void EnlaceBle::encendido(bool si) {
  if (!si) {
    fase_ = FaseBle::Apagado;
    preguntada_ = false;
    espera_ = false;
    return;
  }
  if (fase_ == FaseBle::Apagado) fase_ = FaseBle::Libre;
}

void EnlaceBle::enlazada(uint32_t id, uint32_t ahora) {
  if (fase_ == FaseBle::Apagado) return;
  // El mismo enlace otra vez: ya se está en ello.
  if ((fase_ == FaseBle::Pregunta || fase_ == FaseBle::Aceptada) && id == id_) return;
  fase_ = FaseBle::Pregunta;
  id_ = id;
  preguntada_ = false;
  enlace_ms_ = ahora;
}

void EnlaceBle::desenlazada() {
  if (fase_ == FaseBle::Apagado) return;
  fase_ = FaseBle::Libre;
  preguntada_ = false;
}

void EnlaceBle::aceptar(uint32_t ahora) {
  if (fase_ != FaseBle::Pregunta) return;
  fase_ = FaseBle::Aceptada;
  linea_ms_ = ahora;
}

void EnlaceBle::rechazar(uint32_t ahora) {
  if (fase_ != FaseBle::Pregunta) return;
  fase_ = FaseBle::Libre;
  preguntada_ = false;
  esperar(ahora);
}

void EnlaceBle::linea(uint32_t ahora) {
  if (fase_ == FaseBle::Aceptada) linea_ms_ = ahora;
}

TicBle EnlaceBle::tic(uint32_t ahora, bool puede_preguntar, bool directo_ble) {
  TicBle t;
  // La espera tras un NO acaba sola (y así no depende de que millis() no dé la vuelta mientras
  // tanto: pasados 49 días volvería a contar).
  if (espera_ && ahora - espera_desde_ >= BLE_ESPERA_TRAS_NO_MS) espera_ = false;

  const auto cortar = [&](MotivoCorte motivo, bool con_espera) {
    fase_ = FaseBle::Libre;
    preguntada_ = false;
    if (con_espera) esperar(ahora);
    t.accion = AccionBle::Cortar;
    t.motivo = motivo;
  };

  switch (fase_) {
    case FaseBle::Pregunta:
      if (!preguntada_) {
        if (!puede_preguntar) {
          cortar(MotivoCorte::NoAhora, true);   // sin preguntar: rechazada al momento
        } else {
          preguntada_ = true;
          t.accion = AccionBle::Preguntar;
        }
      } else if (ahora - enlace_ms_ >= BLE_PREGUNTA_MS) {
        cortar(MotivoCorte::Plazo, true);
      }
      break;
    case FaseBle::Aceptada:
      if (directo_ble) {
        linea_ms_ = ahora;   // con el directo no se corta: la cuenta empieza al pararlo
      } else if (ahora - linea_ms_ >= BLE_INACTIVA_MS) {
        cortar(MotivoCorte::Inactiva, false);
      }
      break;
    case FaseBle::Apagado:
    case FaseBle::Libre: break;
  }
  return t;
}

float EnlaceBle::fraccion_restante(uint32_t ahora) const {
  if (fase_ != FaseBle::Pregunta) return 0.0f;
  // ahora - enlace_ms_ sin signo: vale aunque millis() haya dado la vuelta entre medias.
  const uint32_t pasado = ahora - enlace_ms_;
  if (pasado >= BLE_PREGUNTA_MS) return 0.0f;
  return 1.0f - static_cast<float>(pasado) / static_cast<float>(BLE_PREGUNTA_MS);
}

bool ble_anunciar_ahora(bool ajuste, bool enlazado, bool en_sueno) {
  return ajuste && !enlazado && !en_sueno;
}
