// pagina_scrolls.h — Las páginas de los scrolls (Scrolls, fases 4 y 5), sin LVGL: la lista de los
// del juego activo (HERRAMIENTAS › SCROLLS al tocar), la página de cada uno con las copias,
// IMPRIMIENDO y el fallo. Son PaginaMenu (ui/pagina_menu.h) en la sección Herramientas: las pinta
// vista_pagina, como las demás, con dos cosas suyas: el rótulo en una talla menor si el nombre o el
// motivo no caben en la 32 (talla_rotulo, pagina_talla_que_cabe()) y el anillo como progreso
// (progreso). La página HERRAMIENTAS › SCROLLS y la de DISPOSITIVO › IMPRESORA están en
// pagina_menu (pagina_herramientas() y pagina_impresora()).
// Los gestos (los decide el gestor, ui/gestor_pantallas): en la lista, girar o deslizar cambia de scroll (con tope y
// Doble en las puntas) y tocar abre su página; en ella, girar elige las copias (de 1 a
// TRABAJO_COPIAS_MAX, con tope) y tocar imprime; mantener vuelve atrás, y nunca borra. En
// IMPRIMIENDO, mantener para; tocar no hace nada. En el fallo, tocar repite y mantener vuelve.
// El nombre de un scroll: el de su cabecera (hasta SCROLL_NOMBRE_MAX bytes de 0x20 a 0x5F) o, si
// no se lee, su id en mayúsculas.
// No depende de nada: se prueba en el PC (pruebas/prueba_pagina_scrolls.cpp), con las fuentes
// reales.

#pragma once

#include "../app/scrolls.h"
#include "../app/scrolls_campos.h"
#include "../app/trabajo_impresion.h"
#include "ancho_texto.h"
#include "pagina_menu.h"

static_assert(SCROLL_NOMBRE_MAX < PAGINA_ROTULO_TAM, "el nombre de un scroll no cabe en el rótulo");
static_assert(SCROLL_ID_MAX < PAGINA_ROTULO_TAM, "el id de un scroll no cabe en el rótulo");

// El nombre con que se ve un scroll (ver arriba).
void scroll_nombre_pagina(const FichaScroll &s, char (&salida)[PAGINA_ROTULO_TAM]);

// Su largo en milímetros, redondeado (8 filas por mm, como la impresora): 200 filas, 25 MM. Al
// menos 1.
int scroll_mm(int alto);

// La página del scroll s en la lista: el ticket, su nombre de rótulo (en la talla que quepa,
// medido con ancho) y, de subtítulo, su largo, "25 MM" (si no se lee, "ILEGIBLE"; hasta el paso
// 82.3, con "1 / 3 · " delante). Sin flechas. Los puntos (uno por scroll, con la ventana de 5 del
// paso 84.2) los pone el gestor.
PaginaMenu pagina_scroll_lista(const FichaScroll &s, Idioma i, AnchoTexto ancho);

// La página del scroll s al abrirlo: el ticket, su nombre de rótulo, de valor las copias (la 40,
// de 1 a TRABAJO_COPIAS_MAX; fuera, se acotan) con sus flechas (apagada la del tope), "COPIAS"
// debajo (pie, la 24) y "TOCA: IMPRIMIR" (aviso, la 14). Con la pista "gira el borde", que pone el
// gestor (pagina_poner_pista()).
PaginaMenu pagina_scroll_copias(const FichaScroll &s, int copias, Idioma i, AnchoTexto ancho);

// La página de un campo c que se elige en la placa (0.83.0; los «al azar» no tienen): el ticket, el
// nombre del scroll de rótulo, de valor v escrito como en el papel (campo_formato()) y pasado a las
// letras de la pantalla (campo_rotulo_pantalla(): mayúsculas, con tildes y Ñ), en la talla mayor de
// PAGINA_TALLAS_VALOR en que quepa entre las flechas (PAGINA_RUEDA_VALOR_MAX; si ni en la 20,
// cortado con "..."), con sus flechas (apagada la del tope); de pie, el nombre del campo (o
// "CAMPO n"), en la 24 o la 20 (si no, cortado), y "TOCA: IMPRIMIR". Los puntos los pone el gestor.
PaginaMenu pagina_scroll_campo(const FichaScroll &s, const CampoScroll &c, int32_t v, Idioma i,
                               AnchoTexto ancho);

// Un texto de la pantalla en la talla mayor de tallas que quepa en max_px (medido con ancho); si
// no cabe en ninguna, en la última, cortado con "..." (sin partir una letra) hasta que quepa. Da
// la talla. Pura: la usan las páginas de los campos (0.83.0).
int pagina_texto_que_cabe(const char *utf8, const int *tallas, int n_tallas, int max_px,
                          AnchoTexto ancho, char (&salida)[PAGINA_TEXTO_TAM]);

// IMPRIMIENDO: la impresora de icono, el nombre del scroll s de rótulo y, de subtítulo, en qué
// está el trabajo: "CONECTANDO" (Preparando y Conectando), "BUSCANDO" o "IMPRIMIENDO" (Enviando,
// y también Quieta o Cerrando: lo último que se vio). Con más de una copia, "2 DE 3" debajo
// (texto2: copia de copias; sube PAGINA_DOS_LINEAS_SUBIR, como SIN JUEGOS). Hasta que conecta, el
// tramo da vueltas por el anillo (giro, como CAMBIANDO); enviando, el anillo se llena con
// progreso (0..1, el de TrabajoImpresion::progreso()). Debajo, "MANTÉN: PARAR" (pie, la 24).
// valor (0.83.0): lo sorteado para la copia que sale (UTF-8 del papel; "" sin campos al azar): con
// varias copias, "2 DE 3 · 700" si cabe en la 24 (si no, "2 DE 3"); con una, solo "700".
PaginaMenu pagina_scroll_imprimiendo(const FichaScroll &s, FaseTrabajo fase, int copia,
                                     int copias, float progreso, const char *valor, Idioma i,
                                     AnchoTexto ancho);

// El fallo f de un trabajo (Ninguno no debería llegar: sin rótulo): el aviso de icono, el motivo de
// rótulo ("SIN PAPEL", "WEB CONECTADA"…, en la talla que quepa) y, de subtítulo, el nombre de la
// impresora (en mayúsculas, pagina_nombre_impresora(); sin él, nada). Un nombre anunciado de más de
// 280 px en la 24 lo corta LVGL con "..." (las de verdad, "X6h-197A" o "MXW01", caben de sobra).
// Debajo, "TOCA: REPETIR" (aviso, la 14).
PaginaMenu pagina_scroll_fallo(FalloTrabajo f, const char *impresora, Idioma i, AnchoTexto ancho);
