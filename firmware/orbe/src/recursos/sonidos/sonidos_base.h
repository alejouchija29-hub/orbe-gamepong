// sonidos_base.h — Efectos de fábrica (16 kHz PCM mono) embebidos para el DAC PCM5100A.
// Generado por herramientas/sonidos/generar_sonidos.py. No editar a mano.

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  const int16_t *muestras;
  uint32_t n_muestras;
  uint32_t sample_rate;
} MuestraSonidoBase;

const MuestraSonidoBase *sonido_base_obtener(int indice);

#ifdef __cplusplus
}
#endif
