// dados.h — Los dados que ruedan, de HERRAMIENTAS: la silueta de cada dado girada
// de antemano, un fotograma por paso de giro, como imágenes A8 (solo alfa) para
// LVGL. Generado por herramientas/iconos/generar_iconos.py. No editar a mano:
// cambiar el script y volver a ejecutarlo (ver herramientas/iconos/README.md).
// Cada fotograma va recortado a su tinta (ancho y alto pares): dx y dy dicen dónde
// cae el centro de la imagen respecto al eje de giro, en px. El fotograma 0 es el
// dado sin girar; el n, girado n pasos en el sentido de las agujas del reloj.
// DADOS_RADIO_LIBRE_<d> es el radio (px, por abajo) del disco del centro sin tinta
// en ningún fotograma: el sitio del número.
// Se pintan como máscara con el color de image_recolor, como los iconos.

#pragma once

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  const lv_image_dsc_t *imagen;
  int16_t dx;   // centro de la imagen respecto al eje de giro, en px
  int16_t dy;
} dado_fotograma_t;

#define DADOS_TIPOS 6

#define DADOS_FOTOGRAMAS_D4 6
#define DADOS_FOTOGRAMAS_D6 6
#define DADOS_FOTOGRAMAS_D8 6
#define DADOS_FOTOGRAMAS_D10 12
#define DADOS_FOTOGRAMAS_D12 6
#define DADOS_FOTOGRAMAS_D20 6

#define DADOS_RADIO_LIBRE_D4 31
#define DADOS_RADIO_LIBRE_D6 31
#define DADOS_RADIO_LIBRE_D8 36
#define DADOS_RADIO_LIBRE_D10 33
#define DADOS_RADIO_LIBRE_D12 36
#define DADOS_RADIO_LIBRE_D20 31

extern const dado_fotograma_t dados_d4[DADOS_FOTOGRAMAS_D4];
extern const dado_fotograma_t dados_d6[DADOS_FOTOGRAMAS_D6];
extern const dado_fotograma_t dados_d8[DADOS_FOTOGRAMAS_D8];
extern const dado_fotograma_t dados_d10[DADOS_FOTOGRAMAS_D10];
extern const dado_fotograma_t dados_d12[DADOS_FOTOGRAMAS_D12];
extern const dado_fotograma_t dados_d20[DADOS_FOTOGRAMAS_D20];

#ifdef __cplusplus
}
#endif
