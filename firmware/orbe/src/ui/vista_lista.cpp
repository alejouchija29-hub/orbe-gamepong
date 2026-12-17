// vista_lista.cpp — La lista: una fila por jugador, con "Jn" a la izquierda y el contador
// de la fila a la derecha, el elegido dentro de una píldora, el título arriba y el anillo
// partido en un tramo por jugador que lo mide. En un contador por rival (paso 41, PaginaMesa::
// pareja; paso 69.5, al revés), quien ataca en la píldora de arriba y una fila y un tramo por
// cada una de sus víctimas: los objetos no son de un jugador sino de un hueco, y
// PaginaMesa::fila_jugador dice de quién es cada uno.
// Los colores salen del Tema por
// colores_fila() y las medidas, de ui/mesa y ui/pagina_mesa: la vista no tiene ni
// colores ni medidas propias, salvo cómo se dibuja cada cosa con LVGL.
// Orden de dibujo (de abajo arriba), el de creación:
// - La pantalla, en el fondo de la sección Neutro (ColoresFila::pantalla).
// - Las píldoras: un lv_obj por fila, sin estilos del tema, con radio de círculo (LVGL
//   lo acota a la mitad del lado corto: alto / 2, las puntas redondas), su fondo y un
//   borde de MESA_FILA_BORDE px, del tamaño de mesa_fila() y centrado en su cy. Solo se
//   ve la del elegido.
// - Los tramos (vista_anillo_tramo_crear(): el anillo de todas las pantallas, con un
//   trazo de MESA_TRAMO_ANCHO px, de r = 166 a 174), uno por jugador, con los ángulos de
//   mesa_tramo(): el tramo entero (MAIN) en su color a tramo_vacio_opa y lo lleno
//   (INDICATOR, en el mismo radio, encima) de su inicio a mesa_tramo_hasta(llenado), en
//   el mismo color y opaco.
// - El título (mientras se gira la rueda, oculto: en su sitio, la cápsula del cambio
//   acumulado; en la pareja de COMANDANTE, paso 69.5, la de las vidas de la víctima, y la del
//   daño en su fila, encima de su "Jn", que se oculta mientras: lista_capsulas(); en la pareja,
//   el título es el rótulo de encima de la píldora, "COMANDANTE") y, en su sitio con un
//   atacante (paso 69.4), la píldora "ANA ATACA" (PaginaMesa::pildora: un lv_obj de
//   MESA_LISTA_PILDORA_ALTO con las puntas redondas, su borde y su fondo, en
//   MESA_LISTA_PILDORA_CY, con su etiqueta dentro; su ancho lo da el texto, LV_SIZE_CONTENT con
//   MESA_LISTA_PILDORA_PAD hasta el borde de fuera); entonces la cápsula de la víctima va en su
//   fila, sobre su "Jn" (o, si no cabe, encima de la píldora, que se oculta mientras). Y los textos. "Jn" con LV_ALIGN_LEFT_MID y el número con
//   LV_ALIGN_RIGHT_MID respecto a la pantalla: lv_obj_align() guarda la alineación como
//   estilo y la etiqueta es de ancho LV_SIZE_CONTENT, así que al cambiar el texto LVGL
//   la vuelve a alinear sola y el número sigue acabando en numero_x (las cifras de todas
//   las filas, en columna). En y, centradas en su fila: en las dos fuentes la tinta está
//   centrada en su línea (ver vista_mesa.cpp), así que basta con centrar la caja.
// Lo que no se pinta: los puntos de posición (los jugadores ya se ven todos) ni
// "JUGADOR n". Debajo de la última fila (mesa_fila acaba por encima de MESA_BATERIA_ARRIBA)
// y en el hueco del anillo, que los tramos esquivan, iba la batería (vista_bateria); desde el
// paso 55 no se ve en la partida y desde el 57 ese sitio es del botón del menú radial.
// Opacidades con bg_opa, text_opa y arc_opa (nunca lv_obj_set_style_opa(), que pinta en
// una capa aparte).
// Toques: nada es clicable (las píldoras, a mano; los lv_arc, por vista_anillo; las
// etiquetas, de nacimiento), así que todo llega a la pantalla, donde escucha
// receptor_tactil.

#include "vista_lista.h"

#include <lvgl.h>
#include <string.h>
#include "vista_anillo.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuentes.h"

// El tramo, con el borde de fuera del anillo (VISTA_ANILLO_LADO / 2 = 174), deja por
// dentro r = 166: lo de la lista llega como mucho a r = 163 (prueba_pagina_mesa y
// prueba_mesa), con 3 px de aire.
static_assert(VISTA_ANILLO_LADO / 2 - MESA_TRAMO_ANCHO >= 163 + 3,
              "el tramo no puede pisar lo que pinta la lista (r <= 163)");
// Las puntas redondas sobresalen MESA_TRAMO_ANCHO / 2 px por cada extremo. Cada tramo
// deja MESA_TRAMO_SEPARACION / 2 grados hasta el hueco de la batería (60..120) y hasta su
// vecino; en el radio de dentro (166), 1° son 2·π·166 / 360 ≈ 2,9 px (por debajo, 2,8 =
// 28 / 10): la punta tiene que caber en esos grados para no entrar en el hueco.
static_assert(MESA_TRAMO_SEPARACION / 2 * 28 / 10 > MESA_TRAMO_ANCHO / 2,
              "las puntas de los tramos no pueden entrar en el hueco de la batería");

bool VistaLista::iniciar() {
  // Como las demás vistas: su propia pantalla (vista_comun.h). El color del fondo lo
  // pone mostrar().
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;
  lv_obj_t *pantalla = pantalla_;

  // En el orden de dibujo (arriba): píldoras, tramos y textos.
  for (Objetos &o : filas_) {
    lv_obj_t *p = lv_obj_create(pantalla);
    if (p == nullptr) return false;
    lv_obj_remove_style_all(p);
    lv_obj_set_clickable(p, false);   // decorativo: que el toque llegue a la pantalla
    lv_obj_set_scrollable(p, false);
    lv_obj_set_style_radius(p, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(p, MESA_FILA_BORDE, 0);
    lv_obj_set_style_border_opa(p, LV_OPA_COVER, 0);
    lv_obj_set_hidden(p, true);
    o.pildora = p;
  }
  for (Objetos &o : filas_) {
    o.tramo = vista_anillo_tramo_crear(pantalla, MESA_TRAMO_ANCHO);
    if (o.tramo == nullptr) return false;
    lv_obj_set_hidden(o.tramo, true);
  }
  titulo_ = vista_etiqueta_oculta(pantalla, &montserrat_texto_14);
  if (titulo_ == nullptr) return false;
  lv_obj_align(titulo_, LV_ALIGN_CENTER, 0, MESA_LISTA_TITULO_DY);
  lv_obj_set_hidden(titulo_, false);
  titulo_oculto_ = false;
  // La píldora de la cabecera (paso 69.4), no clicable.
  pildora_ = lv_obj_create(pantalla);
  if (pildora_ == nullptr) return false;
  lv_obj_remove_style_all(pildora_);
  lv_obj_set_clickable(pildora_, false);
  lv_obj_set_scrollable(pildora_, false);
  lv_obj_set_size(pildora_, LV_SIZE_CONTENT, MESA_LISTA_PILDORA_ALTO);
  lv_obj_set_style_radius(pildora_, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(pildora_, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(pildora_, MESA_LISTA_PILDORA_BORDE, 0);
  lv_obj_set_style_border_opa(pildora_, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_hor(pildora_, MESA_LISTA_PILDORA_PAD - MESA_LISTA_PILDORA_BORDE, 0);
  lv_obj_align(pildora_, LV_ALIGN_CENTER, 0, MESA_LISTA_PILDORA_CY);
  lv_obj_set_hidden(pildora_, true);
  pildora_oculta_ = true;
  pildora_texto_ = lv_label_create(pildora_);
  if (pildora_texto_ == nullptr) return false;
  lv_obj_set_style_text_font(pildora_texto_, &montserrat_texto_20, 0);
  lv_label_set_text(pildora_texto_, "");
  lv_obj_align(pildora_texto_, LV_ALIGN_CENTER, 0, MESA_LISTA_PILDORA_TEXTO_DY_20);
  for (Objetos &o : filas_) {
    o.rotulo = vista_etiqueta_oculta(pantalla, &montserrat_texto_24);
    o.numero = vista_etiqueta_oculta(pantalla, &montserrat_mesa_52);
    if (o.rotulo == nullptr || o.numero == nullptr) return false;
  }
  // Al final: encima de todo; la de la fila es lo último que se crea (ver mostrar()).
  cambio_ = vista_etiqueta_oculta(pantalla, &montserrat_texto_24);
  if (cambio_ == nullptr) return false;
  vista_capsula_estilo(cambio_);
  cambio_fila_ = vista_etiqueta_oculta(pantalla, &montserrat_texto_24);
  if (cambio_fila_ == nullptr) return false;
  vista_capsula_estilo(cambio_fila_);
  // El botón de abajo (paso 57), en el hueco del anillo.
  if (!boton_.crear(pantalla)) return false;
  pintado_ = false;
  return true;
}

void VistaLista::cargar() {
  if (pantalla_ == nullptr) return;
  lv_screen_load(pantalla_);
}

void VistaLista::colocar(int jugadores, bool pareja) {
  // Con pareja, una fila por rival; sin ella, una por jugador.
  const int filas = pareja ? jugadores - 1 : jugadores;
  const TextosLista tx = pareja ? lista_textos_rivales(filas) : lista_textos(jugadores);
  const lv_font_t *fuente = vista_fuente_mesa(tx.talla);
  lv_obj_align(titulo_, LV_ALIGN_CENTER, 0, tx.titulo_dy);
  lv_obj_align(cambio_, LV_ALIGN_CENTER, 0, tx.capsula_dy);
  for (int k = 0; k < JUGADORES_MAX; k++) {
    Objetos &o = filas_[k];
    const bool usada = k < filas;
    lv_obj_set_hidden(o.rotulo, !usada);
    lv_obj_set_hidden(o.numero, !usada);
    lv_obj_set_hidden(o.tramo, !usada);
    if (!usada) {
      // La píldora de las que se usan la pone mostrar_fila() (solo el elegido).
      lv_obj_set_hidden(o.pildora, true);
      tramos_[k] = {0, 0};
      continue;
    }

    const FilaMesa f = pareja ? mesa_fila_rival(filas, k) : mesa_fila(jugadores, k);
    lv_obj_set_size(o.pildora, f.ancho, f.alto);
    lv_obj_align(o.pildora, LV_ALIGN_CENTER, 0, f.cy);

    // Desde el borde izquierdo de la pantalla (rotulo_x es respecto al centro) y hasta
    // su borde derecho (numero_x, también respecto al centro: queda negativo).
    lv_obj_align(o.rotulo, LV_ALIGN_LEFT_MID, MESA_MEDIO_LADO + tx.rotulo_x, tx.fila_cy[k]);
    lv_obj_set_style_text_font(o.numero, fuente, 0);
    lv_obj_align(o.numero, LV_ALIGN_RIGHT_MID, tx.numero_x - MESA_MEDIO_LADO, tx.fila_cy[k]);

    // El tramo entero. lv_arc_set_bg_angles() pasa el fin de 360 a la vuelta (416 → 56) y
    // lo dibuja igual, de inicio a fin en el sentido de las agujas. Lo lleno lo pone
    // mostrar_fila() con todo = true, siempre después de colocar().
    tramos_[k] = pareja ? mesa_tramo_rival(filas, k) : mesa_tramo(jugadores, k);
    lv_arc_set_bg_angles(o.tramo, tramos_[k].inicio, tramos_[k].fin);
  }
}

void VistaLista::mostrar_capsulas(const PaginaMesa &p, const Tema &t, bool todo) {
  const CapsulasLista x = lista_capsulas(p);
  const CapsulasLista a = lista_capsulas(mostrada_);
  // La del título (solo lo que cambie), que oculta el título mientras.
  const char *texto = x.titulo != nullptr ? x.titulo->texto : "";
  const char *texto_antes = a.titulo != nullptr && pintado_ ? a.titulo->texto : "";
  const bool con = texto[0] != '\0';
  const bool con_antes = texto_antes[0] != '\0';
  vista_poner_texto(cambio_, texto, texto_antes, todo);
  // (El título y la píldora de la cabecera, que tapa, los pone mostrar_pildora().)
  if (todo || con != con_antes) lv_obj_set_hidden(cambio_, !con);
  const bool malo = con && x.titulo->malo;
  const bool malo_antes = con_antes && a.titulo->malo;
  if (todo || malo != malo_antes) {
    lv_obj_set_style_bg_color(cambio_, vista_color(tema_cambio(t, malo)), 0);
  }
  // La de una fila, sobre su "Jn", que se oculta mientras (y vuelve al irse o al cambiar de
  // fila; con otra lista, colocar() ya los ha enseñado todos).
  const char *fila = x.fila != nullptr ? x.fila->texto : "";
  const char *fila_antes = a.fila != nullptr && pintado_ ? a.fila->texto : "";
  const bool con_fila = fila[0] != '\0';
  const bool con_fila_antes = fila_antes[0] != '\0';
  vista_poner_texto(cambio_fila_, fila, fila_antes, todo);
  if (todo || con_fila != con_fila_antes) lv_obj_set_hidden(cambio_fila_, !con_fila);
  if (con_fila && (todo || !con_fila_antes || x.x != a.x || x.cy != a.cy)) {
    lv_obj_align(cambio_fila_, LV_ALIGN_LEFT_MID, MESA_MEDIO_LADO + x.x, x.cy);
  }
  const bool malo_fila = con_fila && x.fila->malo;
  const bool malo_fila_antes = con_fila_antes && a.fila->malo;
  if (todo || malo_fila != malo_fila_antes) {
    lv_obj_set_style_bg_color(cambio_fila_, vista_color(tema_cambio(t, malo_fila)), 0);
  }
  // (Con otra lista, colocar() ya ha enseñado los "Jn" de las filas que se usan y ocultado
  // los demás: uno de más allá de p.filas no se vuelve a enseñar.)
  const int hueco = con_fila ? x.hueco : -1;
  const int hueco_antes = con_fila_antes ? a.hueco : -1;
  if (todo || hueco != hueco_antes) {
    if (hueco_antes >= 0 && hueco_antes != hueco && hueco_antes < p.filas) {
      lv_obj_set_hidden(filas_[hueco_antes].rotulo, false);
    }
    if (hueco >= 0) lv_obj_set_hidden(filas_[hueco].rotulo, true);
  }
  if (todo) {
    lv_obj_set_style_text_color(cambio_, vista_color(t.texto), 0);
    lv_obj_set_style_text_color(cambio_fila_, vista_color(t.texto), 0);
  }
}

void VistaLista::mostrar_pildora(const PaginaMesa &p, const Tema &t, bool todo) {
  const PildoraLista &k = p.pildora;
  const PildoraLista &a = mostrada_.pildora;
  const CapsulasLista x = lista_capsulas(p);
  const bool con_capsula = x.titulo != nullptr && x.titulo->texto[0] != '\0';
  // Arriba se ve una sola cosa: la cápsula del título, la píldora o el título. En la pareja
  // (paso 69.5), la píldora siempre y, encima, el rótulo o la cápsula (de las vidas).
  const bool pildora_oculta = !k.visible || (con_capsula && x.tapa_pildora);
  const bool titulo_oculto = con_capsula || (k.visible && !p.pareja);
  if (todo || pildora_oculta != pildora_oculta_) lv_obj_set_hidden(pildora_, pildora_oculta);
  if (todo || titulo_oculto != titulo_oculto_) lv_obj_set_hidden(titulo_, titulo_oculto);
  pildora_oculta_ = pildora_oculta;
  titulo_oculto_ = titulo_oculto;
  if (!k.visible) return;   // oculta: lo de dentro se pone al volver a verse (entera)
  const bool entera = todo || !a.visible;
  if (entera || k.talla != a.talla) {
    const bool pequena = k.talla == MESA_LISTA_PILDORA_TALLA_PEQUENA;
    lv_obj_set_style_text_font(pildora_texto_,
                               pequena ? &montserrat_texto_14 : &montserrat_texto_20, 0);
    lv_obj_align(pildora_texto_, LV_ALIGN_CENTER, 0, pequena ? 0 : MESA_LISTA_PILDORA_TEXTO_DY_20);
  }
  vista_poner_texto(pildora_texto_, k.texto, a.texto, entera);
  const ColoresPildora c = colores_pildora_lista(p, t);
  if (entera || c.fondo != colores_pildora_.fondo) {
    lv_obj_set_style_bg_color(pildora_, vista_color(c.fondo), 0);
  }
  if (entera || c.borde != colores_pildora_.borde) {
    lv_obj_set_style_border_color(pildora_, vista_color(c.borde), 0);
  }
  if (entera || c.texto != colores_pildora_.texto) {
    lv_obj_set_style_text_color(pildora_texto_, vista_color(c.texto), 0);
  }
  colores_pildora_ = c;
}

void VistaLista::mostrar_fila(int k, const SectorMesa &s, const SectorMesa &m, const Tema &t,
                              bool todo) {
  Objetos &o = filas_[k];
  const ColoresFila c = colores_fila(s, t);
  const ColoresFila &a = colores_[k];

  // Cambiar un estilo marca el objeto para repintar aunque el color sea el mismo: solo
  // se toca lo que cambia.
  if (todo || c.pildora_visible != a.pildora_visible) {
    lv_obj_set_hidden(o.pildora, !c.pildora_visible);
  }
  if (todo || c.pildora != a.pildora) {
    lv_obj_set_style_bg_color(o.pildora, vista_color(c.pildora), 0);
  }
  if (todo || c.borde != a.borde) {
    lv_obj_set_style_border_color(o.pildora, vista_color(c.borde), 0);
  }

  // "Jn" o (paso 62) el nombre, en la 24 o en la 14 (alineado a la izquierda y centrado en su
  // fila: la alineación se rehace sola).
  if (todo || s.rotulo_talla != m.rotulo_talla) {
    lv_obj_set_style_text_font(
        o.rotulo, s.rotulo_talla == 14 ? &montserrat_texto_14 : &montserrat_texto_24, 0);
  }
  vista_poner_texto(o.rotulo, s.rotulo, m.rotulo, todo);
  if (todo || c.rotulo != a.rotulo) {
    lv_obj_set_style_text_color(o.rotulo, vista_color(c.rotulo), 0);
  }

  vista_poner_texto(o.numero, s.numero, m.numero, todo);
  if (todo || c.numero != a.numero) {
    lv_obj_set_style_text_color(o.numero, vista_color(c.numero), 0);
  }
  if (todo || c.numero_opa != a.numero_opa) {
    lv_obj_set_style_text_opa(o.numero, c.numero_opa, 0);
  }

  // El tramo: el color, en las dos partes; lo vacío (MAIN) y lo lleno (INDICATOR).
  if (todo || c.tramo != a.tramo) {
    lv_obj_set_style_arc_color(o.tramo, vista_color(c.tramo), LV_PART_MAIN);
    lv_obj_set_style_arc_color(o.tramo, vista_color(c.tramo), LV_PART_INDICATOR);
  }
  if (todo || c.tramo_vacio_opa != a.tramo_vacio_opa) {
    lv_obj_set_style_arc_opa(o.tramo, c.tramo_vacio_opa, LV_PART_MAIN);
  }
  if (todo || c.tramo_opa != a.tramo_opa) {
    lv_obj_set_style_arc_opa(o.tramo, c.tramo_opa, LV_PART_INDICATOR);
  }
  // Lo lleno, de inicio a mesa_tramo_hasta(). Con llenado 0, inicio = fin: lv_draw_arc()
  // no dibuja nada (sale con start_angle == end_angle), así que el tramo queda vacío sin
  // ocultar nada. lv_arc_set_angles() solo invalida lo que barre al crecer o menguar.
  if (todo || s.llenado != m.llenado) {
    const TramoMesa &tr = tramos_[k];
    lv_arc_set_angles(o.tramo, tr.inicio, mesa_tramo_hasta(tr, s.llenado));
  }
  colores_[k] = c;
}

bool VistaLista::preparar_marcas(int por_jugador) {
  for (VistaMarcas &m : marcas_) {
    if (!m.preparar(pantalla_, por_jugador)) return false;
  }
  return true;
}

void VistaLista::mostrar(const PaginaMesa &p, const Tema &t) {
  // El último objeto que crea iniciar(): si existe, existen todos.
  if (cambio_fila_ == nullptr) return;
  if (pintado_ && tema_ == &t && p == mostrada_) return;   // nada que cambiar

  // Otro número de jugadores, o entrar o salir de un contador por rival (paso 41): se recoloca
  // todo y se pinta entero. Con otro tema, solo se repintan los colores (y los textos, por
  // sencillez). La disposición no cuenta: esta vista solo pinta la lista.
  const bool otra_lista = !pintado_ || p.jugadores != mostrada_.jugadores ||
                          p.pareja != mostrada_.pareja;
  const bool todo = otra_lista || tema_ != &t;
  if (otra_lista) colocar(p.jugadores, p.pareja);
  if (todo && p.jugadores > 0) {
    // El fondo es el mismo en todas las filas: con el de la primera.
    const ColoresFila c0 = colores_fila(p.sectores[0], t);
    lv_obj_set_style_bg_color(pantalla_, vista_color(c0.pantalla), 0);
  }
  // El título: otro contador u otro idioma ("LIFE", paso 34).
  vista_poner_texto(titulo_, p.titulo, mostrada_.titulo, todo);
  if (todo || p.titulo_tono != mostrada_.titulo_tono) {
    const ColorTono tt = lista_titulo_color(p, t);
    lv_obj_set_style_text_color(titulo_, vista_color(tt.color), 0);
    lv_obj_set_style_text_opa(titulo_, tt.opa, 0);
  }
  // Las cápsulas, en el sitio del título y en una fila (solo lo que cambie), y la píldora de la
  // cabecera (paso 69.4), que decide si se ve el título.
  mostrar_capsulas(p, t, todo);
  mostrar_pildora(p, t, todo);
  // Cada hueco, con el jugador que tiene ahora y comparando con el que tenía (al deslizar de
  // víctima, los huecos siguen en su sitio y cambian de jugador).
  for (int k = 0; k < p.filas && k < JUGADORES_MAX; k++) {
    mostrar_fila(k, p.sectores[p.fila_jugador[k]], mostrada_.sectores[mostrada_.fila_jugador[k]],
                 t, todo);
  }
  boton_.mostrar(p.boton, t, todo);
  for (int f = 0; f < JUGADORES_MAX; f++) {
    marcas_[f].mostrar(f < p.filas ? p.marcas_lista[f] : FilaMarcas{}, t);
  }
  mostrada_ = p;
  tema_ = &t;
  pintado_ = true;
}
