// json.h — ArduinoJson (src/terceros/arduinojson, 7.4.3) tal y como lo usa Orbe (paso
// 48.2). Es el único sitio que la incluye: así sus opciones son las mismas en la placa y
// en el PC.
// Sin nada de Arduino (ni String, ni Stream, ni Print, ni PROGMEM): app/ no depende de
// Arduino. Tampoco std::string ni los flujos de la biblioteca estándar: se lee de un
// búfer con un lector propio (app/juego_json.cpp).
// Sin comentarios en el JSON, ni NaN ni Infinity (lo de serie, pero se deja escrito).
// Ojo: ArduinoJson es tolerante (acepta claves sin comillas, comillas simples, "+1",
// "01", algo detrás del documento, y una clave repetida se queda con el último valor).
// Quien necesite JSON estricto lo comprueba aparte, como app/juego_json.

#pragma once

#define ARDUINOJSON_ENABLE_ARDUINO_STRING 0
#define ARDUINOJSON_ENABLE_ARDUINO_STREAM 0
#define ARDUINOJSON_ENABLE_ARDUINO_PRINT 0
#define ARDUINOJSON_ENABLE_PROGMEM 0
#define ARDUINOJSON_ENABLE_STD_STRING 0
#define ARDUINOJSON_ENABLE_STD_STREAM 0
#define ARDUINOJSON_ENABLE_STRING_VIEW 0
#define ARDUINOJSON_ENABLE_COMMENTS 0
#define ARDUINOJSON_ENABLE_NAN 0
#define ARDUINOJSON_ENABLE_INFINITY 0
// Los \uXXXX se pasan a UTF-8 (lo de serie).
#define ARDUINOJSON_DECODE_UNICODE 1

// Con -O1 (SANEAR=1 pruebas/ejecutar.sh), GCC avisa de un "may be used uninitialized"
// dentro de ArduinoJson (CollectionIterator, al buscar una clave) que no lo es: el
// iterador vacío no lee nextId_. Se calla solo en su cabecera, que no se modifica.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#include "../terceros/arduinojson/ArduinoJson.h"
#pragma GCC diagnostic pop
