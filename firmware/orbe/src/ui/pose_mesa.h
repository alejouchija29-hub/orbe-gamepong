// pose_mesa.h — Dónde va cada imagen de los textos de un jugador en MESA
// (Disposicion::Alrededor) y en DOS Y DOS (Disposicion::DosYDos, paso 51), sin LVGL: los glifos del número y "Jn", ya girados
// hacia su jugador (src/recursos/mesa, generados por herramientas/iconos/
// generar_iconos.py), y la etiqueta del contador ("VIDAS", generada en la placa al
// arrancar: ui/etiquetas_mesa, paso 50). La vista solo pone cada imagen con su centro en
// (x, y).
//
// Cómo se compone, en el marco del texto (u a lo largo del texto, v hacia "abajo" del
// texto, en px; sin girar, como si el jugador fuera J1, abajo):
// - El número: la pluma de cada glifo avanza el avance del anterior más el kerning del
//   par (mesa_medidas.h, en 1/16 px), y el número se centra por su tinta (de donde
//   empieza la del primer glifo a donde acaba la del último). La referencia de cada
//   glifo es su pluma más la mitad de su avance (u) y la línea media de la banda de los
//   dígitos (v = 0).
// - "Jn", por encima del número (hacia el centro de la pantalla): el centro de su tinta
//   en v = -(H/2 + Jh/2 redondeado hacia arriba a px + POSE_MESA_HUECO), con H el alto
//   de la banda de los dígitos (MESA_GLIFOS_ALTO_n) y Jh el de la tinta de "Jn". Como
//   mesa_textos (ui/pagina_mesa): el hueco nunca queda por debajo de POSE_MESA_HUECO por
//   las mitades de píxel.
// - La etiqueta del contador ("VIDAS"), por debajo (hacia el borde), igual con el alto de
//   su referencia (la tinta con lados pares, EtiquetaMesa::tinta): v = +(H/2 + Eh/2
//   redondeado hacia arriba + POSE_MESA_HUECO). Como antes del paso 48.11, cuando eran
//   imágenes del script; desde el paso 50 las genera la placa. El número sigue en el
//   centro del asiento, lleve etiqueta o no.
//   Una etiqueta que no cabe en el cristal (alguna esquina de su tinta, girada y en su
//   sitio, más allá de POSE_MESA_RADIO_MAX del centro) no se ve (paso 55, en lugar de la
//   decisión D5 del paso 50, que ocultaba en J1 la que pasaba de 14 px de alto para no pisar
//   la batería; el .ino lo dice en el Serial al arrancar). Con 4 jugadores (r 91, talla 55)
//   caben todas; con 2 (r 97, talla 90), hasta ~141 px de ancho con la altura de "VIDAS"
//   (~123 con 14 px de tinta); con 3, ~183 (~170). Ninguna de los juegos publicados se oculta
//   (el tope del editor es 106: prueba_juegos_publicados).
// A la pantalla: el centro del asiento (mesa_asiento) más la referencia girada con el
// giro del jugador (en el sentido de las agujas del reloj, con y hacia abajo:
// x = u·cos − v·sin, y = u·sin + v·cos), redondeado a px con lround, más el (dx, dy) de
// la caja de su imagen (mesa_medidas.h: dónde cae el centro del recorte respecto a la
// referencia, ya girado). Así sale el centro de la imagen, en px respecto al centro de
// la pantalla (+x a la derecha, +y abajo), como Entrada; la vista lo pasa a
// lv_obj_align(LV_ALIGN_CENTER, x, y). Las imágenes tienen ancho y alto pares, así que
// su esquina cae en un píxel entero.
// Se prueba en el PC (pruebas/prueba_pose_mesa.cpp): que nada pise las rayas, el borde
// del cristal ni el centro de la mesa (paso 55, MESA_CENTRO_LIBRE), ni se pisen entre sí, con
// todas las vidas posibles.
//
// DOS Y DOS (paso 51) con 4 jugadores es otra mesa (con 2 y 3, la de MESA): los asientos de
// mesa_asiento(DosYDos), la mitad de abajo a 0° y la de arriba a 180°, con los glifos del número
// de MESA 4 de ese giro (PoseSectorMesa::vista y juego dicen cuáles) y sus propios "Jn"
// (mesa_glifos_rotulos_dos: J2 a 0° y J4 a 180° no los tiene MESA). Además de lo de arriba, una
// etiqueta demasiado ancha para su cuadrante (más de 2 · (|cx| − POSE_MESA_RAYA_MARGEN) px de
// tinta, unos 116: la raya vertical está a 64 px de su centro) no se ve (decisión D9, como la
// del radio), en lugar de pisar la raya.
//
// La cápsula del cambio acumulado (paso 40; desde el paso 54, R7, en el sector de su jugador,
// en el sitio de su etiqueta: pose_capsula_en), orientada hacia su jugador: sus cifras,
// imágenes ya giradas como las demás; centradas por su avance, como el texto de la etiqueta
// de las demás vistas; y su fondo, un segmento (hx, hy) a cada lado de su centro que la vista
// dibuja como una línea gruesa de puntas redondas (POSE_CAPSULA_TRAZO): la píldora en
// cualquier ángulo, sin imágenes. Desde el paso 55 la batería no se ve en la partida: la de
// J1, abajo, ya no la tapa.

#pragma once

#include "../app/config_partida.h"
#include "../app/idioma.h"
#include "../app/juego.h"
#include "etiquetas_mesa.h"

// Lo que se deja entre la tinta de "Jn" y la del número, y entre la del número y la de
// la etiqueta, en px: el de FRENTE (MESA_TEXTOS_HUECO, ui/pagina_mesa.h; la prueba
// comprueba que coinciden).
constexpr int POSE_MESA_HUECO = 8;

// Hasta dónde puede llegar la tinta de la etiqueta desde el centro de la pantalla, en px
// (paso 55): el borde de dentro del arco del elegido (r 174 menos sus 7 px) con 3 px de
// aire, el RADIO_MAX de los demás textos (prueba_pose_mesa lo compara).
constexpr int POSE_MESA_RADIO_MAX = 164;

// Lo que deja como mínimo la tinta de la etiqueta en DOS Y DOS con 4 hasta el eje de la raya
// vertical, en px: media raya (1,5) y 4 de aire, redondeado hacia arriba (prueba_pose_mesa
// pide 5,5 desde el eje con la tinta ya puesta en píxeles enteros).
constexpr int POSE_MESA_RAYA_MARGEN = 6;

// Cuántos glifos tiene como mucho un número de vidas ("-99", "999": JUEGO_VALOR_MIN..
// JUEGO_VALOR_MAX).
constexpr int POSE_MESA_CIFRAS = 3;

// Una imagen de la mesa: si se ve, cuál y dónde va su centro.
// imagen: en el número, el glifo (0 el '-', 1..10 los '0'..'9': el índice de
// mesa_glifos_digitos[v][j]); en "Jn", el jugador j (mesa_glifos_rotulos[i][v][j]); en
// la etiqueta, el índice de su giro (EtiquetaMesa::giros, el orden de mesa_capsula_giro).
// Con v = jugadores - 2 e i el idioma (pose_mesa_idioma()).
struct PiezaMesa {
  bool visible;
  int imagen;
  int x, y;   // centro de la imagen, en px respecto al centro de la pantalla
};

// Las imágenes de un jugador: los glifos de su número (los que sobran, sin ver), "Jn" y
// la etiqueta (solo si se pide). Y de qué tablas salen sus imágenes (mesa_glifos.h): el
// número, de mesa_glifos_digitos[vista][juego] (en MESA, juego es el propio jugador; en DOS Y
// DOS con 4, el de MESA 4 con su mismo giro), y "Jn", de mesa_glifos_rotulos[idioma][vista][j]
// o, si rotulo_dos, de mesa_glifos_rotulos_dos[idioma][j].
struct PoseSectorMesa {
  PiezaMesa numero[POSE_MESA_CIFRAS];
  PiezaMesa rotulo;
  PiezaMesa etiqueta;
  int vista = 0;
  int juego = 0;
  bool rotulo_dos = false;
  // Paso 62: "Jn" es el nombre (ui/nombres_mesa): rotulo.imagen es el índice de su giro en
  // EtiquetaMesa::giros (el de mesa_capsula_giro), como la etiqueta.
  bool rotulo_nombre = false;
};

// Las imágenes del jugador j (0..jugadores - 1, con jugadores normalizados a 2..4, como
// mesa_asiento) con el número numero (el texto de formato_contador_texto: '-' y
// '0'..'9', hasta POSE_MESA_CIFRAS) y, debajo, la etiqueta etiqueta (la de
// etiquetas_mesa_de(); nullptr: ninguna). Un j fuera de rango no pinta
// nada (todo sin ver); un carácter que no es de los glifos (o un número más largo) deja
// sin ver el número entero, pero no "Jn" ni la etiqueta. "Jn" es la imagen del idioma
// ("P1" en inglés, paso 34), con su tinta y su caja; el número es el mismo en todos.
PoseSectorMesa pose_mesa(int jugadores, int j, const char *numero, Idioma idioma,
                         const EtiquetaMesa *etiqueta = nullptr);

// Lo mismo con la mesa de la disposición d: MESA o DOS Y DOS (paso 51; con 2 y 3 jugadores,
// la misma que MESA). Cualquier otra, como MESA. pose_mesa() es pose_mesa_en(Alrededor, …).
// nombre (paso 62): la imagen del nombre del jugador (nombres_mesa_de(); nullptr: el "Jn" del
// script), en el sitio de "Jn": apartada del número según su tinta, como "Jn".
PoseSectorMesa pose_mesa_en(Disposicion d, int jugadores, int j, const char *numero,
                            Idioma idioma, const EtiquetaMesa *etiqueta = nullptr,
                            const EtiquetaMesa *nombre = nullptr);

// El índice del idioma en las tablas de mesa_medidas.h y mesa_glifos.h (la primera
// dimensión de las de "Jn"): el de app/idioma.h, y uno desconocido, el de serie (como
// texto() en ui/textos).
int pose_mesa_idioma(Idioma idioma);

// Cuántas imágenes tiene como mucho la cápsula: el signo y 3 cifras (FORMATO_CAMBIO_MAX).
constexpr int POSE_CAPSULA_GLIFOS = 4;
// El grosor de su línea, en px. Par (no los 27 de FORMATO_CAPSULA_ALTO): así el cuerpo y las
// puntas de lv_draw_sw_line quedan centrados en el centro de la pantalla en todos los giros,
// como las imágenes, de ancho y alto pares.
constexpr int POSE_CAPSULA_TRAZO = 28;

// La cápsula de MESA y DOS Y DOS. giro es el índice del giro en mesa_capsula_giro (y en
// mesa_capsula_glifos y mesa_capsula_caja); PiezaMesa::imagen, el glifo (0 '+', 1 '−',
// 2..11 '0'..'9'); (hx, hy), medio segmento desde su centro, en px: la línea va de
// (cx - hx, cy - hy) a (cx + hx, cy + hy), con (cx, cy) su centro, en px respecto al centro de
// la pantalla, en el sector de su jugador.
struct PoseCapsulaMesa {
  bool visible;
  int giro;
  PiezaMesa glifos[POSE_CAPSULA_GLIFOS];
  int hx, hy;
  int cx, cy;
};

// La cápsula con el texto cambio (el de formato_cambio: "+3", FORMATO_MENOS "3") en la mesa
// de la disposición d (MESA o DOS Y DOS; con 2 y 3, la misma; cualquier otra, como MESA), en
// el sector del jugador j (con jugadores normalizados a 2..4, como pose_mesa), en el sitio de
// su etiqueta (como FRENTE) y con el giro de sus textos: su centro, en el eje del asiento, a
// ⌈(H + Ch) / 2⌉ + POSE_MESA_HUECO px del número (H, la banda de los dígitos; Ch, la de las
// cifras de la cápsula, MESA_CAPSULA_ALTO), hacia fuera (paso 54, R7; hasta entonces, en MESA
// iba en el centro). Todo sin ver con j fuera de rango y con cualquier otro texto: "",
// nullptr, sin signo, más de 3 cifras o un carácter que no es de los glifos.
PoseCapsulaMesa pose_capsula_en(Disposicion d, int jugadores, int j, const char *cambio);
