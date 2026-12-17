// sueno.cpp — Cuándo puede dormir la placa (paso 43), sin Arduino ni ESP-IDF.

#include "sueno.h"

const char *sueno_motivo_nombre(MotivoDespierta m) {
  switch (m) {
    case MotivoDespierta::Ninguno: return "NINGUNO";
    case MotivoDespierta::Luz: return "LUZ";
    case MotivoDespierta::TrasApagar: return "TRAS_APAGAR";
    case MotivoDespierta::Pendiente: return "PENDIENTE";
    case MotivoDespierta::Bluetooth: return "BLUETOOTH";
    case MotivoDespierta::Vibrando: return "VIBRANDO";
    case MotivoDespierta::Rueda: return "RUEDA";
    case MotivoDespierta::Usb: return "USB";
    case MotivoDespierta::SinPorcentaje: return "SIN_PORCENTAJE";
    case MotivoDespierta::Reintento: return "REINTENTO";
    case MotivoDespierta::NoListo: return "NO_LISTO";
  }
  return "?";
}

uint32_t sueno_intervalo_bateria(bool apagada, FuenteBateria fuente) {
  return apagada && fuente == FuenteBateria::Bateria ? SUENO_BATERIA_APAGADA_MS
                                                     : SUENO_BATERIA_NORMAL_MS;
}

void Sueno::lectura(uint32_t ahora, uint32_t mv, bool datos_usb, FuenteBateria fuente) {
  // Cualquier pista de USB vale: una lectura alta suelta, los SOF o que el medidor aún
  // no diga batería (en USB o sin decidir).
  if (mv > BATERIA_USB_MV || datos_usb || fuente != FuenteBateria::Bateria) {
    usb_visto_ms_ = ahora;
  }
}

MotivoDespierta Sueno::motivo(const CondicionesSueno &c, uint32_t ahora) const {
  // El orden decide qué motivo sale por el Serial: primero lo que dura (la luz, el
  // USB), luego lo pasajero. Así, con el cable puesto y la pantalla apagada se ve "USB"
  // y no "TRAS_APAGAR" durante 30 s.
  if (!c.listo) return MotivoDespierta::NoListo;
  if (!c.apagada) return MotivoDespierta::Luz;
  // Resta sin signo: vale aunque millis() haya dado la vuelta.
  if (c.fuente != FuenteBateria::Bateria || ahora - usb_visto_ms_ < SUENO_SIN_USB_MS) {
    return MotivoDespierta::Usb;
  }
  if (!c.porcentaje_conocido) return MotivoDespierta::SinPorcentaje;
  if (ahora - c.apagada_desde_ms < SUENO_TRAS_APAGAR_MS) return MotivoDespierta::TrasApagar;
  if (c.guardado_pendiente || c.espera_pendiente) return MotivoDespierta::Pendiente;
  if (c.bluetooth) return MotivoDespierta::Bluetooth;
  if (c.vibrando) return MotivoDespierta::Vibrando;
  if (!c.rueda_en_reposo) return MotivoDespierta::Rueda;
  if (rechazo_pendiente_ && ahora - rechazo_ms_ < SUENO_REINTENTO_MS) {
    return MotivoDespierta::Reintento;
  }
  return MotivoDespierta::Ninguno;
}

bool Sueno::bus_puede_quedar_suelto(const CondicionesSueno &c) {
  return c.apagada && c.fuente == FuenteBateria::Bateria;
}

void Sueno::dormida(uint32_t ahora, bool por_rueda, bool rechazado, uint32_t ms) {
  ultima_ms_ = ahora;
  if (rechazado) {
    // No ha llegado a dormir (p. ej. una fuente de despertar ya activa): se espera un
    // poco antes de volver a pedirlo, para no intentarlo en cada vuelta de loop().
    rechazos_++;
    rechazo_pendiente_ = true;
    rechazo_ms_ = ahora;
    return;
  }
  rechazo_pendiente_ = false;
  veces_++;
  if (por_rueda) {
    por_rueda_++;
  } else {
    por_tiempo_++;
  }
  ms_dormida_ += ms;
}
