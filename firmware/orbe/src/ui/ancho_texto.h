// ancho_texto.h — Cómo se mide un texto (paso 62), sin LVGL: una función que da su ancho en px
// en la Montserrat de una talla, como lo pinta LVGL. En la placa, ancho_radial() del .ino (la
// fuente real, texto_a8_avance); en el PC, pruebas/medida_fuente. La usan la recreativa
// (ui/escribir_nombre) y dónde salen los nombres (ui/nombre_jugador).

#pragma once

// El ancho en px de texto en la Montserrat de la talla dada (14, 24, 32 o 40). nullptr: no se
// mide.
using AnchoTexto = int (*)(const char *texto, int talla);
