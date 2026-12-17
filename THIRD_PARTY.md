# Código de terceros

Orbe se publica bajo la GPL-3.0-or-later (ver `LICENSE`). Este fichero recoge el código y las fuentes ajenas que incluye o que van compiladas en el firmware, de dónde vienen, su licencia y qué obligan a hacer. Nada de lo de aquí pasa a estar bajo la GPL: cada cosa conserva la suya. Todas son compatibles con la GPL-3.0 ([lista de la FSF](https://www.gnu.org/licenses/license-list.html)): Apache-2.0 (esp_lcd_sh8601; con la GPLv3 sí, con la v2 no), MIT (LVGL, `lv_conf.h` y ArduinoJson), BSD-3-Clause (el asignador de LVGL) y LGPL-2.1-or-later (el core); la SIL OFL 1.1 permite empaquetar las fuentes con cualquier programa, siempre que ellas sigan bajo la OFL. La excepción es la tabla de Waveshare, sin licencia (ver abajo).

El código copiado está en `firmware/orbe/src/terceros/` y no se modifica: si hay que cambiar algo, se hace fuera. El core esp32 y LVGL se instalan en la máquina y no se copian.

## esp_lcd_sh8601

| | |
|---|---|
| Ruta | `firmware/orbe/src/terceros/esp_lcd_sh8601/` |
| Autor | Copyright 2023 Espressif Systems (Shanghai) CO LTD |
| Licencia | Apache-2.0 (copia en `LICENSE`, en la misma carpeta) |
| Origen | Llegó con la demo `08_LVGL_Test` de Waveshare ([demos](https://files.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8/ESP32-S3-Knob-Touch-LCD-1.8-Demo.zip)) |
| Cambios | Solo se añadió una línea de comentario con el origen al principio de cada fichero |

Obligaciones: conservar la cabecera SPDX de cada fichero e incluir una copia de la licencia (`LICENSE`).

## Tabla de inicio del ST77916

| | |
|---|---|
| Ruta | `firmware/orbe/src/terceros/waveshare/st77916_init.c` |
| Autor | Waveshare |
| Licencia | Ninguna declarada |
| Origen | `lcd_bsp.c` de la demo `08_LVGL_Test` de Waveshare |
| Cambios | Solo el nombre de la tabla y el comentario de cabecera; los datos son literales |

Se incluye por interoperabilidad: son los datos de calibración del panel (los comandos y valores que necesita el ST77916 de esta placa para arrancar), sin los que la pantalla no funciona. No tiene licencia declarada, así que no queda cubierta por la GPL del proyecto: sigue siendo de Waveshare (el README da un permiso adicional para combinarla con Orbe, que no cubre la tabla). Si Waveshare pide retirarla, se retirará.

## Tabla de inicio del CO5300 (P4)

| | |
|---|---|
| Ruta | `firmware/orbe/src/terceros/waveshare/co5300_init.c` |
| Autor | Copyright 2023-2024 Espressif Systems (Shanghai) CO LTD (según su cabecera SPDX), publicada por Waveshare |
| Licencia | Apache-2.0 (la de la librería `board_display`, `license.txt`) |
| Origen | `vendor_specific_init_code_default` de `esp_lcd_co5300_mipi.c`, en `examples/arduino/libraries/board_display` de [ESP32-P4-Knob-Touch-AMOLED-1.75](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75) |
| Cambios | Otro tipo para las filas, el brillo inicial (0x51) a 0 en vez de 0xFF, y el comentario de cabecera |

Obligaciones: conservar el aviso de autoría y licencia de la cabecera y decir qué se cambió (lo hace el comentario del fichero).

## LVGL 9.6.0

| | |
|---|---|
| Ruta | No se copia: con el perfil de `firmware/orbe/sketch.yaml`, arduino-cli la instala en su carpeta interna (`~/.arduino15/internal/`); en el IDE, en `~/Arduino/libraries/lvgl` (ver `docs/development.md, «LVGL and lv_conf.h»`) |
| Autor | Copyright (c) 2025 LVGL Kft |
| Licencia | MIT ([LICENCE.txt de la v9.6.0](https://github.com/lvgl/lvgl/blob/v9.6.0/LICENCE.txt)) |
| Origen | <https://github.com/lvgl/lvgl/tree/v9.6.0> |

Obligaciones: el código fuente no se distribuye, pero el binario sí lo lleva compilado. Si se distribuye el firmware, hay que acompañarlo del aviso de copyright y del texto de la licencia MIT.

No se compila ninguna de sus fuentes integradas: desde el paso 33, todas las `LV_FONT_MONTSERRAT_*` están a 0 en `lv_conf.h` (las fuentes son las conversiones propias de abajo). Sí van en el binario, como parte de LVGL, su asignador TLSF (BSD-3-Clause) y su `printf` (MIT), de `src/stdlib/builtin` (ver `COPYRIGHTS.md` de LVGL): si se distribuye el firmware, sus avisos van con el de LVGL.

Los iconos de los menús y de los contadores, la moneda, los dados y el dibujo de las banderas (`firmware/orbe/src/recursos/`) son diseños propios (los textos de MESA, en `src/recursos/mesa/`, salen de la Montserrat: ver abajo). Se convierten con `scripts/LVGLImage.py` de esta misma LVGL, que se usa como herramienta y no se copia: lo que escribe son los datos de nuestras imágenes y el bloque de `#include` de `lvgl.h` que pone el conversor en cada `.c`, que no obliga a nada más que lo ya dicho para LVGL (ver `herramientas/iconos/README.md`).

## ArduinoJson 7.4.3

| | |
|---|---|
| Ruta | `firmware/orbe/src/terceros/arduinojson/ArduinoJson.h` (con `LICENSE.txt` y `README.md` en la misma carpeta) |
| Autor | Copyright © 2014-2026, Benoit BLANCHON |
| Licencia | MIT (copia en `LICENSE.txt`, la de la etiqueta v7.4.3) |
| Origen | La cabecera única de la versión 7.4.3: <https://github.com/bblanchon/ArduinoJson/releases/download/v7.4.3/ArduinoJson-v7.4.3.h> (SHA-256 `ab5fbb8268b846b5f4bc5a5fee11bb2c96f7b8b846f5bef6540afb6a9cc76a5b`); la licencia, `LICENSE.txt` de <https://github.com/bblanchon/ArduinoJson/tree/v7.4.3> (SHA-256 `4a7ee9c96b28cbf30c5bf7c2d211a0ef57179f0328e68ad7b7fa7d754b7da1a2`) |
| Cambios | Ninguno: solo cambia el nombre del fichero. Las opciones se ponen fuera, en `src/app/json.h` (paso 48.2) |

Obligaciones: conservar el aviso de copyright y la licencia (están al principio de la cabecera y en `LICENSE.txt`). Si se distribuye el firmware con ella compilada, acompañarlo de ese aviso y del texto de la licencia MIT, como con LVGL.

## lv_conf.h

| | |
|---|---|
| Ruta | `firmware/orbe/lv_conf.h` |
| Autor | Derivado de `lv_conf_template.h` de LVGL 9.6.0 (Copyright (c) 2025 LVGL Kft) |
| Licencia | MIT, como LVGL (también los cambios propios) |
| Cambios | Unos pocos valores, cada uno con un comentario en español (`git log --follow -p firmware/orbe/lv_conf.h`) |

## Core Arduino-ESP32 3.3.12

| | |
|---|---|
| Ruta | No se copia: lo instala arduino-cli (perfil de `sketch.yaml`) o el Gestor de placas del IDE |
| Autor | Espressif Systems |
| Licencia | LGPL-2.1-or-later (el core; [LICENSE.md](https://github.com/espressif/arduino-esp32/blob/3.3.12/LICENSE.md)), con ESP-IDF y sus componentes (Apache-2.0 la mayoría) |

Obligaciones: el binario lo lleva compilado; si se distribuye el firmware, con sus avisos de licencia.

## Montserrat SemiBold (números de vidas y textos de la mesa)

| | |
|---|---|
| Ruta | `firmware/orbe/src/terceros/montserrat/` (las conversiones) y `herramientas/fuentes/` (el `.ttf` original, sin cambios, con su `OFL.txt`) |
| Autor | Copyright 2024 The Montserrat.Git Project Authors (según su `OFL.txt`) |
| Licencia | SIL Open Font License 1.1 (copia en `OFL.txt`, en las dos carpetas) |
| Origen | `fonts/ttf/Montserrat-SemiBold.ttf` de <https://github.com/JulietaUla/Montserrat>, commit `555facfb2a18c72c3c0380f0d9c0f060453a9058` (SHA-256 `b4e1563393d73fdff491a869441245aef31add2ec03d9c97a6dae4de07c52fd0`) |
| Cambios | Convertida a bitmap para LVGL con lv_font_conv 1.5.3: `montserrat_mesa_72.c`, `_64.c` y `_52.c` (la mesa, paso 28.5), `_58.c` (FRENTE con 2 y 3, paso 55) y `montserrat_foco_96.c` (el foco con 3 y 4 jugadores, paso 30.4), todas solo con `-` y `0`–`9` y a 4 bpp: *Modified Versions*. Desde la 0.83.0, también `montserrat_imp_s_20.c`, `_28.c`, `_40.c` y `_60.c` (imprimir los campos de un scroll), con ASCII imprimible, Latin-1 y `– — ‘ ’ “ ” … → −`, a 4 bpp: *Modified Versions*. Los comandos están en el `README.md` de la carpeta. Además, los mapas de bits de `firmware/orbe/src/recursos/mesa/` (paso 31.3): los glifos `-` y `0`–`9`, "J1".."J4" y "VIDAS", rasterizados con Pillow a 92, 68, 52, 24 y 14 px, girados y pasados a A8 por `herramientas/iconos/generar_iconos.py`, con sus medidas y kerning en `mesa_medidas.h`; también *Modified Versions* (ver `herramientas/iconos/README.md`) |

Obligaciones: acompañarla de `OFL.txt` (aviso de copyright y licencia), no venderla sola y mantenerla bajo la OFL. La fuente no declara nombres reservados.

## Montserrat Medium y FontAwesome 5 (textos de la interfaz)

| | |
|---|---|
| Ruta | `firmware/orbe/src/terceros/montserrat/montserrat_texto_14.c`, `_24.c`, `_32.c`, `_40.c`, `montserrat_bateria_20.c` y `montserrat_bluetooth_16.c` (el glifo U+F293 de FontAwesome, paso 77) (las conversiones, con `OFL-Medium.txt` y `LICENSE-FontAwesome5.txt`) y `herramientas/fuentes/` (`Montserrat-Medium.ttf` y `FontAwesome5-Solid+Brands+Regular.woff`, sin cambios, con las mismas licencias y el script `generar.sh`) |
| Autor | Montserrat: Copyright 2011 The Montserrat Project Authors (según su `OFL-Medium.txt`). FontAwesome: Copyright (c) 2022 Fonticons, Inc., con el nombre reservado "Font Awesome" |
| Licencia | Las dos, SIL Open Font License 1.1 (en FontAwesome Free, la OFL es la de las fuentes; sus iconos en SVG y JS van con CC BY 4.0 y su código con MIT, que aquí no se usan) |
| Origen | `scripts/generators/built_in_font/` de LVGL 9.6.0 (<https://github.com/lvgl/lvgl/tree/v9.6.0/scripts/generators/built_in_font>), con sus licencias de `font_license/Montserrat/OFL.txt` y `font_license/FontAwesome5/LICENSE.txt`: los mismos ficheros de los que salen las fuentes integradas de LVGL |
| Cambios | Convertidas a bitmap para LVGL con lv_font_conv 1.5.3 (paso 33), a 4 bpp: la Montserrat Medium con ASCII de `0x20` a `0x5F` y, salvo la 14, `¡ ¿ Á É Í Ñ Ó Ú Ü`; desde la 0.83.0, `montserrat_imp_m_20.c`, `_28.c`, `_40.c` y `_60.c` (imprimir los campos de un scroll), con ASCII imprimible, Latin-1 y `– — ‘ ’ “ ” … → −`; `montserrat_bateria_20` (paso 39), con el espacio, `%`, `0`–`9` y seis glifos de FontAwesome (la batería, `0xF240`–`0xF244`, y el USB, `0xF287`). *Modified Versions* de las dos. Los comandos, en `generar.sh` y en el `README.md` de la carpeta de las conversiones |

Obligaciones: las de la OFL, como la SemiBold: acompañarlas de sus licencias, no venderlas solas y mantenerlas bajo la OFL. FontAwesome reserva el nombre "Font Awesome": ninguna conversión ni fichero de aquí se llama así (la que los lleva es `montserrat_bateria_20`).

## Drivers propios

La háptica (`src/hw/haptica.cpp`) y el táctil (`src/hw/tactil.cpp`) son código propio: de las hojas de datos y de las demos solo se toman los números de registro, documentados en los comentarios. SensorLib se descartó y no se usa.

La pantalla (`src/hw/pantalla.c`) también es código propio: sigue el orden de arranque de `lcd_bsp.c` de la demo `08_LVGL_Test` de Waveshare (bus QSPI, canal de E/S y panel, con las macros `SH8601_PANEL_*` del driver de Espressif), que es la forma de usar `esp_lcd`, pero sin LVGL ni táctil y con nombres y control de errores propios. Lo único copiado de esa demo es la tabla de inicio, aparte, en `terceros/waveshare/`.

Lo mismo en el P4 (`src/hw/p4/`): la pantalla (`pantalla.c`), el táctil (`tactil.cpp`, `cst9217_datos.cpp`), la vibración (`haptica.cpp`) y la batería (`bateria.cpp`) son código propio que sigue el orden de arranque y los registros de los ejemplos Arduino de Waveshare para esa placa (`board_display.cpp`, `esp_lcd_co5300_mipi.c`, `05_axp2101`, `08_motor_drive`); lo único copiado es la tabla de inicio del CO5300, aparte.
