// vista_boton.cpp — El botón de abajo de LISTA y FOCO (paso 57; ver vista_boton.h).

#include "vista_boton.h"

#include <lvgl.h>

#include "../recursos/boton/boton_iconos.h"
#include "../recursos/centro/centro_medidas.h"
#include "../recursos/radial/radial_iconos.h"
#include "mesa.h"
#include "vista_color.h"
#include "vista_fuentes.h"

#include <string.h>

// Paso 69: el botón tiene sus iconos a 32 px (recursos/boton), en el orden de los del centro
// (centro_icono_nombre: BotonPartida::icono es ese índice); el aviso del centro de la mesa
// sigue a 26, del lado de los iconos del centro.
static_assert(BOTON_ICONOS_N == CENTRO_ICONOS_N, "los del botón, los mismos que los del centro");
static_assert(BOTON_ICONO_LADO_GEN == 32, "el icono del botón, a 32 px (paso 69)");
static_assert(RADIAL_ALERTA_LADO_GEN == CENTRO_ICONO_LADO_GEN, "el aviso, del lado de los iconos");

// Los descriptores de la flash (lv_image_set_src() guarda el puntero: viven siempre).
static lv_image_dsc_t s_iconos[BOTON_ICONOS_N];
static lv_image_dsc_t s_alerta;          // la del botón, a 32
static lv_image_dsc_t s_alerta_centro;   // la del centro de la mesa, a 26
static bool s_listos = false;

static void s_descriptor(lv_image_dsc_t &d, const uint8_t *pixeles, int lado) {
  d = lv_image_dsc_t{};
  d.header.magic = LV_IMAGE_HEADER_MAGIC;
  d.header.cf = LV_COLOR_FORMAT_A8;
  d.header.w = static_cast<uint32_t>(lado);
  d.header.h = static_cast<uint32_t>(lado);
  d.header.stride = static_cast<uint32_t>(lado);
  d.data_size = static_cast<uint32_t>(lado) * static_cast<uint32_t>(lado);
  d.data = pixeles;
}

static void s_preparar() {
  if (s_listos) return;
  for (int k = 0; k < BOTON_ICONOS_N; k++) {
    s_descriptor(s_iconos[k], boton_iconos_a8[k], BOTON_ICONO_LADO_GEN);
  }
  s_descriptor(s_alerta, boton_alerta_a8, BOTON_ICONO_LADO_GEN);
  s_descriptor(s_alerta_centro, radial_alerta_a8, RADIAL_ALERTA_LADO_GEN);
  s_listos = true;
}

const void *vista_centro_alerta() {
  s_preparar();
  return &s_alerta_centro;
}

// El aviso del botón y el icono k (nullptr fuera de rango), a 32 px.
static const void *s_boton_alerta() {
  s_preparar();
  return &s_alerta;
}

static const void *s_boton_icono(int k) {
  s_preparar();
  return k >= 0 && k < BOTON_ICONOS_N ? &s_iconos[k] : nullptr;
}

const void *vista_boton_icono(int k) { return s_boton_icono(k); }

bool VistaBoton::crear(lv_obj_t *padre) {
  circulo_ = lv_obj_create(padre);
  if (circulo_ == nullptr) return false;
  lv_obj_remove_style_all(circulo_);
  lv_obj_set_clickable(circulo_, false);
  lv_obj_set_scrollable(circulo_, false);
  lv_obj_set_size(circulo_, 2 * PARTIDA_BOTON_RADIO, 2 * PARTIDA_BOTON_RADIO);
  lv_obj_align(circulo_, LV_ALIGN_CENTER, 0, PARTIDA_BOTON_DY);
  lv_obj_set_style_radius(circulo_, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(circulo_, LV_OPA_TRANSP, 0);   // paso 69.9: solo el aro
  lv_obj_set_style_border_width(circulo_, PARTIDA_BOTON_BORDE, 0);
  lv_obj_set_hidden(circulo_, true);
  icono_ = lv_image_create(padre);
  if (icono_ == nullptr) return false;
  lv_obj_set_style_image_recolor_opa(icono_, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(icono_, false);
  lv_obj_align(icono_, LV_ALIGN_CENTER, 0, PARTIDA_BOTON_DY);
  lv_obj_set_hidden(icono_, true);
  rotulo_ = lv_label_create(padre);
  if (rotulo_ == nullptr) return false;
  lv_obj_set_clickable(rotulo_, false);
  lv_obj_set_scrollable(rotulo_, false);
  lv_obj_set_style_text_font(rotulo_, &montserrat_texto_14, 0);
  lv_label_set_text_static(rotulo_, rotulo_texto_);
  lv_obj_set_hidden(rotulo_, true);
  return true;
}

void VistaBoton::mostrar(const BotonPartida &b, const Tema &t, bool todo) {
  if (rotulo_ == nullptr) return;
  const BotonPartida &m = mostrado_;
  if (todo || b.visible != m.visible) lv_obj_set_hidden(circulo_, !b.visible);
  // Con "Tn" (paso 59.7), ni icono ni alerta: el rótulo.
  const void *src = !b.visible || b.rotulo ? nullptr
                                            : (b.alerta ? s_boton_alerta() : s_boton_icono(b.icono));
  const void *src_antes = !m.visible || m.rotulo ? nullptr
                                                  : (m.alerta ? s_boton_alerta() : s_boton_icono(m.icono));
  const bool rot = b.visible && b.rotulo, rot_antes = m.visible && m.rotulo;
  if (todo || rot != rot_antes) lv_obj_set_hidden(rotulo_, !rot);
  if (rot && (todo || !rot_antes || !(b.rotulo_turno == m.rotulo_turno))) {
    strncpy(rotulo_texto_, b.rotulo_turno.texto, sizeof rotulo_texto_ - 1);
    rotulo_texto_[sizeof rotulo_texto_ - 1] = '\0';
    lv_label_set_text_static(rotulo_, rotulo_texto_);
    lv_obj_align(rotulo_, LV_ALIGN_CENTER, 0, PARTIDA_BOTON_DY);
  }
  if (todo || (src != nullptr) != (src_antes != nullptr)) lv_obj_set_hidden(icono_, src == nullptr);
  if (src != nullptr && (todo || src != src_antes)) lv_image_set_src(icono_, src);
  const ColoresCentro k = colores_boton(b, t);
  const ColoresCentro &a = colores_;
  if (todo || k.fondo != a.fondo) lv_obj_set_style_bg_color(circulo_, vista_color(k.fondo), 0);
  if (todo || k.fondo_opa != a.fondo_opa) lv_obj_set_style_bg_opa(circulo_, k.fondo_opa, 0);
  if (todo || k.borde != a.borde) {
    lv_obj_set_style_border_color(circulo_, vista_color(k.borde), 0);
  }
  if (todo || k.borde_opa != a.borde_opa) lv_obj_set_style_border_opa(circulo_, k.borde_opa, 0);
  if (todo || k.borde_ancho != a.borde_ancho) {   // el aro del turno (paso 59)
    lv_obj_set_style_border_width(circulo_, k.borde_ancho, 0);
  }
  if (todo || k.icono != a.icono) lv_obj_set_style_image_recolor(icono_, vista_color(k.icono), 0);
  if (todo || k.icono_opa != a.icono_opa) lv_obj_set_style_image_opa(icono_, k.icono_opa, 0);
  if (todo || k.rotulo != a.rotulo) lv_obj_set_style_text_color(rotulo_, vista_color(k.rotulo), 0);
  colores_ = k;
  mostrado_ = b;
}
