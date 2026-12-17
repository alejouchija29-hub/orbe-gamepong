// juego_validar.h — Si una definición de juego (app/juego.h) tiene sentido y cabe en el
// firmware (paso 37). Es la validación de verdad: juego_leer_json (app/juego_json) solo
// mira la forma del JSON. Lo de la pantalla (si el
// icono y el tono existen) lo mira aspecto_validar (ui/aspecto_contador), porque app/ no
// sabe de pantallas.
// No depende de Arduino ni de ESP-IDF: así se puede probar en el PC (pruebas/).

#pragma once

#include "juego.h"

// Cada regla que se comprueba, en el orden en que se mira (la primera que falla es la que
// se devuelve).
enum class ReglaJuego : unsigned char {
  Ninguna,              // vale
  IdVacio,              // el id del juego, vacío
  IdForma,              // el id del juego, con algo fuera de [a-z0-9_] o de más de
                        // JUEGO_ID_MAX bytes (es el nombre de su fichero, paso 48.3)
  NombreJuego,          // el nombre del juego, vacío, de más de JUEGO_NOMBRE_MAX bytes o
                        // fuera de ASCII 0x20-0x5F
  Jugadores,            // fuera de [JUGADORES_MIN, JUGADORES_MAX] o de serie fuera de min..max
  NumContadores,        // ninguno o más de CONTADORES_MAX
  IdContador,           // vacío, repetido, "players" o "name" (las claves de los modos)
  Principal,            // no hay exactamente uno
  PrincipalRaro,        // el principal por rival, activable o con efecto
  Texto,                // nombre o etiqueta de la mesa vacío, largo o fuera de ASCII 0x20-0x5F
                        // (también nombre_uno, si lo hay)
  IconoTono,            // icono o tono vacío
  Rango,                // min > max, inicio fuera, o fuera de [JUEGO_VALOR_MIN,
                        // JUEGO_VALOR_MAX] (3 caracteres; también cabe en 2 bytes)
  PasoRueda,            // < 1 o mayor que el rango
  Letal,                // el umbral fuera del rango
  InicioLetal,          // empezar ya perdido
  Meta,                 // el valor de la meta ("winning", paso 49) fuera del rango
  InicioMeta,           // empezar ya ganado (el inicio en la meta)
  MetaRara,             // meta y letal en el mismo contador, o meta en uno por rival
  AjusteInicio,         // rango fuera del contador, paso < 1, de serie fuera o != inicio,
                        // o algún valor letal o en la meta
  AjusteActivable,      // de serie distinto de 0 y 1 (desde el paso 70.1, también el de un
                        // marcador, o un marcador con un ajuste que no es Activable)
  Efecto,               // el contador no existe, es él mismo, es por rival o tiene efecto
  SubirMalo,            // subir_es_malo con letal o con meta: ya lo deciden ellos
  Atribuible,           // atribuible y por rival a la vez: el por rival ya lo es (paso 68)
  FinGanar,             // algún contador con meta sin "end.win", o "end.win" sin ninguna
                        // meta (paso 49)
  NumPresets,           // más de PRESETS_MAX
  IdPreset,             // vacío o repetido
  NombrePreset,         // el nombre de un modo (paso 65): vacío, de más de JUEGO_NOMBRE_MAX
                        // bytes, fuera de ASCII 0x20-0x5F o repetido
  PresetJugadores,      // fuera de los jugadores del juego
  PresetValor,          // contador desconocido, sin ajuste, repetido o valor fuera de rango
                        // (paso 70.1: o un marcador sin ajuste, repetido o con un valor que no
                        // es 0/1)
  PresetIncompleto,     // le falta algún contador con ajuste (los marcadores, no: un modo que
                        // no nombra uno no lo cambia)
  // Los marcadores (paso 70, formato 6), al final del enum: el número de cada regla viaja
  // por el protocolo como nombre, pero la web porta el enum en este orden.
  NumMarcadores,        // más de MARCADORES_MAX
  HuecosRadial,         // contadores + marcadores > JUEGO_RADIAL_HUECOS: el radial lleva un
                        // atajo por cada uno, y con los 4 de siempre no caben más de 12
  IdMarcador,           // vacío, repetido o igual que el de un contador
  TextoMarcador,        // su nombre o el de un valor: como un texto de contador
  AspectoMarcador,      // icono o tono vacío (en un estado, los de cada valor)
  ValoresEstado,        // un estado sin valores o con más de MARCADOR_VALORES_MAX (o valores
                        // en algo que no es un estado)
  SumaMarcador,         // "adds" en algo que no es una marca, a un contador que no existe o
                        // es por rival, con valor < 1, o el inicio más todo lo que suman las
                        // marcas a ese contador por encima de su máximo
  // El orden común (paso 70.1, formato 7), la última: mira a los contadores y a los marcadores.
  OrdenIds,             // "order" sin algún contador o marcador, con alguno repetido, con un id
                        // que no es de nadie, o sin el contador principal el primero
  // El formato (paso 76), la última del enum pero LA PRIMERA que se mira (juego_validar): el
  // juego pide un formato mayor que el de esta placa (ORBE_FORMATO); lo demás de la definición
  // no se ha leído.
  Formato,
};

// Cuántos contadores y marcadores puede tener un juego entre los dos (paso 70): el radial es
// un solo anillo con un icono por contador y por marcador y, además, PASAR, DADO, AL AZAR y
// MENÚ (ui/radial). 8 + 4 = 12 iconos, a 30°: lo más apretado que se ha probado (prueba_radial
// mide la separación de los discos de la marca).
constexpr int JUEGO_RADIAL_HUECOS = 8;

// Qué falla y dónde: contador, preset y marcador (paso 70), el índice del que falla (-1 si no
// va con uno).
struct ErrorJuego {
  ReglaJuego regla = ReglaJuego::Ninguna;
  int contador = -1;
  int preset = -1;
  int marcador = -1;

  bool vale() const { return regla == ReglaJuego::Ninguna; }
};

// Comprueba todas las reglas de def y devuelve la primera que falla (Ninguna si vale).
ErrorJuego juego_validar(const DefinicionJuego &def);

// El nombre de la regla, para el Serial ("contador principal"…): ASCII, nunca nullptr.
const char *juego_regla_texto(ReglaJuego r);

// El código de la regla ("PresetIncomplete"), una palabra sin espacios y en inglés (paso 66: lo
// que viaja por el protocolo, docs/protocol.md; el enum sigue en castellano): "rule" en el
// error de games.chunk y "error" en games.list. Nunca nullptr ("?" si no es ninguna).
const char *juego_regla_nombre(ReglaJuego r);
