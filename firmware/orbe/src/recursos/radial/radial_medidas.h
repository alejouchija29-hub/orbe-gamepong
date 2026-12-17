// radial_medidas.h — Medidas de los iconos del menú radial (paso 57): los de los
// contadores y los de los atajos a 40 px (radial_iconos.h, sin girar) y el aviso de la
// batería crítica del botón de la partida, a 26 px.
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el
// script y volver a ejecutarlo (ver herramientas/iconos/README.md).
//
// Sin LVGL (solo <stdint.h>): se usa en ui/ sin LVGL y en las pruebas del PC.

#pragma once

#include <stdint.h>

#define RADIAL_ICONO_LADO_GEN 40
#define RADIAL_ICONO_RADIO_MAX_GEN 24   // la tinta, a r <= esto
#define RADIAL_ICONOS_N 57
#define RADIAL_ICONOS_CONTADOR 52   // los primeros, en el orden de centro_icono_nombre
#define RADIAL_ICONO_DADO 52
#define RADIAL_ICONO_AZAR 53
#define RADIAL_ICONO_MENU 54
#define RADIAL_ICONO_PASAR 55   // paso 59
#define RADIAL_ICONO_SCROLLS 56   // paso 80
#define RADIAL_ALERTA_LADO_GEN 26
// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px
// desde el centro del icono, redondeado hacia arriba.
#define RADIAL_ICONO_TINTA_LEJOS_D 237
#define RADIAL_ALERTA_TINTA_LEJOS_D 130

// El nombre de cada icono de radial_iconos_a8: el id del JSON (DefContador::icono) de
// los de los contadores y, detrás, los atajos.
static const char *const radial_icono_nombre[RADIAL_ICONOS_N] = {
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
    "dado",
    "azar",
    "menu",
    "pasar",
    "scrolls",
};
