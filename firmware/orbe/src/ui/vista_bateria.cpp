// vista_bateria.cpp — Una etiqueta abajo del círculo, en la capa superior: el símbolo de
// la batería (LV_SYMBOL_BATTERY_EMPTY/1/2/3/FULL) con el % detrás ("<icono> 93%"), o
// LV_SYMBOL_USB con USB; en la partida, nada (paso 55). Con BATERÍA: NO, nada (salvo la
// batería crítica: formato_bateria da Ninguno y sin texto, y la etiqueta se oculta). En el color
// normal del tema (gris); en ámbar con batería baja y en rojo con batería crítica.
// Los símbolos van en la propia fuente del texto, montserrat_bateria_20 (vista_fuentes.h:
// la Montserrat con las cifras y el %, y los símbolos de FontAwesome que pinta aquí), así
// que basta una etiqueta: el símbolo y el % comparten texto.
// Sin fondo: solo el texto, directamente sobre lo que haya debajo (el color de la sección
// en las páginas de menú, el coral oscuro de la tirada; hasta el paso 55, también el del
// jugador en la partida).
// Por eso sus tres colores se eligen en el tema para leerse sobre todos esos fondos con
// un contraste de al menos 4,5:1 (prueba_tema.cpp lo comprueba en cada uno).
// Medidas (círculo visible de radio 180), sumando los adv_w de montserrat_bateria_20
// (prueba_fuentes):
// - Cada símbolo avanza 25 px (la tinta del USB, 26). Lo más ancho que puede salir, el
//   símbolo, un espacio y "100%", 80 px.
// - La etiqueta se ajusta al texto (ancho LV_SIZE_CONTENT), de 25 px (solo el símbolo) a
//   80 (con "100%"). Tope de 100 (max_width): lo que no cupiera saldría con "...", pero
//   lo más ancho cabe con 20 px de sobra. Una línea de 17 px de alto, tan alta como su
//   tinta: la fuente solo lleva lo que pinta aquí. Centrada VISTA_BATERIA_DY px por debajo
//   del centro, de +142 a +159. El "100%" llega a r = 163 y el USB, a ~159: dentro de
//   r ≤ 164, el mismo límite de la tinta de MESA (lo mide prueba_fuentes). Cae en el hueco
//   de abajo del anillo (ver vista_pagina.cpp). Desde el paso 55 no se ve en la partida,
//   y en UNO, LISTA y FOCO su hueco es del botón del menú radial (paso 57, vista_boton).
// - Al estar centrada (lv_obj_align guarda la alineación como un estilo), LVGL la vuelve
//   a centrar sola cuando cambia de ancho.
// - Sin nada que mostrar (aún sin lecturas, en la partida, o BATERÍA: NO sin batería
//   crítica) se oculta.
// No roba toques: lv_label_create crea la etiqueta no clicable y la capa superior
// tampoco lo es (lv_display.c la crea con lv_obj_set_clickable(top_layer, false)). Al
// tocar, lv_indev_search_obj() mira primero la capa superior, pero nada en ella pasa
// lv_obj_hit_test() (ver vista_tirada.cpp), así que el toque llega a la pantalla que se
// vea, donde escucha receptor_tactil. Cualquier lv_obj_create() que se añada aquí en el
// futuro (un icono, una barra) hay que hacerlo no clicable a mano: si no, se quedaría
// los toques que empezasen encima en todas las pantallas.

#include "vista_bateria.h"

#include <lvgl.h>
#include <stdio.h>
#include "mesa.h"
#include "vista_color.h"
#include "vista_fuentes.h"

static constexpr int32_t VISTA_BATERIA_ANCHO_MAX = 2 * MESA_BATERIA_MEDIO_ANCHO;
static constexpr int32_t VISTA_BATERIA_DY = 150;
// El alto de la línea de montserrat_bateria_20 (su line_height, 17): el de la etiqueta.
// Hace falta como número para el static_assert de abajo (la fuente no es constexpr).
static constexpr int32_t VISTA_BATERIA_ALTO = MESA_BATERIA_ALTO;

// La lista (ui/mesa, sin LVGL) deja sus filas por encima de la batería. LVGL centra la
// etiqueta (lv_obj_pos.c, LV_ALIGN_CENTER: la mitad del alto, redondeada hacia abajo), así
// que empieza en DY − ALTO / 2 respecto al centro: la última fila libre por encima es la
// anterior.
static_assert(MESA_BATERIA_ARRIBA == VISTA_BATERIA_DY - VISTA_BATERIA_ALTO / 2 - 1,
              "las filas de la lista deben acabar por encima de la batería");

// Los colores del tema t. Normal: un gris que se lee pero no compite con lo de la
// pantalla. Baja y crítica: el ámbar y el rojo de los avisos.
static lv_color_t s_color(ColorBateria c, const Tema &t) {
  switch (c) {
    case ColorBateria::Normal: return vista_color(t.bateria_normal);
    case ColorBateria::Baja: return vista_color(t.bateria_baja);
    case ColorBateria::Critica: return vista_color(t.bateria_critica);
  }
  return vista_color(t.bateria_normal);
}

// El símbolo de LVGL de cada icono ("" sin icono).
static const char *s_simbolo(IconoBateria i) {
  switch (i) {
    case IconoBateria::Ninguno: return "";
    case IconoBateria::Vacia: return LV_SYMBOL_BATTERY_EMPTY;
    case IconoBateria::Nivel1: return LV_SYMBOL_BATTERY_1;
    case IconoBateria::Nivel2: return LV_SYMBOL_BATTERY_2;
    case IconoBateria::Nivel3: return LV_SYMBOL_BATTERY_3;
    case IconoBateria::Llena: return LV_SYMBOL_BATTERY_FULL;
    case IconoBateria::Usb: return LV_SYMBOL_USB;
  }
  return "";
}

void vista_bateria_texto(const IndicadorBateria &i, char *texto, int tam) {
  const char *simbolo = s_simbolo(i.icono);
  if (i.porcentaje[0] == '\0') {
    snprintf(texto, static_cast<size_t>(tam), "%s", simbolo);
  } else {
    // El símbolo (3 bytes en UTF-8), un espacio y "100%": 9 con el '\0'.
    snprintf(texto, static_cast<size_t>(tam), "%s %s", simbolo, i.porcentaje);
  }
}

// Una etiqueta de una sola línea que se ajusta al texto (hasta ancho_max), sin fondo,
// alineada dy px respecto al centro; el alto de una línea hace que LVGL corte con "..."
// en vez de partir en dos. Los colores los pone mostrar().
static lv_obj_t *s_crear_etiqueta(lv_obj_t *padre, const lv_font_t *fuente,
                                  int32_t ancho_max, int32_t dy) {
  lv_obj_t *etiqueta = lv_label_create(padre);
  if (etiqueta == nullptr) return nullptr;
  lv_obj_set_size(etiqueta, LV_SIZE_CONTENT, lv_font_get_line_height(fuente));
  lv_obj_set_style_max_width(etiqueta, ancho_max, 0);
  lv_label_set_long_mode(etiqueta, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_text_align(etiqueta, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(etiqueta, fuente, 0);
  lv_obj_align(etiqueta, LV_ALIGN_CENTER, 0, dy);
  lv_label_set_text(etiqueta, "");
  lv_obj_set_hidden(etiqueta, true);
  return etiqueta;
}

bool VistaBateria::iniciar() {
  // La capa superior ya existe (la crea LVGL con el display) y es transparente: solo se
  // ve lo que se ponga en ella.
  lv_obj_t *capa = lv_layer_top();
  if (capa == nullptr) return false;
  // Nace vacía y oculta, igual que mostrado_ (Ninguno, sin texto); sus colores llegan
  // con el primer mostrar() (tema_ aún es nullptr).
  etiqueta_ = s_crear_etiqueta(capa, &montserrat_bateria_20, VISTA_BATERIA_ANCHO_MAX,
                               VISTA_BATERIA_DY);
  return etiqueta_ != nullptr;
}

void VistaBateria::mostrar(const EstadoBateria &e, bool en_partida, bool con_porcentaje,
                           const Tema &t) {
  if (etiqueta_ == nullptr) return;
  const IndicadorBateria nuevo = formato_bateria(e, en_partida, con_porcentaje);
  const bool otro_tema = tema_ != &t;
  // lv_label_set_text y el estilo marcan la etiqueta para repintar aunque no cambien:
  // si se ve lo mismo, con el mismo tema, no se toca.
  if (nuevo == mostrado_ && !otro_tema) return;

  char texto[16];
  vista_bateria_texto(nuevo, texto, sizeof texto);
  lv_label_set_text(etiqueta_, texto);
  if (otro_tema || nuevo.color != mostrado_.color) {
    lv_obj_set_style_text_color(etiqueta_, s_color(nuevo.color, t), 0);
  }
  mostrado_ = nuevo;
  // Nada que mostrar (sin lecturas aún, o en la partida): oculta.
  const bool nada = nuevo.icono == IconoBateria::Ninguno && nuevo.porcentaje[0] == '\0';
  lv_obj_set_hidden(etiqueta_, nada);
  tema_ = &t;
}
