// mesa.h — Dónde se sienta cada jugador en la pantalla redonda, sin LVGL: el sector de
// cada uno, el centro de sus textos, a quién se ha tocado y el tramo del anillo que se
// le pinta (FRENTE, MESA, Disposicion::Alrededor, y DOS Y DOS), la fila y el tramo de cada uno en
// la lista (LISTA) y la franja y las tarjetas de FOCO (paso 69.6). Las vistas solo copian estos
// números.
//
// Convención de ángulos: la de LVGL (lv_arc), en grados: 0° a las 3 y creciendo en el
// sentido de las agujas del reloj (90° abajo, 180° a las 9, 270° arriba). Es la misma que
// da atan2(y, x) con +y hacia abajo, como las coordenadas de Entrada (respecto al centro
// de la pantalla, +x a la derecha). Un sector va de a1 a a2 (a1 < a2), con a1 en
// [0, 360) y a2 que puede pasar de 360 (270..450 es "de arriba, por la derecha, hasta
// abajo"), como POSE_ANILLO_FIN (pose_tirada.h).
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include "../app/config_partida.h"
#include "navegacion.h"

// Hueco de abajo del anillo: el de vista_anillo va de 120° a 60° (+ 360). Están aquí sin
// LVGL (vista_anillo.h incluye <lvgl.h>); vista_anillo.cpp comprueba con un static_assert
// que coinciden con VISTA_ANILLO_INICIO y VISTA_ANILLO_FIN. Lo usan los menús (con la
// batería en el hueco), LISTA y FOCO (con el botón del menú radial en el hueco desde el paso 57:
// mesa_tramo, mesa_anillo); las mesas con sectores, no (mesa_arco, paso 55).
constexpr int MESA_ANILLO_INICIO = 120;
constexpr int MESA_ANILLO_FIN = 420;

// El centro de la mesa (paso 55): en FRENTE, MESA y DOS Y DOS, un círculo de
// MESA_CENTRO_RADIO px en el centro de la pantalla (fondo mesa_separador y un borde de
// MESA_CENTRO_BORDE px en Tema::mesa_centro_borde) con el icono de la fila y, en un contador
// por rival, la punta hacia la víctima y la muesca hacia el rival (ui/centro_mesa). Nada de
// los sectores (números, "Jn", etiquetas, cápsulas) entra en la zona libre, a menos de
// MESA_CENTRO_LIBRE px del centro (el círculo y MESA_CENTRO_AIRE px de aire): lo miden
// prueba_pagina_mesa (FRENTE) y prueba_pose_mesa (MESA y DOS Y DOS).
constexpr int MESA_CENTRO_RADIO = 32;
constexpr int MESA_CENTRO_BORDE = 2;
// Con TURNOS (paso 59), el borde del círculo es el aro del turno: MESA_CENTRO_BORDE_TURNO px en el
// acento del que juega (decisión 14a).
constexpr int MESA_CENTRO_BORDE_TURNO = 3;
constexpr int MESA_CENTRO_AIRE = 4;
constexpr int MESA_CENTRO_LIBRE = MESA_CENTRO_RADIO + MESA_CENTRO_AIRE;   // 36

// Zonas muertas del toque, en px: un toque en ellas no elige a nadie (mesa_jugador_en da
// -1), porque ahí no se sabe a quién se quería tocar.
constexpr int MESA_RADIO_MUERTO = MESA_CENTRO_LIBRE;   // el centro, donde se juntan todos los
                                                       // sectores: el círculo y su aire (24
                                                       // hasta el paso 55). Desde el paso 57,
                                                       // tocarlo abre el menú radial
                                                       // (partida_boton_en).
constexpr int MESA_RADIO_CRISTAL = 178;    // más allá, fuera del cristal (o en su borde)
constexpr int MESA_MARGEN_SEPARADOR = 8;   // a cada lado de la raya entre dos sectores

// Lo que se recorta del arco de cada sector en sus extremos, en grados, para que los de
// dos jugadores vecinos no se toquen (mesa_arco).
constexpr int MESA_ARCO_MARGEN = 4;

// El sitio de un jugador en la mesa.
struct AsientoMesa {
  int a1, a2;   // su sector, en grados (ver la convención arriba)
  int cx, cy;   // centro de sus textos, en px respecto al centro de la pantalla
  int giro;     // cuánto se giran sus textos, en grados, en el sentido de las agujas del
                // reloj (en FRENTE, 0: todo derecho; en MESA, hacia su jugador)
};

// Con LISTA no hay sectores: cada jugador tiene una fila (mesa_fila), y AsientoMesa solo
// dice su centro (cx = 0, cy el de su fila) con un sector vacío (a1 == a2 == 0).

// El asiento del jugador j (0..jugadores - 1) con la disposición d y jugadores
// (normalizados a [MESA_JUGADORES_MIN, JUGADORES_MAX]; con 1 solo hay asiento en SOLO). En FRENTE (los centros, desde el paso
// 55, apartados del círculo del centro):
//   2: J1 a la izquierda (90..270, (-98, 0)), J2 a la derecha (270..450, (98, 0)).
//   3: en Y: J1 arriba (210..330), J2 abajo a la derecha (330..450), J3 abajo a la
//      izquierda (90..210); el centro, a r = 96 en el ángulo medio.
//   4: como las páginas de un libro: J1 arriba a la izquierda (180..270), J2 arriba a la
//      derecha (270..360), J3 abajo a la izquierda (90..180) y J4 abajo a la derecha
//      (0..90); el centro, en (±59, ±80).
// En MESA (Disposicion::Alrededor), alrededor de la mesa: J1 abajo, derecho, y los demás
// en el sentido de las agujas del reloj, cada uno con sus textos girados hacia él (giro,
// el ángulo medio de su sector menos 90). Los centros, con el radio con el que cabe la
// talla más grande de los textos girados (ui/pose_mesa, paso 31.4):
//   2: J1 abajo (0..180, centro (0, 97)), J2 arriba (180..360, (0, -97), giro 180).
//   3: J1 abajo (30..150, (0, 92)), J2 arriba a la izquierda (150..270, (-80, -46), giro
//      120) y J3 arriba a la derecha (270..390, (80, -46), giro 240).
//   4: J1 abajo (45..135, (0, 91)), J2 a la izquierda (135..225, (-91, 0), giro 90), J3
//      arriba (225..315, (0, -91), giro 180) y J4 a la derecha (315..405, (91, 0), giro
//      270).
// En DOS Y DOS (Disposicion::DosYDos, paso 51), una mesa cuadrada: con 4, los cuadrantes
// rectos de FRENTE (rayas en cruz) con la mitad de arriba girada 180°, en el sentido de las
// agujas del reloj como MESA: J1 abajo a la derecha (0..90, (64, 60)), J2 abajo a la
// izquierda (90..180, (-64, 60)), J3 arriba a la izquierda (180..270, (-64, -60), giro 180)
// y J4 arriba a la derecha (270..360, (64, -60), giro 180). Con 2 y 3, los de MESA.
// Con SOLO (paso 85.2, un jugador) y con UNO cada jugador tiene la pantalla entera para él solo: 0..360,
// con el centro en (0, 0) y sin giro. FOCO, igual que UNO (su franja y sus tarjetas, paso 69.6,
// no son asientos: mesa_tarjeta). Con LISTA, {0, 0, 0, cy, 0}: el centro de su fila
// y sin sector (así mesa_arco no da tramos y mesa_rectangulo dice que no es un
// rectángulo). Un j fuera de rango da un sector vacío (a1 == a2 == 0) en (0, 0), y con 1 jugador
// (salvo SOLO) todo es vacío o -1 en lo que sigue: no hay mesa que preguntar (paso 85.2).
AsientoMesa mesa_asiento(Disposicion d, int jugadores, int j);

// El ángulo medio del sector del jugador j con la disposición d y jugadores (normalizados),
// en grados en [0, 360) con la convención de arriba: hacia dónde queda su sitio visto desde el
// centro (la punta y la muesca del centro, paso 55). FRENTE: con 2, 180 y 0; con 3, 270, 30 y
// 150; con 4, 225, 315, 135 y 45. MESA (y DOS Y DOS con 2 y 3): con 2, 90 y 270; con 3, 90,
// 210 y 330; con 4, 90, 180, 270 y 0. DOS Y DOS con 4: 45, 135, 225 y 315. -1 sin sectores
// (LISTA, UNO, FOCO) o con un j fuera de rango.
int mesa_angulo(Disposicion d, int jugadores, int j);

// Si la mesa de la disposición d pinta sus textos con imágenes ya giradas (ui/pose_mesa):
// MESA y DOS Y DOS (paso 51), con cualquier número de jugadores. FRENTE, con etiquetas.
bool mesa_con_imagenes(Disposicion d);

// Si la mesa es la cuadrada de DOS Y DOS (paso 51): DOS Y DOS con 4 jugadores (normalizados),
// con sus asientos, sus giros (0° y 180°) y sus "Jn". Con 2 y 3, DOS Y DOS es MESA. (Hasta el
// paso 54 se llamaba mesa_capsula_en_sector: era la única mesa con la cápsula en el sector;
// desde el 54 la llevan todas.)
bool mesa_cuadrada(Disposicion d, int jugadores);

// A qué jugador corresponde un toque en (x, y) (px respecto al centro, como Entrada), o
// -1 si a ninguno: en el círculo del centro (r < MESA_RADIO_MUERTO), fuera del cristal
// (r > MESA_RADIO_CRISTAL) o a menos de MESA_MARGEN_SEPARADOR px de la raya que separa
// dos sectores (la distancia perpendicular a esa raya, que sale del centro). Con UNO,
// siempre -1: no hay nadie más a quien tocar. Con MESA y DOS Y DOS, como con FRENTE, con
// sus sectores (las mismas zonas muertas). Con FOCO, también -1: sus tarjetas dependen del
// de arriba y se tocan con mesa_tarjeta_en (paso 69.6). Con LISTA,
// por bandas horizontales (ver mesa_fila más abajo).
int mesa_jugador_en(Disposicion d, int jugadores, int x, int y);

// Medio lado de la pantalla, en px (360×360): lo que hay del centro a cada borde.
constexpr int MESA_MEDIO_LADO = 180;

// El fondo de un sector como rectángulo, si lo es: un sector que es un cuadrante (90°)
// o media pantalla (180°), con sus rayas en los ejes, es dentro del cristal lo mismo
// que un rectángulo (el cristal redondo recorta las esquinas), y un rectángulo es lo
// más barato de pintar. También la pantalla entera (UNO: 0..360). Cualquier otro (los
// de 120° con 3 jugadores, y en MESA con 4 los de 90° con sus rayas en diagonal) no lo
// es (en MESA solo son rectángulos los de 2: media pantalla abajo y arriba; en DOS Y DOS
// con 4, los cuatro cuadrantes): la vista lo pinta como una cuña (un lv_arc tan
// ancho como su radio). En px respecto al centro, como Entrada: de x1 a x2 y de y1 a y2
// sin incluir x2 ni y2 (ancho x2 - x1); todo a 0 si no es un rectángulo.
struct RectMesa {
  bool es_rect;
  int x1, y1, x2, y2;
};
RectMesa mesa_rectangulo(Disposicion d, int jugadores, int j);

// Qué se ve en la partida: la mesa (todos los jugadores a la vez, cada uno en su
// sector) o el foco (paso 69.6: la franja del de arriba y las tarjetas de los demás,
// ui/vista_foco). Hasta el paso 73 había una tercera, la celda de UNO (a pantalla completa).
enum class ModoPartida { Mesa, Foco };

// La mesa con FRENTE, MESA, DOS Y DOS o LISTA, en todas las filas: VENENO y COMANDANTE se ven también
// con la disposición elegida (paso 38). Con FOCO, el foco en todas las filas; UNO (reservada
// desde el paso 72) se ve como FOCO. Es lo que mira el gestor para saber si un toque elige a un jugador
// (partida_jugador_en).
ModoPartida partida_vista(const ConfigPartida &c);

// A qué jugador elige un toque en (x, y) en la partida, o -1 si a ninguno: con la mesa,
// mesa_jugador_en (LISTA en un contador por rival, paso 69.5,
// mesa_victima_en_lista con el rival de la fila, quien ataca). Con el foco, -1: sus tarjetas
// dependen del de arriba, que no está en la navegación (el gestor usa mesa_tarjeta_en y
// mesa_franja_en, paso 69.6).
int partida_jugador_en(const ConfigPartida &c, const Navegacion &n, int x, int y);

// El botón de la partida (paso 57): lo que abre el menú radial (ui/radial). En FRENTE, MESA y DOS
// Y DOS, el círculo del centro (r < MESA_RADIO_MUERTO); en LISTA y FOCO, un círculo de
// PARTIDA_BOTON_RADIO px abajo, en el hueco del anillo (el de la batería hasta el paso 55),
// centrado en (0, PARTIDA_BOTON_DY): de y = 115 a 165 (paso 69: más grande, antes r 19 en +146,
// de 127 a 165; abajo sigue tocando el anillo por dentro, r 165). Un toque a PARTIDA_BOTON_TOQUE
// px o menos de su centro es suyo (de y = 106 a 174). Se mira antes que partida_jugador_en(): en
// LISTA con 4, la banda de la última fila llega hasta +118 (su borde, +110, más
// MESA_LISTA_MARGEN_FUERA), y lo que cae a 34 px o menos del centro del botón es del botón; a los
// lados de la fila, de ella.
constexpr int PARTIDA_BOTON_DY = 140;
constexpr int PARTIDA_BOTON_RADIO = 25;
constexpr int PARTIDA_BOTON_BORDE = 2;
constexpr int PARTIDA_BOTON_BORDE_TURNO = 3;   // paso 59: el aro del turno, como el del centro
constexpr int PARTIDA_BOTON_TOQUE = 34;
// Si la partida con la config c lleva el botón abajo (UNO, LISTA y FOCO) y no en el centro.
bool partida_boton_abajo(const ConfigPartida &c);
// Si un toque en (x, y) (px respecto al centro, como Entrada) es el botón.
bool partida_boton_en(const ConfigPartida &c, int x, int y);

// --- FOCO: la franja del de arriba y las tarjetas de los demás (paso 69.6) ---
// Hasta el paso 69.5, FOCO era la celda de UNO con los demás en burbujas alrededor. Desde el
// 69.6 tiene su pantalla (ui/vista_foco): arriba, una franja en el fondo del jugador "de arriba"
// (el que juega con TURNOS, o el que se ha tocado) con su nombre, su número y el rótulo del
// contador, y debajo, sobre negro, una tarjeta por cada uno de los demás. En px respecto al
// centro de la pantalla (+y abajo):
// - la franja, de -180 a MESA_FRANJA_ABAJO (+30): el nombre (la 24) en MESA_FOCO_NOMBRE_DY, el
//   número (montserrat_foco_96, línea de 70) en MESA_FOCO_NUMERO_DY (de -85 a -15) y el pie (la
//   24) en MESA_FOCO_PIE_DY; el aro, el tramo de arriba del anillo (MESA_FOCO_ARO_INICIO..FIN),
//   cae entero sobre ella (en 196° llega a y -47);
// - la flecha de la víctima elegida, de MESA_FOCO_FLECHA_ARRIBA a _ABAJO, sobre su tarjeta;
// - las tarjetas, centradas en y MESA_TARJETA_CY (mesa_tarjeta): de 72 × 52 (de +53 a +105) y la
//   elegida, de 92 × 64 (de +47 a +111), en sitios fijos (crecer no corre a las vecinas): con 4
//   jugadores, x -84, 0 y +84; con 3, -46 y +46; con 2, una en el centro. Por encima del botón
//   (su círculo empieza en +115) y con las esquinas, contando su radio, a r <= 166 (prueba_mesa).
constexpr int MESA_FRANJA_ABAJO = 30;
constexpr int MESA_FOCO_NOMBRE_DY = -112;
constexpr int MESA_FOCO_NUMERO_DY = -50;
constexpr int MESA_FOCO_PIE_DY = 6;
constexpr int MESA_FOCO_ARO_INICIO = 196;
constexpr int MESA_FOCO_ARO_FIN = 344;
// SOLO (paso 85.5): la partida de uno es FOCO sin tarjetas: la franja ocupa toda la pantalla (en el
// fondo del jugador), el nombre, el número y el pie van más repartidos (el botón sigue abajo, de
// y 115 a 165) y el aro es el anillo entero de las pantallas (mesa_anillo(), con su hueco para el
// botón). El nombre, a 7 px más abajo que en FOCO, cabe en el hueco medido de FOCO (222: más
// abajo el cristal es más ancho).
constexpr int MESA_SOLO_NOMBRE_DY = -105;
constexpr int MESA_SOLO_NUMERO_DY = -20;
constexpr int MESA_SOLO_PIE_DY = 52;
constexpr int MESA_FOCO_FLECHA_ARRIBA = 32;
constexpr int MESA_FOCO_FLECHA_ABAJO = 44;
constexpr int MESA_TARJETA_CY = 79;
constexpr int MESA_TARJETA_ANCHO = 72;
constexpr int MESA_TARJETA_ALTO = 52;
constexpr int MESA_TARJETA_RADIO = 12;
constexpr int MESA_TARJETA_ELEGIDA_ANCHO = 92;
constexpr int MESA_TARJETA_ELEGIDA_ALTO = 64;
constexpr int MESA_TARJETA_ELEGIDA_RADIO = 14;
constexpr int MESA_TARJETA_BORDE = 3;   // el blanco de la elegida (por dentro de su caja)
// Lo más lejos que llega una esquina (con su radio) del centro: por dentro del anillo (r 168).
constexpr int MESA_TARJETA_RADIO_MAX = 166;

// Una tarjeta: su centro, su tamaño y el radio de sus esquinas, en px.
struct TarjetaMesa {
  int cx, cy;
  int ancho, alto;
  int radio;
};

// La tarjeta del hueco k (1..jugadores - 1, de izquierda a derecha), normal o elegida, con
// jugadores (normalizados). Un k fuera de rango da todo a 0.
TarjetaMesa mesa_tarjeta(int jugadores, int k, bool elegida = false);

// Quién va en el hueco k con arriba de arriba: (arriba + k) % n, el siguiente en jugar primero.
// Un k o un arriba fuera de rango da -1.
int mesa_tarjeta_jugador(int jugadores, int arriba, int k);
// Y al revés: el hueco del jugador j (1..n - 1), o -1 si es el de arriba o no juega.
int mesa_tarjeta_hueco(int jugadores, int arriba, int j);

// El toque: una tarjeta es suya de MESA_TARJETA_TOQUE_ARRIBA a _ABAJO en y y, en x, a la mitad
// de la distancia entre dos sitios menos 2 px (con 4, 40 px a cada lado; con 3, 44) o, con una
// sola, a MESA_TARJETA_TOQUE_X; la franja, por encima de MESA_FRANJA_TOQUE_ABAJO. Entre las dos
// (la flecha), de nadie; fuera del cristal (r > MESA_RADIO_CRISTAL), tampoco. Abajo, el botón
// (desde y 106) se mira antes (partida_boton_en).
constexpr int MESA_FRANJA_TOQUE_ABAJO = 36;
constexpr int MESA_TARJETA_TOQUE_ARRIBA = 42;
constexpr int MESA_TARJETA_TOQUE_ABAJO = 116;
constexpr int MESA_TARJETA_TOQUE_X = 50;
// A qué jugador corresponde un toque en (x, y) en las tarjetas con arriba de arriba, o -1.
int mesa_tarjeta_en(int jugadores, int arriba, int x, int y);
// Si un toque en (x, y) es de la franja.
bool mesa_franja_en(int x, int y);

// --- LISTA: una fila por jugador, de arriba abajo, y el anillo repartido en tramos ---

// La fila (la píldora) de un jugador en la lista, en px respecto al centro: centrada en
// x = 0 y en y = cy, de alto × ancho. Las medidas, por número de jugadores:
//   2: alto 84, ancho 236, cy -34 y +58.
//   3: alto 66, ancho 224, cy -60, +8 y +76 (de -93 a +109).
//   4: alto 52, ancho 214, cy -72, -20, +32 y +84 (de -98 a +110, pegadas).
// No van centradas en vertical: arriba queda sitio para el título ("VIDAS", en
// MESA_LISTA_TITULO_DY) y abajo, para el botón (paso 69: ninguna fila baja de
// PARTIDA_BOTON_DY - PARTIDA_BOTON_RADIO - 4 = +111; hasta el 68, con 3 y 4 llegaban a +113 y
// +122). Todas caben en el círculo con sus esquinas a r ≤ 163 (prueba_mesa lo comprueba).
struct FilaMesa {
  int cy;      // centro, en px respecto al centro de la pantalla (+y abajo)
  int alto;    // en px
  int ancho;   // en px
};
// Con jugadores normalizados; un j fuera de rango da {0, 0, 0}.
FilaMesa mesa_fila(int jugadores, int j);

// En una fila por rival (paso 41) la lista habla de la pareja. Desde el paso 69.5, de quien ataca:
// arriba, su píldora ("ANA ATACA", la de la cabecera, MESA_LISTA_PILDORA_CY) con el rótulo del
// contador encima ("COMANDANTE", en MESA_LISTA_ETIQUETA_DY), y debajo sus víctimas, todos los
// demás, en filas que van de -74 a +102 como mucho (por encima del botón, como las de mesa_fila):
//   1 víctima: alto 84, ancho 236, cy +20.
//   2:         alto 66, ancho 240, cy -28 y +42.
//   3:         alto 56, ancho 240, cy -46, +14 y +74.
// Hasta el 69.4, la víctima iba arriba en una píldora fija (la cabecera, "J1 / 31 VIDAS", de 200 ×
// 42 en y -104) y las filas eran de sus rivales. Un k (0 la primera víctima, en orden de jugador
// sin el atacante) fuera de rango da {0, 0, 0}.
constexpr int MESA_LISTA_ETIQUETA_DY = -142;
FilaMesa mesa_fila_rival(int rivales, int k);
// El rótulo de encima (paso 69.5, ui/pagina_mesa): el nombre del contador en la Montserrat 14
// ("COMANDANTE"), si cabe en MESA_LISTA_PAREJA_ROTULO_MAX px (su tinta, de y -147 a -137, con
// las esquinas a r <= 163: prueba_pagina_mesa) y solo lleva glifos de la 14; si no, su etiqueta
// de la mesa ("CMDR"), como el radial.
constexpr int MESA_LISTA_PAREJA_ROTULO_MAX = 140;
constexpr int MESA_LISTA_PAREJA_ROTULO_TALLA = 14;
// La cápsula del sitio del rótulo (paso 69.5: la de las vidas de la víctima), centrada en y
// MESA_LISTA_PAREJA_CAPSULA_DY: un poco más arriba que el rótulo, para que su caja (de alto
// FORMATO_CAPSULA_ALTO) quede a 2 px o más de la píldora de quien ataca (de -130) y sus puntas, a
// r <= 163 con "−999" (prueba_pagina_mesa).
constexpr int MESA_LISTA_PAREJA_CAPSULA_DY = -146;

// A qué víctima corresponde un toque en (x, y) en esas filas, con ese atacante, o -1 (paso 69.5;
// hasta el 69.4, mesa_rival_en_lista, con la víctima): por bandas, como mesa_jugador_en con
// LISTA (lo de arriba no es de ninguna fila: lo mira mesa_lista_cabecera_en). Solo cuenta y,
// salvo por el cristal.
int mesa_victima_en_lista(int jugadores, int atacante, int x, int y);

// El centro (en y, respecto al centro de la pantalla) del título de la lista ("VIDAS",
// Montserrat 14), por encima de la primera fila.
constexpr int MESA_LISTA_TITULO_DY = -120;

// La píldora de la cabecera de LISTA (paso 69.4, ui/pagina_mesa): en un contador atribuible con
// atacante, "ANA ATACA" en lugar del título. Centrada en x = 0 y en MESA_LISTA_PILDORA_CY, de
// MESA_LISTA_PILDORA_ALTO (de −130 a −102): con 4 jugadores, a 4 px de la primera fila (−98); con
// 3, a 9 (−93); con 2, a 26 (−76). Su ancho lo da el texto (ui/pagina_mesa: lo más ancho, a
// r <= 163).
constexpr int MESA_LISTA_PILDORA_CY = -116;
constexpr int MESA_LISTA_PILDORA_ALTO = 28;
// Su toque (paso 69.4: tocarla elige quién ataca, como la de UNO): una banda de y =
// MESA_LISTA_PILDORA_TOQUE_ARRIBA a _ABAJO y |x| <= _X, que coge también el título cuando no hay
// atacante. Acaba 1 px por encima de donde empieza el toque de la primera fila con 4 (su borde,
// −98, menos MESA_LISTA_MARGEN_FUERA: −106), así que no se solapan con ninguna lista
// (prueba_mesa); del botón de abajo (de +106), lejos.
constexpr int MESA_LISTA_PILDORA_TOQUE_ARRIBA = -150;
constexpr int MESA_LISTA_PILDORA_TOQUE_ABAJO = -107;
constexpr int MESA_LISTA_PILDORA_TOQUE_X = 110;
// Si un toque en (x, y) cae en esa banda (sin mirar la disposición ni el contador: eso lo mira
// el gestor, solo en LISTA y en un contador atribuible o, desde el paso 69.5, por rival: ahí la
// píldora es la de quien ataca y la banda coge también el rótulo de encima). Con las filas de
// las víctimas (de -74 como mucho, -82 con su margen), tampoco se solapa (prueba_mesa).
bool mesa_lista_cabecera_en(int x, int y);

// La última fila de píxeles libre por encima de la batería (vista_bateria, en
// lv_layer_top()), en y respecto al centro: su etiqueta empieza justo debajo. Aquí, sin
// LVGL; vista_bateria.cpp comprueba con un static_assert que sale de VISTA_BATERIA_DY
// y del alto de su línea.
constexpr int MESA_BATERIA_ARRIBA = 141;
// Su caja, para lo que tiene que quedar fuera de ella: el alto de la línea de
// montserrat_bateria_20 (prueba_fuentes) y la mitad de su ancho máximo.
constexpr int MESA_BATERIA_ALTO = 17;
constexpr int MESA_BATERIA_MEDIO_ANCHO = 50;

// El toque en la lista (mesa_jugador_en con LISTA), por bandas horizontales: cada fila
// llega hasta el punto medio con su vecina y las de los extremos, hasta su borde ±
// MESA_LISTA_MARGEN_FUERA. A menos de MESA_LISTA_MARGEN_MEDIO px de un punto medio, de
// nadie (no se sabe a cuál se quería tocar); fuera del cristal (r > MESA_RADIO_CRISTAL),
// tampoco. Sin centro muerto: aquí no se juntan sectores, el centro cae dentro de una
// fila o entre dos (y entonces lo decide su punto medio). La x no cuenta (salvo por el
// cristal): la fila es de lado a lado.
constexpr int MESA_LISTA_MARGEN_MEDIO = 4;
constexpr int MESA_LISTA_MARGEN_FUERA = 8;

// El tramo del anillo de un jugador en la lista: el anillo (MESA_ANILLO_INICIO..
// MESA_ANILLO_FIN, 300°) partido en tantos huecos iguales como jugadores (300 / n), en
// el orden de las filas (J1 empieza abajo a la izquierda, en 120°, y sigue por arriba en
// el sentido de las agujas), con MESA_TRAMO_SEPARACION grados de separación entre dos
// (la mitad en cada extremo del hueco): inicio = 120 + j·hueco + 4, fin = inicio +
// hueco - 8. Con 2, 124..266 y 274..416; con 3, de 92°; con 4, de 67°. Un j fuera de
// rango da {0, 0}.
constexpr int MESA_TRAMO_SEPARACION = 8;
struct TramoMesa {
  int inicio, fin;   // en grados, como el anillo (fin hasta 420)
};
TramoMesa mesa_tramo(int jugadores, int j);

// El arco que se pinta en el sector de un jugador de FRENTE, MESA o DOS Y DOS, un tramo: su
// sector con MESA_ARCO_MARGEN grados menos en cada extremo (inicio = a1 + 4, fin = a2 - 4),
// sin hueco abajo (paso 55: la batería ya no se ve en la partida y el anillo de las mesas
// se cierra). inicio en [0, 360) y fin < inicio + 360, que puede pasar de 360 (con FRENTE 2,
// J2 va de 274 a 446; LVGL lo normaliza en lv_arc_set_bg_angles()). Hasta el paso 54 había
// dos tramos para J1 de MESA, partido por la batería. Con UNO (sin rayas), el anillo entero
// de las pantallas, con su hueco abajo (MESA_ANILLO_INICIO..MESA_ANILLO_FIN), sin márgenes.
// Con LISTA, FOCO o un j fuera de rango, ninguno ({0, 0}: fin == inicio). Su llenado, con
// mesa_tramo_hasta(), como los tramos de la lista.
TramoMesa mesa_arco(Disposicion d, int jugadores, int j);

// Lo mismo, con el anillo partido entre los rivales de una fila por rival (paso 41): con 1,
// 124..416; con 2, 124..266 y 274..416; con 3, 124..216, 224..316 y 324..416. No sale de
// mesa_tramo porque esa normaliza a 2 jugadores como poco. Un k fuera de rango da {0, 0}.
TramoMesa mesa_tramo_rival(int rivales, int k);

// El anillo entero como un tramo (MESA_ANILLO_INICIO..MESA_ANILLO_FIN): el medidor de la
// celda (paso 38).
constexpr TramoMesa mesa_anillo() { return {MESA_ANILLO_INICIO, MESA_ANILLO_FIN}; }

// El aro de SOLO (paso 85.5): el anillo entero, como el de la celda.
constexpr TramoMesa mesa_aro_solo() { return mesa_anillo(); }

// El aro de FOCO (paso 69.6): el tramo de arriba, que mide el contador del de arriba.
constexpr TramoMesa mesa_aro_foco() { return {MESA_FOCO_ARO_INICIO, MESA_FOCO_ARO_FIN}; }

// Hasta dónde se llena el tramo t con permil milésimas (acotadas a 0..1000): inicio con
// 0 (vacío), fin con 1000 (lleno), y en medio, proporcional (redondeando hacia abajo).
// Lo usa la vista para que el tramo se vacíe con las vidas.
int mesa_tramo_hasta(const TramoMesa &t, int permil);
