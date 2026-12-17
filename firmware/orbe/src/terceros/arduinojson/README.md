# ArduinoJson 7.4.3

Biblioteca para leer y escribir JSON en C++, de Benoit Blanchon, bajo la licencia MIT (`LICENSE.txt`, en esta carpeta). Orbe la usa para leer un juego desde su JSON en la placa (`src/app/juego_json`, paso 48.2).

## Origen

- Cabecera única de la versión 7.4.3: <https://github.com/bblanchon/ArduinoJson/releases/download/v7.4.3/ArduinoJson-v7.4.3.h>, copiada como `ArduinoJson.h` sin ningún cambio (SHA-256 `ab5fbb8268b846b5f4bc5a5fee11bb2c96f7b8b846f5bef6540afb6a9cc76a5b`).
- Licencia: `LICENSE.txt` de la etiqueta `v7.4.3` de <https://github.com/bblanchon/ArduinoJson>, sin cambios (SHA-256 `4a7ee9c96b28cbf30c5bf7c2d211a0ef57179f0328e68ad7b7fa7d754b7da1a2`).

Para comprobar la copia: `sha256sum ArduinoJson.h LICENSE.txt`.

## Cómo se usa

No se incluye directamente: siempre a través de `src/app/json.h`, que fija sus opciones (sin nada de Arduino ni de `std::string`, sin comentarios, NaN ni Infinity), para que sean las mismas en la placa y en el PC. Allí se explica también qué tolera ArduinoJson que el JSON estricto no, y cómo lo resuelve `app/juego_json`.

Por qué una cabecera copiada y no la librería del gestor: así la versión va fijada en el repositorio, se compila igual con arduino-cli, con el IDE y con g++ en las pruebas, y no hay que instalar nada.

Para actualizarla: bajar la cabecera única de la nueva versión y su `LICENSE.txt`, sustituirlas, actualizar este fichero y `THIRD_PARTY.md` (versión, URL y SHA-256), y pasar `pruebas/ejecutar.sh` y `SANEAR=1 pruebas/ejecutar.sh`.
