// moneda.h — Las dos caras de la moneda de HERRAMIENTAS: imágenes A8 (solo alfa)
// para LVGL. Generado por herramientas/iconos/generar_iconos.py. No editar a mano:
// cambiar el script y volver a ejecutarlo (ver herramientas/iconos/README.md).
// Se pintan como máscara con el color de image_recolor (opacidad de recolor al
// máximo), como los iconos. Cada cara tiene MONEDA_NIVELES imágenes: el nivel 0 es
// la cara entera (140x140) y los siguientes, la misma cara estrechada de antemano
// (18°, 36°, 54°, 72°, 84° de giro sobre su eje vertical),
// recortada a su tinta y centrada. Para que la moneda gire, vista_tirada cambia de
// imagen (lv_image_set_src()); LVGL no tiene que escalar nada al dibujar.

#pragma once

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MONEDA_LADO 140   // lado de la cara entera, en px
#define MONEDA_NIVELES 6

LV_IMAGE_DECLARE(imagen_moneda_cara);
LV_IMAGE_DECLARE(imagen_moneda_cruz);

extern const lv_image_dsc_t *const imagen_moneda_cara_niveles[MONEDA_NIVELES];
extern const lv_image_dsc_t *const imagen_moneda_cruz_niveles[MONEDA_NIVELES];

#ifdef __cplusplus
}
#endif
