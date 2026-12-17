// recepcion_juego.cpp — Recibir un juego a trozos, sin Arduino.

#include "recepcion_juego.h"

#include <stdio.h>
#include <string.h>

#include "crc32.h"

Admision recepcion_admitir(uint32_t bytes, uint32_t max) {
  if (bytes == 0) return Admision::Orden;
  if (bytes > max) return Admision::Grande;
  return Admision::Vale;
}

bool RecepcionJuego::empezar(char *bufer, uint32_t bytes, uint32_t crc, uint32_t ahora,
                             uint32_t max) {
  if (activa() || bufer == nullptr || recepcion_admitir(bytes, max) != Admision::Vale) {
    return false;
  }
  bufer_ = bufer;
  bytes_ = bytes;
  recibidos_ = 0;
  crc_ = crc;
  crc_llevado_ = 0;
  ultima_ = ahora;
  acabada_ = false;
  return true;
}

AccionRecepcion RecepcionJuego::trozo(uint32_t offset, const char *datos, size_t n,
                                      uint32_t ahora) {
  AccionRecepcion a;
  a.recibidos = recibidos_;
  // Sin recepción (o ya acabada: el último OK se perdió y se repite el trozo), no hay a
  // qué añadirlo.
  if (!activa() || acabada_) {
    a.paso = PasoRecepcion::Orden;
    acabada_ = activa();
    return a;
  }
  ultima_ = ahora;
  if (offset < recibidos_) {
    // Ya lo tenía: se perdió el OK. Se confirma lo que hay, sin añadir nada.
    a.paso = PasoRecepcion::Confirmar;
    return a;
  }
  if (offset > recibidos_ || datos == nullptr || n == 0 || n > bytes_ - recibidos_) {
    a.paso = PasoRecepcion::Orden;
    acabada_ = true;
    return a;
  }
  memcpy(bufer_ + recibidos_, datos, n);
  crc_llevado_ = crc32_sumar(crc_llevado_, datos, n);
  recibidos_ += n;
  a.recibidos = recibidos_;
  if (recibidos_ < bytes_) {
    a.paso = PasoRecepcion::Confirmar;
    return a;
  }
  a.paso = crc_llevado_ == crc_ ? PasoRecepcion::Completo : PasoRecepcion::Crc;
  acabada_ = true;
  return a;
}

AccionRecepcion RecepcionJuego::atender(uint32_t ahora) {
  AccionRecepcion a;
  a.recibidos = recibidos_;
  // Restando: con la vuelta de millis() (cada 49,7 días) sigue saliendo bien.
  if (activa() && !acabada_ && ahora - ultima_ >= RECEPCION_ESPERA_MS) {
    a.paso = PasoRecepcion::Tiempo;
    acabada_ = true;
  }
  return a;
}

char *RecepcionJuego::terminar() {
  char *b = bufer_;
  *this = RecepcionJuego{};
  return b;
}
