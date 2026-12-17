// pagina_mesa.h — Lo que pinta la mesa (la partida en FRENTE o MESA: todos a la vez), sin
// LVGL. El círculo va partido en sectores, uno por jugador (ui/mesa), separados por rayas
// negras de MESA_SEPARADOR_ANCHO px. Cada sector enseña el contador de la fila de la
// navegación, con lo que diga su definición (paso 38), con el fondo del jugador:
// - el número, centrado en su asiento (AsientoMesa::cx, cy); en blanco el del elegido y en
//   blanco atenuado (Tema::opa_atenuado, paso 54) los demás, que llevan además el fondo
//   atenuado hacia el negro (tema_atenuado);
// - encima, "Jn" en el acento del jugador;
// - solo el elegido: debajo del número, la etiqueta del contador ("VIDAS"; DefContador::
//   etiqueta_mesa) en el color de su tono, y su arco (mesa_arco) de MESA_ARCO_ELEGIDO px,
//   que mide el contador: lleno hasta su llenado en el color del medidor (tema_medidor) y
//   lo demás a opa_punto_inactivo. En MESA, la etiqueta es una imagen ya girada que
//   genera la placa al arrancar (paso 50, ui/etiquetas_mesa: etiqueta_contador dice cuál).
// Un jugador que ha perdido (Jugador::ha_perdido(): vidas, veneno o comandante) lleva en
// el rojo de letal "Jn", siempre; el número (opaco, también si no es el elegido: es un
// aviso, no se apaga), su etiqueta si es el elegido y el arco si letal (ver abajo). El arco:
// el del elegido, de MESA_ARCO_ELEGIDO px y midiendo; el de los demás, de MESA_ARCO_PERDIDO
// y entero. El fondo sigue siendo el suyo, como en la celda.
// Un contador en su meta (paso 49, SectorMesa::meta) lleva en el oro de Tema::meta lo
// mismo que el letal: el número (opaco), la etiqueta y el arco; "Jn", en su acento.
// Un contador por rival (COMANDANTE): el jugador de la navegación es la víctima y enseña
// su contador principal (sus vidas, con su etiqueta y su medidor), sin ser el elegido;
// cada rival enseña lo que le ha hecho a la víctima, y el elegido es el rival de la fila.
// Ahí el rojo del número dice que ESE valor es letal, no que el rival haya perdido
// (SectorMesa::letal); "Jn" sigue en rojo si ha perdido.
// Solo se ve la pareja (paso 41): los demás rivales (SectorMesa::apagado) van con el fondo y
// el texto apagados del tema, opacos y sin arco; se siguen pudiendo tocar. Un rival nunca
// lleva el arco por haber perdido: el suyo solo mide su daño.
// Mientras se gira la rueda (paso 36), en lugar de "VIDAS" el jugador de cada cápsula del
// cambio acumulado (ui/capsulas_cambio, paso 54: una, o dos en la pareja de un contador por
// rival con efecto, verde en quien ataca y roja en la víctima) la lleva en su sector, en el
// sitio de su etiqueta, que se oculta mientras (paso 54, R7: el centro de la mesa queda
// libre). Cada cápsula, Montserrat 24 en blanco sobre tema_cambio (paso 38). En FRENTE, la
// etiqueta del sector (SectorMesa::cambio); en MESA y DOS Y DOS, imágenes ya giradas hacia su
// jugador (PaginaMesa::capsulas, pose_capsula_en); en LISTA, en el sitio del título (en la
// pareja, paso 69.5, la del daño tapa el "Jn" de la víctima en su fila: ui/vista_lista).
// Aquí se decide qué texto lleva cada sector (SectorMesa) y qué colores le tocan
// (colores_sector); la vista (ui/vista_mesa) solo los copia a sus objetos.
// La lista (LISTA, paso 29) usa el mismo SectorMesa para cada fila (ui/mesa: mesa_fila)
// y sus propios colores (colores_fila) y medidas (lista_textos), al final.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include <stdint.h>
#include "../app/idioma.h"
#include "../app/juego.h"
#include "../app/partida.h"
#include "ancho_texto.h"
#include "capsulas_cambio.h"
#include "centro_mesa.h"
#include "fila_marcas.h"
#include "formato_contador.h"
#include "mesa.h"
#include "navegacion.h"
#include "pose_mesa.h"
#include "tema.h"

// Cada índice de color de la config (ConfigPartida::colores) es uno de la paleta del tema: si un
// día hay más colores en uno, hacen falta también en el otro (paso 73: venía de pagina_partida.h).
static_assert(TEMA_PALETA == CONFIG_COLORES, "un color del tema por cada uno de la config");

// Anchos, en px, de lo que no es texto.
constexpr int MESA_SEPARADOR_ANCHO = 3;   // las rayas entre sectores
constexpr int MESA_ARCO_ELEGIDO = 7;      // el arco del elegido
constexpr int MESA_ARCO_PERDIDO = 4;      // el de uno que ha perdido y no es el elegido

// Bytes del título de LISTA: una etiqueta de JUEGO_TEXTO_MAX y el '\0'.
constexpr int PAGINA_MESA_TITULO_TAM = JUEGO_TEXTO_MAX + 1;

// La píldora de la cabecera de LISTA (paso 69.4): en un contador atribuible (no por rival) con
// atacante (elegido o deducido del turno), quién ataca a la víctima, "ANA ATACA" / "ANA ATTACKS"
// (el nombre, SitioNombre::PildoraLista, o "Jn", + " " + Texto::Ataca), en lugar del título. Sin
// atacante (NADIE, o nadie deducido), oculta: se ve el título, como siempre. En un contador por
// rival (paso 69.5), siempre: la de quien ataca (el rival de la fila, nunca deducida), con el
// rótulo del contador encima (el título, en MESA_LISTA_ETIQUETA_DY). Una cápsula de
// MESA_LISTA_PILDORA_ALTO (ui/mesa) con las puntas redondas y un borde de
// MESA_LISTA_PILDORA_BORDE, centrada en x = 0 y en MESA_LISTA_PILDORA_CY (de −130 a −102); su
// ancho, el del texto más MESA_LISTA_PILDORA_PAD a cada lado (del borde de fuera a la tinta).
// Sus colores, los de tema_pildora(): el fondo del atacante y su acento; deducida,
// apagada; colores_pildora_lista()). El texto, en la Montserrat 20 o, si un nombre no cabe, todos
// en la 14 ("todos o ninguno"); si tampoco, "Jn" en la 20. Centrado en lo de dentro del borde
// (24 px), la tinta de las mayúsculas queda centrada sin subirla (MESA_LISTA_PILDORA_TEXTO_DY_20 = 0,
// la línea de 23 cabe en los 24): en la 20, 5 px libres arriba y
// abajo (la cola de la 'Q' cabe); en la 14, 7 (prueba_pagina_mesa). Lo más ancho (el peor nombre de la
// talla + " ATTACKS"), a r <= MESA_LISTA_PILDORA_RADIO_MAX con las puntas redondas
// (prueba_medidas_nombres).
constexpr int MESA_LISTA_PILDORA_BORDE = 2;
constexpr int MESA_LISTA_PILDORA_PAD = 10;
constexpr int MESA_LISTA_PILDORA_RADIO_MAX = 163;
constexpr int MESA_LISTA_PILDORA_TALLA = 20;
constexpr int MESA_LISTA_PILDORA_TALLA_PEQUENA = 14;
constexpr int MESA_LISTA_PILDORA_TEXTO_DY_20 = 0;
// Un nombre + " ATTACKS" + '\0': en bytes, con holgura.
constexpr int MESA_LISTA_PILDORA_TAM = NOMBRE_TAM + 9;
struct PildoraLista {
  bool visible = false;                      // en LISTA, en uno atribuible con atacante (y en
                                             // uno por rival, paso 69.5)
  char texto[MESA_LISTA_PILDORA_TAM] = "";   // "ANA ATACA", "J3 ATACA"
  int talla = MESA_LISTA_PILDORA_TALLA;      // la fuente del texto (20 o 14)
  int color = 0;                             // el del atacante (índice de la paleta)
  bool deducida = false;                     // el atacante sale del turno (más apagada)

  bool operator==(const PildoraLista &o) const;
};

// Lo que se pinta en el sector de un jugador.
struct SectorMesa {
  int jugador = 0;                              // 0 = J1
  int color = 0;                                // su color (índice de la paleta, de
                                                // la config de la partida)
  int valor = 0;                                // el contador que enseña (ver arriba)
  char numero[FORMATO_CONTADOR_TAM] = "";       // "40", "-5"
  char rotulo[NOMBRE_TAM] = "";                 // "J1".."J4" ("P1".."P4") o, en FRENTE y
                                                // LISTA (paso 62), su nombre
  int rotulo_talla = 24;                        // la talla del rótulo (paso 62: 24 o 14; la
                                                // misma en todos, ui/nombre_jugador)
  char etiqueta[FORMATO_ROTULO_TAM] = "";       // la etiqueta del contador que enseña,
                                                // su table_label: "VIDAS" ("LIFE"; solo
                                                // se ve si lleva_etiqueta)
  int etiqueta_contador = -1;                   // de qué contador es (su índice en la
                                                // definición): en MESA, cuáles de sus
                                                // imágenes (paso 50)
  bool elegido = false;                         // el de la navegación
  bool perdido = false;                         // Jugador::ha_perdido()
  bool letal = false;                           // el número en rojo: si ha perdido; en un
                                                // rival de un contador por rival, solo si
                                                // ese valor es letal
  bool meta = false;                            // el número en oro (paso 49): ese valor
                                                // está en su meta (y no es letal)
  bool victima = false;                         // con un contador por rival, el jugador de
                                                // la navegación (enseña el principal)
  bool rival = false;                           // con un contador por rival, cualquiera
                                                // que no sea la víctima
  bool apagado = false;                         // un rival que no es el elegido: fuera de
                                                // la pareja (paso 41)
  bool atacante = false;                        // paso 68.a, en LISTA, en un contador
                                                // atribuible: quien ataca a la víctima (el
                                                // elegido), con su fila atenuada (paso 69.4)
  bool atacada = false;                         // paso 69.4, en LISTA: la víctima (el
                                                // elegido) mientras hay atacante (la
                                                // píldora de la cabecera; paso 69.5, también
                                                // en la pareja): su borde, blanco
  bool numero_tono = false;                     // paso 69.5, en la pareja de LISTA: el
                                                // número (el daño), en el color de su tono
  TonoContador tono = TonoContador::Vidas;      // el del contador que enseña (Letal o
                                                // Meta con ese valor)
  bool lleva_etiqueta = false;                  // si se ve la etiqueta: el elegido y la
                                                // víctima, salvo mientras llevan una
                                                // cápsula en FRENTE, MESA y DOS Y DOS (en
                                                // LISTA no se ve: es de las filas)
  char cambio[FORMATO_CAMBIO_TAM] = "";         // su cápsula en FRENTE ("+3", "−3"), o ""
  bool cambio_malo = false;                     // si es mala: su fondo
  bool lleva_cambio = false;                    // si se ve: solo en FRENTE (en las demás,
                                                // PaginaMesa::capsulas)
  int llenado = 0;                              // su medidor, en milésimas
                                                // (formato_llenado; ver pagina_mesa)

  bool operator==(const SectorMesa &o) const;
};

// Lo que pinta la mesa entera: un sector por jugador (los de más allá de jugadores no
// cuentan, ni en operator==).
struct PaginaMesa {
  Disposicion disposicion = Disposicion::Frente;
  Idioma idioma = IDIOMA_DEFECTO;   // el de los textos: MESA elige sus imágenes con él
  int jugadores = 0;
  int elegido = 0;
  SectorMesa sectores[JUGADORES_MAX];
  // Las cápsulas del cambio acumulado de MESA, DOS Y DOS y LISTA (ui/capsulas_cambio, paso
  // 54): cada una con su jugador. En FRENTE, vacía (las lleva cada sector).
  CapsulasCambio capsulas;
  // El centro de la mesa (paso 55, ui/centro_mesa): en FRENTE, MESA y DOS Y DOS, el círculo
  // con el icono de la fila y, en la pareja, la punta y la muesca. En LISTA, sin ver.
  CentroMesa centro;
  // El botón de abajo de LISTA (paso 57, ui/centro_mesa): abre el menú radial. En las mesas, el
  // centro hace de botón (sin ver).
  BotonPartida boton;
  // El título de LISTA: la etiqueta del contador de la fila ("VENENO", "CMDR"). En su tono,
  // sin Letal: es la fila, no un valor.
  char titulo[PAGINA_MESA_TITULO_TAM] = "";
  TonoContador titulo_tono = TonoContador::Vidas;
  // La píldora de la cabecera de LISTA (paso 69.4, ver arriba): con ella, el título no se ve
  // (en la pareja, paso 69.5, sí: va encima).
  PildoraLista pildora;
  // LISTA en un contador por rival (paso 41; paso 69.5, al revés): quien ataca arriba, en la
  // píldora, y una fila por cada una de sus víctimas (todos los demás). filas y fila_jugador
  // valen en todas: sin pareja, una fila por jugador, en orden.
  bool pareja = false;
  int filas = 0;
  int fila_jugador[JUGADORES_MAX] = {};         // de quién es cada fila, de arriba abajo
  // Paso 70.8, en LISTA: las marcas de cada fila (la del índice de fila_jugador), detrás de su
  // nombre (pagina_mesa_poner_marcas). En las mesas van aparte (ui/marcas_mesa).
  FilaMarcas marcas_lista[JUGADORES_MAX];

  bool operator==(const PaginaMesa &o) const;
};

// La mesa de la partida p en el contador de nav (ver arriba); el elegido, el jugador de nav
// (en un contador por rival, el rival de nav; nav.jugador() es la víctima; en la pareja de
// LISTA, paso 69.5, la víctima: es su fila la que se elige). El llenado de
// cada uno es su medidor (formato_llenado: en vidas, en Magic, vidas · 1000 / vidas de
// inicio de la config de la partida, acotado a 0..1000: con más vidas que al empezar,
// lleno, el tramo no puede pasarse; y 0 si ha perdido, por la causa que sea: con 10 de
// veneno y 40 vidas, el tramo vacío dice que está fuera). Redondea hacia abajo, como
// mesa_tramo_hasta.
// Los textos ("Jn" y la etiqueta del contador, su table_label: "VIDAS"), en el idioma i:
// los pintan FRENTE y LISTA; MESA (Disposicion::Alrededor), sus imágenes ya giradas: "Jn",
// las del script; la etiqueta, las que genera la placa (etiqueta_contador, paso 50).
// capsulas son las del cambio acumulado (GestorPantallas::capsulas()): cada una en el sector
// de su jugador, en lugar de su etiqueta (ver arriba). La otra forma, con los cambios
// (GestorPantallas::cambio() y cambio_efecto()), las calcula con capsulas_cambio().
// alerta (paso 57): la fase de la batería crítica del parpadeo (centro_alerta), en el centro de
// la mesa o en el botón de abajo.
// ancho (paso 62): cómo se miden los nombres (ui/nombre_jugador, "todos o ninguno"): en FRENTE
// y en LISTA (paso 69.5: también en la pareja, las filas de las víctimas), el rótulo de cada uno
// es su nombre en la 24 o en la 14 si caben todos en alguna; si no, o sin ancho, "Jn" en la 24,
// como siempre. En MESA y DOS Y DOS (sus imágenes, ui/nombres_mesa), "Jn". También mide el
// rótulo de la pareja de LISTA (MESA_LISTA_PAREJA_ROTULO_MAX; sin ancho, el nombre).
// atacante (paso 68): el de la fila, para la punta y la muesca del centro (GestorPantallas::
// atacante()) y, en LISTA (paso 68.a), para marcar su fila (SectorMesa::atacante).
PaginaMesa pagina_mesa(const Partida &p, const Navegacion &nav, Idioma i,
                       const CapsulasCambio &capsulas = CapsulasCambio{}, bool alerta = false,
                       const IndicadorTurno &turno = IndicadorTurno{},
                       AnchoTexto ancho = nullptr, const AtacanteFila &atacante = {});
PaginaMesa pagina_mesa(const Partida &p, const Navegacion &nav, Idioma i, int cambio,
                       int cambio_efecto = 0);

// Colores de un sector, como 0xRRGGBB (los da el tema; la vista no tiene colores).
struct ColoresSector {
  uint32_t fondo;          // el del jugador; atenuado (tema_atenuado) si no mide;
                           // mesa_apagado_fondo si apagado
  uint32_t separador;      // las rayas a sus lados (las mismas en todos)
  uint32_t numero;         // blanco; mesa_apagado_texto si apagado; letal si SectorMesa::letal
                           // y meta si SectorMesa::meta
  uint8_t numero_opa;      // 255 el elegido, la víctima, un apagado, letal y meta;
                           // opa_atenuado los demás
  uint32_t rotulo;         // "Jn": el acento del jugador; mesa_apagado_texto si apagado;
                           // letal si ha perdido
  uint32_t etiqueta;       // "VIDAS": en el color de su tono…
  uint8_t etiqueta_opa;    // …con su opacidad; letal (o meta) y opaco si
                           // SectorMesa::letal (o meta)
  bool arco_visible;       // el elegido, la víctima o el que ha perdido (no un rival)
  uint32_t arco;           // el color del medidor; letal si ha perdido o es letal; meta
                           // en la meta
  int arco_ancho;          // MESA_ARCO_ELEGIDO o MESA_ARCO_PERDIDO (0 si no se ve)
  uint8_t arco_vacio_opa;  // lo vacío: opa_punto_inactivo si mide; 255 (entero) si no
  uint32_t cambio;         // el fondo de la cápsula del cambio acumulado (tema_cambio: su
                           // color, también si ha perdido)
  uint32_t cambio_texto;   // su texto: blanco
};

// Los colores del sector s en el tema t.
ColoresSector colores_sector(const SectorMesa &s, const Tema &t);

// --- Medidas de los textos del sector ---
// El número va en una fuente de solo dígitos (Montserrat SemiBold con '-' y '0'..'9',
// como las montserrat_mesa_*), más pequeña cuantos más jugadores (los sectores son más
// estrechos): montserrat_mesa_58 con 2 y 3 y montserrat_mesa_52 con 4
// (terceros/montserrat/README.md). Desde el paso 55 tienen que dejar libre el centro de la
// mesa (MESA_CENTRO_LIBRE, ui/mesa): hasta el 54 eran la 72, la 64 y la 52, las más grandes
// con las que cabía cualquier valor de vidas (de JUEGO_VALOR_MIN a JUEGO_VALOR_MAX; el más
// ancho, "444") en su sector. prueba_pagina_mesa comprueba que con cada una cabe y no entra
// en el centro.
constexpr int MESA_TALLA_2 = 58;
constexpr int MESA_TALLA_3 = 58;
constexpr int MESA_TALLA_4 = 52;

// Alto de la tinta de los dígitos de cada fuente de solo dígitos (de la mesa, la lista y el
// foco de la pareja), medido sobre sus glifos (box_h y ofs_y de su glyph_dsc, que
// lv_font_conv recorta a la tinta). Con solo dígitos y '-', lv_font_conv hace la línea tan
// alta como la tinta: va de 0 a line_height (base_line 1), así que la etiqueta centrada
// centra también la tinta. "0", "6", "8" y "9" la llenan entera; los demás dejan como mucho
// 1 px libre arriba o abajo. prueba_pagina_mesa lo compara con las fuentes.
constexpr int MESA_NUMERO_ALTO_72 = 53;
constexpr int MESA_NUMERO_ALTO_64 = 47;
constexpr int MESA_NUMERO_ALTO_58 = 42;
constexpr int MESA_NUMERO_ALTO_52 = 38;
// El de la talla (72, 64, 58; cualquier otra, la 52).
constexpr int mesa_numero_alto(int talla) {
  return talla == 72 ? MESA_NUMERO_ALTO_72
       : talla == 64 ? MESA_NUMERO_ALTO_64
       : talla == 58 ? MESA_NUMERO_ALTO_58
                     : MESA_NUMERO_ALTO_52;
}

// Lo que se deja, en px, entre la tinta de "Jn" y la del número, y entre la del número y
// la de "VIDAS".
constexpr int MESA_TEXTOS_HUECO = 8;

// Dónde van los textos de un sector, en vertical, respecto a su asiento (cy): el centro
// de la tinta de cada uno (la vista lo pasa a la caja de su etiqueta con las medidas de
// su fuente). Todos centrados en x = cx.
// "Jn" va en la Montserrat 24 (tinta de 17 px: de 5 a 22 en su línea de 27) y "VIDAS" en
// la Montserrat 14 (10 px: de 3 a 13 en su línea de 16).
constexpr int MESA_JN_ALTO = 17;
constexpr int MESA_ETIQUETA_ALTO = 10;
// El cambio acumulado, en la Montserrat 24 (dígitos y "+": 17 px de tinta, como "Jn";
// el "−" es más bajo), en el sitio de "VIDAS": con lo de arriba de su tinta donde lo de
// arriba de "VIDAS" (centro 3,5 px más abajo, redondeado a 4 hacia fuera del número). Su
// cápsula, con el alto de la línea (FORMATO_CAPSULA_ALTO), queda más cerca del número
// que la tinta: prueba_pagina_mesa mide la caja.
constexpr int MESA_CAMBIO_ALTO = 17;
struct TextosMesa {
  int talla;          // px de la fuente del número
  int numero_alto;    // alto de la tinta de sus dígitos (mesa_numero_alto())
  int numero_dy;      // centro de la tinta del número (0: en el asiento)
  int rotulo_dy;      // centro de la tinta de "Jn", por encima
  int etiqueta_dy;       // centro de la tinta de "VIDAS", por debajo
  int cambio_dy;      // centro de la tinta del cambio acumulado, en el sitio de "VIDAS"
};

// Las medidas de los textos con jugadores (normalizados a [MESA_JUGADORES_MIN,
// JUGADORES_MAX], como en mesa_asiento), en FRENTE. En MESA (Disposicion::Alrededor)
// los textos van girados, en imágenes ya hechas: sus tallas y su sitio los da
// ui/pose_mesa.
TextosMesa mesa_textos(int jugadores);

// --- LISTA: una fila por jugador (paso 29) ---
// Toda la pantalla en el fondo de la sección Neutro (gris oscuro: la lista no es de
// ningún jugador) y, arriba, el título (PaginaMesa::titulo: "VIDAS", "CMDR") en el
// color de su tono (mientras se gira la rueda, en su sitio, la cápsula del cambio
// acumulado). En cada fila, "Jn" a la izquierda en el acento de su jugador y el número a
// la derecha: en blanco el del elegido y en blanco apagado (opa_apagado) los
// demás. Solo el elegido va en una píldora (radio alto / 2) con el fondo de su jugador y
// un borde de MESA_FILA_BORDE px en su acento. Quien ha perdido lleva en letal "Jn" y, si
// es el elegido, el borde; la píldora sigue en su fondo. El número, en letal y opaco con
// SectorMesa::letal. El anillo, un tramo por jugador (mesa_tramo) en el color del medidor
// (tema_medidor; letal si ha perdido o es letal): lo lleno (hasta mesa_tramo_hasta con su
// llenado) opaco y lo vacío a opa_punto_inactivo, como un punto vacío.
// En un contador por rival (paso 69.5; desde el 41 hasta el 69.4, la víctima arriba en una
// píldora fija, "J1 / 31 VIDAS", y sus rivales en las filas): arriba, quien ataca (el rival de
// la fila) en la píldora de la cabecera ("ANA ATACA", PaginaMesa::pildora, en el mismo sitio que
// en VIDAS) y, encima, el rótulo del contador (PaginaMesa::titulo: su nombre, "COMANDANTE", si
// cabe en MESA_LISTA_PAREJA_ROTULO_MAX; si no, su etiqueta de la mesa, "CMDR"), en
// MESA_LISTA_ETIQUETA_DY; y sus víctimas, todos los demás, en filas (mesa_fila_rival) y en
// tramos (mesa_tramo_rival), cada una con lo que le ha hecho quien ataca, el número en el color
// de su tono (SectorMesa::numero_tono: el ámbar de COMANDANTE, sin elegir a opa_secundario; letal
// en rojo). La víctima (el
// elegido) va en su píldora con el borde blanco (SectorMesa::atacada). En una víctima, "Jn" va en
// letal si ha perdido, pero el borde y el tramo solo si su daño es letal: miden ese daño, no a
// ella.
// Paso 69.4, en un contador atribuible (VIDAS, VENENO) con atacante: arriba, en lugar del título,
// la píldora "ANA ATACA" (PaginaMesa::pildora); la fila del atacante (SectorMesa::atacante) lleva
// también su píldora, pero atenuada: su fondo hacia el negro (tema_atenuado, como quien no mide en
// la mesa) y sin borde (el del color del fondo), con "Jn" en su acento y el número apagado, como
// los demás; y la víctima (el elegido, SectorMesa::atacada), el borde en blanco en lugar de su
// acento (letal o meta, si toca, siguen mandando). Sin atacante (NADIE, o nadie deducido), como
// siempre. Hasta el 69.4 (68.a), la fila del atacante iba hueca, en el fondo de la pantalla con el
// borde en su acento (deducido, más apagado).

constexpr int MESA_FILA_BORDE = 2;   // el borde de la píldora del elegido, en px
// El trazo de cada tramo del anillo, en px: de r = 166 a 174 (el borde de fuera, el de
// todos los anillos), 3 px por fuera de lo que pinta la lista (r <= 163).
constexpr int MESA_TRAMO_ANCHO = 8;

struct ColoresFila {
  uint32_t pantalla;        // el fondo de toda la pantalla: el de Neutro (igual en todas)
  bool pildora_visible;     // el elegido y (paso 68.a) el atacante
  uint32_t pildora;         // el fondo del jugador; el del atacante, atenuado (paso 69.4)
  uint32_t borde;           // el acento del jugador; letal si ha perdido (en un rival, si
                            // es letal); la víctima con atacante, blanco; el atacante, el
                            // de su píldora (sin borde)
  uint32_t rotulo;          // "Jn": el acento; letal si ha perdido
  uint32_t numero;          // blanco (paso 69.5: con numero_tono, el color de su tono);
                            // letal si SectorMesa::letal; meta si SectorMesa::meta
  uint8_t numero_opa;       // 255 el elegido, letal y meta; opa_apagado los demás (con
                            // numero_tono, paso 69.5, opa_secundario)
  uint32_t tramo;           // el del medidor, lleno y vacío; letal si ha perdido (en un
                            // rival, no) o es letal
  uint8_t tramo_opa;        // lo lleno: opaco
  uint8_t tramo_vacio_opa;  // lo vacío: opa_punto_inactivo
};

// Los colores de la fila s en el tema t.
ColoresFila colores_fila(const SectorMesa &s, const Tema &t);

// El color del título de la lista en el tema t: el de su tono (titulo_tono), con su
// opacidad.
ColorTono lista_titulo_color(const PaginaMesa &p, const Tema &t);

// Los de la píldora de la cabecera (paso 69.4): tema_pildora() con su atacante y si es deducida.
ColoresPildora colores_pildora_lista(const PaginaMesa &p, const Tema &t);

// Medidas de los textos de la lista. El número va en las mismas fuentes de la mesa, sin
// fuentes nuevas: montserrat_mesa_64 con 2 jugadores y montserrat_mesa_52 con 3 y 4 (la
// 40 integrada se quedaría pequeña en filas tan anchas). "Jn" en la Montserrat 24 (tinta
// de MESA_JN_ALTO px, centrada en su línea) y el título en la 14.
// En x, "Jn" empieza (el borde izquierdo de su etiqueta) a MESA_LISTA_TEXTO_MARGEN px
// del borde izquierdo de la fila y el número acaba (el derecho de la suya, alineado a la
// derecha) a lo mismo del derecho; en y, los dos centrados en la cy de su fila (la tinta
// de las dos fuentes está centrada en su línea). prueba_pagina_mesa comprueba, con todos
// los valores de JUEGO_VALOR_MIN a JUEGO_VALOR_MAX, que entre "Jn" y el número quedan
// 12 px o más, que la tinta queda a 4 px o más por dentro del borde de la píldora y a r <= 163.
constexpr int MESA_LISTA_TALLA_2 = 64;
constexpr int MESA_LISTA_TALLA_3 = 52;
constexpr int MESA_LISTA_TALLA_4 = 52;
constexpr int MESA_LISTA_TEXTO_MARGEN = 24;

struct TextosLista {
  int talla;                    // px de la fuente del número
  int numero_alto;              // alto de la tinta de sus dígitos (mesa_numero_alto())
  int rotulo_x;                 // borde izquierdo de la etiqueta de "Jn" (px, respecto al centro)
  int numero_x;                 // borde derecho de la del número
  int fila_cy[JUGADORES_MAX];   // centro de la tinta de los dos en cada fila (0 si no juega)
  int titulo_dy;                // centro de la tinta del título (MESA_LISTA_TITULO_DY)
  int capsula_dy;               // centro de la cápsula de su sitio (paso 69.5: en la pareja,
                                // MESA_LISTA_PAREJA_CAPSULA_DY, algo más arriba)
};

// Las medidas con jugadores (normalizados a [MESA_JUGADORES_MIN, JUGADORES_MAX]).
TextosLista lista_textos(int jugadores);

// Las marcas en LISTA (paso 70.8): en cada fila, detrás de su nombre medido (con ancho; sin él, nada),
// a MESA_LISTA_MARCAS_AIRE px de él y a MESA_LISTA_MARCAS_PASO px entre sí, a 20 px; solo las que
// caben antes del número de esa fila, contado con su número de cifras como si todas fueran la más
// ancha (lista_numero_ancho, con el mismo aire): al girar la rueda no se mueven hasta que el número
// gana una cifra.
// En la fila donde va una cápsula del cambio (que tapa su nombre), ninguna mientras se ve.
constexpr int MESA_LISTA_MARCAS_PASO = 22;
constexpr int MESA_LISTA_MARCAS_AIRE = 8;
// Lo que se le guarda en su fila a un número de cifras caracteres (1 a 3, contando el '-') en la
// fuente de la mesa de esa talla (72, 64, 58 o 52), en px: el avance de "4" repetido, el glifo más
// ancho, más 2 de holgura (prueba_pagina_mesa mide que ningún número de esas cifras pasa de ahí).
int lista_numero_ancho(int talla, int cifras);
// Pone en x (de pagina_mesa(), en LISTA) las marcas de cada fila con los marcadores e, midiendo los
// nombres con ancho. Fuera de LISTA, o sin ancho, no hace nada.
void pagina_mesa_poner_marcas(PaginaMesa &x, const Partida &p, const EstadoMarcadores &e,
                              AnchoTexto ancho);

// Las cápsulas de LISTA (paso 54): cuál va en el sitio del título y, en la pareja de un
// contador por rival con efecto (el daño de comandante), cuál va en una fila.
// - Sin pareja, la única, en el sitio del título (TextosLista::titulo_dy), como antes. Paso
//   69.4: con la píldora de la cabecera, en la fila de la víctima (el sitio de su etiqueta, R7),
//   tapando su "Jn" como la de quien ataca en la pareja, si caben ella y el número: con el cambio
//   y el valor de dos cifras como mucho (de −99 a +99; prueba_pagina_mesa mide que, así, quedan
//   12 px o más hasta el número). Si no (unas vidas de tres cifras o un cambio de 100 o más), en
//   el sitio del título, tapando la píldora mientras se gira (CapsulasLista::tapa_pildora).
// - En la pareja (paso 69.5), la del daño (la primera, ui/capsulas_cambio: en LISTA, de la
//   víctima y con su color) en la fila de la víctima, tapando su "Jn" (que se oculta mientras),
//   con la misma regla de cifras: su borde izquierdo FORMATO_CAPSULA_PAD px antes de donde
//   empieza "Jn", para que su texto empiece donde el de "Jn". La de su efecto (la segunda, sus
//   vidas), en el sitio del rótulo ("COMANDANTE", que se oculta mientras; la píldora de quien
//   ataca sigue), en MESA_LISTA_PAREJA_CAPSULA_DY. Si la del daño no cabe en la fila, va ella
//   arriba y la del efecto no se ve. Hasta el 69.4, la de quien ataca (verde) en su fila y la de
//   la víctima encima de su píldora.
struct CapsulasLista {
  const CapsulaCambio *titulo = nullptr;   // la del sitio del título (nullptr: ninguna)
  const CapsulaCambio *fila = nullptr;     // la de una fila (nullptr: ninguna)
  int hueco = -1;                          // en qué fila (el índice de fila_jugador)
  int x = 0;                               // su borde izquierdo, px respecto al centro
  int cy = 0;                              // su centro, en y
  bool tapa_pildora = false;               // paso 69.4: la del título va encima de la píldora
                                           // de la cabecera, que se oculta mientras
};
// Las de p (los punteros, a p.capsulas: valen mientras viva p).
CapsulasLista lista_capsulas(const PaginaMesa &p);

// Las de las filas de una fila por rival (paso 41; desde el 69.5, las víctimas de quien ataca;
// rivales acotado a 1..3): con 1, en la 64; con 2 y 3, en la 52. titulo_dy es
// MESA_LISTA_ETIQUETA_DY y capsula_dy, MESA_LISTA_PAREJA_CAPSULA_DY.
constexpr int MESA_LISTA_RIVALES_TALLA_1 = 64;
constexpr int MESA_LISTA_RIVALES_TALLA = 52;
TextosLista lista_textos_rivales(int rivales);
