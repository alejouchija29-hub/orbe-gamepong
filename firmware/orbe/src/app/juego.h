// juego.h — La definición de un juego (paso 37): qué contadores tiene cada jugador, sus
// rangos, cuándo hacen perder (y, desde el paso 49, ganar), cómo se ajustan en FORMATO,
// los presets y cuándo acaba la partida. Son datos, no código: se rellenan en ejecución
// desde el JSON del juego (juegos/<idioma>/<id>.json, que la placa guarda en LittleFS y lee con
// app/juego_json; hasta el paso 48.5, la de Magic era una tabla de C++ generada desde el
// JSON). Por eso todo son campos que se leen (nada de switch por contador) y nombres por
// cadena (icono y tono, que resuelve ui/aspecto_contador): app/ no sabe de pantallas.
// Si una definición vale lo dice juego_validar (app/juego_validar.h).
// No depende de Arduino ni de ESP-IDF: así se puede probar en el PC (pruebas/).

#pragma once

#include <stdint.h>

#include "version.h"

constexpr int CONTADORES_MAX = 6;   // contadores por jugador en una definición
constexpr int PRESETS_MAX = 4;      // presets por definición

// Los marcadores (paso 70, "markers", formato 6): cosas que no son un número y que se apuntan
// en la partida (el monarca de Magic, el ejército más grande de Catán). Como mucho 4 por
// juego, y cada estado (TipoMarcador::Estado), de 1 a 4 valores. Los dos topes salen de la
// pantalla: el radial lleva un atajo por marcador (contadores + marcadores <= 8, ReglaJuego::
// RadialSlots) y la fila de marcas de cada jugador, en la mesa, no tiene sitio para más.
constexpr int MARCADORES_MAX = 4;
constexpr int MARCADOR_VALORES_MAX = 4;

// Los valores que puede poner un modo (paso 70.1, formato 7): uno por contador y, desde el 70.1,
// también uno por marcador con ajuste (un marcador activable, como VENENO). Con el número escrito
// (y su static_assert): la web lee las constantes de aquí con un patrón que solo entiende cifras.
constexpr int PRESET_VALORES_MAX = 10;
static_assert(PRESET_VALORES_MAX == CONTADORES_MAX + MARCADORES_MAX, "uno por contador y marcador");

// El orden común de contadores y marcadores (paso 70.1, "order"): cuántos puede nombrar.
constexpr int JUEGO_ORDEN_MAX = 10;
static_assert(JUEGO_ORDEN_MAX == CONTADORES_MAX + MARCADORES_MAX, "todos los contadores y marcadores");

// Los valores que puede tener un contador (su rango, DefContador::minimo y maximo): los
// que caben en 3 caracteres, como los pinta la partida (la celda, la mesa y sus imágenes
// de MESA, POSE_MESA_CIFRAS).
constexpr int JUEGO_VALOR_MIN = -99;
constexpr int JUEGO_VALOR_MAX = 999;

// Bytes que puede ocupar un texto de contador, sin el '\0' ("COMANDANTE", 10). Con 12,
// el rótulo de la partida, nombre + " J4", cabe en FORMATO_ROTULO_TAM (16).
constexpr int JUEGO_TEXTO_MAX = 12;

// Bytes que puede ocupar el id de un juego, sin el '\0' (paso 48.3). Solo [a-z0-9_]: es
// también el nombre de su fichero en la placa (/juegos/<id>.json), y una palabra sin
// espacios en las líneas del Serial ("BORRAR <id>").
constexpr int JUEGO_ID_MAX = 15;

// Bytes que puede ocupar el nombre de un juego, sin el '\0' (paso 48.3), todos de 0x20 a
// 0x5F (como los textos de contador). Se pintará en la Montserrat 24, centrado en los 280
// px de una página del menú (ui/pagina_menu.h): la letra más ancha es la 'W', 27 px, y 28
// con el kerning más desfavorable ("W*"), así que 10 caben siempre (10 × 28 = 280) y 11
// "W" ya no (297). prueba_juego_validar lo mide con las tablas de la fuente.
constexpr int JUEGO_NOMBRE_MAX = 10;

// Bytes que puede ocupar el JSON de un juego cargado en la placa (paso 48;
// app/juego_json). magic.json ocupa unos 2,2 KB. Es también el sitio para las cadenas
// de la definición leída (JuegoCargado::textos): cada una sale de una cadena distinta
// del JSON, que con sus comillas ocupa más que la copia con su '\0', así que caben siempre.
constexpr int JUEGO_JSON_MAX = 8192;

// Un texto del juego (paso 63): uno solo, en el idioma en que se escribió el juego. Hasta
// el paso 62 había uno por idioma ({"es": …, "en": …} en el JSON), herencia de cuando el
// juego estaba en el código; pero quien diseña un juego lo escribe en su idioma, y la
// placa solo traduce su interfaz (los rótulos de ui/textos), no los nombres del juego.
// nullptr: no lo hay (solo en los textos opcionales, como DefContador::nombre_uno).
struct TextoJuego {
  const char *t = nullptr;
};

// Cuándo un contador hace perder a su jugador ("lethal") y, desde el paso 49, cuándo lo
// hace ganar ("winning", DefContador::gana): los dos van de un valor hacia un lado.
enum class CuandoLetal : uint8_t {
  Nunca,         // nunca (sin "lethal" en el JSON)
  IgualOMenos,   // valor <= umbral ("at_or_below": las vidas, 0 o menos)
  IgualOMas,     // valor >= umbral ("at_or_above": veneno 10, comandante 21)
};

// Cómo se llena su medidor (el anillo, en todas las vistas): de inicio al umbral.
enum class Medidor : uint8_t {
  SeVacia,   // "drains": lleno al empezar, vacío al llegar a letal (las vidas)
  SeLlena,   // "fills": vacío al empezar, lleno al llegar a letal (veneno, comandante)
};

// Qué se puede cambiar del contador en FORMATO (una página por contador que lo tenga).
enum class TipoAjuste : uint8_t {
  Ninguno,     // nada: el contador va siempre, con su inicio
  Inicio,      // "start": el valor con que empieza (las VIDAS de FORMATO)
  Activable,   // "toggle": SÍ/NO, si se juega con él (VENENO, COMANDANTE)
};

// Qué pasa en otro contador al cambiar este.
enum class TipoEfecto : uint8_t {
  Ninguno,
  RestarDe,   // "subtract_from": lo que cambia este, en contra en el otro (el daño de
              // comandante también resta vidas; al bajarlo, las devuelve)
};

// Cuándo pierde un jugador y cuándo acaba la partida ("end" del JSON).
enum class FinPerder : uint8_t {
  CualquierLetal,   // "any_counter_lethal": con cualquier contador letal
};
enum class FinAcabar : uint8_t {
  UnoEnPie,   // "one_left_standing": cuando queda uno en pie (o ninguno)
};
// Cuándo gana un jugador antes de que acabe así ("end.win", paso 49): ganar acaba la
// partida al instante.
// Los turnos del juego (paso 65, "turns", formato 4): cómo viene TURNOS en FORMATO.
enum class TurnosJuego : uint8_t {
  Activados,      // sin "turns" o "on": TURNOS en SÍ de serie (se puede cambiar en FORMATO)
  Desactivados,   // "off": TURNOS en NO de serie (se puede cambiar)
  Ninguno,        // "none": el juego no tiene turnos; FORMATO no enseña TURNOS
};

enum class FinGanar : uint8_t {
  Nunca,                  // sin "win" en el JSON: solo se gana quedando en pie
  CualquierMeta,          // "any_counter_winning": con cualquier contador en su meta
};

struct AjusteContador {
  TipoAjuste tipo = TipoAjuste::Ninguno;
  // Con Inicio: el rango, el paso de la rueda y el de serie. Con Activable, de_serie es
  // 1 (SÍ) o 0 (NO) y el resto no cuenta.
  int minimo = 0;
  int maximo = 0;
  int paso = 1;
  int de_serie = 0;
};

struct EfectoContador {
  TipoEfecto tipo = TipoEfecto::Ninguno;
  const char *contador = nullptr;   // el id del contador al que afecta
};

struct DefContador {
  const char *id = nullptr;   // "life", "poison"… (único en la definición)
  bool principal = false;     // el de las vidas: siempre activo, el del resumen y la mesa
  TextoJuego nombre;          // "VIDAS": la página de FORMATO y el rótulo de la partida
  TextoJuego nombre_uno;      // "VIDA": el singular del resumen (opcional)
  TextoJuego etiqueta_mesa;   // "VIDAS": el de la mesa y la lista (Montserrat 14)
  const char *icono = nullptr;   // por nombre ("heart"): lo resuelve ui/aspecto_contador
  const char *tono = nullptr;    // por nombre ("neutral"): ídem
  bool por_rival = false;     // una casilla por rival (el daño de comandante)
  // Paso 68 ("attributable", formato 5): cada cambio puede llevar quién lo hace (el atacante:
  // el arrastre, el que juega o nadie; ui/navegacion y GestorPantallas::atacante()). Uno por
  // rival ya lo lleva siempre (su fila es el rival), así que no se le pone (ReglaJuego::Atribuible).
  bool atribuible = false;
  int minimo = 0;             // el rango del valor
  int maximo = 0;
  int inicio = 0;             // con qué empieza (con ajuste Inicio, el de serie del ajuste)
  int paso_rueda = 1;         // cuánto suma cada paso de la rueda
  CuandoLetal letal = CuandoLetal::Nunca;
  int umbral = 0;             // el valor letal (con letal != Nunca)
  // La meta (paso 49, "winning"): llegar a ella hace ganar (lore 20, premios 0, PV 10).
  // Fija: no se ajusta en FORMATO. Nunca: sin meta.
  CuandoLetal gana = CuandoLetal::Nunca;
  int meta = 0;               // el valor de la meta (con gana != Nunca)
  Medidor medidor = Medidor::SeVacia;
  bool subir_es_malo = false; // sin letal ni meta: la cápsula, roja al subir
                              // ("rising_is_bad")
  EfectoContador efecto;      // uno como mucho
  AjusteContador ajuste;      // uno como mucho
};

// El valor de un ajuste en un preset: el inicio (Inicio) o 1/0 (Activable). Desde el paso 70.1
// puede ser también de un marcador con ajuste (siempre Activable, 1/0).
struct ValorPreset {
  const char *contador = nullptr;   // el id del contador (o del marcador, paso 70.1)
  int valor = 0;
};

// Un modo (paso 65; hasta entonces, «preset» sin nombre): una configuración con id
// ("commander", "standard") y nombre ("ESTANDAR", el que sale en FORMATO › MODO, en el idioma
// del juego): cuántos jugadores y el valor de cada contador que tiene ajuste. Desde el paso
// 70.1, también el de los marcadores con ajuste que quiera: un marcador que el modo no nombra no
// lo cambia (y no cuenta para saber en qué modo se está, config_modo).
struct PresetJuego {
  const char *id = nullptr;
  TextoJuego nombre;   // "name" (formato 4): de 1 a JUEGO_NOMBRE_MAX bytes de 0x20 a 0x5F
  int jugadores = 0;
  ValorPreset valores[PRESET_VALORES_MAX] = {};
  int n_valores = 0;
};

// Los tres tipos de marcador (paso 70; "type" en el JSON).
enum class TipoMarcador : uint8_t {
  Marca,    // "holder": la tiene un jugador o nadie, y pasa de mano (el monarca, el ejército)
  Estado,   // "state": de toda la partida, con valores en ciclo: nada -> 1 -> 2 -> 1… (día
            // y noche)
  SiNo,     // "flag": sí o no por jugador, varios a la vez (la bendición de la ciudad)
};

// Un valor de un estado: su nombre y cómo se ve (como un contador, por nombre).
struct ValorMarcador {
  TextoJuego nombre;             // "DIA"
  const char *icono = nullptr;   // "sun"
  const char *tono = nullptr;    // "gold"
};

// Lo que suma una marca a su dueño ("adds", solo en una Marca): el contador (por id) y
// cuánto. El contador guarda el total, con lo que suma la marca dentro (paso 70.6).
struct SumaMarcador {
  const char *contador = nullptr;   // nullptr: no suma nada
  int valor = 0;
};

struct DefMarcador {
  const char *id = nullptr;   // "monarch" (único, también frente a los ids de contador)
  TipoMarcador tipo = TipoMarcador::Marca;
  TextoJuego nombre;          // "MONARCA": el radial, el selector y el aviso
  // Marca y SiNo: su icono y su tono. Un Estado no tiene: los lleva cada valor.
  const char *icono = nullptr;
  const char *tono = nullptr;
  ValorMarcador valores[MARCADOR_VALORES_MAX] = {};   // solo Estado
  int n_valores = 0;
  SumaMarcador suma;                                  // solo Marca, y opcional
  // Paso 70.1 (formato 7, "setting", opcional): si se elige en FORMATO › CONTADORES, como un
  // contador activable (VENENO). Solo Ninguno (sin "setting": siempre activo) o Activable
  // (de_serie, 1 SÍ o 0 NO). Un marcador inactivo no sale en el radial ni en la mesa.
  AjusteContador ajuste;
};

// Lo que nombra el orden común (paso 70.1): un contador o un marcador, por su índice en
// DefinicionJuego::contadores o ::marcadores. Las dos listas no se mezclan: el orden solo dice
// cómo se presentan (el radial y FORMATO › CONTADORES); los valores, el guardado, el historial
// y el directo siguen con sus índices de siempre.
enum class TipoElemento : uint8_t {
  Contador,
  Marcador,
};

struct ElementoJuego {
  TipoElemento tipo = TipoElemento::Contador;
  int indice = -1;   // -1: un id de "order" que no es de nadie (lo rechaza ReglaJuego::OrdenIds)

  bool operator==(const ElementoJuego &) const = default;
};

struct JugadoresJuego {
  int minimo = 0;
  int maximo = 0;
  int de_serie = 0;
};

// El formato de los juegos que lee esta placa: ORBE_FORMATO (version.h, una cadena con un número)
// como entero (paso 76).
constexpr int juego_formato_actual() {
  int n = 0;
  for (const char *p = ORBE_FORMATO; *p >= '0' && *p <= '9'; p++) n = n * 10 + (*p - '0');
  return n;
}

struct DefinicionJuego {
  const char *id = nullptr;   // "magic"
  int formato = 0;            // el "format" de su JSON (paso 76); 0 si no viene de un JSON
  int version = 0;            // la de su JSON
  uint32_t huella = 0;        // CRC32 del JSON canónico (lo calcula el generador)
  TextoJuego nombre;          // "MAGIC"
  JugadoresJuego jugadores;
  FinPerder perder = FinPerder::CualquierLetal;
  FinAcabar acabar = FinAcabar::UnoEnPie;
  FinGanar ganar = FinGanar::Nunca;
  TurnosJuego turnos = TurnosJuego::Activados;   // paso 65
  DefContador contadores[CONTADORES_MAX] = {};
  int n_contadores = 0;
  PresetJuego presets[PRESETS_MAX] = {};
  int n_presets = 0;
  DefMarcador marcadores[MARCADORES_MAX] = {};   // paso 70 (formato 6): opcional
  int n_marcadores = 0;
  // El orden común (paso 70.1, formato 7, "order", opcional): todos los contadores y marcadores
  // en el orden en que se presentan, resueltos al leer el JSON. n_orden = 0: sin "order", y el
  // orden es el de serie (los contadores y luego los marcadores, juego_orden()).
  ElementoJuego orden[JUEGO_ORDEN_MAX] = {};
  int n_orden = 0;
};

// Si id vale como id de un juego: de 1 a JUEGO_ID_MAX bytes, todos de [a-z0-9_]. Lo usan
// juego_validar (ReglaJuego::IdForma), el catálogo (app/catalogo_juegos) y el protocolo
// (app/protocolo, games.delete): una sola regla.
bool juego_id_valido(const char *id);

// El índice del contador con ese id en def (0..n_contadores - 1), o -1 si no lo hay (o
// id es nullptr).
int juego_contador(const DefinicionJuego &def, const char *id);

// El índice del contador principal, o -1 si no lo hay.
int juego_principal(const DefinicionJuego &def);

// El índice del preset con ese id, o -1 si no lo hay.
int juego_preset(const DefinicionJuego &def, const char *id);

// El índice del marcador con ese id (paso 70), o -1 si no lo hay.
int juego_marcador(const DefinicionJuego &def, const char *id);

// El orden en que se presentan los contadores y los marcadores (paso 70.1): el de "order" si lo
// hay y, si no, el de serie (los contadores en su orden y luego los marcadores). Lo copia en
// out y devuelve cuántos son. Con "order", tal cual (lo ha validado ReglaJuego::OrdenIds).
int juego_orden(const DefinicionJuego &def, ElementoJuego (&out)[JUEGO_ORDEN_MAX]);

// El texto t, o "" si no lo hay (nunca nullptr).
const char *juego_texto(const TextoJuego &t);
