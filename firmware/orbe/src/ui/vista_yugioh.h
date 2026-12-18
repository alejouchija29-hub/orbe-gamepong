// vista_yugioh.h — Vista circular LVGL 9.6 para el modo dedicado Yu-Gi-Oh! TCG.
// Cubre LP dual (con giro opcional de J2 en A8/PSRAM), reloj de ronda, historial y contadores.
// La cabecera no incluye <lvgl.h>.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "gestor_yugioh.h"
#include "tema.h"

struct _lv_obj_t;

class VistaYugioh {
public:
  bool iniciar();
  void cargar();
  _lv_obj_t *pantalla() const { return pantalla_; }

  // Búferes opcionales en PSRAM para girar 180° los LP del Jugador 2 sin bloquear la RAM interna.
  void preparar_giro_j2(uint8_t *trabajo, size_t n_trabajo, uint8_t *origen, size_t n_origen,
                        uint8_t *destino, size_t n_destino);

  void mostrar(const EstadoVistaYgo &e, const Tema &t);

private:
  void mostrar_lp(const EstadoVistaYgo &e, const Tema &t, bool todo);
  void mostrar_reloj(const EstadoVistaYgo &e, const Tema &t, bool todo);
  void mostrar_historial(const EstadoVistaYgo &e, const Tema &t, bool todo);
  void mostrar_contadores(const EstadoVistaYgo &e, const Tema &t, bool todo);
  void actualizar_j2_girado(const char *texto, bool grande, uint32_t color);

  _lv_obj_t *pantalla_ = nullptr;

  // Panel LP Dual
  _lv_obj_t *panel_lp_ = nullptr;
  _lv_obj_t *j2_fondo_ = nullptr;
  _lv_obj_t *j1_fondo_ = nullptr;
  _lv_obj_t *separador_ = nullptr;
  _lv_obj_t *arco_j2_ = nullptr;
  _lv_obj_t *arco_j1_ = nullptr;
  _lv_obj_t *j2_rotulo_ = nullptr;
  _lv_obj_t *j1_rotulo_ = nullptr;
  _lv_obj_t *pip_j2_[2] = {nullptr, nullptr};
  _lv_obj_t *pip_j1_[2] = {nullptr, nullptr};
  _lv_obj_t *j2_lp_lbl_ = nullptr;
  _lv_obj_t *j2_lp_img_ = nullptr;
  _lv_obj_t *j1_lp_lbl_ = nullptr;
  _lv_obj_t *escala_caja_ = nullptr;
  _lv_obj_t *escala_lbl_ = nullptr;
  _lv_obj_t *centro_caja_ = nullptr;
  _lv_obj_t *centro_lbl_ = nullptr;
  _lv_obj_t *mitad_caja_ = nullptr;
  _lv_obj_t *mitad_lbl_ = nullptr;
  _lv_obj_t *delta_lbl_ = nullptr;

  // Panel Reloj de Ronda
  _lv_obj_t *panel_reloj_ = nullptr;
  _lv_obj_t *reloj_anillo_ = nullptr;
  _lv_obj_t *reloj_titulo_ = nullptr;
  _lv_obj_t *reloj_tiempo_ = nullptr;
  _lv_obj_t *reloj_estado_ = nullptr;
  _lv_obj_t *reloj_pista_1_ = nullptr;
  _lv_obj_t *reloj_pista_2_ = nullptr;

  // Panel Historial
  _lv_obj_t *panel_historial_ = nullptr;
  _lv_obj_t *hist_titulo_ = nullptr;
  _lv_obj_t *hist_filas_[YGO_HISTORIAL_LINEAS_VIS] = {};
  _lv_obj_t *hist_pista_ = nullptr;

  // Panel Contadores de cartas
  _lv_obj_t *panel_contadores_ = nullptr;
  _lv_obj_t *cnt_cajas_[YGO_CONTADORES_N] = {};
  _lv_obj_t *cnt_nombres_[YGO_CONTADORES_N] = {};
  _lv_obj_t *cnt_valores_[YGO_CONTADORES_N] = {};
  _lv_obj_t *cnt_cero_caja_ = nullptr;
  _lv_obj_t *cnt_cero_lbl_ = nullptr;

  // Búferes PSRAM para rotación 180° en A8 de J2
  uint8_t *psram_trabajo_ = nullptr;
  size_t psram_n_trabajo_ = 0;
  uint8_t *psram_origen_ = nullptr;
  size_t psram_n_origen_ = 0;
  uint8_t *psram_destino_ = nullptr;
  size_t psram_n_destino_ = 0;
  char j2_img_texto_[12] = "";
  bool j2_img_grande_ = false;
  bool j2_img_lista_ = false;

  EstadoVistaYgo mostrado_;
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
};
