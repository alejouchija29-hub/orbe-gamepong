// vista_historial.cpp — La pantalla HISTORIAL (paso 60). Medidas (desde el centro; las x de
// cada texto las da pagina_historial con lo que mide):
// - Título (Montserrat 14), centrado en y = HISTORIAL_TITULO_Y (-140), a la opacidad de lo
//   secundario; pie (14) en y = HISTORIAL_PIE_Y (+124: la batería va de +142 a +159), en gris.
// - Filas: centros en y = -88, -44, 0, +44, +88. La izquierda (14, gris: el de la batería
//   normal) desde x = -128; el círculo de r 13 en x = -72 (-104 en el resumen), en el acento del
//   jugador, con "Jn" (14) en el negro de la mesa; el cambio (24) desde x = -54, rojo (letal) o
//   verde (el acento de CONTINUAR), o el valor del resumen en blanco; el detalle (14) en hasta
//   tres trozos seguidos, a la opacidad de lo secundario, el del medio en el acento de otro
//   jugador ("CMDR > J1 · 34"), coral (FUERA) u oro (GANA, EMPATE).
// - Marca: una píldora de 280 × 38 (radio 19) en el fondo del jugador de la fila, con un borde de
//   2 en su acento (sin jugador, los de la sección neutra), detrás de los textos.
// - Barrita: un carril de 4 × 180 en x = 156 (de y = -90 a +90) al blanco de un punto inactivo y
//   el tramo marcado, en blanco; solo con más de cinco filas.
// La fila más ancha llega a r 164.8 (prueba_pagina_historial), por dentro del círculo visible.

#include "vista_historial.h"

#include <lvgl.h>
#include <string.h>

#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuentes.h"

static constexpr int32_t S_CENTRO = 180;

static lv_obj_t *s_rect(lv_obj_t *padre) {
  lv_obj_t *o = lv_obj_create(padre);
  if (o == nullptr) return nullptr;
  lv_obj_set_clickable(o, false);
  lv_obj_set_scrollable(o, false);
  lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  return o;
}

bool VistaHistorial::iniciar() {
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;
  // La marca, la primera: detrás de los textos.
  marca_ = s_rect(pantalla_);
  barra_ = s_rect(pantalla_);
  barra_tramo_ = s_rect(pantalla_);
  titulo_ = vista_etiqueta_oculta(pantalla_, &montserrat_texto_14);
  pie_ = vista_etiqueta_oculta(pantalla_, &montserrat_texto_14);
  if (marca_ == nullptr || barra_ == nullptr || barra_tramo_ == nullptr || titulo_ == nullptr ||
      pie_ == nullptr) {
    return false;
  }
  lv_obj_set_size(marca_, HISTORIAL_MARCA_ANCHO, HISTORIAL_MARCA_ALTO);
  lv_obj_set_style_radius(marca_, HISTORIAL_MARCA_ALTO / 2, 0);
  lv_obj_set_style_border_width(marca_, 2, 0);
  lv_obj_set_hidden(marca_, true);
  lv_obj_set_size(barra_, HISTORIAL_BARRA_ANCHO, HISTORIAL_BARRA_ALTO);
  lv_obj_set_style_radius(barra_, LV_RADIUS_CIRCLE, 0);
  lv_obj_align(barra_, LV_ALIGN_TOP_MID, HISTORIAL_BARRA_X, S_CENTRO + HISTORIAL_BARRA_Y0);
  lv_obj_set_hidden(barra_, true);
  lv_obj_set_style_radius(barra_tramo_, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_hidden(barra_tramo_, true);
  lv_obj_set_hidden(titulo_, false);
  lv_obj_set_hidden(pie_, false);
  for (Fila &f : filas_) {
    f.izq = vista_etiqueta_oculta(pantalla_, &montserrat_texto_14);
    f.circulo = s_rect(pantalla_);
    f.numero = vista_etiqueta_oculta(pantalla_, &montserrat_texto_24);
    for (lv_obj_t *&t : f.trozo) t = vista_etiqueta_oculta(pantalla_, &montserrat_texto_14);
    if (f.izq == nullptr || f.circulo == nullptr || f.numero == nullptr) return false;
    for (lv_obj_t *t : f.trozo) {
      if (t == nullptr) return false;
    }
    lv_obj_set_size(f.circulo, 2 * HISTORIAL_CIRCULO_R, 2 * HISTORIAL_CIRCULO_R);
    lv_obj_set_style_radius(f.circulo, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_hidden(f.circulo, true);
    f.circulo_texto = vista_etiqueta_oculta(f.circulo, &montserrat_texto_14);
    if (f.circulo_texto == nullptr) return false;
    lv_obj_center(f.circulo_texto);
    lv_obj_set_hidden(f.circulo_texto, false);
  }
  return true;
}

void VistaHistorial::cargar() {
  if (pantalla_ != nullptr && lv_screen_active() != pantalla_) lv_screen_load(pantalla_);
}

// Pone e (un texto de alto de línea) con su borde izquierdo en x y su centro en y (desde el
// centro), o la oculta si texto es "".
static void s_colocar(lv_obj_t *e, const char *texto, int x, int y) {
  lv_obj_set_hidden(e, texto[0] == '\0');
  if (texto[0] == '\0') return;
  lv_obj_align(e, LV_ALIGN_LEFT_MID, S_CENTRO + x, y);
}

void VistaHistorial::mostrar_fila(int k, const FilaHistorial &f, const Tema &t, bool todo) {
  const FilaHistorial &m = mostrada_.filas[k];
  if (!todo && f == m) return;
  Fila &o = filas_[k];
  const int y = HISTORIAL_FILA_Y0 + k * HISTORIAL_FILA_ALTO;
  // La izquierda, en gris.
  vista_poner_texto(o.izq, f.izq, m.izq, todo);
  lv_obj_set_style_text_color(o.izq, vista_color(t.bateria_normal), 0);
  s_colocar(o.izq, f.hay ? f.izq : "", HISTORIAL_IZQ_X, y);
  // El círculo.
  const bool circulo = f.hay && f.color >= 0;
  lv_obj_set_hidden(o.circulo, !circulo);
  if (circulo) {
    const ColoresJugador c = tema_color(t, f.color);
    lv_obj_set_style_bg_color(o.circulo, vista_color(c.acento), 0);
    lv_obj_align(o.circulo, LV_ALIGN_CENTER, f.circulo_x, y);
    vista_poner_texto(o.circulo_texto, f.circulo, m.circulo, todo);
    lv_obj_set_style_text_color(o.circulo_texto, vista_color(t.mesa_separador), 0);
    lv_obj_center(o.circulo_texto);
  }
  // El número (el cambio o el valor del resumen).
  vista_poner_texto(o.numero, f.numero, m.numero, todo);
  uint32_t color_numero = t.texto;
  if (f.numero_cambio) {
    color_numero = f.numero_malo ? t.letal
                                 : tema_seccion(t, SeccionMenu::Continuar).acento;
  }
  lv_obj_set_style_text_color(o.numero, vista_color(color_numero), 0);
  s_colocar(o.numero, f.hay ? f.numero : "", f.numero_x, y);
  // El detalle o el texto.
  uint32_t color = t.texto;
  lv_opa_t opa = t.opa_secundario;
  if (f.tono == TonoFila::Fuera) {
    color = tema_seccion(t, SeccionMenu::Herramientas).acento;
    opa = LV_OPA_COVER;
  } else if (f.tono == TonoFila::Oro) {
    color = t.meta;
    opa = LV_OPA_COVER;
  }
  for (int i = 0; i < HISTORIAL_TROZOS; i++) {
    lv_obj_t *e = o.trozo[i];
    vista_poner_texto(e, f.trozo[i], m.trozo[i], todo);
    const bool otro = i == 1 && f.trozo_color >= 0;
    lv_obj_set_style_text_color(
        e, vista_color(otro ? tema_color(t, f.trozo_color).acento : color), 0);
    lv_obj_set_style_text_opa(e, otro ? static_cast<lv_opa_t>(LV_OPA_COVER) : opa, 0);
    s_colocar(e, f.hay ? f.trozo[i] : "", f.trozo_x[i], y);
  }
}

void VistaHistorial::mostrar(const PaginaHistorial &p, const Tema &t) {
  if (pantalla_ == nullptr) return;
  const bool todo = !pintado_ || tema_ != &t;
  if (!todo && p == mostrada_) return;
  if (todo) {
    lv_obj_set_style_bg_color(pantalla_, vista_color(t.mesa_separador), 0);
    lv_obj_set_style_text_color(titulo_, vista_color(t.texto), 0);
    lv_obj_set_style_text_opa(titulo_, t.opa_secundario, 0);
    lv_obj_set_style_text_color(pie_, vista_color(t.bateria_normal), 0);
    lv_obj_set_style_bg_color(barra_, vista_color(t.texto), 0);
    lv_obj_set_style_bg_opa(barra_, t.opa_punto_inactivo, 0);
    lv_obj_set_style_bg_color(barra_tramo_, vista_color(t.texto), 0);
  }
  vista_poner_texto(titulo_, p.titulo, mostrada_.titulo, todo);
  lv_obj_align(titulo_, LV_ALIGN_CENTER, 0, HISTORIAL_TITULO_Y);
  vista_poner_texto(pie_, p.pie, mostrada_.pie, todo);
  lv_obj_align(pie_, LV_ALIGN_CENTER, 0, HISTORIAL_PIE_Y);
  // La marca.
  lv_obj_set_hidden(marca_, p.marcada < 0);
  if (p.marcada >= 0) {
    const ColoresSeccion c = p.marca_color >= 0 ? tema_color(t, p.marca_color)
                                                : tema_seccion(t, SeccionMenu::Neutro);
    lv_obj_set_style_bg_color(marca_, vista_color(c.fondo), 0);
    lv_obj_set_style_border_color(marca_, vista_color(c.acento), 0);
    lv_obj_align(marca_, LV_ALIGN_CENTER, 0, HISTORIAL_FILA_Y0 + p.marcada * HISTORIAL_FILA_ALTO);
  }
  // La barrita.
  lv_obj_set_hidden(barra_, !p.barra);
  lv_obj_set_hidden(barra_tramo_, !p.barra);
  if (p.barra) {
    lv_obj_set_size(barra_tramo_, HISTORIAL_BARRA_ANCHO, p.barra_alto);
    lv_obj_align(barra_tramo_, LV_ALIGN_TOP_MID, HISTORIAL_BARRA_X, S_CENTRO + p.barra_y);
  }
  for (int k = 0; k < HISTORIAL_FILAS; k++) mostrar_fila(k, p.filas[k], t, todo);
  mostrada_ = p;
  tema_ = &t;
  pintado_ = true;
}
