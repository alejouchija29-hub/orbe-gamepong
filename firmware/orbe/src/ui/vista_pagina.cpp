// vista_pagina.cpp — Una página de menú a pantalla completa: fondo de la sección, anillo
// abierto abajo en su acento, icono, rótulo, detalle y la columna de puntos. Los colores
// los da pagina_colores(): los de la sección o, en el fin de la partida con un ganador,
// los de ese jugador.
// Medidas (pantalla de 360×360, círculo visible de radio 180, centro en (180, 180); las
// y son desde arriba). Los anchos de los textos están en pagina_menu.h.
// - Anillo: el de vista_anillo_crear(), de r = 168 a 174, de 120° a 60°: 300° con un
//   hueco de 60° centrado abajo, para la batería (ver vista_anillo.cpp).
// - Tramo que gira (CAMBIANDO, paso 53.2): un vista_anillo_tramo_crear() del mismo trazo,
//   encima del anillo, de PAGINA_GIRO_TRAMO grados en el color del texto; pasa también
//   por el hueco de abajo, de r = 168 a 174, por fuera de la batería (hasta +159).
// - Icono: imagen A8 de 96×96, centrada en x, de y = 64 a 160 (de -116 a -20 desde el
//   centro). Su esquina más lejana, (48, -116), queda a ~126 px del centro.
// - Rótulo (Montserrat 32, línea de 35 px): de y = 190 a 225 (+10 a +45), 280 de ancho
//   (de -140 a +140, a 4 px del punto activo). Esquina (140, 45): a ~147 px. El nombre de un
//   scroll o el motivo de un fallo que no caben (Scrolls, fases 4 y 5, PaginaMenu::talla_rotulo)
//   van en la 24, la 20 o la 14, bajados con pad_top para que su línea quede centrada en la de la
//   32.
// - Detalle (Montserrat 24, línea de 27 px): de y = 232 a 259 (+52 a +79), 280 de ancho.
//   Esquina (140, 79): a ~161 px, 7 px por dentro del anillo.
// - Segunda línea del detalle (solo SIN JUEGOS, paso 48.6; Montserrat 24), justo debajo
//   de la primera. Con ella toda la página (icono, rótulo y las dos líneas) sube
//   PAGINA_DOS_LINEAS_SUBIR (16) px: de y = 243 a 270 (+63 a +90). El porqué, en
//   pagina_menu.h.
// - Valor (Montserrat 40, línea de 45 px), en vez del detalle cuando la página es de un
//   ajuste: de y = 229 a 274 (+49 a +94), 280 de ancho. Su línea base, 8 px por encima
//   del fondo, en y = 266 (+86). Hasta el paso 33 era la integrada, con una línea de 44 y
//   la misma base, de 230 a 274: la nueva (montserrat_texto_40, con las mayúsculas con
//   tilde) sube 1 px para que el texto quede en el mismo píxel. La caja llega a la esquina
//   (140, 94), a ~169 px, que ya pisaría el anillo, pero el texto va centrado y el más
//   ancho, "NUNCA", mide 155 (ver pagina_menu.h): su tinta acaba en (78, 94), a ~122 px.
//   Por abajo queda a 48 px de la batería (+142).
// - Nombre de un juego (JUEGO y GUARDADO, pasos 48.7 y 48.8; Montserrat 24), en vez del
//   detalle: en su mismo sitio (+52 a +79), pero en el acento y opaco, como un valor.
//   Su etiqueta mide PAGINA_NOMBRE_ANCHO (250, paso 53.2): uno más ancho (10 "W" miden
//   270) se corta con "...".
// - Pregunta (la de FORMATO › JUEGO, paso 53.2): sube como SIN JUEGOS
//   (PAGINA_DOS_LINEAS_SUBIR) y, bajo el rótulo, el nombre (Montserrat 24, opaco, en el
//   color del texto, en PAGINA_NOMBRE_ANCHO como el de JUEGO) de +32 a +59, la
//   respuesta en valor_ (CAMBIAR, BORRAR o VOLVER, en el acento) de +64
//   a +109 y el aviso (Montserrat 14, semitransparente) de +112 a +128: las medidas, en
//   pagina_menu.h (PAGINA_PREGUNTA_*).
//   La confirmación del borrado (paso 53.2) es otra Pregunta: rótulo "BORRAR" y, de
//   respuesta, "¿NO?" o "¿SÍ?".
// - La pregunta de Bluetooth (paso 77, rediseño «C2», DetallePagina::Conectar): sube como una
//   Pregunta y, bajo el rótulo, cuatro etiquetas propias (conectar_*), en su sitio fijo (no las
//   mueve colocar()): el subtítulo (Montserrat 20, semitransparente) de +30 a +53, TOCA PARA (20,
//   opaco) de +56 a +79, la acción (Montserrat 32, en el acento) de +74 a +109 y MANTÉN: NO (20,
//   semitransparente) de +110 a +133. Las medidas y el porqué, en pagina_menu.h
//   (PAGINA_CONECTAR_*).
//   El anillo hace de plazo: su fondo (MAIN) en el acento atenuado (el de una flecha en el tope:
//   el acento mezclado con el fondo a la opacidad de los puntos inactivos) y encima, en el
//   indicador del propio lv_arc (vista_anillo_preparar_cometa(): mismo grosor y radio, puntas
//   redondas), lo que queda del plazo en el acento, de 60° hacia atrás (pagina_plazo_grados()).
//   Lo mueve plazo() desde loop(), y solo al cambiar de grado. Con otra página, el indicador
//   vuelve a transparente y el fondo al acento: el anillo de siempre.
//   IMPRIMIENDO (Scrolls, fases 4 y 5, PaginaMenu::progreso) usa lo mismo al revés: lo hecho, en el
//   acento, desde el principio del anillo (120°) hacia la derecha; el resto, atenuado. Lo pone
//   mostrar() al cambiar de grado (el gestor solo pide repintar entonces).
// - Barra de niveles (el BRILLO), en vez del valor: hasta 5 segmentos en píldora de
//   36×12 con 6 de hueco, centrados en x y en y = 253 (+73), en medio del hueco del
//   valor (el de la integrada, de 230 a 274): de 247 a 259, 204 px de ancho con 5. Las
//   medidas y el porqué están en pagina_menu.h; las x las calcula pagina_segmento_x()
//   (probada en el PC).
//   Llenos, en el acento y opacos; vacíos, en el color del texto con la opacidad de los
//   puntos inactivos (blanco al 28 %, el "blanco al 22 %" de los bocetos con el valor
//   que ya usa el tema): así un segmento vacío se lee como un hueco, igual que un punto
//   no elegido. En el acento atenuado se confundiría con el fondo, que es ese mismo tono
//   muy oscuro, y la diferencia entre lleno y vacío sería solo de intensidad.
// - Círculos de COLORES (paso 32), en vez del valor: uno por jugador de radio 21 con un
//   borde de 3, centrados en y = 248 (+68), de +47 a +89; con 4, de -99 a +99 en x
//   (pagina_circulo_x). Cada uno en el fondo de su color, con el borde y "Jn"
//   (Montserrat 14, centrado; el texto lo da la página, en su idioma: "J1" o "P1") en su
//   acento (colores_circulo()).
// - Ficha del jugador (paso 64, la página de cada jugador de FORMATO › JUGADORES), en vez del
//   icono: un círculo de PAGINA_FICHA_R (40) de radio, centrado en el hueco del icono (de 72 a
//   152 en y), relleno en el acento, con la inicial o "Jn" (la 40) en el color del fondo.
// - Fila de la paleta (COLOR de cada jugador), debajo del valor: 8 puntos cada 20 px en y = 286
//   (+106), de -70 a +70 los centros; radio 6, 8 con borde de 2 el actual y 4 los que
//   llevan otros jugadores (pagina_paleta_r(), colores_paleta()). Acaba en +114, a 7 px
//   de la batería. Las medidas y el porqué, en pagina_menu.h.
// - La recreativa (paso 62, DetallePagina::Casillas), en vez del valor: 7 etiquetas de la
//   Montserrat 32 de PAGINA_CASILLA_PASO (38) px de ancho, centradas en pagina_casilla_x()
//   (de -133 a +133), de +50 a +85; cada una con su letra en el acento o, vacía, "_" en el
//   color del texto con la opacidad de los puntos inactivos. Bajo la activa, una barra de
//   26×4 en el color del texto, centrada en +89. Debajo, OK (Montserrat 24, de +96 a +123): en
//   el acento si es la activa y, si no, en el color del texto, semitransparente. El aviso
//   REPETIDO (Montserrat 14), en aviso_, de +124 a +140, por encima de la batería (+142).
//   Las medidas, en pagina_menu.h.
// - Con un valor (BLUETOOTH, paso 77), en esos mismos sitios: el pie (PaginaMenu::pie, el nombre
//   "ORBE-XXXX", Montserrat 24) en la etiqueta de OK, de +96 a +123, y el aviso (CONECTADA,
//   Montserrat 14) en aviso_, de +124 a +140. Fijos: no saltan al pasar de SÍ a NO.
// - Flechas ‹ › del valor (paso 53.5): dos lv_line de tres puntos (un ángulo) en una caja
//   de PAGINA_RUEDA_FONDO × PAGINA_RUEDA_ALTO (10×20), con un trazo de 4 y las puntas
//   redondas, centradas en x = ±pagina_rueda_x(): a 16 px del texto (o de la barra), que
//   mide s_flechas_x(), y como mucho en ±134; en y, en la del detalle
//   (pagina_rueda_y(): +72 con un valor, +66 con un nombre, +73 con la barra), en el
//   acento; la del tope, opaca, en el acento ya mezclado con el fondo a la opacidad de los
//   puntos inactivos (pagina_colores_flechas()). Las medidas y el porqué,
//   en pagina_menu.h.
// - Pista "gira el borde" (paso 53.7, en las páginas con flechas; siempre desde el 60.1): un
//   vista_anillo_tramo_crear() de PAGINA_PISTA_TRAZO (3) px, de 2 × 145,5 = 291 de lado
//   (el centro del trazo en r = 144), de 260° a 280° (arriba), con las puntas redondas, y
//   dos lv_line de tres puntos (pagina_pista_punta()) en sus extremos; opacos, en el
//   acento ya mezclado con el fondo a la opacidad de lo secundario. Las medidas y el porqué, en pagina_menu.h.
// - Puntos: columna centrada en x = +148 (de 144 a 152) y en y = 0; con 8 opciones mide
//   120 px (de -60 a +60): su esquina (152, 60) queda a ~163 px, 5 px por dentro del
//   anillo. Las y de cada punto las calcula pagina_punto_y() (probada en el PC).
// - Batería (vista_bateria, en la capa superior, sin fondo): va de y = +142 a +159 y
//   mide como mucho 80 de ancho (de -40 a +40). Cae en el hueco del anillo sin tocarlo
//   (las cuentas, en vista_anillo.cpp).
// Si un texto no cabe en su etiqueta, LVGL lo corta con "..." (LV_LABEL_LONG_MODE_DOTS).
//
// Toques: aquí nada es clicable, para que todo lo que haga el dedo llegue a la pantalla,
// donde escucha receptor_tactil. lv_indev_search_obj() se queda con el objeto más alto
// que pase lv_obj_hit_test(), y este da false con los no clicables: entonces sigue hasta
// la pantalla. Las etiquetas y la imagen nacen no clicables (lv_label.c y lv_image.c lo
// hacen en su constructor), pero lv_arc no: vista_anillo_crear() se lo quita (ver
// vista_anillo.cpp). Los puntos los crea vista_puntos_crear(), ya no clicables, y los
// segmentos de la barra, s_crear_segmento(), igual: lv_obj_create() los crea clicables
// y la barra está justo donde cae el dedo al tocar para salir. Los círculos de COLORES y
// los puntos de la paleta (s_crear_circulo()), lo mismo.
//
// Color del icono: en una imagen A8 (solo alfa) el dibujo por software
// (lv_draw_sw_img.c, rama "cf == LV_COLOR_FORMAT_A8") usa el alfa como máscara y pinta
// con draw_dsc->recolor, que sale del estilo image_recolor. Esa rama no mira
// image_recolor_opa, y la de las imágenes escaladas o giradas (transform_and_recolor(),
// la de la moneda que gira en vista_tirada) tampoco: con A8 también toma el color tal
// cual. Se pone igual a COVER (como dice iconos.h) por si un día cambia el formato.
// Las banderas de IDIOMA (paso 34) no son máscaras: van en color (RGB565A8, con sus
// colores dentro: la excepción a "los colores solo en ui/tema", src/recursos/banderas), y
// se pintan sin teñir. Por eso image_recolor_opa va según el formato de cada dibujo
// (s_recolor_opa()): COVER con A8, TRANSP con las demás. Como son más pequeñas (88 px),
// se centran en el hueco del icono (VISTA_PAGINA_ICONO_LADO).
//
// Opacidades: nunca lv_obj_set_style_opa() (con opa < 255 LVGL dibuja el objeto en una
// capa aparte, que gasta memoria y tiempo); bg_opa, text_opa y arc_opa van en el propio
// dibujo.

#include "vista_pagina.h"

#include <lvgl.h>
#include <string.h>
#include "../recursos/banderas/banderas.h"
#include "../recursos/iconos/iconos.h"
#include "../recursos/marca/marca.h"
#include "../recursos/radial/radial_iconos.h"
#include "vista_anillo.h"
#include "vista_color.h"
#include "vista_comun.h"
#include "vista_fuentes.h"
#include "vista_puntos.h"
#include "mesa.h"   // MESA_BATERIA_ARRIBA

static constexpr int32_t VISTA_PAGINA_ICONO_Y = 64;         // borde de arriba del icono
static constexpr int32_t VISTA_PAGINA_ICONO_LADO = 96;      // el hueco del icono
static_assert(BANDERA_LADO <= VISTA_PAGINA_ICONO_LADO, "la bandera no cabe en el icono");
static constexpr int32_t VISTA_PAGINA_ANCHO_TEXTO = 280;
static constexpr int32_t VISTA_PAGINA_ROTULO_Y = 190;
static constexpr int32_t VISTA_PAGINA_DETALLE_Y = 232;
// Borde de arriba del valor: su línea base, en 266, menos lo que hay de ahí a lo alto de
// la línea de montserrat_texto_40 (45 - 8 = 37). Con la integrada (44 - 8) era 230.
static constexpr int32_t VISTA_PAGINA_VALOR_Y = 229;
// Copiadas en pagina_menu.h (desde el centro), para poner las flechas a su altura.
static_assert(VISTA_PAGINA_VALOR_Y == 180 + PAGINA_VALOR_ARRIBA, "copia de PAGINA_VALOR_ARRIBA");
static_assert(VISTA_PAGINA_DETALLE_Y == 180 + PAGINA_DETALLE_ARRIBA,
              "copia de PAGINA_DETALLE_ARRIBA");
// Las líneas de una Pregunta, desde arriba (pagina_menu.h las da desde el centro).
static constexpr int32_t VISTA_PAGINA_CENTRO = 180;
static constexpr int32_t VISTA_PAGINA_PREGUNTA_NOMBRE_Y =
    VISTA_PAGINA_CENTRO + PAGINA_PREGUNTA_NOMBRE_Y;
static constexpr int32_t VISTA_PAGINA_PREGUNTA_VALOR_Y =
    VISTA_PAGINA_CENTRO + PAGINA_PREGUNTA_VALOR_Y;
static constexpr int32_t VISTA_PAGINA_PREGUNTA_AVISO_Y =
    VISTA_PAGINA_CENTRO + PAGINA_PREGUNTA_AVISO_Y;
// El plazo de la pregunta de Bluetooth recorre el anillo entero: pagina_menu.h da sus grados
// sin LVGL (PAGINA_PLAZO_GRADOS) y aquí se comprueba que son los del anillo (de 120° a 60°).
static_assert(PAGINA_PLAZO_GRADOS == VISTA_ANILLO_FIN + 360 - VISTA_ANILLO_INICIO,
              "el plazo no recorre el anillo entero");
// Las líneas de la pregunta de Bluetooth, en la batería no: la última acaba 4 px por encima de
// lo que puede pintar (MESA_BATERIA_ARRIBA), como las demás páginas (la línea de la 20 mide 23).
static_assert(PAGINA_CONECTAR_MANTENER_Y + 23 <= MESA_BATERIA_ARRIBA - 4,
              "MANTEN: NO pisa la bateria");

// El dibujo de cada icono (nullptr con Ninguno: se oculta la imagen). Un switch y no
// una tabla indexada por el enum: así añadir un IconoMenu sin su dibujo no lee fuera de
// nada, sale sin icono (y -Wswitch avisa).
static const lv_image_dsc_t *s_dibujo(IconoMenu i) {
  switch (i) {
    case IconoMenu::Ninguno: return nullptr;
    case IconoMenu::Play: return &icono_play;
    case IconoMenu::Mas: return &icono_mas;
    case IconoMenu::D20: return &icono_d20;
    case IconoMenu::Deslizadores: return &icono_deslizadores;
    case IconoMenu::D6: return &icono_d6;
    case IconoMenu::Moneda: return &icono_moneda;
    case IconoMenu::Jugadores: return &icono_jugadores;
    case IconoMenu::Corazon: return &icono_corazon;
    case IconoMenu::Gota: return &icono_gota;
    case IconoMenu::Corona: return &icono_corona;
    case IconoMenu::Sol: return &icono_sol;
    case IconoMenu::Luna: return &icono_luna;
    case IconoMenu::Encendido: return &icono_encendido;
    case IconoMenu::Bateria: return &icono_bateria;
    case IconoMenu::Reiniciar: return &icono_reiniciar;
    case IconoMenu::Casa: return &icono_casa;
    case IconoMenu::Atras: return &icono_atras;
    case IconoMenu::Papelera: return &icono_papelera;
    case IconoMenu::Cartas: return &icono_cartas;
    case IconoMenu::Rejilla: return &icono_rejilla;
    case IconoMenu::Paleta: return &icono_paleta;
    case IconoMenu::Contadores: return &icono_contadores;
    case IconoMenu::Impuesto: return &icono_impuesto;
    case IconoMenu::Estrella: return &icono_estrella;
    case IconoMenu::Banderin: return &icono_banderin;
    case IconoMenu::Escudo: return &icono_escudo;
    case IconoMenu::Espada: return &icono_espada;
    case IconoMenu::Calavera: return &icono_calavera;
    case IconoMenu::Pocion: return &icono_pocion;
    case IconoMenu::Torre: return &icono_torre;
    case IconoMenu::Llave: return &icono_llave;
    case IconoMenu::Llama: return &icono_llama;
    case IconoMenu::Rayo: return &icono_rayo;
    case IconoMenu::HojaPlanta: return &icono_hoja_planta;
    case IconoMenu::Gema: return &icono_gema;
    case IconoMenu::Dado: return &icono_dado;
    case IconoMenu::Reloj: return &icono_reloj;
    case IconoMenu::Libro: return &icono_libro;
    case IconoMenu::Diana: return &icono_diana;
    case IconoMenu::Ojo: return &icono_ojo;
    case IconoMenu::Numero0: return &icono_numero_0;
    case IconoMenu::Numero1: return &icono_numero_1;
    case IconoMenu::Numero3: return &icono_numero_3;
    case IconoMenu::Numero4: return &icono_numero_4;
    case IconoMenu::Numero5: return &icono_numero_5;
    case IconoMenu::Numero6: return &icono_numero_6;
    case IconoMenu::Numero7: return &icono_numero_7;
    case IconoMenu::Numero8: return &icono_numero_8;
    case IconoMenu::Numero9: return &icono_numero_9;
    case IconoMenu::Rombo: return &icono_rombo;
    case IconoMenu::Arbol: return &icono_arbol;
    case IconoMenu::Puno: return &icono_puno;
    case IconoMenu::Espiral: return &icono_espiral;
    case IconoMenu::Engranaje: return &icono_engranaje;
    case IconoMenu::Destello: return &icono_destello;
    case IconoMenu::Garra: return &icono_garra;
    case IconoMenu::Ladrillo: return &icono_ladrillo;
    case IconoMenu::Oveja: return &icono_oveja;
    case IconoMenu::Trigo: return &icono_trigo;
    case IconoMenu::Montana: return &icono_montana;
    case IconoMenu::Carta: return &icono_carta;
    case IconoMenu::Mano: return &icono_mano;
    case IconoMenu::Trofeo: return &icono_trofeo;
    case IconoMenu::Copo: return &icono_copo;
    case IconoMenu::Sube: return &icono_sube;
    case IconoMenu::Baja: return &icono_baja;
    case IconoMenu::Suma: return &icono_suma;
    case IconoMenu::Resta: return &icono_resta;
    case IconoMenu::Vibracion: return &icono_vibracion;   // VIBRACIÓN (paso 82.1)
    case IconoMenu::BanderaEs: return &imagen_bandera_es;
    case IconoMenu::BanderaEn: return &imagen_bandera_en;
    case IconoMenu::Info: return &imagen_marca_icono;
    case IconoMenu::Ruleta: return &icono_ruleta;
    case IconoMenu::Deshacer: return &icono_deshacer;
    case IconoMenu::Lista: return &icono_lista;   // HISTORIAL (paso 60)
    case IconoMenu::Lapiz: return &icono_lapiz;   // NOMBRE (paso 64)
    case IconoMenu::Varita: return &icono_varita;   // MODO (paso 65)
    case IconoMenu::Bluetooth: return &icono_bluetooth;   // BLUETOOTH (paso 77)
    case IconoMenu::BluetoothConectada: return &icono_bluetooth_conectada;
    case IconoMenu::Scroll: return &icono_scroll;           // SCROLLS (fases 4 y 5)
    case IconoMenu::Impresora: return &icono_impresora;     // IMPRESORA e IMPRIMIENDO
    case IconoMenu::Alerta: return &icono_alerta;           // un fallo al imprimir
  }
  return nullptr;
}

// Crea una etiqueta de una sola línea, de ancho fijo y con el texto centrado (así no hay
// que recolocarla al cambiar el texto), con su borde de arriba en y.
// El alto fijo de una línea hace que LVGL corte con "..." en vez de partir en dos.
static lv_obj_t *s_crear_etiqueta(lv_obj_t *pantalla, const lv_font_t *fuente, int32_t y) {
  lv_obj_t *etiqueta = lv_label_create(pantalla);
  if (etiqueta == nullptr) return nullptr;
  lv_obj_set_size(etiqueta, VISTA_PAGINA_ANCHO_TEXTO, lv_font_get_line_height(fuente));
  lv_label_set_long_mode(etiqueta, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_text_align(etiqueta, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(etiqueta, fuente, 0);
  lv_obj_align(etiqueta, LV_ALIGN_TOP_MID, 0, y);
  lv_label_set_text(etiqueta, "");
  return etiqueta;
}

// Crea un segmento de la barra de niveles, oculto: un lv_obj sin los estilos del tema
// (ni borde, ni relleno, ni sombra), en píldora y no clicable (ver arriba). Su sitio y
// color los pone mostrar_nivel().
static lv_obj_t *s_crear_segmento(lv_obj_t *pantalla) {
  lv_obj_t *segmento = lv_obj_create(pantalla);
  if (segmento == nullptr) return nullptr;
  lv_obj_remove_style_all(segmento);
  lv_obj_set_size(segmento, PAGINA_SEGMENTO_ANCHO, PAGINA_SEGMENTO_ALTO);
  lv_obj_set_style_radius(segmento, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_clickable(segmento, false);
  lv_obj_set_scrollable(segmento, false);
  lv_obj_set_hidden(segmento, true);
  return segmento;
}

// Crea un círculo oculto, como un segmento (s_crear_segmento): sin estilos del tema,
// redondo, con el fondo opaco y no clicable. Su tamaño, sitio, borde y color los ponen
// mostrar_circulos() y mostrar_paleta().
static lv_obj_t *s_crear_circulo(lv_obj_t *pantalla) {
  lv_obj_t *circulo = lv_obj_create(pantalla);
  if (circulo == nullptr) return nullptr;
  lv_obj_remove_style_all(circulo);
  lv_obj_set_style_radius(circulo, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(circulo, LV_OPA_COVER, 0);
  lv_obj_set_clickable(circulo, false);
  lv_obj_set_scrollable(circulo, false);
  lv_obj_set_hidden(circulo, true);
  return circulo;
}

bool VistaPagina::iniciar() {
  // Pantalla propia (vista_comun.h). El color del fondo lo pone mostrar().
  pantalla_ = vista_pantalla_crear();
  if (pantalla_ == nullptr) return false;
  lv_obj_t *pantalla = pantalla_;

  // El anillo (vista_anillo: no clicable); su color lo pone mostrar_colores().
  anillo_ = vista_anillo_crear(pantalla);
  if (anillo_ == nullptr) return false;
  // Su indicador, para el plazo de la pregunta de Bluetooth: del grosor del anillo, con las puntas
  // redondas y transparente (lo mismo que necesita el cometa de la moneda), y vacío (inicio = fin:
  // lv_draw_arc no dibuja nada) hasta una página con plazo.
  vista_anillo_preparar_cometa(anillo_);
  lv_arc_set_angles(anillo_, VISTA_ANILLO_FIN, VISTA_ANILLO_FIN);
  // El tramo que gira en CAMBIANDO (paso 53.2): encima del anillo, con su mismo trazo, y
  // oculto hasta una página con giro. Es el fondo (MAIN) del tramo de vista_anillo: el
  // indicador se queda vacío. Su color (el del texto) lo pone mostrar_colores().
  giro_ = vista_anillo_tramo_crear(pantalla, VISTA_ANILLO_TRAZO);
  if (giro_ == nullptr) return false;
  lv_obj_set_hidden(giro_, true);

  // El icono: una lv_image (nace no clicable) del tamaño del dibujo; sin dibujo hasta
  // el primer mostrar().
  icono_ = lv_image_create(pantalla);
  if (icono_ == nullptr) return false;
  lv_obj_align(icono_, LV_ALIGN_TOP_MID, 0, VISTA_PAGINA_ICONO_Y);
  lv_obj_set_style_image_recolor_opa(icono_, LV_OPA_COVER, 0);
  lv_obj_set_hidden(icono_, true);

  // Distintivo discreto de marca bajo el anillo superior (visible solo en el menú principal).
  marca_menu_ = lv_image_create(pantalla);
  if (marca_menu_ == nullptr) return false;
  lv_image_set_src(marca_menu_, &imagen_marca_menu);
  lv_obj_set_clickable(marca_menu_, false);
  lv_obj_set_scrollable(marca_menu_, false);
  lv_obj_align(marca_menu_, LV_ALIGN_TOP_MID, 0, 15);
  lv_obj_set_hidden(marca_menu_, true);

  rotulo_ = s_crear_etiqueta(pantalla, &montserrat_texto_32, VISTA_PAGINA_ROTULO_Y);
  detalle_ = s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_PAGINA_DETALLE_Y);
  detalle2_ = s_crear_etiqueta(pantalla, &montserrat_texto_24,
                               VISTA_PAGINA_DETALLE_Y + PAGINA_DETALLE_LINEA);
  valor_ = s_crear_etiqueta(pantalla, &montserrat_texto_40, VISTA_PAGINA_VALOR_Y);
  nombre_ = s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_PAGINA_DETALLE_Y);
  pregunta_ =
      s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_PAGINA_PREGUNTA_NOMBRE_Y);
  aviso_ =
      s_crear_etiqueta(pantalla, &montserrat_texto_14, VISTA_PAGINA_PREGUNTA_AVISO_Y);
  // La pregunta de Bluetooth (DetallePagina::Conectar): sus cuatro líneas, en su sitio fijo y
  // vacías fuera de ella (una etiqueta sin texto no dibuja nada).
  conectar_subtitulo_ = s_crear_etiqueta(pantalla, &montserrat_texto_20,
                                         VISTA_PAGINA_CENTRO + PAGINA_CONECTAR_SUBTITULO_Y);
  conectar_toca_ = s_crear_etiqueta(pantalla, &montserrat_texto_20,
                                    VISTA_PAGINA_CENTRO + PAGINA_CONECTAR_TOCA_Y);
  conectar_accion_ = s_crear_etiqueta(pantalla, &montserrat_texto_32,
                                      VISTA_PAGINA_CENTRO + PAGINA_CONECTAR_ACCION_Y);
  conectar_mantener_ = s_crear_etiqueta(pantalla, &montserrat_texto_20,
                                        VISTA_PAGINA_CENTRO + PAGINA_CONECTAR_MANTENER_Y);
  if (rotulo_ == nullptr || detalle_ == nullptr || detalle2_ == nullptr ||
      valor_ == nullptr || nombre_ == nullptr || pregunta_ == nullptr ||
      aviso_ == nullptr || conectar_subtitulo_ == nullptr || conectar_toca_ == nullptr ||
      conectar_accion_ == nullptr || conectar_mantener_ == nullptr) {
    return false;
  }
  // Los nombres de juego, más estrechos (decisión 9 del paso 53): siguen centrados (la
  // alineación TOP_MID se recalcula con el ancho nuevo).
  lv_obj_set_width(nombre_, PAGINA_NOMBRE_ANCHO);
  lv_obj_set_width(pregunta_, PAGINA_NOMBRE_ANCHO);

  // La barra de niveles, antes que los puntos: así los puntos siguen siendo lo último
  // que se crea (ver mostrar()).
  for (lv_obj_t *&segmento : segmentos_) {
    segmento = s_crear_segmento(pantalla);
    if (segmento == nullptr) return false;
  }

  // Los círculos de COLORES, también antes que los puntos: de 2R con su borde (en LVGL el
  // borde va por dentro del tamaño), y dentro una etiqueta para su "Jn" (nace no
  // clicable; su texto y su color los pone mostrar_circulos()).
  for (int j = 0; j < JUGADORES_MAX; j++) {
    lv_obj_t *circulo = s_crear_circulo(pantalla);
    if (circulo == nullptr) return false;
    lv_obj_set_size(circulo, 2 * PAGINA_CIRCULO_R, 2 * PAGINA_CIRCULO_R);
    lv_obj_set_style_border_width(circulo, PAGINA_CIRCULO_BORDE, 0);
    lv_obj_t *nombre = lv_label_create(circulo);
    if (nombre == nullptr) return false;
    lv_obj_set_style_text_font(nombre, &montserrat_texto_14, 0);
    lv_label_set_text(nombre, "");
    lv_obj_center(nombre);
    circulos_[j] = circulo;
  }

  // La ficha del jugador (paso 64): un círculo en el hueco del icono, centrado en él, con su
  // inicial o "Jn" dentro (la 40); su texto y sus colores los pone mostrar_ficha().
  ficha_ = s_crear_circulo(pantalla);
  if (ficha_ == nullptr) return false;
  lv_obj_set_size(ficha_, 2 * PAGINA_FICHA_R, 2 * PAGINA_FICHA_R);
  lv_obj_align(ficha_, LV_ALIGN_TOP_MID, 0,
               VISTA_PAGINA_ICONO_Y + VISTA_PAGINA_ICONO_LADO / 2 - PAGINA_FICHA_R);
  lv_obj_t *inicial = lv_label_create(ficha_);
  if (inicial == nullptr) return false;
  lv_obj_set_style_text_font(inicial, &montserrat_texto_40, 0);
  lv_label_set_text(inicial, "");
  lv_obj_center(inicial);

  // La fila de la paleta: su radio y su borde cambian con el color elegido.
  for (lv_obj_t *&punto : paleta_) {
    punto = s_crear_circulo(pantalla);
    if (punto == nullptr) return false;
  }

  // La recreativa (paso 62): las casillas (etiquetas de su ancho, centradas en su x), la
  // barra (como un segmento: no clicable) y OK, ocultas hasta una página de Casillas.
  for (int i = 0; i < NOMBRE_LETRAS_MAX; i++) {
    lv_obj_t *casilla = s_crear_etiqueta(pantalla, &montserrat_texto_32,
                                         VISTA_PAGINA_CENTRO + PAGINA_CASILLAS_ARRIBA);
    if (casilla == nullptr) return false;
    lv_obj_set_width(casilla, PAGINA_CASILLA_PASO);
    lv_obj_align(casilla, LV_ALIGN_TOP_MID, pagina_casilla_x(i),
                 VISTA_PAGINA_CENTRO + PAGINA_CASILLAS_ARRIBA);
    lv_obj_set_hidden(casilla, true);
    casillas_[i] = casilla;
  }
  barra_ = s_crear_segmento(pantalla);
  if (barra_ == nullptr) return false;
  lv_obj_set_size(barra_, PAGINA_CASILLA_BARRA_ANCHO, PAGINA_CASILLA_BARRA_ALTO);
  ok_ = s_crear_etiqueta(pantalla, &montserrat_texto_24, VISTA_PAGINA_CENTRO + PAGINA_OK_ARRIBA);
  if (ok_ == nullptr) return false;
  lv_obj_set_hidden(ok_, true);

  // Las flechas del valor (paso 53.5): lv_line no clicables (lv_line ya nace así; se
  // quita igual), sin estilos del tema y ocultas. static: lv_line
  // guarda el puntero a sus puntos, no los copia. La de restar apunta a la izquierda.
  static lv_point_precise_t s_flecha_menos[] = {
    {PAGINA_RUEDA_FONDO, 0}, {0, PAGINA_RUEDA_ALTO / 2}, {PAGINA_RUEDA_FONDO, PAGINA_RUEDA_ALTO}};
  static lv_point_precise_t s_flecha_mas[] = {
    {0, 0}, {PAGINA_RUEDA_FONDO, PAGINA_RUEDA_ALTO / 2}, {0, PAGINA_RUEDA_ALTO}};
  for (int k = 0; k < 2; k++) {
    lv_obj_t *flecha = lv_line_create(pantalla);
    if (flecha == nullptr) return false;
    lv_obj_remove_style_all(flecha);
    lv_obj_set_clickable(flecha, false);
    lv_obj_set_scrollable(flecha, false);
    lv_obj_set_size(flecha, PAGINA_RUEDA_FONDO, PAGINA_RUEDA_ALTO);
    lv_obj_set_style_line_width(flecha, PAGINA_RUEDA_TRAZO, 0);
    lv_obj_set_style_line_rounded(flecha, true, 0);
    lv_line_set_points(flecha, k == 0 ? s_flecha_menos : s_flecha_mas, 3);
    lv_obj_set_hidden(flecha, true);
    flechas_[k] = flecha;
  }

  // La pista "gira el borde" (paso 53.7): un tramo del anillo (no clicable), más pequeño
  // (el lado, 2 × el radio de fuera del trazo) y centrado, con las dos puntas redondas;
  // las puntas de flecha, lv_line como las del valor, cada una en la caja justa de sus
  // tres puntos (static: lv_line no los copia). Ocultas hasta una página con pista.
  pista_ = vista_anillo_tramo_crear(pantalla, PAGINA_PISTA_TRAZO);
  if (pista_ == nullptr) return false;
  const int32_t lado_pista = 2 * PAGINA_PISTA_R + PAGINA_PISTA_TRAZO;
  lv_obj_set_size(pista_, lado_pista, lado_pista);
  lv_obj_center(pista_);
  lv_obj_set_style_arc_rounded(pista_, true, LV_PART_MAIN);
  lv_arc_set_bg_angles(pista_, PAGINA_PISTA_INICIO, PAGINA_PISTA_FIN);
  lv_obj_set_hidden(pista_, true);
  static lv_point_precise_t s_puntas[2][3];
  for (int k = 0; k < 2; k++) {
    PuntoPista p[3];
    pagina_pista_punta(k, p);
    int32_t x0 = p[0].x, y0 = p[0].y, x1 = p[0].x, y1 = p[0].y;
    for (const PuntoPista &q : p) {
      x0 = LV_MIN(x0, q.x);
      y0 = LV_MIN(y0, q.y);
      x1 = LV_MAX(x1, q.x);
      y1 = LV_MAX(y1, q.y);
    }
    for (int i = 0; i < 3; i++) {
      s_puntas[k][i].x = p[i].x - x0;
      s_puntas[k][i].y = p[i].y - y0;
    }
    lv_obj_t *punta = lv_line_create(pantalla);
    if (punta == nullptr) return false;
    lv_obj_remove_style_all(punta);
    lv_obj_set_clickable(punta, false);
    lv_obj_set_scrollable(punta, false);
    lv_obj_set_size(punta, x1 - x0 + 1, y1 - y0 + 1);
    lv_obj_set_pos(punta, VISTA_PAGINA_CENTRO + x0, VISTA_PAGINA_CENTRO + y0);
    lv_obj_set_style_line_width(punta, PAGINA_PISTA_TRAZO, 0);
    lv_obj_set_style_line_rounded(punta, true, 0);
    lv_line_set_points(punta, s_puntas[k], 3);
    lv_obj_set_hidden(punta, true);
    pista_puntas_[k] = punta;
  }

  // La mini gráfica de RESULTADO (paso 60.9), antes que los puntos: la corona de 40 px (la del
  // menú radial, en la flash), una lv_line por jugador, la base y el pie, ocultos. static: lv_line
  // guarda el puntero a sus puntos.
  icono_chico_ = lv_image_create(pantalla);
  if (icono_chico_ == nullptr) return false;
  {
    static lv_image_dsc_t s_corona;
    s_corona = lv_image_dsc_t{};
    s_corona.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_corona.header.cf = LV_COLOR_FORMAT_A8;
    s_corona.header.w = RADIAL_ICONO_LADO_GEN;
    s_corona.header.h = RADIAL_ICONO_LADO_GEN;
    s_corona.header.stride = RADIAL_ICONO_LADO_GEN;
    s_corona.data_size = RADIAL_ICONO_LADO_GEN * RADIAL_ICONO_LADO_GEN;
    s_corona.data = radial_iconos_a8[GRAFICA_CORONA];
    lv_image_set_src(icono_chico_, &s_corona);
  }
  lv_obj_set_style_image_recolor_opa(icono_chico_, LV_OPA_COVER, 0);
  lv_obj_align(icono_chico_, LV_ALIGN_CENTER, 0, GRAFICA_ICONO_Y);
  lv_obj_set_hidden(icono_chico_, true);
  static lv_point_precise_t s_base[2] = {{0, 0}, {GRAFICA_X1 - GRAFICA_X0, 0}};
  base_ = lv_line_create(pantalla);
  if (base_ == nullptr) return false;
  lv_obj_remove_style_all(base_);
  lv_obj_set_clickable(base_, false);
  lv_line_set_points(base_, s_base, 2);
  lv_obj_set_style_line_width(base_, 1, 0);
  lv_obj_set_pos(base_, 180 + GRAFICA_X0, 180 + GRAFICA_Y_ABAJO);
  lv_obj_set_hidden(base_, true);
  for (lv_obj_t *&l : lineas_) {
    l = lv_line_create(pantalla);
    if (l == nullptr) return false;
    lv_obj_remove_style_all(l);
    lv_obj_set_clickable(l, false);
    lv_obj_set_style_line_width(l, GRAFICA_TRAZO, 0);
    lv_obj_set_style_line_rounded(l, true, 0);
    lv_obj_set_pos(l, 0, 0);
    lv_obj_set_hidden(l, true);
  }
  pie_grafica_ = s_crear_etiqueta(pantalla, &montserrat_texto_14, 180 + GRAFICA_PIE_Y - 8);
  if (pie_grafica_ == nullptr) return false;
  lv_obj_set_hidden(pie_grafica_, true);

  // Los puntos: los de vista_puntos (no clicables, sin estilos del tema y ocultos); su
  // tamaño, sitio y color los pone mostrar_puntos().
  for (lv_obj_t *&punto : puntos_) {
    punto = vista_puntos_crear(pantalla);
    if (punto == nullptr) return false;
  }
  pintado_ = false;
  return true;
}

void VistaPagina::cargar() {
  if (pantalla_ == nullptr) return;
  // Sin animación, como las demás vistas. Si ya es la que se ve, LVGL no hace nada.
  lv_screen_load(pantalla_);
}

// El anillo lleva indicador: el plazo de la pregunta de Bluetooth o el progreso de IMPRIMIENDO.
static bool s_con_indicador(const PaginaMenu &p) { return p.plazo || p.progreso >= 0; }

// La fuente del rótulo en su talla (PaginaMenu::talla_rotulo: 32, 24, 20 o 14) y lo que baja para
// que su línea quede centrada en la de la 32 (35 px de alto, la de la etiqueta): de +10 a +45.
static const lv_font_t *s_fuente_rotulo(int talla) {
  switch (talla) {
    case 24: return &montserrat_texto_24;
    case 20: return &montserrat_texto_20;
    case 14: return &montserrat_texto_14;
    default: return &montserrat_texto_32;
  }
}
static void s_talla_rotulo(lv_obj_t *rotulo, int talla) {
  const lv_font_t *f = s_fuente_rotulo(talla);
  lv_obj_set_style_text_font(rotulo, f, 0);
  const int32_t sobra = lv_font_get_line_height(&montserrat_texto_32) - lv_font_get_line_height(f);
  lv_obj_set_style_pad_top(rotulo, sobra > 0 ? sobra / 2 : 0, 0);
}

// La fuente del valor en su talla (PaginaMenu::talla_valor, 0.83.0: 40, 32, 24 o 20) y lo que
// baja para que su línea quede centrada en la de la 40 (la de la etiqueta).
static const lv_font_t *s_fuente_valor(int talla) {
  switch (talla) {
    case 32: return &montserrat_texto_32;
    case 24: return &montserrat_texto_24;
    case 20: return &montserrat_texto_20;
    default: return &montserrat_texto_40;
  }
}
static void s_talla_valor(lv_obj_t *valor, int talla) {
  const lv_font_t *f = s_fuente_valor(talla);
  lv_obj_set_style_text_font(valor, f, 0);
  const int32_t sobra = lv_font_get_line_height(&montserrat_texto_40) - lv_font_get_line_height(f);
  lv_obj_set_style_pad_top(valor, sobra > 0 ? sobra / 2 : 0, 0);
}

void VistaPagina::mostrar_colores(const PaginaMenu &p, const Tema &t, bool todo) {
  const ColoresSeccion c = pagina_colores(t, p);
  lv_obj_set_style_bg_color(pantalla_, vista_color(c.fondo), 0);
  // Con el plazo (la pregunta de Bluetooth) o el progreso (IMPRIMIENDO), el anillo de fondo va
  // atenuado y lo que queda o lo hecho se pinta encima, en el acento, con el indicador; sin ellos,
  // el indicador no se ve.
  const bool indicador = s_con_indicador(p);
  const uint32_t fondo_anillo = indicador ? pagina_colores_flechas(t, p).apagada : c.acento;
  lv_obj_set_style_arc_color(anillo_, vista_color(fondo_anillo), LV_PART_MAIN);
  lv_obj_set_style_arc_color(anillo_, vista_color(c.acento), LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(anillo_, indicador ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_INDICATOR);
  lv_obj_set_style_image_recolor(icono_, vista_color(c.acento), 0);
  lv_obj_set_style_text_color(valor_, vista_color(c.acento), 0);
  lv_obj_set_style_text_color(nombre_, vista_color(c.acento), 0);
  lv_obj_set_style_text_color(conectar_accion_, vista_color(c.acento), 0);
  if (!todo) return;
  // Lo que no depende de la sección, solo del tema.
  lv_obj_set_style_arc_color(giro_, vista_color(t.texto), LV_PART_MAIN);
  lv_obj_set_style_text_color(rotulo_, vista_color(t.texto), 0);
  lv_obj_set_style_text_color(detalle_, vista_color(t.texto), 0);
  lv_obj_set_style_text_opa(detalle_, t.opa_secundario, 0);
  lv_obj_set_style_text_color(detalle2_, vista_color(t.texto), 0);
  lv_obj_set_style_text_opa(detalle2_, t.opa_secundario, 0);
  lv_obj_set_style_text_color(pregunta_, vista_color(t.texto), 0);
  lv_obj_set_style_text_color(aviso_, vista_color(t.texto), 0);
  lv_obj_set_style_text_opa(aviso_, t.opa_secundario, 0);
  // La pregunta de Bluetooth: el subtítulo y MANTÉN: NO, tenues (lo secundario, como el aviso);
  // TOCA PARA, opaco: se lee con la acción.
  lv_obj_set_style_text_color(conectar_subtitulo_, vista_color(t.texto), 0);
  lv_obj_set_style_text_opa(conectar_subtitulo_, t.opa_secundario, 0);
  lv_obj_set_style_text_color(conectar_toca_, vista_color(t.texto), 0);
  lv_obj_set_style_text_color(conectar_mantener_, vista_color(t.texto), 0);
  lv_obj_set_style_text_opa(conectar_mantener_, t.opa_secundario, 0);
}

// La columna de la derecha (vista_puntos_columna): n puntos del color del texto, los
// inactivos de 8×8 y semitransparentes, el activo de 8×22 y opaco. Con una sola opción
// no dice nada y se oculta.
void VistaPagina::mostrar_puntos(int opciones, int seleccion, const Tema &t) {
  vista_puntos_columna(puntos_, MENU_OPCIONES_MAX, opciones, seleccion, vista_color(t.texto),
                       t.opa_punto_inactivo);
}

// La barra: los niveles primeros segmentos, centrados (pagina_segmento_x), con los
// nivel primeros llenos; los que sobran, ocultos. Si p no es un Nivel, todos ocultos:
// lv_obj_set_hidden marca para repintar la zona que ocupaban, y no quedan restos.
void VistaPagina::mostrar_nivel(const PaginaMenu &p, const Tema &t) {
  const bool hay_barra = p.detalle == DetallePagina::Nivel;
  const lv_color_t acento = vista_color(pagina_colores(t, p).acento);
  for (int i = 0; i < PAGINA_NIVELES_MAX; i++) {
    lv_obj_t *segmento = segmentos_[i];
    const bool visible = hay_barra && i < p.niveles;
    lv_obj_set_hidden(segmento, !visible);
    if (!visible) continue;
    lv_obj_align(segmento, LV_ALIGN_CENTER, pagina_segmento_x(i, p.niveles),
                 PAGINA_SEGMENTOS_Y);
    const bool lleno = i < p.nivel;
    lv_obj_set_style_bg_color(segmento, lleno ? acento : vista_color(t.texto), 0);
    const lv_opa_t opa = lleno ? static_cast<lv_opa_t>(LV_OPA_COVER) : t.opa_punto_inactivo;
    lv_obj_set_style_bg_opa(segmento, opa, 0);
  }
}

// Los círculos: los p.circulos primeros, en su sitio (pagina_circulo_x), con su "Jn"
// (p.circulo_rotulo, solo si cambia: lv_label_set_text() lo copia y repinta) y sus
// colores (colores_circulo()); los que sobran, ocultos, y todos si p no es de Circulos.
void VistaPagina::mostrar_circulos(const PaginaMenu &p, const Tema &t) {
  const bool hay_circulos = p.detalle == DetallePagina::Circulos;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    lv_obj_t *circulo = circulos_[j];
    const bool visible = hay_circulos && j < p.circulos;
    lv_obj_set_hidden(circulo, !visible);
    if (!visible) continue;
    lv_obj_align(circulo, LV_ALIGN_CENTER, pagina_circulo_x(j, p.circulos), PAGINA_CIRCULOS_Y);
    const ColoresCirculo c = colores_circulo(t, p.circulo_color[j]);
    lv_obj_set_style_bg_color(circulo, vista_color(c.fondo), 0);
    lv_obj_set_style_border_color(circulo, vista_color(c.borde), 0);
    lv_obj_t *nombre = lv_obj_get_child(circulo, 0);
    lv_obj_set_style_text_color(nombre, vista_color(c.texto), 0);
    if (strcmp(lv_label_get_text(nombre), p.circulo_rotulo[j]) != 0) {
      lv_label_set_text(nombre, p.circulo_rotulo[j]);
    }
  }
}

// La ficha (paso 64): visible solo con p.ficha, rellena en el acento y con la inicial en el
// color del fondo (los de pagina_colores(): los del jugador).
void VistaPagina::mostrar_ficha(const PaginaMenu &p, const Tema &t) {
  const bool hay = p.ficha[0] != '\0';
  lv_obj_set_hidden(ficha_, !hay);
  if (!hay) return;
  const ColoresSeccion c = pagina_colores(t, p);
  lv_obj_set_style_bg_color(ficha_, vista_color(c.acento), 0);
  lv_obj_t *inicial = lv_obj_get_child(ficha_, 0);
  lv_obj_set_style_text_color(inicial, vista_color(c.fondo), 0);
  if (strcmp(lv_label_get_text(inicial), p.ficha) != 0) lv_label_set_text(inicial, p.ficha);
  lv_obj_center(inicial);
}

// La fila de la paleta: un punto por color, del radio de pagina_paleta_r() (centrado en
// su x: LV_ALIGN_CENTER alinea el centro del objeto) y los colores de colores_paleta().
// Sin paleta, todos ocultos.
void VistaPagina::mostrar_paleta(const PaginaMenu &p, const Tema &t) {
  for (int i = 0; i < CONFIG_COLORES; i++) {
    lv_obj_t *punto = paleta_[i];
    lv_obj_set_hidden(punto, !p.paleta);
    if (!p.paleta) continue;
    const bool actual = i == p.paleta_actual;
    const bool ocupado = p.paleta_ocupado[i];
    const int32_t lado = 2 * pagina_paleta_r(actual, ocupado);
    lv_obj_set_size(punto, lado, lado);
    lv_obj_align(punto, LV_ALIGN_CENTER, pagina_paleta_x(i), PAGINA_PALETA_Y);
    const ColoresPaleta c = colores_paleta(t, i, actual, ocupado);
    lv_obj_set_style_bg_color(punto, vista_color(c.relleno), 0);
    lv_obj_set_style_bg_opa(punto, c.relleno_opa, 0);
    lv_obj_set_style_border_color(punto, vista_color(c.borde), 0);
    lv_obj_set_style_border_width(punto, c.borde_ancho, 0);
  }
}

void VistaPagina::mostrar_casillas(const PaginaMenu &p, const Tema &t) {
  const bool hay = p.detalle == DetallePagina::Casillas;
  const lv_color_t acento = vista_color(pagina_colores(t, p).acento);
  const lv_color_t texto = vista_color(t.texto);
  const int largo = static_cast<int>(strlen(p.casillas));
  for (int i = 0; i < NOMBRE_LETRAS_MAX; i++) {
    lv_obj_t *casilla = casillas_[i];
    lv_obj_set_hidden(casilla, !hay);
    if (!hay) continue;
    const char letra = i < largo ? p.casillas[i] : ' ';
    const bool vacia = letra == ' ';
    const char t_casilla[2] = {vacia ? '_' : letra, '\0'};
    if (strcmp(lv_label_get_text(casilla), t_casilla) != 0) lv_label_set_text(casilla, t_casilla);
    lv_obj_set_style_text_color(casilla, vacia ? texto : acento, 0);
    lv_obj_set_style_text_opa(
        casilla, vacia ? t.opa_punto_inactivo : static_cast<lv_opa_t>(LV_OPA_COVER), 0);
  }
  const bool barra = hay && p.casilla >= 0 && p.casilla < NOMBRE_LETRAS_MAX;
  lv_obj_set_hidden(barra_, !barra);
  if (barra) {
    lv_obj_align(barra_, LV_ALIGN_CENTER, pagina_casilla_x(p.casilla), PAGINA_CASILLA_BARRA_Y);
    lv_obj_set_style_bg_color(barra_, texto, 0);
    lv_obj_set_style_bg_opa(barra_, LV_OPA_COVER, 0);
  }
  // La etiqueta de OK también lleva el pie de una página con Valor (paso 77: el nombre de
  // BLUETOOTH), en el color del texto y semitransparente.
  const bool con_pie = !hay && p.pie[0] != '\0';
  lv_obj_set_hidden(ok_, !hay && !con_pie);
  // El pie, en su talla (0.83.0: el nombre de un campo que no cabe en la 24 va en la 20, 2 px
  // más abajo, como el subtítulo); OK, siempre en la 24.
  const bool pie_chico = con_pie && p.talla_pie == 20;
  lv_obj_set_style_text_font(ok_, pie_chico ? &montserrat_texto_20 : &montserrat_texto_24, 0);
  lv_obj_set_style_pad_top(ok_, pie_chico ? 2 : 0, 0);
  if (con_pie) {
    if (strcmp(lv_label_get_text(ok_), p.pie) != 0) lv_label_set_text(ok_, p.pie);
    lv_obj_set_style_text_color(ok_, texto, 0);
    lv_obj_set_style_text_opa(ok_, t.opa_secundario, 0);
    return;
  }
  if (!hay) return;
  if (strcmp(lv_label_get_text(ok_), p.texto) != 0) lv_label_set_text(ok_, p.texto);
  const bool en_ok = p.casilla == PAGINA_CASILLA_OK;
  lv_obj_set_style_text_color(ok_, en_ok ? acento : texto, 0);
  lv_obj_set_style_text_opa(ok_, en_ok ? static_cast<lv_opa_t>(LV_OPA_COVER) : t.opa_secundario,
                            0);
}

// El centro x de las flechas de p (retoque del 53.5): a PAGINA_RUEDA_HUECO del texto que
// acompañan, con pagina_rueda_x(), que pone el tope. El ancho lo mide lv_text_get_size()
// con la fuente de su etiqueta, sobre el mismo texto que se le ha puesto: recorre los
// glifos de una línea corta (unos microsegundos) y no calcula el layout de nada. Un
// nombre más ancho que su etiqueta lo corta LVGL con "...": entonces mide la etiqueta,
// PAGINA_NOMBRE_ANCHO. La barra de niveles no es texto: su ancho sale de
// pagina_segmento_x(). 0 sin flechas (no se pintan).
static int32_t s_flechas_x(const PaginaMenu &p) {
  if (p.flecha_menos == FlechaGiro::Ninguna && p.flecha_mas == FlechaGiro::Ninguna) return 0;
  int32_t ancho = 0;
  if (p.detalle == DetallePagina::Nivel) {
    if (p.niveles > 0) {
      ancho = 2 * pagina_segmento_x(p.niveles - 1, p.niveles) + PAGINA_SEGMENTO_ANCHO;
    }
  } else {
    const bool nombre = p.detalle == DetallePagina::Nombre;
    lv_point_t tam;
    lv_text_get_size(&tam, p.texto, nombre ? &montserrat_texto_24 : s_fuente_valor(p.talla_valor),
                     0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    ancho = tam.x;
    if (nombre && ancho > PAGINA_NOMBRE_ANCHO) ancho = PAGINA_NOMBRE_ANCHO;
  }
  return pagina_rueda_x(ancho);
}

void VistaPagina::mostrar_flechas(const PaginaMenu &p, const Tema &t) {
  flechas_x_ = s_flechas_x(p);
  // Opacas, con el color de la apagada ya mezclado con el fondo (tema_mezcla): con
  // line_opa < 255 la punta del ángulo, donde se solapan los dos trazos, salía más marcada.
  const ColoresFlechas c = pagina_colores_flechas(t, p);
  const FlechaGiro estados[2] = {p.flecha_menos, p.flecha_mas};
  for (int k = 0; k < 2; k++) {
    lv_obj_t *flecha = flechas_[k];
    const bool visible = estados[k] != FlechaGiro::Ninguna;
    lv_obj_set_hidden(flecha, !visible);
    if (!visible) continue;
    lv_obj_align(flecha, LV_ALIGN_CENTER, k == 0 ? -flechas_x_ : flechas_x_,
                 pagina_rueda_y(p.detalle));
    const uint32_t color = estados[k] == FlechaGiro::Encendida ? c.encendida : c.apagada;
    lv_obj_set_style_line_color(flecha, vista_color(color), 0);
    lv_obj_set_style_line_opa(flecha, LV_OPA_COVER, 0);
  }
}

void VistaPagina::mostrar_pista(const PaginaMenu &p, const Tema &t) {
  lv_obj_set_hidden(pista_, !p.pista);
  for (lv_obj_t *punta : pista_puntas_) lv_obj_set_hidden(punta, !p.pista);
  if (!p.pista) return;
  // Opaca y con el color ya mezclado, como la flecha apagada: el arco y las alas se
  // solapan en cada extremo y, con opacidad parcial, ahí se sumaba.
  const lv_color_t color = vista_color(pagina_colores_flechas(t, p).pista);
  lv_obj_set_style_arc_color(pista_, color, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(pista_, LV_OPA_COVER, LV_PART_MAIN);
  for (lv_obj_t *punta : pista_puntas_) {
    lv_obj_set_style_line_color(punta, color, 0);
    lv_obj_set_style_line_opa(punta, LV_OPA_COVER, 0);
  }
}

// El subtítulo en la Montserrat 24 o, si no cabe en VISTA_PAGINA_ANCHO_TEXTO, en la 20
// (paso 63): con un juego en un idioma y la placa en otro, el resumen de NUEVA PARTIDA junta
// textos de los dos ("2 PLAYERS / 6 PREMIOS", 289 px en la 24) y, en vez de cortarlo con
// "...", se pinta más pequeño. La 20 tiene una línea 4 px más baja (23 frente a 27): se baja
// 2 px para que quede centrada donde estaría la 24. prueba_juegos_publicados comprueba que
// en la 20 cabe siempre.
static void s_fuente_subtitulo(lv_obj_t *etiqueta, const char *texto) {
  lv_point_t tam;
  lv_text_get_size(&tam, texto, &montserrat_texto_24, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  const bool pequena = tam.x > VISTA_PAGINA_ANCHO_TEXTO;
  lv_obj_set_style_text_font(etiqueta, pequena ? &montserrat_texto_20 : &montserrat_texto_24, 0);
  lv_obj_set_style_pad_top(etiqueta, pequena ? 2 : 0, 0);
}

// Lo que va en cada etiqueta del detalle: el texto en la suya y "" en la otra. Con un
// Nivel, "" en las dos: su número lo dice la barra.
static const char *s_subtitulo(const PaginaMenu &p) {
  return p.detalle == DetallePagina::Subtitulo ? p.texto : "";
}
static const char *s_valor(const PaginaMenu &p) {
  return p.detalle == DetallePagina::Valor ? p.texto : "";
}
static const char *s_nombre(const PaginaMenu &p) {
  return p.detalle == DetallePagina::Nombre ? p.texto : "";
}
// La respuesta de una Pregunta va en valor_ (más abajo, ver colocar()); su nombre, en
// pregunta_, y texto2 solo es la segunda línea del subtítulo en las demás.
static bool s_es_pregunta(const PaginaMenu &p) {
  return p.detalle == DetallePagina::Pregunta;
}
static const char *s_valor_o_respuesta(const PaginaMenu &p) {
  return s_es_pregunta(p) ? p.texto : s_valor(p);
}
static const char *s_linea2(const PaginaMenu &p) {
  return s_es_pregunta(p) || p.detalle == DetallePagina::Conectar ? "" : p.texto2;
}
// Las cuatro líneas de la pregunta de Bluetooth, en sus etiquetas; "" en cualquier otra página.
static bool s_es_conectar(const PaginaMenu &p) {
  return p.detalle == DetallePagina::Conectar;
}
static const char *s_conectar_subtitulo(const PaginaMenu &p) {
  return s_es_conectar(p) ? p.texto2 : "";
}
static const char *s_conectar_toca(const PaginaMenu &p) {
  return s_es_conectar(p) ? p.toca : "";
}
static const char *s_conectar_accion(const PaginaMenu &p) {
  return s_es_conectar(p) ? p.texto : "";
}
static const char *s_conectar_mantener(const PaginaMenu &p) {
  return s_es_conectar(p) ? p.mantener : "";
}
static const char *s_pregunta(const PaginaMenu &p) {
  return s_es_pregunta(p) ? p.texto2 : "";
}

// Lo que sube la página p: PAGINA_DOS_LINEAS_SUBIR con dos líneas de subtítulo, con una
// Pregunta o con la pregunta de Bluetooth.
static int32_t s_subir(const PaginaMenu &p) {
  return p.texto2[0] != '\0' || s_es_pregunta(p) || s_es_conectar(p) ? PAGINA_DOS_LINEAS_SUBIR
                                                                       : 0;
}

void VistaPagina::colocar(const PaginaMenu &p) {
  if (p.grafica) {
    // Con la mini gráfica (paso 60.9): el rótulo y la duración, arriba (sus centros en -64 y
    // -28; el alto de línea de la 32 es 35 y el de la 24, 27), la corona pequeña encima.
    lv_obj_align(rotulo_, LV_ALIGN_TOP_MID, 0, 180 + GRAFICA_ROTULO_Y - 35 / 2);
    lv_obj_align(detalle_, LV_ALIGN_TOP_MID, 0, 180 + GRAFICA_DETALLE_Y - 27 / 2);
    return;
  }
  const int32_t subir = s_subir(p);
  // El icono, centrado en su hueco aunque sea más pequeño (las banderas).
  const lv_image_dsc_t *dibujo = s_dibujo(p.icono);
  const int32_t alto = dibujo != nullptr ? static_cast<int32_t>(dibujo->header.h)
                                         : VISTA_PAGINA_ICONO_LADO;
  lv_obj_align(icono_, LV_ALIGN_TOP_MID, 0,
               VISTA_PAGINA_ICONO_Y - subir + (VISTA_PAGINA_ICONO_LADO - alto) / 2);
  lv_obj_align(rotulo_, LV_ALIGN_TOP_MID, 0, VISTA_PAGINA_ROTULO_Y - subir);
  lv_obj_align(detalle_, LV_ALIGN_TOP_MID, 0, VISTA_PAGINA_DETALLE_Y - subir);
  lv_obj_align(nombre_, LV_ALIGN_TOP_MID, 0, VISTA_PAGINA_DETALLE_Y - subir);
  lv_obj_align(detalle2_, LV_ALIGN_TOP_MID, 0,
               VISTA_PAGINA_DETALLE_Y + PAGINA_DETALLE_LINEA - subir);
  // La respuesta de una Pregunta, más abajo que el valor de un ajuste (el nombre y el
  // aviso tienen su sitio fijo: solo los usa la Pregunta).
  lv_obj_align(valor_, LV_ALIGN_TOP_MID, 0,
               s_es_pregunta(p) ? VISTA_PAGINA_PREGUNTA_VALOR_Y : VISTA_PAGINA_VALOR_Y);
  // El aviso: el de una Pregunta o, en la recreativa (paso 62), REPETIDO bajo OK y, desde el paso
  // 77, CONECTADA bajo el nombre de BLUETOOTH (el mismo sitio, debajo del pie).
  lv_obj_align(aviso_, LV_ALIGN_TOP_MID, 0,
               p.detalle != DetallePagina::Pregunta
                   ? VISTA_PAGINA_CENTRO + PAGINA_CASILLAS_AVISO_ARRIBA
                   : VISTA_PAGINA_PREGUNTA_AVISO_Y);
}

void VistaPagina::mostrar(const PaginaMenu &p, const Tema &t) {
  // El último punto que crea iniciar(): si existe, existen todos.
  if (puntos_[MENU_OPCIONES_MAX - 1] == nullptr) return;
  // La primera vez, o con otro tema, se pinta todo.
  const bool todo = !pintado_ || tema_ != &t;

  // Cambiar de sección (o de jugador, en el fin de la partida) repinta la pantalla entera
  // (el fondo); dentro de una misma sección (girar entre DADO y MONEDA, o entre las
  // páginas de FORMATO) solo cambian el icono, los textos y los puntos.
  // El plazo también: cambia el color del fondo del anillo y enseña u oculta el indicador.
  const bool otros_colores = p.seccion != mostrada_.seccion || p.jugador != mostrada_.jugador ||
                             p.color != mostrada_.color ||
                             s_con_indicador(p) != s_con_indicador(mostrada_);
  if (todo || otros_colores) mostrar_colores(p, t, todo);

  if (todo || p.icono != mostrada_.icono) {
    const lv_image_dsc_t *dibujo = s_dibujo(p.icono);
    if (dibujo != nullptr) {
      lv_image_set_src(icono_, dibujo);
      // Una máscara A8 se tiñe con el acento; una imagen en color (las banderas), no.
      const bool mascara = dibujo->header.cf == LV_COLOR_FORMAT_A8;
      lv_obj_set_style_image_recolor_opa(icono_, mascara ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
    lv_obj_set_hidden(icono_, dibujo == nullptr);
  }
  // Su sitio, al cambiar de icono (uno más pequeño se centra) o de una a dos líneas.
  if (todo || p.icono != mostrada_.icono || s_subir(p) != s_subir(mostrada_) ||
      s_es_pregunta(p) != s_es_pregunta(mostrada_) || p.grafica != mostrada_.grafica ||
      (p.detalle == DetallePagina::Casillas) != (mostrada_.detalle == DetallePagina::Casillas)) {
    colocar(p);
  }
  // Con la gráfica (paso 60.9), la corona pequeña en vez del icono (otro icono, ninguno).
  lv_obj_set_hidden(icono_, p.grafica || s_dibujo(p.icono) == nullptr);
  lv_obj_set_hidden(icono_chico_, !(p.grafica && p.icono == IconoMenu::Corona));

  // El rótulo, en su talla (el nombre de un scroll o el motivo de un fallo que no caben en la 32).
  if (todo || p.talla_rotulo != mostrada_.talla_rotulo) s_talla_rotulo(rotulo_, p.talla_rotulo);
  if (todo || p.talla_valor != mostrada_.talla_valor) s_talla_valor(valor_, p.talla_valor);
  vista_poner_texto(rotulo_, p.rotulo, mostrada_.rotulo, todo);
  // El detalle: un subtítulo va en detalle_, un valor en valor_ y un nombre en nombre_, y
  // las otras etiquetas se quedan vacías (una etiqueta sin texto no dibuja nada; así no
  // hay que ocultarla). Un Nivel las deja todas vacías y pinta la barra.
  if (todo || strcmp(s_subtitulo(p), s_subtitulo(mostrada_)) != 0) {
    s_fuente_subtitulo(detalle_, s_subtitulo(p));
  }
  if (todo || strcmp(s_linea2(p), s_linea2(mostrada_)) != 0) {
    s_fuente_subtitulo(detalle2_, s_linea2(p));
  }
  vista_poner_texto(detalle_, s_subtitulo(p), s_subtitulo(mostrada_), todo);
  vista_poner_texto(detalle2_, s_linea2(p), s_linea2(mostrada_), todo);
  vista_poner_texto(valor_, s_valor_o_respuesta(p), s_valor_o_respuesta(mostrada_), todo);
  vista_poner_texto(nombre_, s_nombre(p), s_nombre(mostrada_), todo);
  vista_poner_texto(pregunta_, s_pregunta(p), s_pregunta(mostrada_), todo);
  vista_poner_texto(aviso_, p.aviso, mostrada_.aviso, todo);
  vista_poner_texto(conectar_subtitulo_, s_conectar_subtitulo(p), s_conectar_subtitulo(mostrada_),
                    todo);
  vista_poner_texto(conectar_toca_, s_conectar_toca(p), s_conectar_toca(mostrada_), todo);
  vista_poner_texto(conectar_accion_, s_conectar_accion(p), s_conectar_accion(mostrada_), todo);
  vista_poner_texto(conectar_mantener_, s_conectar_mantener(p), s_conectar_mantener(mostrada_),
                    todo);
  // La barra solo cambia con el detalle, sus niveles o los colores (el acento): girar
  // entre ATENUAR y APAGAR no la toca, y entrar en BRILLO o salir de él, sí.
  if (todo || p.detalle != mostrada_.detalle || p.nivel != mostrada_.nivel ||
      p.niveles != mostrada_.niveles || otros_colores) {
    mostrar_nivel(p, t);
  }
  // Los círculos y la paleta, igual: solo si cambian sus campos (o el detalle) o los
  // colores. En COLOR de cada jugador, girar la rueda cambia p.color (otros_colores: fondo, anillo,
  // icono y valor) y paleta_actual (la fila).
  if (todo || otros_colores || p.detalle != mostrada_.detalle ||
      p.circulos != mostrada_.circulos ||
      memcmp(p.circulo_color, mostrada_.circulo_color, sizeof p.circulo_color) != 0 ||
      memcmp(p.circulo_rotulo, mostrada_.circulo_rotulo, sizeof p.circulo_rotulo) != 0) {
    mostrar_circulos(p, t);
  }
  if (todo || otros_colores || p.detalle != mostrada_.detalle || p.casilla != mostrada_.casilla ||
      strcmp(p.casillas, mostrada_.casillas) != 0 || strcmp(p.texto, mostrada_.texto) != 0 ||
      strcmp(p.pie, mostrada_.pie) != 0 || p.talla_pie != mostrada_.talla_pie) {
    mostrar_casillas(p, t);
  }
  if (todo || otros_colores || strcmp(p.ficha, mostrada_.ficha) != 0) mostrar_ficha(p, t);
  if (todo || otros_colores || p.paleta != mostrada_.paleta ||
      p.paleta_actual != mostrada_.paleta_actual ||
      memcmp(p.paleta_ocupado, mostrada_.paleta_ocupado, sizeof p.paleta_ocupado) != 0) {
    mostrar_paleta(p, t);
  }

  // Las flechas: con el estado de cada una, el detalle (su altura), los colores (en COLOR
  // Jn, girar cambia el acento) o el ancho del texto (su x: girar de "9" a "10" las abre).
  if (todo || otros_colores || p.detalle != mostrada_.detalle ||
      p.flecha_menos != mostrada_.flecha_menos || p.flecha_mas != mostrada_.flecha_mas ||
      s_flechas_x(p) != flechas_x_) {
    mostrar_flechas(p, t);
  }
  if (todo || otros_colores || p.pista != mostrada_.pista) mostrar_pista(p, t);
  if (todo || p.opciones != mostrada_.opciones || p.seleccion != mostrada_.seleccion) {
    mostrar_puntos(p.opciones, p.seleccion, t);
  }
  // El tramo que gira: al llegar a CAMBIANDO, arriba (donde empieza); girar() lo mueve.
  if (todo || p.giro != mostrada_.giro) {
    lv_obj_set_hidden(giro_, !p.giro);
    giro_inicio_ = -1;
    mostrada_.giro = p.giro;
    girar(0);
  }
  // El plazo: al llegar a una página con él, el anillo lleno (plazo() lo va vaciando); al irse,
  // el indicador vacío (además de transparente, mostrar_colores()).
  if (todo || p.plazo != mostrada_.plazo || p.progreso != mostrada_.progreso) {
    plazo_grados_ = -1;
    mostrada_.plazo = p.plazo;
    if (p.plazo) {
      plazo(1.0f);
    } else if (p.progreso >= 0) {
      // El progreso (IMPRIMIENDO): lo hecho, desde el principio del anillo (120°) en el sentido de
      // las agujas del reloj; con 0, inicio = fin y no se dibuja nada.
      lv_arc_set_angles(anillo_, VISTA_ANILLO_INICIO, VISTA_ANILLO_INICIO + p.progreso);
    } else {
      lv_arc_set_angles(anillo_, VISTA_ANILLO_FIN, VISTA_ANILLO_FIN);
    }
  }
  mostrada_ = p;
  tema_ = &t;
  pintado_ = true;
}

void VistaPagina::plazo(float restante) {
  if (anillo_ == nullptr || !mostrada_.plazo) return;
  const int grados = pagina_plazo_grados(restante);
  if (grados == plazo_grados_) return;   // el mismo grado: nada que repintar
  plazo_grados_ = grados;
  // Lo que queda acaba siempre en el final del anillo (60°, a la vuelta siguiente: 420) y empieza
  // grados antes; lv_arc_set_angles() lo pasa a 0..360 y solo invalida la zona que cambia. Con 0,
  // inicio = fin: no se dibuja nada.
  const int32_t fin = VISTA_ANILLO_FIN + 360;
  lv_arc_set_angles(anillo_, fin - grados, fin);
}

void VistaPagina::mostrar_grafica(const GraficaPartida &g, const Tema &t) {
  if (icono_chico_ == nullptr) return;
  const bool ver = mostrada_.grafica && g.hay;
  lv_obj_set_hidden(base_, !ver);
  lv_obj_set_hidden(pie_grafica_, !ver);
  for (int j = 0; j < JUGADORES_MAX; j++) lv_obj_set_hidden(lineas_[j], !ver || j >= g.series);
  if (!ver) {
    grafica_pintada_ = false;
    return;
  }
  // La corona pequeña, en el acento de la página (el del ganador).
  lv_obj_set_style_image_recolor(icono_chico_, vista_color(pagina_colores(t, mostrada_).acento), 0);
  if (grafica_pintada_ && g == grafica_) return;
  static lv_point_precise_t s_puntos[JUGADORES_MAX][GRAFICA_PUNTOS];
  for (int j = 0; j < g.series && j < JUGADORES_MAX; j++) {
    for (int m = 0; m < g.puntos; m++) {
      s_puntos[j][m].x = 180 + g.x[m];
      s_puntos[j][m].y = 180 + g.y[j][m];
    }
    lv_line_set_points(lineas_[j], s_puntos[j], static_cast<uint32_t>(g.puntos));
    lv_obj_set_style_line_color(lineas_[j], vista_color(tema_color(t, g.color[j]).acento), 0);
  }
  lv_obj_set_style_line_color(base_, vista_color(t.texto), 0);
  lv_obj_set_style_line_opa(base_, t.opa_punto_inactivo, 0);
  lv_label_set_text(pie_grafica_, g.pie);
  lv_obj_set_style_text_color(pie_grafica_, vista_color(t.texto), 0);
  lv_obj_set_style_text_opa(pie_grafica_, t.opa_secundario, 0);
  grafica_ = g;
  grafica_pintada_ = true;
}

void VistaPagina::girar(uint32_t ms) {
  if (giro_ == nullptr || !mostrada_.giro) return;
  const int inicio = pagina_giro_inicio(ms);
  if (inicio == giro_inicio_) return;   // mismo sitio: nada que repintar
  giro_inicio_ = inicio;
  lv_arc_set_bg_angles(giro_, inicio, inicio + PAGINA_GIRO_TRAMO);
}

void VistaPagina::poner_marca(bool visible) {
  if (marca_menu_ == nullptr) return;
  lv_obj_set_hidden(marca_menu_, !visible);
}
