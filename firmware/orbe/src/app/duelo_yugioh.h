// duelo_yugioh.h — Lógica pura de duelo dedicado para Yu-Gi-Oh! TCG (8000 LP, hasta 5 cifras).
// Sin dependencias de Arduino, LVGL ni ui/: se prueba directamente en el PC.

#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int YGO_LP_INICIAL = 8000;
constexpr int YGO_LP_MAX = 99999;
constexpr int YGO_HISTORIAL_MAX = 32;
constexpr int YGO_CONTADORES_N = 4;
constexpr int YGO_CONTADOR_MAX = 99;
constexpr int YGO_ESCALAS_N = 5;
constexpr int YGO_ESCALAS[YGO_ESCALAS_N] = {100, 500, 1000, 50, 10};

constexpr int YGO_RELOJ_DEFECTO_MIN = 45;
constexpr int YGO_RELOJ_MIN_MIN = 5;
constexpr int YGO_RELOJ_MAX_MIN = 90;
constexpr size_t YGO_GUARDADO_TAM = 22;

enum class TipoAccionYgo : uint8_t {
  Delta = 0,
  Mitad = 1,
};

struct EntradaHistorialYgo {
  uint8_t jugador = 0;   // 0 = J1, 1 = J2
  TipoAccionYgo tipo = TipoAccionYgo::Delta;
  int32_t antes = 0;
  int32_t despues = 0;

  bool operator==(const EntradaHistorialYgo &) const = default;
};

// Formatea una entrada de historial en texto breve ("J1 -2500 (5500)", "J2 /2 (4000)").
void ygo_formatear_entrada(const EntradaHistorialYgo &e, char *buf, size_t tam);

// Nombre corto de un contador de cartas (0=MAGIA, 1=KAIJU, 2=TURNOS, 3=EXTRA).
const char *ygo_contador_nombre(int slot);

struct EventoRelojYgo {
  bool segundo_cambiado = false;
  bool aviso_5min = false;
  bool aviso_cero = false;
};

class DueloYugioh {
public:
  DueloYugioh();

  // Reinicia los LP a 8000/8000 y limpia el historial del duelo actual.
  // Si mantener_reloj es false, reinicia también victorias de Match y vuelve el reloj a reloj_min_.
  void reiniciar_duelo(bool mantener_reloj);

  // Al terminar un duelo (alguien en 0 LP), suma victoria al superviviente y prepara el siguiente
  // duelo en 8000/8000 manteniendo intacto el reloj de ronda.
  void siguiente_duelo();

  // Suma delta (positivo o negativo) al jugador activo, saturando en [0, 99999].
  bool sumar_lp(int delta, bool &toco_tope);

  // Divide entre 2 los LP del jugador activo aplicando redondeo oficial hacia arriba ((lp + 1) / 2)
  // y añade la entrada correspondiente al historial.
  bool dividir_mitad(int32_t &antes_out, int32_t &despues_out);

  // Añade una entrada al historial (más reciente primero, máximo YGO_HISTORIAL_MAX).
  void registrar_cambio(uint8_t jugador, int32_t antes, int32_t despues, TipoAccionYgo tipo);

  // Deshace el último cambio registrado en el historial y devuelve los LP al estado anterior.
  bool deshacer();

  void elegir_jugador(uint8_t j);
  void ciclar_escala();
  void set_j2_girado(bool girado) { j2_girado_ = girado; }

  bool sumar_contador(int slot, int delta, bool &toco_tope);
  void cero_contador(int slot);

  // Temporizador de ronda (solo se ajusta la duración base en pasos de 5 min mientras está pausado).
  void reloj_ajustar_minutos(int pasos);
  void reloj_alternar(uint32_t ahora_ms);
  void reloj_reiniciar();
  EventoRelojYgo reloj_tic(uint32_t ahora_ms);

  int32_t lp(int j) const { return (j == 0 || j == 1) ? lp_[j] : 0; }
  uint8_t victorias(int j) const { return (j == 0 || j == 1) ? victorias_[j] : 0; }
  uint8_t activo() const { return activo_; }
  int escala_idx() const { return escala_idx_; }
  int escala() const { return YGO_ESCALAS[escala_idx_]; }
  bool j2_girado() const { return j2_girado_; }
  int contador(int slot) const {
    return (slot >= 0 && slot < YGO_CONTADORES_N) ? contadores_[slot] : 0;
  }
  int historial_n() const { return historial_n_; }
  const EntradaHistorialYgo &historial(int idx) const { return historial_[idx]; }
  bool reloj_corriendo() const { return reloj_corriendo_; }
  int reloj_minutos_cfg() const { return reloj_min_; }
  uint32_t reloj_segundos() const { return (reloj_restante_ms_ + 999u) / 1000u; }
  uint32_t reloj_ms() const { return reloj_restante_ms_; }

  void serializar(uint8_t (&out)[YGO_GUARDADO_TAM]) const;
  bool deserializar(const uint8_t *in, size_t n, uint32_t ahora_ms);

private:
  int32_t lp_[2] = {YGO_LP_INICIAL, YGO_LP_INICIAL};
  uint8_t victorias_[2] = {0, 0};
  uint8_t contadores_[YGO_CONTADORES_N] = {0, 0, 0, 0};
  uint8_t activo_ = 0;
  uint8_t escala_idx_ = 0;
  bool j2_girado_ = false;

  EntradaHistorialYgo historial_[YGO_HISTORIAL_MAX];
  int historial_n_ = 0;

  uint8_t reloj_min_ = YGO_RELOJ_DEFECTO_MIN;
  uint32_t reloj_restante_ms_ = static_cast<uint32_t>(YGO_RELOJ_DEFECTO_MIN) * 60000u;
  uint32_t reloj_ultimo_ms_ = 0;
  bool reloj_corriendo_ = false;
  bool aviso_5min_dado_ = false;
  bool aviso_cero_dado_ = false;
};
