// pagina_menu.h — Lo que pinta una opción de un menú a pantalla completa, sin LVGL.
// En el rediseño de los menús (paso 18), cada opción de un carrusel ocupa toda la
// pantalla: el fondo y el anillo del color de su sección (ui/tema.h), un icono grande,
// el rótulo y, debajo, un detalle (un subtítulo, un valor o una barra de nivel). A la
// derecha, una columna de puntos dice en cuál se está. La vista (vista_pagina) recibe
// una PaginaMenu ya preparada y solo la copia a sus objetos.
// Los textos salen de ui/textos en el idioma que se pasa a cada pagina_*() (paso 34; el
// gestor pasa el de los ajustes en edición): la vista no compone ninguno.
// No depende de nada: se prueba en el PC (pruebas/).
//
// Medidas: los anchos de los textos son los que mide LVGL, la suma de los avances de
// los glifos de las fuentes de los textos (montserrat_texto_*, paso 33: los de ASCII,
// los mismos que los de las Montserrat integradas), con su kerning, cada uno redondeado a píxeles
// enteros (lv_font_get_glyph_width). pruebas/prueba_pagina_menu.cpp mide así cada texto
// de las páginas, con las tablas de las fuentes (pruebas/medida_fuente), y comprueba que
// cabe.
// Los puntos van en x = 148 desde el centro, así que el texto, centrado, tiene como
// mucho 280 px (de -140 a +140), a 4 px del punto activo (8 de ancho: de 144 a 152).
// - Rótulo (Montserrat 32): "NUEVA PARTIDA" 272, "HERRAMIENTAS" 265, "COMANDANTE" 245,
//   "DISPOSITIVO" 214, "JUGADORES" 206, "CONTINUAR" 202, "FORMATO" 169, "ATENUAR" 159,
//   "MONEDA" 154, "VENENO" 143, "BATERÍA" 142, "APAGAR" 139, "BRILLO" 122, "DADO" 102,
//   "VIDAS" 101, "SALIR AL MENÚ" 258, "REINICIAR" 169, "SEGUIR" 124, "DESCARTAR" 200,
//   "TERMINAR" 176, "CORREGIR" 175, "EMPATE" 136, "JUGADOR 1" 186, "JUGADOR 2" 192,
//   "JUGADOR 3" 192, "JUGADOR 4" 195, "VISTA" 93, "COLORES" 160, "COLOR J1" 156,
//   "COLOR J2" 162, "COLOR J3" 162, "COLOR J4" 165, "IDIOMA" 127.
//   ("CONFIGURACION", el nombre de antes de AJUSTES, medía 288, y "VOLVER AL MENÚ", el de
//   antes de SALIR AL MENÚ, 295: no cabían.) La tilde no cambia el ancho: Í, Ú y Á
//   avanzan lo mismo que I, U y A.
// - Subtítulo (Montserrat 24): "PANTALLA E IDIOMA" 254, "JUGADORES Y VIDAS" 261,
//   "PARTIDA A MEDIAS" 239, "DADOS Y SORTEOS" 238 ("DICE AND DRAWS" 226), "A LA PARTIDA" 172, "CARA O CRUZ" 171,
//   "DESDE CERO" 163, "SE GUARDA" 148, "D20" 50, "GANA LA PARTIDA" 229, "SEGUIR JUGANDO"
//   227, "VOLVER AL MENÚ" 222, "SE BORRA" 127, "NADIE EN PIE" 169. El resumen de
//   NUEVA PARTIDA va de "2 JUG / 1 VIDA" (167) a "4 JUG / 999 VIDAS" (220); "4 JUG / 40
//   VIDAS", 207.
// - Valor (Montserrat 40): el más ancho es "FRENTE" (VISTA), 165; "NUNCA" 155, "10 MIN"
//   136, "FOCO" 121, "MESA" 119, "LISTA" 111, "1 MIN" 109, "UNO" 99, "30 S" 86, "999" 75 (las vidas van de 1 a
//   999: nunca hay signo; "-99" mediría 65), "NO" 67, "SÍ" 37, "4" 27. Los colores de
//   COLOR de cada jugador: "TURQUESA" 231, "VIOLETA" 176, "FUCSIA" 152, "ARENA" 147, "PLATA" 132,
//   "ROSA" 117, "AZUL" 111, "LIMA" 103. IDIOMA: "ESPAÑOL" 199, "ENGLISH" 185. Todos caben
//   con holgura en los 280.
// - "Jn" en los círculos de COLORES (Montserrat 14): "J1" 12, "J2" 15, "J3" 15, "J4" 16;
//   caben de sobra en un círculo de 42 (36 por dentro del borde). En inglés, "P1".."P4".
// Las medidas de arriba son las del español; prueba_pagina_menu mide las páginas en los
// dos idiomas (y prueba_textos, toda la tabla).
// - Barra de niveles (el BRILLO, en vez del valor): PAGINA_NIVELES_MAX segmentos de
//   36×12 con 6 de hueco, 204 px con 5 (de -102 a +102), ver más abajo.

#pragma once

#include <stddef.h>
#include "../app/ajustes_pantalla.h"
#include "../app/config_partida.h"
#include "../app/trabajo_impresion.h"   // FalloTrabajo
#include "../app/idioma.h"
#include "../app/partida.h"
#include "../app/tirada.h"
#include "../app/turnos.h"
#include "ancho_texto.h"
#include "carrusel.h"
#include "menu.h"
#include "tema.h"

// Icono grande de una página. Qué dibujo es cada uno lo decide la vista.
enum class IconoMenu {
  Ninguno,
  Play,          // CONTINUAR y SEGUIR
  Mas,           // NUEVA PARTIDA
  D20,           // HERRAMIENTAS
  Deslizadores,  // DISPOSITIVO
  D6,            // DADO
  Moneda,        // MONEDA
  Jugadores,     // JUGADORES y EMPATE (fin de la partida)
  Corazon,       // VIDAS
  Gota,          // VENENO
  Corona,        // COMANDANTE y el ganador (fin de la partida)
  Sol,           // BRILLO
  Luna,          // ATENUAR
  Encendido,     // APAGAR
  Bateria,       // BATERÍA
  Reiniciar,     // REINICIAR
  Casa,          // SALIR AL MENÚ y TERMINAR
  Atras,         // NO y CORREGIR (TURNO ATRÁS lleva Deshacer)
  Papelera,      // SÍ (borrar la partida) y DESCARTAR
  Cartas,        // FORMATO
  Rejilla,       // VISTA (cómo se ve la partida)
  Paleta,        // COLORES y COLOR (el color de cada jugador, dentro de él)
  Contadores,    // CONTADORES (la página de FORMATO con los contadores dentro)
  Impuesto,      // IMPUESTO (un coste de 2, el de cada lanzamiento)
  // Los demás iconos de contador del catálogo del editor de la web (paso 44): solo los
  // usa el contador de un juego que los elija ("icon" en el JSON; ui/aspecto_contador).
  // "sun", "moon" y "coin" reutilizan Sol, Luna y Moneda.
  Estrella,      // "star"
  Banderin,      // "flag"
  Escudo,        // "shield"
  Espada,        // "sword"
  Calavera,      // "skull"
  Pocion,        // "potion"
  Torre,         // "tower"
  Llave,         // "key"
  Llama,         // "flame"
  Rayo,          // "bolt"
  HojaPlanta,    // "leaf"
  Gema,          // "gem"
  Dado,          // "die"
  Reloj,         // "hourglass"
  Libro,         // "book"
  Diana,         // "target"
  Ojo,           // "eye"
  // IDIOMA (paso 34): una chapa redonda con la bandera del idioma elegido. Son imágenes
  // en color (src/recursos/banderas), no máscaras: la vista no las tiñe.
  BanderaEs,
  BanderaEn,
  Info,          // VERSIÓN (paso 60.1): un círculo con una "i"
  Ruleta,        // QUIÉN EMPIEZA (paso 56): una ruleta con su aguja
  Deshacer,      // TURNO ATRÁS (paso 59): una flecha curva de deshacer
  Lista,         // HISTORIAL (paso 60): una lista de renglones con viñetas
  Lapiz,         // NOMBRE (paso 64), dentro de cada jugador de FORMATO › JUGADORES
  Varita,        // MODO (paso 65): una varita, los ajustes de golpe
  Bluetooth,           // BLUETOOTH (paso 77): la runa
  BluetoothConectada,  // BLUETOOTH con un ordenador aceptado: la runa y dos ondas a la derecha
  Scroll,        // SCROLLS (Scrolls, fases 4 y 5) y la página de cada scroll: un ticket
  Impresora,     // DISPOSITIVO › IMPRESORA e IMPRIMIENDO
  Alerta,        // un fallo al imprimir o buscar: un triángulo con "!"
  // Paso 79: más iconos de contador del catálogo (los números, sin el 2, que es Impuesto;
  // las energías y los recursos de otros juegos y unos generales), al final.
  Numero0,       // "n0"
  Numero1,       // "n1"
  Numero3,       // "n3"
  Numero4,       // "n4"
  Numero5,       // "n5"
  Numero6,       // "n6"
  Numero7,       // "n7"
  Numero8,       // "n8"
  Numero9,       // "n9"
  Rombo,         // "diamond"
  Arbol,         // "tree"
  Puno,          // "fist"
  Espiral,       // "spiral"
  Engranaje,     // "gear"
  Destello,      // "sparkle"
  Garra,         // "claw"
  Ladrillo,      // "brick"
  Oveja,         // "sheep"
  Trigo,         // "wheat"
  Montana,       // "mountain"
  Carta,         // "card"
  Mano,          // "hand"
  Trofeo,        // "trophy"
  Copo,          // "snowflake"
  Sube,          // "up"
  Baja,          // "down"
  Suma,          // "plus"
  Resta,         // "minus"
  // Paso 82.1: VIBRACIÓN (DISPOSITIVO), un móvil con dos ondas a cada lado (Lucide «vibrate»).
  // Al final, como los del paso 79: lo nuevo no mueve los números de los anteriores.
  Vibracion,
};

// El icono de IDIOMA para el idioma i: la bandera de ese idioma (uno desconocido, la del
// de serie).
IconoMenu icono_bandera(Idioma i);

// Qué va debajo del rótulo.
enum class DetallePagina {
  Subtitulo,   // texto pequeño (Montserrat 24), semitransparente
  Valor,       // texto grande (Montserrat 40), en el acento: el valor de un ajuste
  Nivel,       // barra de niveles segmentos con nivel llenos (el BRILLO)
  Circulos,    // un círculo por jugador en su color, con "Jn" (COLORES, paso 32)
  Nombre,      // el nombre de un juego (pasos 48.7 y 48.8): texto en el acento, como el
               // Valor, pero en la Montserrat 24 (10 "W" no caben en la 40, ni en la 32)
  Casillas,    // la recreativa (paso 62): NOMBRE_LETRAS_MAX casillas (casillas, Montserrat
               // 32, "_" las vacías) con una barra bajo la activa (casilla) y, debajo, OK
               // (texto, Montserrat 24; en el acento si casilla es PAGINA_CASILLA_OK) y, si
               // otro se llama así, el aviso (Montserrat 14)
  Pregunta,    // la de FORMATO › JUEGO (paso 53.2): bajo el rótulo, el nombre (texto2,
               // Montserrat 24), la respuesta elegida (texto: CAMBIAR, BORRAR o
               // VOLVER; en la confirmación del borrado, "¿NO?" o "¿SÍ?"; Montserrat 40
               // en el acento) y, si lo hay, el aviso (Montserrat 14)
  Conectar,    // la pregunta de Bluetooth (paso 77, rediseño «C2»): bajo el rótulo, el
               // subtítulo (texto2, Montserrat 20, semitransparente), "TOCA PARA" (toca, 20),
               // la acción (texto, Montserrat 32, en el acento) y "MANTÉN: NO" (mantener, 20,
               // semitransparente); el anillo hace de plazo (plazo). Ver pagina_conectar().
};

// Las flechas ‹ › a los lados del valor (paso 53.5, decisión 6): dicen que girar la rueda
// lo cambia (la izquierda, girar a la izquierda: resta; la derecha, suma) y si queda algo
// más por ese lado. Solo en las páginas cuyo valor cambia la rueda: las de FORMATO con
// valor (JUEGO, JUGADORES, VISTA, un contador suelto), las de CONTADORES y COLOR de cada jugador, y
// todas las de DISPOSITIVO. Ninguna: no se pintan (los menús, las páginas que llevan a
// otra, la pausa, el fin, las preguntas). Apagada: se pintan atenuadas, como un punto
// inactivo (no queda más por ese lado: el tope): opacas, en el acento ya mezclado con el
// fondo a opa_punto_inactivo (pagina_colores_flechas()). Encendida: en el acento.
enum class FlechaGiro { Ninguna, Apagada, Encendida };

// Medidas de las flechas (paso 53.5; el prefijo PAGINA_FLECHA_ ya era de la de "J2 → J1" de UNO,
// que se borró en el paso 73). Cada una es un ángulo (una lv_line de tres puntos) en una caja de
// PAGINA_RUEDA_FONDO × PAGINA_RUEDA_ALTO, con un trazo de PAGINA_RUEDA_TRAZO y las puntas
// redondas, centrada en x = ±pagina_rueda_x(ancho) y en la y de pagina_rueda_y().
// Siguen al texto que acompañan (retoque del 53.5): el trazo de cada una empieza a
// PAGINA_RUEDA_HUECO (16) px del borde del texto (o de la barra de niveles), así que al
// girar y cambiar el ancho del valor se recolocan; nunca pasan de x = ±PAGINA_RUEDA_X
// (134), el tope, donde iban fijas antes del retoque. Con el tope, el trazo empieza en
// ±127 y entre las dos queda PAGINA_RUEDA_VALOR_MAX (250, de -125 a +125) con 2 px de
// aire: el valor más ancho que lleva flechas, "TURQUOISE" (248), cabe; "TWO BY TWO" (280)
// no cabía, y es "2 BY 2" (decisión 5). Un texto de hasta 222 px lleva el hueco entero
// (111 + 16 + 7 = 134); "4" (27) las deja en ±37, "SÍ" (37) en ±42, "999" (75) en ±61,
// "2 BY 2" (124) en ±85 y "FRENTE" (165) en ±106; "TURQUOISE" ya va en el tope.
// La punta de fuera, en el tope (141, 84), queda a ~164 px del centro, por dentro del
// anillo (168); por arriba llega a y = +54 (con un nombre), por debajo de la columna de
// puntos hasta 7 opciones y, con 8, 3 px a su izquierda (los puntos empiezan en 144).
// prueba_pagina_menu lo mide.
constexpr int PAGINA_RUEDA_X = 134;
constexpr int PAGINA_RUEDA_FONDO = 10;
constexpr int PAGINA_RUEDA_ALTO = 20;
constexpr int PAGINA_RUEDA_TRAZO = 4;
constexpr int PAGINA_RUEDA_HUECO = 16;
constexpr int PAGINA_RUEDA_VALOR_MAX = 250;
static_assert(PAGINA_RUEDA_VALOR_MAX / 2 + 2 <=
                  PAGINA_RUEDA_X - PAGINA_RUEDA_FONDO / 2 - PAGINA_RUEDA_TRAZO / 2,
              "el valor toca las flechas");

// El centro x de la flecha de sumar (la de restar va en -x) junto a un texto centrado de
// ancho px (lo que mide LVGL: la suma de los avances): a PAGINA_RUEDA_HUECO de su borde,
// contando desde el trazo (que sobresale FONDO / 2 + TRAZO / 2 = 7 px del centro), y como
// mucho PAGINA_RUEDA_X. LVGL centra el texto con (280 - ancho) / 2 hacia abajo, así que
// con un ancho impar el texto pasa medio píxel más a la izquierda: se cuenta la mitad
// redondeada hacia arriba, y a los dos lados queda al menos el hueco. Un ancho negativo
// cuenta como 0.
int pagina_rueda_x(int ancho);

// Dónde van, en y, el borde de arriba de la etiqueta del valor (Montserrat 40) y la del
// detalle (Montserrat 24, donde va el nombre de un juego), desde el centro (+ hacia
// abajo): vista_pagina.cpp las copia (VISTA_PAGINA_VALOR_Y y _DETALLE_Y) con un
// static_assert. La tinta de las mayúsculas va de +8 a +37 en la 40 y de +5 a +22 en la
// 24 (prueba_pagina_menu las mide): sus centros, +72 y +66 desde el centro.
constexpr int PAGINA_VALOR_ARRIBA = 49;
constexpr int PAGINA_DETALLE_ARRIBA = 52;
constexpr int PAGINA_RUEDA_Y_VALOR = 72;
constexpr int PAGINA_RUEDA_Y_NOMBRE = 66;

// La pista "gira el borde" (paso 53.7): un arco corto arriba, por dentro del anillo, con
// una punta de flecha en cada extremo, como la rueda, que es el propio bisel. Va solo en
// las páginas con flechas (las que cambian un valor girando), siempre (desde el paso
// 60.1; hasta entonces dependía de un ajuste): pagina_poner_pista(). Las flechas ‹ › dicen
// si queda más; el arco enseña el gesto.
// Medidas (rediseño del 53.7, opción A: arco corto y más adentro): el centro del trazo
// en r = PAGINA_PISTA_R (144), de PAGINA_PISTA_INICIO (260°) a PAGINA_PISTA_FIN (280°),
// 20° centrados arriba, en grados de LVGL (0 a las 3, en el sentido de las agujas del
// reloj: 270 es arriba), con un trazo de PAGINA_PISTA_TRAZO y las puntas redondas; cada
// punta, dos alas de PAGINA_PISTA_ALA (6) px que salen del extremo hacia atrás, a ±PAGINA_PISTA_ALA_ANGULO grados de la
// tangente. El arco queda de r = 142,5 a 145,5, a 22,5 px del anillo (168), y el ala de
// fuera llega a r = 149 (19 px); por encima del icono (que empieza en y = -116): sus
// extremos, en (±25, -142), y las alas bajan hasta y = -137 con su trazo, a 21 px
// (prueba_pagina_menu lo mide). Hasta el rediseño iba en r = 156, de 250° a 290°, con
// alas de 10. En el acento mezclado con el fondo a la opacidad de lo secundario, opaca
// (pagina_colores_flechas()): es una pista, no un valor.
constexpr int PAGINA_PISTA_R = 144;
constexpr int PAGINA_PISTA_INICIO = 260;
constexpr int PAGINA_PISTA_FIN = 280;
constexpr int PAGINA_PISTA_TRAZO = 3;
constexpr int PAGINA_PISTA_ALA = 6;
constexpr int PAGINA_PISTA_ALA_ANGULO = 40;

// Un punto de la pista, en px desde el centro de la pantalla (+ y hacia abajo).
struct PuntoPista {
  int x, y;
};

// Los tres puntos de la punta del lado lado (0: la de PAGINA_PISTA_INICIO, a la
// izquierda, la de girar a la izquierda; 1: la de PAGINA_PISTA_FIN): una ala, el extremo
// del arco y la otra ala, redondeados al px.
void pagina_pista_punta(int lado, PuntoPista (&p)[3]);

// Segmentos que puede tener una barra de niveles: la vista los crea todos al iniciar y
// oculta los que sobren. Ahora solo la usa el BRILLO, con sus 5 niveles.
constexpr int PAGINA_NIVELES_MAX = 5;
static_assert(AJUSTES_BRILLO_MAX - AJUSTES_BRILLO_MIN + 1 <= PAGINA_NIVELES_MAX,
              "los niveles del brillo no caben en la barra de la pagina");

// Bytes del texto del detalle. No basta MENU_ROTULO_TAM (16): "4 JUG / 40 VIDAS" ya
// ocupa 17 con el '\0' y "4 JUG / 999 VIDAS", el más largo, 18. Desde la 0.83.0, el valor de un
// campo de un scroll: una opción de hasta 24 letras, que en la pantalla pueden ser Ñ o tildes (2
// bytes cada una), y "..." si se corta.
constexpr size_t PAGINA_TEXTO_TAM = 52;

// Bytes del rótulo de una página: los de un rótulo de menú (MENU_ROTULO_TAM) y, desde los Scrolls
// (fases 4 y 5), también el nombre de un scroll (16 bytes) y el motivo de un fallo ("DIRECTO POR
// BLUETOOTH", 21): como el detalle.
constexpr size_t PAGINA_ROTULO_TAM = PAGINA_TEXTO_TAM;
static_assert(PAGINA_ROTULO_TAM >= MENU_ROTULO_TAM, "un rótulo de menú no cabe en la página");

// Las tallas en que puede ir el rótulo (PaginaMenu::talla_rotulo): la 32 de siempre y, si no cabe
// en PAGINA_ROTULO_ANCHO, la 24, la 20 o la 14 (pagina_talla_que_cabe()). Solo bajan el nombre de
// un scroll y el motivo de un fallo (Scrolls, fases 4 y 5): 16 "W" solo caben en la 14 (256 px).
// La línea queda centrada en la de la 32 (de +10 a +45): la vista la coloca.
constexpr int PAGINA_ROTULO_ANCHO = 280;
constexpr int PAGINA_TALLAS_ROTULO[] = {32, 24, 20, 14};

// La primera talla de PAGINA_TALLAS_ROTULO en la que t cabe en max_px (medido con ancho; un
// ancho que no mide, -1 o 0, no cabe); si no cabe en ninguna, la 14. Sin ancho (nullptr), 32 (lo
// que no quepa, lo corta LVGL con "...").
int pagina_talla_que_cabe(const char *t, AnchoTexto ancho, int max_px = PAGINA_ROTULO_ANCHO);

// Las tallas del valor de una página con Valor (PaginaMenu::talla_valor, 0.83.0) y las del pie
// (talla_pie), de la mayor a la menor: nunca menos de 20.
constexpr int PAGINA_TALLAS_VALOR[] = {40, 32, 24, 20};
constexpr int PAGINA_TALLAS_PIE[] = {24, 20};

// Bytes de "Jn" en un círculo de COLORES: "J1" o "P1" (paso 34), 3 con el '\0'.
constexpr size_t PAGINA_CIRCULO_ROTULO_TAM = 4;

// La ficha de un jugador (paso 64), en el hueco del icono de la página de cada jugador de
// FORMATO › JUGADORES: un círculo de PAGINA_FICHA_R de radio, relleno en el acento (el color
// del jugador), con la inicial de su nombre o su "Jn" (como los círculos de JUGADORES) en la
// Montserrat 40, en el color del fondo. Centrado en el del hueco del icono (96 px, que empieza
// en y = -116 desde el centro): de -108 a -28. prueba_pagina_menu mide que "J4" y "W" caben.
constexpr int PAGINA_FICHA_R = 40;

// La recreativa (paso 62, DetallePagina::Casillas), desde el centro (+ y hacia abajo): las
// NOMBRE_LETRAS_MAX casillas en la Montserrat 32, cada PAGINA_CASILLA_PASO px (centradas en
// pagina_casilla_x()), con el borde de arriba de su etiqueta en PAGINA_CASILLAS_ARRIBA (en
// la zona del valor: de +50 a +85); la barra de la activa, de PAGINA_CASILLA_BARRA_ANCHO ×
// PAGINA_CASILLA_BARRA_ALTO, centrada en PAGINA_CASILLA_BARRA_Y; OK (Montserrat 24) con el
// borde de arriba en PAGINA_OK_ARRIBA (+96 a +123) y el aviso (Montserrat 14) en
// PAGINA_CASILLAS_AVISO_ARRIBA (+124 a +140), por encima de la batería (+142).
// Con 7 casillas la fila mide 266 px (de -133 a +133): su esquina de abajo (133, 85) queda a
// ~158 px del centro, por dentro del anillo (168). prueba_escribir_nombre lo mide.
constexpr int PAGINA_CASILLA_PASO = 38;
constexpr int PAGINA_CASILLAS_ARRIBA = 50;
constexpr int PAGINA_CASILLA_BARRA_ANCHO = 26;
constexpr int PAGINA_CASILLA_BARRA_ALTO = 4;
constexpr int PAGINA_CASILLA_BARRA_Y = 89;
constexpr int PAGINA_OK_ARRIBA = 96;
constexpr int PAGINA_CASILLAS_AVISO_ARRIBA = 124;
constexpr int PAGINA_CASILLA_OK = NOMBRE_LETRAS_MAX;   // la activa es OK
// El centro x de la casilla i (0..NOMBRE_LETRAS_MAX - 1), desde el centro.
int pagina_casilla_x(int i);

// Lo que pinta una página. Se compara entera (los textos con strcmp) para repintar
// solo si cambia algo. Sus colores los da pagina_colores(): los de la sección o, si
// color no es -1, los de ese color de la paleta (el fin de la partida, en los del
// ganador).
struct PaginaMenu {
  SeccionMenu seccion = SeccionMenu::Continuar;
  int jugador = -1;                    // 0..3: la página es de ese jugador (el ganador)
  int color = -1;                      // su color (índice de la paleta, de la config de
                                       // la partida): va en esos colores
  IconoMenu icono = IconoMenu::Ninguno;
  char rotulo[PAGINA_ROTULO_TAM] = "";
  // La talla del rótulo (Scrolls, fases 4 y 5): 32 siempre, salvo el nombre de un scroll o el
  // motivo de un fallo que no caben (24, 20 o 14: pagina_talla_que_cabe()).
  int talla_rotulo = 32;
  // La talla del valor de una página con Valor y la de su pie (0.83.0, el valor y el nombre de un
  // campo de un scroll): 40 y 24 siempre, salvo lo que no cabe (el valor baja a la 32, la 24 o la
  // 20, PAGINA_TALLAS_VALOR; el pie, a la 20). La vista centra la línea en la de siempre.
  int talla_valor = 40;
  int talla_pie = 24;
  DetallePagina detalle = DetallePagina::Subtitulo;
  char texto[PAGINA_TEXTO_TAM] = "";   // el subtítulo o el valor; con Nivel, el número
                                       // (la vista no lo pinta: ver pagina_ajustes)
  // Una segunda línea de subtítulo, debajo de texto (Montserrat 24): solo SIN JUEGOS
  // (pagina_sin_juegos). Con ella, la página entera sube PAGINA_DOS_LINEAS_SUBIR px.
  // En una Pregunta, el nombre del juego (en su sitio: ver PAGINA_PREGUNTA_NOMBRE_Y).
  char texto2[PAGINA_TEXTO_TAM] = "";
  // El aviso de una Pregunta ("SE PIERDE LA PARTIDA"), en la Montserrat 14; "" sin él. Desde el
  // paso 77 también lo lleva una página con Valor (BLUETOOTH: "CONECTADA"), en el sitio de
  // PAGINA_CASILLAS_AVISO_ARRIBA.
  char aviso[PAGINA_TEXTO_TAM] = "";
  // Una línea de pie (paso 77), en la Montserrat 24 y en el sitio de OK de la recreativa
  // (PAGINA_OK_ARRIBA), debajo del valor: el nombre "ORBE-XXXX" de BLUETOOTH. "" sin ella. Con
  // Casillas, ese sitio es de OK y esto no se usa. Desde los Scrolls (fases 4 y 5) también con
  // Nombre (IMPRESORA: "TOCA: BUSCAR") y Subtitulo (IMPRIMIENDO: "MANTÉN: PARAR"), y bajo el valor
  // de las copias ("COPIAS"); el aviso, "TOCA: IMPRIMIR", "TOCA: REPETIR" o el motivo de un fallo.
  char pie[PAGINA_TEXTO_TAM] = "";
  int nivel = 0;                       // solo con Nivel: cuántos segmentos llenos
  int niveles = 0;                     //   y cuántos hay (1..PAGINA_NIVELES_MAX)
  int opciones = 1;                    // copiados del carrusel, para los puntos
  int seleccion = 0;
  // Solo con Circulos (COLORES): cuántos (los jugadores de la config), el color de cada
  // uno (índice de la paleta) y su "Jn" en el idioma de la página; los que sobran, a 0 y
  // "".
  int circulos = 0;
  int8_t circulo_color[JUGADORES_MAX] = {};
  char circulo_rotulo[JUGADORES_MAX][PAGINA_CIRCULO_ROTULO_TAM] = {};
  // La fila de la paleta, debajo del valor (COLOR de cada jugador): un punto por color, el que lleva
  // el jugador (paleta_actual) más grande y con borde, y más pequeños y apagados los
  // que llevan los otros jugadores activos (paleta_ocupado). Sin paleta, -1 y todo false.
  bool paleta = false;
  int8_t paleta_actual = -1;
  bool paleta_ocupado[CONFIG_COLORES] = {};
  // Un tramo que da vueltas por el anillo (paso 53.2, CAMBIANDO): la placa está ocupada.
  // Dónde está en cada momento lo dice pagina_giro_inicio(); la vista lo mueve.
  bool giro = false;
  // Las flechas ‹ › del valor (paso 53.5): la de restar (izquierda) y la de sumar.
  FlechaGiro flecha_menos = FlechaGiro::Ninguna;
  FlechaGiro flecha_mas = FlechaGiro::Ninguna;
  // La pista "gira el borde" (paso 53.7): la pone pagina_poner_pista().
  bool pista = false;
  // RESULTADO con la mini gráfica (paso 60.9, ui/grafica_partida): la página sube (la corona
  // pequeña, el rótulo y la duración arriba) y la gráfica va debajo. La pone el gestor.
  bool grafica = false;
  // Solo con Casillas (la recreativa, paso 62): las letras de las casillas (espacio en las
  // vacías) y la activa (0..NOMBRE_LETRAS_MAX - 1, o PAGINA_CASILLA_OK: OK); sin ellas, "" y -1.
  char casillas[NOMBRE_TAM] = "";
  int casilla = -1;
  // La ficha del jugador (paso 64), en vez del icono: su inicial o "Jn"; "" sin ficha.
  char ficha[PAGINA_CIRCULO_ROTULO_TAM] = "";
  // Solo con Conectar (la pregunta de Bluetooth): las dos líneas que dicen cómo se contesta,
  // "TOCA PARA" encima de la acción y "MANTÉN: NO" debajo; y el anillo como plazo: mientras
  // plazo es true, el anillo se vacía (VistaPagina::plazo(), con lo que quede del plazo de
  // EnlaceBle). Al salir de la página, plazo vuelve a false y el anillo, a como era.
  char toca[PAGINA_TEXTO_TAM] = "";
  char mantener[PAGINA_TEXTO_TAM] = "";
  bool plazo = false;
  // El anillo como progreso (IMPRIMIENDO, Scrolls, fases 4 y 5): -1, el anillo de siempre; de 0
  // a PAGINA_PLAZO_GRADOS, los grados llenos en el acento desde su principio (120°, abajo a la
  // izquierda) en el sentido de las agujas del reloj; el resto, en el acento atenuado, como el
  // fondo del plazo. pagina_progreso_grados().
  int progreso = -1;

  bool operator==(const PaginaMenu &o) const;
  // != lo escribe el compilador a partir de == (C++20).
};

// Todas las pagina_*() llevan sus textos en el idioma i (ui/textos).
//
// Página de la opción o del menú principal (CONTINUAR, NUEVA PARTIDA, HERRAMIENTAS,
// FORMATO o DISPOSITIVO), con los puntos de c. El subtítulo de NUEVA PARTIDA dice con qué
// empezará la partida (se cambia en sus páginas o en FORMATO): desde el paso 84.3, el nombre del
// juego ("MAGIC") y, debajo (texto2), si el juego trae modos, el modo de config ("COMMANDER") o
// PERSONALIZADO si no coincide con ninguno; sin modos, nada. Una opción que no es del menú
// principal da una página sin icono ni subtítulo, con su rótulo.
PaginaMenu pagina_principal(const DefinicionJuego &def, OpcionMenu o,
                            const ConfigPartida &config, const Carrusel &c, Idioma i);

// Página de la opción o de HERRAMIENTAS (DADO, MONEDA, QUIÉN EMPIEZA o SCROLLS), con los puntos
// de c. El subtítulo de DADO es el dado que hay elegido ("D20", o "3D6" con cuantos dados a
// la vez, paso 74.2): es el que se tirará al entrar. El de QUIÉN EMPIEZA, entre quiénes se sortea: "J1 A J<jugadores>" (0.56.1), los
// mismos que tendrá la ruleta. Una opción que no es de HERRAMIENTAS da una página sin icono
// ni subtítulo.
// SCROLLS (Scrolls, fases 4 y 5): el ticket, "SCROLLS" y, de subtítulo, el juego activo (juego, ya
// en su idioma) y cuántos scrolls tiene: "MAGIC · 3"; si no cabe en los 280 de la 24 (medido con
// ancho) o no se puede medir, "3 SCROLLS". Sin ninguno, "SIN SCROLLS" y, debajo (texto2),
// "CRÉALOS EN LA WEB": sube PAGINA_DOS_LINEAS_SUBIR, como SIN JUEGOS.
PaginaMenu pagina_herramientas(OpcionMenu o, TipoDado dado, int jugadores, const Carrusel &c,
                               Idioma i, int cuantos = 1, const char *juego = nullptr,
                               int scrolls = 0, AnchoTexto ancho = nullptr);

// Centro y de las flechas de una página con detalle d (desde el centro de la pantalla, +
// hacia abajo): en medio de la tinta del valor (PAGINA_RUEDA_Y_VALOR), del nombre
// (PAGINA_RUEDA_Y_NOMBRE) o de la barra de niveles (PAGINA_SEGMENTOS_Y). Con los demás
// detalles no hay flechas: la del valor.
int pagina_rueda_y(DetallePagina d);

// Pone la pista "gira el borde" (paso 53.7) en p si lleva las flechas del valor; si no, la
// quita. Las pagina_*() no la ponen: la pone el gestor en pagina(), en un solo sitio para
// todas (desde el paso 60.1, siempre; antes dependía de un ajuste).
void pagina_poner_pista(PaginaMenu &p);

// Página de la fila f de FORMATO (sección Formato), con los puntos de c y su valor en
// config (la copia en edición): JUGADORES, las de contador (VIDAS, VENENO, COMANDANTE,
// con su nombre y su icono de la definición def) y VISTA llevan su valor
// (DetallePagina::Valor): "4", "40", "SÍ", "FRENTE"… JUGADORES (GrupoJugadores, paso 62;
// antes COLORES) lleva, en vez de valor, un círculo por jugador (DetallePagina::Circulos,
// config.jugadores) con su color de config y la inicial de su nombre o, sin él, su "Jn" ("P1"
// en inglés), sin texto: un toque entra en CUÁNTOS y en cada jugador (pagina_cuantos,
// pagina_color_jugador).
// Las de valor llevan las flechas (paso 53.5): cada una Encendida si girar hacia su lado
// cambiaría algo (config_sumar en una copia de config da Cambio) y Apagada si no (el
// tope); CONTADORES y JUGADORES, sin flechas (la rueda no hace nada).
PaginaMenu pagina_formato(const DefinicionJuego &def, FilaFormato f,
                          const ConfigPartida &config, const Carrusel &c, Idioma i);

// Las páginas de NUEVA PARTIDA (paso 82.2): MODO (si el juego trae modos) y JUGADORES (el
// número, la fila Jugadores; paso 84.4: si se elige cuántos juegan). Son las de FORMATO
// (pagina_formato, con su valor y sus flechas) en la sección NuevaPartida y con un aviso (la 14, en
// el sitio de PAGINA_CASILLAS_AVISO_ARRIBA): en la última de c, "TOCA: EMPEZAR"; en las demás,
// "TOCA: SIGUIENTE" (84.4). Girar cambia el valor y tocar avanza o empieza la partida. Sin
// puntos (opciones 1, 0.84.1): deslizar no hace nada y los puntos dirían que sí.
PaginaMenu pagina_nueva_partida(const DefinicionJuego &def, FilaFormato f,
                                const ConfigPartida &config, const Carrusel &c, Idioma i);

// Página del jugador j (0 = J1) en FORMATO › JUGADORES (paso 64), con los puntos de c: lleva
// a otra (un toque entra en NOMBRE y COLOR), así que va sin flechas. Su ficha (ficha: la
// inicial de su nombre o "Jn") en vez de icono, su nombre o, sin él, "JUGADOR n" de rótulo y,
// de subtítulo, el nombre de su color ("ROSA"); toda la página va en ese color (jugador = j y
// color = el suyo, como el fin con ganador). edicion se normaliza antes
// (config_normalizada_comun) y j se acota a los jugadores que juegan.
PaginaMenu pagina_jugador(int j, const ConfigPartida &edicion, const Carrusel &c, Idioma i);

// COLOR (paso 64; en el 62, la página de cada jugador), la segunda página dentro del jugador
// j (0 = J1), con los puntos de c (NOMBRE y COLOR): rótulo "COLOR", el icono de la paleta y,
// de valor, el nombre de su color en edicion ("ROSA"); toda la página va en ese color y lleva
// la fila de la paleta (paleta_actual, su color; paleta_ocupado, los de los demás jugadores
// activos). La sección es Formato (no se ve: mandan los colores del jugador). edicion se
// normaliza antes (config_normalizada_comun: los colores no dependen del juego) y j se acota
// a los jugadores que juegan. Lleva las flechas (paso 53.5), siempre encendidas: la paleta da
// la vuelta (config_color_sumar).
PaginaMenu pagina_color_jugador(int j, const ConfigPartida &edicion, const Carrusel &c,
                                Idioma i);

// NOMBRE (paso 64; en el 62, NOMBRE Jn aparte), la primera página dentro del jugador j (0 =
// J1): elegir su nombre con la rueda y ponerlo con un toque. opcion es lo elegido: un nombre,
// "" (SIN NOMBRE) o nullptr (NUEVO, abrir la recreativa); sel, dónde está en la lista (con
// tope: las flechas); c, los puntos (NOMBRE y COLOR). Rótulo "NOMBRE" ("NAME"), icono Lapiz,
// opcion en DetallePagina::Nombre (la 24), en el color del jugador.
PaginaMenu pagina_nombre_jugador(int j, int color, const char *opcion, const Carrusel &sel,
                                 const Carrusel &c, Idioma i);

// La recreativa (paso 62): DetallePagina::Casillas con las casillas y la activa de e, OK y,
// con repetido, el aviso REPETIDO; rótulo "NOMBRE J2", en el color del jugador, sin flechas
// ni puntos.
PaginaMenu pagina_escribir(int j, int color, const char *casillas, int activa, bool repetido,
                           Idioma i);

// CUÁNTOS (paso 62), la primera página de FORMATO › JUGADORES: la de JUGADORES de siempre
// (pagina_formato con la fila Jugadores: el número, con sus flechas) con el rótulo "CUÁNTOS"
// ("HOW MANY").
PaginaMenu pagina_cuantos(const DefinicionJuego &def, const ConfigPartida &edicion,
                          const Carrusel &c, Idioma i);

// Página de la fila f de DISPOSITIVO (sección Dispositivo), con los puntos de c y su
// valor en ajustes (la copia en edición). ATENUAR, APAGAR, BATERÍA e IDIOMA llevan su
// valor (DetallePagina::Valor): "30 S", "2 MIN", "SÍ", "ESPAÑOL"… IDIOMA lleva de icono
// la bandera del idioma de su valor (icono_bandera(), cambia con la rueda). BRILLO lleva una barra
// (DetallePagina::Nivel) con un segmento por nivel (AJUSTES_BRILLO_MAX -
// AJUSTES_BRILLO_MIN + 1, 5) y llenos los que hay hasta el brillo elegido, contando
// desde el mínimo: el brillo mínimo (1) llena uno, nunca ninguno, porque con él la
// pantalla aún se ve; el máximo, todos. Su texto sigue siendo el número ("4"): no se
// pinta, pero la página dice lo mismo leída como texto (al depurar, en las pruebas) y
// cuesta lo mismo, porque texto existe igual.
// Con un brillo fuera de rango, nivel se acota al suyo (ajustes_normalizados); el texto
// lo da tal cual, como fila_ajustes_valor().
// Todas llevan las flechas (paso 53.5), como las de FORMATO, con ajustes_sumar en una
// copia. VERSIÓN, que no es un ajuste, da pagina_version() sin juego: la del gestor, con el
// juego activo, la pide él.
// BLUETOOTH (paso 77): el icono es la runa (BluetoothConectada, con dos ondas, si hay un
// ordenador aceptado: ble_conectada), el valor SÍ o NO con sus flechas, y todo lo demás en
// sitios fijos para que nada salte al cambiar entre SÍ y NO: debajo del valor, en la 24
// (pie, a PAGINA_OK_ARRIBA, de +96 a +123), el nombre ble_nombre ("ORBE-1A2B", solo con SÍ), y en
// la 14 (aviso, a PAGINA_CASILLAS_AVISO_ARRIBA, de +124 a +140, por encima de la batería, que
// empieza en +142), "CONECTADA" solo con SÍ y ordenador aceptado. Los dos parámetros los da el
// gestor (GestorPantallas::poner_ble()); no se usan con otra fila.
PaginaMenu pagina_ajustes(AjustePantalla f, const AjustesPantalla &ajustes, const Carrusel &c,
                          Idioma i, const char *ble_nombre = "", bool ble_conectada = false);

// VERSIÓN (paso 60.1), la última página de DISPOSITIVO, con los puntos de c: el icono Info,
// "VERSIÓN" y dos líneas de subtítulo (Montserrat 24), "ORBE 0.60.1" (texto, de ORBE_VERSION)
// y "MAGIC V2" (texto2: el nombre del juego activo, juego, y su versión, version). Sin juego
// (nullptr o ""), texto2 vacío: una sola línea. Sin flechas ni pista: no hay nada que girar.
// "MAGIC" son 10 bytes como mucho (JUEGO_NOMBRE_MAX) y la versión, un int: cabe en
// PAGINA_TEXTO_TAM; que quepa en los 280 px lo mide prueba_juegos_publicados con los juegos
// que se publican (un nombre de 10 "W" con su versión no cabría).
PaginaMenu pagina_version(const char *juego, int version, const Carrusel &c, Idioma i);

// IMPRESORA (Scrolls, fases 4 y 5), la penúltima página de DISPOSITIVO, con los puntos de c: el
// icono de la impresora, "IMPRESORA" y, de detalle (DetallePagina::Nombre, la 24 en el acento), el
// nombre de la recordada en mayúsculas (pagina_nombre_impresora()) o "NINGUNA" (nombre nulo o
// vacío). Debajo, en el pie (la 24, a PAGINA_OK_ARRIBA), "TOCA: BUSCAR". Buscando (tocar busca
// TRABAJO_BUSCAR_S y la que encuentre sustituye a la recordada; no hay «olvidar»): el nombre pasa a
// "BUSCANDO", el tramo da vueltas por el anillo (giro, como CAMBIANDO) y sin pie. Si la última
// búsqueda falló (fallo, sin buscar), su motivo en el aviso (la 14, a
// PAGINA_CASILLAS_AVISO_ARRIBA: "NO LA ENCUENTRO"). Sin flechas ni pista: girar no cambia nada.
PaginaMenu pagina_impresora(const char *nombre, bool buscando, FalloTrabajo fallo,
                            const Carrusel &c, Idioma i);

// El nombre de una impresora como se pinta: en mayúsculas (las fuentes solo tienen de 0x20 a
// 0x5F) y lo que siga sin caber en ese rango, '?'. Hasta IMPRESORA_NOMBRE_MAX bytes; nulo, "".
void pagina_nombre_impresora(const char *nombre, char (&salida)[PAGINA_TEXTO_TAM]);

// El texto del motivo de un fallo al imprimir o buscar en el idioma i ("SIN PAPEL", "WEB
// CONECTADA"…); con Ninguno, "". Todos son ASCII de 0x20 a 0x5F: valen también en la 14.
const char *pagina_fallo_texto(FalloTrabajo f, Idioma i);

// Los grados llenos del anillo con progreso (0..1; fuera, se acota), redondeados:
// de 0 a PAGINA_PLAZO_GRADOS.
int pagina_progreso_grados(float progreso);

// Página de la opción o de la pausa (SEGUIR, REINICIAR, SALIR AL MENÚ o DESCARTAR), con
// los puntos de c, en la sección Continuar (verde: es la partida en curso). Los
// subtítulos dicen qué pasa al tocar: "A LA PARTIDA", "DESDE CERO", "SE GUARDA" (salir al
// menú guarda la partida ya, y el menú la ofrece con CONTINUAR) y "SE BORRA" (descartar
// la borra al momento, sin preguntar: paso 36). Una opción que no es de la pausa da una
// página sin icono ni subtítulo.
// TURNO ANTERIOR (paso 59) lleva de subtítulo a quién vuelve: "A J2 (T6)" (jugador 0..3, numero
// del turno al que se vuelve); con cambios que deshacer (paso 60: los hechos desde ese PASAR),
// "A J2 · 3 CAMBIOS" ("1 CAMBIO"; como mucho 999). HISTORIAL (paso 60) lleva la lista y, de
// subtítulo, sus cambios (cambios: todos los del historial): "87 CAMBIOS" o "SIN CAMBIOS".
PaginaMenu pagina_pausa(OpcionMenu o, const Carrusel &c, Idioma i, int jugador = 0,
                        int numero = 1, int cambios = 0);

// Página de la opción o del fin de la partida (RESULTADO, REINICIAR, TERMINAR o
// CORREGIR), con los puntos de c y el resultado r de la partida con config config. Con
// un ganador, todas van en sus colores (jugador = r.ganador y color, el que lleva en
// config) y Resultado dice quién: la corona, "JUGADOR n" y "GANA LA PARTIDA" (también
// si gana por la meta, paso 49). Con empate, en la sección Neutro (gris), y Resultado
// lleva el icono de los jugadores, "EMPATE" y "NADIE EN PIE"; si es por la meta (dos o
// más a la vez, CausaFin::Meta), "EMPATE" solo, sin subtítulo. Con Pierde (la partida de uno,
// paso 85.4), también en Neutro: la calavera y "HAS PERDIDO", sin subtítulo. Las demás dicen qué pasa
// al tocar: "DESDE CERO", "VOLVER AL MENÚ" (la partida se da por acabada y se borra) y
// "SEGUIR JUGANDO" (para arreglar un error al sumar). Con r en curso (no debería llegar
// aquí), como un empate sin texto en Resultado. Una opción que no es del fin da una
// página sin icono ni subtítulo.
// duracion (paso 59.10): "12 TURNOS · 34:12" o "34:12" (formato_turnos_fin), la segunda línea
// del subtítulo (texto2) en las cuatro páginas, para que el rótulo no salte al girar; en
// RESULTADO sin subtítulo (el empate por la meta), la primera. "" o nullptr: sin ella.
// Lo que dice HISTORIAL en la pausa y en el fin (paso 60): "87 CAMBIOS", "1 CAMBIO" o "SIN
// CAMBIOS".
void historial_subtitulo(int cambios, Idioma i, char *buf, size_t tam);

// HISTORIAL (paso 60, la segunda): la lista y "87 CAMBIOS" (cambios), con la duración debajo.
// ancho (paso 62): con ganador, su nombre en lugar de "JUGADOR n" si lo tiene y cabe en la 32
// (ui/nombre_jugador); sin ancho, "JUGADOR n".
PaginaMenu pagina_fin(OpcionMenu o, const ResultadoPartida &r, const ConfigPartida &config,
                      const Carrusel &c, Idioma i, const char *duracion = "", int cambios = 0,
                      AnchoTexto ancho = nullptr);

// Página de SIN JUEGOS (paso 48.6), la única que se ve cuando la placa no tiene ningún
// juego que valga: en la sección Neutro (gris: no es de ningún menú), con el icono de las
// cartas, "SIN JUEGOS" y dos líneas, "CONÉCTALA EN" y "ORBE.DEIMIAN86.DEV" (texto y
// texto2), sin puntos (una sola opción).
PaginaMenu pagina_sin_juegos(Idioma i);

// Página JUEGO, la primera de FORMATO (paso 48.8), con los puntos de c (los de FORMATO,
// JUEGO incluida): las cartas, "JUEGO" y, de detalle (DetallePagina::Nombre), el nombre
// del juego que hay elegido con la rueda (nombre, ya en el idioma i; lo da el gestor).
// En la sección Formato. Con las flechas (paso 53.5) de elegido, el carrusel de los
// juegos (con tope): Apagada en sus puntas (con uno solo, las dos).
PaginaMenu pagina_juego(const char *nombre, const Carrusel &c, const Carrusel &elegido,
                        Idioma i);

// Página GUARDADO (paso 48.7): la que se ve un rato al recibir un juego por el USB. En la
// sección Dispositivo (es cosa de la placa, no de la partida), con las cartas, el rótulo
// "GUARDADO" y debajo el nombre del juego (DetallePagina::Nombre, nombre ya en el idioma
// i), sin puntos. El nombre va debajo y no en el rótulo: en la Montserrat 32, 10 "W" no
// caben en los 280 px.
PaginaMenu pagina_recibido(const char *nombre, Idioma i);

// Página CAMBIANDO (paso 53.2): la que se ve desde que se confirma CAMBIAR (o SÍ al
// borrar el activo) hasta que la placa reinicia con el otro juego. En la sección Formato
// (la de JUEGO), con las flechas de REINICIAR (las de CAMBIAR), el rótulo "CAMBIANDO"
// ("SWITCHING") y debajo el nombre del juego con el que arrancará (DetallePagina::Nombre,
// nombre ya en el idioma i; "" si no se sabe: al borrar el último que vale), sin puntos y
// con el tramo que gira (giro).
PaginaMenu pagina_cambiando(const char *nombre, Idioma i);

// La pregunta de Bluetooth (paso 77, Pantalla::Conectar; rediseño «C2»): en la sección Dispositivo,
// con la runa, "BLUETOOTH" de rótulo y debajo (DetallePagina::Conectar) "UN ORDENADOR" (texto2),
// "TOCA PARA" (toca), "CONECTAR" en grande y en el acento (texto) y "MANTÉN: NO" (mantener). Antes
// era una Pregunta con «¿CONECTAR?» en la 40, que llegaba casi al anillo y no decía cómo se
// contestaba: ahora lo dice, sin signos de pregunta, porque no es una respuesta que se elige
// girando sino una orden con dos gestos. El anillo hace de plazo (plazo = true): se vacía en los
// BLE_PREGUNTA_MS que tiene para contestar. Sin puntos, flechas ni pista: no hay nada que girar.
// La página sube PAGINA_DOS_LINEAS_SUBIR, como una Pregunta; dónde va cada línea, en
// PAGINA_CONECTAR_*.
PaginaMenu pagina_conectar(Idioma i);

// Dónde van las líneas de la pregunta de Bluetooth (DetallePagina::Conectar), por debajo del
// rótulo (que, subido PAGINA_DOS_LINEAS_SUBIR, va de -6 a +29, con su tinta de +1 a +23): el borde
// de arriba de cada etiqueta, desde el centro (+ hacia abajo). Las mayúsculas de la 20 tienen la
// tinta de +5 a +19 de su línea (23); las de la 32, de +7 a +29 (35); la É de MANTÉN sube a +1.
// - Subtítulo (20, semitransparente) de +30 a +53: tinta de +35 a +49, 12 px bajo el rótulo.
// - TOCA PARA (20) de +56 a +79: tinta de +61 a +75, 12 px bajo el subtítulo.
// - La acción (32, en el acento) de +74 a +109: tinta de +81 a +103. Su caja pisa 5 px la de
//   TOCA PARA, pero solo en el hueco sin tinta de las dos (las etiquetas son transparentes): así
//   "TOCA PARA" queda a 6 px de "CONECTAR" y se leen juntas, como una frase.
// - MANTÉN: NO (20, semitransparente) de +110 a +133: tinta de +111 (la tilde) a +129; su caja
//   acaba por encima de MESA_BATERIA_ARRIBA - 4 (137), como las demás páginas: 9 px sobre la
//   batería (+142).
// Los anchos: "UN ORDENADOR" 179 px, "CONECTAR" 184 y "MANTÉN: NO" 134; la tinta más lejana, la de
// MANTÉN: NO, a ~144 px del centro, a más de 7 por dentro del anillo (168). prueba_pagina_menu lo
// mide en los dos idiomas.
constexpr int PAGINA_CONECTAR_SUBTITULO_Y = 30;
constexpr int PAGINA_CONECTAR_TOCA_Y = 56;
constexpr int PAGINA_CONECTAR_ACCION_Y = 74;
constexpr int PAGINA_CONECTAR_MANTENER_Y = 110;

// El anillo como plazo (la pregunta de Bluetooth): de los PAGINA_PLAZO_GRADOS del anillo (los 300°
// que van de 120° a 60° pasando por arriba; vista_pagina.cpp lo comprueba con VISTA_ANILLO_*),
// cuántos quedan en el acento con restante (0..1, lo que queda del plazo: 1 lleno, 0 vacío;
// fuera de ese rango se acota), redondeados al grado. Lo que queda va del final del anillo (60°,
// abajo a la derecha) hacia atrás: lo que ya ha pasado se come el anillo desde su principio (120°,
// abajo a la izquierda) en el sentido de las agujas del reloj, como una manecilla. Con 300° en 30 s
// cambia un grado cada 100 ms: la vista solo lo repinta entonces.
constexpr int PAGINA_PLAZO_GRADOS = 300;
int pagina_plazo_grados(float restante);

// El tramo que gira en CAMBIANDO: PAGINA_GIRO_TRAMO grados del anillo (del mismo trazo,
// r = 168 a 174), en el color del texto, que da una vuelta entera cada
// PAGINA_GIRO_VUELTA_MS en el sentido de las agujas del reloj, también por el hueco de
// abajo (ahí no hay anillo, y la batería, de +142 a +159, queda por dentro de 168). Corto
// y a una vuelta por segundo: se ve moverse en los pocos fotogramas que hay antes del
// reinicio (uno cada 33 ms, LV_DEF_REFR_PERIOD).
constexpr int PAGINA_GIRO_TRAMO = 60;
constexpr uint32_t PAGINA_GIRO_VUELTA_MS = 1000;

// Dónde empieza el tramo (grados de LVGL, 0 a las 3 y creciendo en el sentido de las
// agujas del reloj, de 0 a 359; acaba PAGINA_GIRO_TRAMO más allá, que puede pasar de 360)
// ms milisegundos después de empezar a girar: en 0, centrado arriba (240..300).
int pagina_giro_inicio(uint32_t ms);

// Las respuestas de la pregunta de FORMATO › JUEGO (paso 53.2), en su orden: un toque en
// JUEGO la abre, se elige girando (con tope) y se confirma tocando. CAMBIAR al juego
// elegido (paso 48.9; no está si el elegido ya es el activo), BORRARLO (paso 48.10; antes,
// con la pulsación larga, que ahora solo vuelve; pide confirmación) y VOLVER a JUEGO. Se
// llega en la primera: CAMBIAR con otro elegido, BORRAR con el activo.
enum class RespuestaJuego { Cambiar, Borrar, Volver };

// Cuántas respuestas puede tener la pregunta: CAMBIAR, BORRAR y VOLVER.
constexpr int PAGINA_PREGUNTA_RESPUESTAS_MAX = 3;

// El ancho de la etiqueta del nombre de un juego (JUEGO, GUARDADO y la pregunta; paso
// 53.2, decisión 9): uno más ancho lo corta LVGL con "..." (la Montserrat 24 no tiene
// "…"). Deja sitio a los lados para las flechas del paso 53.5: es su hueco.
// prueba_juegos_publicados comprueba que ningún juego publicado se corta.
constexpr int PAGINA_NOMBRE_ANCHO = 250;
static_assert(PAGINA_NOMBRE_ANCHO <= PAGINA_RUEDA_VALOR_MAX, "el nombre toca las flechas");

// Página de la pregunta sobre el juego de nombre nombre (ya en el idioma i), con la
// respuesta r elegida y los puntos de c (una por respuesta): el rótulo "JUEGO", debajo el
// nombre (texto2), la respuesta en grande, de valor (DetallePagina::Pregunta: "CAMBIAR",
// "BORRAR", "VOLVER") y, con aviso (CAMBIAR con una partida en curso, que se perdería),
// "SE PIERDE LA PARTIDA". El icono y el color siguen a la respuesta: VOLVER, las cartas
// de JUEGO en la sección Formato (azul, la de FORMATO); CAMBIAR, las flechas de
// REINICIAR, en azul sin aviso y en coral con él; BORRAR, la papelera, siempre en coral
// (el de la sección Herramientas: el color de lo que no tiene vuelta atrás). Como lleva
// texto2, sube PAGINA_DOS_LINEAS_SUBIR, como SIN JUEGOS.
PaginaMenu pagina_pregunta(RespuestaJuego r, const char *nombre, bool aviso,
                           const Carrusel &c, Idioma i);

// Dónde van las líneas de una Pregunta, por debajo del rótulo (que, subido
// PAGINA_DOS_LINEAS_SUBIR, va de -6 a +29): el borde de arriba de cada una, desde el
// centro (+ hacia abajo). El nombre (Montserrat 24, línea de 27) de +32 a +59, en
// PAGINA_NOMBRE_ANCHO: acaba a ~145 px del centro. La respuesta (Montserrat 40, línea de
// 45) de +64 a +109, en el acento: la más ancha, "CAMBIAR", cabe en los 280 de su
// etiqueta (prueba_pagina_menu). El aviso (Montserrat 14, línea de 16) de +112 a +128: "SE PIERDE LA PARTIDA" mide 165, y su tinta queda a ~152 px del centro, por
// dentro del anillo (168) y 14 px por encima de la batería (+142). prueba_pagina_menu lo
// mide.
constexpr int PAGINA_PREGUNTA_NOMBRE_Y = 32;
constexpr int PAGINA_PREGUNTA_VALOR_Y = 64;
constexpr int PAGINA_PREGUNTA_AVISO_Y = 112;

// Las respuestas de la confirmación del borrado (paso 53.2), en su carrusel (con tope):
// NO, la primera y la que se elige al llegar (un toque de más no borra), y SÍ.
constexpr int PAGINA_CONFIRMACION_OPCIONES = 2;
constexpr int PAGINA_CONFIRMACION_SI = 1;

// Página de la confirmación del borrado del juego de nombre nombre (ya en el idioma i),
// tras elegir BORRAR en la pregunta, con los puntos de c (NO y SÍ): otra Pregunta
// (DetallePagina::Pregunta, con sus mismas líneas y su misma altura), con la papelera, el
// rótulo "BORRAR", debajo el nombre (texto2), la respuesta elegida en grande, en forma de
// pregunta ("¿NO?" o "¿SÍ?"; "NO?" o "YES?") y, con aviso (se borra el activo con una
// partida en curso), "SE PIERDE LA PARTIDA". Siempre en coral (la sección Herramientas),
// con cualquiera de las dos respuestas: la página entera es la de borrar.
PaginaMenu pagina_confirmacion(const char *nombre, bool aviso, const Carrusel &c, Idioma i);

// Lo que sube toda la página (icono, rótulo y detalle) cuando lleva dos líneas de
// subtítulo (PaginaMenu::texto2): la segunda iría de +79 a +106, y la más ancha,
// "ORBE.DEIMIAN86.DEV" (275 px en la 24), pisaría el anillo (su tinta llega a 167 px del
// centro, y el anillo empieza en 168). Subiendo 16, de +63 a +90: a 158, 10 por dentro
// (prueba_pagina_menu lo mide). El icono queda de -132 a -36: su esquina, a ~140.
constexpr int PAGINA_DOS_LINEAS_SUBIR = 16;
// Lo que baja la segunda línea respecto a la primera: el alto de la línea de
// montserrat_texto_24 (prueba_pagina_menu comprueba que es el de la fuente).
constexpr int PAGINA_DETALLE_LINEA = 27;

// Colores de la página p en el tema t: los del color p.color si no es -1 (con
// tema_color()), y si no, los de su sección (tema_seccion()).
ColoresSeccion pagina_colores(const Tema &t, const PaginaMenu &p);

// Los colores de las flechas ‹ › y de la pista "gira el borde" de p (paso 53), todos para
// pintar opacos: la encendida, en el acento; la apagada, el acento mezclado con el fondo
// a opa_punto_inactivo (como un punto inactivo), y la pista, a opa_secundario
// (tema_mezcla()). Con opacidad parcial, los trazos que se solapan sumaban opacidad.
struct ColoresFlechas {
  uint32_t encendida;
  uint32_t apagada;
  uint32_t pista;
};
ColoresFlechas pagina_colores_flechas(const Tema &t, const PaginaMenu &p);

// --- Puntos de posición ---
// Una columna vertical a la derecha: los inactivos son de 8×8 px y el activo una
// píldora de 8×22, con 6 px de hueco entre uno y otro. La columna entera mide
// 22 + 14 × (n - 1) px y va centrada en y = 0 (el centro de la pantalla): con 5
// opciones, 78 px (de -39 a +39); con 8, 120 (de -60 a +60); con 9 (MENU_OPCIONES_MAX, desde el
// paso 82.1), 134 (de -67 a +67). Como
// 22 y 14 son pares, todas las medidas salen enteras y la columna es simétrica.
constexpr int PAGINA_PUNTO = 8;           // lado de un punto inactivo y ancho de todos
constexpr int PAGINA_PUNTO_ACTIVO = 22;   // alto del punto activo
constexpr int PAGINA_PUNTO_HUECO = 6;     // entre dos puntos
constexpr int PAGINA_PUNTOS_X = 148;      // x del centro de la columna, desde el centro

// Alto de la columna de n puntos (n < 1 se toma como 1).
int pagina_puntos_alto(int n);

// Centro y (px, relativo al centro de la pantalla, + hacia abajo) del punto i de n con
// seleccion activa. n < 1 se toma como 1; i y seleccion se acotan a [0, n - 1].
int pagina_punto_y(int i, int n, int seleccion);

// La ventana (paso 84.1): con más de PAGINA_PUNTOS_VENTANA opciones solo se ven 5, una columna
// de 5 (78 px, de -39 a +39) con los centros de pagina_punto_y(j, 5, …). El elegido va en el del
// medio mientras puede y la ventana se desplaza con él; en los extremos, se acerca al borde. Si
// detrás de un extremo de la ventana quedan más opciones, el punto de ese extremo es más pequeño
// (PAGINA_PUNTO_BORDE) y más tenue (PAGINA_PUNTO_BORDE_OPA % de opa_punto_inactivo): avisa de que
// hay más. Con 5 o menos, todos, como siempre. Lo usan todas las columnas (vista_puntos_columna):
// DISPOSITIVO (9), FORMATO y la pausa (6), CONTADORES, la tirada (6 dados) y la lista de SCROLLS
// (hasta 16, más que MENU_OPCIONES_MAX: solo se pintan 5).
constexpr int PAGINA_PUNTOS_VENTANA = 5;
constexpr int PAGINA_PUNTO_BORDE = 4;       // lado del punto de un extremo con más detrás
constexpr int PAGINA_PUNTO_BORDE_OPA = 60;  // su opacidad: % de opa_punto_inactivo

// Un punto de la columna con ventana: la opción que dice (indice), su centro y, su tamaño
// (ancho × alto: 8×22 el elegido, 8×8 los demás, PAGINA_PUNTO_BORDE × PAGINA_PUNTO_BORDE el de un
// extremo con más detrás), si es el elegido y si es de un extremo con más detrás.
struct PuntoColumna {
  int indice = 0;
  int y = 0;
  int ancho = PAGINA_PUNTO;
  int alto = PAGINA_PUNTO;
  bool activo = false;
  bool borde = false;
};

// Cuántos puntos se ven con n opciones: n hasta PAGINA_PUNTOS_VENTANA; 5 con más (n < 1 → 1).
int pagina_puntos_visibles(int n);

// La primera opción que se ve con n opciones y seleccion elegida: 0 con 5 o menos; si no, la que
// deja la elegida en el medio, acotada a [0, n - 5]. seleccion se acota a [0, n - 1].
int pagina_puntos_primero(int n, int seleccion);

// El punto j (0 = el de arriba) de los pagina_puntos_visibles(n) que se ven. j se acota.
PuntoColumna pagina_punto(int j, int n, int seleccion);

// La opacidad de un punto de la columna (bg_opa): 255 el elegido, la de opa_inactivo los demás y
// PAGINA_PUNTO_BORDE_OPA % de ella el de un extremo con más detrás.
uint8_t pagina_punto_opa(const PuntoColumna &p, uint8_t opa_inactivo);

// --- Barra de niveles ---
// Una fila de segmentos en píldora de 36×12, con 6 px de hueco, centrada en x = 0 y en
// el hueco del valor (Montserrat 40, la caja de la integrada: de +50 a +94): centro en
// y = +73, de +67 a +79.
// Con 5 mide 5 × 36 + 4 × 6 = 204 px (de -102 a +102); con menos, se recentra. Su
// esquina más lejana, (102, 79), queda a ~129 px del centro, lejos del anillo (168), y
// por abajo a 63 px de la batería (+142). Como 36 + 6 = 42 es par, los
// centros salen enteros: con 5, -84, -42, 0, 42 y 84.
constexpr int PAGINA_SEGMENTO_ANCHO = 36;
constexpr int PAGINA_SEGMENTO_ALTO = 12;
constexpr int PAGINA_SEGMENTO_HUECO = 6;
constexpr int PAGINA_SEGMENTOS_Y = 73;    // y del centro de la fila, desde el centro

// Centro x (px, desde el centro de la pantalla) del segmento i de n. n se acota a
// [1, PAGINA_NIVELES_MAX] e i a [0, n - 1].
int pagina_segmento_x(int i, int n);

// --- Círculos de COLORES ---
// Una fila de n círculos (uno por jugador) de radio 21 con un borde de 3 en su acento,
// cada 52 px (10 de hueco), centrada en x = 0 y en el hueco del valor: centro en
// y = +68, de +47 a +89. Con 4 mide 4 × 42 + 3 × 10 = 198 px (de -99 a +99); su borde
// más lejano queda a ~125 px del centro, lejos del anillo (168), y por abajo a 52 px de
// la batería (MESA_BATERIA_ARRIBA, 141). Como 52 es par, los centros salen enteros:
// con 4, -78, -26, 26 y 78.
constexpr int PAGINA_CIRCULO_R = 21;
constexpr int PAGINA_CIRCULO_PASO = 52;
constexpr int PAGINA_CIRCULO_BORDE = 3;
constexpr int PAGINA_CIRCULOS_Y = 68;   // y del centro de la fila, desde el centro

// Centro x del círculo i de n. n se acota a [1, JUGADORES_MAX] e i a [0, n - 1].
int pagina_circulo_x(int i, int n);

// Colores de un círculo de COLORES con el color color de la paleta (tema_color()): el
// fondo, el de ese color; el borde y "Jn", su acento.
struct ColoresCirculo {
  uint32_t fondo;
  uint32_t borde;
  uint32_t texto;
};
ColoresCirculo colores_circulo(const Tema &t, int color);

// --- La fila de la paleta (COLOR de cada jugador) ---
// Un punto por color (CONFIG_COLORES, 8), cada 20 px, centrada en x = 0 y en y = +106,
// debajo del valor (que acaba en +94): de -70 a +70 los centros. Cada punto, de radio 6
// en el acento de su color; el que lleva el jugador, de radio 8 y con un borde de 2 en
// el color del texto (blanco); los que llevan los otros jugadores activos, de radio 4 y
// a opa_punto_inactivo (no se pueden elegir: la rueda se los salta). Su punto más bajo,
// +114, queda a 27 px de la batería (pagina_menu.cpp lo comprueba).
constexpr int PAGINA_PALETA_PASO = 20;
constexpr int PAGINA_PALETA_R = 6;
constexpr int PAGINA_PALETA_R_ACTUAL = 8;
constexpr int PAGINA_PALETA_BORDE_ACTUAL = 2;
constexpr int PAGINA_PALETA_R_OCUPADO = 4;
constexpr int PAGINA_PALETA_Y = 106;    // y del centro de la fila, desde el centro

// Centro x del punto del color i. i se acota a [0, CONFIG_COLORES - 1].
int pagina_paleta_x(int i);

// Radio del punto: PAGINA_PALETA_R_ACTUAL si es el actual, PAGINA_PALETA_R_OCUPADO si
// lo lleva otro jugador activo y PAGINA_PALETA_R si no (el actual gana a ocupado).
int pagina_paleta_r(bool actual, bool ocupado);

// Colores del punto del color i de la paleta: el relleno, su acento (opaco, o a
// opa_punto_inactivo si está ocupado y no es el actual) y, solo en el actual, un borde
// de PAGINA_PALETA_BORDE_ACTUAL px en t.texto (borde_ancho 0 en los demás).
struct ColoresPaleta {
  uint32_t relleno;
  uint8_t relleno_opa;
  uint32_t borde;
  int borde_ancho;
};
ColoresPaleta colores_paleta(const Tema &t, int i, bool actual, bool ocupado);
