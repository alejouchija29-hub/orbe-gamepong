// vista_arrastre.cpp — La línea de apuntar arrastrando (paso 58), sobre la pantalla de la mesa.
// Cada lv_line va en el rectángulo justo de sus puntos (como la cápsula y la muesca de
// vista_mesa): así, al moverla, solo se repinta esa caja (la vieja y la nueva), no la pantalla
// entera. Cada una tiene sus propios puntos estáticos: lv_line guarda el puntero. Las opacidades,
// con line_opa y border_opa, nunca con lv_obj_set_style_opa() (pintaría en una capa aparte).

#include "vista_arrastre.h"

#include <lvgl.h>

#include "mesa.h"
#include "vista_color.h"

static lv_point_precise_t s_halo[ARRASTRE_CURVA_PUNTOS];
static lv_point_precise_t s_desde[ARRASTRE_MITAD + 1];
static lv_point_precise_t s_hasta[ARRASTRE_CURVA_PUNTOS - ARRASTRE_MITAD];
static lv_point_precise_t s_punta[ARRASTRE_PUNTA_PUNTOS];

// Una lv_line sin estilos, no clicable, con las puntas redondas, oculta.
static lv_obj_t *s_linea_crear(lv_obj_t *pantalla, int ancho) {
  lv_obj_t *l = lv_line_create(pantalla);
  if (l == nullptr) return nullptr;
  lv_obj_remove_style_all(l);
  lv_obj_set_clickable(l, false);
  lv_obj_set_scrollable(l, false);
  lv_obj_set_style_line_width(l, ancho, 0);
  lv_obj_set_style_line_rounded(l, true, 0);
  lv_obj_set_style_line_opa(l, LV_OPA_COVER, 0);
  lv_obj_set_hidden(l, true);
  return l;
}

bool VistaArrastre::iniciar(lv_obj_t *pantalla) {
  if (pantalla == nullptr) return false;
  // En el orden de dibujo: el halo debajo; encima, las dos mitades, la punta y el aro.
  halo_ = s_linea_crear(pantalla, ARRASTRE_HALO);
  desde_ = s_linea_crear(pantalla, ARRASTRE_TRAZO);
  hasta_ = s_linea_crear(pantalla, ARRASTRE_TRAZO);
  punta_ = s_linea_crear(pantalla, ARRASTRE_PUNTA_TRAZO);
  aro_ = lv_obj_create(pantalla);
  if (halo_ == nullptr || desde_ == nullptr || hasta_ == nullptr || punta_ == nullptr ||
      aro_ == nullptr) {
    return false;
  }
  lv_obj_remove_style_all(aro_);
  lv_obj_set_clickable(aro_, false);
  lv_obj_set_scrollable(aro_, false);
  const int lado = 2 * ARRASTRE_ARO_R + ARRASTRE_ARO_TRAZO;   // por fuera del trazo
  lv_obj_set_size(aro_, lado, lado);
  lv_obj_set_style_radius(aro_, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(aro_, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(aro_, ARRASTRE_ARO_TRAZO, 0);
  lv_obj_set_hidden(aro_, true);
  mostrada_ = PoseArrastre{};
  colores_puestos_ = false;
  return true;
}

// Pone en linea los n puntos p (px respecto al centro) en el rectángulo justo de ellos,
// pasándolos a dst (respecto a la esquina de la caja).
static void s_poner_puntos(lv_obj_t *linea, const PuntoArrastre *p, int n,
                           lv_point_precise_t *dst) {
  int x1 = p[0].x, x2 = p[0].x, y1 = p[0].y, y2 = p[0].y;
  for (int i = 1; i < n; i++) {
    if (p[i].x < x1) x1 = p[i].x;
    if (p[i].x > x2) x2 = p[i].x;
    if (p[i].y < y1) y1 = p[i].y;
    if (p[i].y > y2) y2 = p[i].y;
  }
  for (int i = 0; i < n; i++) {
    dst[i].x = p[i].x - x1;
    dst[i].y = p[i].y - y1;
  }
  lv_obj_set_pos(linea, MESA_MEDIO_LADO + x1, MESA_MEDIO_LADO + y1);
  lv_obj_set_size(linea, x2 > x1 ? x2 - x1 : 1, y2 > y1 ? y2 - y1 : 1);
  lv_line_set_points(linea, dst, n);
}

static bool s_iguales(const PuntoArrastre *a, const PuntoArrastre *b, int n) {
  for (int i = 0; i < n; i++) {
    if (!(a[i] == b[i])) return false;
  }
  return true;
}

void VistaArrastre::mostrar(const PoseArrastre &p, const ColoresArrastre &k) {
  if (aro_ == nullptr) return;
  const PoseArrastre &m = mostrada_;
  if (!p.visible) {
    if (m.visible) {
      lv_obj_set_hidden(halo_, true);
      lv_obj_set_hidden(desde_, true);
      lv_obj_set_hidden(hasta_, true);
      lv_obj_set_hidden(punta_, true);
      lv_obj_set_hidden(aro_, true);
    }
    mostrada_ = p;
    return;
  }
  // Los colores, solo si cambian (cambiar un estilo repinta aunque sea el mismo).
  if (!colores_puestos_ || !(k == colores_)) {
    lv_obj_set_style_line_color(halo_, vista_color(k.halo), 0);
    lv_obj_set_style_line_opa(halo_, k.halo_opa, 0);
    lv_obj_set_style_line_color(desde_, vista_color(k.desde), 0);
    lv_obj_set_style_line_color(hasta_, vista_color(k.hasta), 0);
    lv_obj_set_style_line_color(punta_, vista_color(k.hasta), 0);
    lv_obj_set_style_border_color(aro_, vista_color(k.aro), 0);
    lv_obj_set_style_border_opa(aro_, k.aro_opa, 0);
    colores_ = k;
    colores_puestos_ = true;
  }
  const bool antes = m.visible;
  // La curva: el halo entero, y las dos mitades (comparten el punto del medio).
  if (!antes || !s_iguales(p.curva, m.curva, ARRASTRE_CURVA_PUNTOS)) {
    s_poner_puntos(halo_, p.curva, ARRASTRE_CURVA_PUNTOS, s_halo);
    if (!antes || !s_iguales(p.curva, m.curva, ARRASTRE_MITAD + 1)) {
      s_poner_puntos(desde_, p.curva, ARRASTRE_MITAD + 1, s_desde);
    }
    s_poner_puntos(hasta_, p.curva + ARRASTRE_MITAD, ARRASTRE_CURVA_PUNTOS - ARRASTRE_MITAD,
                   s_hasta);
  }
  if (!antes || !s_iguales(p.punta, m.punta, ARRASTRE_PUNTA_PUNTOS)) {
    s_poner_puntos(punta_, p.punta, ARRASTRE_PUNTA_PUNTOS, s_punta);
  }
  // El aro, centrado en el dedo, solo sin enganchar.
  if (p.aro && (!antes || !m.aro || p.aro_x != m.aro_x || p.aro_y != m.aro_y)) {
    const int lado = 2 * ARRASTRE_ARO_R + ARRASTRE_ARO_TRAZO;
    lv_obj_set_pos(aro_, MESA_MEDIO_LADO + p.aro_x - lado / 2, MESA_MEDIO_LADO + p.aro_y - lado / 2);
  }
  if (!antes) {
    lv_obj_set_hidden(halo_, false);
    lv_obj_set_hidden(desde_, false);
    lv_obj_set_hidden(hasta_, false);
    lv_obj_set_hidden(punta_, false);
  }
  if (!antes || p.aro != m.aro) lv_obj_set_hidden(aro_, !p.aro);
  mostrada_ = p;
}
