// gestor_yugioh.h — Máquinas de estado puras para el Hub de Game Pong y el modo dedicado Yu-Gi-Oh! TCG.
// Sin dependencias de LVGL, Arduino ni ESP-IDF: se prueba directamente en el PC.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/aleatorio.h"
#include "../app/duelo_yugioh.h"
#include "../app/sonido_config.h"
#include "../app/tirada.h"
#include "carrusel.h"
#include "entrada.h"
#include "herramientas.h"
#include "pagina_menu.h"
#include "ultimas_tiradas.h"

enum class VibracionYgo : uint8_t {
  Ninguna = 0,
  Clic = 1,
  Doble = 2,
  Larga = 3,
};

enum class SonidoCueYgo : uint8_t {
  Ninguno = 0,
  ClicDial = 1,
  BajadaLp = 2,
  CeroLp = 3,
  CurarLp = 4,
  MonedaDado = 5,
  Alerta = 6,
};

// ---------------- Hub raíz de Game Pong (selector entre Magic, Yu-Gi-Oh! y Audio) ---------------

enum class AccionHub : uint8_t {
  Ninguna = 0,
  AbrirMagic = 1,
  AbrirYugioh = 2,
};

struct ReaccionHub {
  bool repintar = false;
  bool sonido_cambiado = false;
  VibracionYgo vibracion = VibracionYgo::Ninguna;
  SonidoCueYgo sonido = SonidoCueYgo::Ninguno;
  AccionHub accion = AccionHub::Ninguna;
};

class HubGamePong {
public:
  explicit HubGamePong(int opcion_inicial = 0);

  void elegir_inicio(int opcion);
  ReaccionHub atender(const Entrada &e, ConfigSonido &cfg);
  PaginaMenu pagina(const ConfigSonido &cfg) const;
  int seleccion() const { return carrusel_.seleccion(); }

private:
  Carrusel carrusel_;
};

// ---------------- Gestor de pantalla y duelo dedicado de Yu-Gi-Oh! -------------------------------

enum class PantallaYgo : uint8_t {
  LpDual = 0,
  MenuModo = 1,
  Reloj = 2,
  Historial = 3,
  Contadores = 4,
  Moneda = 5,
  DadoD6 = 6,
  ConfirmarReset = 7,
};

enum class AccionYgo : uint8_t {
  Ninguna = 0,
  IrAlHub = 1,
};

constexpr uint32_t YGO_AUDIO_DEMORA_MS = 650;
constexpr uint32_t YGO_CAMBIO_DEMORA_MS = 1800;
constexpr uint32_t YGO_AVISO_DEMORA_MS = 1500;
constexpr int YGO_HISTORIAL_LINEAS_VIS = 5;

struct ReaccionYgo {
  bool repintar = false;
  bool pantalla_cambiada = false;
  bool animar_tirada = false;
  bool cancelar_animacion = false;
  bool guardar_ya = false;
  bool guardar_diferido = false;
  VibracionYgo vibracion = VibracionYgo::Ninguna;
  SonidoCueYgo sonido = SonidoCueYgo::Ninguno;
  AccionYgo accion = AccionYgo::Ninguna;
};

struct EstadoVistaYgo {
  PantallaYgo pantalla = PantallaYgo::LpDual;
  int32_t lp[2] = {YGO_LP_INICIAL, YGO_LP_INICIAL};
  uint8_t victorias[2] = {0, 0};
  uint8_t activo = 0;
  int escala = 100;
  bool j2_girado = false;
  bool bloqueado = false;
  bool mostrar_aviso = false;
  char aviso_texto[24] = "";
  bool hay_cambio = false;
  uint8_t cambio_jugador = 0;
  int32_t cambio_delta = 0;
  uint32_t reloj_segundos = YGO_RELOJ_DEFECTO_MIN * 60u;
  int reloj_min_cfg = YGO_RELOJ_DEFECTO_MIN;
  bool reloj_corriendo = false;
  int historial_n = 0;
  int historial_scroll = 0;
  char historial_lineas[YGO_HISTORIAL_LINEAS_VIS][36] = {};
  int contadores[YGO_CONTADORES_N] = {};
  int contador_sel = 0;
};

class GestorYugioh {
public:
  explicit GestorYugioh(FuenteAleatoria rng = nullptr);

  void usar_rng(FuenteAleatoria rng) { rng_ = rng; }
  DueloYugioh &duelo() { return duelo_; }
  const DueloYugioh &duelo() const { return duelo_; }

  PantallaYgo pantalla() const { return pantalla_; }
  bool necesita_despertar_luz() const;

  ReaccionYgo tic(uint32_t ahora_ms);
  ReaccionYgo atender(const Entrada &e, uint32_t ahora_ms);
  void volver_a_lp();

  EstadoVistaYgo estado_vista() const;
  PaginaMenu pagina() const;
  TextosTirada textos_tirada(bool animando) const;
  LadoMoneda moneda_resultado() const { return moneda_cara_; }
  TipoDado dado_actual() const { return TipoDado::D6; }
  int dados_cuantos() const { return dados_ygo_; }

private:
  void ir_a(PantallaYgo p, ReaccionYgo &r);
  void consolidar_cambio(ReaccionYgo *r_opt, uint32_t ahora_ms, bool emitir_sonido);
  void fijar_aviso(const char *txt, uint32_t ahora_ms);

  ReaccionYgo atender_lp(const Entrada &e, uint32_t ahora_ms);
  ReaccionYgo atender_menu(const Entrada &e);
  ReaccionYgo atender_reloj(const Entrada &e, uint32_t ahora_ms);
  ReaccionYgo atender_historial(const Entrada &e);
  ReaccionYgo atender_contadores(const Entrada &e);
  ReaccionYgo atender_moneda(const Entrada &e);
  ReaccionYgo atender_dado(const Entrada &e);
  ReaccionYgo atender_confirmar(const Entrada &e);

  DueloYugioh duelo_;
  FuenteAleatoria rng_ = nullptr;
  PantallaYgo pantalla_ = PantallaYgo::LpDual;
  Carrusel menu_;
  Carrusel confirmar_;

  bool bloqueado_ = false;
  uint32_t aviso_hasta_ms_ = 0;
  char aviso_texto_[24] = "";

  bool cambio_activo_ = false;
  uint8_t delta_jugador_ = 0;
  int32_t delta_antes_lp_ = 0;
  uint32_t audio_pendiente_hasta_ms_ = 0;
  uint32_t cambio_hasta_ms_ = 0;

  int historial_scroll_ = 0;
  int contador_sel_ = 0;

  bool moneda_lanzada_ = false;
  LadoMoneda moneda_cara_ = LadoMoneda::Cara;
  UltimasTiradas ultimas_moneda_;

  int dados_ygo_ = 1;
  bool dado_lanzado_ = false;
  int valores_dado_[DADOS_MAX] = {1, 1, 1, 1};
  UltimasTiradas ultimas_dado_;
};
