// moneda.c — Las tablas de niveles de las caras de la moneda (ver moneda.h).
// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.

#include "moneda.h"

LV_IMAGE_DECLARE(imagen_moneda_cara_1);
LV_IMAGE_DECLARE(imagen_moneda_cara_2);
LV_IMAGE_DECLARE(imagen_moneda_cara_3);
LV_IMAGE_DECLARE(imagen_moneda_cara_4);
LV_IMAGE_DECLARE(imagen_moneda_cara_5);
LV_IMAGE_DECLARE(imagen_moneda_cruz_1);
LV_IMAGE_DECLARE(imagen_moneda_cruz_2);
LV_IMAGE_DECLARE(imagen_moneda_cruz_3);
LV_IMAGE_DECLARE(imagen_moneda_cruz_4);
LV_IMAGE_DECLARE(imagen_moneda_cruz_5);

const lv_image_dsc_t *const imagen_moneda_cara_niveles[MONEDA_NIVELES] = {
    &imagen_moneda_cara,
    &imagen_moneda_cara_1,
    &imagen_moneda_cara_2,
    &imagen_moneda_cara_3,
    &imagen_moneda_cara_4,
    &imagen_moneda_cara_5,
};

const lv_image_dsc_t *const imagen_moneda_cruz_niveles[MONEDA_NIVELES] = {
    &imagen_moneda_cruz,
    &imagen_moneda_cruz_1,
    &imagen_moneda_cruz_2,
    &imagen_moneda_cruz_3,
    &imagen_moneda_cruz_4,
    &imagen_moneda_cruz_5,
};
