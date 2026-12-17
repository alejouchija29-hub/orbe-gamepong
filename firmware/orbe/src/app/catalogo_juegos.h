// catalogo_juegos.h — Los juegos que hay en la placa (paso 48.3): una entrada por fichero
// /juegos/<id>.json de LittleFS, con lo que hace falta para listarlos ("JUEGOS?"), elegir
// cuál se juega y decidir qué hacer con uno que llega por el Serial, sin volver a leer la
// flash cada vez.
// El catálogo se construye una vez al arrancar (el .ino lee cada fichero con
// hw/almacen_juegos y lo pasa por catalogo_evaluar()) y luego se cambia a la vez que los
// ficheros: al guardar uno recibido (catalogo_poner) o al borrarlo (catalogo_quitar).
// Un fichero que no vale (por la forma, por una regla o porque su id no es el de su
// nombre de fichero) también entra: ocupa sitio en la flash, sale en "JUEGOS?" con su
// fallo y se puede borrar. Lo que no se puede es elegirlo para jugar.
// Las entradas van ordenadas por id (strcmp): "JUEGOS?" las lista siempre igual, sea cual
// sea el orden en que LittleFS devuelve los ficheros.
// No depende de Arduino ni de ui/: lo del aspecto (icono y tono, ui/aspecto_contador) se
// pasa como función (ValidarAspecto). Se prueba en el PC
// (pruebas/prueba_catalogo_juegos).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "juego.h"
#include "juego_json.h"

// Los juegos que caben en la placa (lo dice "JUEGOS?" en <max>). Cada uno ocupa hasta
// JUEGO_JSON_MAX bytes de los 3,375 MB de LittleFS: el límite no es la flash, sino lo
// que tiene sentido elegir con la rueda y lo que ocupa el catálogo en la RAM.
constexpr int JUEGOS_MAX = 8;

// Bytes del fallo de una entrada, con su '\0': "Shape", "FileId", "Read", "TooBig" o el
// código de una regla (juego_regla_nombre, aspecto_regla_nombre: el más largo,
// "PresetIncomplete", 16). Es lo que va en "error" de games.list (docs/protocol.md).
constexpr size_t CATALOGO_FALLO_TAM = 20;

// Bytes de la ruta de un fichero, con su '\0': "/juegos/" + id + ".json" (o ".tmp").
constexpr size_t CATALOGO_RUTA_TAM = 8 + JUEGO_ID_MAX + 5 + 1;

// Lo que se sabe de un fichero de juego sin tenerlo leído: unos 60 bytes.
struct EntradaCatalogo {
  char id[JUEGO_ID_MAX + 1] = {};                  // el del nombre del fichero
  char nombre[JUEGO_NOMBRE_MAX + 1] = {};   // "" si no se ha podido leer (paso 63: uno)
  uint32_t huella = 0;   // CRC32 del JSON canónico (0 si la forma no vale)
  uint32_t bytes = 0;    // lo que ocupa el fichero
  char fallo[CATALOGO_FALLO_TAM] = {};             // "" si vale

  bool vale() const { return fallo[0] == '\0'; }
};

// Hasta JUEGOS_MAX entradas, ordenadas por id y sin ids repetidos. Unos 500 bytes: una
// estática del .ino, nunca en la pila.
struct CatalogoJuegos {
  EntradaCatalogo entradas[JUEGOS_MAX];
  int n = 0;
};

// Qué hacer con un juego que llega (y vale), según lo que ya hay.
enum class Recepcion : uint8_t {
  Nuevo,      // no hay ninguno con su id y queda sitio: se guarda
  Sustituye,  // hay uno con su id y otra huella (o que no valía): se guarda encima
  Igual,      // hay uno con su id y la misma huella, y vale: no se escribe nada
  Lleno,      // no hay ninguno con su id y no queda sitio: no se guarda
};

// La ruta del fichero del juego id: "/juegos/<id>.json", o "/juegos/<id>.tmp" si
// temporal (donde se escribe antes de ponerlo en su sitio, hw/almacen_juegos). false si
// id no vale (juego_id_valido) o no cabe en buf (que queda vacío).
bool catalogo_ruta(const char *id, bool temporal, char *buf, size_t tam);

// Si el nombre de un fichero de la carpeta (sin la carpeta) es el de un juego,
// "<id>.json" con un id que vale: copia el id en id (de JUEGO_ID_MAX + 1 bytes) y da
// true.
bool catalogo_id_de_fichero(const char *nombre, char *id);

// Si el nombre de un fichero es un temporal ("….tmp"): lo que quedó de una escritura que
// se cortó (se borran al arrancar).
bool catalogo_es_temporal(const char *nombre);

// El índice de la entrada con ese id, o -1.
int catalogo_buscar(const CatalogoJuegos &c, const char *id);

// Pone e en su sitio (por id): sustituye la que tenga su id o la añade. false si es
// nueva y no cabe, o su id no vale (el catálogo no cambia).
bool catalogo_poner(CatalogoJuegos &c, const EntradaCatalogo &e);

// Quita la entrada con ese id. false si no la hay.
bool catalogo_quitar(CatalogoJuegos &c, const char *id);

// Cuál se juega al arrancar: el guardado (su id) si está y vale; si no, el primero que
// vale (por id). -1 si no vale ninguno.
int catalogo_elegir_activo(const CatalogoJuegos &c, const char *guardado);

// Cuál se jugará después de borrar el de id borrado, si se juega activo (índices de c,
// antes de borrar): si no se borra el activo, el activo; si se borra, el siguiente que
// vale (por id, dando la vuelta), o -1 si no queda ninguno. El que llama copia el id
// antes de catalogo_quitar() (que mueve las entradas).
int catalogo_siguiente_tras_borrar(const CatalogoJuegos &c, const char *activo,
                                   const char *borrado);

// Qué hacer con un juego que vale, de id e huella, que acaba de llegar.
Recepcion catalogo_decidir(const CatalogoJuegos &c, const char *id, uint32_t huella);

// Si hay que reiniciar la placa tras guardar el juego recibido id con la decisión r. El
// que se juega es una copia en la RAM que no cambia hasta reiniciar, así que solo si se
// ha escrito (Nuevo o Sustituye) y:
// - en SIN JUEGOS (sin_juegos: al arrancar no había ninguno con el que jugar; paso 48.6):
//   al reiniciar, catalogo_elegir_activo() lo encuentra y se juega con él;
// - o si sustituye (Sustituye) al que se juega (activo, su id; paso 48.7): con otra
//   huella, la copia de la RAM ya no es la del fichero.
// Con otro juego (Nuevo, o Sustituye de uno que no se juega) no: se elige en FORMATO.
bool catalogo_reiniciar_al_recibir(bool sin_juegos, const char *activo, const char *id,
                                   Recepcion r);

// Dice si el icono y el tono de cada contador y de cada marcador (paso 70) existen (lo sabe
// ui/aspecto_contador): nullptr si valen; si no, el nombre de la regla que falla
// (aspecto_regla_nombre) y en contador o marcador el índice del que falla (el otro, -1).
using ValidarAspecto = const char *(*)(const DefinicionJuego &def, int &contador,
                                       int &marcador);

// Dónde falla, para las respuestas del Serial: la forma (con su ruta) o el contador, el
// preset y el marcador (paso 70) de la regla (-1 si no van con uno).
struct DetalleFallo {
  ErrorForma forma;
  int contador = -1;
  int preset = -1;
  int marcador = -1;
  int formato = 0;   // con ReglaJuego::Formato (paso 76), el "format" que pide el juego
};

// Lee los n bytes de json en trabajo (juego_leer_json), lo valida (juego_validar y
// aspecto) y deja en e la entrada: id, nombre, huella, bytes y fallo (el primero, en
// este orden: Forma, la regla del juego, IdFichero, la del aspecto). Con id_fichero (el
// del nombre del fichero), e.id es ese y tiene que coincidir con el del JSON; con
// nullptr (un juego que llega por el Serial), e.id es el del JSON si vale. trabajo, en el
// montón (JuegoCargado ocupa más de 8 KB): en la placa, en la PSRAM.
void catalogo_evaluar(const char *json, size_t n, const char *id_fichero,
                      ValidarAspecto aspecto, JuegoCargado &trabajo, EntradaCatalogo &e,
                      DetalleFallo &detalle);

// La línea de e para el Serial de depuración ("Catalogo: …" al arrancar), sin el salto:
// "<id> <bytes> <huella> <VALE|NO:<fallo>> <nombre>", con la huella en 8 cifras
// hexadecimales (un nombre que no se ha podido leer sale como "?"). Por el protocolo, la lista
// va en games.list (app/protocolo). false si no cabe.
bool catalogo_linea(const EntradaCatalogo &e, char *buf, size_t tam);
