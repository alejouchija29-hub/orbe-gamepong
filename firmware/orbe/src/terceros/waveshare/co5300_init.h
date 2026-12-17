// co5300_init.h — Tabla de inicialización del panel CO5300 del P4 (de la librería de Waveshare).
// hw/p4/pantalla.c la manda comando a comando por el canal DBI del MIPI-DSI.

#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint8_t cmd;            // el comando DCS o del fabricante
  const uint8_t *datos;   // sus parámetros (NULL si no lleva)
  uint8_t n;              // cuántos
  uint16_t espera_ms;     // lo que hay que esperar después
} co5300_cmd_t;

extern const co5300_cmd_t co5300_init_cmds[];
extern const size_t co5300_init_cmds_num;

#ifdef __cplusplus
}
#endif
