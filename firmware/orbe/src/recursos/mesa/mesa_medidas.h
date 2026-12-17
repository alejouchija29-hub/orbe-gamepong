// mesa_medidas.h — Medidas de los textos de MESA (Disposicion::Alrededor): el número
// de cada jugador y "Jn", como imágenes ya giradas (ver mesa_glifos.h), y la
// cápsula del cambio acumulado. Las etiquetas ("VIDAS") las genera la placa (paso 50).
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el
// script y volver a ejecutarlo (ver herramientas/iconos/README.md).
//
// Sin LVGL (solo <stdint.h>): sirve en C y en C++ y se usa en ui/ sin LVGL y en las
// pruebas del PC. Todo static const: cada fichero que lo incluye tiene su copia, y
// el enlazador quita lo que no se usa.
//
// Índices: el idioma i (el de app/idioma.h: 0 español, 1 inglés), solo en "Jn";
// la vista v = jugadores - 2 (0..2); el jugador j (0..3); el glifo g en el
// orden de "-0123456789" ('-' es el 0 y '0'..'9', del 1 al 10).
// Unidades: las medidas de la fuente, en 1/16 px a la talla de su vista, sin girar,
// desde la pluma en la línea base; las cajas, en px, ya giradas.
// Componer un número: la pluma avanza mesa_glifos_avance más mesa_glifos_kern[v][a][b]
// entre cada par; la referencia de cada glifo es su pluma más la mitad de su avance,
// sobre la línea media de la banda de los dígitos. Esa referencia, girada con el giro
// del jugador alrededor del centro del texto, más (dx, dy) de su caja, es el centro
// de su imagen. La de "Jn" es el centro de su tinta.

#pragma once

#include <stdint.h>

#define MESA_GLIFOS_N 11       // glifos del número: "-0123456789"
#define MESA_GLIFOS_VISTAS 3  // 2, 3 y 4 jugadores
#define MESA_GLIFOS_JUGADORES 4
#define MESA_GLIFOS_GIROS 6   // los giros de la cápsula (mesa_capsula_giro)
#define MESA_GLIFOS_IDIOMAS 2  // los de app/idioma.h, en su orden
#define MESA_CAPSULA_N 12      // las cifras de la cápsula: 0 '+', 1 U+2212, 2..11 '0'..'9'
#define MESA_CAPSULA_TALLA 24  // Montserrat Medium, la de la cápsula de las demás vistas

// La talla (px por em) del número con 2, 3 y 4 jugadores.
#define MESA_GLIFOS_TALLA_2 90
#define MESA_GLIFOS_TALLA_3 69
#define MESA_GLIFOS_TALLA_4 55

// El alto de la banda de tinta de los dígitos, en 1/16 px (de lo más alto de su tinta a
// lo más bajo, con lo que el 0 y el 8 bajan de la línea base).
#define MESA_GLIFOS_ALTO_2 1037
#define MESA_GLIFOS_ALTO_3 795
#define MESA_GLIFOS_ALTO_4 634

#define MESA_ROTULO_TALLA 24   // "Jn"

// El prefijo de "Jn" de las imágenes de cada idioma: tiene que ser el de
// ui/textos (Texto::PrefijoJugador; prueba_pose_mesa).
static const char *const mesa_idioma_prefijo[MESA_GLIFOS_IDIOMAS] = {"J", "P"};

// El giro de los textos de cada jugador (grados, en el sentido de las agujas del
// reloj); -1 donde no hay jugador.
static const int16_t mesa_glifos_giro[MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES] = {
    {0, 180, -1, -1},
    {0, 120, 240, -1},
    {0, 90, 180, 270},
};

// Los giros de mesa_capsula_glifos y mesa_capsula_caja, en su orden.
static const int16_t mesa_capsula_giro[MESA_GLIFOS_GIROS] = {0, 90, 120, 180, 240, 270};

// El avance de cada glifo (1/16 px).
static const int16_t mesa_glifos_avance[MESA_GLIFOS_VISTAS][MESA_GLIFOS_N] = {
    {554, 969, 549, 838, 838, 978, 841, 903, 876, 939, 903},
    {425, 743, 421, 643, 643, 750, 645, 692, 671, 720, 692},
    {339, 592, 335, 512, 512, 598, 514, 552, 535, 574, 552},
};

// Dónde empieza y acaba la tinta de cada glifo, desde su pluma (1/16 px).
static const int16_t mesa_glifos_tinta[MESA_GLIFOS_VISTAS][MESA_GLIFOS_N][2] = {
    {{79, 475}, {63, 906}, {12, 412}, {12, 793}, {1, 779}, {49, 962}, {19, 796}, {63, 868}, {40, 824}, {58, 881}, {35, 840}},
    {{61, 364}, {49, 694}, {9, 316}, {9, 608}, {1, 597}, {38, 737}, {14, 611}, {49, 666}, {31, 631}, {44, 676}, {26, 644}},
    {{48, 290}, {39, 554}, {7, 252}, {7, 485}, {1, 476}, {30, 588}, {11, 487}, {39, 531}, {25, 503}, {35, 539}, {21, 513}},
};

// El kerning entre cada par de glifos, [izquierdo][derecho] (1/16 px; negativo,
// se juntan). Sacado de la fuente con HarfBuzz (Pillow con raqm).
static const int16_t mesa_glifos_kern[MESA_GLIFOS_VISTAS][MESA_GLIFOS_N][MESA_GLIFOS_N] = {
    {
        {1, 7, -29, -22, -29, 7, 0, 7, -14, 0, 0},
        {7, 0, -1, -1, -14, 0, 0, 0, -7, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {-7, 0, 0, 0, 0, -22, 0, 0, 0, 0, 0},
        {0, 0, 0, -7, -7, 0, -14, 0, -14, 0, 0},
        {14, 0, -36, 0, -14, 0, 0, 0, -65, 14, -7},
        {0, 0, 0, -7, -7, 0, -7, 0, -19, 0, 0},
        {7, 0, 0, 0, 0, 0, 0, 0, -7, 0, 0},
        {-72, -29, 14, 0, -12, -94, -26, -29, 0, -26, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {7, 0, -1, -1, -14, 0, 0, 0, -7, 0, 0},
    },
    {
        {1, 6, -22, -17, -22, 6, 0, 6, -11, 0, 0},
        {6, 0, -1, -1, -11, 0, 0, 0, -6, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {-6, 0, 0, 0, 0, -17, 0, 0, 0, 0, 0},
        {0, 0, 0, -6, -6, 0, -11, 0, -11, 0, 0},
        {11, 0, -28, 0, -11, 0, 0, 0, -50, 11, -6},
        {0, 0, 0, -6, -6, 0, -6, 0, -14, 0, 0},
        {6, 0, 0, 0, 0, 0, 0, 0, -6, 0, 0},
        {-55, -22, 11, 0, -9, -72, -20, -22, 0, -20, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {6, 0, -1, -1, -11, 0, 0, 0, -6, 0, 0},
    },
    {
        {1, 4, -18, -13, -18, 4, 0, 4, -9, 0, 0},
        {4, 0, -1, -1, -9, 0, 0, 0, -4, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {-4, 0, 0, 0, 0, -13, 0, 0, 0, 0, 0},
        {0, 0, 0, -4, -4, 0, -9, 0, -9, 0, 0},
        {9, 0, -22, 0, -9, 0, 0, 0, -40, 9, -4},
        {0, 0, 0, -4, -4, 0, -4, 0, -11, 0, 0},
        {4, 0, 0, 0, 0, 0, 0, 0, -4, 0, 0},
        {-44, -18, 9, 0, -7, -57, -16, -18, 0, -16, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {4, 0, -1, -1, -9, 0, 0, 0, -4, 0, 0},
    },
};

// La tinta sin girar de "J1".."J4" (en la talla MESA_ROTULO_TALLA) de cada
// idioma: {ancho, alto}, en 1/16 px.
static const int16_t mesa_rotulos_tinta[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_JUGADORES][2] = {
    {{317, 273}, {419, 276}, {415, 273}, {464, 273}},
    {{353, 269}, {452, 273}, {445, 273}, {488, 269}},
};

// Las cajas de las imágenes, ya giradas: {ancho, alto, dx, dy} en px (ancho y alto
// pares; dx y dy, dónde cae su centro respecto a la referencia). Ceros donde no hay
// jugador.
static const int16_t mesa_glifos_caja[MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES][MESA_GLIFOS_N][4] = {
    {
        {{28, 12, 1, 7}, {58, 70, 1, 0}, {30, 68, -4, 0}, {52, 70, 0, 0}, {52, 70, -1, 1}, {60, 68, 0, 0}, {52, 70, 0, 1}, {54, 70, 1, 0}, {50, 68, 0, 0}, {56, 70, 0, 0}, {54, 70, -1, 0}},
        {{28, 12, -1, -6}, {58, 70, 0, 0}, {30, 68, 4, 0}, {52, 70, 0, 1}, {52, 70, 1, 0}, {60, 68, 0, 0}, {52, 70, 0, 0}, {54, 70, -1, 0}, {50, 68, 0, 0}, {56, 70, 0, 0}, {54, 70, 1, 0}},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    },
    {
        {{24, 10, 0, 4}, {44, 54, 0, 0}, {22, 50, -2, 0}, {40, 52, 0, -1}, {40, 52, 0, 1}, {48, 50, 2, 0}, {40, 52, 0, 1}, {44, 54, 1, 0}, {42, 50, 1, 0}, {44, 54, 0, 0}, {44, 54, 0, 0}},
        {{18, 22, -4, -2}, {52, 48, 0, 0}, {54, 34, 2, 2}, {58, 52, -1, -2}, {56, 54, 2, 0}, {50, 48, -3, -1}, {56, 54, 1, 0}, {54, 50, -1, 2}, {52, 50, 5, 4}, {56, 52, 0, 0}, {54, 50, 2, -2}},
        {{18, 22, 5, -2}, {52, 48, 0, 0}, {48, 42, -1, 3}, {58, 54, 3, -1}, {58, 52, 0, 2}, {50, 44, -2, -5}, {58, 48, 0, 0}, {56, 48, -2, -2}, {56, 44, -2, 8}, {56, 52, 1, 0}, {56, 48, 2, 2}},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    },
    {
        {{18, 8, -1, 4}, {36, 44, 0, 0}, {18, 40, -2, 0}, {32, 42, 0, -1}, {32, 42, 0, 1}, {36, 40, 1, 0}, {34, 42, 1, 1}, {36, 44, 1, 0}, {32, 40, 0, 0}, {36, 44, 0, 0}, {36, 44, 0, 0}},
        {{8, 18, -3, -1}, {44, 36, 0, 0}, {40, 18, 0, -2}, {42, 32, 1, 0}, {42, 32, -1, 0}, {40, 38, 0, 1}, {42, 34, -1, 1}, {44, 36, 0, 1}, {40, 32, 0, 0}, {44, 36, 0, 0}, {44, 36, 0, 0}},
        {{18, 8, 1, -3}, {36, 44, 0, 0}, {18, 40, 3, 0}, {32, 42, 1, 1}, {32, 42, 0, -1}, {36, 40, -1, 0}, {34, 42, 0, -1}, {36, 44, 0, 0}, {32, 40, 0, 0}, {36, 44, 0, 0}, {36, 44, 1, 0}},
        {{8, 18, 4, 1}, {44, 36, 0, 0}, {40, 18, 0, 3}, {42, 32, -1, 1}, {42, 32, 1, 0}, {40, 38, 0, 0}, {42, 34, 1, 0}, {44, 36, 0, 0}, {40, 32, 0, 1}, {44, 36, 0, 0}, {44, 36, 0, 1}},
    },
};
static const int16_t mesa_rotulos_caja[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES][4] = {
    {
        {{20, 22, 0, 0}, {30, 22, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
        {{20, 22, 0, 0}, {28, 32, 0, 1}, {28, 30, 0, -1}, {0, 0, 0, 0}},
        {{20, 22, 0, 0}, {22, 28, 0, 1}, {28, 22, -1, 0}, {22, 32, 0, -1}},
    },
    {
        {{24, 20, 0, -1}, {32, 22, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
        {{24, 20, 0, -1}, {30, 32, 0, -1}, {28, 34, 0, 0}, {0, 0, 0, 0}},
        {{24, 20, 0, -1}, {22, 32, 0, 1}, {30, 22, -1, 0}, {20, 32, -1, 0}},
    },
};

// DOS Y DOS con 4 jugadores (paso 51; con 2 y 3 es MESA): el giro de los textos de
// cada jugador (la mitad de abajo, derecha; la de arriba, girada 180) y la caja de
// su "Jn" por idioma. El número usa los glifos de MESA 4 del mismo giro.
static const int16_t mesa_glifos_giro_dos[MESA_GLIFOS_JUGADORES] = {0, 0, 180, 180};
static const int16_t mesa_rotulos_caja_dos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_JUGADORES][4] = {
    {{20, 22, 0, 0}, {30, 22, 1, 0}, {28, 22, -1, 0}, {32, 22, -1, 0}},
    {{24, 20, 0, -1}, {32, 22, 1, 0}, {30, 22, -1, 0}, {32, 20, 0, 1}},
};

// La cápsula del cambio acumulado (paso 40; en 1/16 px a MESA_CAPSULA_TALLA): el alto
// de la banda de sus dígitos, el avance y la tinta de cada cifra, su kerning y la caja
// de cada imagen, por giro (en el orden de mesa_capsula_giro). Referencia, como en el
// número: el centro del avance y la línea media de la banda.
#define MESA_CAPSULA_ALTO 275
static const int16_t mesa_capsula_avance[MESA_CAPSULA_N] = {223, 223, 256, 142, 220, 220, 257, 220, 237, 230, 247, 237};
static const int16_t mesa_capsula_tinta[MESA_CAPSULA_N][2] = {{26, 198}, {26, 198}, {18, 238}, {3, 102}, {5, 207}, {2, 202}, {15, 252}, {7, 207}, {18, 227}, {12, 214}, {17, 230}, {11, 218}};
static const int16_t mesa_capsula_kern[MESA_CAPSULA_N][MESA_CAPSULA_N] = {
    {1, 1, 3, -7, -5, -8, 3, 0, 3, -4, 0, 0},
    {1, 1, 3, -7, -5, -8, 3, 0, 3, -4, 0, 0},
    {3, 3, 0, -1, -1, -4, 0, 0, 0, -3, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {-3, -3, -1, 0, 0, 0, -7, 0, -1, -1, 0, 0},
    {0, 0, 0, 0, -2, -2, 0, -4, 0, -5, 0, 0},
    {4, 4, 0, -10, -1, -5, 0, -1, 0, -18, 4, -3},
    {0, 0, 0, 0, -2, -2, 0, -2, 0, -5, 0, 0},
    {2, 2, 0, 0, 0, 0, 0, 0, 0, -3, 0, 0},
    {-19, -19, -8, 4, 0, -3, -25, -7, -8, 0, -7, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {3, 3, 0, -1, -1, -4, 0, 0, 0, -3, 0, 0},
};
static const int16_t mesa_capsula_caja[MESA_GLIFOS_GIROS][MESA_CAPSULA_N][4] = {
    {{16, 12, 0, 0}, {16, 4, 0, 0}, {18, 22, 0, 0}, {8, 20, -1, 1}, {14, 22, 0, 0}, {18, 20, 0, 1}, {16, 20, 0, 1}, {18, 20, 0, 1}, {18, 22, 0, 0}, {16, 20, -1, 1}, {18, 22, 0, 0}, {18, 22, 0, 0}},
    {{12, 14, 0, -1}, {4, 16, 0, 0}, {22, 18, 0, 0}, {20, 8, -1, -1}, {22, 14, 0, 0}, {20, 18, -1, 0}, {20, 16, -1, 0}, {20, 16, -1, 1}, {22, 18, 0, 0}, {20, 16, -1, -1}, {22, 18, 0, 0}, {22, 18, 0, 0}},
    {{12, 12, 1, 0}, {8, 12, 0, 0}, {20, 20, -1, 0}, {20, 12, 1, 1}, {22, 18, 0, -1}, {22, 20, 0, 0}, {18, 18, -1, 0}, {22, 20, 0, 0}, {22, 18, 0, 1}, {20, 18, 2, 2}, {22, 20, 0, 1}, {22, 18, 1, 0}},
    {{16, 12, 0, 0}, {16, 4, 0, 0}, {18, 22, 0, 0}, {8, 20, 2, -1}, {14, 22, 0, 0}, {18, 20, 1, -1}, {16, 20, 0, -1}, {18, 20, 1, -1}, {18, 22, 0, 0}, {16, 20, 1, -1}, {18, 22, 0, 0}, {18, 22, 1, 0}},
    {{12, 12, 1, 0}, {8, 12, 0, 0}, {20, 20, 1, 0}, {18, 14, 0, 1}, {20, 22, 1, 1}, {22, 20, 1, 0}, {18, 16, -1, -1}, {22, 20, 1, 0}, {22, 18, -1, 0}, {20, 16, -1, 2}, {22, 18, 0, 0}, {22, 18, 2, 0}},
    {{12, 14, 0, 1}, {4, 16, 0, 0}, {22, 18, 0, 0}, {20, 8, 1, 2}, {22, 14, 0, 0}, {20, 18, 1, 1}, {20, 16, 1, 0}, {20, 16, 1, 0}, {22, 18, 0, 0}, {20, 16, 1, 1}, {22, 18, 0, 0}, {22, 18, 0, 1}},
};
