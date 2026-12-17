// vista_foco.cpp — FOCO (paso 69.6): la franja del de arriba y las tarjetas de los demás. Las
// medidas, en ui/mesa (MESA_FOCO_*, mesa_tarjeta) y ui/pagina_foco; los colores, colores_foco().
// - La pantalla, en el negro de mesa_separador; encima, la franja (un lv_obj de 360 × 210, de y
//   -180 a +30) en el fondo del de arriba, atenuado con víctima: repintar su fondo es un
//   rectángulo, una sola vez al elegir o soltar la víctima.
// - El aro: vista_anillo_tramo_crear(), de r 168 a 174, de MESA_FOCO_ARO_INICIO a _FIN (todo
//   sobre la franja): lo vacío (MAIN) a aro_vacio_opa y lo lleno (INDICATOR) a aro_opa.
// - El nombre y el pie en la 24 y el número en montserrat_foco_96 (en una etiqueta de 320 de
//   ancho, centrado: no se mueve al cambiar de cifras), con text_opa (nunca
//   lv_obj_set_style_opa(), que pinta en una capa aparte).
// - Las tarjetas: un lv_obj con su radio y su fondo (la elegida, con el borde blanco de
//   MESA_TARJETA_BORDE) y dentro su nombre (la 14) y su número (la 24; la elegida, la 32),
//   centrados en x; se crean las 3 y se ocultan las que sobran.
// - La flecha (una lv_line con su caja justa) y las cápsulas (etiquetas con fondo), encima.
// Nada es clicable: el toque llega a la pantalla, donde escucha receptor_tactil.

#include "vista_foco.h"

#include <lvgl.h>
#include <string.h>
#include "vista_anillo.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuentes.h"

LV_FONT_DECLARE(montserrat_foco_96);

static_assert(PAGINA_FOCO_TALLA_NUMERO == 96 && PAGINA_FOCO_TALLA_TARJETA == 24 &&
                  PAGINA_FOCO_TALLA_ELEGIDA == 32 && PAGINA_FOCO_TALLA_NOMBRE == 24 &&
                  PAGINA_FOCO_TALLA_NOMBRE_TARJETA == 14,
              "las tallas de pagina_foco.h deben ser las de las fuentes enlazadas");
static_assert(JUEGO_VALOR_MIN >= -99 && JUEGO_VALOR_MAX <= 999,
              "los contadores deben caber en 3 caracteres");

static constexpr int32_t VISTA_FOCO_ANCHO_NUMERO = 320;
static constexpr int32_t VISTA_FOCO_FRANJA_ALTO = MESA_MEDIO_LADO + MESA_FRANJA_ABAJO;

// Un lv_obj decorativo: sin estilos del tema, no clicable y sin scroll.
static lv_obj_t *s_caja(lv_obj_t *padre) {
  lv_obj_t *o = lv_obj_create(padre);
  if (o == nullptr) return nullptr;
  lv_obj_remove_style_all(o);
  lv_obj_set_clickable(o, false);
  lv_obj_set_scrollable(o, false);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  return o;
}

bool VistaFoco::iniciar() {
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;
  lv_obj_t *pantalla = pantalla_;

  franja_ = s_caja(pantalla);
  if (franja_ == nullptr) return false;
  lv_obj_set_size(franja_, 2 * MESA_MEDIO_LADO, VISTA_FOCO_FRANJA_ALTO);
  lv_obj_set_pos(franja_, 0, 0);

  aro_ = vista_anillo_tramo_crear(pantalla, VISTA_ANILLO_TRAZO);
  if (aro_ == nullptr) return false;
  lv_arc_set_bg_angles(aro_, MESA_FOCO_ARO_INICIO, MESA_FOCO_ARO_FIN);

  nombre_ = lv_label_create(pantalla);
  numero_ = lv_label_create(pantalla);
  pie_ = lv_label_create(pantalla);
  if (nombre_ == nullptr || numero_ == nullptr || pie_ == nullptr) return false;
  lv_obj_set_style_text_font(nombre_, &montserrat_texto_24, 0);
  lv_obj_set_style_text_font(pie_, &montserrat_texto_24, 0);
  lv_obj_set_style_text_font(numero_, &montserrat_foco_96, 0);
  lv_obj_set_width(numero_, VISTA_FOCO_ANCHO_NUMERO);
  lv_obj_set_style_text_align(numero_, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(nombre_, "");
  lv_label_set_text(numero_, "");
  lv_label_set_text(pie_, "");
  // Centradas: LVGL las vuelve a centrar al cambiar el texto.
  lv_obj_align(nombre_, LV_ALIGN_CENTER, 0, MESA_FOCO_NOMBRE_DY);
  lv_obj_align(numero_, LV_ALIGN_CENTER, 0, MESA_FOCO_NUMERO_DY);
  lv_obj_align(pie_, LV_ALIGN_CENTER, 0, MESA_FOCO_PIE_DY);

  for (Tarjeta &k : tarjetas_) {
    k.caja = s_caja(pantalla);
    if (k.caja == nullptr) return false;
    lv_obj_set_style_border_opa(k.caja, LV_OPA_COVER, 0);
    lv_obj_set_hidden(k.caja, true);
    k.nombre = lv_label_create(k.caja);
    k.numero = lv_label_create(k.caja);
    if (k.nombre == nullptr || k.numero == nullptr) return false;
    lv_obj_set_style_text_font(k.nombre, &montserrat_texto_14, 0);
    lv_obj_set_style_text_font(k.numero, &montserrat_texto_24, 0);
    lv_label_set_text(k.nombre, "");
    lv_label_set_text(k.numero, "");
  }

  flecha_ = lv_line_create(pantalla);
  if (flecha_ == nullptr) return false;
  lv_obj_remove_style_all(flecha_);
  lv_obj_set_clickable(flecha_, false);
  lv_obj_set_scrollable(flecha_, false);
  lv_obj_set_size(flecha_, PAGINA_FOCO_FLECHA_CAJA, MESA_FOCO_FLECHA_ABAJO - MESA_FOCO_FLECHA_ARRIBA);
  lv_obj_set_style_line_width(flecha_, PAGINA_FOCO_FLECHA_TRAZO, 0);
  lv_obj_set_style_line_rounded(flecha_, true, 0);
  lv_obj_set_style_line_opa(flecha_, LV_OPA_COVER, 0);
  // static: lv_line guarda el puntero, no los copia.
  static lv_point_precise_t s_puntos[PAGINA_FOCO_FLECHA_PUNTOS_N];
  for (int i = 0; i < PAGINA_FOCO_FLECHA_PUNTOS_N; i++) {
    s_puntos[i].x = PAGINA_FOCO_FLECHA_PUNTOS[i].x;
    s_puntos[i].y = PAGINA_FOCO_FLECHA_PUNTOS[i].y;
  }
  lv_line_set_points(flecha_, s_puntos, PAGINA_FOCO_FLECHA_PUNTOS_N);
  lv_obj_set_hidden(flecha_, true);

  for (lv_obj_t *&capsula : capsulas_) {
    capsula = vista_etiqueta_oculta(pantalla, &montserrat_texto_24);
    if (capsula == nullptr) return false;
    vista_capsula_estilo(capsula);
  }
  if (!boton_.crear(pantalla)) return false;
  pintado_ = false;
  return true;
}

void VistaFoco::cargar() {
  if (pantalla_ == nullptr) return;
  lv_screen_load(pantalla_);
}

void VistaFoco::mostrar_tarjeta(int k, const PaginaFoco &p, const ColoresFoco &c, bool todo) {
  Tarjeta &o = tarjetas_[k];
  const bool hay = k < p.tarjetas;
  const bool habia = !todo && k < mostrada_.tarjetas;
  if (!hay) {
    if (todo || habia) lv_obj_set_hidden(o.caja, true);
    return;
  }
  const TarjetaFoco &x = p.tarjeta[k];
  const TarjetaFoco &a = mostrada_.tarjeta[k];
  const ColoresTarjeta &y = c.tarjeta[k];
  const ColoresTarjeta &b = colores_.tarjeta[k];
  const bool entera = !habia;   // si no se veía, entera (lo de mostrada_ puede ser viejo)
  if (entera) lv_obj_set_hidden(o.caja, false);
  if (entera || x.elegida != a.elegida || x.caja.cx != a.caja.cx || x.caja.ancho != a.caja.ancho) {
    lv_obj_set_size(o.caja, x.caja.ancho, x.caja.alto);
    lv_obj_align(o.caja, LV_ALIGN_CENTER, x.caja.cx, x.caja.cy);
    lv_obj_set_style_radius(o.caja, x.caja.radio, 0);
    lv_obj_set_style_border_width(o.caja, x.elegida ? MESA_TARJETA_BORDE : 0, 0);
    lv_obj_set_style_text_font(o.numero, x.elegida ? &montserrat_texto_32 : &montserrat_texto_24, 0);
    // Respecto al centro de la caja (con borde, LVGL alinea dentro de él: el centro es el mismo).
    lv_obj_align(o.nombre, LV_ALIGN_CENTER, 0,
                 x.elegida ? PAGINA_FOCO_ELEGIDA_NOMBRE_DY : PAGINA_FOCO_TARJETA_NOMBRE_DY);
    lv_obj_align(o.numero, LV_ALIGN_CENTER, 0,
                 x.elegida ? PAGINA_FOCO_ELEGIDA_NUMERO_DY : PAGINA_FOCO_TARJETA_NUMERO_DY);
  }
  vista_poner_texto(o.nombre, x.nombre, a.nombre, entera);
  vista_poner_texto(o.numero, x.numero, a.numero, entera);
  if (entera || y.fondo != b.fondo) lv_obj_set_style_bg_color(o.caja, vista_color(y.fondo), 0);
  if (entera || y.borde != b.borde) lv_obj_set_style_border_color(o.caja, vista_color(y.borde), 0);
  if (entera || y.nombre != b.nombre) {
    lv_obj_set_style_text_color(o.nombre, vista_color(y.nombre), 0);
  }
  if (entera || y.numero != b.numero) {
    lv_obj_set_style_text_color(o.numero, vista_color(y.numero), 0);
  }
}

void VistaFoco::mostrar_capsulas(const PaginaFoco &p, const Tema &t, bool todo) {
  for (int k = 0; k < CAPSULAS_CAMBIO_MAX; k++) {
    lv_obj_t *e = capsulas_[k];
    const CapsulaPartida &c = p.capsulas[k];
    const CapsulaPartida &a = mostrada_.capsulas[k];
    const bool con = c.texto[0] != '\0';
    const bool con_antes = !todo && a.texto[0] != '\0';
    vista_poner_texto(e, c.texto, a.texto, todo);
    if (todo) lv_obj_set_style_text_color(e, vista_color(t.texto), 0);
    if (todo || con != con_antes) lv_obj_set_hidden(e, !con);
    if (!con) continue;
    if (!con_antes || c.x != a.x || c.y != a.y) lv_obj_align(e, LV_ALIGN_CENTER, c.x, c.y);
    if (!con_antes || c.malo != a.malo) {
      lv_obj_set_style_bg_color(e, vista_color(tema_cambio(t, c.malo)), 0);
    }
  }
}

bool VistaFoco::preparar_marcas(int por_jugador) {
  if (!marcas_.preparar(pantalla_, por_jugador)) return false;
  for (VistaMarcas &m : marcas_tarjeta_) {
    if (!m.preparar(pantalla_, 1)) return false;
  }
  return true;
}

void VistaFoco::mostrar(const PaginaFoco &p, const Tema &t) {
  if (pantalla_ == nullptr || tarjetas_[JUGADORES_MAX - 2].numero == nullptr) return;
  const bool todo = !pintado_ || tema_ != &t;
  const ColoresFoco c = colores_foco(p, t);
  // SOLO (paso 85.5): la franja a pantalla completa y los textos en sus sitios.
  if (todo || p.solo != mostrada_.solo) {
    lv_obj_set_size(franja_, 2 * MESA_MEDIO_LADO, p.solo ? 2 * MESA_MEDIO_LADO : VISTA_FOCO_FRANJA_ALTO);
    lv_obj_align(nombre_, LV_ALIGN_CENTER, 0, p.solo ? MESA_SOLO_NOMBRE_DY : MESA_FOCO_NOMBRE_DY);
    lv_obj_align(numero_, LV_ALIGN_CENTER, 0, p.solo ? MESA_SOLO_NUMERO_DY : MESA_FOCO_NUMERO_DY);
    lv_obj_align(pie_, LV_ALIGN_CENTER, 0, p.solo ? MESA_SOLO_PIE_DY : MESA_FOCO_PIE_DY);
    lv_arc_set_bg_angles(aro_, p.aro.inicio, p.aro.fin);
  }
  const ColoresFoco &a = colores_;
  const PaginaFoco &m = mostrada_;

  if (todo || c.fondo != a.fondo) lv_obj_set_style_bg_color(pantalla_, vista_color(c.fondo), 0);
  if (todo || c.franja != a.franja) lv_obj_set_style_bg_color(franja_, vista_color(c.franja), 0);
  // El aro: su color en las dos partes, sus opacidades y lo lleno.
  if (todo || c.aro != a.aro) {
    lv_obj_set_style_arc_color(aro_, vista_color(c.aro), LV_PART_MAIN);
    lv_obj_set_style_arc_color(aro_, vista_color(c.aro), LV_PART_INDICATOR);
  }
  if (todo || c.aro_vacio_opa != a.aro_vacio_opa) {
    lv_obj_set_style_arc_opa(aro_, c.aro_vacio_opa, LV_PART_MAIN);
  }
  if (todo || c.aro_opa != a.aro_opa) lv_obj_set_style_arc_opa(aro_, c.aro_opa, LV_PART_INDICATOR);
  if (todo || p.llenado != m.llenado || p.solo != m.solo) {
    lv_arc_set_angles(aro_, p.aro.inicio, mesa_tramo_hasta(p.aro, p.llenado));
  }
  // Los textos de la franja.
  vista_poner_texto(nombre_, p.nombre, m.nombre, todo);
  vista_poner_texto(numero_, p.numero, m.numero, todo);
  vista_poner_texto(pie_, p.pie, m.pie, todo);
  if (todo || p.pie_oculto != m.pie_oculto) lv_obj_set_hidden(pie_, p.pie_oculto);
  if (todo || c.nombre != a.nombre) lv_obj_set_style_text_color(nombre_, vista_color(c.nombre), 0);
  if (todo || c.numero != a.numero) lv_obj_set_style_text_color(numero_, vista_color(c.numero), 0);
  if (todo || c.pie != a.pie) lv_obj_set_style_text_color(pie_, vista_color(c.pie), 0);
  if (todo || c.textos_opa != a.textos_opa) {
    lv_obj_set_style_text_opa(nombre_, c.textos_opa, 0);
    lv_obj_set_style_text_opa(numero_, c.textos_opa, 0);
  }
  if (todo || c.pie_opa != a.pie_opa) lv_obj_set_style_text_opa(pie_, c.pie_opa, 0);

  for (int k = 0; k < JUGADORES_MAX - 1; k++) mostrar_tarjeta(k, p, c, todo);

  // La flecha, sobre la elegida.
  if (todo || p.flecha.visible != m.flecha.visible) lv_obj_set_hidden(flecha_, !p.flecha.visible);
  if (p.flecha.visible && (todo || !m.flecha.visible || p.flecha.x != m.flecha.x)) {
    lv_obj_align(flecha_, LV_ALIGN_CENTER, p.flecha.x,
                 (MESA_FOCO_FLECHA_ARRIBA + MESA_FOCO_FLECHA_ABAJO) / 2);
  }
  if (todo || c.flecha != a.flecha) lv_obj_set_style_line_color(flecha_, vista_color(c.flecha), 0);

  mostrar_capsulas(p, t, todo);
  boton_.mostrar(p.boton, t, todo);
  marcas_.mostrar(p.marcas, t);
  for (int k = 0; k < JUGADORES_MAX - 1; k++) {
    marcas_tarjeta_[k].mostrar(k < p.tarjetas ? p.marcas_tarjeta[k] : FilaMarcas{}, t);
  }
  mostrada_ = p;
  colores_ = c;
  tema_ = &t;
  pintado_ = true;
}
