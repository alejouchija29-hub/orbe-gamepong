// version.h — La versión del firmware, en un único sitio.
// La leen el saludo del Serial (orbe.ino), orbe.version (app/protocolo), la página VERSIÓN
// de DISPOSITIVO (ui/pagina_menu, paso 60.1) y, desde la web,
// el script que publica el firmware para el instalador (webs/orbe, publicar_firmware.py),
// que la busca aquí con la forma exacta de la línea de abajo.
// Forma: MAYOR.PASO.ARREGLO (paso 47). Mientras el proyecto no sea público, MAYOR es 0 y
// PASO es el último paso de desarrollo que trae el firmware (CHANGELOG.md); ARREGLO
// cuenta las correcciones dentro de ese paso y vuelve a 0 al empezar otro. Subirla antes
// de publicar una versión nueva: el instalador reconoce cada versión por sus bytes, pero
// la que dice la placa sale de aquí.
// Sin dependencias: se incluye igual en el firmware y en las pruebas del PC.

#pragma once

#define ORBE_VERSION "0.85.0"

// Las versiones que dice orbe.version (docs/protocol.md, «Versions»): cada una sube
// cuando cambia algo que rompería a quien habla con la placa (añadir no la sube). Son
// cadenas con un número para que publicar_firmware.py (webs/orbe) las encuentre con un
// patrón fijo; el protocolo las escribe como números.

// El protocolo del USB (paso 48.12). La 3 (paso 66): JSON-RPC 2.0 (app/protocolo), sin
// compatibilidad con las órdenes de texto de la 1 y la 2 (ORBE?, JUEGOS?…).
#define ORBE_PROTOCOLO "3"

// El formato de los juegos en JSON (paso 49; juegos/esquema.json): qué
// claves entiende la placa al recibir uno; una placa vieja rechaza las que no conoce. La 2
// añade la meta (winning y end.win); la 3 (paso 63), los textos como cadenas y no
// {"es": …, "en": …}; la 4 (paso 65), el "name" obligatorio de cada modo y "turns"; la 5 (paso
// 68), "attributable" en los contadores; la 6 (paso 70), los marcadores ("markers"); la 7 (paso
// 70.1), el "setting" de un marcador, los marcadores en los modos y el orden común ("order"); la 8
// (paso 76), el "format" obligatorio: el formato mínimo que necesita ese juego (la placa lo rechaza,
// con su número, si es mayor que este; ReglaJuego::Formato); la 9 (paso 85.2, 0.85.0), los juegos de
// 1 jugador ("players" con mínimo 1).
#define ORBE_FORMATO "9"

// El de los ficheros de las partidas (HISTORIAL_FORMATO de app/historial.h, que
// prueba_protocolo compara). La 3 (paso 66): los nombres en inglés y las claves del protocolo.
// La 4 (paso 68): quién lo hace ("o", y "by":"turn" si se deduce del turno) también en los
// contadores atribuibles, en los efectos y en quién cae.
#define ORBE_HISTORIAL "4"

// El del directo (paso 66): la forma del "state" y de los eventos que solo van en directo. La 2
// (paso 67): el "t" del turno del "state" es cuándo empezó el turno (en la 1 era el reloj de la
// partida) y el "state" lleva el reloj ("t") y el fin ("end"). La 3 (paso 68): "sel" lleva el
// atacante ("o" y "by") en un contador atribuible, y los contadores del "state", "attributable".
// Desde la 0.68.1, los contadores del "state" llevan además "icon" y "tone" (añadir no la sube).
// La 4 (paso 74.8): el "v" del "dice" es el total de la tirada (con varios dados, hasta 80), y con
// 2 o más dados el evento lleva además "rolls", el de cada uno.
#define ORBE_DIRECTO "4"

// Hasta qué versión hacia atrás conserva ESTA versión la partida a medias (paso 76): la más
// antigua del firmware cuya partida guardada se sigue leyendo al actualizar a esta. La publica
// publicar_firmware.py en el manifiesto y el instalador de la web la compara con la versión que
// dice la placa para avisar «Esta versión no conserva la partida a medias.». Se pone a mano al valor
// de ORBE_VERSION cuando algo que se guarda con la partida deja de poder leerse (los bytes de
// "partida" sin migración: GUARDADO_VERSION; los marcadores, los nombres o los turnos); si la
// versión no cambia nada de eso, no se toca. Aparte, la partida se pierde si cambia la huella del
// juego activo (el instalador lo mira con las huellas del manifiesto).
#define ORBE_PARTIDA_DESDE "0.76.0"
