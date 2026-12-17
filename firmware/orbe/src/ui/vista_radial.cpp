// vista_radial.cpp — El menú radial (paso 57), en lv_layer_top(), encima de la partida.
// Orden de dibujo (de abajo arriba), el de creación, todo hijo del velo:
// - El velo: un lv_obj de 360×360 (el padre de todo), sin borde ni radio, con el fondo de
//   colores_radial() a su opacidad (bg_opa, nunca style_opa). Ocultarlo oculta el menú entero.
// - La marca: un lv_obj redondo de 2·RADIAL_MARCA_R px en el centro del icono marcado.
// - Los iconos del anillo (lv_image A8 teñidas): los de la flash (radial_iconos_a8, 40 px).
// - El disco del centro: un lv_obj redondo de 2·RADIAL_CENTRO_R px con su borde.
// - Dentro, el icono de la marcada, el nombre, la batería y la línea del turno: etiquetas
//   (Montserrat 24 o 14, montserrat_bateria_20 y la 14).
// Todo derecho, en todas las vistas (retoque del paso 59: sin imágenes giradas ni PSRAM).
// Nada es clicable (lv_obj_create nace clicable: se quita a mano). Al mover la marca solo cambian
// dos iconos, el disco de la marca y lo del centro: LVGL repinta esas cajas.

#include "vista_radial.h"

#include <lvgl.h>
#include <string.h>

#include "../recursos/radial/radial_iconos.h"
#include "mesa.h"
#include "vista_bateria.h"
#include "vista_color.h"
#include "vista_fuentes.h"

// Descriptores (lv_image_set_src() guarda el puntero: viven siempre; hay una sola VistaRadial).
static lv_image_dsc_t s_flash[RADIAL_ICONOS_N];

static void s_descriptor(lv_image_dsc_t &d, const uint8_t *pixeles, int ancho, int alto) {
  d = lv_image_dsc_t{};
  d.header.magic = LV_IMAGE_HEADER_MAGIC;
  d.header.cf = LV_COLOR_FORMAT_A8;
  d.header.w = static_cast<uint32_t>(ancho);
  d.header.h = static_cast<uint32_t>(alto);
  d.header.stride = static_cast<uint32_t>(ancho);
  d.data_size = static_cast<uint32_t>(ancho) * static_cast<uint32_t>(alto);
  d.data = pixeles;
}

static lv_obj_t *s_disco(lv_obj_t *padre, int radio) {
  lv_obj_t *o = lv_obj_create(padre);
  if (o == nullptr) return nullptr;
  lv_obj_remove_style_all(o);
  lv_obj_set_clickable(o, false);
  lv_obj_set_scrollable(o, false);
  lv_obj_set_size(o, 2 * radio, 2 * radio);
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_align(o, LV_ALIGN_CENTER, 0, 0);
  return o;
}

static lv_obj_t *s_imagen(lv_obj_t *padre) {
  lv_obj_t *img = lv_image_create(padre);
  if (img == nullptr) return nullptr;
  lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(img, false);
  lv_obj_set_hidden(img, true);
  return img;
}

static lv_obj_t *s_etiqueta(lv_obj_t *padre, const lv_font_t *fuente) {
  lv_obj_t *e = lv_label_create(padre);
  if (e == nullptr) return nullptr;
  lv_obj_set_size(e, LV_SIZE_CONTENT, lv_font_get_line_height(fuente));
  lv_obj_set_style_max_width(e, RADIAL_NOMBRE_MAX + 8, 0);
  lv_label_set_long_mode(e, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_text_font(e, fuente, 0);
  lv_obj_set_style_text_align(e, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(e, "");
  lv_obj_set_hidden(e, true);
  return e;
}

bool VistaRadial::iniciar() {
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
  marca_ = s_disco(velo_, RADIAL_MARCA_R);
  if (marca_ == nullptr) return false;
  for (lv_obj_t *&img : iconos_) {
    img = s_imagen(velo_);
    if (img == nullptr) return false;
  }
  centro_ = s_disco(velo_, RADIAL_CENTRO_R);
  if (centro_ == nullptr) return false;
  lv_obj_set_style_border_width(centro_, RADIAL_CENTRO_BORDE, 0);
  lv_obj_set_style_border_opa(centro_, LV_OPA_COVER, 0);
  centro_icono_ = s_imagen(velo_);
  nombre_ = s_etiqueta(velo_, &montserrat_texto_24);
  bateria_ = s_etiqueta(velo_, &montserrat_bateria_20);
  bluetooth_ = s_etiqueta(velo_, &montserrat_bluetooth_16);
  // El último que se crea: mostrar() lo mira para saber si iniciar() acabó.
  turno_ = s_etiqueta(velo_, &montserrat_texto_14);
  if (centro_icono_ == nullptr || nombre_ == nullptr || bateria_ == nullptr ||
      bluetooth_ == nullptr || turno_ == nullptr) {
    return false;
  }
  for (int k = 0; k < RADIAL_ICONOS_N; k++) {
    s_descriptor(s_flash[k], radial_iconos_a8[k], RADIAL_ICONO_LADO_GEN, RADIAL_ICONO_LADO_GEN);
  }
  pintado_ = false;
  visible_ = false;
  return true;
}

// La imagen del icono icono (la de la flash); nullptr fuera de rango.
static const lv_image_dsc_t *s_icono(int icono) {
  if (icono < 0 || icono >= RADIAL_ICONOS_N) return nullptr;
  return &s_flash[icono];
}

void VistaRadial::mostrar_nombre(const PaginaRadial &p, bool todo) {
  const PaginaRadial &m = mostrada_;
  if (!todo && strcmp(p.nombre, m.nombre) == 0 && p.nombre_talla == m.nombre_talla &&
      p.nombre_pos.x == m.nombre_pos.x && p.nombre_pos.y == m.nombre_pos.y) {
    return;
  }
  const lv_font_t &f = p.nombre_talla == 14 ? montserrat_texto_14 : montserrat_texto_24;
  lv_obj_set_hidden(nombre_, p.nombre[0] == '\0');
  lv_obj_set_style_text_font(nombre_, &f, 0);
  lv_obj_set_height(nombre_, lv_font_get_line_height(&f));
  lv_label_set_text(nombre_, p.nombre);
  lv_obj_align(nombre_, LV_ALIGN_CENTER, p.nombre_pos.x, p.nombre_pos.y);
}

void VistaRadial::mostrar_bateria(const PaginaRadial &p, bool todo) {
  const PaginaRadial &m = mostrada_;
  if (!todo && p.bateria == m.bateria && p.bluetooth == m.bluetooth) return;
  char texto[16];
  vista_bateria_texto(p.bateria, texto, sizeof texto);
  lv_obj_set_hidden(bateria_, texto[0] == '\0');
  lv_label_set_text(bateria_, texto);
  // Con Bluetooth (paso 77): el símbolo y la batería, centrados juntos en la fila (el ancho del %
  // cambia, así que se miden: lv_text_get_size(), sin layout).
  lv_obj_set_hidden(bluetooth_, !p.bluetooth);
  int32_t x_bateria = p.bateria_pos.x;
  if (p.bluetooth) {
    lv_label_set_text(bluetooth_, LV_SYMBOL_BLUETOOTH);
    lv_point_t bt = {0, 0};
    lv_point_t bat = {0, 0};
    lv_text_get_size(&bt, LV_SYMBOL_BLUETOOTH, &montserrat_bluetooth_16, 0, 0, LV_COORD_MAX,
                     LV_TEXT_FLAG_NONE);
    if (texto[0] != '\0') {
      lv_text_get_size(&bat, texto, &montserrat_bateria_20, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    }
    const int32_t hueco = bat.x > 0 ? PAGINA_RADIAL_BT_HUECO : 0;
    const int32_t total = bt.x + hueco + bat.x;
    const int32_t izquierda = p.bateria_pos.x - total / 2;
    lv_obj_align(bluetooth_, LV_ALIGN_CENTER, izquierda + bt.x / 2, p.bateria_pos.y);
    x_bateria = izquierda + bt.x + hueco + bat.x / 2;
  }
  lv_obj_align(bateria_, LV_ALIGN_CENTER, x_bateria, p.bateria_pos.y);
}

void VistaRadial::mostrar_turno(const PaginaRadial &p, bool todo) {
  const PaginaRadial &m = mostrada_;
  if (!todo && strcmp(p.turno, m.turno) == 0 && p.turno_pos.x == m.turno_pos.x &&
      p.turno_pos.y == m.turno_pos.y) {
    return;
  }
  lv_obj_set_hidden(turno_, p.turno[0] == '\0');
  if (p.turno[0] != '\0') {
    lv_label_set_text(turno_, p.turno);
    lv_obj_align(turno_, LV_ALIGN_CENTER, p.turno_pos.x, p.turno_pos.y);
  }
}

void VistaRadial::mostrar(const PaginaRadial &p, const Tema &t) {
  if (turno_ == nullptr) return;   // el último que crea iniciar()
  const bool todo = !pintado_ || tema_ != &t;
  if (!visible_) {
    lv_obj_set_hidden(velo_, false);
    visible_ = true;
  }
  if (!todo && p == mostrada_) return;
  const ColoresRadial k = colores_radial(p, t);
  const ColoresRadial &a = colores_;
  const bool otros_colores = todo || !(k == a);
  if (otros_colores) {
    lv_obj_set_style_bg_color(velo_, vista_color(k.velo), 0);
    lv_obj_set_style_bg_opa(velo_, k.velo_opa, 0);
    lv_obj_set_style_bg_color(marca_, vista_color(k.marca), 0);
    lv_obj_set_style_bg_color(centro_, vista_color(k.centro_fondo), 0);
    lv_obj_set_style_border_color(centro_, vista_color(k.centro_borde), 0);
    lv_obj_set_style_image_recolor(centro_icono_, vista_color(k.centro_icono), 0);
    lv_obj_set_style_text_color(nombre_, vista_color(k.nombre), 0);
    lv_obj_set_style_text_color(bateria_, vista_color(k.bateria), 0);
    lv_obj_set_style_text_color(bluetooth_, vista_color(k.bluetooth), 0);
    lv_obj_set_style_text_color(turno_, vista_color(k.turno), 0);
  }
  const PaginaRadial &m = mostrada_;
  const bool otra_forma = todo || p.n != m.n;
  for (int i = 0; i < RADIAL_OPCIONES_MAX; i++) {
    lv_obj_t *img = iconos_[i];
    const bool hay = i < p.n && p.op[i].icono >= 0;
    if (!hay) {
      if (otra_forma) lv_obj_set_hidden(img, true);
      continue;
    }
    const bool marcada = i == p.marca;
    const bool era_marcada = i == m.marca && !otra_forma;
    if (otra_forma || !(p.op[i] == m.op[i])) {
      lv_image_set_src(img, s_icono(p.op[i].icono));
      lv_obj_align(img, LV_ALIGN_CENTER, p.op[i].pos.x, p.op[i].pos.y);
      lv_obj_set_hidden(img, false);
    }
    if (otros_colores || marcada != era_marcada) {
      lv_obj_set_style_image_recolor(img, vista_color(marcada ? k.icono_marcado : k.icono), 0);
      const lv_opa_t opa = marcada ? static_cast<lv_opa_t>(LV_OPA_COVER) : k.icono_opa;
      lv_obj_set_style_image_opa(img, opa, 0);
    }
  }
  if (p.n > 0 && (otra_forma || p.marca != m.marca)) {
    lv_obj_align(marca_, LV_ALIGN_CENTER, p.op[p.marca].pos.x, p.op[p.marca].pos.y);
  }
  // El icono del centro: el de la marcada.
  if (otra_forma || p.centro_icono != m.centro_icono || p.icono_pos.x != m.icono_pos.x ||
      p.icono_pos.y != m.icono_pos.y) {
    const lv_image_dsc_t *d = s_icono(p.centro_icono);
    lv_obj_set_hidden(centro_icono_, d == nullptr);
    if (d != nullptr) {
      lv_image_set_src(centro_icono_, d);
      lv_obj_align(centro_icono_, LV_ALIGN_CENTER, p.icono_pos.x, p.icono_pos.y);
    }
  }
  mostrar_nombre(p, todo);
  mostrar_bateria(p, todo);
  mostrar_turno(p, todo);
  colores_ = k;
  mostrada_ = p;
  tema_ = &t;
  pintado_ = true;
}

void VistaRadial::ocultar() {
  if (velo_ == nullptr || !visible_) return;
  lv_obj_set_hidden(velo_, true);
  visible_ = false;
}
