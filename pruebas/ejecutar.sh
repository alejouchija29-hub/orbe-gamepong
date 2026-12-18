#!/usr/bin/env bash
# ejecutar.sh — Compila y ejecuta en el PC las pruebas de la lógica que no depende del hardware.
# Uso: pruebas/ejecutar.sh (desde cualquier carpeta). Termina con error si alguna prueba falla
# o no compila.
# Los juegos publicados viven en su repositorio, orbe_games: las pruebas que los recorren todos
# (prueba_juegos_publicados, las que miden sus textos y comprobar_esquema.py) miran la carpeta de
# ORBE_JUEGOS (la pone ../orbe_games/comprobar.sh) o ../orbe_games/official si está al lado; sin ninguna, esas
# comprobaciones no se hacen (lo dicen al pasar). Los juegos que las pruebas usan como datos (Magic,
# Catan…) son otros, fijos: pruebas/juegos/es y en (nacieron de los de la 0.80; no se siguen).
# Con SANEAR=1 (SANEAR=1 pruebas/ejecutar.sh) compila con AddressSanitizer y
# UndefinedBehaviorSanitizer (-O1), y con las comprobaciones de la biblioteca estándar
# (_GLIBCXX_ASSERTIONS): un acceso fuera de un búfer, un puntero colgante, un
# desbordamiento de enteros o un std::clamp con los límites al revés paran la prueba con error. Más lento; va a build/pruebas_saneadas
# para no mezclarse con los binarios normales.
set -euo pipefail

# Vamos a la raíz del repo (la carpeta padre de este script) para usar rutas relativas.
cd "$(dirname "$0")/.."

# -Werror en todo: no se tolera ningún warning (tampoco -Wshadow: una variable que tapa a
# otra). Lo único de terceros que se compila en el PC son las fuentes de
# src/terceros/montserrat (tablas generadas por lv_font_conv), y compilan limpias contra el
# lvgl.h falso de pruebas/fuentes. Lo común a todas las pruebas (COMPROBAR, igual(), los
# idiomas y el resumen) está en pruebas/comprobar.h.
opciones=(-Wall -Wextra -Wshadow -Werror)
salida=build/pruebas
if [ "${SANEAR:-0}" = 1 ]; then
  # _GLIBCXX_ASSERTIONS: las precondiciones de la biblioteca estándar (std::clamp con hi < lo,
  # un índice fuera de un std::array…), que UBSan no mira. GCC 15 y posteriores ya las ponen
  # a -O0; aquí van en cualquier GCC (con clang y libc++ la macro no hace nada).
  opciones+=(-O1 -fsanitize=address,undefined -fno-omit-frame-pointer
             -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS)
  salida=build/pruebas_saneadas
fi
mkdir -p "$salida"
if [ -n "${ORBE_JUEGOS:-}" ]; then echo "juegos publicados: $ORBE_JUEGOS"
elif [ -d ../orbe_games/official ]; then echo "juegos publicados: ../orbe_games/official"
else echo "juegos publicados: no están (ni ORBE_JUEGOS ni ../orbe_games/official): sus comprobaciones no se hacen"; fi
src=firmware/orbe/src

# Todo se compila en paralelo (cada g++ en segundo plano) y se espera a todos antes de
# ejecutar nada. set -e no ve los fallos de lo que va en segundo plano: cada proceso se
# espera con wait "$pid", que devuelve su código de salida.
pids=()
esperar() {
  local fallo=0 pid
  for pid in "${pids[@]}"; do
    wait "$pid" || fallo=1
  done
  pids=()
  if [ "$fallo" != 0 ]; then
    echo "ejecutar.sh: no compila (ver los errores de arriba)" >&2
    exit 1
  fi
}

# Las fuentes, una vez, a $salida/*.o: las pruebas que miden textos (con
# pruebas/medida_fuente) las enlazan para leer las mismas tablas que pinta el firmware.
# Tienen que estar listas antes de enlazar las pruebas: se esperan aquí.
fuentes=()
for c in "$src"/terceros/montserrat/*.c; do
  o=$salida/$(basename "$c" .c).o
  gcc -std=c11 "${opciones[@]}" -I pruebas/fuentes -c "$c" -o "$o" &
  pids+=($!)
  fuentes+=("$o")
done
esperar

# compilar nombre fuentes…: compila pruebas/nombre.cpp con sus fuentes a $salida/nombre,
# en segundo plano, y la apunta para ejecutarla después en el mismo orden.
orden=()
compilar() {
  local nombre=$1
  shift
  g++ -std=c++20 "${opciones[@]}" -I "$src" "pruebas/$nombre.cpp" "$@" -o "$salida/$nombre" &
  pids+=($!)
  orden+=("$nombre")
}

# El medidor de textos y las fuentes de los textos (paso 33): miden lo mismo que las
# Montserrat integradas de LVGL (anchos, cajas, la tinta de los números de los dados, la
# línea y la batería).
compilar prueba_fuentes pruebas/medida_fuente.cpp "${fuentes[@]}"

# Componer un texto en A8 glifo a glifo (paso 50.1, las etiquetas de MESA): sale igual,
# píxel a píxel, que lo que pinta LVGL en una etiqueta.
compilar prueba_texto_a8 "$src"/ui/texto_a8.cpp "$src"/app/crc32.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}"

# Girar ese texto y recortarlo a su tinta (paso 50.2): exacto a 90, 180 y 270°, bilineal
# en coma fija a 120 y 240°, con cajas pares.
compilar prueba_giro_a8 "$src"/ui/giro_a8.cpp "$src"/ui/texto_a8.cpp "$src"/app/crc32.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}"

# Las etiquetas de MESA de un juego (paso 50.3): las de Magic (cuántas, sus bytes y su CRC,
# los de la línea "MESA:" de la placa), las compartidas y las del juego de etiquetas largas.
compilar prueba_etiquetas_mesa "$src"/ui/etiquetas_mesa.cpp "$src"/ui/giro_a8.cpp \
  "$src"/ui/texto_a8.cpp "$src"/app/crc32.cpp "$src"/app/juego.cpp pruebas/juego_magic.cpp \
  "$src"/app/juego_json.cpp pruebas/medida_fuente.cpp "${fuentes[@]}"

# Lógica de la partida y su configuración (también los ajustes de FORMATO y quién gana).
compilar prueba_partida "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/app/juego_validar.cpp

# La definición del juego (paso 37): la de Magic (pruebas/juegos/es/magic.json, que las pruebas leen
# con pruebas/juego_magic.cpp desde el paso 48.5) dice lo mismo que el firmware de antes
# del paso 37 y ui/textos, vale y sus textos caben.
compilar prueba_juego "$src"/app/juego.cpp pruebas/juego_magic.cpp \
  "$src"/app/juego_json.cpp "$src"/app/crc32.cpp "$src"/app/juego_validar.cpp \
  "$src"/ui/aspecto_contador.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  "$src"/ui/textos.cpp pruebas/medida_fuente.cpp "${fuentes[@]}"

# Los juegos que se publican (paso 52): cada <idioma>/*.json vale, su "game" es el
# nombre del fichero y sus textos caben en FORMATO, en el rótulo de la partida, en NUEVA
# PARTIDA y, la etiqueta de la mesa, en el hueco real de FRENTE, LISTA, MESA y DOS Y DOS
# (imprime ese hueco: de ahí sale el tope que copia el editor de la web). Y (paso 63) cada
# juego está en todos los idiomas, igual salvo sus textos.
compilar prueba_juegos_publicados "$src"/ui/fila_marcas.cpp "$src"/ui/marcas_mesa.cpp "$src"/app/marcadores.cpp "$src"/app/juego.cpp pruebas/juego_magic.cpp \
  "$src"/app/juego_json.cpp "$src"/app/crc32.cpp "$src"/app/juego_validar.cpp \
  "$src"/ui/aspecto_contador.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  "$src"/ui/textos.cpp "$src"/ui/pagina_menu.cpp "$src"/ui/menu.cpp "$src"/ui/carrusel.cpp \
  "$src"/ui/herramientas.cpp "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp \
  "$src"/app/ajustes_pantalla.cpp "$src"/ui/formato_contador.cpp "$src"/ui/tema.cpp \
  "$src"/ui/mesa.cpp "$src"/ui/pagina_mesa.cpp "$src"/ui/centro_mesa.cpp "$src"/ui/navegacion.cpp \
  "$src"/ui/capsulas_cambio.cpp \
  "$src"/ui/pose_mesa.cpp "$src"/ui/etiquetas_mesa.cpp "$src"/ui/giro_a8.cpp \
  "$src"/ui/texto_a8.cpp pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/nombre_jugador.cpp

# Las reglas de una definición de juego (juego_validar) y su aspecto (aspecto_validar):
# un caso inválido por regla; y que el nombre más largo que admite cabe en el menú.
compilar prueba_juego_validar "$src"/app/juego_validar.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  "$src"/ui/aspecto_contador.cpp pruebas/medida_fuente.cpp \
  "${fuentes[@]}"

# La definición de un juego desde su JSON (paso 48.2, app/juego_json con ArduinoJson):
# magic.json leído dos veces da lo mismo, campo a campo, con la huella de siempre; y un
# caso por cada forma inválida (JSON no estricto, claves que faltan,
# desconocidas o repetidas, tipos, enums, enteros, caracteres y tamaño).
compilar prueba_juego_json "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  "$src"/app/juego_validar.cpp "$src"/app/juego.cpp pruebas/juego_magic.cpp

# Las líneas de log (paso 76, app/log): el formato, el búfer circular y el cursor de quien las lee.
compilar prueba_log "$src"/app/log.cpp

# Brillo y tiempos de atenuar y apagar la pantalla que elige el usuario.
compilar prueba_ajustes_pantalla "$src"/app/ajustes_pantalla.cpp

# Configuración, partida y ajustes de la pantalla a bytes y de vuelta (lo que se guarda
# en la flash).
compilar prueba_guardado "$src"/app/guardado.cpp "$src"/app/turnos.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp "$src"/app/ajustes_pantalla.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp

# Los nombres de los jugadores (paso 62): qué nombre vale, recortar, los de siempre y la clave
# "nombres" byte a byte; y que la config los limpia.
compilar prueba_nombres "$src"/app/nombres.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp

# Cuándo toca guardar la partida en la flash (5 s después del último cambio).
compilar prueba_guardado_diferido "$src"/app/guardado_diferido.cpp

# El protocolo del USB (paso 66, JSON-RPC 2.0): las conversaciones de referencia de
# protocolo/conversaciones contra una placa falsa, el lector de líneas, la cola de salida, el
# escritor de JSON y que ORBE_VERSION tiene la forma MAYOR.PASO.ARREGLO.
compilar prueba_protocolo "$src"/app/protocolo.cpp "$src"/app/log.cpp "$src"/app/recepcion_juego.cpp \
  "$src"/app/catalogo_juegos.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  "$src"/app/juego_validar.cpp "$src"/app/juego.cpp "$src"/app/historial.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/nombres.cpp \
  "$src"/ui/aspecto_contador.cpp "$src"/app/marcadores.cpp "$src"/app/scrolls.cpp \
  "$src"/app/impresora.cpp "$src"/app/scrolls_campos.cpp "$src"/app/aleatorio.cpp

# De qué transporte se leen los bytes y por cuál se contesta (paso 77, app/transporte): el cambio
# solo entre líneas, que contesta el último, la salida a medias y qué se limpia al perderse el BLE.
compilar prueba_transporte "$src"/app/transporte.cpp

# La política del Bluetooth (paso 77, app/enlace_ble): el antirrebote del ajuste, la pregunta (una
# vez, el plazo de 30 s, sin preguntar si no se puede), aceptar y los 10 min sin líneas (con el
# directo no corta), la reconexión rápida, la espera tras un NO y la vuelta de millis().
compilar prueba_enlace_ble "$src"/app/enlace_ble.cpp

# La impresora térmica sin Bluetooth (Scrolls fase 2, app/impresora): el CRC, los comandos, la
# secuencia igual byte a byte que la de impresora.js de la web, los avisos y la máquina del envío
# (estado, sin papel, parar y seguir, plazos, pausa, trozo, lleno y corte).
compilar prueba_impresora "$src"/app/impresora.cpp

# La política de un trabajo de la impresora (Scrolls fases 4 y 5, app/trabajo_impresion): las
# acciones al imprimir con y sin recordada, las copias y el progreso, buscar, parar, los motivos de
# fallo, los plazos, Cerrando y el trabajo pendiente.
compilar prueba_trabajo_impresion "$src"/app/trabajo_impresion.cpp "$src"/app/impresora.cpp

# La impresora recordada (Scrolls fases 4 y 5, app/impresora_recordada): la clave "impresora" byte a
# byte, lo que no se lee, recordar una encontrada y elegir la de mejor señal.
compilar prueba_impresora_recordada "$src"/app/impresora_recordada.cpp

# Los scrolls (Scrolls, fase 3; 0.78.0): PackBits, base64, la cabecera de 32 bytes, la decisión,
# los bloques y el orden, con los vectores fijos que comparte la web, y los topes de
# juegos/esquema_scrolls.json.
compilar prueba_scrolls "$src"/app/scrolls.cpp "$src"/app/impresora.cpp

# Dónde guarda la placa los scrolls (0.78.0, app/carpeta_scrolls): rutas, qué fichero es un scroll,
# la ficha de scrolls.list, si cabe en la flash y el escritor a trozos.
compilar prueba_carpeta_scrolls "$src"/app/carpeta_scrolls.cpp "$src"/app/scrolls.cpp \
  "$src"/app/impresora.cpp

# Los campos de un scroll (0.83.0, app/scrolls_campos): la META y cada regla, los valores, cómo se
# escriben, el sorteo y los textos de la pantalla; y el vector protocolo/datos/scroll_campos_1.bin.
compilar prueba_scrolls_campos "$src"/app/scrolls_campos.cpp "$src"/app/scrolls.cpp \
  "$src"/app/impresora.cpp "$src"/app/aleatorio.cpp "$src"/app/crc32.cpp

# Las fuentes de imprimir (0.83.0): las letras de los campos, en las ocho; líneas, pesos y kerning.
compilar prueba_fuentes_impresion "$src"/app/scrolls_campos.cpp "$src"/app/scrolls.cpp \
  "$src"/app/impresora.cpp "$src"/app/aleatorio.cpp pruebas/medida_fuente.cpp "${fuentes[@]}"

# Escribir una línea con campos en el papel (0.83.0, ui/linea_impresa) con las fuentes de imprimir.
compilar prueba_linea_impresa "$src"/ui/linea_impresa.cpp "$src"/ui/texto_a8.cpp \
  "$src"/app/scrolls_campos.cpp "$src"/app/scrolls.cpp "$src"/app/impresora.cpp \
  "$src"/app/aleatorio.cpp "$src"/app/crc32.cpp pruebas/medida_fuente.cpp "${fuentes[@]}"

# El catálogo de los juegos de la placa (paso 48.3): rutas y nombres de fichero, orden por
# id, lleno, cuál se juega (al arrancar y tras borrar), qué hacer con uno que llega, y
# evaluar un JSON (magic.json y versiones rotas) con su línea del Serial.
compilar prueba_catalogo_juegos "$src"/app/catalogo_juegos.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/app/juego_validar.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/ui/aspecto_contador.cpp

# Recibir un juego a trozos por el USB (paso 48.4): completo, respuesta perdida, desorden,
# CRC malo, tiempo agotado, grande, y lo que se decide al final (nuevo, igual, sustituido,
# lleno, forma y reglas).
compilar prueba_recepcion_juego "$src"/app/recepcion_juego.cpp \
  "$src"/app/catalogo_juegos.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/app/juego_validar.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp \
  "$src"/ui/aspecto_contador.cpp

# Las cuentas atrás (ui/espera): la del fin de la partida (1,2 s tras el último giro).
compilar prueba_espera "$src"/ui/espera.cpp

# Cómo se presentan los contadores (texto, rótulos y tono), sin LVGL.
compilar prueba_formato_contador "$src"/ui/formato_contador.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp "$src"/ui/textos.cpp pruebas/medida_fuente.cpp \
  "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp

# Qué cápsulas del cambio acumulado se pintan (paso 54): una, o dos en la pareja de COMANDANTE
# (verde en quien ataca, roja en la víctima), con deshacer y las vidas en su tope.
compilar prueba_capsulas_cambio "$src"/ui/capsulas_cambio.cpp "$src"/ui/formato_contador.cpp \
  "$src"/ui/navegacion.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  "$src"/ui/textos.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp

# Por qué contador se mueve el usuario (rejilla jugador × contador), sin LVGL.
compilar prueba_navegacion "$src"/ui/navegacion.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp

# Dónde se sienta cada jugador en la mesa (sectores, a quién se toca, sus arcos y qué
# fondos son rectángulos) y cuándo se ve la mesa o la celda, sin LVGL.
compilar prueba_mesa "$src"/ui/mesa.cpp "$src"/ui/navegacion.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp

# Dónde va cada imagen de los textos girados de MESA (número, "Jn" y "VIDAS") y que caben
# en su sector con todas las vidas, en los dos idiomas, sin LVGL (las etiquetas, las que
# genera la placa, paso 50: las de Magic y las peores); y que las imágenes de cada idioma
# dicen lo mismo que ui/textos.
# Los nombres de MESA y DOS Y DOS (paso 62): compuestos y girados como en la placa, la talla que
# sale, que el peor cabe en los búferes fijos, su sitio (pose_mesa_en) y el CRC de "NOMBRES:".
compilar prueba_nombres_mesa "$src"/app/marcadores.cpp "$src"/ui/marcas_mesa.cpp "$src"/ui/nombres_mesa.cpp "$src"/ui/nombre_jugador.cpp \
  "$src"/ui/pose_mesa.cpp "$src"/ui/mesa.cpp "$src"/ui/textos.cpp "$src"/ui/etiquetas_mesa.cpp \
  "$src"/ui/giro_a8.cpp "$src"/ui/texto_a8.cpp "$src"/ui/formato_contador.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/ui/navegacion.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp pruebas/medida_fuente.cpp "${fuentes[@]}"

compilar prueba_pose_mesa "$src"/app/marcadores.cpp "$src"/ui/aspecto_contador.cpp "$src"/ui/marcas_mesa.cpp "$src"/ui/pose_mesa.cpp "$src"/ui/mesa.cpp \
  "$src"/ui/textos.cpp "$src"/ui/etiquetas_mesa.cpp "$src"/ui/giro_a8.cpp \
  "$src"/ui/texto_a8.cpp \
  "$src"/ui/navegacion.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp pruebas/medida_fuente.cpp "${fuentes[@]}"

# Cómo se interpretan los registros del táctil CST816, sin Arduino.
compilar prueba_tactil_datos "$src"/hw/s3/tactil_datos.cpp
compilar prueba_cst9217_datos "$src"/hw/p4/cst9217_datos.cpp

# Selección de una opción en un menú (carrusel no circular), sin LVGL.
compilar prueba_carrusel "$src"/ui/carrusel.cpp

# Lo que dura y cuánto se mueve un dedo apoyado (paso 53.8): el anillo de mantener, si un
# toque o una pulsación larga cuentan.
compilar prueba_pulsacion "$src"/ui/pulsacion.cpp

# Rótulos de los menús y textos de las filas de FORMATO y DISPOSITIVO, sin LVGL.
compilar prueba_menu "$src"/ui/menu.cpp "$src"/ui/textos.cpp \
  "$src"/app/config_partida.cpp \
  "$src"/app/ajustes_pantalla.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp

# Qué pantalla se ve y qué hace cada entrada en ella (menú, partida con el toque en la
# mesa, fin de la partida, FORMATO, DISPOSITIVO con el brillo…), sin LVGL.
compilar prueba_gestor_pantallas "$src"/ui/capsulas_marcador.cpp "$src"/app/marcadores.cpp "$src"/ui/gestor_pantallas.cpp "$src"/app/turnos.cpp \
  "$src"/ui/selector.cpp "$src"/ui/centro_mesa.cpp \
  "$src"/app/historial.cpp "$src"/ui/pagina_historial.cpp "$src"/ui/grafica_partida.cpp \
  "$src"/ui/arrastre.cpp "$src"/ui/menu.cpp \
  "$src"/ui/sorteo.cpp "$src"/ui/ruleta.cpp "$src"/ui/radial.cpp \
  "$src"/ui/capsulas_cambio.cpp \
  "$src"/ui/carrusel.cpp "$src"/ui/navegacion.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp "$src"/ui/herramientas.cpp "$src"/app/tirada.cpp \
  "$src"/app/aleatorio.cpp "$src"/app/ajustes_pantalla.cpp "$src"/ui/pagina_menu.cpp \
  "$src"/ui/formato_contador.cpp "$src"/ui/tema.cpp "$src"/ui/mesa.cpp \
  "$src"/ui/textos.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp "$src"/app/catalogo_juegos.cpp \
  "$src"/app/juego_validar.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/nombres.cpp "$src"/ui/escribir_nombre.cpp "$src"/ui/nombre_jugador.cpp \
  "$src"/ui/pagina_scrolls.cpp "$src"/app/scrolls_campos.cpp "$src"/app/scrolls.cpp \
  "$src"/app/impresora.cpp

# La recreativa (paso 62): las letras y su vuelta, saltarse las que no caben (con la 14 real),
# OK y volver, y su página (las casillas, OK y el aviso, dentro del anillo).
compilar prueba_escribir_nombre "$src"/ui/escribir_nombre.cpp "$src"/app/nombres.cpp \
  "$src"/ui/pagina_menu.cpp "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/menu.cpp \
  "$src"/ui/carrusel.cpp "$src"/ui/herramientas.cpp "$src"/app/tirada.cpp \
  "$src"/app/aleatorio.cpp "$src"/app/config_partida.cpp "$src"/app/ajustes_pantalla.cpp \
  "$src"/app/partida.cpp "$src"/ui/formato_contador.cpp "$src"/ui/tema.cpp \
  "$src"/ui/textos.cpp pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp "$src"/ui/nombre_jugador.cpp

# Números al azar en un rango sin sesgo (rechazo), con una fuente falsa conocida.
compilar prueba_aleatorio "$src"/app/aleatorio.cpp

# Dado (D4..D20) y moneda de HERRAMIENTAS: rango, reparto y resultado con fuente fija.
compilar prueba_tirada "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp

# Cuándo toca cada fotograma de la animación del dado y la moneda (frenando, 570 ms; y el
# ritmo constante de antes, 8 de 60 ms), y el remate tras el final.
compilar prueba_animacion_tirada "$src"/ui/animacion_tirada.cpp

# Rótulos y textos de las pantallas DADO y MONEDA (también los fotogramas de la animación).
compilar prueba_herramientas "$src"/ui/herramientas.cpp "$src"/ui/menu.cpp \
  "$src"/ui/carrusel.cpp "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp \
  "$src"/app/config_partida.cpp "$src"/app/ajustes_pantalla.cpp "$src"/ui/textos.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp

# La pose de la moneda que gira (ancho, nivel, cara, salto) y del dado que rueda (muesca),
# con el cometa y el destello, en cada instante.
compilar prueba_pose_tirada "$src"/ui/pose_tirada.cpp "$src"/ui/animacion_tirada.cpp \
  "$src"/ui/herramientas.cpp "$src"/ui/menu.cpp "$src"/ui/carrusel.cpp \
  "$src"/app/tirada.cpp \
  "$src"/app/aleatorio.cpp "$src"/app/config_partida.cpp "$src"/app/ajustes_pantalla.cpp \
  "$src"/ui/textos.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp

# Los dados pequeños (contornos de ui/silueta_dado) y dónde va cada cosa con varios dados y con
# la moneda (el total, el pie y las fichas): cabe todo, con las fuentes reales (paso 74.3).
compilar prueba_pose_dados "$src"/ui/silueta_dado.cpp "$src"/ui/pose_tirada.cpp \
  "$src"/ui/animacion_tirada.cpp \
  "$src"/ui/herramientas.cpp "$src"/ui/menu.cpp "$src"/ui/carrusel.cpp \
  "$src"/app/tirada.cpp \
  "$src"/app/aleatorio.cpp "$src"/app/config_partida.cpp "$src"/app/ajustes_pantalla.cpp \
  "$src"/ui/textos.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp pruebas/medida_fuente.cpp "${fuentes[@]}"

# Cuándo se atenúa y se apaga la pantalla sin actividad (30 s y 2 min por defecto).
compilar prueba_inactividad "$src"/ui/inactividad.cpp

# Porcentaje de la batería, si hay USB y los avisos de batería baja (lecturas cada 2 s).
compilar prueba_bateria "$src"/app/bateria.cpp

# Cómo se presenta la batería (icono, % y color), sin LVGL.
compilar prueba_formato_bateria "$src"/ui/formato_bateria.cpp "$src"/app/bateria.cpp

# Cuándo puede dormir la placa (light sleep, paso 43): cada condición, sus tiempos y la
# vuelta de millis().
compilar prueba_sueno "$src"/ui/sueno.cpp

# Colores de cada sección de los menús, de los jugadores y contadores de la partida y de
# la batería (que el texto se lea encima y que los jugadores se distingan: WCAG y ΔE).
compilar prueba_tema "$src"/app/marcadores.cpp "$src"/ui/tema.cpp "$src"/ui/arrastre.cpp "$src"/ui/mesa.cpp \
  "$src"/ui/centro_mesa.cpp "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp \
  "$src"/ui/selector.cpp "$src"/ui/nombre_jugador.cpp "$src"/ui/textos.cpp \
  "$src"/ui/formato_contador.cpp \
  "$src"/ui/navegacion.cpp "$src"/ui/aspecto_contador.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp "$src"/app/juego.cpp pruebas/juego_magic.cpp \
  "$src"/app/juego_json.cpp "$src"/app/crc32.cpp

# El selector a pantalla completa (paso 69.3): sus opciones (con eliminados, el deducido y el
# elegido), dónde va cada círculo (dentro del cristal, sin pisarse ni pisar el título), a cuál
# toca un dedo, sus textos (con la Montserrat real) y sus colores.
compilar prueba_selector "$src"/app/marcadores.cpp "$src"/ui/selector.cpp "$src"/ui/nombre_jugador.cpp \
  "$src"/ui/centro_mesa.cpp "$src"/ui/mesa.cpp "$src"/ui/navegacion.cpp "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp \
  "$src"/ui/textos.cpp "$src"/ui/formato_contador.cpp "$src"/ui/tema.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp

# Página a pantalla completa de cada opción de los menús y sus puntos de posición.
compilar prueba_pagina_menu "$src"/ui/pagina_menu.cpp "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/menu.cpp \
  "$src"/ui/carrusel.cpp "$src"/ui/herramientas.cpp "$src"/app/tirada.cpp \
  "$src"/app/aleatorio.cpp "$src"/app/config_partida.cpp "$src"/app/ajustes_pantalla.cpp \
  "$src"/app/partida.cpp "$src"/ui/formato_contador.cpp "$src"/ui/tema.cpp \
  "$src"/ui/textos.cpp pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp "$src"/ui/nombre_jugador.cpp

# Las páginas de los scrolls (Scrolls, fases 4 y 5): la lista, las copias, IMPRIMIENDO y el fallo.
compilar prueba_pagina_scrolls "$src"/ui/pagina_scrolls.cpp "$src"/ui/pagina_menu.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/menu.cpp "$src"/ui/carrusel.cpp \
  "$src"/ui/herramientas.cpp "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp \
  "$src"/app/config_partida.cpp "$src"/app/ajustes_pantalla.cpp "$src"/app/partida.cpp \
  "$src"/ui/formato_contador.cpp "$src"/ui/tema.cpp "$src"/ui/textos.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}" "$src"/app/juego.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp "$src"/ui/nombre_jugador.cpp \
  "$src"/app/scrolls_campos.cpp "$src"/app/scrolls.cpp "$src"/app/impresora.cpp

# FOCO (paso 69.6): la franja del de arriba y las tarjetas de los demás con 2, 3 y 4; que los
# números de -99 a 999 caben en sus fuentes, los nombres, la flecha, lo atenuado, las cápsulas y
# los colores.
compilar prueba_pagina_foco "$src"/ui/fila_marcas.cpp "$src"/app/marcadores.cpp "$src"/ui/pagina_foco.cpp \
  "$src"/ui/mesa.cpp "$src"/ui/centro_mesa.cpp "$src"/ui/capsulas_cambio.cpp \
  "$src"/ui/formato_contador.cpp "$src"/ui/navegacion.cpp "$src"/ui/tema.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/ui/textos.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/nombre_jugador.cpp

# Qué pinta la mesa (FRENTE): el sector de cada jugador (textos, elegido, perdido), sus
# colores y que "Jn", el número (de -99 a 999, con las fuentes de la mesa) y "VIDAS"
# caben en él.
compilar prueba_pagina_mesa "$src"/ui/fila_marcas.cpp "$src"/ui/marcas_mesa.cpp "$src"/app/marcadores.cpp "$src"/ui/pagina_mesa.cpp "$src"/ui/centro_mesa.cpp "$src"/ui/textos.cpp \
  "$src"/ui/capsulas_cambio.cpp \
  "$src"/ui/mesa.cpp "$src"/ui/formato_contador.cpp "$src"/ui/navegacion.cpp \
  "$src"/ui/tema.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/ui/pose_mesa.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/nombre_jugador.cpp

# Los nombres de los jugadores (paso 62.0, antes de tocar nada): el peor nombre de cada talla
# (hasta 7 de "A-Z 0-9 espacio", que quepa en 106 px en la 14) y si cabe donde hoy va "Jn" o
# "JUGADOR n" (FRENTE, MESA, DOS Y DOS, LISTA, UNO, FOCO y sus tarjetas, la ruleta, el fin y el
# historial).
# Imprime la tabla; solo falla si la búsqueda no es coherente.
compilar prueba_medidas_nombres "$src"/ui/fila_marcas.cpp "$src"/ui/marcas_mesa.cpp "$src"/app/marcadores.cpp "$src"/ui/pagina_mesa.cpp \
  "$src"/ui/centro_mesa.cpp "$src"/ui/textos.cpp "$src"/ui/capsulas_cambio.cpp \
  "$src"/ui/mesa.cpp "$src"/ui/formato_contador.cpp "$src"/ui/navegacion.cpp \
  "$src"/ui/tema.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/ui/pose_mesa.cpp "$src"/ui/ruleta.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/nombre_jugador.cpp

# Los iconos del centro de la mesa (paso 55), girados como en la placa: exactos a 0, 90, 180 y
# 270°; y con Magic, la línea "CENTRO:" del Serial (mismo CRC).
compilar prueba_iconos_centro "$src"/ui/iconos_marcas.cpp "$src"/recursos/marcas/marcas_iconos.c "$src"/ui/iconos_centro.cpp "$src"/ui/giro_a8.cpp \
  "$src"/recursos/centro/centro_iconos.c "$src"/app/crc32.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp

# El centro de la mesa (paso 55): cuándo se ve, sus colores, qué icono y giro, la punta y la
# muesca de la pareja.
compilar prueba_centro_mesa "$src"/app/marcadores.cpp "$src"/ui/centro_mesa.cpp "$src"/ui/mesa.cpp \
  "$src"/ui/navegacion.cpp "$src"/ui/tema.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/textos.cpp

# El aviso de un marcador (paso 70.4): dónde va, que cabe en el cristal, que el nombre más ancho de
# los juegos publicados cabe en la píldora y sus colores.
compilar prueba_aviso_marcador "$src"/ui/aviso_marcador.cpp "$src"/ui/centro_mesa.cpp \
  "$src"/app/marcadores.cpp "$src"/ui/mesa.cpp "$src"/ui/navegacion.cpp "$src"/ui/tema.cpp \
  "$src"/ui/aspecto_contador.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/textos.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}"

# Apuntar arrastrando (paso 58): el candidato, el estado, la línea (todo a r ≤ 162) y sus colores.
compilar prueba_arrastre "$src"/ui/arrastre.cpp "$src"/ui/mesa.cpp \
  "$src"/ui/navegacion.cpp "$src"/ui/tema.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp

# QUIÉN EMPIEZA (paso 56; fichas en el aro, 74.6): las fichas de la ruleta, sus ángulos, tramos,
# luz y rayas, el "Jn" de cada ficha (fuera de la batería) y el toque (la ficha, el botón del
# centro, r < 60).
compilar prueba_ruleta "$src"/app/marcadores.cpp "$src"/ui/ruleta.cpp "$src"/ui/mesa.cpp "$src"/ui/centro_mesa.cpp \
  "$src"/ui/navegacion.cpp "$src"/ui/tema.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/textos.cpp

# El menú radial (paso 57): sus opciones (Magic y los juegos de un contador), los ángulos del
# anillo (paso 70: uno solo, con los marcadores), que los discos de la marca no se pisan con
# 1..12 opciones y el toque.
compilar prueba_radial "$src"/ui/radial.cpp "$src"/ui/mesa.cpp "$src"/ui/navegacion.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp

# Qué pinta el menú radial (paso 57): la marcada, los iconos, el nombre del centro con su caída
# a table_label (y a la 14), el giro en MESA y DOS Y DOS, la batería y los colores; y que el
# nombre de todos los contadores de los juegos publicados cabe en el centro.
compilar prueba_pagina_radial "$src"/app/marcadores.cpp "$src"/ui/pagina_radial.cpp "$src"/ui/radial.cpp "$src"/ui/mesa.cpp \
  "$src"/ui/navegacion.cpp "$src"/ui/formato_bateria.cpp "$src"/app/bateria.cpp "$src"/ui/tema.cpp \
  "$src"/ui/textos.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}" \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp

# El aviso de la batería del centro girado como en la placa (paso 57; desde el retoque del 59,
# solo él: el radial va derecho): sus cajas y la línea "RADIAL:" del Serial (mismo CRC).
compilar prueba_iconos_radial "$src"/ui/iconos_radial.cpp "$src"/ui/giro_a8.cpp \
  "$src"/recursos/radial/radial_iconos.c "$src"/app/crc32.cpp

# El estado del sorteo de QUIÉN EMPIEZA (paso 56; lo reutilizan el 57 y el 59): Pregunta,
# Girando, Propuesto y Confirmado, la rueda con tope, tocar, confirmar y desde().
compilar prueba_sorteo "$src"/ui/sorteo.cpp "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp

# El giro de QUIÉN EMPIEZA (paso 56): de 12 a 15 pasos de uno en uno, el último el elegido, un
# clic por paso falso, frenando, ~2,5 s (2,4 a 2,6), el remate, cancelar y la vuelta de millis().
compilar prueba_animacion_ruleta "$src"/ui/animacion_ruleta.cpp "$src"/ui/sorteo.cpp \
  "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp

# Los turnos (paso 59): empezar, pasar (con 2, 3 y 4, saltando a los eliminados), deshacer un
# nivel, los dos relojes (con la vuelta de millis() y lo descontado de la pantalla apagada),
# guardar y volver, las formas que valen, los textos ("T7 · 2:14", "12 TURNOS · 34:12") y que
# el rótulo "Tn" cabe en el círculo del centro y en el botón de abajo hasta T999.
compilar prueba_turnos "$src"/app/turnos.cpp "$src"/ui/formato_turno.cpp "$src"/ui/textos.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}"

# El historial de la partida (paso 60): las líneas del JSON exactas, ida y vuelta, un corte, los
# rangos, la reserva, el orden de eliminación, TURNO ATRÁS y que las más largas caben.
compilar prueba_historial "$src"/app/historial.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp "$src"/app/juego.cpp pruebas/juego_magic.cpp \
  "$src"/app/juego_json.cpp "$src"/app/crc32.cpp

# Los ficheros de las partidas (paso 60): nombres, la siguiente, qué borrar y la NVS.
compilar prueba_registro_partidas "$src"/app/registro_partidas.cpp

# Qué pinta HISTORIAL (paso 60): las filas, la ventana, la barrita, el resumen y que la más
# ancha cabe con todos los juegos publicados.
compilar prueba_pagina_historial "$src"/ui/pagina_historial.cpp "$src"/app/historial.cpp \
  "$src"/ui/formato_contador.cpp "$src"/ui/textos.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}"

# La mini gráfica de RESULTADO (paso 60.9): por turno y por tiempo, la escala y el pie.
compilar prueba_grafica_partida "$src"/ui/grafica_partida.cpp "$src"/app/historial.cpp \
  "$src"/ui/textos.cpp "$src"/app/partida.cpp "$src"/app/config_partida.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  pruebas/medida_fuente.cpp "${fuentes[@]}"

# Qué pinta QUIÉN EMPIEZA (paso 56; fichas, 74.6): las fichas, quién se enciende y qué lleva el
# centro en cada estado ("?", nada girando, el disco del elegido), "Jn"/"Pn" y sus colores.
compilar prueba_pagina_ruleta "$src"/ui/pagina_ruleta.cpp "$src"/ui/ruleta.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp \
  "$src"/ui/mesa.cpp "$src"/ui/sorteo.cpp "$src"/ui/animacion_ruleta.cpp "$src"/ui/tema.cpp \
  "$src"/ui/textos.cpp "$src"/ui/navegacion.cpp "$src"/app/partida.cpp \
  "$src"/app/config_partida.cpp "$src"/app/juego.cpp "$src"/app/tirada.cpp \
  "$src"/app/aleatorio.cpp "$src"/ui/nombre_jugador.cpp

# Todos los textos de la pantalla en español y en inglés (paso 34): ninguno vacío, menu y
# pagina_menu con los de la tabla en los dos idiomas, el español igual a lo que pintan hoy
# herramientas, formato_contador y pagina_mesa, y cada texto y cada compuesto con sus
# glifos y en su ancho y su búfer en los dos idiomas. Con "-v", la tabla con los anchos.
compilar prueba_textos "$src"/ui/fila_marcas.cpp "$src"/ui/marcas_mesa.cpp "$src"/app/marcadores.cpp "$src"/ui/textos.cpp "$src"/ui/pagina_menu.cpp "$src"/ui/menu.cpp \
  "$src"/ui/carrusel.cpp "$src"/ui/herramientas.cpp "$src"/ui/formato_contador.cpp \
  "$src"/ui/pagina_mesa.cpp "$src"/ui/centro_mesa.cpp "$src"/ui/mesa.cpp "$src"/ui/navegacion.cpp \
  "$src"/ui/capsulas_cambio.cpp "$src"/ui/tema.cpp \
  "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp "$src"/app/config_partida.cpp \
  "$src"/app/ajustes_pantalla.cpp "$src"/app/partida.cpp pruebas/medida_fuente.cpp \
  "${fuentes[@]}" \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp \
  "$src"/app/crc32.cpp "$src"/ui/aspecto_contador.cpp \
  "$src"/ui/pose_mesa.cpp \
  "$src"/ui/formato_turno.cpp "$src"/app/turnos.cpp "$src"/ui/nombre_jugador.cpp

# Los marcadores de la partida (paso 70, app/marcadores): pasar, poner valor, quitar, alternar, lo que
# suman y de quién son; y sus bytes en la clave "marcadores" (app/guardado_marcadores).
compilar prueba_marcadores "$src"/app/marcadores.cpp "$src"/app/juego.cpp \
  pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp "$src"/app/config_partida.cpp
compilar prueba_guardado_marcadores "$src"/app/guardado_marcadores.cpp "$src"/app/marcadores.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp "$src"/app/config_partida.cpp

# Modo dedicado Yu-Gi-Oh!, Hub Game Pong y configuración/validación de audio WAV/Base64.
compilar prueba_duelo_yugioh "$src"/app/duelo_yugioh.cpp "$src"/app/sonido_config.cpp \
  "$src"/ui/gestor_yugioh.cpp "$src"/ui/carrusel.cpp "$src"/ui/herramientas.cpp \
  "$src"/app/tirada.cpp "$src"/app/aleatorio.cpp "$src"/ui/textos.cpp \
  "$src"/app/ajustes_pantalla.cpp "$src"/app/config_partida.cpp "$src"/app/partida.cpp \
  "$src"/app/juego.cpp pruebas/juego_magic.cpp "$src"/app/juego_json.cpp "$src"/app/crc32.cpp \
  "$src"/ui/aspecto_contador.cpp "$src"/ui/formato_contador.cpp "$src"/ui/tema.cpp \
  "$src"/app/turnos.cpp "$src"/ui/formato_turno.cpp "$src"/ui/nombre_jugador.cpp \
  "$src"/ui/pagina_menu.cpp "$src"/ui/menu.cpp

esperar

# Se ejecutan en el orden de arriba; la primera que falle para el script (set -e).
for nombre in "${orden[@]}"; do
  "$salida/$nombre"
done

# Los nombres de los enums del JSON (paso 48.2): las tablas de app/juego_json.cpp
# (S_CUANDO_LETAL…), que son las que valen en la placa, tienen que ser las que documenta
# juegos/esquema.json, en el mismo orden. Hasta el paso 62 también los idiomas (S_IDIOMAS,
# las claves de cada texto); desde el 63 un texto es una cadena, y lo que se compara es su
# largo: el de los patrones de texto_nombre y texto_contador, con JUEGO_NOMBRE_MAX y
# JUEGO_TEXTO_MAX de app/juego.h. Hasta el paso 48.5 se comparaban con
# los diccionarios de generar_juego.py; sin él, el esquema es la otra copia que queda (y
# la que lee quien escribe un juego). Se leen con una fila por nombre, como las leerá
# sincronizar_firmware.py de la web. S_CUANDO_LETAL vale también para "winning" (paso 49):
# se compara con los dos.
python3 - <<'FIN'
import json, re, sys
from pathlib import Path
cpp = Path("firmware/orbe/src/app/juego_json.cpp").read_text(encoding="utf-8")
esquema = json.loads(Path("juegos/esquema.json").read_text(encoding="utf-8"))
contador = esquema["$defs"]["contador"]["properties"]
fin = esquema["properties"]["end"]["properties"]
documentados = [
    ("S_CUANDO_LETAL", contador["lethal"]["properties"]["when"]["enum"]),
    ("S_CUANDO_LETAL", contador["winning"]["properties"]["when"]["enum"]),
    ("S_MEDIDOR", contador["gauge"]["enum"]),
    ("S_TIPO_AJUSTE", [o["properties"]["type"]["const"]
                       for o in contador["setting"]["oneOf"]]),
    ("S_TIPO_EFECTO", contador["effects"]["items"]["properties"]["on_add"]["enum"]),
    ("S_FIN_PERDER", fin["lose"]["enum"]),
    ("S_FIN_ACABAR", fin["finish"]["enum"]),
    ("S_FIN_GANAR", fin["win"]["enum"]),
    # Los tipos de marcador (paso 70): el "const" de "type" en cada forma de marcador.
    ("S_TIPO_MARCADOR", [o["properties"]["type"]["const"]
                         for o in esquema["$defs"]["marcador"]["oneOf"]]),
    # El ajuste de un marcador (paso 70.1): solo toggle.
    ("S_TIPO_AJUSTE_MARCADOR", [o["properties"]["type"]["const"]
                                for o in esquema["$defs"]["ajuste_marcador"]["oneOf"]]),
]
fallos = []
for tabla, esperado in documentados:
    m = re.search(rf"{tabla}\[\]\s*=\s*\{{(.*?)\n\}};", cpp, re.S)
    leidos = re.findall(r'\{"(\w+)",', m.group(1)) if m else None
    if leidos != list(esperado):
        fallos.append(f"{tabla} = {leidos}, y en esquema.json = {list(esperado)}")
juego_h = Path("firmware/orbe/src/app/juego.h").read_text(encoding="utf-8")
for constante, defn in (("JUEGO_NOMBRE_MAX", "texto_nombre"), ("JUEGO_TEXTO_MAX", "texto_contador")):
    m = re.search(rf"constexpr int {constante} = (\d+);", juego_h)
    patron = esquema["$defs"][defn].get("pattern")
    if not m or patron != f"^[ -_]{{1,{m.group(1)}}}$":
        fallos.append(f"{defn}: patrón {patron}, y {constante} = {m.group(1) if m else None}")
# Los iconos y los tonos (0.68.1): S_ICONOS y S_TONOS de ui/aspecto_contador.cpp, los de
# juegos/esquema.json y su copia en protocolo/esquema.json (los del state del directo), en el
# mismo orden.
aspecto = Path("firmware/orbe/src/ui/aspecto_contador.cpp").read_text(encoding="utf-8")
protocolo = json.loads(Path("protocolo/esquema.json").read_text(encoding="utf-8"))
for tabla, clave in (("S_ICONOS", "icon"), ("S_TONOS", "tone")):
    m = re.search(rf"{tabla}\[\]\s*=\s*\{{(.*?)\n\}};", aspecto, re.S)
    leidos = re.findall(r'\{"(\w+)",', m.group(1)) if m else None
    for donde, esperado in (("juegos/esquema.json", contador[clave]["enum"]),
                            ("protocolo/esquema.json", protocolo["$defs"][clave]["enum"])):
        if leidos != list(esperado):
            fallos.append(f"{tabla} = {leidos}, y en {donde} = {list(esperado)}")
if fallos:
    print("enums_juego: las tablas del firmware no son las de juegos/esquema.json o protocolo/esquema.json:")
    print("\n".join(fallos))
    sys.exit(1)
print("enums_juego: 0 fallos")
FIN

# juegos/esquema.json: todo con description, los ejemplos son trozos literales de los juegos
# de pruebas/juegos/ (con su homólogo en es/) y todos los juegos publicados cumplen el esquema.
python3 herramientas/juegos/comprobar_esquema.py

# Las herramientas del USB (herramientas/protocolo/orbe_usb.py, enviar_juego.py y
# leer_partidas.py; pasos 48.4 y 66; y los scrolls, 0.78.0) contra una placa falsa en un pseudoterminal: los trozos,
# una respuesta perdida, la final perdida, games.list, games.delete y history.read; y que el
# JSON canónico que manda da la huella del firmware.
python3 pruebas/prueba_herramientas_usb.py

# enviar_scroll.py (0.78.0): su PackBits da los mismos vectores que app/scrolls (prueba_scrolls) y
# los de la conversación 08 (sin placa ni Pillow).
python3 -B herramientas/scrolls/enviar_scroll.py --comprobar

# El Validador de los esquemas (comprobar_protocolo.py): lo que acepta y lo que rechaza.
python3 pruebas/prueba_validador.py

# leer_partidas.py (paso 60.5) lee sin errores el historial de ejemplo del protocolo
# (protocolo/datos/partida_1.jsonl, formato 4, el que escribe prueba_historial).
python3 herramientas/partidas/leer_partidas.py --ver protocolo/datos/partida_1.jsonl > /dev/null
echo "leer_partidas: 0 fallos"

# Las vistas no tienen colores propios: todos salen de ui/tema y pasan a LVGL con
# vista_color() (ui/vista_color.h, la única que llama a lv_color_hex() y por eso no se
# mira). Falla si un vista_*.cpp o vista_*.h escribe un color 0xRRGGBB o crea uno con
# lv_color_hex(), lv_color_white(), lv_color_black(), lv_color_make() o lv_palette_*().
# Los comentarios (líneas que empiezan por //) no cuentan.
colores_sueltos=$(grep -nE '0x[0-9A-Fa-f]{6}\b|lv_color_(hex|hex3|white|black|make)\(|lv_palette_' \
  $(ls firmware/orbe/src/ui/vista_*.cpp firmware/orbe/src/ui/vista_*.h |
    grep -v '/vista_color\.h$') |
  grep -vE '^[^:]+:[0-9]+:[[:space:]]*//' || true)
if [ -n "$colores_sueltos" ]; then
  echo "colores_vistas: colores fuera de ui/tema (usar vista_color() con uno del Tema):"
  echo "$colores_sueltos"
  exit 1
fi
echo "colores_vistas: 0 fallos"

# Las macros de prueba en la placa se quedan a 0 en los commits: medir el refresco
# (LVGL_PUERTO_MEDIR_REFRESCO), escribir cada toque (LVGL_PUERTO_LOG_TACTIL) y la
# inactividad con tiempos cortos (INACTIVIDAD_PRUEBA_RAPIDA). Falla si alguna vale otra
# cosa. También el sueño con tiempos cortos (SUENO_PRUEBA_RAPIDA, en ui/sueno.h) y el BLE
# (ENLACE_BLE_PRUEBA_RAPIDA, en app/enlace_ble.h).
macros_puestas=$(grep -nE '^#define (LVGL_PUERTO_MEDIR_REFRESCO|LVGL_PUERTO_LOG_TACTIL|PANTALLA_P4_PATRON|INACTIVIDAD_PRUEBA_RAPIDA|SUENO_PRUEBA_RAPIDA|ENLACE_BLE_PRUEBA_RAPIDA) +[^0 ]' \
  firmware/orbe/orbe.ino firmware/orbe/src/hw/lvgl_puerto.cpp firmware/orbe/src/hw/p4/pantalla.c \
  firmware/orbe/src/ui/sueno.h firmware/orbe/src/app/enlace_ble.h || true)
if [ -n "$macros_puestas" ]; then
  echo "macros_prueba: macros de prueba distintas de 0 (dejarlas a 0 antes de commitear):"
  echo "$macros_puestas"
  exit 1
fi
echo "macros_prueba: 0 fallos"

# Paso 76: por el USB solo va el protocolo. Ni el .ino ni src/ escriben texto suelto en el Serial
# (Serial.print/println/printf): las líneas de depuración pasan por app/log (log_info…), y salen
# como log.event tras log.start. Lo único que se queda es leer, write() del protocolo y la
# configuración del puerto.
serial_suelto=$(grep -rnE 'Serial\.(print|println|printf)\(' firmware/orbe/orbe.ino firmware/orbe/src \
    --include='*.ino' --include='*.cpp' --include='*.h' --include='*.c' |
  grep -v '/terceros/' | grep -vE '^[^:]+:[0-9]+:[[:space:]]*//' || true)
if [ -n "$serial_suelto" ]; then
  echo "serial_suelto: texto suelto por el Serial (usar log_info/log_warn/log_error de app/log.h):"
  echo "$serial_suelto"
  exit 1
fi
echo "serial_suelto: 0 fallos"

# Paso 82.1: DISPOSITIVO › VIBRACIÓN solo funciona si todo lo que vibra pasa por vibrar() del .ino,
# que mira el ajuste. Fuera de ella nadie llama a haptica_clic/doble/larga (salvo su propio módulo,
# hw/haptica y hw/<placa>/haptica.cpp). haptica_alerta(), la batería crítica, es la excepción: vibra
# siempre. Se buscan las llamadas (con su paréntesis) que no son comentarios y se quitan las líneas
# del cuerpo de vibrar() (desde "static void vibrar(" hasta la primera "}" de la columna 0).
cuerpo_vibrar=$(awk '/^static void vibrar\(/{dentro=1} dentro{print NR} dentro && /^}/{exit}' \
    firmware/orbe/orbe.ino | paste -sd'|' -)
if [ -z "$cuerpo_vibrar" ]; then
  echo "vibrar_suelto: no encuentro vibrar() en orbe.ino"
  exit 1
fi
vibrar_suelto=$(grep -rnE 'haptica_(clic|doble|larga)\(' firmware/orbe/orbe.ino firmware/orbe/src \
    --include='*.ino' --include='*.cpp' --include='*.h' --include='*.c' |
  grep -vE '^firmware/orbe/src/hw/(haptica\.h|[a-z0-9]+/haptica\.cpp):' |
  grep -vE '^[^:]+:[0-9]+:[[:space:]]*//' |
  grep -vE "^firmware/orbe/orbe\.ino:($cuerpo_vibrar):" || true)
if [ -n "$vibrar_suelto" ]; then
  echo "vibrar_suelto: vibración fuera de vibrar() (no respetaría DISPOSITIVO › VIBRACIÓN):"
  echo "$vibrar_suelto"
  exit 1
fi
echo "vibrar_suelto: 0 fallos"

# 0.83.0: las fuentes de imprimir (montserrat_imp_*) solo escriben en el papel: nada de la pantalla
# las pinta. Su nombre solo sale de su módulo (ui/vista_fuentes_impresion), de sus .c y, en el PC,
# de pruebas/medida_fuente.h.
imp_suelta=$(grep -rnE 'montserrat_imp_' firmware/orbe/orbe.ino firmware/orbe/src \
    --include='*.ino' --include='*.cpp' --include='*.h' --include='*.c' |
  grep -v '/terceros/montserrat/montserrat_imp_' |
  grep -vE '^firmware/orbe/src/ui/vista_fuentes_impresion\.(h|cpp):' |
  grep -vE '^[^:]+:[0-9]+:[[:space:]]*//' || true)
if [ -n "$imp_suelta" ]; then
  echo "imp_suelta: una fuente de imprimir fuera de ui/vista_fuentes_impresion:"
  echo "$imp_suelta"
  exit 1
fi
echo "imp_suelta: 0 fallos"

# Dos placas (plan_placa_p4, P2): Arduino compila todo src/, así que cada .c/.cpp de la carpeta de
# una placa (hw/s3/…) va entero dentro de su #if PLACA_<PLACA>. Solo se libran los que no dependen de
# nada y se prueban en el PC (tactil_datos.cpp, cst9217_datos.cpp).
fallos_placa=""
for f in firmware/orbe/src/hw/*/*.c firmware/orbe/src/hw/*/*.cpp; do
  [ -e "$f" ] || continue
  case "$f" in */tactil_datos.cpp|*/cst9217_datos.cpp) continue;; esac
  carpeta=$(basename "$(dirname "$f")")
  marca="PLACA_$(echo "$carpeta" | tr '[:lower:]' '[:upper:]')"
  grep -q "^#if $marca\b" "$f" || fallos_placa+="$f: sin #if $marca"$'\n'
done
if [ -n "$fallos_placa" ]; then
  echo "placa_guardada:"
  printf '%s' "$fallos_placa"
  exit 1
fi
echo "placa_guardada: 0 fallos"

# Paso 77: la pila BLE solo se toca en hw/ble.cpp y hw/ble_central.cpp (el periférico y el central,
# Scrolls fase 2): ni BLEDevice.h, ni host/ble_*, ni NimBLE en ningún otro fichero del firmware.
ble_suelto=$(grep -rnE '#include *[<"](BLE[A-Za-z]*\.h|host/ble_|nimble/|esp_bt|NimBLE)' \
    firmware/orbe/orbe.ino firmware/orbe/src --include='*.ino' --include='*.cpp' --include='*.h' \
    --include='*.c' | grep -v '/terceros/' | grep -vE 'src/hw/ble(_central)?\.cpp:' || true)
if [ -n "$ble_suelto" ]; then
  echo "ble_suelto: la pila BLE se usa fuera de hw/ble.cpp y hw/ble_central.cpp:"
  echo "$ble_suelto"
  exit 1
fi
echo "ble_suelto: 0 fallos"

# Scrolls fase 2: el central no usa el cliente del core (BLEClient). Su connect() pide el MTU en el
# CONNECT y, si el aparato ya lo pidió, da EALREADY y deja una conexión viva sin registrar
# (fantasma); además ignora el plazo (30 s). hw/ble_central va con NimBLE directo, sin bloquear.
cliente_core=$(grep -rnE 'BLEClient|createClient' firmware/orbe/orbe.ino firmware/orbe/src \
    --include='*.ino' --include='*.cpp' --include='*.h' --include='*.c' |
  grep -v '/terceros/' | grep -vE '^[^:]+:[0-9]+:[[:space:]]*//' || true)
if [ -n "$cliente_core" ]; then
  echo "cliente_core: BLEClient del core (usar hw/ble_central, NimBLE directo):"
  echo "$cliente_core"
  exit 1
fi
echo "cliente_core: 0 fallos"

# Tabla de particiones (paso 47.1): los dos sketches usan PartitionScheme=custom con un
# partitions.csv igual, nvs y otadata no se mueven nunca (los ajustes y la partida viven
# ahí) y, si el core está instalado, las filas son las de su default_16MB.csv.
filas_tabla() { grep -vE '^[[:space:]]*(#|$)' "$1" | tr -d ' \t'; }
fallos_tabla=""
for s in firmware/orbe herramientas/diagnostico; do
  grep -q 'PartitionScheme=custom' "$s/sketch.yaml" || fallos_tabla+="$s/sketch.yaml sin PartitionScheme=custom"$'\n'
done
[ "$(filas_tabla firmware/orbe/partitions.csv)" = "$(filas_tabla herramientas/diagnostico/partitions.csv)" ] \
  || fallos_tabla+="las dos partitions.csv no son iguales"$'\n'
filas_tabla firmware/orbe/partitions.csv | grep -qx 'nvs,data,nvs,0x9000,0x5000,' \
  || fallos_tabla+="nvs ya no está en 0x9000/0x5000"$'\n'
filas_tabla firmware/orbe/partitions.csv | grep -qx 'otadata,data,ota,0xe000,0x2000,' \
  || fallos_tabla+="otadata ya no está en 0xe000/0x2000"$'\n'
tabla_core=$(ls ~/.arduino15/internal/esp32_esp32_3.3.12_*/tools/partitions/default_16MB.csv 2>/dev/null | head -n 1 || true)
if [ -n "$tabla_core" ] && [ "$(filas_tabla firmware/orbe/partitions.csv)" != "$(filas_tabla "$tabla_core")" ]; then
  fallos_tabla+="partitions.csv no es igual que $tabla_core"$'\n'
fi
if [ -n "$fallos_tabla" ]; then
  echo "tabla_particiones:"
  printf '%s' "$fallos_tabla"
  exit 1
fi
echo "tabla_particiones: 0 fallos${tabla_core:+ (igual que default_16MB.csv del core)}"

# El protocolo (paso 66): las conversaciones de referencia y los historiales de ejemplo
# cumplen protocolo/esquema.json y JSON-RPC (docs/protocol.md).
python3 herramientas/protocolo/comprobar_protocolo.py
