// vista_yugioh.cpp — Pintado LVGL 9.6 para el modo dedicado Yu-Gi-Oh! TCG.
// Usa exclusivamente colores de Tema vía vista_color() y mantiene todos los objetos hijos
// no clicables y sin scroll para que ReceptorTactil capture los toques en pantalla_.

#include "vista_yugioh.h"

#include <lvgl.h>
#include <stdio.h>
#include <string.h>

#include "mesa.h"
#include "texto_a8.h"
#include "vista_anillo.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuente_a8.h"
#include "vista_fuentes.h"

namespace {

constexpr int32_t YGO_LADO = 2 * MESA_MEDIO_LADO;
constexpr int32_t YGO_HALF = MESA_MEDIO_LADO;
constexpr int32_t YGO_TEXTO_ANCHO = 310;
constexpr int YGO_A8_LADO = 80;

static lv_image_dsc_t s_j2_img_dsc;

lv_obj_t *crear_capa(lv_obj_t *padre) {
  lv_obj_t *o = lv_obj_create(padre);
  if (o == nullptr) return nullptr;
  lv_obj_remove_style_all(o);
  lv_obj_set_clickable(o, false);
  lv_obj_set_scrollable(o, false);
  lv_obj_set_size(o, YGO_LADO, YGO_LADO);
  lv_obj_set_pos(o, 0, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
  return o;
}

lv_obj_t *crear_caja(lv_obj_t *padre, int32_t w, int32_t h, int32_t radio) {
  lv_obj_t *o = lv_obj_create(padre);
  if (o == nullptr) return nullptr;
  lv_obj_remove_style_all(o);
  lv_obj_set_clickable(o, false);
  lv_obj_set_scrollable(o, false);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radio, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
  return o;
}

lv_obj_t *crear_etiqueta(lv_obj_t *padre, const lv_font_t *fuente) {
  lv_obj_t *e = lv_label_create(padre);
  if (e == nullptr) return nullptr;
  lv_obj_set_style_text_font(e, fuente, 0);
  lv_obj_set_style_text_align(e, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_opa(e, LV_OPA_COVER, 0);
  lv_label_set_text(e, "");
  return e;
}

void formatear_mm_ss(uint32_t segs, char *buf, size_t tam) {
  const uint32_t mm = segs / 60u;
  const uint32_t ss = segs % 60u;
  snprintf(buf, tam, "%02lu:%02lu", static_cast<unsigned long>(mm), static_cast<unsigned long>(ss));
}

int32_t arco_lp_fin(int32_t inicio, int32_t span, int32_t lp) {
  if (lp <= 0) return inicio;
  if (lp >= YGO_LP_INICIAL) return inicio + span;
  const int32_t frac = (lp * span + (YGO_LP_INICIAL / 2)) / YGO_LP_INICIAL;
  return inicio + (frac < 4 ? 4 : frac);
}

void mostrar_texto_if(lv_obj_t *lbl, const char *txt) {
  const char *actual = lv_label_get_text(lbl);
  if (actual == nullptr || strcmp(actual, txt) != 0) {
    lv_label_set_text(lbl, txt);
  }
}

}  // namespace

void VistaYugioh::preparar_giro_j2(uint8_t *trabajo, size_t n_trabajo, uint8_t *origen,
                                   size_t n_origen, uint8_t *destino, size_t n_destino) {
  psram_trabajo_ = trabajo;
  psram_n_trabajo_ = n_trabajo;
  psram_origen_ = origen;
  psram_n_origen_ = n_origen;
  psram_destino_ = destino;
  psram_n_destino_ = n_destino;
  j2_img_lista_ = false;
  j2_img_texto_[0] = '\0';
}

bool VistaYugioh::iniciar() {
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;

  // ---------------- Panel LP Dual ----------------
  panel_lp_ = crear_capa(pantalla_);
  if (panel_lp_ == nullptr) return false;

  j2_fondo_ = crear_caja(panel_lp_, YGO_LADO, YGO_HALF, 0);
  j1_fondo_ = crear_caja(panel_lp_, YGO_LADO, YGO_HALF, 0);
  separador_ = crear_caja(panel_lp_, YGO_LADO, 2, 0);
  if (j2_fondo_ == nullptr || j1_fondo_ == nullptr || separador_ == nullptr) return false;
  lv_obj_set_pos(j2_fondo_, 0, 0);
  lv_obj_set_pos(j1_fondo_, 0, YGO_HALF);
  lv_obj_align(separador_, LV_ALIGN_CENTER, 0, 0);

  arco_j2_ = vista_anillo_tramo_crear(panel_lp_, MESA_ARCO_ELEGIDO);
  arco_j1_ = vista_anillo_tramo_crear(panel_lp_, MESA_ARCO_ELEGIDO);
  if (arco_j2_ == nullptr || arco_j1_ == nullptr) return false;
  lv_arc_set_bg_angles(arco_j2_, 200, 340);
  lv_arc_set_bg_angles(arco_j1_, 20, 160);

  j2_rotulo_ = crear_etiqueta(panel_lp_, &montserrat_texto_14);
  j1_rotulo_ = crear_etiqueta(panel_lp_, &montserrat_texto_14);
  if (j2_rotulo_ == nullptr || j1_rotulo_ == nullptr) return false;
  lv_label_set_text(j2_rotulo_, "J2");
  lv_label_set_text(j1_rotulo_, "J1");
  lv_obj_align(j2_rotulo_, LV_ALIGN_CENTER, 0, -128);
  lv_obj_align(j1_rotulo_, LV_ALIGN_CENTER, 0, 128);

  for (int i = 0; i < 2; i++) {
    pip_j2_[i] = crear_caja(panel_lp_, 8, 8, LV_RADIUS_CIRCLE);
    pip_j1_[i] = crear_caja(panel_lp_, 8, 8, LV_RADIUS_CIRCLE);
    if (pip_j2_[i] == nullptr || pip_j1_[i] == nullptr) return false;
    const int32_t dx = (i == 0) ? -22 : 22;
    lv_obj_align(pip_j2_[i], LV_ALIGN_CENTER, dx, -128);
    lv_obj_align(pip_j1_[i], LV_ALIGN_CENTER, dx, 128);
  }

  j2_lp_lbl_ = crear_etiqueta(panel_lp_, &montserrat_mesa_58);
  j1_lp_lbl_ = crear_etiqueta(panel_lp_, &montserrat_mesa_58);
  if (j2_lp_lbl_ == nullptr || j1_lp_lbl_ == nullptr) return false;
  lv_obj_set_width(j2_lp_lbl_, YGO_TEXTO_ANCHO);
  lv_obj_set_width(j1_lp_lbl_, YGO_TEXTO_ANCHO);
  lv_obj_align(j2_lp_lbl_, LV_ALIGN_CENTER, 0, -80);
  lv_obj_align(j1_lp_lbl_, LV_ALIGN_CENTER, 0, 80);

  j2_lp_img_ = lv_image_create(panel_lp_);
  if (j2_lp_img_ == nullptr) return false;
  lv_obj_set_scrollable(j2_lp_img_, false);
  lv_obj_set_style_image_recolor_opa(j2_lp_img_, LV_OPA_COVER, 0);
  lv_obj_align(j2_lp_img_, LV_ALIGN_CENTER, 0, -80);
  lv_obj_set_hidden(j2_lp_img_, true);

  escala_caja_ = crear_caja(panel_lp_, 88, 36, LV_RADIUS_CIRCLE);
  centro_caja_ = crear_caja(panel_lp_, 104, 40, LV_RADIUS_CIRCLE);
  mitad_caja_ = crear_caja(panel_lp_, 88, 36, LV_RADIUS_CIRCLE);
  if (escala_caja_ == nullptr || centro_caja_ == nullptr || mitad_caja_ == nullptr) return false;
  lv_obj_set_style_border_width(escala_caja_, 2, 0);
  lv_obj_set_style_border_width(centro_caja_, 2, 0);
  lv_obj_set_style_border_width(mitad_caja_, 2, 0);
  lv_obj_align(escala_caja_, LV_ALIGN_CENTER, -104, 0);
  lv_obj_align(centro_caja_, LV_ALIGN_CENTER, 0, 0);
  lv_obj_align(mitad_caja_, LV_ALIGN_CENTER, 104, 0);

  escala_lbl_ = crear_etiqueta(escala_caja_, &montserrat_texto_14);
  centro_lbl_ = crear_etiqueta(centro_caja_, &montserrat_texto_20);
  mitad_lbl_ = crear_etiqueta(mitad_caja_, &montserrat_texto_20);
  if (escala_lbl_ == nullptr || centro_lbl_ == nullptr || mitad_lbl_ == nullptr) return false;
  lv_obj_align(escala_lbl_, LV_ALIGN_CENTER, 0, 0);
  lv_obj_align(centro_lbl_, LV_ALIGN_CENTER, 0, 0);
  lv_obj_align(mitad_lbl_, LV_ALIGN_CENTER, 0, 0);
  lv_label_set_text(mitad_lbl_, "/2");

  delta_lbl_ = vista_etiqueta_oculta(panel_lp_, &montserrat_texto_14);
  if (delta_lbl_ == nullptr) return false;
  vista_capsula_estilo(delta_lbl_);

  // ---------------- Panel Reloj ----------------
  panel_reloj_ = crear_capa(pantalla_);
  if (panel_reloj_ == nullptr) return false;
  lv_obj_set_style_bg_opa(panel_reloj_, LV_OPA_COVER, 0);
  lv_obj_set_hidden(panel_reloj_, true);

  reloj_anillo_ = vista_anillo_tramo_crear(panel_reloj_, VISTA_ANILLO_TRAZO);
  if (reloj_anillo_ == nullptr) return false;
  lv_arc_set_bg_angles(reloj_anillo_, 120, 60);

  reloj_titulo_ = crear_etiqueta(panel_reloj_, &montserrat_texto_24);
  reloj_tiempo_ = crear_etiqueta(panel_reloj_, &montserrat_texto_40);
  reloj_estado_ = crear_etiqueta(panel_reloj_, &montserrat_texto_20);
  reloj_pista_1_ = crear_etiqueta(panel_reloj_, &montserrat_texto_14);
  reloj_pista_2_ = crear_etiqueta(panel_reloj_, &montserrat_texto_14);
  if (reloj_titulo_ == nullptr || reloj_tiempo_ == nullptr || reloj_estado_ == nullptr ||
      reloj_pista_1_ == nullptr || reloj_pista_2_ == nullptr) {
    return false;
  }
  lv_label_set_text(reloj_titulo_, "RELOJ RONDA");
  lv_label_set_text(reloj_pista_1_, "GIRO: MIN  TOCA: PLAY");
  lv_label_set_text(reloj_pista_2_, "TOCA ABAJO: REINICIAR");
  lv_obj_align(reloj_titulo_, LV_ALIGN_CENTER, 0, -78);
  lv_obj_align(reloj_tiempo_, LV_ALIGN_CENTER, 0, -18);
  lv_obj_align(reloj_estado_, LV_ALIGN_CENTER, 0, 32);
  lv_obj_align(reloj_pista_1_, LV_ALIGN_CENTER, 0, 70);
  lv_obj_align(reloj_pista_2_, LV_ALIGN_CENTER, 0, 96);

  // ---------------- Panel Historial ----------------
  panel_historial_ = crear_capa(pantalla_);
  if (panel_historial_ == nullptr) return false;
  lv_obj_set_style_bg_opa(panel_historial_, LV_OPA_COVER, 0);
  lv_obj_set_hidden(panel_historial_, true);

  hist_titulo_ = crear_etiqueta(panel_historial_, &montserrat_texto_24);
  hist_pista_ = crear_etiqueta(panel_historial_, &montserrat_texto_14);
  if (hist_titulo_ == nullptr || hist_pista_ == nullptr) return false;
  lv_label_set_text(hist_titulo_, "HISTORIAL");
  lv_label_set_text(hist_pista_, "TOCA ABAJO: DESHACER");
  lv_obj_align(hist_titulo_, LV_ALIGN_CENTER, 0, -114);
  lv_obj_align(hist_pista_, LV_ALIGN_CENTER, 0, 102);

  for (int i = 0; i < YGO_HISTORIAL_LINEAS_VIS; i++) {
    hist_filas_[i] = crear_etiqueta(panel_historial_, &montserrat_texto_14);
    if (hist_filas_[i] == nullptr) return false;
    lv_obj_set_width(hist_filas_[i], 280);
    lv_label_set_long_mode(hist_filas_[i], LV_LABEL_LONG_MODE_DOTS);
    lv_obj_align(hist_filas_[i], LV_ALIGN_CENTER, 0, -64 + i * 32);
  }

  // ---------------- Panel Contadores ----------------
  panel_contadores_ = crear_capa(pantalla_);
  if (panel_contadores_ == nullptr) return false;
  lv_obj_set_style_bg_opa(panel_contadores_, LV_OPA_COVER, 0);
  lv_obj_set_hidden(panel_contadores_, true);

  static constexpr int32_t kCntDx[YGO_CONTADORES_N] = {-68, 68, -68, 68};
  static constexpr int32_t kCntDy[YGO_CONTADORES_N] = {-56, -56, 56, 56};
  for (int i = 0; i < YGO_CONTADORES_N; i++) {
    cnt_cajas_[i] = crear_caja(panel_contadores_, 110, 84, 18);
    if (cnt_cajas_[i] == nullptr) return false;
    lv_obj_align(cnt_cajas_[i], LV_ALIGN_CENTER, kCntDx[i], kCntDy[i]);
    cnt_nombres_[i] = crear_etiqueta(cnt_cajas_[i], &montserrat_texto_14);
    cnt_valores_[i] = crear_etiqueta(cnt_cajas_[i], &montserrat_texto_32);
    if (cnt_nombres_[i] == nullptr || cnt_valores_[i] == nullptr) return false;
    lv_label_set_text(cnt_nombres_[i], ygo_contador_nombre(i));
    lv_obj_align(cnt_nombres_[i], LV_ALIGN_CENTER, 0, -22);
    lv_obj_align(cnt_valores_[i], LV_ALIGN_CENTER, 0, 12);
  }

  cnt_cero_caja_ = crear_caja(panel_contadores_, 84, 34, LV_RADIUS_CIRCLE);
  if (cnt_cero_caja_ == nullptr) return false;
  lv_obj_set_style_border_width(cnt_cero_caja_, 2, 0);
  lv_obj_align(cnt_cero_caja_, LV_ALIGN_CENTER, 0, 0);
  cnt_cero_lbl_ = crear_etiqueta(cnt_cero_caja_, &montserrat_texto_14);
  if (cnt_cero_lbl_ == nullptr) return false;
  lv_label_set_text(cnt_cero_lbl_, "CERO");
  lv_obj_align(cnt_cero_lbl_, LV_ALIGN_CENTER, 0, 0);

  pintado_ = false;
  return true;
}

void VistaYugioh::cargar() {
  if (pantalla_ != nullptr) lv_screen_load(pantalla_);
}

void VistaYugioh::actualizar_j2_girado(const char *texto, bool grande, uint32_t color) {
  if (psram_trabajo_ == nullptr || psram_origen_ == nullptr || psram_destino_ == nullptr ||
      psram_n_trabajo_ == 0 || psram_n_origen_ == 0 || psram_n_destino_ == 0) {
    return;
  }
  const bool recompone = !j2_img_lista_ || j2_img_grande_ != grande ||
                         strcmp(j2_img_texto_, texto) != 0;
  if (recompone) {
    FuenteA8Grande fuente(psram_trabajo_, psram_n_trabajo_, YGO_A8_LADO);
    fuente.usar(grande ? montserrat_mesa_58 : montserrat_mesa_52);
    const CajaTextoA8 caja = texto_a8_caja(fuente, texto);
    if (caja.ancho > 0 && caja.alto > 0) {
      const int32_t w = (caja.ancho + 1) & ~1;
      const int32_t h = (caja.alto + 1) & ~1;
      const size_t bytes_dst = static_cast<size_t>(w) * static_cast<size_t>(h);
      const size_t bytes_src = static_cast<size_t>(caja.ancho) * static_cast<size_t>(caja.alto);
      if (bytes_src <= psram_n_origen_ && bytes_dst <= psram_n_destino_ &&
          texto_a8_componer(fuente, texto, caja, psram_origen_, psram_n_origen_)) {
        memset(psram_destino_, 0, bytes_dst);
        for (int32_t y = 0; y < caja.alto; y++) {
          for (int32_t x = 0; x < caja.ancho; x++) {
            const size_t si = static_cast<size_t>(y) * static_cast<size_t>(caja.ancho) +
                              static_cast<size_t>(x);
            const size_t di = static_cast<size_t>(h - 1 - y) * static_cast<size_t>(w) +
                              static_cast<size_t>(w - 1 - x);
            psram_destino_[di] = psram_origen_[si];
          }
        }
        s_j2_img_dsc = lv_image_dsc_t{};
        s_j2_img_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
        s_j2_img_dsc.header.cf = LV_COLOR_FORMAT_A8;
        s_j2_img_dsc.header.w = static_cast<uint32_t>(w);
        s_j2_img_dsc.header.h = static_cast<uint32_t>(h);
        s_j2_img_dsc.header.stride = static_cast<uint32_t>(w);
        s_j2_img_dsc.data_size = static_cast<uint32_t>(bytes_dst);
        s_j2_img_dsc.data = psram_destino_;
        lv_image_set_src(j2_lp_img_, &s_j2_img_dsc);
        lv_obj_align(j2_lp_img_, LV_ALIGN_CENTER, 0, -80);
        snprintf(j2_img_texto_, sizeof j2_img_texto_, "%s", texto);
        j2_img_grande_ = grande;
        j2_img_lista_ = true;
      }
    }
  }
  lv_obj_set_style_image_recolor(j2_lp_img_, vista_color(color), 0);
}

void VistaYugioh::mostrar_lp(const EstadoVistaYgo &e, const Tema &t, bool todo) {
  const ColoresJugador c1 = tema_color(t, 0);
  const ColoresJugador c2 = tema_color(t, 1);

  if (todo || e.activo != mostrado_.activo) {
    lv_obj_set_style_bg_color(
        j2_fondo_, vista_color(e.activo == 1 ? c2.fondo : t.mesa_apagado_fondo), 0);
    lv_obj_set_style_bg_color(
        j1_fondo_, vista_color(e.activo == 0 ? c1.fondo : t.mesa_apagado_fondo), 0);
    lv_obj_set_style_arc_opa(arco_j2_, e.activo == 1 ? LV_OPA_COVER : t.opa_atenuado,
                             LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(arco_j1_, e.activo == 0 ? LV_OPA_COVER : t.opa_atenuado,
                             LV_PART_INDICATOR);
  }
  if (todo) {
    lv_obj_set_style_bg_color(separador_, vista_color(t.mesa_separador), 0);
    lv_obj_set_style_arc_color(arco_j2_, vista_color(c2.acento), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arco_j2_, t.opa_punto_inactivo, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arco_j1_, vista_color(c1.acento), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arco_j1_, t.opa_punto_inactivo, LV_PART_MAIN);

    lv_obj_set_style_bg_color(escala_caja_, vista_color(tema_seccion(t, SeccionMenu::Formato).fondo), 0);
    lv_obj_set_style_border_color(escala_caja_, vista_color(tema_seccion(t, SeccionMenu::Formato).acento), 0);
    lv_obj_set_style_text_color(escala_lbl_, vista_color(t.texto), 0);

    lv_obj_set_style_bg_color(mitad_caja_, vista_color(tema_seccion(t, SeccionMenu::Herramientas).fondo), 0);
    lv_obj_set_style_border_color(mitad_caja_, vista_color(tema_seccion(t, SeccionMenu::Herramientas).acento), 0);
    lv_obj_set_style_text_color(mitad_lbl_, vista_color(t.texto), 0);
  }

  // Arcos de vida y colores de rótulo/números
  const uint32_t col_j2 = (e.lp[1] == 0) ? t.letal : (e.activo == 1 ? t.texto : c2.acento);
  const uint32_t col_j1 = (e.lp[0] == 0) ? t.letal : (e.activo == 0 ? t.texto : c1.acento);
  const uint32_t arc_j2 = (e.lp[1] == 0) ? t.letal : c2.acento;
  const uint32_t arc_j1 = (e.lp[0] == 0) ? t.letal : c1.acento;

  lv_obj_set_style_arc_color(arco_j2_, vista_color(arc_j2), LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arco_j1_, vista_color(arc_j1), LV_PART_INDICATOR);
  lv_arc_set_angles(arco_j2_, 200, arco_lp_fin(200, 140, e.lp[1]));
  lv_arc_set_angles(arco_j1_, 20, arco_lp_fin(20, 140, e.lp[0]));

  lv_obj_set_style_text_color(j2_rotulo_, vista_color(e.activo == 1 ? c2.acento : t.mesa_apagado_texto), 0);
  lv_obj_set_style_text_color(j1_rotulo_, vista_color(e.activo == 0 ? c1.acento : t.mesa_apagado_texto), 0);

  for (int i = 0; i < 2; i++) {
    const bool w2 = e.victorias[1] > i;
    const bool w1 = e.victorias[0] > i;
    lv_obj_set_style_bg_color(pip_j2_[i], vista_color(w2 ? t.meta : t.mesa_centro_borde), 0);
    lv_obj_set_style_bg_opa(pip_j2_[i], w2 ? LV_OPA_COVER : t.opa_punto_inactivo, 0);
    lv_obj_set_style_bg_color(pip_j1_[i], vista_color(w1 ? t.meta : t.mesa_centro_borde), 0);
    lv_obj_set_style_bg_opa(pip_j1_[i], w1 ? LV_OPA_COVER : t.opa_punto_inactivo, 0);
  }

  // J1 LP
  char buf1[12];
  snprintf(buf1, sizeof buf1, "%ld", static_cast<long>(e.lp[0]));
  const bool grande1 = (e.lp[0] < 10000);
  if (todo || (mostrado_.lp[0] < 10000) != grande1) {
    lv_obj_set_style_text_font(j1_lp_lbl_, grande1 ? &montserrat_mesa_58 : &montserrat_mesa_52, 0);
  }
  mostrar_texto_if(j1_lp_lbl_, buf1);
  lv_obj_set_style_text_color(j1_lp_lbl_, vista_color(col_j1), 0);

  // J2 LP (normal o girado 180° en A8)
  char buf2[12];
  snprintf(buf2, sizeof buf2, "%ld", static_cast<long>(e.lp[1]));
  const bool grande2 = (e.lp[1] < 10000);
  const bool usar_img2 = e.j2_girado && psram_destino_ != nullptr && psram_trabajo_ != nullptr;
  lv_obj_set_hidden(j2_lp_lbl_, usar_img2);
  lv_obj_set_hidden(j2_lp_img_, !usar_img2);
  if (usar_img2) {
    actualizar_j2_girado(buf2, grande2, col_j2);
  } else {
    if (todo || (mostrado_.lp[1] < 10000) != grande2) {
      lv_obj_set_style_text_font(j2_lp_lbl_, grande2 ? &montserrat_mesa_58 : &montserrat_mesa_52, 0);
    }
    mostrar_texto_if(j2_lp_lbl_, buf2);
    lv_obj_set_style_text_color(j2_lp_lbl_, vista_color(col_j2), 0);
  }

  // Escala
  char esc[16];
  snprintf(esc, sizeof esc, "+-%d", e.escala);
  mostrar_texto_if(escala_lbl_, esc);

  // Píldora central (aviso / siguiente duelo / bloqueado / reloj)
  const bool alguien_cero = (e.lp[0] == 0 || e.lp[1] == 0);
  char centro_txt[16];
  uint32_t centro_bg = t.mesa_separador;
  uint32_t centro_bd = t.mesa_centro_borde;
  uint32_t centro_fg = t.texto;
  if (e.mostrar_aviso) {
    snprintf(centro_txt, sizeof centro_txt, "%s", e.aviso_texto);
    centro_bd = e.bloqueado ? t.letal : t.meta;
    centro_fg = centro_bd;
  } else if (alguien_cero) {
    snprintf(centro_txt, sizeof centro_txt, "NUEVO");
    centro_bg = tema_seccion(t, SeccionMenu::NuevaPartida).fondo;
    centro_bd = t.meta;
    centro_fg = t.meta;
  } else if (e.bloqueado) {
    snprintf(centro_txt, sizeof centro_txt, "BLOQ.");
    centro_bd = t.letal;
    centro_fg = t.letal;
  } else {
    formatear_mm_ss(e.reloj_segundos, centro_txt, sizeof centro_txt);
    if (e.reloj_segundos == 0) {
      centro_bd = t.letal;
      centro_fg = t.letal;
    } else if (e.reloj_corriendo) {
      centro_bd = tema_seccion(t, SeccionMenu::Continuar).acento;
      centro_fg = t.texto;
    }
  }
  mostrar_texto_if(centro_lbl_, centro_txt);
  lv_obj_set_style_bg_color(centro_caja_, vista_color(centro_bg), 0);
  lv_obj_set_style_border_color(centro_caja_, vista_color(centro_bd), 0);
  lv_obj_set_style_text_color(centro_lbl_, vista_color(centro_fg), 0);

  // Cápsula de cambio acumulado
  if (e.hay_cambio && e.cambio_delta != 0) {
    char dtxt[16];
    snprintf(dtxt, sizeof dtxt, "%+ld", static_cast<long>(e.cambio_delta));
    mostrar_texto_if(delta_lbl_, dtxt);
    lv_obj_set_style_bg_color(delta_lbl_,
                              vista_color(e.cambio_delta < 0 ? t.cambio_malo : t.cambio_bueno), 0);
    lv_obj_set_style_text_color(delta_lbl_, vista_color(t.texto), 0);
    lv_obj_align(delta_lbl_, LV_ALIGN_CENTER, 0, e.cambio_jugador == 1 ? -34 : 34);
    lv_obj_set_hidden(delta_lbl_, false);
  } else {
    lv_obj_set_hidden(delta_lbl_, true);
  }
}

void VistaYugioh::mostrar_reloj(const EstadoVistaYgo &e, const Tema &t, bool todo) {
  const ColoresSeccion sec = tema_seccion(t, SeccionMenu::Herramientas);
  if (todo) {
    lv_obj_set_style_bg_color(panel_reloj_, vista_color(sec.fondo), 0);
    lv_obj_set_style_text_color(reloj_titulo_, vista_color(t.texto), 0);
    lv_obj_set_style_text_color(reloj_pista_1_, vista_color(t.texto), 0);
    lv_obj_set_style_text_opa(reloj_pista_1_, t.opa_secundario, 0);
    lv_obj_set_style_text_color(reloj_pista_2_, vista_color(t.meta), 0);
    lv_obj_set_style_arc_color(reloj_anillo_, vista_color(sec.acento), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(reloj_anillo_, t.opa_punto_inactivo, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(reloj_anillo_, LV_OPA_COVER, LV_PART_INDICATOR);
  }
  char tbuf[12];
  formatear_mm_ss(e.reloj_segundos, tbuf, sizeof tbuf);
  mostrar_texto_if(reloj_tiempo_, tbuf);

  const uint32_t col = (e.reloj_segundos == 0)
                           ? t.letal
                           : (e.reloj_corriendo ? tema_seccion(t, SeccionMenu::Continuar).acento
                                                : sec.acento);
  lv_obj_set_style_text_color(reloj_tiempo_, vista_color(e.reloj_segundos == 0 ? t.letal : t.texto),
                              0);
  lv_obj_set_style_arc_color(reloj_anillo_, vista_color(col), LV_PART_INDICATOR);
  lv_obj_set_style_text_color(reloj_estado_, vista_color(col), 0);

  if (e.reloj_segundos == 0) {
    mostrar_texto_if(reloj_estado_, "TIEMPO AGOTADO");
  } else if (e.reloj_corriendo) {
    mostrar_texto_if(reloj_estado_, "EN MARCHA");
  } else {
    char cfg_buf[24];
    snprintf(cfg_buf, sizeof cfg_buf, "PAUSA · %d MIN", e.reloj_min_cfg);
    mostrar_texto_if(reloj_estado_, cfg_buf);
  }

  const uint32_t total_s = static_cast<uint32_t>(e.reloj_min_cfg) * 60u;
  int32_t fin_ang = 120;
  if (total_s > 0 && e.reloj_segundos > 0) {
    const uint32_t frac = (e.reloj_segundos >= total_s)
                              ? 300u
                              : ((e.reloj_segundos * 300u + total_s / 2u) / total_s);
    fin_ang = (120 + static_cast<int32_t>(frac)) % 360;
    if (fin_ang == 120) fin_ang = 121;
  }
  lv_arc_set_angles(reloj_anillo_, 120, fin_ang);
}

void VistaYugioh::mostrar_historial(const EstadoVistaYgo &e, const Tema &t, bool todo) {
  const ColoresSeccion sec = tema_seccion(t, SeccionMenu::Continuar);
  if (todo) {
    lv_obj_set_style_bg_color(panel_historial_, vista_color(sec.fondo), 0);
    lv_obj_set_style_text_color(hist_titulo_, vista_color(sec.acento), 0);
  }
  if (e.historial_n == 0) {
    mostrar_texto_if(hist_filas_[0], "SIN CAMBIOS EN ESTE DUELO");
    lv_obj_set_style_text_color(hist_filas_[0], vista_color(t.texto), 0);
    lv_obj_set_style_text_opa(hist_filas_[0], t.opa_secundario, 0);
    for (int i = 1; i < YGO_HISTORIAL_LINEAS_VIS; i++) mostrar_texto_if(hist_filas_[i], "");
    lv_obj_set_style_text_color(hist_pista_, vista_color(t.texto), 0);
    lv_obj_set_style_text_opa(hist_pista_, t.opa_punto_inactivo, 0);
  } else {
    for (int i = 0; i < YGO_HISTORIAL_LINEAS_VIS; i++) {
      mostrar_texto_if(hist_filas_[i], e.historial_lineas[i]);
      const bool reciente = (i == 0 && e.historial_scroll == 0);
      lv_obj_set_style_text_color(hist_filas_[i], vista_color(reciente ? t.meta : t.texto), 0);
      lv_obj_set_style_text_opa(hist_filas_[i], reciente ? LV_OPA_COVER : t.opa_secundario, 0);
    }
    lv_obj_set_style_text_color(hist_pista_, vista_color(sec.acento), 0);
    lv_obj_set_style_text_opa(hist_pista_, LV_OPA_COVER, 0);
  }
}

void VistaYugioh::mostrar_contadores(const EstadoVistaYgo &e, const Tema &t, bool todo) {
  const ColoresSeccion sec = tema_seccion(t, SeccionMenu::Formato);
  if (todo) {
    lv_obj_set_style_bg_color(panel_contadores_, vista_color(sec.fondo), 0);
    lv_obj_set_style_bg_color(cnt_cero_caja_, vista_color(t.mesa_separador), 0);
    lv_obj_set_style_border_color(cnt_cero_caja_, vista_color(t.mesa_centro_borde), 0);
    lv_obj_set_style_text_color(cnt_cero_lbl_, vista_color(t.texto), 0);
  }
  for (int i = 0; i < YGO_CONTADORES_N; i++) {
    const bool sel = (i == e.contador_sel);
    const ColoresJugador cp = tema_color(t, i);
    lv_obj_set_style_bg_color(cnt_cajas_[i], vista_color(sel ? cp.fondo : t.mesa_apagado_fondo), 0);
    lv_obj_set_style_border_width(cnt_cajas_[i], sel ? 3 : 1, 0);
    lv_obj_set_style_border_color(cnt_cajas_[i],
                                  vista_color(sel ? cp.acento : t.mesa_centro_borde), 0);
    lv_obj_set_style_text_color(cnt_nombres_[i],
                                vista_color(sel ? cp.acento : t.mesa_apagado_texto), 0);
    lv_obj_set_style_text_color(cnt_valores_[i], vista_color(sel ? t.texto : t.mesa_apagado_texto),
                                0);
    char nbuf[8];
    snprintf(nbuf, sizeof nbuf, "%d", e.contadores[i]);
    mostrar_texto_if(cnt_valores_[i], nbuf);
  }
}

void VistaYugioh::mostrar(const EstadoVistaYgo &e, const Tema &t) {
  if (pantalla_ == nullptr || panel_lp_ == nullptr) return;
  const bool todo = !pintado_ || tema_ != &t || e.pantalla != mostrado_.pantalla;

  if (todo) {
    lv_obj_set_hidden(panel_lp_, e.pantalla != PantallaYgo::LpDual);
    lv_obj_set_hidden(panel_reloj_, e.pantalla != PantallaYgo::Reloj);
    lv_obj_set_hidden(panel_historial_, e.pantalla != PantallaYgo::Historial);
    lv_obj_set_hidden(panel_contadores_, e.pantalla != PantallaYgo::Contadores);
  }

  switch (e.pantalla) {
    case PantallaYgo::LpDual: mostrar_lp(e, t, todo); break;
    case PantallaYgo::Reloj: mostrar_reloj(e, t, todo); break;
    case PantallaYgo::Historial: mostrar_historial(e, t, todo); break;
    case PantallaYgo::Contadores: mostrar_contadores(e, t, todo); break;
    default: break;
  }

  mostrado_ = e;
  tema_ = &t;
  pintado_ = true;
}
