#!/usr/bin/env bash
# generar.sh — Convierte la Montserrat Medium (la de las fuentes integradas de LVGL) en las
# fuentes de los textos de la interfaz: firmware/orbe/src/terceros/montserrat/
# montserrat_texto_{14,24,32,40}.c (paso 33), montserrat_texto_20.c (paso 63) y montserrat_bateria_20.c (paso 39).
# Uso: herramientas/fuentes/generar.sh (desde cualquier carpeta; hace falta Node.js, probado
# con la 18; npx descarga lv_font_conv 1.5.3 la primera vez).
#
# Por qué propias y no las de LVGL: las integradas no tienen tildes ni Ñ. Estas llevan las
# mayúsculas de ASCII (0x20-0x5F: los rótulos van siempre en mayúsculas) y, salvo la 14,
# ¡ ¿ Á É Í Ñ Ó Ú Ü. La 24, además, el signo menos (U+2212, el del cambio acumulado de la
# partida, paso 36). La 14 y la 24, el punto medio (U+00B7, paso 59: el separador de
# "T7 · 2:14" en el menú radial y de "12 TURNOS · 34:12" en el fin). La de la batería (paso 39) lleva solo lo que pinta vista_bateria: el
# espacio, el %, las cifras y los símbolos de la batería y del USB de FontAwesome (los
# LV_SYMBOL_BATTERY_* y LV_SYMBOL_USB). Con tan pocos glifos, su línea es tan alta como su
# tinta (17 px, frente a los 27 de la 24, que tiene que dejar sitio a las tildes y a la Ñ).
# Con el mismo .ttf, la
# misma versión de lv_font_conv y 4 bpp sin comprimir que las integradas, los avances y el
# kerning de ASCII salen idénticos (lo comprueba pruebas/prueba_fuentes.cpp).
#
# Se genera desde esta carpeta con nombres sin ruta, para que la línea "Opts:" de la
# cabecera de cada .c no lleve las carpetas de la máquina; luego se mueve a su sitio.
set -euo pipefail

cd "$(dirname "$0")"
destino=../../firmware/orbe/src/terceros/montserrat

# Las letras con tilde, la Ñ y la Ü, y los signos de apertura (¡ ¿).
acentos=0xA1,0xBF,0xC1,0xC9,0xCD,0xD1,0xD3,0xDA,0xDC
# El signo menos tipográfico (−), solo en la 24: el del cambio acumulado ("−3").
menos=0x2212
# El punto medio (·), solo en la 14 y la 24 (paso 59): el separador de los textos del turno.
punto=0xB7
# FontAwesome: batería vacía..llena (0xF240-0xF244, al revés: 0xF244 es la vacía) y USB.
simbolos=0xF240-0xF244,0xF287

convertir() {   # convertir <nombre> <talla> <argumentos de --font y -r…>
  local salida=$1.c
  local talla=$2
  shift 2
  npx --yes lv_font_conv@1.5.3 "$@" --size "$talla" --bpp 4 --no-compress \
    --format lvgl --lv-include lvgl.h -o "$salida"
  mv "$salida" "$destino/$salida"
  echo "$destino/$salida"
}

# 14: "Jn" de COLORES y "VIDAS" de la mesa y la lista; ASCII y el punto medio.
convertir montserrat_texto_14 14 --font Montserrat-Medium.ttf -r 0x20-0x5F,$punto
# 24: subtítulos, rótulos de la partida, pie de la tirada y el cambio acumulado (con el
# menos), y el punto medio.
convertir montserrat_texto_24 24 --font Montserrat-Medium.ttf -r 0x20-0x5F,$acentos,$menos,$punto
# 20 (paso 63): el subtítulo de una página que no cabe en la 24 (vista_pagina), con los
# mismos glifos que la 24. Con un juego en un idioma y la placa en otro, el resumen de
# NUEVA PARTIDA junta textos de los dos ("2 PLAYERS / 6 PREMIOS") y puede no caber.
convertir montserrat_texto_20 20 --font Montserrat-Medium.ttf -r 0x20-0x5F,$acentos,$menos,$punto
# 32: rótulos de las páginas. 40: valores y números de los dados.
convertir montserrat_texto_32 32 --font Montserrat-Medium.ttf -r 0x20-0x5F,$acentos
convertir montserrat_texto_40 40 --font Montserrat-Medium.ttf -r 0x20-0x5F,$acentos
# La batería: el símbolo y el % de vista_bateria, a la talla BATERIA_TALLA.
BATERIA_TALLA=20
convertir montserrat_bateria_$BATERIA_TALLA $BATERIA_TALLA --font Montserrat-Medium.ttf -r 0x20,0x25,0x30-0x39 \
  --font FontAwesome5-Solid+Brands+Regular.woff -r $simbolos
# Bluetooth (paso 77): el símbolo del radial (LV_SYMBOL_BLUETOOTH, U+F293 de FontAwesome), solo, en
# una fuente aparte: en la de la batería subía la línea de 17 a 21 px (los 17 de esa fuente están
# contados en mesa.h). A 16 px es tan alto como la batería.
convertir montserrat_bluetooth_16 16 --font FontAwesome5-Solid+Brands+Regular.woff -r 0xF293

# Las de imprimir (0.83.0): con ellas la placa escribe en el papel los valores de los campos de un
# scroll (ui/linea_impresa), en las tallas y los pesos del editor de scrolls de la web (20, 28, 40 y
# 60; Medium y SemiBold, sus 500 y 600) y con todo su recorte (CARACTERES de la web: ASCII, Latin-1,
# rayas, comillas, «…», «→» y «−»). Solo las usa el módulo de imprimir: ninguna vista (ejecutar.sh).
recorte=0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x2018,0x2019,0x201C,0x201D,0x2026,0x2192,0x2212
for t in 20 28 40 60; do
  convertir montserrat_imp_m_$t $t --font Montserrat-Medium.ttf -r $recorte
  convertir montserrat_imp_s_$t $t --font Montserrat-SemiBold.ttf -r $recorte
done
