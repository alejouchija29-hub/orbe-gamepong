# Montserrat para los números y los textos

Dos familias de conversiones: la Montserrat SemiBold, solo con dígitos, para los números grandes (mesa y foco), y la Montserrat Medium para los textos de la interfaz (`montserrat_texto_*`, paso 33: ver [Los textos](#los-textos)).

`montserrat_mesa_72.c`, `montserrat_mesa_64.c`, `montserrat_mesa_58.c` y `montserrat_mesa_52.c` son la fuente Montserrat SemiBold convertida a bitmap para LVGL 8 y 9 (el `.c` lleva `#if` por versión; comprobado con la 9.6.0): a 4 bits por píxel (16 niveles de gris para suavizar los bordes), solo los caracteres `-` y `0`–`9`, a 72, 64, 58 y 52 px, para el número de cada jugador en la mesa (paso 28.5; la 58, paso 55). La de 150 px, que pintaba el número de la vista UNO, se borró con ella en el paso 73. `montserrat_foco_96.c`, a 96 px, es el número del foco con 3 y 4 jugadores en la vista FOCO (paso 30.4; desde el 69.6, el del de arriba en la franja). Según la licencia SIL OFL 1.1 (`OFL.txt`, en esta carpeta) cada una es una *Modified Version* de la fuente.

## Origen

- Repositorio: <https://github.com/JulietaUla/Montserrat>, commit `555facfb2a18c72c3c0380f0d9c0f060453a9058`
- Fichero: `fonts/ttf/Montserrat-SemiBold.ttf` (SHA-256 `b4e1563393d73fdff491a869441245aef31add2ec03d9c97a6dae4de07c52fd0`)
- Licencia: `OFL.txt` del mismo commit, sin cambios
- Copia del `.ttf`, sin cambios y con su `OFL.txt`: `herramientas/fuentes/` (desde el paso 28.5; regenerar cualquiera con ella da el mismo `.c`)

## Cómo se generó

Con [lv_font_conv](https://github.com/lvgl/lv_font_conv) 1.5.3 (hace falta Node.js; probado con la 18), desde `herramientas/fuentes/`:

Las de la mesa:

```bash
for t in 72 64 58 52; do
  npx --yes lv_font_conv@1.5.3 --font Montserrat-SemiBold.ttf -r 0x2D,0x30-0x39 \
    --size $t --bpp 4 --no-compress --format lvgl --lv-include lvgl.h \
    -o montserrat_mesa_$t.c
done
```

El único cambio a mano en cada `.c` es la línea `Opts:` de la cabecera: se quitaron las carpetas de las rutas de `--font` y `-o`, que eran de la máquina donde se generó.

La del foco, igual, a 96:

```bash
npx --yes lv_font_conv@1.5.3 --font Montserrat-SemiBold.ttf -r 0x2D,0x30-0x39 \
  --size 96 --bpp 4 --no-compress --format lvgl --lv-include lvgl.h \
  -o montserrat_foco_96.c
```

## Las tallas de la mesa

Hasta el paso 54, FRENTE usaba 72 px con 2 jugadores, 64 con 3 y 52 con 4. Con solo dígitos la línea es tan alta como su tinta: 53, 47 y 38 px. El número más ancho es `444` (tinta de 145, 127 y 104 px). Con cada una cabía cualquier valor de vidas (de -99 a 999) en su sector. La 72 y la 52 eran las más grandes con las que pasaba (con 73, `444` ya se sale con 2; con 53, `404`, `444` y `484` con 4); con 3 cabría hasta la 69. La 84 que se pensó al principio para 2 no cabía desde `200`.

Desde el paso 55 el centro de la mesa es un círculo (r 32 y 4 px de aire): FRENTE usa la 58 con 2 y 3 (línea de 42 px; `444` avanza 117 y su tinta mide 116) y la 52 con 4 (`MESA_TALLA_2/3/4` en `ui/pagina_mesa.h`), con los asientos apartados del centro. Las demás se quedan: la 64 y la 52, en LISTA (64 con 2 jugadores o 1 rival, 52 con más); la 72 era la del foco de la pareja con 3 (hasta el paso 69.6; desde el 69.7 no la usa ninguna vista ni se enlaza en la placa: `ui/vista_fuentes.h` no la declara y el enlazador descarta lo que nadie nombra; el `.c` se queda porque las pruebas siguen midiéndola). Lo comprueba `pruebas/prueba_pagina_mesa.cpp`, que mide con estos mismos `.c` (`pruebas/medida_fuente`, desde el paso 33): cada número en su sector y fuera del centro.

## La talla del foco

En FOCO (paso 30), con 3 y 4 jugadores, las burbujas de los demás van a los lados del número (en x = ±132 con 4). Se generaron candidatas de 86 a 104 px: la 96 es la más grande con la que cualquier valor de -99 a 999 queda a 4 px o más de cada burbuja (el peor, `404`: 4,0 px con 4 y 4,4 con 3; con la 97, 3,0). Su línea es tan alta como su tinta, 70 px; `444` mide 195 px de avance. Desde el paso 69.6 (FOCO con la franja, sin burbujas) es el número del de arriba con cualquier número de jugadores (`PAGINA_FOCO_TALLA_NUMERO` en `ui/pagina_foco.h`); lo comprueba `pruebas/prueba_pagina_foco.cpp`, que mide con este mismo `.c`.

## Antes, también el número del dado

Del paso 21 al 23 hubo una segunda conversión, `montserrat_dado_56.c` (solo `0`–`9`, a 56 px, con el mismo `.ttf` y la misma versión: `-r 0x30-0x39 --size 56`), para el número de los dados que ruedan. En el paso 24 los dados pasaron a dibujarse con las aristas de su cara de delante, que dejan menos sitio en el centro (31 px de radio en el D4, el D6 y el D20), y el número pasó a la Montserrat 40 que ya trae LVGL (`lv_font_montserrat_40`): se borró.

## Los textos

`montserrat_texto_14.c`, `_24.c`, `_32.c` y `_40.c` (paso 33) y `montserrat_bateria_20.c` (paso 39) son la Montserrat **Medium**, la misma de las fuentes que trae LVGL (`lv_font_montserrat_14/24/32/40`, Montserrat v7.200), convertida igual que aquellas: lv_font_conv 1.5.3, 4 bpp y sin comprimir. Sustituyen a las integradas desde el paso 33 (en `lv_conf.h` no queda ninguna `LV_FONT_MONTSERRAT_*`) porque estas no tienen tildes ni Ñ. Llevan:

- Todas: ASCII de `0x20` a `0x5F` (espacio, signos, dígitos y mayúsculas: los rótulos van siempre en mayúsculas; sin minúsculas, que no se usan).
- La 24, la 32 y la 40, además: `¡` `¿` `Á` `É` `Í` `Ñ` `Ó` `Ú` `Ü` (`0xA1`, `0xBF`, `0xC1`, `0xC9`, `0xCD`, `0xD1`, `0xD3`, `0xDA`, `0xDC`). La 14 solo pinta "Jn" y "VIDAS".
- La 24, además, el signo menos `−` (U+2212, paso 36): el del cambio acumulado de la partida ("−3"), que avanza lo mismo que el `+` y no sube la línea (sigue en 27 px).
- `montserrat_bateria_20.c` (paso 39), solo para `ui/vista_bateria`: el espacio, `%`, `0`–`9` y seis símbolos de FontAwesome 5 (Free): la batería vacía, 1, 2, 3 y llena (`0xF240`–`0xF244`) y el USB (`0xF287`), los `LV_SYMBOL_BATTERY_*` y `LV_SYMBOL_USB`. Con tan pocos glifos, su línea es tan alta como su tinta: 17 px. Hasta el paso 39, esos símbolos iban en la 24.

Con el mismo `.ttf`, los avances, el kerning y los píxeles de cada glifo de ASCII salen idénticos a los de las integradas, y la línea igual en la 14, la 24 y la 32 (16, 27 y 35 px). La 40 tiene una línea de 45 px en lugar de 44 (con la misma línea base, 8): las mayúsculas con tilde la suben (sin ellas sería de 43; la integrada llega a 44 por sus símbolos). Lo comprueba `pruebas/prueba_fuentes.cpp`, con las medidas que se tomaron de las integradas. Entre las cuatro ocupan unos 57 KB de tablas (las cuatro integradas, con minúsculas y todos sus símbolos, unos 158 KB).

## Las de imprimir

`montserrat_imp_m_20.c`, `_28.c`, `_40.c` y `_60.c` (Montserrat Medium) y `montserrat_imp_s_20.c`, `_28.c`, `_40.c` y `_60.c` (Montserrat SemiBold) son las fuentes con que la placa escribe los campos de un scroll en el papel (0.83.0, `ui/linea_impresa`): las mismas tallas y pesos que el editor de scrolls de la web (500 y 600), de los mismos `.ttf` de `herramientas/fuentes/`. Llevan el recorte del editor: `0x20`–`0x7E`, `0xA0`–`0xFF`, `– — ‘ ’ “ ” … → −` (la SemiBold no trae el guion blando, `0xAD`: la web lo quita). Van a 4 bpp, y la placa pone negro lo que pasa de 128, como el navegador. Ocupan unos 0,5 MB en la flash y solo las nombra `ui/vista_fuentes_impresion` (`ejecutar.sh` lo vigila). Las genera `herramientas/fuentes/generar.sh`. lv_font_conv 1.5.3 no lee el kerning de esta SemiBold (v9.0): en la placa, sus líneas salen 1–5 px más anchas que en el navegador (`pruebas/prueba_fuentes_impresion.cpp` lo deja dicho).

### Origen

- `herramientas/fuentes/Montserrat-Medium.ttf` (SHA-256 `421f26b23e2be6b98373d32acd3cb2897b154d4bf0a77d26534ce476e4cbed53`) y `herramientas/fuentes/FontAwesome5-Solid+Brands+Regular.woff` (SHA-256 `f4e42f6cd69e5dbdcccc0f2f5be136cebde0e427641e45403bf9173a92da95f4`), copiados sin cambios de `scripts/generators/built_in_font/` de LVGL 9.6.0 (<https://github.com/lvgl/lvgl/tree/v9.6.0/scripts/generators/built_in_font>), de donde salen también sus fuentes integradas.
- Licencias, de `font_license/` de esa misma carpeta, sin cambios: `OFL-Medium.txt` (Montserrat, SIL OFL 1.1) y `LICENSE-FontAwesome5.txt` (FontAwesome Free: los iconos de las fuentes, SIL OFL 1.1), en esta carpeta y en `herramientas/fuentes/`.

### Cómo se generan

Con `herramientas/fuentes/generar.sh` (Node.js; probado con la 18), que las convierte con lv_font_conv 1.5.3 y las deja aquí. Lo hace desde `herramientas/fuentes/` con nombres sin carpeta y luego las mueve, así que la línea `Opts:` de cada `.c` sale ya sin rutas de la máquina: no hay cambios a mano. Volver a ejecutarlo da los mismos `.c`.
