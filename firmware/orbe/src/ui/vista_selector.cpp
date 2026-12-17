// vista_selector.cpp — El selector a pantalla completa (paso 69.3), en lv_layer_top(), encima de
// la partida. Orden de dibujo (el de creación), todo hijo del velo:
// - El velo: un lv_obj de 360×360 sin borde ni radio, con el fondo de colores_selector() a su
//   opacidad (bg_opa, nunca style_opa). Ocultarlo oculta el selector entero.
// - El título: una etiqueta en la Montserrat 24.
// - SELECTOR_OPCIONES_MAX círculos (lv_obj redondos de SELECTOR_LADO px con borde) y, dentro de
//   cada uno, su etiqueta (Montserrat 20 o 14). Los que sobran, ocultos.
// - Paso 70.5: por cada uno, el ✓ de un sí/no: un círculo blanco (hijo del velo, para que no lo
//   recorte el suyo) con la marca (lv_line) dentro; oculto salvo en los que lo tienen.
// - Paso 72.4: por cada círculo, una lv_image (hija suya) con el icono de 32 px de un valor
//   (vista_boton_icono, la fuente de vista_aviso), recoloreada con su tono; oculta salvo en los
//   valores de un estado.
// Nada es clicable (lv_obj_create nace clicable: se quita a mano). Son 2 + 5 × 5 objetos.

#include "vista_selector.h"

#include <lvgl.h>
#include <string.h>

#include "mesa.h"
#include "vista_boton.h"
#include "vista_color.h"
#include "vista_fuentes.h"

static lv_obj_t *s_etiqueta(lv_obj_t *padre, const lv_font_t *fuente) {
  lv_obj_t *e = lv_label_create(padre);
  if (e == nullptr) return nullptr;
  lv_obj_set_clickable(e, false);
  lv_obj_set_size(e, LV_SIZE_CONTENT, lv_font_get_line_height(fuente));
  lv_obj_set_style_text_font(e, fuente, 0);
  lv_obj_set_style_text_align(e, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(e, "");
  return e;
}

// Los puntos de la marca del ✓, en el círculo de SELECTOR_MARCA_LADO (lv_line guarda el puntero).
static const lv_point_precise_t s_marca[] = {{7, 13}, {11, 18}, {19, 8}};

static const lv_font_t &s_fuente_titulo(int talla) {
  return talla == 14 ? montserrat_texto_14 : talla == 20 ? montserrat_texto_20 : montserrat_texto_24;
}

static const lv_font_t &s_fuente(int talla) {
  return talla == SELECTOR_TALLA_PEQUENA ? montserrat_texto_14 : montserrat_texto_20;
}

bool VistaSelector::iniciar() {
  lv_obj_t *capa = lv_layer_top();
  if (capa == nullptr) return false;
  velo_ = lv_obj_create(capa);
  if (velo_ == nullptr) return false;
  lv_obj_remove_style_all(velo_);
  lv_obj_set_clickable(velo_, false);
  lv_obj_set_scrollable(velo_, false);
  lv_obj_set_size(velo_, 2 * MESA_MEDIO_LADO, 2 * MESA_MEDIO_LADO);
  lv_obj_align(velo_, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_hidden(velo_, true);
  titulo_ = s_etiqueta(velo_, &montserrat_texto_24);
  if (titulo_ == nullptr) return false;
  for (int k = 0; k < SELECTOR_OPCIONES_MAX; k++) {
    lv_obj_t *c = lv_obj_create(velo_);
    if (c == nullptr) return false;
    lv_obj_remove_style_all(c);
    lv_obj_set_clickable(c, false);
    lv_obj_set_scrollable(c, false);
    lv_obj_set_size(c, SELECTOR_LADO, SELECTOR_LADO);
    lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_border_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(c, SELECTOR_BORDE, 0);
    lv_obj_set_hidden(c, true);
    circulos_[k] = c;
    textos_[k] = s_etiqueta(c, &montserrat_texto_20);
    if (textos_[k] == nullptr) return false;
    lv_obj_t *im = lv_image_create(c);
    if (im == nullptr) return false;
    lv_obj_set_clickable(im, false);
    lv_obj_set_scrollable(im, false);
    lv_obj_set_style_image_recolor_opa(im, LV_OPA_COVER, 0);
    lv_obj_align(im, LV_ALIGN_CENTER, 0, SELECTOR_ESTADO_ICONO_DY);
    lv_obj_set_hidden(im, true);
    iconos_[k] = im;
    lv_obj_t *m = lv_obj_create(velo_);
    if (m == nullptr) return false;
    lv_obj_remove_style_all(m);
    lv_obj_set_clickable(m, false);
    lv_obj_set_scrollable(m, false);
    lv_obj_set_size(m, SELECTOR_MARCA_LADO, SELECTOR_MARCA_LADO);
    lv_obj_set_style_radius(m, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(m, LV_OPA_COVER, 0);
    lv_obj_set_hidden(m, true);
    marcas_[k] = m;
    lv_obj_t *l = lv_line_create(m);
    if (l == nullptr) return false;
    lv_obj_set_clickable(l, false);
    lv_line_set_points(l, s_marca, sizeof s_marca / sizeof s_marca[0]);
    lv_obj_set_style_line_width(l, SELECTOR_MARCA_TRAZO, 0);
    lv_obj_set_style_line_rounded(l, true, 0);
    trazos_[k] = l;
  }
  pintado_ = false;
  visible_ = false;
  return true;
}

void VistaSelector::mostrar(const PaginaSelector &p, const Tema &t) {
  if (trazos_[SELECTOR_OPCIONES_MAX - 1] == nullptr) return;   // el último que crea iniciar()
  const bool todo = !pintado_ || tema_ != &t;
  if (!visible_) {
    lv_obj_set_hidden(velo_, false);
    visible_ = true;
  }
  if (!todo && p == mostrada_) return;
  const ColoresSelector k = colores_selector(p, t);
  const bool otros_colores = todo || !(k == colores_);
  const PaginaSelector &m = mostrada_;
  if (otros_colores) {
    lv_obj_set_style_bg_color(velo_, vista_color(k.velo), 0);
    lv_obj_set_style_bg_opa(velo_, k.velo_opa, 0);
    lv_obj_set_style_text_color(titulo_, vista_color(k.titulo), 0);
    for (int i = 0; i < SELECTOR_OPCIONES_MAX; i++) {
      lv_obj_set_style_bg_color(marcas_[i], vista_color(k.marca_fondo), 0);
      lv_obj_set_style_line_color(trazos_[i], vista_color(k.marca_trazo), 0);
    }
  }
  if (todo || strcmp(p.titulo, m.titulo) != 0 || p.titulo_dy != m.titulo_dy ||
      p.titulo_talla != m.titulo_talla) {
    const lv_font_t &f = s_fuente_titulo(p.titulo_talla);   // paso 70.5: 24, 20 o 14
    lv_obj_set_style_text_font(titulo_, &f, 0);
    lv_obj_set_height(titulo_, lv_font_get_line_height(&f));
    lv_label_set_text(titulo_, p.titulo);
    lv_obj_align(titulo_, LV_ALIGN_CENTER, 0, p.titulo_dy);
  }
  for (int i = 0; i < SELECTOR_OPCIONES_MAX; i++) {
    lv_obj_t *c = circulos_[i];
    lv_obj_t *e = textos_[i];
    if (i >= p.n) {
      if (todo || i < m.n) {
        lv_obj_set_hidden(c, true);
        lv_obj_set_hidden(marcas_[i], true);
      }
      continue;
    }
    const OpcionPaginaSelector &o = p.op[i];
    const bool nueva = todo || i >= m.n;
    // El ✓ (paso 70.5), arriba a la derecha de su círculo.
    if (nueva || o.marcada != m.op[i].marcada || !(o.pos == m.op[i].pos)) {
      lv_obj_align(marcas_[i], LV_ALIGN_CENTER, o.pos.x + SELECTOR_MARCA_DX,
                   o.pos.y + SELECTOR_MARCA_DY);
      lv_obj_set_hidden(marcas_[i], !o.marcada);
    }
    if (nueva || !(o.pos == m.op[i].pos)) {
      lv_obj_align(c, LV_ALIGN_CENTER, o.pos.x, o.pos.y);
    }
    // El icono de un valor (paso 72.4).
    if (nueva || o.icono != m.op[i].icono) {
      const void *src = o.icono >= 0 ? vista_boton_icono(o.icono) : nullptr;
      lv_obj_set_hidden(iconos_[i], src == nullptr);
      if (src != nullptr) lv_image_set_src(iconos_[i], src);
    }
    if (nueva || o.talla != m.op[i].talla || o.texto_dy != m.op[i].texto_dy ||
        strcmp(o.texto, m.op[i].texto) != 0) {
      const lv_font_t &f = s_fuente(o.talla);
      lv_obj_set_style_text_font(e, &f, 0);
      lv_obj_set_height(e, lv_font_get_line_height(&f));
      lv_label_set_text(e, o.texto);
      lv_obj_align(e, LV_ALIGN_CENTER, 0, o.texto_dy);
    }
    if (otros_colores || nueva) {
      const ColoresOpcionSelector &v = k.op[i];
      lv_obj_set_style_bg_color(c, vista_color(v.fondo), 0);
      lv_obj_set_style_border_color(c, vista_color(v.borde), 0);
      lv_obj_set_style_border_width(c, v.borde_ancho, 0);
      lv_obj_set_style_text_color(e, vista_color(v.texto), 0);
      lv_obj_set_style_image_recolor(iconos_[i], vista_color(v.icono), 0);
      lv_obj_set_style_image_opa(iconos_[i], v.icono_opa, 0);
    }
    if (nueva) lv_obj_set_hidden(c, false);
  }
  colores_ = k;
  mostrada_ = p;
  tema_ = &t;
  pintado_ = true;
}

void VistaSelector::ocultar() {
  if (velo_ == nullptr || !visible_) return;
  lv_obj_set_hidden(velo_, true);
  visible_ = false;
}
