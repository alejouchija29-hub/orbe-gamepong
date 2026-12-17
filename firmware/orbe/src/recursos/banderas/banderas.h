// banderas.h — Las banderas de la página IDIOMA (DISPOSITIVO): una chapa redonda por
// idioma, en color (RGB565A8: RGB565 y alfa, con el borde suavizado), en el orden de
// Idioma (app/idioma.h). Generado por herramientas/iconos/generar_iconos.py. No editar
// a mano: cambiar el script y volver a ejecutarlo (ver herramientas/iconos/README.md).
// Llevan sus colores dentro (excepción a los colores de ui/tema): se pintan sin
// image_recolor.

#pragma once

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BANDERA_LADO 88

LV_IMAGE_DECLARE(imagen_bandera_es);
LV_IMAGE_DECLARE(imagen_bandera_en);

#ifdef __cplusplus
}
#endif
