// st77916_init.h — Tabla de inicialización del ST77916 (de la demo de Waveshare).
// Se la pasamos al driver sh8601, que solo la envía comando a comando.

#pragma once

#include <stddef.h>
#include "../esp_lcd_sh8601/esp_lcd_sh8601.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const sh8601_lcd_init_cmd_t st77916_init_cmds[];
extern const size_t st77916_init_cmds_num;

#ifdef __cplusplus
}
#endif
