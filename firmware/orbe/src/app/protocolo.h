// protocolo.h — El protocolo del USB (paso 66, protocolo 3): JSON-RPC 2.0, un mensaje por
// línea (docs/protocol.md, el que manda; protocolo/esquema.json y las conversaciones de
// referencia de protocolo/conversaciones/ lo hacen comprobable).
//
// Las piezas, de abajo arriba:
// - LectorLineas junta los bytes que llegan en líneas de hasta PROTOCOLO_LINEA_MAX bytes.
// - protocolo_leer() lee una línea: si es una petición, qué método y con qué parámetros (ya
//   comprobados); si no, qué error contestar o que no se contesta.
// - EscritorJson escribe JSON en un búfer (las respuestas, las notificaciones).
// - ColaSalida guarda las líneas que esperan a salir por el Serial: el .ino las saca enteras
//   cuando caben en su búfer de salida. Desde el paso 76 por el Serial solo sale esto: la
//   depuración (app/log.h) no sale sola, la manda Protocolo como log.event tras log.start.
// - Protocolo atiende las peticiones con lo que le da la placa (PlacaProtocolo: el .ino en la
//   placa, una falsa en las pruebas) y manda las notificaciones del directo y de los logs.
//
// No depende de Arduino: se prueba en el PC (pruebas/prueba_protocolo.cpp repite las
// conversaciones de referencia contra una placa falsa).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "bateria.h"
#include "catalogo_juegos.h"
#include "historial.h"
#include "log.h"
#include "config_partida.h"
#include "nombres.h"
#include "recepcion_juego.h"
#include "scrolls.h"

// Lo más que mide una línea que llega, sin su '\n' (una más larga se tira y se contesta
// -32600).
constexpr size_t PROTOCOLO_LINEA_MAX = 512;
// Los bytes de datos de un trozo de juego (games.chunk) o del historial (history.read); los de un
// trozo de scroll (scrolls.chunk), ya sin base64 (344 caracteres de base64 como mucho).
constexpr size_t PROTOCOLO_TROZO_MAX = 256;
// Lo más que mide una línea que sale (history.list con 20 partidas: unos 3,6 KB). El .ino
// pone el búfer de salida del Serial al menos así de grande.
constexpr size_t PROTOCOLO_SALIDA_MAX = 6144;
// Lo que ocupa la cola de salida: una respuesta de las grandes y unos cuantos eventos. Paso 71:
// de 8192 a 10240, porque el "state" con las definiciones de los marcadores ya no cabía en lo que
// deja la reserva (2046 bytes; el más grande medía 1909 sin ellos). La cola va en la PSRAM con el
// Protocolo (iniciar_protocolo() del .ino): 2 KB más no se notan.
constexpr size_t PROTOCOLO_COLA_TAM = 10240;
// Un evento del directo solo entra si después quedan libres estos bytes: así siempre cabe la
// respuesta a una petición. Si no entra, se pierde, y en cuanto hay sitio sale un "state".
constexpr size_t PROTOCOLO_RESERVA = PROTOCOLO_SALIDA_MAX;
// Lo más que puede medir un evento (con su '\n') para entrar en la cola vacía dejando la reserva.
// Un "state" tiene que caber aquí: lo mide prueba_protocolo con el juego más grande que se lee.
constexpr size_t PROTOCOLO_EVENTO_MAX = PROTOCOLO_COLA_TAM - PROTOCOLO_RESERVA - 2;
static_assert(PROTOCOLO_COLA_TAM > PROTOCOLO_RESERVA + 2, "sin sitio para ningún evento del directo");
// Lo más que se espera entre dos fichas al montar history.list (una por vuelta de loop()).
constexpr int PROTOCOLO_PARTIDAS_MAX = HISTORIAL_PARTIDAS_MAX + 8;

// Cuántos log.event salen como mucho por vuelta de loop() (paso 76): las líneas guardadas al
// hacer log.start salen a ese ritmo, sin atascar la cola ni la rueda.
constexpr int PROTOCOLO_LOGS_VUELTA = 8;

// Los errores (protocolo/openrpc.json, errores).
constexpr int RPC_PARSE = -32700;
constexpr int RPC_INVALIDA = -32600;
constexpr int RPC_METODO = -32601;
constexpr int RPC_PARAMS = -32602;
constexpr int RPC_INTERNO = -32603;

// Los de Orbe: el código es -32000 - el valor.
enum class FalloOrbe : uint8_t {
  Ninguno = 0,
  Ocupada = 1,    // Busy
  Crc = 2,        // Crc
  NoVale = 3,     // Invalid
  Llena = 4,      // Full
  NoExiste = 5,   // NotFound
  Flash = 6,      // Flash
  Memoria = 7,    // Memory
  Grande = 8,     // TooBig
  Activa = 9,     // Active
  Offset = 10,    // Offset
};
int protocolo_codigo(FalloOrbe f);
const char *protocolo_mensaje(FalloOrbe f);

// --- Las líneas que llegan ---------------------------------------------------------------

class LectorLineas {
public:
  // Un byte más. true si con él acaba una línea (el '\n'): entonces linea() y larga() dicen
  // cuál. Un '\r' se ignora; las vacías no cuentan.
  bool recibir(char c);
  const char *linea() const { return buf_; }
  size_t largo() const { return n_; }
  // La línea que acaba de terminar pasaba de PROTOCOLO_LINEA_MAX: se ha tirado (linea() vacía).
  bool larga() const { return larga_; }
  // Tira lo que lleva de la línea en curso (el transporte por el que llegaba se ha ido, paso 77).
  void descartar();

private:
  char buf_[PROTOCOLO_LINEA_MAX + 1] = {};
  size_t n_ = 0;
  bool larga_ = false;
  bool lista_ = false;   // la anterior acabó: la siguiente empieza de cero
};

enum class Metodo : uint8_t {
  Version,           // orbe.version
  JuegosLista,       // games.list
  JuegosEnviar,      // games.send
  JuegosTrozo,       // games.chunk
  JuegosBorrar,      // games.delete
  JuegosLeer,        // games.read (paso 76)
  HistorialLista,    // history.list
  HistorialLeer,     // history.read
  HistorialOlvidar,  // history.forget
  Bateria,           // battery.get
  NombresLeer,       // names.get
  NombresPoner,      // names.set
  ColoresPoner,      // colors.set
  DirectoEmpezar,    // live.start
  DirectoParar,      // live.stop
  LogEmpezar,        // log.start (paso 76)
  LogParar,          // log.stop
  ScrollsLista,      // scrolls.list (0.78.0)
  ScrollsEnviar,     // scrolls.send
  ScrollsTrozo,      // scrolls.chunk
  ScrollsBorrar,     // scrolls.delete
};
constexpr int PROTOCOLO_METODOS = static_cast<int>(Metodo::ScrollsBorrar) + 1;
const char *protocolo_metodo_nombre(Metodo m);

// Qué hacer con una línea.
enum class TipoLinea : uint8_t {
  Ignorar,    // no empieza por '{', o es una notificación (sin id): no se contesta
  Error,      // contestar el error (codigo, campo), con el id si se ha podido leer
  Peticion,   // un método conocido con sus parámetros bien
};

// El id de una petición, para devolverlo tal cual.
struct IdPeticion {
  enum class Tipo : uint8_t { Nulo, Entero, Cadena } tipo = Tipo::Nulo;
  uint32_t entero = 0;
  char cadena[33] = {};
};

struct Peticion {
  TipoLinea tipo = TipoLinea::Ignorar;
  int codigo = 0;                 // con Error
  const char *campo = nullptr;    // con RPC_PARAMS: el parámetro que no vale
  IdPeticion id;
  Metodo metodo = Metodo::Version;
  // Los parámetros (solo los del método).
  uint32_t bytes = 0;             // games.send, scrolls.send: size
  uint32_t crc = 0;               // games.send, scrolls.send
  uint32_t offset = 0;            // games.chunk, scrolls.chunk, history.read
  uint32_t n = 0;                 // history.read, history.forget
  int jugador = 0;                // names.set, colors.set: p
  int color = 0;                  // colors.set: color
  char juego[JUEGO_ID_MAX + 1] = {};   // games.delete: id; scrolls.*: game
  char scroll[SCROLL_ID_MAX + 1] = {};   // scrolls.send, scrolls.delete: id
  CabeceraScroll cab;                    // scrolls.send: name, order, w, h y crc
  uint8_t campos = 0;                    // scrolls.send: fields (0.83.0; 0 sin él: versión 1)
  char nombre[NOMBRE_TAM] = {};        // names.set: name (ya comprobado con nombre_valido)
  // games.chunk: data (los bytes, ya sin escapar); scrolls.chunk: data, ya sin base64.
  char datos[PROTOCOLO_LINEA_MAX] = {};
  size_t n_datos = 0;
};

// Lee una línea entera (sin el '\n'; larga: la que se tiró por pasar de PROTOCOLO_LINEA_MAX).
void protocolo_leer(const char *linea, size_t n, bool larga, Peticion &p);

// --- Escribir JSON -----------------------------------------------------------------------

// Escribe en un búfer; lo que no cabe deja ok() en false (y entonces no se manda nada).
class EscritorJson {
public:
  EscritorJson(char *buf, size_t tam);
  void texto(const char *s);   // tal cual
  void f(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
  // Una cadena JSON con sus comillas: escapa " \ y los de control (\n, \r, \t, \u00XX).
  void cadena(const char *s);
  void cadena_n(const char *s, size_t n);
  void hex8(uint32_t v);       // "1a2b3c4d"
  void booleano(bool b) { texto(b ? "true" : "false"); }
  void id(const IdPeticion &id);
  bool ok() const { return ok_; }
  size_t largo() const { return largo_; }
  const char *datos() const { return buf_; }
  void vaciar();

private:
  void poner(char c);
  char *buf_;
  size_t tam_;
  size_t largo_ = 0;
  bool ok_ = false;
};

// --- La cola de salida -------------------------------------------------------------------

// Líneas enteras, en orden, en un anillo de PROTOCOLO_COLA_TAM bytes.
class ColaSalida {
public:
  // Añade la línea (con su '\n'). false si no cabe dejando libres reserva bytes.
  bool poner(const char *linea, size_t n, size_t reserva = 0);
  // La siguiente línea entera que sale: cuántos bytes mide (0 si no hay) y, en copia, los
  // copia (hasta tam). Se quita con quitar().
  size_t siguiente(char *copia, size_t tam) const;
  void quitar();
  // Los bytes seguidos de la siguiente línea desde su byte desde (en p; dando la vuelta al
  // anillo, en dos trozos): cuántos. Para escribirla sin copiarla.
  size_t trozo(size_t desde, const uint8_t *&p) const;
  size_t libre() const { return PROTOCOLO_COLA_TAM - usados_; }
  bool vacia() const { return usados_ == 0; }

private:
  uint8_t buf_[PROTOCOLO_COLA_TAM] = {};
  size_t inicio_ = 0;
  size_t usados_ = 0;
};

// --- Lo que se cuenta del historial y del directo ----------------------------------------

// Cómo está una partida guardada (history.list).
enum class EstadoFichero : uint8_t { Acabada, SinAcabar, EnCurso };

struct FichaPartida {
  uint32_t n = 0;
  uint32_t uid = 0;
  char juego[JUEGO_ID_MAX + 1] = {};
  uint32_t huella = 0;
  uint32_t bytes = 0;
  uint32_t crc = 0;               // CRC32 del fichero entero (app/crc32)
  int formato = 0;                // "format" de su cabecera (paso 76); si no es HISTORIAL_FORMATO,
                                  // solo valen n, uid, juego, huella, bytes, crc y formato
  EstadoFichero estado = EstadoFichero::SinAcabar;
  uint32_t dur_s = 0;
  int turnos = 0;
};

// La ficha del fichero n (datos, bytes) a partir de su cabecera y su cierre (lector: un
// Historial sin búfer, para leer). Sin cierre, SinAcabar con lo que dure lo último apuntado
// (la placa la pone EnCurso si es la de la partida que se juega). false si no tiene cabecera
// (de otro formato, o rota): no sale en la lista.
bool protocolo_ficha(uint32_t n, const char *datos, size_t bytes, Historial &lector,
                     FichaPartida &f);

// En qué pantalla está la placa (el "screen" del directo).
enum class PantallaDirecto : uint8_t { Partida, Pausa, Menu, Fin, Herramientas };
const char *protocolo_pantalla_nombre(PantallaDirecto p);

// Lo que tiene elegido el dial en la partida (el "sel" del directo).
struct SelDirecto {
  int jugador = 0;
  int contador = 0;
  int rival = -1;           // el "o", quien lo hace (-1: null): en uno por rival, el de la fila;
                            // en uno atribuible (directo 3, paso 68), el atacante
  bool por_turno = false;   // el atacante se deduce del turno ("by":"turn")
  bool operator==(const SelDirecto &) const = default;
};

// La partida entera (el "state" del directo): la Partida y lo que solo sabe el .ino.
struct FotoDirecto {
  const Partida *partida = nullptr;
  EstadoTurnos turnos;              // juega == TURNOS_NINGUNO: "turn": null
  uint32_t partida_s = 0;           // el reloj de la partida (el "t"), con turnos o sin ellos
  ResultadoPartida fin;             // en la pantalla del fin, su resultado; si no, EnCurso ("end": null)
  PantallaDirecto pantalla = PantallaDirecto::Partida;
  SelDirecto sel;
  // Paso 71: los marcadores de la partida (los del gestor, app/marcadores), para "markers" y
  // "marks"; nullptr, todos vacíos. Solo cuentan si el juego tiene marcadores.
  const EstadoMarcadores *marcas = nullptr;
};

// Escribe el objeto "state" de f.
void protocolo_escribir_foto(EscritorJson &w, const FotoDirecto &f);

// --- Lo que el protocolo pide a la placa -------------------------------------------------

class PlacaProtocolo {
public:
  virtual ~PlacaProtocolo() = default;

  // Los juegos (games.*).
  virtual const CatalogoJuegos &catalogo() = 0;
  virtual const char *juego_activo() = 0;   // nullptr en SIN JUEGOS
  virtual bool partida_en_curso() = 0;
  // El búfer donde se junta un juego que llega (en la placa, en la PSRAM); nullptr si no hay.
  virtual char *pedir_bufer(size_t bytes) = 0;
  virtual void soltar_bufer(char *b) = 0;
  // Ha llegado el juego entero y el CRC cuadra: evaluarlo (catalogo_evaluar), decidir
  // (catalogo_decidir) y, si toca, guardarlo. Ninguno si se ha podido hacer (vale o no:
  // lo dice e.fallo), Memoria o Flash si no.
  virtual FalloOrbe guardar_juego(const char *json, size_t n, EntradaCatalogo &e,
                                  DetalleFallo &detalle, Recepcion &decision) = 0;
  // Tras mandar la respuesta de un juego que vale y no es Lleno (GUARDADO, reiniciar…).
  virtual void juego_recibido(const EntradaCatalogo &e, Recepcion decision) = 0;
  // Borrar el juego id: Ninguno, NoExiste o Flash.
  virtual FalloOrbe borrar_juego(const char *id) = 0;
  // Hasta max bytes del JSON del juego id (valga o no) desde offset; total, lo que mide el
  // fichero (games.read, paso 76). Ninguno, NoExiste, Offset o Flash.
  virtual FalloOrbe leer_juego(const char *id, uint32_t offset, char *datos, size_t max,
                               size_t &leidos, uint32_t &total) = 0;

  // Las partidas (history.*).
  virtual void historial_al_dia() = 0;                       // lleva a la flash lo pendiente
  virtual int partidas(uint32_t *lista, int max) = 0;        // sus números, de menor a mayor
  virtual uint32_t partida_activa() = 0;                     // 0 si no hay
  virtual bool ficha_partida(uint32_t n, FichaPartida &f) = 0;   // false: no sale
  // Hasta max bytes del fichero n desde offset; total, lo que mide. Ninguno, NoExiste,
  // Offset (más allá del final) o Flash.
  virtual FalloOrbe leer_partida(uint32_t n, uint32_t offset, char *datos, size_t max,
                                 size_t &leidos, uint32_t &total) = 0;
  // Ninguno, NoExiste, Activa o Flash.
  virtual FalloOrbe olvidar_partida(uint32_t n) = 0;

  // La batería: false si aún no hay ninguna lectura.
  virtual bool bateria(EstadoBateria &e, uint32_t &mv) = 0;

  // Los nombres de NUEVA PARTIDA (names.*).
  virtual void nombres(char (&config)[NOMBRES_JUGADORES][NOMBRE_TAM],
                       NombresRecientes &recientes) = 0;
  // Si el nombre cabe en la pantalla (ui/nombre_jugador lo mide).
  virtual bool nombre_cabe(const char *nombre) = 0;
  // Pone el nombre del jugador p (ya comprobado) y lo apunta en los recientes si no es "".
  virtual void poner_nombre(int p, const char *nombre) = 0;
  // Los colores de los 4 jugadores de NUEVA PARTIDA (índices de la paleta; names.get y
  // colors.set).
  virtual void colores(uint8_t (&config)[NOMBRES_JUGADORES]) = 0;
  // Pone el color del jugador p (ya comprobado); si lo lleva otro, se intercambian.
  virtual void poner_color(int p, int color) = 0;

  // El directo: la foto de ahora; false si no hay partida (SIN JUEGOS).
  virtual bool foto(FotoDirecto &f) = 0;

  // Si esta placa sabe hablar por Bluetooth (paso 77): la capacidad, no el ajuste. Sale en
  // orbe.version como "ble". false por defecto: una placa sin radio no lo manda.
  virtual bool tiene_ble() { return false; }

  // Qué placa es (orbe.version como "board"; desde que hay dos placas): un nombre corto en minúsculas
  // (PLACA_MODELO de hw/placa.h). nullptr por defecto: sin el campo.
  virtual const char *modelo() { return nullptr; }

  // Los scrolls (scrolls.*, 0.78.0). Que el juego está en el catálogo ya lo ha mirado el protocolo.
  // Por defecto, una placa sin scrolls: tiene_impresora() es false (sin "print" en orbe.version) y
  // lo demás da NoExiste.
  virtual bool tiene_impresora() { return false; }
  // Los scrolls guardados del juego, en cualquier orden (el protocolo los ordena). Ninguno,
  // NoExiste o Flash.
  virtual FalloOrbe scrolls(const char *juego, ListaScrolls &l) {
    (void)juego;
    l = ListaScrolls{};
    return FalloOrbe::NoExiste;
  }
  // Ha llegado el scroll id del juego entero, el CRC cuadra y los datos son una imagen de c.alto
  // filas (scroll_datos_validos): decidir (scroll_decidir, y si queda sitio en la flash) y, si
  // toca, guardarlo con la cabecera c. Ninguno (decision dice qué ha hecho; Lleno: no cabe),
  // NoExiste o Flash.
  virtual FalloOrbe guardar_scroll(const char *juego, const char *id, const CabeceraScroll &c,
                                   const uint8_t *datos, size_t n, DecisionScroll &decision) {
    (void)juego, (void)id, (void)c, (void)datos, (void)n;
    decision = DecisionScroll::Lleno;
    return FalloOrbe::NoExiste;
  }
  // Borrar el scroll id del juego: Ninguno, NoExiste o Flash.
  virtual FalloOrbe borrar_scroll(const char *juego, const char *id) {
    (void)juego, (void)id;
    return FalloOrbe::NoExiste;
  }
};

// --- El protocolo ------------------------------------------------------------------------

class Protocolo {
public:
  explicit Protocolo(PlacaProtocolo &placa) : placa_(placa) {}

  // Un byte del USB o del BLE (app/transporte decide de cuál).
  void recibir(char c, uint32_t ahora);
  // Tira la línea de entrada a medias: el transporte que la mandaba se ha ido y sus bytes no
  // deben pegarse a la siguiente petición (paso 77).
  void descartar_linea() { lector_.descartar(); }
  // En cada vuelta de loop(): el tiempo de la recepción de un juego y la siguiente ficha de
  // history.list.
  void atender(uint32_t ahora);

  // La cola de salida, que el .ino vacía (ColaSalida::siguiente() / quitar()).
  ColaSalida &salida() { return cola_; }

  // Los logs (log.start / log.stop, paso 76).
  bool logs() const { return logs_; }

  // El directo.
  bool directo() const { return directo_; }
  // Un evento de la partida (el mismo que va al historial).
  void evento(const Evento &e);
  // Los que solo van en directo.
  void evento_sel(const SelDirecto &s);
  void evento_pantalla(PantallaDirecto p);
  // Una tirada de n dados (1..DADOS_MAX, acotados) de caras caras: v es el total y, con 2 o más
  // dados, rolls lleva el de cada uno (paso 74.8). valores tiene n elementos.
  void evento_dado(int caras, int n, const int *valores);
  void evento_moneda(bool cara);
  void evento_sorteo(int jugador);
  // Ha cambiado todo de golpe (NUEVA PARTIDA, REINICIAR): un "state".
  void evento_foto();
  // Deja de mandar eventos (al reiniciarse no hace falta: empieza sin directo).
  void parar_directo() { directo_ = false; }

  // Lo que se está recibiendo (para el .ino: no dormir con un juego o un scroll a medias).
  bool recibiendo() const { return recepcion_.activa(); }

private:
  void atender_linea(const char *linea, size_t n, bool larga, uint32_t ahora);
  void responder(const Peticion &p, uint32_t ahora);
  bool mandar(EscritorJson &w, bool evento = false);
  void resultado(const IdPeticion &id, const char *objeto);
  void error(const IdPeticion &id, int codigo, const char *mensaje, const char *data = nullptr);
  void error_orbe(const IdPeticion &id, FalloOrbe f, const char *data = nullptr);
  void responder_juegos(const IdPeticion &id);
  void empezar_juego(const Peticion &p, uint32_t ahora);
  void trozo_juego(const Peticion &p, uint32_t ahora);
  void terminar_recepcion();
  void responder_scrolls(const Peticion &p);
  void empezar_scroll(const Peticion &p, uint32_t ahora);
  void trozo_scroll(const Peticion &p, uint32_t ahora);
  void empezar_partidas(const IdPeticion &id);
  void siguiente_ficha();
  void notificar(EscritorJson &w);
  void empezar_notificacion(EscritorJson &w);
  void leer_juego(const Peticion &p);
  void enviar_logs();

  PlacaProtocolo &placa_;
  LectorLineas lector_;
  ColaSalida cola_;
  RecepcionJuego recepcion_;
  // Qué se recibe (0.78.0): un juego (games.chunk) o un scroll (scrolls.chunk); del scroll, de qué
  // juego, su id y su cabecera (sin el CRC, que lleva recepcion_).
  bool recibiendo_scroll_ = false;
  char scroll_juego_[JUEGO_ID_MAX + 1] = {};
  char scroll_id_[SCROLL_ID_MAX + 1] = {};
  CabeceraScroll scroll_cab_;
  uint8_t scroll_campos_ = 0;   // fields del scroll que llega (0: versión 1)
  ListaScrolls scrolls_;   // la de scrolls.list y scrolls.send (grande: aquí y no en la pila)
  bool directo_ = false;
  bool perdido_ = false;   // un evento no ha cabido: en cuanto haya sitio, un "state"
  bool logs_ = false;           // log.start: las líneas de log.h salen como log.event
  uint32_t log_siguiente_ = 0;  // el número de la siguiente que toca mandar

  // history.list a medias: la respuesta se va montando ficha a ficha en lista_.
  bool listando_ = false;
  IdPeticion id_lista_;
  uint32_t partidas_[PROTOCOLO_PARTIDAS_MAX] = {};
  int n_partidas_ = 0;
  int i_partida_ = 0;
  int escritas_ = 0;
  char lista_[PROTOCOLO_SALIDA_MAX] = {};
  size_t largo_lista_ = 0;

  Peticion peticion_;   // la que se atiende (grande: aquí y no en la pila)
  char linea_[PROTOCOLO_SALIDA_MAX] = {};   // donde se escribe cada línea que sale
};
