// juego_magic.h — Lo común a las pruebas que juegan a Magic (paso 37): la definición
// (juego_magic(), pruebas/juegos/es/magic.json leído con juego_leer_json, como en la placa) y los
// índices de sus contadores en ella, para escribir las pruebas igual que antes
// ({MAGIC_VIDAS} en lugar de un tipo de contador). prueba_juego comprueba que los índices
// son esos.
// Hasta el paso 48.5 juego_magic() era una tabla de C++ generada desde el JSON
// (src/juegos/magic.cpp); ahora el firmware no lleva ningún juego dentro, y las pruebas
// leen el JSON de un juego como la placa (pruebas/juego_magic.cpp; desde que los juegos viven en
// orbe_games, una copia fija en pruebas/juegos/). Desde el paso 63
// un juego está en un idioma: el de las pruebas es el Magic en español (juego_magic_en(),
// el inglés, para lo que mira los textos del otro fichero).

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "app/juego.h"
#include "app/juego_json.h"
#include "app/partida.h"

// La definición de pruebas/juegos/es/magic.json, leída la primera vez que se pide (ruta relativa a
// la raíz del repo: pruebas/ejecutar.sh ejecuta las pruebas desde ahí). Si no se puede
// leer o su forma no vale, la prueba acaba al momento con un mensaje: sin ella no prueba
// nada.
const DefinicionJuego &juego_magic();
// La de pruebas/juegos/en/magic.json, igual (paso 63): los mismos contadores, con los textos en
// inglés.
const DefinicionJuego &juego_magic_en();

// Lee el JSON de un juego de la ruta (relativa a la raíz del repo) a out, que tiene que
// vivir lo que la definición (sus cadenas están dentro): una estática. Como con
// juego_magic(), si no se puede leer o su forma no vale, la prueba acaba con un mensaje.
// Para los juegos de prueba de pruebas/juegos/ (paso 49: carrera.json, premios.json).
void juego_de_fichero(const char *ruta, JuegoCargado &out);

// Los idiomas de los juegos publicados (paso 63): una carpeta por idioma.
inline constexpr const char *JUEGOS_IDIOMAS[] = {"es", "en"};

// Dónde están los juegos publicados (viven en su repositorio, orbe_games): la carpeta de
// ORBE_JUEGOS (relativa a la raíz o absoluta; la pone su comprobar.sh) o, sin ella, ../orbe_games/official (los oficiales;
// cada juego en <idioma>/<id>/<id>.json, o suelto en <idioma>/<id>.json)
// si está al lado; si no, "" y las comprobaciones de los publicados no se hacen. Los juegos que las
// pruebas usan como datos (juego_magic(), Catan…) son otros: los de pruebas/juegos/, fijos.
std::string carpeta_juegos();

// Las rutas de los juegos publicados (<carpeta_juegos()>/<idioma>/<id>.json), por idioma (en el
// orden de JUEGOS_IDIOMAS) y, dentro, por nombre. Con idioma, solo los de esa carpeta. Vacía sin
// juegos publicados (carpeta_juegos() vacía): las pruebas que los recorren no comprueban nada.
std::vector<std::string> juegos_publicados(const char *idioma = nullptr);

// La huella de pruebas/juegos/es/magic.json (v7, paso 70.1: con sus marcadores activables; desde el paso 76, con "format": 8) y la de pruebas/juegos/en/magic.json: distintas,
// porque los textos son parte del JSON canónico.
inline constexpr uint32_t MAGIC_HUELLA = 0x53768105u;
inline constexpr uint32_t MAGIC_EN_HUELLA = 0xCCACB7B0u;
inline constexpr int MAGIC_VERSION = 7;
// La de magic.json v2 (hasta el paso 62, con los textos {"es", "en"}): la que tenía
// JUEGO_MAGIC_HUELLA en la tabla generada, y la que una placa de la 0.47 da por supuesta
// (GUARDADO_HUELLA_ANTERIOR, app/guardado.h).
inline constexpr uint32_t MAGIC_V2_HUELLA = 0x55806E33u;

inline constexpr int MAGIC_VIDAS = 0;        // "life"
inline constexpr int MAGIC_VENENO = 1;       // "poison"
inline constexpr int MAGIC_IMPUESTO = 2;     // "tax"
inline constexpr int MAGIC_COMANDANTE = 3;   // "commander" (por rival)

// Los límites de Magic, para escribir las pruebas igual que antes (el firmware ya no los
// tiene: los lee de la definición). prueba_juego comprueba que son los de magic.json.
inline constexpr int VIDAS_MIN = -99;
inline constexpr int VIDAS_MAX = 999;
inline constexpr int VENENO_MIN = 0;
inline constexpr int VENENO_LETAL = 10;
inline constexpr int VENENO_MAX = 99;
inline constexpr int IMPUESTO_MAX = 20;
inline constexpr int COMANDANTE_MIN = 0;
inline constexpr int COMANDANTE_LETAL = 21;
inline constexpr int COMANDANTE_MAX = 99;

// La definición de un contador de Magic.
inline const DefContador &magic_contador(int indice) {
  return juego_magic().contadores[indice];
}

// Las filas de FORMATO de Magic (config_fila), con los nombres de antes del paso 37.4
// (AjusteConfig). FORMATO: JUGADORES (GrupoJugadores, paso 62), CONTADORES, VISTA y TURNOS; y
// dentro de JUGADORES, CUÁNTOS (Jugadores, el número), y dentro de CONTADORES, VIDAS, VENENO,
// IMPUESTO y COMANDANTE (config_contador_fila, paso 39), que siguen valiendo para config_sumar.
namespace FilaMagic {
inline constexpr FilaFormato Jugadores{TipoFilaFormato::Jugadores};
inline constexpr FilaFormato Vidas{TipoFilaFormato::Contador, MAGIC_VIDAS};
inline constexpr FilaFormato Veneno{TipoFilaFormato::Contador, MAGIC_VENENO};
inline constexpr FilaFormato Impuesto{TipoFilaFormato::Contador, MAGIC_IMPUESTO};
inline constexpr FilaFormato Comandante{TipoFilaFormato::Contador, MAGIC_COMANDANTE};
inline constexpr FilaFormato Vista{TipoFilaFormato::Vista};
inline constexpr FilaFormato GrupoJugadores{TipoFilaFormato::GrupoJugadores};   // paso 62
inline constexpr FilaFormato Contadores{TipoFilaFormato::Contadores};
inline constexpr FilaFormato Turnos{TipoFilaFormato::Turnos};   // paso 59
inline constexpr FilaFormato Modo{TipoFilaFormato::Modo};   // paso 65
}  // namespace FilaMagic
inline constexpr int MAGIC_FORMATO_FILAS = 5;       // config_filas(juego_magic()) (62: sin COLORES; 65: con MODO)
// config_contadores(juego_magic()): 4 contadores y, desde el paso 70.1, sus 4 marcadores.
inline constexpr int MAGIC_CONTADORES_AJUSTE = 8;
// Las filas de un jugador en Magic con todo activado y 4 jugadores.
inline constexpr int MAGIC_FILAS_MAX = 6;
// Y con los de serie (Commander, el impuesto en NO).
inline constexpr int MAGIC_FILAS_SERIE = 5;

// El nombre de un contador de Magic ("VIDAS", "VENENO", "COMANDANTE").
inline const char *magic_nombre(int indice) {
  return juego_texto(juego_magic().contadores[indice].nombre);
}

// La etiqueta de la mesa (table_label) de un contador de Magic ("VIDAS").
inline const char *magic_etiqueta(int indice) {
  return juego_texto(juego_magic().contadores[indice].etiqueta_mesa);
}

// Atajos de las configuraciones de Magic más usadas en las pruebas: los modos, sin TURNOS (como
// la config de serie hasta el paso 65, que la pone con TURNOS; así las pruebas de antes no
// pasan por QUIÉN EMPIEZA). La de serie de verdad es config_de_serie(juego_magic()).
inline ConfigPartida sin_turnos(ConfigPartida c) {
  c.turnos = false;
  return c;
}
// La config de serie de cualquier juego, sin TURNOS: para las pruebas de antes del paso 65.
inline ConfigPartida serie_sin_turnos(const DefinicionJuego &d) { return sin_turnos(config_de_serie(d)); }
// La Commander de antes del paso 65: sin TURNOS y con el impuesto en NO (desde el 65, el modo
// COMMANDER y la de serie de Magic lo llevan en SÍ).
inline ConfigPartida magic_commander() {
  ConfigPartida c = sin_turnos(config_commander(juego_magic()));
  c.ajustes[MAGIC_IMPUESTO] = 0;
  return c;
}
inline ConfigPartida magic_estandar() { return sin_turnos(config_estandar(juego_magic())); }
// Paso 70.1: c con los 4 marcadores de Magic activos (de serie van en NO): para las pruebas que
// juegan con ellos.
inline ConfigPartida con_marcadores(ConfigPartida c) {
  c.marcadores = 0x0F;
  return c;
}
