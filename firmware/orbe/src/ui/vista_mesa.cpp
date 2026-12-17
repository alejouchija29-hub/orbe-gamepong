// vista_mesa.cpp — La mesa: el círculo partido en un sector por jugador, con su fondo,
// "Jn", el número del contador de la fila y, el elegido y la víctima, su etiqueta y su
// arco. Los colores salen del Tema
// por colores_sector() y las medidas, de ui/mesa y ui/pagina_mesa: la vista no tiene ni
// colores ni medidas propias, salvo cómo se dibuja cada cosa con LVGL.
// Orden de dibujo (de abajo arriba), el de creación:
// - La pantalla, en el color de las rayas (el negro de Tema::mesa_separador): es lo que
//   se ve entre dos sectores si algo no llegase.
// - El fondo de cada sector (vista_anillo_sector_crear(), un lv_arc), de una de dos
//   maneras, según mesa_rectangulo():
//   · en FRENTE con 2 y 4 jugadores, en MESA con 2 y en DOS Y DOS con 2 y 4, sus sectores son media pantalla
//     o un cuadrante: un rectángulo (el cristal redondo recorta las esquinas). Es un
//     relleno sin máscaras: lo más barato de repintar.
//   · con 3 (sectores de 120°) y en MESA con 4 (cuadrantes en diagonal), una cuña: el
//     arco de 360×360 con un trazo de 180 px (tan ancho como su radio), sin puntas
//     redondas, que lo llena del borde al centro. En LVGL 9.6 no deja agujero en el
//     centro (ver vista_anillo.cpp). Cuesta más (la máscara de ángulo y la del borde en
//     cada píxel de lo que se repinte), pero solo cuando se repinta esa zona: al girar
//     la rueda, la caja del número.
// - Las rayas: una por sector, en su a1 (los a1 de todos son todas las rayas: en MESA,
//   0 y 180; 30, 150 y 270; o 45, 135, 225 y 315), del centro hasta pasado el borde
//   (lv_line de MESA_SEPARADOR_ANCHO px), con las puntas redondas: en el centro, donde
//   se juntan tres rayas a 120° (o dos o cuatro a 90°), las puntas redondas tapan el
//   pico que dejarían las rectas, sin un objeto más. Tapan también la costura suavizada
//   entre dos cuñas vecinas.
// - Los arcos (vista_anillo_tramo_crear(): el anillo de todas las pantallas, de r = 174
//   hacia dentro), uno por jugador (dos hasta el paso 55, con J1 de MESA partido por la
//   batería), con los ángulos de mesa_arco() (su sector entero menos 4° por extremo: el
//   anillo de las mesas va cerrado) y el ancho de colores_sector() (7 el elegido y la
//   víctima, 4 uno que ha perdido). Miden el contador (paso 38): el tramo entero (MAIN) a
//   arco_vacio_opa y lo lleno (INDICATOR) hasta mesa_tramo_hasta() con su llenado. lv_arc_set_angles() solo invalida lo que barre al
//   crecer o menguar.
// - El centro de la mesa (paso 55, ui/centro_mesa), en FRENTE, MESA y DOS Y DOS: un lv_obj
//   redondo (LV_RADIUS_CIRCLE) de 2·MESA_CENTRO_RADIO px, centrado, con su fondo y un borde de
//   MESA_CENTRO_BORDE px por dentro, no clicable ni desplazable. Encima de las rayas (tapa su
//   cruce) y debajo de los textos (que no llegan a él: MESA_CENTRO_LIBRE). Encima, el icono de la
//   fila (lv_image A8 teñida con el tono y su opacidad; la imagen de su giro, generada en la
//   placa: preparar_iconos()) y, en la pareja de un contador por rival, la punta hacia la
//   víctima (lv_image A8 de src/recursos/centro, la de su ángulo, opaca) y la muesca hacia el
//   rival (lv_line de CENTRO_MUESCA_TRAZO px, en el rectángulo justo de sus dos puntos, como la
//   de la cápsula). Todo dentro del círculo: se repinta solo su caja, 64×64, y solo si cambia.
// - Los textos, de una de dos maneras, según la disposición (colocar() enseña unos y
//   oculta los otros; todos se crean en iniciar()):
//   · en FRENTE, etiquetas, centradas en x en el asiento (AsientoMesa::cx) y en y donde
//     diga mesa_textos(). mesa_textos() da el centro de la TINTA de cada texto; aquí
//     basta con centrar la caja de la etiqueta en ese punto, porque en las tres fuentes
//     la tinta está centrada en su línea: en las del número (solo dígitos y '-') la
//     línea es la tinta (pagina_mesa.h); en la Montserrat 24, línea de 27 con la tinta
//     de 5 a 22 (centro 13,5 = 27 / 2); en la 14, línea de 16 con la tinta de 3 a 13
//     (centro 8).
//   · en MESA (Disposicion::Alrededor) y DOS Y DOS (paso 51), imágenes A8 ya giradas hacia su jugador
//     (src/recursos/mesa, generadas por el script): una por glifo del número (hasta
//     POSE_MESA_CIFRAS) y "Jn"; y "VIDAS", que no sale del script sino de la placa, que
//     la compone y la gira al arrancar (paso 50, ui/etiquetas_mesa y
//     preparar_etiquetas()). Cuál y dónde va su centro lo dice pose_mesa()
//     (lv_obj_align(LV_ALIGN_CENTER, x, y); con ancho y alto pares, sin medio píxel). Se
//     pintan como máscara con el color de image_recolor (la rama A8 de lv_draw_sw_img.c
//     no mira image_recolor_opa; se pone a COVER, como los iconos) y la opacidad con
//     image_opa. Girar una etiqueta al dibujar (transform_rotation) pintaría cada una en
//     una capa ARGB aparte: no cabe en LV_MEM_SIZE y costaría casi un repintado entero.
// - Las cápsulas del cambio acumulado de MESA y DOS Y DOS (paso 40; desde el paso 54, R7, en el
//   sector de su jugador, en el sitio de su etiqueta, y hasta dos: la de quien ataca y la de la
//   víctima), encima de todo y orientadas hacia su jugador (lo último que se crea:
//   pose_capsula_en()): cada una, una lv_line de POSE_CAPSULA_TRAZO px con las puntas redondas
//   y, encima, el signo y las cifras, imágenes A8 ya giradas. La línea va en el rectángulo
//   justo de sus puntos, nunca en toda la pantalla como las rayas: lv_obj_invalidate() marca
//   sus coordenadas más el grosor, y a 360×360 cada giro de la rueda repintaría la pantalla
//   entera. Cada línea tiene sus propios puntos (lv_line guarda el puntero). En FRENTE, su
//   propia etiqueta en cada sector (Objetos::cambio).
// Lo que no se pinta en la mesa: la fila y la columna de puntos (los jugadores ya se ven
// todos), "JUGADOR n" y, desde el paso 55, la batería (formato_bateria no la enseña en la
// partida).
// Opacidades con text_opa e image_opa (nunca lv_obj_set_style_opa(), que pinta en una capa aparte).
// Toques: nada es clicable (los lv_arc, por sus funciones de vista_anillo; las líneas y
// las etiquetas y las imágenes, a mano o de nacimiento), así que todo llega a la pantalla, donde escucha
// receptor_tactil.

#include "vista_mesa.h"

#include <lvgl.h>
#include <string.h>
#include "../recursos/centro/centro_glifos.h"
#include "../recursos/mesa/mesa_glifos.h"
#include "mesa.h"
#include "vista_anillo.h"
#include "vista_boton.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "giro_a8.h"
#include "vista_fuente_a8.h"
#include "vista_fuentes.h"

// Un número de vidas (de JUEGO_VALOR_MIN a JUEGO_VALOR_MAX: juego_validar no deja otros
// rangos) cabe en las imágenes de un jugador (una por glifo; pose_mesa() deja sin ver uno
// más largo).
static_assert(JUEGO_VALOR_MIN >= -99 && JUEGO_VALOR_MAX <= 999 && POSE_MESA_CIFRAS >= 3,
              "-99..999 caben en POSE_MESA_CIFRAS glifos");
static_assert(MESA_GLIFOS_VISTAS == JUGADORES_MAX - MESA_JUGADORES_MIN + 1 &&
              MESA_GLIFOS_JUGADORES == JUGADORES_MAX,
              "un juego de imágenes de MESA por número de jugadores y por jugador");

// Hasta dónde llegan las rayas desde el centro, en px: un poco más allá del borde de la
// pantalla (180), para que la punta redonda quede fuera y la raya llegue al cristal.
static constexpr int32_t VISTA_MESA_RAYA_HASTA = MESA_MEDIO_LADO + 4;

// Los extremos de cada raya, en px desde la esquina de la pantalla. lv_line no los
// copia (guarda el puntero): tienen que vivir siempre. Hay una sola VistaMesa.
static lv_point_precise_t s_rayas[JUGADORES_MAX][2];
// Los extremos de la muesca del centro (paso 55), desde la esquina de su objeto.
static lv_point_precise_t s_muesca[2];
// Los extremos de la línea de cada cápsula, en px desde la esquina de su objeto (uno por
// cápsula: lv_line guarda el puntero).
static lv_point_precise_t s_capsula_puntos[CAPSULAS_CAMBIO_MAX][2];
// Los descriptores de las etiquetas de MESA (preparar_etiquetas()), uno por imagen de
// EtiquetasMesa: lv_image_set_src() guarda el puntero, así que viven siempre (como
// s_rayas, hay una sola VistaMesa). Unos 1 KB: uno por contador y giro (paso 63; hasta el 62,
// también por idioma).
static lv_image_dsc_t s_etiquetas[CONTADORES_MAX][ETIQUETAS_MESA_GIROS];
// Los de los iconos del centro (preparar_iconos(), paso 55), uno por imagen de IconosCentro:
// como s_etiquetas, viven siempre. Unos 0,6 KB.
// Desde el paso 70.4, también los de los valores de los estados: unos 3,7 KB.
static lv_image_dsc_t s_iconos_centro[ICONOS_CENTRO_ENTRADAS][ICONOS_CENTRO_GIROS];
// Los de las marcas de los jugadores (preparar_marcas(), paso 70.7), uno por marcador y giro.
static lv_image_dsc_t s_marcas[MARCADORES_MAX][ICONOS_CENTRO_GIROS];
// Los de los nombres de MESA (preparar_nombres(), paso 62): uno por jugador e idioma, el de la
// imagen de su giro (solo hay una). Como s_etiquetas, viven siempre.
static lv_image_dsc_t s_nombres[JUGADORES_MAX][IDIOMAS];
// Los del aviso de la batería crítica girado (preparar_alerta(), paso 57).
static lv_image_dsc_t s_alerta_girada[ICONOS_CENTRO_GIROS];

// Un descriptor A8 para LVGL de una imagen generada en la placa (como los .c de LVGLImage.py,
// --cf A8: sin huecos al final de cada fila).
static void s_descriptor_a8(lv_image_dsc_t &d, const uint8_t *pixeles, int ancho, int alto) {
  d = lv_image_dsc_t{};
  d.header.magic = LV_IMAGE_HEADER_MAGIC;
  d.header.cf = LV_COLOR_FORMAT_A8;
  d.header.w = static_cast<uint32_t>(ancho);
  d.header.h = static_cast<uint32_t>(alto);
  d.header.stride = static_cast<uint32_t>(ancho);
  d.data_size = static_cast<uint32_t>(ancho) * static_cast<uint32_t>(alto);
  d.data = pixeles;
}

// Una imagen de MESA: A8 pintada con el color de image_recolor, sin imagen hasta el
// primer mostrar() y oculta. lv_image nace no clicable (lv_image_constructor()).
static lv_obj_t *s_imagen(lv_obj_t *pantalla) {
  lv_obj_t *img = lv_image_create(pantalla);
  if (img == nullptr) return nullptr;
  lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(img, false);
  lv_obj_set_hidden(img, true);
  return img;
}

bool VistaMesa::iniciar() {
  // Como las demás vistas: su propia pantalla (vista_comun.h). El color del fondo lo
  // pone mostrar().
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;
  lv_obj_t *pantalla = pantalla_;

  // En el orden de dibujo (arriba): fondos, rayas, arcos y textos.
  for (Objetos &o : jugadores_) {
    o.fondo = vista_anillo_sector_crear(pantalla);
    if (o.fondo == nullptr) return false;
  }
  for (lv_obj_t *&raya : rayas_) {
    raya = lv_line_create(pantalla);
    if (raya == nullptr) return false;
    lv_obj_remove_style_all(raya);
    lv_obj_set_clickable(raya, false);
    lv_obj_set_scrollable(raya, false);
    // Del tamaño de la pantalla, en (0, 0): sus puntos son coordenadas de la pantalla.
    lv_obj_set_pos(raya, 0, 0);
    lv_obj_set_size(raya, 2 * MESA_MEDIO_LADO, 2 * MESA_MEDIO_LADO);
    lv_obj_set_style_line_width(raya, MESA_SEPARADOR_ANCHO, 0);
    lv_obj_set_style_line_rounded(raya, true, 0);
    lv_obj_set_style_line_opa(raya, LV_OPA_COVER, 0);
    lv_obj_set_hidden(raya, true);
  }
  for (Objetos &o : jugadores_) {
    o.arco = vista_anillo_tramo_crear(pantalla, MESA_ARCO_ELEGIDO);
    if (o.arco == nullptr) return false;
    lv_obj_set_style_arc_opa(o.arco, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_hidden(o.arco, true);
  }
  // El centro (paso 55): tras los arcos y antes de los textos.
  centro_ = lv_obj_create(pantalla);
  if (centro_ == nullptr) return false;
  lv_obj_remove_style_all(centro_);
  lv_obj_set_clickable(centro_, false);
  lv_obj_set_scrollable(centro_, false);
  lv_obj_set_size(centro_, 2 * MESA_CENTRO_RADIO, 2 * MESA_CENTRO_RADIO);
  lv_obj_align(centro_, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_radius(centro_, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(centro_, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(centro_, MESA_CENTRO_BORDE, 0);
  lv_obj_set_style_border_opa(centro_, LV_OPA_COVER, 0);
  lv_obj_set_hidden(centro_, true);
  centro_icono_ = s_imagen(pantalla);
  // "Tn" (paso 59.7), en el sitio del icono: la etiqueta (derecho) y la imagen (girado).
  rotulo_ = lv_label_create(pantalla);
  rotulo_img_ = s_imagen(pantalla);
  if (rotulo_ == nullptr || rotulo_img_ == nullptr) return false;
  lv_obj_set_clickable(rotulo_, false);
  lv_obj_set_scrollable(rotulo_, false);
  lv_obj_set_style_text_font(rotulo_, &montserrat_texto_24, 0);
  lv_label_set_text_static(rotulo_, rotulo_texto_);
  lv_obj_set_hidden(rotulo_, true);
  centro_punta_ = s_imagen(pantalla);
  centro_muesca_ = lv_line_create(pantalla);
  if (centro_icono_ == nullptr || centro_punta_ == nullptr || centro_muesca_ == nullptr) {
    return false;
  }
  lv_obj_remove_style_all(centro_muesca_);
  lv_obj_set_clickable(centro_muesca_, false);
  lv_obj_set_scrollable(centro_muesca_, false);
  lv_obj_set_style_line_width(centro_muesca_, CENTRO_MUESCA_TRAZO, 0);
  lv_obj_set_style_line_opa(centro_muesca_, LV_OPA_COVER, 0);
  lv_obj_set_hidden(centro_muesca_, true);
  for (Objetos &o : jugadores_) {
    o.numero = vista_etiqueta_oculta(pantalla, &montserrat_mesa_52);
    o.rotulo = vista_etiqueta_oculta(pantalla, &montserrat_texto_24);
    o.etiqueta = vista_etiqueta_oculta(pantalla, &montserrat_texto_14);
    o.cambio = vista_etiqueta_oculta(pantalla, &montserrat_texto_24);
    if (o.numero == nullptr || o.rotulo == nullptr || o.etiqueta == nullptr ||
        o.cambio == nullptr) {
      return false;
    }
    vista_capsula_estilo(o.cambio);
  }
  // Las imágenes de MESA.
  for (Objetos &o : jugadores_) {
    for (lv_obj_t *&img : o.numero_img) {
      img = s_imagen(pantalla);
      if (img == nullptr) return false;
    }
    o.rotulo_img = s_imagen(pantalla);
    if (o.rotulo_img == nullptr) return false;
    o.etiqueta_img = s_imagen(pantalla);
    if (o.etiqueta_img == nullptr) return false;
  }
  // Al final: encima de todo y lo último que se crea (ver mostrar()).
  for (int c = 0; c < CAPSULAS_CAMBIO_MAX; c++) {
    lv_obj_t *&linea = capsula_linea_[c];
    linea = lv_line_create(pantalla);
    if (linea == nullptr) return false;
    lv_obj_remove_style_all(linea);
    lv_obj_set_clickable(linea, false);
    lv_obj_set_scrollable(linea, false);
    lv_obj_set_style_line_width(linea, POSE_CAPSULA_TRAZO, 0);
    lv_obj_set_style_line_rounded(linea, true, 0);
    lv_obj_set_style_line_opa(linea, LV_OPA_COVER, 0);
    lv_obj_set_hidden(linea, true);
    for (lv_obj_t *&img : capsula_glifos_[c]) {
      img = s_imagen(pantalla);
      if (img == nullptr) return false;
    }
  }
  pintado_ = false;
  return true;
}

void VistaMesa::preparar_etiquetas(const EtiquetasMesa *e) {
  etiquetas_ = e;
  if (e == nullptr) return;
  for (int c = 0; c < CONTADORES_MAX; c++) {
    for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
      const ImagenEtiquetaMesa &im = e->e[c].giros[k];
      lv_image_dsc_t &d = s_etiquetas[c][k];
      d = lv_image_dsc_t{};
      if (!e->e[c].hay || im.pixeles == nullptr) continue;
      s_descriptor_a8(d, im.pixeles, im.caja[0], im.caja[1]);
    }
  }
}

void VistaMesa::preparar_nombres(const NombresMesa *n) {
  nombres_ = n;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    for (int i = 0; i < IDIOMAS; i++) {
      lv_image_dsc_t &d = s_nombres[j][i];
      d = lv_image_dsc_t{};
      if (n == nullptr || !n->e[j][i].hay) continue;
      for (const ImagenEtiquetaMesa &im : n->e[j][i].giros) {
        if (im.pixeles != nullptr) s_descriptor_a8(d, im.pixeles, im.caja[0], im.caja[1]);
      }
    }
  }
  // Otras imágenes (aunque los descriptores sean los mismos): la próxima vez, todo.
  pintado_ = false;
}

void VistaMesa::preparar_iconos(const IconosCentro *e) {
  iconos_ = e;
  if (e == nullptr) return;
  for (int c = 0; c < ICONOS_CENTRO_ENTRADAS; c++) {
    for (int k = 0; k < ICONOS_CENTRO_GIROS; k++) {
      const ImagenIconoCentro &im = e->c[c].giros[k];
      lv_image_dsc_t &d = s_iconos_centro[c][k];
      d = lv_image_dsc_t{};
      if (!e->c[c].hay || im.pixeles == nullptr) continue;
      s_descriptor_a8(d, im.pixeles, im.caja[0], im.caja[1]);
    }
  }
}

bool VistaMesa::preparar_marcas(const IconosMarcas *e, int por_jugador) {
  marcas_ = e;
  if (e == nullptr || pantalla_ == nullptr) return e == nullptr;
  for (int m = 0; m < MARCADORES_MAX; m++) {
    for (int k = 0; k < ICONOS_CENTRO_GIROS; k++) {
      const ImagenIconoCentro &im = e->m[m].giros[k];
      lv_image_dsc_t &d = s_marcas[m][k];
      d = lv_image_dsc_t{};
      if (!e->m[m].hay || im.pixeles == nullptr) continue;
      s_descriptor_a8(d, im.pixeles, im.caja[0], im.caja[1]);
    }
  }
  // Solo las que puede llevar un jugador del juego activo (Magic, 3; Catán, 2), encima de todo
  // lo de la mesa: son decorativas (no clicables).
  marcas_por_jugador_ = por_jugador < MARCADORES_MAX ? por_jugador : MARCADORES_MAX;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    for (int k = 0; k < marcas_por_jugador_; k++) {
      lv_obj_t *img = lv_image_create(pantalla_);
      if (img == nullptr) return false;
      lv_obj_set_clickable(img, false);
      lv_obj_set_scrollable(img, false);
      lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
      lv_obj_set_hidden(img, true);
      marcas_img_[j][k] = img;
    }
  }
  return true;
}

void VistaMesa::mostrar_marcas(const MarcasJugadorMesa (&m)[JUGADORES_MAX],
                               const TonoContador (&tonos)[MARCADORES_MAX], const Tema &t) {
  for (int j = 0; j < JUGADORES_MAX; j++) {
    for (int k = 0; k < marcas_por_jugador_; k++) {
      lv_obj_t *img = marcas_img_[j][k];
      if (img == nullptr) continue;
      const bool ver = k < m[j].n && marcas_ != nullptr;
      const MarcaMesa q = ver ? m[j].m[k] : MarcaMesa{};
      const int gi = centro_giro_indice(q.giro);
      const IconoCentro *ic = ver ? iconos_marcas_de(*marcas_, q.marcador) : nullptr;
      const lv_image_dsc_t *d = ic != nullptr && gi >= 0 ? &s_marcas[q.marcador][gi] : nullptr;
      const bool visible = d != nullptr && d->data != nullptr;
      if (visible != marcas_visibles_[j][k]) lv_obj_set_hidden(img, !visible);
      marcas_visibles_[j][k] = visible;
      if (!visible) continue;
      const ColorTono c = tema_tono(t, tonos[q.marcador < 0 ? 0 : q.marcador]);
      if (!(q == marcas_vistas_[j][k]) || c.color != marcas_color_[j][k]) {
        lv_image_set_src(img, d);
        const int16_t *caja = ic->giros[gi].caja;
        lv_obj_align(img, LV_ALIGN_CENTER, q.x + caja[2], q.y + caja[3]);
        lv_obj_set_style_image_recolor(img, vista_color(c.color), 0);
        lv_obj_set_style_image_opa(img, c.opa, 0);
        marcas_vistas_[j][k] = q;
        marcas_color_[j][k] = c.color;
      }
    }
  }
}

void VistaMesa::preparar_rotulo(uint8_t *trabajo, size_t n_trabajo, uint8_t *imagen,
                                size_t n_imagen) {
  rotulo_trabajo_ = trabajo;
  rotulo_n_trabajo_ = n_trabajo;
  rotulo_imagen_ = imagen;
  rotulo_n_imagen_ = n_imagen;
}

// El descriptor de "Tn" girado (lv_image_set_src() guarda el puntero) y dónde cae su centro.
static lv_image_dsc_t s_rotulo;
static int16_t s_caja_rotulo[2];
// Lo más grande de "Tn" (en la 24, "T99" mide 44 × 27; en la 14, "T999", 35 × 16): de sobra.
static constexpr int VISTA_MESA_ROTULO_ANCHO = 64;
static constexpr int VISTA_MESA_ROTULO_ALTO = 32;

// El giro de "Tn" que más trabajo pide (y su imagen, que cabe en él: vista_componer_girado()).
static size_t s_rotulo_giro() {
  size_t mas = 0;
  for (int g = 0; g < MESA_GLIFOS_GIROS; g++) {
    const size_t n = giro_a8_trabajo(VISTA_MESA_ROTULO_ANCHO, VISTA_MESA_ROTULO_ALTO,
                                     mesa_capsula_giro[g]);
    if (n > mas) mas = n;
  }
  return mas;
}

size_t vista_mesa_rotulo_imagen() { return s_rotulo_giro(); }
size_t vista_mesa_rotulo_trabajo() {
  return static_cast<size_t>(VISTA_MESA_ROTULO_ANCHO) * VISTA_MESA_ROTULO_ALTO + s_rotulo_giro();
}

void VistaMesa::preparar_alerta(const IconosRadial *e) {
  alerta_ = e;
  if (e == nullptr) return;
  for (int g = 0; g < ICONOS_CENTRO_GIROS; g++) {
    const ImagenIconoCentro *im = iconos_radial_alerta(*e, g);
    s_alerta_girada[g] = lv_image_dsc_t{};
    if (im != nullptr) s_descriptor_a8(s_alerta_girada[g], im->pixeles, im->caja[0], im->caja[1]);
  }
}

void VistaMesa::cargar() {
  if (pantalla_ == nullptr) return;
  lv_screen_load(pantalla_);
}

void VistaMesa::colocar(Disposicion d, int jugadores) {
  // Con imágenes ya giradas: MESA y DOS Y DOS (paso 51); con etiquetas, FRENTE.
  const bool alrededor = mesa_con_imagenes(d);
  // Las cápsulas de MESA las enseña mostrar_capsulas(), si las hay.
  for (int c = 0; c < CAPSULAS_CAMBIO_MAX; c++) {
    lv_obj_set_hidden(capsula_linea_[c], true);
    for (lv_obj_t *img : capsula_glifos_[c]) lv_obj_set_hidden(img, true);
    capsula_pose_[c] = PoseCapsulaMesa{};
  }
  const TextosMesa tx = mesa_textos(jugadores);
  const lv_font_t *fuente = vista_fuente_mesa(tx.talla);
  for (int i = 0; i < JUGADORES_MAX; i++) {
    Objetos &o = jugadores_[i];
    const bool juega = i < jugadores;
    lv_obj_set_hidden(o.fondo, !juega);
    lv_obj_set_hidden(rayas_[i], !juega);
    // Las etiquetas solo en FRENTE ("VIDAS" de los que juegan la enseña o no
    // mostrar_sector()); las imágenes de MESA, todas ocultas hasta que
    // mostrar_imagenes() enseñe las que se ven.
    lv_obj_set_hidden(o.numero, !juega || alrededor);
    lv_obj_set_hidden(o.rotulo, !juega || alrededor);
    if (alrededor) {
      lv_obj_set_hidden(o.etiqueta, true);
      lv_obj_set_hidden(o.cambio, true);   // con imágenes, las cápsulas de mostrar_capsulas()
    }
    for (lv_obj_t *img : o.numero_img) lv_obj_set_hidden(img, true);
    lv_obj_set_hidden(o.rotulo_img, true);
    lv_obj_set_hidden(o.etiqueta_img, true);
    poses_[i] = PoseSectorMesa{};   // nada a la vista
    if (!juega) {
      // VIDAS y los arcos de los que juegan los pone mostrar_sector().
      lv_obj_set_hidden(o.etiqueta, true);
      lv_obj_set_hidden(o.cambio, true);
      lv_obj_set_hidden(o.arco, true);
      o.arco_tramo = TramoMesa{0, 0};
      continue;
    }

    const AsientoMesa a = mesa_asiento(d, jugadores, i);
    const RectMesa r = mesa_rectangulo(d, jugadores, i);
    if (r.es_rect) {
      vista_anillo_sector_rect(o.fondo, r.x1 + MESA_MEDIO_LADO, r.y1 + MESA_MEDIO_LADO,
                               r.x2 - r.x1, r.y2 - r.y1);
    } else {
      vista_anillo_sector_cuna(o.fondo, a.a1, a.a2);
    }

    // La raya en a1, con lv_trigo_cos/sin (enteros escalados por 2^LV_TRIGO_SHIFT).
    const int16_t ang = static_cast<int16_t>(a.a1 % 360);
    s_rayas[i][0].x = MESA_MEDIO_LADO;
    s_rayas[i][0].y = MESA_MEDIO_LADO;
    s_rayas[i][1].x = MESA_MEDIO_LADO +
                      ((VISTA_MESA_RAYA_HASTA * lv_trigo_cos(ang)) >> LV_TRIGO_SHIFT);
    s_rayas[i][1].y = MESA_MEDIO_LADO +
                      ((VISTA_MESA_RAYA_HASTA * lv_trigo_sin(ang)) >> LV_TRIGO_SHIFT);
    lv_line_set_points(rayas_[i], s_rayas[i], 2);

    // Lo lleno lo pone mostrar_sector() con todo = true, siempre después de colocar().
    o.arco_tramo = mesa_arco(d, jugadores, i);
    if (o.arco_tramo.fin > o.arco_tramo.inicio) {
      lv_arc_set_bg_angles(o.arco, o.arco_tramo.inicio, o.arco_tramo.fin);
    }

    // Las etiquetas de FRENTE; las imágenes de MESA las coloca mostrar_imagenes().
    if (alrededor) continue;
    lv_obj_set_style_text_font(o.numero, fuente, 0);
    lv_obj_align(o.numero, LV_ALIGN_CENTER, a.cx, a.cy + tx.numero_dy);
    lv_obj_align(o.rotulo, LV_ALIGN_CENTER, a.cx, a.cy + tx.rotulo_dy);
    lv_obj_align(o.etiqueta, LV_ALIGN_CENTER, a.cx, a.cy + tx.etiqueta_dy);
    lv_obj_align(o.cambio, LV_ALIGN_CENTER, a.cx, a.cy + tx.cambio_dy);
  }
}

// Lo mismo con lo que se ve u oculta: lv_obj_set_hidden marca para repintar.
static void s_poner_visible(lv_obj_t *obj, bool visible, bool antes, bool todo) {
  if (todo || visible != antes) lv_obj_set_hidden(obj, !visible);
}

// Pone la pieza p en la imagen img (con la imagen dsc), si cambia respecto a la que
// enseñaba (antes) o si todo: lv_image_set_src() y lv_obj_align() marcan para repintar
// aunque sean los mismos. Una pieza sin imagen (nullptr: no debería pasar) no se ve.
static void s_poner_pieza(lv_obj_t *img, const PiezaMesa &p, const lv_image_dsc_t *dsc,
                          const PiezaMesa &antes, bool todo) {
  const bool visible = p.visible && dsc != nullptr;
  if (todo || visible != antes.visible) lv_obj_set_hidden(img, !visible);
  if (!visible) return;
  if (todo || !antes.visible || p.imagen != antes.imagen) lv_image_set_src(img, dsc);
  if (todo || !antes.visible || p.x != antes.x || p.y != antes.y) {
    lv_obj_align(img, LV_ALIGN_CENTER, p.x, p.y);
  }
}

void VistaMesa::mostrar_imagenes(int i, const SectorMesa &s, const SectorMesa &m,
                                 bool todo) {
  // pose_mesa() solo depende del número, de la etiqueta que lleva ("VIDAS", o ninguna),
  // del idioma y de la mesa (con otra mesa, todo): si no cambian, las imágenes se quedan
  // como están. Con otro idioma, "Jn" y la etiqueta cambian de imagen aunque su índice sea
  // el mismo: se tocan todas, como con todo.
  todo = todo || idioma_cambiado_;
  const int etiqueta = s.lleva_etiqueta ? s.etiqueta_contador : -1;
  const int etiqueta_antes = m.lleva_etiqueta ? m.etiqueta_contador : -1;
  if (!todo && strcmp(s.numero, m.numero) == 0 && etiqueta == etiqueta_antes) return;
  Objetos &o = jugadores_[i];
  // Con los jugadores acotados como en pose_mesa() (y mesa_asiento): así v e i quedan
  // dentro de las tablas de mesa_glifos.h.
  const int n = mostrada_jugadores_ < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
              : (mostrada_jugadores_ > JUGADORES_MAX ? JUGADORES_MAX : mostrada_jugadores_);
  // La etiqueta del contador, si se generó (sin ella, ninguna: pose_mesa() la deja sin ver).
  // La misma en los dos idiomas de la placa (paso 63): es un texto del juego.
  const EtiquetaMesa *e = etiquetas_ != nullptr && etiqueta >= 0
                              ? etiquetas_mesa_de(*etiquetas_, etiqueta) : nullptr;
  // Paso 62: el nombre del jugador, si se ha generado (ui/nombres_mesa); si no, "Jn".
  const EtiquetaMesa *nombre =
      nombres_ != nullptr ? nombres_mesa_de(*nombres_, i, idioma_) : nullptr;
  const PoseSectorMesa nueva =
      pose_mesa_en(mostrada_disposicion_, n, i, s.numero, idioma_, e, nombre);
  const int idi = pose_mesa_idioma(idioma_);
  PoseSectorMesa &antes = poses_[i];
  // Las tablas que dice la pose (en DOS Y DOS con 4, los glifos de MESA 4 de su giro y sus
  // propios "Jn", paso 51).
  const int v = nueva.vista;
  const int juego = nueva.juego;
  for (int k = 0; k < POSE_MESA_CIFRAS; k++) {
    const PiezaMesa &p = nueva.numero[k];
    const lv_image_dsc_t *dsc =
        p.visible && p.imagen >= 0 && p.imagen < MESA_GLIFOS_N
            ? mesa_glifos_digitos[v][juego][p.imagen] : nullptr;
    s_poner_pieza(o.numero_img[k], p, dsc, antes.numero[k], todo);
  }
  const lv_image_dsc_t *rotulo = nueva.rotulo_nombre ? &s_nombres[i][idi]
                                 : nueva.rotulo_dos  ? mesa_glifos_rotulos_dos[idi][i]
                                                     : mesa_glifos_rotulos[idi][v][i];
  s_poner_pieza(o.rotulo_img, nueva.rotulo, nueva.rotulo.visible ? rotulo : nullptr,
                antes.rotulo, todo || nueva.rotulo_nombre != antes.rotulo_nombre);
  const PiezaMesa &pe = nueva.etiqueta;
  // Otra etiqueta (de "VIDAS" a "VENENO") es otra imagen aunque su índice, el del giro,
  // sea el mismo: por eso cuenta como todo.
  const lv_image_dsc_t *de =
      pe.visible && e != nullptr && pe.imagen >= 0 && pe.imagen < ETIQUETAS_MESA_GIROS
          ? &s_etiquetas[etiqueta][pe.imagen] : nullptr;
  s_poner_pieza(o.etiqueta_img, pe, de, antes.etiqueta, todo || etiqueta != etiqueta_antes);
  antes = nueva;
}

void VistaMesa::mostrar_capsulas(const PaginaMesa &p, const Tema &t, bool todo) {
  const int n = mostrada_jugadores_ < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
              : (mostrada_jugadores_ > JUGADORES_MAX ? JUGADORES_MAX : mostrada_jugadores_);
  for (int c = 0; c < CAPSULAS_CAMBIO_MAX; c++) {
    // La c de la página, o ninguna (sin texto: pose_capsula_en() la deja sin ver).
    const bool hay = c < p.capsulas.n;
    const CapsulaCambio &k = p.capsulas.c[c];
    const CapsulaCambio &k_antes = mostrada_.capsulas.c[c];
    const bool habia = c < mostrada_.capsulas.n;
    if (todo || hay != habia || !(k == k_antes)) {
      // En el sector de su jugador, en el sitio de su etiqueta (paso 54).
      const PoseCapsulaMesa nueva =
          pose_capsula_en(p.disposicion, n, k.jugador, hay ? k.texto : nullptr);
      PoseCapsulaMesa &antes = capsula_pose_[c];
      // Con otro giro cambian las imágenes aunque su glifo sea el mismo.
      const bool otro_giro = nueva.giro != antes.giro;
      for (int g = 0; g < POSE_CAPSULA_GLIFOS; g++) {
        const PiezaMesa &pieza = nueva.glifos[g];
        const lv_image_dsc_t *dsc =
            pieza.visible && pieza.imagen >= 0 && pieza.imagen < MESA_CAPSULA_N
                ? mesa_capsula_glifos[nueva.giro][pieza.imagen] : nullptr;
        s_poner_pieza(capsula_glifos_[c][g], pieza, dsc, antes.glifos[g], todo || otro_giro);
      }
      lv_obj_t *linea = capsula_linea_[c];
      s_poner_visible(linea, nueva.visible, antes.visible, todo);
      if (nueva.visible &&
          (todo || !antes.visible || nueva.hx != antes.hx || nueva.hy != antes.hy ||
           nueva.cx != antes.cx || nueva.cy != antes.cy)) {
        // El rectángulo justo de los dos extremos, con la línea de una esquina a la otra (ver
        // arriba). Un lado de 0 px se queda en 1: el objeto tiene que tener tamaño.
        const int ax = nueva.hx < 0 ? -nueva.hx : nueva.hx;
        const int ay = nueva.hy < 0 ? -nueva.hy : nueva.hy;
        lv_point_precise_t *puntos = s_capsula_puntos[c];
        puntos[0].x = ax - nueva.hx;
        puntos[0].y = ay - nueva.hy;
        puntos[1].x = ax + nueva.hx;
        puntos[1].y = ay + nueva.hy;
        lv_obj_set_pos(linea, MESA_MEDIO_LADO + nueva.cx - ax, MESA_MEDIO_LADO + nueva.cy - ay);
        lv_obj_set_size(linea, ax > 0 ? 2 * ax : 1, ay > 0 ? 2 * ay : 1);
        lv_line_set_points(linea, puntos, 2);
      }
      antes = nueva;
    }
    // Su color: solo si cambia (o todo).
    const bool malo = hay && k.malo;
    if (todo || malo != capsula_malo_[c]) {
      lv_obj_set_style_line_color(capsula_linea_[c], vista_color(tema_cambio(t, malo)), 0);
      capsula_malo_[c] = malo;
    }
    if (todo) {
      for (lv_obj_t *img : capsula_glifos_[c]) {
        lv_obj_set_style_image_recolor(img, vista_color(t.texto), 0);
      }
    }
  }
}

// La imagen del icono del contador en el giro (su índice), o nullptr si no la hay.
static const lv_image_dsc_t *s_icono_centro(const IconosCentro *e, int contador, int giro) {
  if (e == nullptr || giro < 0 || iconos_centro_de(*e, contador) == nullptr) return nullptr;
  const lv_image_dsc_t *d = &s_iconos_centro[contador][giro];
  return d->data != nullptr ? d : nullptr;
}

// La imagen del icono del centro c en el giro gi y dónde va su centro (dx, dy): la del aviso o la
// de su contador. nullptr si no hay.
const void *VistaMesa::icono_centro(const CentroMesa &c, int gi, int &dx, int &dy) const {
  dx = dy = 0;
  if (c.alerta) {
    const ImagenIconoCentro *im =
        alerta_ != nullptr && gi > 0 ? iconos_radial_alerta(*alerta_, gi) : nullptr;
    if (im == nullptr) return vista_centro_alerta();
    dx = im->caja[2];
    dy = im->caja[3];
    return &s_alerta_girada[gi];
  }
  // Paso 70.4: el del valor del estado a la vista, si lo hay; si no, el de la fila.
  const int entrada = c.estado >= 0 ? c.estado : c.contador;
  const lv_image_dsc_t *d = s_icono_centro(iconos_, entrada, gi);
  if (d == nullptr) return nullptr;
  const int16_t *caja = iconos_->c[entrada].giros[gi].caja;
  dx = caja[2];
  dy = caja[3];
  return d;
}

void VistaMesa::mostrar_centro(const CentroMesa &c, const Tema &t, bool todo) {
  const CentroMesa &m = centro_mostrado_;
  s_poner_visible(centro_, c.visible, m.visible, todo);
  const ColoresCentro k = colores_centro(c, t);
  const ColoresCentro &a = centro_colores_;
  if (todo || k.fondo != a.fondo) lv_obj_set_style_bg_color(centro_, vista_color(k.fondo), 0);
  if (todo || k.borde != a.borde) {
    lv_obj_set_style_border_color(centro_, vista_color(k.borde), 0);
  }
  // El aro del turno (paso 59), más grueso.
  if (todo || k.borde_ancho != a.borde_ancho) {
    lv_obj_set_style_border_width(centro_, k.borde_ancho, 0);
  }

  // El icono: el de su contador en su giro (sin imagen, el círculo vacío); en la fase de la
  // alerta (paso 57), la batería vacía en su giro (sin PSRAM, la derecha de la flash).
  const int gi = centro_giro_indice(c.giro), gi_antes = centro_giro_indice(m.giro);
  int dx = 0, dy = 0;
  // Con "Tn" (paso 59.7), sin icono (ni alerta): el rótulo va en su sitio.
  const void *icono = c.visible && !c.rotulo ? icono_centro(c, gi, dx, dy) : nullptr;
  int dx_antes = 0, dy_antes = 0;
  const void *icono_antes =
      m.visible && !m.rotulo ? icono_centro(m, gi_antes, dx_antes, dy_antes) : nullptr;
  s_poner_visible(centro_icono_, icono != nullptr, icono_antes != nullptr, todo);
  if (icono != nullptr && (todo || icono != icono_antes)) {
    lv_image_set_src(centro_icono_, icono);
    lv_obj_align(centro_icono_, LV_ALIGN_CENTER, dx, dy);
  }
  if (todo || k.icono != a.icono) {
    lv_obj_set_style_image_recolor(centro_icono_, vista_color(k.icono), 0);
  }
  if (todo || k.icono_opa != a.icono_opa) {
    lv_obj_set_style_image_opa(centro_icono_, k.icono_opa, 0);
  }

  // "Tn" (paso 59.7): girado hacia el jugador como el icono (en MESA y DOS Y DOS, una imagen
  // compuesta al vuelo; sin búferes, o en FRENTE, la etiqueta derecha).
  const bool rot = c.visible && c.rotulo;
  const bool rot_antes = m.visible && m.rotulo;
  if (todo || rot != rot_antes || !(c.rotulo_turno == m.rotulo_turno) || c.giro != m.giro) {
    const lv_font_t &f = c.rotulo_turno.talla == 14 ? montserrat_texto_14 : montserrat_texto_24;
    const bool girado =
        rot && c.giro != 0 &&
        vista_componer_girado(f, c.rotulo_turno.texto, c.giro, VISTA_MESA_ROTULO_ANCHO,
                              VISTA_MESA_ROTULO_ALTO, rotulo_trabajo_, rotulo_n_trabajo_,
                              rotulo_imagen_, rotulo_n_imagen_, s_rotulo, s_caja_rotulo);
    lv_obj_set_hidden(rotulo_img_, !girado);
    lv_obj_set_hidden(rotulo_, !rot || girado);
    if (girado) {
      lv_image_set_src(rotulo_img_, &s_rotulo);
      lv_obj_align(rotulo_img_, LV_ALIGN_CENTER, s_caja_rotulo[0], s_caja_rotulo[1]);
      lv_obj_invalidate(rotulo_img_);   // el mismo descriptor con otros píxeles
    } else if (rot) {
      // La tinta de las cifras y las mayúsculas, centrada en su línea (en la 14 y la 24).
      strncpy(rotulo_texto_, c.rotulo_turno.texto, sizeof rotulo_texto_ - 1);
      rotulo_texto_[sizeof rotulo_texto_ - 1] = '\0';
      lv_obj_set_style_text_font(rotulo_, &f, 0);
      lv_label_set_text_static(rotulo_, rotulo_texto_);
      lv_obj_align(rotulo_, LV_ALIGN_CENTER, 0, 0);
    }
  }
  if (todo || k.rotulo != a.rotulo) {
    lv_obj_set_style_text_color(rotulo_, vista_color(k.rotulo), 0);
    lv_obj_set_style_image_recolor(rotulo_img_, vista_color(k.rotulo), 0);
  }

  // La punta, hacia la víctima (solo en la pareja).
  const int p = c.visible && c.pareja ? pose_centro_punta(c.angulo_punta) : -1;
  const int p_antes = m.visible && m.pareja ? pose_centro_punta(m.angulo_punta) : -1;
  s_poner_visible(centro_punta_, p >= 0, p_antes >= 0, todo);
  if (p >= 0 && (todo || p != p_antes)) {
    lv_image_set_src(centro_punta_, centro_puntas[p]);
    lv_obj_align(centro_punta_, LV_ALIGN_CENTER, centro_punta_caja[p][2], centro_punta_caja[p][3]);
  }
  if (todo || k.punta != a.punta) {
    lv_obj_set_style_image_recolor(centro_punta_, vista_color(k.punta), 0);
  }

  // La muesca, hacia el rival (solo en la pareja), en el rectángulo justo de sus puntos.
  const bool muesca = c.visible && c.pareja;
  const bool muesca_antes = m.visible && m.pareja;
  s_poner_visible(centro_muesca_, muesca, muesca_antes, todo);
  if (muesca && (todo || !muesca_antes || c.angulo_muesca != m.angulo_muesca)) {
    const MuescaCentro q = pose_centro_muesca(c.angulo_muesca);
    const int x = q.x0 < q.x1 ? q.x0 : q.x1, y = q.y0 < q.y1 ? q.y0 : q.y1;
    const int an = q.x0 < q.x1 ? q.x1 - q.x0 : q.x0 - q.x1;
    const int al = q.y0 < q.y1 ? q.y1 - q.y0 : q.y0 - q.y1;
    s_muesca[0].x = q.x0 - x;
    s_muesca[0].y = q.y0 - y;
    s_muesca[1].x = q.x1 - x;
    s_muesca[1].y = q.y1 - y;
    lv_obj_set_pos(centro_muesca_, MESA_MEDIO_LADO + x, MESA_MEDIO_LADO + y);
    lv_obj_set_size(centro_muesca_, an > 0 ? an : 1, al > 0 ? al : 1);
    lv_line_set_points(centro_muesca_, s_muesca, 2);
  }
  if (todo || k.muesca != a.muesca) {
    lv_obj_set_style_line_color(centro_muesca_, vista_color(k.muesca), 0);
  }
  centro_colores_ = k;
  centro_mostrado_ = c;
}

void VistaMesa::mostrar_sector(int i, const SectorMesa &s, const Tema &t, bool todo) {
  Objetos &o = jugadores_[i];
  const SectorMesa &m = mostrada_.sectores[i];
  const ColoresSector c = colores_sector(s, t);
  const ColoresSector &a = colores_[i];

  // Cambiar un estilo marca el objeto para repintar aunque el color sea el mismo: solo
  // se toca lo que cambia. El fondo, en los dos sitios (rectángulo y cuña).
  if (todo || c.fondo != a.fondo) {
    lv_obj_set_style_bg_color(o.fondo, vista_color(c.fondo), LV_PART_MAIN);
    lv_obj_set_style_arc_color(o.fondo, vista_color(c.fondo), LV_PART_MAIN);
  }
  if (todo || c.separador != a.separador) {
    lv_obj_set_style_line_color(rayas_[i], vista_color(c.separador), 0);
  }

  if (mostrada_imagenes_) {
    // MESA: las imágenes y sus colores (los mismos de colores_sector() que las
    // etiquetas: image_recolor en lugar de text_color, image_opa en lugar de text_opa).
    mostrar_imagenes(i, s, m, todo);
    if (todo || c.numero != a.numero) {
      for (lv_obj_t *img : o.numero_img) {
        lv_obj_set_style_image_recolor(img, vista_color(c.numero), 0);
      }
    }
    if (todo || c.numero_opa != a.numero_opa) {
      for (lv_obj_t *img : o.numero_img) lv_obj_set_style_image_opa(img, c.numero_opa, 0);
    }
    if (todo || c.rotulo != a.rotulo) {
      lv_obj_set_style_image_recolor(o.rotulo_img, vista_color(c.rotulo), 0);
    }
    if (todo || c.etiqueta != a.etiqueta) {
      lv_obj_set_style_image_recolor(o.etiqueta_img, vista_color(c.etiqueta), 0);
    }
    if (todo || c.etiqueta_opa != a.etiqueta_opa) {
      lv_obj_set_style_image_opa(o.etiqueta_img, c.etiqueta_opa, 0);
    }
  } else {
    // FRENTE: las etiquetas.
    vista_poner_texto(o.numero, s.numero, m.numero, todo);
    if (todo || c.numero != a.numero) {
      lv_obj_set_style_text_color(o.numero, vista_color(c.numero), 0);
    }
    if (todo || c.numero_opa != a.numero_opa) {
      lv_obj_set_style_text_opa(o.numero, c.numero_opa, 0);
    }

    // El rótulo: "Jn" o (paso 62) el nombre, en la 24 o en la 14 (centrado en su sitio: la
    // etiqueta mide lo que su texto y la alineación se rehace sola).
    if (todo || s.rotulo_talla != m.rotulo_talla) {
      lv_obj_set_style_text_font(
          o.rotulo, s.rotulo_talla == 14 ? &montserrat_texto_14 : &montserrat_texto_24, 0);
    }
    vista_poner_texto(o.rotulo, s.rotulo, m.rotulo, todo);
    if (todo || c.rotulo != a.rotulo) {
      lv_obj_set_style_text_color(o.rotulo, vista_color(c.rotulo), 0);
    }

    vista_poner_texto(o.etiqueta, s.etiqueta, m.etiqueta, todo);
    s_poner_visible(o.etiqueta, s.lleva_etiqueta, m.lleva_etiqueta, todo);
    if (todo || c.etiqueta != a.etiqueta) {
      lv_obj_set_style_text_color(o.etiqueta, vista_color(c.etiqueta), 0);
    }
    if (todo || c.etiqueta_opa != a.etiqueta_opa) {
      lv_obj_set_style_text_opa(o.etiqueta, c.etiqueta_opa, 0);
    }

    // La cápsula del cambio acumulado (paso 38), en el sitio de "VIDAS" (que lleva_etiqueta
    // oculta mientras tanto).
    vista_poner_texto(o.cambio, s.cambio, m.cambio, todo);
    s_poner_visible(o.cambio, s.lleva_cambio, m.lleva_cambio, todo);
    if (todo || c.cambio != a.cambio) {
      lv_obj_set_style_bg_color(o.cambio, vista_color(c.cambio), 0);
    }
    if (todo || c.cambio_texto != a.cambio_texto) {
      lv_obj_set_style_text_color(o.cambio, vista_color(c.cambio_texto), 0);
    }
  }

  // El arco de su sector, si colores_sector() dice que se ve.
  const bool hay = o.arco_tramo.fin > o.arco_tramo.inicio;
  const bool arco = hay && c.arco_visible && c.arco_ancho > 0;
  const bool arco_antes = hay && a.arco_visible && a.arco_ancho > 0;
  lv_obj_t *tramo = o.arco;
  s_poner_visible(tramo, arco, arco_antes, todo);
  if (todo || c.arco != a.arco) {
    lv_obj_set_style_arc_color(tramo, vista_color(c.arco), LV_PART_MAIN);
    lv_obj_set_style_arc_color(tramo, vista_color(c.arco), LV_PART_INDICATOR);
  }
  if ((todo || c.arco_ancho != a.arco_ancho) && c.arco_ancho > 0) {
    lv_obj_set_style_arc_width(tramo, c.arco_ancho, LV_PART_MAIN);
    lv_obj_set_style_arc_width(tramo, c.arco_ancho, LV_PART_INDICATOR);
  }
  if (todo || c.arco_vacio_opa != a.arco_vacio_opa) {
    lv_obj_set_style_arc_opa(tramo, c.arco_vacio_opa, LV_PART_MAIN);
  }
  if ((todo || s.llenado != m.llenado) && hay) {
    lv_arc_set_angles(tramo, o.arco_tramo.inicio, mesa_tramo_hasta(o.arco_tramo, s.llenado));
  }
  colores_[i] = c;
}

void VistaMesa::mostrar(const PaginaMesa &p, const Tema &t) {
  // El último objeto que crea iniciar(): si existe, existen todos.
  if (capsula_glifos_[CAPSULAS_CAMBIO_MAX - 1][POSE_CAPSULA_GLIFOS - 1] == nullptr) return;
  if (pintado_ && tema_ == &t && p == mostrada_) return;   // nada que cambiar

  // Otra mesa (disposición o jugadores): se recoloca todo y se pinta entero. Con otro
  // tema, solo se repintan los colores (y los textos, por sencillez).
  const bool otra_mesa = !pintado_ || p.disposicion != mostrada_.disposicion ||
                         p.jugadores != mostrada_.jugadores;
  const bool todo = otra_mesa || tema_ != &t;
  if (otra_mesa) {
    colocar(p.disposicion, p.jugadores);
    // Lo que mostrar_sector() y mostrar_imagenes() necesitan de la mesa nueva (mostrada_
    // aún es la anterior).
    mostrada_imagenes_ = mesa_con_imagenes(p.disposicion);
    mostrada_disposicion_ = p.disposicion;
    mostrada_jugadores_ = p.jugadores;
  }
  idioma_cambiado_ = pintado_ && p.idioma != idioma_;
  idioma_ = p.idioma;
  if (todo && p.jugadores > 0) {
    // El color de las rayas es el mismo en todos los sectores: el de la pantalla.
    const ColoresSector c0 = colores_sector(p.sectores[0], t);
    lv_obj_set_style_bg_color(pantalla_, vista_color(c0.separador), 0);
  }
  for (int i = 0; i < p.jugadores && i < JUGADORES_MAX; i++) {
    mostrar_sector(i, p.sectores[i], t, todo);
  }
  // Las cápsulas de imágenes (MESA y DOS Y DOS, en el sector de su jugador; en FRENTE van en
  // su sector, con sus etiquetas).
  mostrar_capsulas(p, t, todo);
  mostrar_centro(p.centro, t, todo);
  mostrada_ = p;
  tema_ = &t;
  pintado_ = true;
}
