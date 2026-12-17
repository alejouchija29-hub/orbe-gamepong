// co5300_init.c — Tabla de inicialización del panel CO5300 (AMOLED 466×466 del P4).
// Origen: vendor_specific_init_code_default de esp_lcd_co5300_mipi.c, en la librería board_display
// de los ejemplos Arduino de Waveshare (github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75),
// SPDX-FileCopyrightText: 2023-2024 Espressif Systems (Shanghai) CO LTD, SPDX-License-Identifier:
// Apache-2.0 (ver THIRD_PARTY.md). Comandos y valores copiados literales, salvo el brillo (0x51):
// aquí sale a 0, porque la luz la enciende después retroiluminacion_brillo().
// Va en C porque usa compound literals ((uint8_t[]){...}), que C++ no acepta.

#include "co5300_init.h"

const co5300_cmd_t co5300_init_cmds[] = {
  {0xFE, (uint8_t[]){0x20}, 1, 0},
  {0xF4, (uint8_t[]){0x5A}, 1, 0},
  {0xF5, (uint8_t[]){0x59}, 1, 0},
  {0xFE, (uint8_t[]){0x80}, 1, 0},
  {0x03, (uint8_t[]){0x00}, 1, 0},
  {0xFE, (uint8_t[]){0x00}, 1, 0},
  {0x35, (uint8_t[]){0x00}, 1, 0},
  {0x53, (uint8_t[]){0x20}, 1, 0},
  {0x51, (uint8_t[]){0x00}, 1, 0},   // el original: 0xFF
  {0x63, (uint8_t[]){0xAB}, 1, 0},
  {0x2A, (uint8_t[]){0x00, 0x06, 0x01, 0xD7}, 4, 0},
  {0x2B, (uint8_t[]){0x00, 0x00, 0x01, 0xD1}, 4, 0},
  {0x11, NULL, 0, 400},
  {0x29, NULL, 0, 0},
};

const size_t co5300_init_cmds_num = sizeof(co5300_init_cmds) / sizeof(co5300_init_cmds[0]);
