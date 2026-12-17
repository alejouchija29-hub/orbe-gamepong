// vista_ruleta.cpp — QUIÉN EMPIEZA (paso 56; fichas en el aro desde el 74.7): la ruleta.
// Orden de dibujo (de abajo arriba), el de creación:
// - La pantalla, en el negro de la mesa.
// - La luz de la que gira (vista_anillo_luz_crear(): una corona de r 72 a 162, opaca y con el
//   color ya mezclado con el negro), con sus ángulos alrededor de la ficha; oculta si no gira.
// - Las fichas: un lv_obj redondo de 2·RULETA_FICHA_RADIO px con su fondo y su borde (grueso la
//   encendida, la mitad la apagada) y encima su etiqueta (la 24 o la 14).
// - El tramo del anillo del indicado (vista_anillo_tramo_crear(), RULETA_TRAMO_ANCHO px): uno
//   solo, que salta de jugador en jugador (lv_arc_set_bg_angles() invalida el viejo y el
//   nuevo) y, con el resultado dado, da la vuelta entera.
// - El disco del centro: un lv_obj redondo que cambia de tamaño (r 40 con el "?", r 92 con el
//   elegido); el "?" (la 40) y, con el elegido, su rótulo (la 14), su nombre (la 40, 32 o 24) y
//   "T1" (la 20, solo con TURNOS).
// - Las rayas del destello (RULETA_RAYAS lv_line de RULETA_RAYA_ANCHO px, puntas redondas), que
//   solo se ven en el remate.
// Nada es clicable: los lv_arc salen de vista_anillo; las líneas y las fichas, a mano; etiquetas
// e imágenes nacen sin serlo. Sin transform_* ni lv_obj_set_style_opa(): todo opaco.

#include "vista_ruleta.h"

#include <lvgl.h>
#include <string.h>
#include "vista_anillo.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuentes.h"

// Los extremos de cada raya (lv_line guarda el puntero: viven siempre; hay una sola vista).
static lv_point_precise_t s_rayas[RULETA_RAYAS][2];

static const lv_font_t *s_fuente(int talla) {
  return talla == 14   ? &montserrat_texto_14
         : talla == 20 ? &montserrat_texto_20
         : talla == 24 ? &montserrat_texto_24
         : talla == 32 ? &montserrat_texto_32
                       : &montserrat_texto_40;
}

// Un lv_obj redondo, sin estilos del tema y no clicable (ficha y disco).
static lv_obj_t *s_circulo_crear(lv_obj_t *pantalla) {
  lv_obj_t *c = lv_obj_create(pantalla);
  if (c == nullptr) return nullptr;
  lv_obj_remove_style_all(c);
  lv_obj_set_clickable(c, false);
  lv_obj_set_scrollable(c, false);
  lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_border_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_hidden(c, true);
  return c;
}

bool VistaRuleta::iniciar() {
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;
  lv_obj_t *pantalla = pantalla_;
  luz_ = vista_anillo_luz_crear(pantalla, RULETA_LUZ_R_INT, RULETA_LUZ_R_EXT);
  if (luz_ == nullptr) return false;
  for (lv_obj_t *&f : fichas_) {
    f = s_circulo_crear(pantalla);
    if (f == nullptr) return false;
    lv_obj_set_size(f, 2 * RULETA_FICHA_RADIO, 2 * RULETA_FICHA_RADIO);
  }
  for (lv_obj_t *&r : rotulos_) {
    r = vista_etiqueta_oculta(pantalla, &montserrat_texto_24);
    if (r == nullptr) return false;
  }
  tramo_ = vista_anillo_tramo_crear(pantalla, RULETA_TRAMO_ANCHO);
  if (tramo_ == nullptr) return false;
  lv_obj_set_hidden(tramo_, true);
  disco_ = s_circulo_crear(pantalla);
  if (disco_ == nullptr) return false;
  pregunta_ = vista_etiqueta_oculta(pantalla, &montserrat_texto_40);
  disco_rotulo_ = vista_etiqueta_oculta(pantalla, &montserrat_texto_14);
  disco_nombre_ = vista_etiqueta_oculta(pantalla, &montserrat_texto_40);
  disco_turno_ = vista_etiqueta_oculta(pantalla, &montserrat_texto_20);
  if (pregunta_ == nullptr || disco_rotulo_ == nullptr || disco_nombre_ == nullptr ||
      disco_turno_ == nullptr) {
    return false;
  }
  for (int k = 0; k < RULETA_RAYAS; k++) {
    lv_obj_t *raya = lv_line_create(pantalla);
    if (raya == nullptr) return false;
    rayas_[k] = raya;
    lv_obj_remove_style_all(raya);
    lv_obj_set_clickable(raya, false);
    lv_obj_set_scrollable(raya, false);
    lv_obj_set_pos(raya, 0, 0);
    lv_obj_set_size(raya, 2 * MESA_MEDIO_LADO, 2 * MESA_MEDIO_LADO);
    lv_obj_set_style_line_width(raya, RULETA_RAYA_ANCHO, 0);
    lv_obj_set_style_line_rounded(raya, true, 0);
    lv_obj_set_style_line_opa(raya, LV_OPA_COVER, 0);
    lv_obj_set_hidden(raya, true);
    const RayaRuleta r = ruleta_raya(k);
    s_rayas[k][0].x = MESA_MEDIO_LADO + r.x0;
    s_rayas[k][0].y = MESA_MEDIO_LADO + r.y0;
    s_rayas[k][1].x = MESA_MEDIO_LADO + r.x1;
    s_rayas[k][1].y = MESA_MEDIO_LADO + r.y1;
    lv_line_set_points(raya, s_rayas[k], 2);
  }
  pintado_ = false;
  return true;
}

void VistaRuleta::cargar() {
  if (pantalla_ == nullptr) return;
  lv_screen_load(pantalla_);
}

void VistaRuleta::colocar(const PaginaRuleta &p) {
  for (int j = 0; j < JUGADORES_MAX; j++) {
    if (j >= p.jugadores) {
      lv_obj_set_hidden(fichas_[j], true);
      lv_obj_set_hidden(rotulos_[j], true);
      continue;
    }
    const PuntoRuleta &c = p.fichas[j].pos;
    lv_obj_align(fichas_[j], LV_ALIGN_CENTER, c.x, c.y);
    lv_obj_align(rotulos_[j], LV_ALIGN_CENTER, c.x, c.y);
  }
}

void VistaRuleta::mostrar(const PaginaRuleta &p, const Tema &t) {
  if (pantalla_ == nullptr) return;
  const bool todo = !pintado_ || tema_ != &t || p.jugadores != mostrada_.jugadores;
  const PaginaRuleta &m = mostrada_;
  const ColoresRuleta k = colores_ruleta(p, t);
  const ColoresRuleta &a = colores_;
  if (todo) colocar(p);
  if (todo || k.pantalla != a.pantalla) {
    lv_obj_set_style_bg_color(pantalla_, vista_color(k.pantalla), 0);
  }

  // La luz y el tramo: uno de cada, que saltan de jugador en jugador.
  if (todo || p.con_luz != m.con_luz) lv_obj_set_hidden(luz_, !p.con_luz);
  if (p.con_luz) {
    if (todo || !m.con_luz || p.luz.inicio != m.luz.inicio || p.luz.fin != m.luz.fin) {
      lv_arc_set_bg_angles(luz_, p.luz.inicio, p.luz.fin);
    }
    if (todo || !m.con_luz || k.luz != a.luz) {
      lv_obj_set_style_arc_color(luz_, vista_color(k.luz), LV_PART_MAIN);
    }
  }
  if (todo || p.con_tramo != m.con_tramo) lv_obj_set_hidden(tramo_, !p.con_tramo);
  if (p.con_tramo) {
    if (todo || !m.con_tramo || p.tramo.inicio != m.tramo.inicio || p.tramo.fin != m.tramo.fin) {
      lv_arc_set_bg_angles(tramo_, p.tramo.inicio, p.tramo.fin);
    }
    if (todo || !m.con_tramo || k.tramo != a.tramo) {
      lv_obj_set_style_arc_color(tramo_, vista_color(k.tramo), LV_PART_MAIN);
    }
  }

  // Las fichas.
  for (int j = 0; j < p.jugadores && j < JUGADORES_MAX; j++) {
    const FichaRuleta &f = p.fichas[j];
    const FichaRuleta &fm = m.fichas[j];
    if (todo || f.visible != fm.visible) {
      lv_obj_set_hidden(fichas_[j], !f.visible);
      lv_obj_set_hidden(rotulos_[j], !f.visible);
    }
    if (todo || f.encendida != fm.encendida) {
      lv_obj_set_style_border_width(
          fichas_[j], f.encendida ? RULETA_FICHA_BORDE : RULETA_FICHA_BORDE / 2, 0);
    }
    if (todo || k.fondo[j] != a.fondo[j]) {
      lv_obj_set_style_bg_color(fichas_[j], vista_color(k.fondo[j]), 0);
    }
    if (todo || k.borde[j] != a.borde[j]) {
      lv_obj_set_style_border_color(fichas_[j], vista_color(k.borde[j]), 0);
    }
    // Paso 62: la talla de los nombres (24 o 14), la misma en todos.
    if (todo || p.talla != m.talla) lv_obj_set_style_text_font(rotulos_[j], s_fuente(p.talla), 0);
    vista_poner_texto(rotulos_[j], f.rotulo, fm.rotulo, todo);
    if (todo || k.rotulo[j] != a.rotulo[j]) {
      lv_obj_set_style_text_color(rotulos_[j], vista_color(k.rotulo[j]), 0);
    }
  }

  // El disco del centro: "?" (r 40) o el elegido (r 92), o nada mientras gira.
  const bool disco = p.disco != DiscoRuleta::Ninguno;
  const bool elegido = p.disco == DiscoRuleta::Elegido;
  const bool elegido_antes = m.disco == DiscoRuleta::Elegido;
  if (todo || p.disco != m.disco) {
    lv_obj_set_hidden(disco_, !disco);
    if (disco) {
      const int r = elegido ? RULETA_DISCO_RADIO : RULETA_PREGUNTA_RADIO;
      lv_obj_set_size(disco_, 2 * r, 2 * r);
      lv_obj_align(disco_, LV_ALIGN_CENTER, 0, 0);
      lv_obj_set_style_border_width(disco_,
                                    elegido ? RULETA_DISCO_BORDE : RULETA_PREGUNTA_BORDE, 0);
    }
    lv_obj_set_hidden(pregunta_, p.disco != DiscoRuleta::Pregunta);
    lv_obj_set_hidden(disco_rotulo_, !elegido);
    lv_obj_set_hidden(disco_nombre_, !elegido);
  }
  if (todo || k.disco_fondo != a.disco_fondo) {
    lv_obj_set_style_bg_color(disco_, vista_color(k.disco_fondo), 0);
  }
  if (todo || k.disco_borde != a.disco_borde) {
    lv_obj_set_style_border_color(disco_, vista_color(k.disco_borde), 0);
  }
  if (p.disco == DiscoRuleta::Pregunta) {
    vista_poner_texto(pregunta_, p.pregunta, m.pregunta, todo);
    if (todo || k.pregunta != a.pregunta) {
      lv_obj_set_style_text_color(pregunta_, vista_color(k.pregunta), 0);
    }
    if (todo || strcmp(p.pregunta, m.pregunta) != 0 || m.disco != DiscoRuleta::Pregunta) {
      lv_obj_align(pregunta_, LV_ALIGN_CENTER, 0, 0);
    }
  }
  if (elegido) {
    const bool con_turno = p.turno[0] != '\0';
    const bool con_turno_antes = elegido_antes && m.turno[0] != '\0';
    const bool recolocar = todo || !elegido_antes || con_turno != con_turno_antes;
    if (todo || !elegido_antes || con_turno != con_turno_antes) {
      lv_obj_set_hidden(disco_turno_, !con_turno);
    }
    if (todo || !elegido_antes || p.talla_disco != m.talla_disco) {
      lv_obj_set_style_text_font(disco_nombre_, s_fuente(p.talla_disco), 0);
    }
    vista_poner_texto(disco_rotulo_, p.rotulo_disco, m.rotulo_disco, todo || !elegido_antes);
    vista_poner_texto(disco_nombre_, p.nombre, m.nombre, todo || !elegido_antes);
    vista_poner_texto(disco_turno_, p.turno, m.turno, todo || !elegido_antes);
    if (todo || !elegido_antes || k.disco_rotulo != a.disco_rotulo) {
      lv_obj_set_style_text_color(disco_rotulo_, vista_color(k.disco_rotulo), 0);
    }
    if (todo || !elegido_antes || k.disco_nombre != a.disco_nombre) {
      lv_obj_set_style_text_color(disco_nombre_, vista_color(k.disco_nombre), 0);
    }
    if (todo || !elegido_antes || k.disco_turno != a.disco_turno) {
      lv_obj_set_style_text_color(disco_turno_, vista_color(k.disco_turno), 0);
    }
    if (recolocar || strcmp(p.nombre, m.nombre) != 0 || strcmp(p.rotulo_disco, m.rotulo_disco) != 0 ||
        p.talla_disco != m.talla_disco) {
      lv_obj_align(disco_rotulo_, LV_ALIGN_CENTER, 0,
                   con_turno ? RULETA_DISCO_ROTULO_DY : RULETA_DISCO_ROTULO_DY_SOLO);
      lv_obj_align(disco_nombre_, LV_ALIGN_CENTER, 0,
                   con_turno ? RULETA_DISCO_NOMBRE_DY : RULETA_DISCO_NOMBRE_DY_SOLO);
      lv_obj_align(disco_turno_, LV_ALIGN_CENTER, 0, RULETA_DISCO_TURNO_DY);
    }
  } else if (todo || elegido_antes) {
    lv_obj_set_hidden(disco_turno_, true);
  }

  // Las rayas del destello: solo en el remate.
  if (todo || p.destello != m.destello) {
    for (lv_obj_t *r : rayas_) lv_obj_set_hidden(r, !p.destello);
  }
  if (p.destello) {
    for (int i = 0; i < RULETA_RAYAS; i++) {
      const uint32_t c = i % 2 == 0 ? k.raya_larga : k.raya_corta;
      const uint32_t antes = i % 2 == 0 ? a.raya_larga : a.raya_corta;
      if (todo || !m.destello || c != antes) {
        lv_obj_set_style_line_color(rayas_[i], vista_color(c), 0);
      }
    }
  }

  mostrada_ = p;
  colores_ = k;
  tema_ = &t;
  pintado_ = true;
}
