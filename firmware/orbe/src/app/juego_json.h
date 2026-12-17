// juego_json.h — Lee la definición de un juego desde su JSON (paso 48.2), en la placa:
// el formato de juegos/<idioma>/<id>.json (juegos/esquema.json). Desde el paso 48.5 es la única forma
// de tener un juego: la placa lee el suyo de LittleFS al arrancar.
// Aquí solo se comprueba la forma, como forma.js del editor de la web:
// que sea JSON estricto, las claves (las que faltan, las desconocidas y las repetidas),
// los tipos, los nombres de los enums, los enteros (que quepan en un int; 1.0 no es un
// entero) y los caracteres de las cadenas (UTF-8 válido, sin caracteres de control).
// El primer fallo da un único veredicto, ErrorForma, con dónde está. Si los valores tienen
// sentido lo decide después juego_validar (app/juego_validar).
// También calcula la huella (DefinicionJuego::huella): el CRC32 del JSON canónico, la
// misma de enviar_juego.py y de la web, recorriendo el documento sin copiarlo.
// El JSON lo lee ArduinoJson (app/json.h) en un documento que vive solo dentro de
// juego_leer_json() (en el montón: en la placa, en la PSRAM si es grande). Lo que queda
// es la definición, con sus cadenas copiadas en JuegoCargado::textos.
// No depende de Arduino: se prueba en el PC (pruebas/prueba_juego_json.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "juego.h"

// Qué falla de la forma.
enum class MotivoForma : uint8_t {
  Ninguno,      // vale
  Tamano,       // vacío o más de JUEGO_JSON_MAX bytes
  Sintaxis,     // no es JSON estricto (o algo detrás del documento, o demasiado anidado)
  Memoria,      // no hay memoria para leerlo
  Objeto,       // tiene que ser un objeto ({…})
  Lista,        // tiene que ser una lista ([…])
  Cuantos,      // demasiados (o ningún) elementos: contadores, efectos, presets, valores
  Falta,        // falta una clave obligatoria
  Desconocida,  // una clave que no es de las conocidas
  Repetida,     // una clave repetida en el mismo objeto
  Entero,       // tiene que ser un entero que quepa en un int
  Cadena,       // tiene que ser una cadena
  Booleano,     // tiene que ser true o false
  Valor,        // tiene que ser un entero o true/false (el valor de un preset)
  Enum,         // no es uno de los nombres conocidos
  Caracter,     // una cadena con UTF-8 roto o un carácter de control (también \u0000)
};

// Bytes de ErrorForma::ruta, con su '\0'. Una más larga se corta.
constexpr size_t JUEGO_JSON_RUTA_MAX = 64;

// El veredicto de la forma: Ninguno si vale; si no, el motivo y dónde, como en forma.js
// de la web: "counters[1].range.min", "presets.commander.life", "game"… (vacía:
// el documento entero).
struct ErrorForma {
  MotivoForma motivo = MotivoForma::Ninguno;
  char ruta[JUEGO_JSON_RUTA_MAX] = {};

  bool vale() const { return motivo == MotivoForma::Ninguno; }
};

// Una definición leída de un JSON, con sus cadenas: los const char * de def apuntan
// dentro de textos. Por eso no se copia (las copias apuntarían a las cadenas de la
// otra). Ocupa algo más de JUEGO_JSON_MAX: estática o en el montón, nunca en la pila.
struct JuegoCargado {
  DefinicionJuego def;
  char textos[JUEGO_JSON_MAX];
  size_t usados = 0;   // bytes de textos ocupados

  JuegoCargado() = default;
  JuegoCargado(const JuegoCargado &) = delete;
  JuegoCargado &operator=(const JuegoCargado &) = delete;
};

// Lee los n bytes de json (no hace falta el '\0') en out. Si la forma vale, out.def es la
// definición, con su huella, lista para juego_validar; si no, el error dice dónde y out
// queda a medias (no se usa).
ErrorForma juego_leer_json(const char *json, size_t n, JuegoCargado &out);

// El motivo, para el Serial ("falta la clave"…): en español, ASCII, nunca nullptr.
const char *forma_motivo_texto(MotivoForma m);
