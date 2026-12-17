// vista_tirada.cpp — Una tirada en el estilo de los menús, con los colores de la sección
// HERRAMIENTAS (tema_seccion(), coral): su fondo, el anillo en su acento, arriba qué se
// tira en el acento, en el centro lo que ha salido y debajo, en blanco atenuado
// (opa_secundario, como el subtítulo de las páginas), lo que diga el pie: en el dado,
// las últimas tiradas (la más reciente en blanco opaco y las de antes, cada vez más apagadas); en la moneda, sus fichas y el lado
// que ha salido; en los dos, sin tirar, el aviso "TOCA PARA TIRAR" (paso 74). El dado (silueta y número) y la moneda van siempre en el
// acento, sin tirar, mientras gira y con el resultado: que haya salido lo dicen el
// doble toque, el destello del anillo y el pie, no un cambio de color. No hay icono:
// el centro es para el resultado. Tiene dos modos, según t.es_moneda:
// - DADO: la silueta del dado (src/recursos/dados: una imagen A8 por muesca de su giro,
//   ya girada y recortada a su tinta) con el número encima, en el centro (sin tirar, las
//   caras del dado), y a la derecha la columna de puntos de todas las pantallas
//   (vista_puntos_columna, un punto por dado). Al tirar, la silueta rueda: en cada
//   muesca (pose_tirada) se cambia de imagen y se recoloca con su dx y dy, sin que LVGL
//   tenga que girar nada al dibujar. El número no gira. Silueta y número, en el acento.
// - MONEDA: una imagen A8 con una de sus dos caras (src/recursos/moneda: la corona o el
//   escudo con la cruz, según t.cara), sin palabra: el lado lo dicen el dibujo, el pie,
//   el doble toque y el destello al caer. Para girar, cada
//   cara tiene 6 niveles ya estrechados (el 0, la entera de 140×140) y se pinta el de la
//   pose. La moneda va en el acento, como el dado. Sin puntos: hay una sola opción.
// - VARIOS DADOS (paso 74.4, 2 a 4 a la vez): en vez de la silueta grande, un contorno por
//   dado (una lv_line de VISTA_TIRADA_TRAZO px con las puntas redondas, solo el contorno:
//   ui/silueta_dado), en una fila en y = -55, cada uno con su número encima (sin girar, en el
//   acento; la talla, la que dice pose_dado_puesto()), y debajo el total en la Montserrat 58 de
//   dígitos y blanco, con "TOTAL" en la 14. Rueda la silueta de cada uno por las mismas
//   muescas que el grande (con los puntos de silueta_dado, recalculados en cada muesca). Mientras
//   ruedan o sin tirar no hay total. Los números y el resto de las medidas, en pose_tirada.h
//   (POSE_DADOS_Y, POSE_TOTAL_Y…) y probados con las fuentes reales en prueba_pose_dados.cpp.
// - El pie del dado (con 1 o con varios): hasta 5 etiquetas, las últimas tiradas ya vistas
//   (el total de cada una), la más vieja a la izquierda, en la 24 y en el sitio del pie de
//   siempre (+106); la última, en blanco opaco y las demás, cada vez más apagadas (pose_ultima_opa). Sin ninguna,
//   el aviso "TOCA PARA TIRAR", en pie_.
// - La moneda con sus últimas (paso 74.5): "CARA" o "CRUZ" sube a +80 (pie_), y debajo hasta 6
//   fichas de r 11 en y 126 cada 30 px (llena = CARA, hueca = CRUZ; la última, opaca, y las
//   demás, cada vez más apagadas). La ficha del lanzamiento en curso y su lado no salen hasta que
//   cae (TextosTirada).
// Las medidas copian las de las otras vistas para que todo se vea igual al pasar de
// una a otra (círculo visible de radio 180; anchos medidos como en pagina_menu.h: la
// suma de los avances de los glifos, con su kerning, redondeado cada uno a píxeles):
// - Anillo: el de vista_anillo_crear(), de r = 168 a 174, pero cerrado (paso 74: sin batería
//   no hace falta el hueco de abajo). Todo lo de dentro se queda por debajo de r = 168.
// - Título (Montserrat 24, línea de 27 px) a 116 px por encima, de -129 a -103 (LVGL
//   centra la caja de 27 px con 27 / 2 = 13 por arriba), en una etiqueta de 250. Donde
//   empieza la línea (y = -129) el anillo deja una cuerda de 2 * sqrt(168² - 129²) ≈
//   215 px: el más ancho, "MONEDA", mide ~117 (su esquina, (59, -129), a ~142 px del
//   centro); "D20", 50.
// - Dado: su eje de giro, 6 px por encima del centro (VISTA_TIRADA_DY_DADO). Los
//   vértices están a r = 80 y el trazo, de 6 px, llega a r = 83 (con el antialias, ~85):
//   la tinta va de -91 a +79 y, en x, de -85 a +85 (quedan 59 px hasta los puntos).
//   Por arriba, a 17 px de las mayúsculas del título (acaban en su línea base, -108).
//   El D4 va a R + 6 (r = 86; su tinta, hasta ~91): al rodar, con un vértice arriba o
//   abajo, de -97 a +85 (a ~11 px del título y a ~12 de las mayúsculas del pie) y, en
//   x, hasta ±91 (53 px hasta los puntos).
// - Número del dado en la Montserrat 40 (montserrat_texto_40), en una etiqueta de 120 del
//   alto de una línea (45 px), con la línea base 14 px por debajo del eje
//   (POSE_DADO_EJE_SOBRE_BASE: donde la dejaba la integrada, de 44 px, centrada en el eje;
//   la de hoy se sube 1 px, de -29 a +16) y, en el D10, 4 px más arriba
//   (POSE_DADO_NUMERO_DY: centrado en su cara de delante, más ancha arriba). La tinta de
//   los dígitos va de -15 a +14 del eje, centrada con medio píxel hacia arriba. Cada
//   número cabe en el disco del centro que su dado deja sin tinta (DADOS_RADIO_LIBRE_*:
//   31 px en el D4, el D6 y el D20; 33 en el D10; 36 en el D8 y el D12) menos lo que se
//   aparta del eje, con 3 px de margen (pruebas/prueba_pagina_menu.cpp): "20" mide 50
//   px (su tinta, a ~27 del eje).
// - Moneda: la imagen de 140×140 (MONEDA_LADO, de moneda.h) centrada 10 px por encima
//   del centro (dy -10, de -80 a +60). Su tinta es un círculo de radio 67 (el borde, de
//   r = 62 a 67): de -77 a +57. Al girar sube hasta 16 px (pose_tirada, POSE_SALTO_PX):
//   su tinta llega a -93, 15 px por debajo de la línea base del título (~-108; la línea
//   base va 5 px por encima del fondo de su caja, -103) y de sus letras, que van por
//   encima de ella. Por abajo, en reposo, quedan 40 px hasta la tinta del pie. Lo más
//   lejano del centro de la pantalla, el punto de arriba del borde, está a 77 px: muy
//   dentro. Dentro del aro (r = 54,5) van la corona (72×60) o el escudo (60×62,5),
//   centrados y con al menos 8 px hasta él. La imagen mide siempre 140×140: los niveles
//   estrechados (de 134×138 a 14×136, recortados a su tinta por igual a los dos lados)
//   se centran dentro (lv_image_set_inner_align(), CENTER).
// - Pie (Montserrat 24) 106 px por debajo, de 93 a 120, en una etiqueta de 300, en los
//   dos modos: sus mayúsculas van de +97 a +114 (miden 17 px de 27 y empiezan 5 por
//   debajo de lo alto de la línea). Por arriba, 18 px hasta lo más bajo del dado (+79,
//   con un vértice hacia abajo, como el D20 en reposo). En y = 114 el anillo deja una
//   cuerda de ~246 px; lo más ancho es "TOCA PARA TIRAR", 223 px; las últimas ("80"), en
//   cajas de 40 de paso (POSE_PIE_PASO), hasta 5. En la moneda, "CARA" 70 y "CRUZ" 69 van a
//   +80 (paso 74.5). Por abajo, a 28 px de la batería (+142).
// - Puntos: la columna de las páginas (x = +148, de 144 a 152; las y, de
//   pagina_punto_y()). Con 6 dados (5 de 8 px, la píldora de 22 y 5 huecos de 6) mide
//   92 px, de -46 a +46: su esquina (152, 46) queda a ~159 px, 9 por dentro del anillo.
//   No tocan el pie (empieza en 67) ni el título.
// - Batería (vista_bateria, capa superior, solo la crítica): de +142 a +159, 9 px por dentro
//   del anillo.
// Opacidades: el pie y los puntos no elegidos, con text_opa y bg_opa; nunca
// lv_obj_set_style_opa() (dibuja el objeto en una capa aparte).
// Nada captura el dedo, así que el toque, la pulsación larga y el gesto llegan a la
// pantalla, donde escucha receptor_tactil, aunque empiecen encima del número o de la
// moneda. lv_label_create crea las etiquetas no clicables (en LVGL 9.6 el constructor
// de lv_label llama a lv_obj_set_clickable(obj, false)) y lv_image_create, las imágenes
// del dado y de la moneda (lv_image_constructor() hace lo mismo); los puntos, que salen de
// lv_obj_create (clicable), se hacen no clicables a mano. Por qué basta: al
// tocar, LVGL busca qué objeto hay debajo con lv_indev_search_obj() (indev/lv_indev.c,
// línea 612): mira los hijos del más alto al más bajo y, de cada uno, sus hijos; pero
// un objeto solo "se queda" el toque si pasa lv_obj_hit_test() (core/lv_obj_pos.c,
// línea 1236), que devuelve false si no es clicable. Si ninguna imagen ni etiqueta
// lo pasa, la búsqueda sigue hacia arriba y se lo queda la pantalla. Como el toque no
// llega a ningún hijo, LV_OBJ_FLAG_EVENT_BUBBLE y LV_OBJ_FLAG_GESTURE_BUBBLE (que
// pasan los eventos del hijo al padre) no entran en juego. El anillo, que como lv_arc
// nace clicable, ya sale no clicable de vista_anillo_crear().

#include "vista_tirada.h"

#include <lvgl.h>
#include "mesa.h"
#include "silueta_dado.h"
#include "vista_anillo.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuentes.h"
#include "vista_puntos.h"
#include "../recursos/dados/dados.h"
#include "../recursos/marca/marca.h"
#include "../recursos/moneda/moneda.h"

// Los fotogramas de cada dado, en el orden de TipoDado. Tantos como muescas cuenta
// pose_tirada, y el disco libre que mide el script no es menor que el que se usa para
// comprobar que el número cabe.
struct DadoFotogramas {
  const dado_fotograma_t *fotogramas;
  int cuantos;
};
static const DadoFotogramas s_dados[DADO_TIPOS] = {
    {dados_d4, DADOS_FOTOGRAMAS_D4},   {dados_d6, DADOS_FOTOGRAMAS_D6},
    {dados_d8, DADOS_FOTOGRAMAS_D8},   {dados_d10, DADOS_FOTOGRAMAS_D10},
    {dados_d12, DADOS_FOTOGRAMAS_D12}, {dados_d20, DADOS_FOTOGRAMAS_D20},
};
static_assert(DADOS_TIPOS == DADO_TIPOS, "un dado de recursos por TipoDado");
static_assert(DADOS_FOTOGRAMAS_D4 == POSE_DADO_MUESCAS[0] &&
                  DADOS_FOTOGRAMAS_D6 == POSE_DADO_MUESCAS[1] &&
                  DADOS_FOTOGRAMAS_D8 == POSE_DADO_MUESCAS[2] &&
                  DADOS_FOTOGRAMAS_D10 == POSE_DADO_MUESCAS[3] &&
                  DADOS_FOTOGRAMAS_D12 == POSE_DADO_MUESCAS[4] &&
                  DADOS_FOTOGRAMAS_D20 == POSE_DADO_MUESCAS[5],
              "un fotograma por muesca de pose_tirada");
static_assert(POSE_DADO_RADIO_LIBRE[0] <= DADOS_RADIO_LIBRE_D4 &&
                  POSE_DADO_RADIO_LIBRE[1] <= DADOS_RADIO_LIBRE_D6 &&
                  POSE_DADO_RADIO_LIBRE[2] <= DADOS_RADIO_LIBRE_D8 &&
                  POSE_DADO_RADIO_LIBRE[3] <= DADOS_RADIO_LIBRE_D10 &&
                  POSE_DADO_RADIO_LIBRE[4] <= DADOS_RADIO_LIBRE_D12 &&
                  POSE_DADO_RADIO_LIBRE[5] <= DADOS_RADIO_LIBRE_D20,
              "el número del dado se mide con un disco libre mayor que el real");
static_assert(MONEDA_NIVELES == POSE_MONEDA_NIVELES, "un nivel de la moneda por pose");

// El cometa (pose_tirada.h) da la vuelta entera al anillo, que aquí va cerrado.
static_assert(POSE_ANILLO_FIN == POSE_ANILLO_INICIO + 360,
              "el cometa de la moneda da la vuelta entera al anillo");

static constexpr int32_t VISTA_TIRADA_ANCHO_TITULO = 250;
static constexpr int32_t VISTA_TIRADA_DY_TITULO = -116;
static constexpr int32_t VISTA_TIRADA_ANCHO_RESULTADO = 120;
static constexpr int32_t VISTA_TIRADA_DY_DADO = -6;            // el eje del dado y el número
static constexpr int32_t VISTA_TIRADA_ANCHO_PIE = 300;
static constexpr int32_t VISTA_TIRADA_DY_PIE = 106;
static constexpr int32_t VISTA_TIRADA_TAM_MONEDA = 140;        // lado de las imágenes
static constexpr int32_t VISTA_TIRADA_DY_MONEDA = -10;
static constexpr int32_t VISTA_TIRADA_TRAZO = 3;               // el contorno de los dados pequeños
static constexpr int32_t VISTA_TIRADA_ANCHO_NUMERO = 60;       // la caja del número de cada uno
static constexpr int32_t VISTA_TIRADA_ANCHO_TOTAL = 120;
static constexpr int32_t VISTA_TIRADA_ANCHO_ULTIMA = 40;       // la caja de cada última (el paso)
// Las cuentas de arriba son para caras de este tamaño: si se regeneran con otro, avisa.
static_assert(MONEDA_LADO == VISTA_TIRADA_TAM_MONEDA,
              "las caras de la moneda deben medir VISTA_TIRADA_TAM_MONEDA");

// Crea una etiqueta de una sola línea, de ancho fijo y con el texto centrado (así no
// hay que recolocarla al cambiar el texto), alineada dy px respecto al centro. El alto
// fijo de una línea hace que LVGL corte con "..." en vez de partir en dos (en el
// resultado no pasa nunca: "20" mide 50 de 120). El color lo pone mostrar().
// s_colocar_numero() recoloca luego el número según el dado.
static lv_obj_t *s_crear_etiqueta(lv_obj_t *padre, const lv_font_t *fuente, int32_t ancho,
                                  int32_t dy) {
  lv_obj_t *etiqueta = lv_label_create(padre);
  if (etiqueta == nullptr) return nullptr;
  lv_obj_set_size(etiqueta, ancho, lv_font_get_line_height(fuente));
  lv_label_set_long_mode(etiqueta, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_text_align(etiqueta, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(etiqueta, fuente, 0);
  lv_obj_align(etiqueta, LV_ALIGN_CENTER, 0, dy);
  lv_label_set_text(etiqueta, "");
  return etiqueta;
}

// Coloca el número del dado d en el eje, apartado POSE_DADO_NUMERO_DY (el D10, 4 px más
// arriba), con la línea base POSE_DADO_EJE_SOBRE_BASE px por debajo de él. La etiqueta,
// del alto de una línea (h), se centra con y = centro - h / 2 + dy (lv_obj_pos.c: la
// mitad, redondeada hacia abajo) y su línea base va base_line px por encima de su fondo,
// así que queda a h - h / 2 - base_line por debajo de donde se alinea: con la 40 de hoy,
// 45 - 22 - 8 = 15, y se sube 15 - 14 = 1 px. Con la integrada (44) salía 0: el número
// queda en los mismos píxeles que antes del paso 33.
static void s_colocar_numero(lv_obj_t *etiqueta, TipoDado d) {
  const lv_font_t *fuente = lv_obj_get_style_text_font(etiqueta, LV_PART_MAIN);
  const int32_t alto = lv_font_get_line_height(fuente);
  const int32_t base_bajo_alineacion = alto - alto / 2 - fuente->base_line;
  lv_obj_align(etiqueta, LV_ALIGN_CENTER, 0,
               VISTA_TIRADA_DY_DADO + POSE_DADO_NUMERO_DY[dado_indice(d)] +
                   POSE_DADO_EJE_SOBRE_BASE - base_bajo_alineacion);
}

// Crea la moneda: una lv_image de 140×140 (el tamaño de la cara entera) con la cara,
// todavía oculta. Es A8 (solo alfa): se pinta como máscara con el color de
// image_recolor, que pone mostrar(). La rama del dibujo por software para A8
// (lv_draw_sw_img.c) toma ese color sin mirar image_recolor_opa; se pone igual a COVER,
// como los iconos. Los niveles estrechados son más pequeños que el objeto: se centran
// dentro (inner align CENTER; con anchos y altos pares, sin medio píxel de error).
// lv_image nace no clicable (lv_image_constructor() lo hace), así que no se queda el
// toque que empiece encima: llega a la pantalla.
static lv_obj_t *s_crear_moneda(lv_obj_t *pantalla) {
  lv_obj_t *moneda = lv_image_create(pantalla);
  if (moneda == nullptr) return nullptr;
  lv_image_set_src(moneda, &imagen_moneda_cara);
  lv_obj_set_size(moneda, VISTA_TIRADA_TAM_MONEDA, VISTA_TIRADA_TAM_MONEDA);
  lv_image_set_inner_align(moneda, LV_IMAGE_ALIGN_CENTER);
  lv_obj_set_style_image_recolor_opa(moneda, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(moneda, false);
  lv_obj_align(moneda, LV_ALIGN_CENTER, 0, VISTA_TIRADA_DY_MONEDA);
  lv_obj_set_hidden(moneda, true);
  return moneda;
}

// La imagen de la cara c de la moneda, en el nivel n (0 = entera).
static const lv_image_dsc_t *s_imagen_moneda(LadoMoneda c, int n) {
  if (n < 0 || n >= MONEDA_NIVELES) n = 0;
  return c == LadoMoneda::Cruz ? imagen_moneda_cruz_niveles[n] : imagen_moneda_cara_niveles[n];
}

// Crea el dado: una lv_image del tamaño de su imagen (cambia con cada fotograma), A8
// como la moneda y con el color de image_recolor, todavía oculta. Sin imagen hasta el
// primer mostrar_pose().
static lv_obj_t *s_crear_dado(lv_obj_t *pantalla) {
  lv_obj_t *dado = lv_image_create(pantalla);
  if (dado == nullptr) return nullptr;
  lv_obj_set_style_image_recolor_opa(dado, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(dado, false);
  lv_obj_set_hidden(dado, true);
  return dado;
}

// Los puntos de los contornos (lv_line guarda el puntero): uno por dado.
static lv_point_precise_t s_puntos_dados[DADOS_MAX][SILUETA_PUNTOS_MAX];

// Una lv_line sin estilos, no clicable, con las puntas redondas, oculta (como vista_arrastre).
static lv_obj_t *s_crear_contorno(lv_obj_t *pantalla) {
  lv_obj_t *l = lv_line_create(pantalla);
  if (l == nullptr) return nullptr;
  lv_obj_remove_style_all(l);
  lv_obj_set_clickable(l, false);
  lv_obj_set_scrollable(l, false);
  lv_obj_set_style_line_width(l, VISTA_TIRADA_TRAZO, 0);
  lv_obj_set_style_line_rounded(l, true, 0);
  lv_obj_set_style_line_opa(l, LV_OPA_COVER, 0);
  lv_obj_set_hidden(l, true);
  return l;
}

// Una ficha de la moneda: un círculo de r POSE_FICHA_R (sin fondo del tema), no clicable y
// oculto. Su relleno y su borde los pone s_pintar_ficha().
static lv_obj_t *s_crear_ficha(lv_obj_t *pantalla) {
  lv_obj_t *f = lv_obj_create(pantalla);
  if (f == nullptr) return nullptr;
  lv_obj_remove_style_all(f);
  lv_obj_set_size(f, 2 * POSE_FICHA_R, 2 * POSE_FICHA_R);
  lv_obj_set_style_radius(f, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(f, 2, 0);
  lv_obj_set_clickable(f, false);
  lv_obj_set_scrollable(f, false);
  lv_obj_set_hidden(f, true);
  return f;
}

// La fuente de la talla (20, 24 o 32) del número de un dado pequeño.
static const lv_font_t *s_fuente_talla(int talla) {
  switch (talla) {
    case 20: return &montserrat_texto_20;
    case 32: return &montserrat_texto_32;
    default: return &montserrat_texto_24;
  }
}

// Pone la silueta del dado d en su puesto, en la muesca m: los puntos, en el rectángulo justo de
// ellos (así, al girar, LVGL solo repinta esa caja).
static void s_poner_silueta(lv_obj_t *linea, lv_point_precise_t *dst, TipoDado d,
                            const PuestoDado &puesto, int muesca) {
  PuntoSilueta p[SILUETA_PUNTOS_MAX];
  const int n = silueta_dado(d, puesto.radio, muesca, p);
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
  lv_obj_set_pos(linea, MESA_MEDIO_LADO + puesto.x + x1, MESA_MEDIO_LADO + POSE_DADOS_Y + y1);
  lv_obj_set_size(linea, x2 > x1 ? x2 - x1 : 1, y2 > y1 ? y2 - y1 : 1);
  lv_line_set_points(linea, dst, n);
}

// Pinta una ficha: llena (CARA) o hueca (CRUZ), en el color y con la opacidad opa.
static void s_pintar_ficha(lv_obj_t *ficha, bool llena, lv_color_t color, lv_opa_t opa) {
  lv_obj_set_style_border_color(ficha, color, 0);
  lv_obj_set_style_border_opa(ficha, opa, 0);
  lv_obj_set_style_bg_color(ficha, color, 0);
  lv_obj_set_style_bg_opa(ficha, llena ? opa : static_cast<lv_opa_t>(LV_OPA_TRANSP), 0);
}

bool VistaTirada::iniciar() {
  // Pantalla propia, como la de la partida y la del menú (vista_comun.h): sin scroll,
  // para que lleguen los deslizamientos (que cambian de dado, como la rueda). El color
  // del fondo lo pone mostrar().
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;
  lv_obj_t *pantalla = pantalla_;

  // Primero el anillo (debajo de todo); su color lo pone mostrar(). Su indicador es el
  // cometa de la moneda: transparente hasta que mostrar_pose() lo enseñe.
  anillo_ = vista_anillo_crear(pantalla);
  if (anillo_ == nullptr) return false;
  // Cerrado: sin batería (salvo la crítica, que cabe dentro) no hay hueco que dejar abajo.
  lv_arc_set_bg_angles(anillo_, 0, 360);
  vista_anillo_preparar_cometa(anillo_);
  // Marca de agua sutil detrás del dado y la moneda (A8 con alfa ya atenuado en origen).
  marca_agua_ = lv_image_create(pantalla);
  if (marca_agua_ == nullptr) return false;
  lv_image_set_src(marca_agua_, &imagen_marca_agua);
  lv_obj_set_style_image_recolor_opa(marca_agua_, LV_OPA_COVER, 0);
  lv_obj_set_clickable(marca_agua_, false);
  lv_obj_set_scrollable(marca_agua_, false);
  lv_obj_align(marca_agua_, LV_ALIGN_CENTER, 0, VISTA_TIRADA_DY_DADO);
  // El dado, antes que el número: así queda debajo de él.
  dado_ = s_crear_dado(pantalla);
  if (dado_ == nullptr) return false;
  // Los contornos de los dados pequeños, también debajo de sus números.
  for (lv_obj_t *&linea : lineas_) {
    linea = s_crear_contorno(pantalla);
    if (linea == nullptr) return false;
  }

  titulo_ = s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_TIRADA_ANCHO_TITULO,
                             VISTA_TIRADA_DY_TITULO);
  resultado_ = s_crear_etiqueta(pantalla, &montserrat_texto_40, VISTA_TIRADA_ANCHO_RESULTADO,
                                VISTA_TIRADA_DY_DADO);
  pie_ = s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_TIRADA_ANCHO_PIE,
                          VISTA_TIRADA_DY_PIE);
  if (titulo_ == nullptr || resultado_ == nullptr || pie_ == nullptr) return false;
  // Los números de los dados pequeños (la talla y el sitio los pone mostrar()), el total y las
  // últimas del pie, todo oculto.
  for (lv_obj_t *&numero : numeros_) {
    numero = s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_TIRADA_ANCHO_NUMERO, 0);
    if (numero == nullptr) return false;
    lv_obj_set_hidden(numero, true);
  }
  total_ = s_crear_etiqueta(pantalla, &montserrat_mesa_58, VISTA_TIRADA_ANCHO_TOTAL,
                            POSE_TOTAL_Y);
  total_rotulo_ = s_crear_etiqueta(pantalla, &montserrat_texto_14, VISTA_TIRADA_ANCHO_TOTAL,
                                   POSE_TOTAL_ROTULO_Y);
  if (total_ == nullptr || total_rotulo_ == nullptr) return false;
  lv_obj_set_hidden(total_, true);
  lv_obj_set_hidden(total_rotulo_, true);
  for (lv_obj_t *&ultima : ultimas_) {
    ultima = s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_TIRADA_ANCHO_ULTIMA,
                              POSE_PIE_Y);
    if (ultima == nullptr) return false;
    lv_obj_set_hidden(ultima, true);
  }
  moneda_ = s_crear_moneda(pantalla);
  if (moneda_ == nullptr) return false;
  for (lv_obj_t *&ficha : fichas_) {
    ficha = s_crear_ficha(pantalla);
    if (ficha == nullptr) return false;
  }
  // Los puntos: los de vista_puntos (no clicables, sin estilos del tema y ocultos); su
  // tamaño, sitio y color los pone vista_puntos_columna().
  for (lv_obj_t *&punto : puntos_) {
    punto = vista_puntos_crear(pantalla);
    if (punto == nullptr) return false;
  }
  pintado_ = false;
  return true;
}

void VistaTirada::cargar() {
  if (pantalla_ == nullptr) return;
  // Sin animación, como las vistas de la partida. Si ya es la que se ve, LVGL no hace nada.
  lv_screen_load(pantalla_);
}

void VistaTirada::mostrar(const TextosTirada &t, const Tema &tema) {
  // El último punto que crea iniciar(): si existe, existen todos.
  if (puntos_[DADO_TIPOS - 1] == nullptr) return;
  // Al pasar de dado a moneda (o al revés) lo de antes no sirve para comparar: lo que
  // hay en mostrados_ es del otro modo. Se repinta todo, como la primera vez (y con
  // otro tema).
  const bool todo = !pintado_ || t.es_moneda != mostrados_.es_moneda || tema_ != &tema;
  // Con otro dado o cuántos a la vez (paso 74.4) cambia la forma: qué objetos se ven y dónde
  // van; los colores, no.
  const bool varios = !t.es_moneda && t.cuantos > 1;
  const bool otra_forma = todo || t.cuantos != mostrados_.cuantos || t.dado != mostrados_.dado;
  const ColoresSeccion seccion = tema_seccion(tema, SeccionMenu::Herramientas);
  const lv_color_t acento = vista_color(seccion.acento);
  const lv_color_t blanco = vista_color(tema.texto);
  if (todo) {
    lv_obj_set_hidden(moneda_, !t.es_moneda);
    // Lo que no cambia con la tirada: el fondo, el anillo, el título y el pie.
    lv_obj_set_style_bg_color(pantalla_, vista_color(seccion.fondo), 0);
    lv_obj_set_style_image_recolor(marca_agua_, blanco, 0);
    lv_obj_set_style_arc_color(anillo_, acento, LV_PART_MAIN);
    // El cometa, en blanco y oculto hasta que mostrar_pose() lo enseñe.
    lv_obj_set_style_arc_color(anillo_, blanco, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(anillo_, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(titulo_, acento, 0);
    lv_obj_set_style_text_color(pie_, blanco, 0);
    // El total y su rótulo, en blanco (el rótulo, a opa_secundario) y las últimas del pie, en
    // blanco (la última, opaca: la pone la actualización de más abajo).
    lv_obj_set_style_text_color(total_, blanco, 0);
    lv_obj_set_style_text_color(total_rotulo_, blanco, 0);
    lv_obj_set_style_text_opa(total_rotulo_, tema.opa_secundario, 0);
    for (lv_obj_t *ultima : ultimas_) lv_obj_set_style_text_color(ultima, blanco, 0);
    for (int i = 0; i < DADOS_MAX; i++) {
      lv_obj_set_style_line_color(lineas_[i], acento, 0);
      lv_obj_set_style_text_color(numeros_[i], acento, 0);
    }
    // La pose se vuelve a pintar entera en el próximo mostrar_pose().
    pose_pintada_ = false;
  }
  if (otra_forma) {
    // En DADO, con 1 la silueta grande y su número; con varios, un contorno y un número por
    // dado y el total; en MONEDA, solo ella y su lado (que sube) y las fichas.
    lv_obj_set_hidden(resultado_, t.es_moneda || varios);
    lv_obj_set_hidden(dado_, t.es_moneda || varios);
    lv_obj_set_hidden(total_, !varios);
    lv_obj_set_hidden(total_rotulo_, !varios);
    for (int i = 0; i < DADOS_MAX; i++) {
      const bool visible = varios && i < t.cuantos;
      lv_obj_set_hidden(lineas_[i], !visible);
      lv_obj_set_hidden(numeros_[i], !visible);
      if (!visible) continue;
      const PuestoDado puesto = pose_dado_puesto(t.dado, t.cuantos, i);
      lv_obj_set_style_text_font(numeros_[i], s_fuente_talla(puesto.talla), 0);
      lv_obj_set_height(numeros_[i], lv_font_get_line_height(s_fuente_talla(puesto.talla)));
      lv_obj_align(numeros_[i], LV_ALIGN_CENTER, puesto.x,
                   POSE_DADOS_Y + pose_numero_dy(puesto.talla));
    }
    // El lado de la moneda sube bajo ella (+80); el pie del dado, donde siempre (+106).
    lv_obj_align(pie_, LV_ALIGN_CENTER, 0, t.es_moneda ? POSE_MONEDA_LADO_Y : VISTA_TIRADA_DY_PIE);
    // Los contornos se recalculan en el próximo mostrar_pose().
    pose_pintada_ = false;
  }
  vista_poner_texto(titulo_, t.titulo, mostrados_.titulo, todo);
  // Siempre en el acento: sin tirar, mientras gira y con el resultado (t.hay_resultado
  // ya no decide el color). Solo al repintarlo todo (otro modo u otro tema): cambiar un
  // estilo también marca el objeto para repintar.
  const bool cambia_color = todo;
  if (t.es_moneda) {
    // La cara la pone mostrar_pose(): mientras gira cambia a mitad de cada fotograma.
    // t.resultado ("CARA" o "CRUZ") no se pinta en el centro: lo dice la cara (y el pie,
    // al acabar).
    if (cambia_color) lv_obj_set_style_image_recolor(moneda_, acento, 0);
  } else {
    // La silueta la pone mostrar_pose(): cambia con cada muesca del giro. El sitio del
    // número, solo al cambiar de dado (o al repintarlo todo).
    if (todo || t.dado != mostrados_.dado) s_colocar_numero(resultado_, t.dado);
    vista_poner_texto(resultado_, t.resultado, mostrados_.resultado, todo);
    if (cambia_color) {
      lv_obj_set_style_text_color(resultado_, acento, 0);
      lv_obj_set_style_image_recolor(dado_, acento, 0);
    }
    if (varios) {
      for (int i = 0; i < t.cuantos; i++) {
        vista_poner_texto(numeros_[i], t.valores[i], mostrados_.valores[i], otra_forma);
      }
      // Con otra forma, también: al volver de uno solo no se tocaron mientras estaban ocultos.
      vista_poner_texto(total_, t.total, mostrados_.total, otra_forma);
      vista_poner_texto(total_rotulo_, t.rotulo_total, mostrados_.rotulo_total, otra_forma);
    }
  }
  vista_poner_texto(pie_, t.pie, mostrados_.pie, todo);
  // El lado de la moneda ya salido (que ahora es lo que se lee bajo ella), opaco; el aviso, a
  // opa_secundario como siempre.
  const bool pie_opaco = t.es_moneda && t.hay_resultado;
  if (todo || pie_opaco != (mostrados_.es_moneda && mostrados_.hay_resultado)) {
    lv_obj_set_style_text_opa(pie_, pie_opaco ? static_cast<lv_opa_t>(LV_OPA_COVER)
                                              : tema.opa_secundario, 0);
  }
  // Las últimas del dado (el total de cada tirada ya vista): la última, opaca; las demás, cada
  // vez más apagadas (pose_ultima_opa). Se recolocan al cambiar cuántas hay (la fila va centrada).
  const int n_ultimas = t.es_moneda ? 0 : t.n_ultimas;
  const int n_antes = (!todo && !mostrados_.es_moneda) ? mostrados_.n_ultimas : 0;
  for (int k = 0; k < ULTIMAS_DADO; k++) {
    lv_obj_t *ultima = ultimas_[k];
    if (k >= n_ultimas) {
      if (todo || k < n_antes) lv_obj_set_hidden(ultima, true);
      continue;
    }
    const bool nueva = todo || k >= n_antes || n_ultimas != n_antes;
    if (nueva) {
      lv_obj_set_hidden(ultima, false);
      lv_obj_align(ultima, LV_ALIGN_CENTER, pose_pie_x(n_ultimas, k), POSE_PIE_Y);
      lv_obj_set_style_text_opa(ultima, static_cast<lv_opa_t>(pose_ultima_opa(n_ultimas, k)), 0);
    }
    vista_poner_texto(ultima, t.ultimas[k], mostrados_.ultimas[k], nueva);
  }
  // Las fichas de la moneda: llenas las CARA, huecas las CRUZ; la última, opaca, y las de antes, cada
  // vez más apagadas.
  const int n_monedas = t.es_moneda ? t.n_monedas : 0;
  const int m_antes = (!todo && mostrados_.es_moneda) ? mostrados_.n_monedas : 0;
  for (int k = 0; k < ULTIMAS_MAX; k++) {
    lv_obj_t *ficha = fichas_[k];
    if (k >= n_monedas) {
      if (todo || k < m_antes) lv_obj_set_hidden(ficha, true);
      continue;
    }
    if (todo || n_monedas != m_antes || t.monedas != mostrados_.monedas) {
      lv_obj_set_hidden(ficha, false);
      lv_obj_align(ficha, LV_ALIGN_CENTER, pose_ficha_x(n_monedas, k), POSE_FICHAS_Y);
      s_pintar_ficha(ficha, ((t.monedas >> k) & 1) != 0, acento,
                     static_cast<lv_opa_t>(pose_ultima_opa(n_monedas, k)));
    }
  }
  // La columna de todas las pantallas, en el color del texto. La moneda trae opciones
  // 1: vista_puntos_columna oculta entonces toda la columna.
  if (todo || t.opciones != mostrados_.opciones || t.seleccion != mostrados_.seleccion) {
    vista_puntos_columna(puntos_, DADO_TIPOS, t.opciones, t.seleccion, blanco,
                         tema.opa_punto_inactivo);
  }
  mostrados_ = t;
  tema_ = &tema;
  pintado_ = true;
}

void VistaTirada::mostrar_pose(const PoseTirada &p, const Tema &tema) {
  if (moneda_ == nullptr || dado_ == nullptr || anillo_ == nullptr || !pintado_) return;
  const bool todo = !pose_pintada_;
  // Campo a campo y solo si cambia: cada llamada a LVGL marca el objeto para repintar.
  if (mostrados_.es_moneda) {
    // Girarla es cambiar de imagen: la cara y el nivel (lo estrecha que se ve) de la
    // pose. LVGL la dibuja tal cual, sin transformarla.
    if (todo || p.moneda_cara != pose_.moneda_cara || p.moneda_nivel != pose_.moneda_nivel) {
      lv_image_set_src(moneda_, s_imagen_moneda(p.moneda_cara, p.moneda_nivel));
    }
    if (todo || p.moneda_dy != pose_.moneda_dy) {
      lv_obj_align(moneda_, LV_ALIGN_CENTER, 0, VISTA_TIRADA_DY_MONEDA + p.moneda_dy);
    }
  } else if (mostrados_.cuantos > 1) {
    // Varios dados (paso 74.4): los contornos, en la muesca de la pose (los puntos se
    // recalculan; LVGL repinta solo las cajas). El mismo giro para todos.
    if (todo || p.dado_muesca != pose_.dado_muesca || mostrados_.dado != dado_pintado_) {
      for (int i = 0; i < mostrados_.cuantos; i++) {
        s_poner_silueta(lineas_[i], s_puntos_dados[i], mostrados_.dado,
                        pose_dado_puesto(mostrados_.dado, mostrados_.cuantos, i),
                        p.dado_muesca);
      }
      dado_pintado_ = mostrados_.dado;
    }
  } else if (todo || p.dado_muesca != pose_.dado_muesca || mostrados_.dado != dado_pintado_) {
    // El fotograma de la muesca (o el del otro dado, si se ha cambiado con la rueda),
    // con su centro en el sitio que dice la tabla. lv_image_set_src() cambia el tamaño
    // del objeto al de la imagen; LVGL repinta la caja vieja y la nueva.
    const DadoFotogramas &d = s_dados[dado_indice(mostrados_.dado)];
    const dado_fotograma_t &f = d.fotogramas[p.dado_muesca % d.cuantos];
    lv_image_set_src(dado_, f.imagen);
    lv_obj_align(dado_, LV_ALIGN_CENTER, f.dx, VISTA_TIRADA_DY_DADO + f.dy);
    dado_pintado_ = mostrados_.dado;
  }
  // El cometa: el indicador del anillo. Primero los ángulos y luego la opacidad, para
  // que al aparecer ya esté en su sitio. Mientras avanza, LVGL solo repinta el trozo
  // que cambia (los saltos son de pocos grados, ver pose_tirada); lv_arc_set_angles()
  // repinta el anillo entero si un extremo salta más de 180°, y cambiar arc_opa o
  // arc_color también lo repinta entero. En cada lanzamiento son tres repintados
  // completos del anillo: al aparecer el cometa, al acabar (se va el cometa y llega el
  // destello) y al acabar el remate (se va el destello).
  if (p.cometa_visible &&
      (todo || p.cometa_inicio != pose_.cometa_inicio || p.cometa_fin != pose_.cometa_fin)) {
    lv_arc_set_angles(anillo_, p.cometa_inicio, p.cometa_fin);
  }
  if (todo || p.cometa_visible != pose_.cometa_visible) {
    lv_obj_set_style_arc_opa(anillo_, p.cometa_visible ? LV_OPA_COVER : LV_OPA_TRANSP,
                             LV_PART_INDICATOR);
  }
  // El destello: el anillo entero en blanco durante el remate; luego, otra vez el acento.
  if (todo || p.destello != pose_.destello) {
    const ColoresSeccion seccion = tema_seccion(tema, SeccionMenu::Herramientas);
    lv_obj_set_style_arc_color(anillo_, vista_color(p.destello ? tema.texto : seccion.acento),
                               LV_PART_MAIN);
  }
  pose_ = p;
  pose_pintada_ = true;
}
