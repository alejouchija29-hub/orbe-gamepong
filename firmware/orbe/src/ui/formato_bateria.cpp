// formato_bateria.cpp — Reglas de cómo se presenta la batería, sin LVGL.

#include "formato_bateria.h"

#include <stdio.h>
#include <string.h>

bool IndicadorBateria::operator==(const IndicadorBateria &o) const {
  return icono == o.icono && color == o.color && strcmp(porcentaje, o.porcentaje) == 0;
}

IndicadorBateria formato_bateria(const EstadoBateria &e, bool en_partida,
                                 bool con_porcentaje) {
  IndicadorBateria ind;   // Ninguno, Normal y sin texto
  // En la partida, nada (paso 55): ni el USB ni la crítica.
  if (en_partida) return ind;
  if (e.usb) {
    // Con BATERÍA: NO, tampoco el símbolo USB.
    if (con_porcentaje) ind.icono = IconoBateria::Usb;
    return ind;
  }
  if (!e.conocido) return ind;
  // Con BATERÍA: NO no se pinta nada, salvo el aviso de batería crítica.
  if (!con_porcentaje && !e.critica) return ind;

  // Un nivel fuera de 0..4 no debería llegar; si llega, se acota a Llena.
  const int nivel = e.nivel > 4 ? 4 : e.nivel;
  ind.icono = static_cast<IconoBateria>(static_cast<int>(IconoBateria::Vacia) + nivel);
  if (e.critica) {
    ind.color = ColorBateria::Critica;
  } else if (e.baja) {
    ind.color = ColorBateria::Baja;
  } else {
    ind.color = ColorBateria::Normal;
  }
  if (con_porcentaje || e.critica) {
    snprintf(ind.porcentaje, FORMATO_BATERIA_TAM, "%u%%", (unsigned)e.porcentaje);
  }
  return ind;
}

VibracionBateria bateria_vibracion(AvisoBateria a, const EstadoBateria &e,
                                   bool porcentaje_visible) {
  // Con USB no hay avisos (MedidorBateria los borra), pero por si acaso: cargando no
  // tiene sentido avisar de que se acaba.
  if (e.usb) return VibracionBateria::Ninguna;
  switch (a) {
    case AvisoBateria::Ninguno: return VibracionBateria::Ninguna;
    case AvisoBateria::Baja:
      return porcentaje_visible ? VibracionBateria::Baja : VibracionBateria::Ninguna;
    case AvisoBateria::Critica: return VibracionBateria::Critica;
  }
  return VibracionBateria::Ninguna;
}
