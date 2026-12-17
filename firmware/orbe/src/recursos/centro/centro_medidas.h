// centro_medidas.h — Medidas del centro de la mesa (paso 55): los iconos de los
// contadores a 26 px (centro_iconos.h, sin girar) y las puntas de la pareja, ya
// dibujadas cada CENTRO_PUNTA_PASO grados (centro_glifos.h).
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el
// script y volver a ejecutarlo (ver herramientas/iconos/README.md).
//
// Sin LVGL (solo <stdint.h>): se usa en ui/ sin LVGL y en las pruebas del PC. Todo
// static const, como mesa_medidas.h. Las medidas de la punta y el lado del icono, en
// px; ui/centro_mesa.h las copia y lo comprueba con static_assert.

#pragma once

#include <stdint.h>

#define CENTRO_ICONO_LADO_GEN 26
#define CENTRO_ICONO_RADIO_MAX_GEN 19   // la tinta, a r <= esto
#define CENTRO_ICONOS_N 52
#define CENTRO_PUNTAS_N 24
#define CENTRO_PUNTA_PASO_GEN 15   // grados: la punta k mira a k * paso
#define CENTRO_PUNTA_VERTICE_GEN 29
#define CENTRO_PUNTA_BASE_GEN 21
#define CENTRO_PUNTA_ANCHO_GEN 10
// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px
// desde el centro: la de los iconos, lo más lejos (redondeado hacia arriba); la de las
// puntas, lo más cerca (hacia abajo) y lo más lejos (hacia arriba).
#define CENTRO_ICONO_TINTA_LEJOS_D 159
#define CENTRO_PUNTA_TINTA_CERCA_D 183
#define CENTRO_PUNTA_TINTA_LEJOS_D 305

// El id del JSON (DefContador::icono) de cada icono de centro_iconos_a8, en el orden
// del catálogo (DIBUJOS_CONTADOR del script).
static const char *const centro_icono_nombre[CENTRO_ICONOS_N] = {
    "heart",
    "drop",
    "crown",
    "pip",
    "star",
    "flag",
    "shield",
    "sword",
    "skull",
    "potion",
    "tower",
    "key",
    "flame",
    "bolt",
    "moon",
    "sun",
    "leaf",
    "gem",
    "coin",
    "die",
    "hourglass",
    "book",
    "target",
    "eye",
    "n0",
    "n1",
    "n3",
    "n4",
    "n5",
    "n6",
    "n7",
    "n8",
    "n9",
    "diamond",
    "tree",
    "fist",
    "spiral",
    "gear",
    "sparkle",
    "claw",
    "brick",
    "sheep",
    "wheat",
    "mountain",
    "card",
    "hand",
    "trophy",
    "snowflake",
    "up",
    "down",
    "plus",
    "minus",
};

// La caja de cada punta: {ancho, alto, x, y}, (x, y) el centro de su imagen respecto
// al centro de la pantalla, en px (ancho y alto pares).
static const int16_t centro_punta_caja[CENTRO_PUNTAS_N][4] = {
    {10, 12, 25, 0},   // 0°
    {12, 12, 23, 6},   // 15°
    {12, 10, 21, 11},   // 30°
    {12, 12, 17, 17},   // 45°
    {12, 12, 11, 21},   // 60°
    {12, 12, 6, 23},   // 75°
    {12, 10, 1, 25},   // 90°
    {12, 12, -6, 23},   // 105°
    {12, 12, -11, 21},   // 120°
    {12, 12, -17, 17},   // 135°
    {12, 10, -20, 11},   // 150°
    {12, 12, -23, 6},   // 165°
    {10, 12, -25, 1},   // 180°
    {12, 12, -23, -5},   // 195°
    {12, 10, -20, -11},   // 210°
    {12, 12, -17, -17},   // 225°
    {12, 12, -10, -20},   // 240°
    {12, 12, -6, -23},   // 255°
    {12, 10, 0, -24},   // 270°
    {12, 12, 6, -23},   // 285°
    {12, 12, 11, -20},   // 300°
    {12, 12, 17, -17},   // 315°
    {12, 10, 21, -11},   // 330°
    {12, 12, 23, -5},   // 345°
};
