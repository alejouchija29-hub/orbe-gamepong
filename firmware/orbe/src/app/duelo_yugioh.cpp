// duelo_yugioh.cpp — Lógica pura de duelo Yu-Gi-Oh! TCG sin dependencias de hardware ni UI.

#include "duelo_yugioh.h"

#include <stdio.h>

namespace {

constexpr uint8_t MAGIC_YGO = 0x59;   // 'Y'
constexpr uint8_t VERSION_YGO = 1;

const char *const CONTADOR_NOMBRES[YGO_CONTADORES_N] = {
    "MAGIA",
    "KAIJU",
    "TURNOS",
    "EXTRA",
};

inline void escribir_i32_le(uint8_t *p, int32_t v) {
  const uint32_t u = static_cast<uint32_t>(v);
  p[0] = static_cast<uint8_t>(u & 0xFFu);
  p[1] = static_cast<uint8_t>((u >> 8) & 0xFFu);
  p[2] = static_cast<uint8_t>((u >> 16) & 0xFFu);
  p[3] = static_cast<uint8_t>((u >> 24) & 0xFFu);
}

inline int32_t leer_i32_le(const uint8_t *p) {
  const uint32_t u = static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
                     (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
  return static_cast<int32_t>(u);
}

inline void escribir_u16_le(uint8_t *p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFFu);
  p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
}

inline uint16_t leer_u16_le(const uint8_t *p) {
  return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

}  // namespace

void ygo_formatear_entrada(const EntradaHistorialYgo &e, char *buf, size_t tam) {
  if (buf == nullptr || tam == 0) return;
  const int j = (e.jugador == 1) ? 2 : 1;
  if (e.tipo == TipoAccionYgo::Mitad) {
    snprintf(buf, tam, "J%d /2 (%ld)", j, static_cast<long>(e.despues));
    return;
  }
  const int32_t diff = e.despues - e.antes;
  if (diff >= 0) {
    snprintf(buf, tam, "J%d +%ld (%ld)", j, static_cast<long>(diff),
             static_cast<long>(e.despues));
  } else {
    snprintf(buf, tam, "J%d %ld (%ld)", j, static_cast<long>(diff),
             static_cast<long>(e.despues));
  }
}

const char *ygo_contador_nombre(int slot) {
  if (slot < 0 || slot >= YGO_CONTADORES_N) return "";
  return CONTADOR_NOMBRES[slot];
}

DueloYugioh::DueloYugioh() = default;

void DueloYugioh::reiniciar_duelo(bool mantener_reloj) {
  lp_[0] = YGO_LP_INICIAL;
  lp_[1] = YGO_LP_INICIAL;
  activo_ = 0;
  historial_n_ = 0;
  for (int i = 0; i < YGO_CONTADORES_N; i++) contadores_[i] = 0;
  if (!mantener_reloj) {
    victorias_[0] = 0;
    victorias_[1] = 0;
    reloj_reiniciar();
  }
}

void DueloYugioh::siguiente_duelo() {
  if (lp_[0] == 0 && lp_[1] > 0 && victorias_[1] < 2) {
    victorias_[1]++;
  } else if (lp_[1] == 0 && lp_[0] > 0 && victorias_[0] < 2) {
    victorias_[0]++;
  }
  reiniciar_duelo(true);
}

bool DueloYugioh::sumar_lp(int delta, bool &toco_tope) {
  toco_tope = false;
  if (delta == 0) return false;
  const int32_t antes = lp_[activo_];
  int64_t crudo = static_cast<int64_t>(antes) + static_cast<int64_t>(delta);
  if (crudo <= 0) {
    crudo = 0;
    toco_tope = true;
  } else if (crudo >= YGO_LP_MAX) {
    crudo = YGO_LP_MAX;
    toco_tope = true;
  }
  const int32_t nuevo = static_cast<int32_t>(crudo);
  if (nuevo == antes) return false;
  lp_[activo_] = nuevo;
  return true;
}

bool DueloYugioh::dividir_mitad(int32_t &antes_out, int32_t &despues_out) {
  const int32_t antes = lp_[activo_];
  if (antes <= 0) {
    antes_out = antes;
    despues_out = antes;
    return false;
  }
  // Regla oficial de Konami: los decimales .5 siempre redondean hacia arriba.
  const int32_t despues = (antes == 1) ? 1 : (antes + 1) / 2;
  lp_[activo_] = despues;
  registrar_cambio(activo_, antes, despues, TipoAccionYgo::Mitad);
  antes_out = antes;
  despues_out = despues;
  return true;
}

void DueloYugioh::registrar_cambio(uint8_t jugador, int32_t antes, int32_t despues,
                                   TipoAccionYgo tipo) {
  if (antes == despues) return;
  const int limite = historial_n_ < YGO_HISTORIAL_MAX ? historial_n_ : YGO_HISTORIAL_MAX - 1;
  for (int i = limite; i > 0; i--) historial_[i] = historial_[i - 1];
  historial_[0] = EntradaHistorialYgo{jugador <= 1 ? jugador : uint8_t(0), tipo, antes, despues};
  if (historial_n_ < YGO_HISTORIAL_MAX) historial_n_++;
}

bool DueloYugioh::deshacer() {
  if (historial_n_ <= 0) return false;
  const EntradaHistorialYgo ultima = historial_[0];
  for (int i = 0; i < historial_n_ - 1; i++) historial_[i] = historial_[i + 1];
  historial_n_--;
  if (ultima.jugador <= 1) {
    lp_[ultima.jugador] = ultima.antes;
    activo_ = ultima.jugador;
  }
  return true;
}

void DueloYugioh::elegir_jugador(uint8_t j) {
  if (j <= 1) activo_ = j;
}

void DueloYugioh::ciclar_escala() {
  escala_idx_ = static_cast<uint8_t>((escala_idx_ + 1) % YGO_ESCALAS_N);
}

bool DueloYugioh::sumar_contador(int slot, int delta, bool &toco_tope) {
  toco_tope = false;
  if (slot < 0 || slot >= YGO_CONTADORES_N || delta == 0) return false;
  const int antes = contadores_[slot];
  int nuevo = antes + delta;
  if (nuevo <= 0) {
    nuevo = 0;
    toco_tope = true;
  } else if (nuevo >= YGO_CONTADOR_MAX) {
    nuevo = YGO_CONTADOR_MAX;
    toco_tope = true;
  }
  if (nuevo == antes) return false;
  contadores_[slot] = static_cast<uint8_t>(nuevo);
  return true;
}

void DueloYugioh::cero_contador(int slot) {
  if (slot < 0 || slot >= YGO_CONTADORES_N) return;
  contadores_[slot] = 0;
}

void DueloYugioh::reloj_ajustar_minutos(int pasos) {
  if (reloj_corriendo_ || pasos == 0) return;
  int m = static_cast<int>(reloj_min_) + pasos * 5;
  if (m < YGO_RELOJ_MIN_MIN) m = YGO_RELOJ_MIN_MIN;
  if (m > YGO_RELOJ_MAX_MIN) m = YGO_RELOJ_MAX_MIN;
  reloj_min_ = static_cast<uint8_t>(m);
  reloj_restante_ms_ = static_cast<uint32_t>(reloj_min_) * 60000u;
  aviso_5min_dado_ = (reloj_restante_ms_ <= 300000u);
  aviso_cero_dado_ = false;
}

void DueloYugioh::reloj_alternar(uint32_t ahora_ms) {
  if (reloj_corriendo_) {
    reloj_tic(ahora_ms);
    reloj_corriendo_ = false;
  } else {
    if (reloj_restante_ms_ == 0) {
      reloj_restante_ms_ = static_cast<uint32_t>(reloj_min_) * 60000u;
      aviso_5min_dado_ = (reloj_restante_ms_ <= 300000u);
      aviso_cero_dado_ = false;
    }
    reloj_ultimo_ms_ = ahora_ms;
    reloj_corriendo_ = true;
  }
}

void DueloYugioh::reloj_reiniciar() {
  reloj_corriendo_ = false;
  reloj_restante_ms_ = static_cast<uint32_t>(reloj_min_) * 60000u;
  aviso_5min_dado_ = (reloj_restante_ms_ <= 300000u);
  aviso_cero_dado_ = false;
}

EventoRelojYgo DueloYugioh::reloj_tic(uint32_t ahora_ms) {
  EventoRelojYgo ev;
  if (!reloj_corriendo_) return ev;

  const uint32_t antes_s = reloj_segundos();
  const uint32_t dt = ahora_ms - reloj_ultimo_ms_;
  reloj_ultimo_ms_ = ahora_ms;
  if (dt == 0) return ev;

  const uint32_t antes_ms = reloj_restante_ms_;
  if (dt >= reloj_restante_ms_) {
    reloj_restante_ms_ = 0;
    reloj_corriendo_ = false;
  } else {
    reloj_restante_ms_ -= dt;
  }

  const uint32_t despues_s = reloj_segundos();
  ev.segundo_cambiado = (despues_s != antes_s);

  if (!aviso_5min_dado_ && antes_ms > 300000u && reloj_restante_ms_ <= 300000u &&
      reloj_restante_ms_ > 0) {
    aviso_5min_dado_ = true;
    ev.aviso_5min = true;
  }
  if (!aviso_cero_dado_ && antes_ms > 0 && reloj_restante_ms_ == 0) {
    aviso_cero_dado_ = true;
    ev.aviso_cero = true;
  }
  return ev;
}

void DueloYugioh::serializar(uint8_t (&out)[YGO_GUARDADO_TAM]) const {
  out[0] = MAGIC_YGO;
  out[1] = VERSION_YGO;
  escribir_i32_le(out + 2, lp_[0]);
  escribir_i32_le(out + 6, lp_[1]);
  out[10] = victorias_[0];
  out[11] = victorias_[1];
  for (int i = 0; i < YGO_CONTADORES_N; i++) out[12 + i] = contadores_[i];
  out[16] = activo_;
  out[17] = escala_idx_;
  out[18] = reloj_min_;
  out[19] = j2_girado_ ? 1u : 0u;
  const uint32_t segs = reloj_segundos();
  const uint16_t segs16 = segs > 65535u ? 65535u : static_cast<uint16_t>(segs);
  escribir_u16_le(out + 20, segs16);
}

bool DueloYugioh::deserializar(const uint8_t *in, size_t n, uint32_t ahora_ms) {
  if (in == nullptr || n != YGO_GUARDADO_TAM) return false;
  if (in[0] != MAGIC_YGO || in[1] != VERSION_YGO) return false;

  const int32_t lp0 = leer_i32_le(in + 2);
  const int32_t lp1 = leer_i32_le(in + 6);
  if (lp0 < 0 || lp0 > YGO_LP_MAX || lp1 < 0 || lp1 > YGO_LP_MAX) return false;

  lp_[0] = lp0;
  lp_[1] = lp1;
  victorias_[0] = in[10] <= 2 ? in[10] : 2;
  victorias_[1] = in[11] <= 2 ? in[11] : 2;
  for (int i = 0; i < YGO_CONTADORES_N; i++) {
    contadores_[i] = in[12 + i] <= YGO_CONTADOR_MAX ? in[12 + i] : YGO_CONTADOR_MAX;
  }
  activo_ = in[16] <= 1 ? in[16] : 0;
  escala_idx_ = in[17] < YGO_ESCALAS_N ? in[17] : 0;
  uint8_t m = in[18];
  if (m < YGO_RELOJ_MIN_MIN) m = YGO_RELOJ_MIN_MIN;
  if (m > YGO_RELOJ_MAX_MIN) m = YGO_RELOJ_MAX_MIN;
  reloj_min_ = m;
  j2_girado_ = (in[19] & 1u) != 0;

  uint32_t segs = leer_u16_le(in + 20);
  const uint32_t max_s = static_cast<uint32_t>(reloj_min_) * 60u;
  if (segs > max_s) segs = max_s;
  reloj_restante_ms_ = segs * 1000u;
  reloj_corriendo_ = false;
  reloj_ultimo_ms_ = ahora_ms;
  aviso_5min_dado_ = (reloj_restante_ms_ <= 300000u);
  aviso_cero_dado_ = (reloj_restante_ms_ == 0);
  historial_n_ = 0;
  return true;
}
