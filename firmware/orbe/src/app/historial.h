// historial.h — El historial de la partida (paso 60): qué ha pasado y cuándo, sin Arduino.
// Cada cambio agrupado de la rueda (el de la cápsula: un evento por grupo de giros, no por
// paso), el efecto que lo acompaña (el daño de comandante resta vidas: otro evento), quién
// empieza, cada PASAR, quién cae y quién vuelve con CORREGIR, el fin, CORREGIR, la reanudación
// tras reiniciar y los valores corregidos al reanudar. El gestor (ui/gestor_pantallas) lo
// apunta; el .ino lo lleva a la flash (LittleFS, /partidas, hw/almacen_juegos) y lo enseña
// por el USB (app/protocolo); la pantalla HISTORIAL lo lee (ui/pagina_historial).
//
// En la RAM (un búfer en la PSRAM, usar_bufer(): sin él no se apunta nada) cada evento es un
// Evento de 16 bytes: así se recorre y se deshace sin leer texto. En la flash (decisión 1b
// del autor) va en JSON por líneas, un objeto por línea: la primera, la cabecera de la partida
// (el juego, los jugadores, sus colores, los contadores y con qué empieza cada uno, con su
// versión de formato HISTORIAL_FORMATO); luego un evento por línea (~55 bytes) y, al cerrar,
// la línea del cierre (cómo acabó, quién cayó en qué orden, quién empezó, los turnos, lo que
// duró y el valor final del contador principal de cada uno). Se escribe con snprintf
// (historial_linea_*) y se lee con ArduinoJson (historial_leer, a través de app/json.h).
// Leerlo es tolerante con un corte: se para en la primera línea que no vale (la última
// puede quedar a medias si se va la luz mientras se añade) y lo que hay detrás se tira.
//
// El tiempo de cada evento es el reloj de la partida (app/turnos, en segundos: sobrevive al
// reinicio, "t") y su turno ("n"; sin él, 0: sin TURNOS). Sin fecha: el S3 no tiene reloj.
//
// Desde el paso 71, también los marcadores (app/marcadores): cada vez que una marca pasa de mano,
// un estado cambia de valor o un sí/no cambia, un evento Marcador ("marker"); la cabecera dice
// qué marcadores tiene el juego y el cierre, cómo acabaron ("marks"). Todo añadido: el formato
// (HISTORIAL_FORMATO) no sube, y un juego sin marcadores escribe lo mismo que antes, byte a byte.
// No depende de Arduino: se prueba en el PC (pruebas/prueba_historial.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "juego.h"
#include "marcadores.h"
#include "partida.h"
#include "turnos.h"

// La versión del formato de los ficheros (la clave "formato" de la cabecera): sube si cambia
// la forma de una línea de manera que una lectura anterior se equivocaría. Una lectura que
// encuentra una mayor no lee nada ("formato nuevo"). La 3 (paso 66): los nombres en inglés y
// las claves cortas del protocolo (protocolo/esquema.json, historial); sin compatibilidad, una
// anterior tampoco se lee. La 4 (paso 68): quién lo hace ("o" y "by") también en un contador
// atribuible, en el efecto y en quién cae.
constexpr int HISTORIAL_FORMATO = 4;
// Los eventos de una partida (decisión 12): en Magic a 4, unos 300 grupos de cambios son
// una partida larga. Desde HISTORIAL_EVENTOS_MAX - HISTORIAL_RESERVA ya no se apuntan cambios
// (ni efectos, PASAR, EMPIEZA ni CORREGIR): lo que queda es para el fin, quién cae y quién
// vuelve, los valores de la reanudación y el aviso del Serial.
constexpr int HISTORIAL_EVENTOS_MAX = 1024;
constexpr int HISTORIAL_RESERVA = 16;
// Las partidas que se guardan (decisión 12): la más vieja se borra sola.
constexpr int HISTORIAL_PARTIDAS_MAX = 20;
// Bytes de una línea (con su '\n' y el '\0'): la de un evento, la del cierre y la cabecera.
// prueba_historial escribe las más largas que pueden salir y comprueba que caben.
constexpr size_t HISTORIAL_LINEA_MAX = 96;
constexpr size_t HISTORIAL_CIERRE_MAX = 224;
constexpr size_t HISTORIAL_CABECERA_MAX = 640;
// Lo más que puede medir un fichero: la cabecera, todos los eventos con la línea más larga y
// el cierre (~97 KB). Lo normal, 300 eventos de ~55 bytes: ~17 KB.
constexpr size_t HISTORIAL_FICHERO_MAX = HISTORIAL_CABECERA_MAX +
                                         HISTORIAL_EVENTOS_MAX * HISTORIAL_LINEA_MAX +
                                         HISTORIAL_CIERRE_MAX;

// Qué es cada evento. El número no se guarda (en el JSON va su nombre, historial_tipo_nombre):
// se puede añadir en cualquier sitio.
enum class TipoEvento : uint8_t {
  Cambio,     // un grupo de giros: jugador (el del contador; en un contador por rival, la
              // víctima), contador, rival (quien lo hace, o -1: en uno por rival, el de su fila;
              // en uno atribuible, el atacante, paso 68, con por_turno si se dedujo del turno),
              // delta (lo que ha cambiado de verdad) y valor (el resultante)
  Efecto,     // lo que ese grupo ha cambiado en otro contador del mismo jugador por un efecto
              // RestarDe (las vidas de la víctima con el daño de comandante): justo detrás de
              // su Cambio, con jugador, contador (el destino), delta, valor y el rival (y
              // por_turno) de su Cambio (paso 68)
  Empieza,    // quién empieza la partida con TURNOS (la ruleta): jugador; turno 1
  Pasar,      // PASAR: jugador (a quién), turno (el nuevo) y delta (lo que duró el turno que
              // acaba, en s)
  Fuera,      // jugador ha caído (tras el grupo de contador; paso 68: rival y por_turno, el
              // atacante de ese grupo, si lo tenía y el que cae es su jugador)
  Vuelve,     // jugador vuelve a estar en pie (CORREGIR, o un giro que lo levanta)
  Fin,        // el fin enseñado: jugador (el ganador; -1 en un empate) y delta (1 por la
              // meta, 0 si no)
  Corregir,   // CORREGIR en el fin: se sigue jugando
  Reanuda,    // la partida sigue tras un reinicio
  Valor,      // al reanudar: el valor de una casilla que no casaba con lo apuntado (jugador,
              // contador, rival y valor)
  Marcador,   // paso 71: un marcador cambia. contador es el índice del marcador (en la
              // definición, el "m"); en una marca, jugador es el dueño nuevo (-1: nadie), rival el
              // de antes (-1: nadie) y valor -1; en un estado, valor es el índice del valor nuevo
              // (-1: se ha quitado) y jugador y rival, -1; en un sí/no, jugador es el que cambia y
              // valor 1 (lo tiene) o 0 (ya no). Va detrás del grupo de giros que hubiera abierto
              // (cerrar_cambio()) y delante de lo que suma la marca, con el mismo t
};
constexpr int HISTORIAL_TIPOS = static_cast<int>(TipoEvento::Marcador) + 1;

// Su nombre en el JSON ("cambio", "efecto", "empieza", "pasar", "fuera", "vuelve", "fin",
// "corregir", "reanuda", "valor", y desde el paso 71 "marker"); "" si no existe.
const char *historial_tipo_nombre(TipoEvento t);

// Un evento en la RAM. Lo que no lleva su tipo, a -1 (jugador, contador, rival) o a 0.
// rival es el "o" del JSON: quien lo hace (paso 68: también en los atribuibles).
struct Evento {
  TipoEvento tipo = TipoEvento::Cambio;
  int8_t jugador = -1;
  int8_t contador = -1;
  int8_t rival = -1;
  int16_t valor = 0;       // Fin: 1 si pierde (la partida de uno, paso 85.3; jugador 0)
  uint16_t turno : 15 = 0;      // el turno en que pasa (0 sin TURNOS o sin turno; hasta 999)
  uint16_t por_turno : 1 = 0;   // paso 68: el rival se dedujo del turno ("by":"turn")
  int32_t delta = 0;       // Fin: 1 si es por la meta (CausaFin::Meta), 0 si no
  uint32_t t_s = 0;        // el reloj de la partida, en s
};
static_assert(sizeof(Evento) == 16, "Evento: 16 bytes en la PSRAM");

// La cabecera de un fichero: de qué partida es. n es el número del fichero (0 mientras no
// tiene: lo pone el .ino al crearlo, historial_poner_numero) y uid, la placa (al azar la
// primera vez, en la NVS: app/registro_partidas). Con ellos la web hace el identificador de
// cada partida ("orbe-<uid>-<n>"), que no se repite entre placas.
struct CabeceraHistorial {
  uint32_t n = 0;
  uint32_t uid = 0;
  char juego[JUEGO_ID_MAX + 1] = {};
  char nombre[JUEGO_NOMBRE_MAX + 1] = {};   // el del juego, en su idioma (paso 63)
  int version = 0;      // la del JSON del juego
  uint32_t huella = 0;
  int jugadores = 0;
  int disposicion = 0;
  bool turnos = false;
  int n_contadores = 0;
  char contadores[CONTADORES_MAX][JUEGO_ID_MAX + 1] = {};
  // Paso 72: los activos al empezar ("enabled"). Pueden cambiar a mitad de partida (la pausa ›
  // CONTADORES): no filtran ni validan los eventos, y al reanudar no se comparan.
  bool activos[CONTADORES_MAX] = {};
  // Paso 68 ("per_opponent", formato 4): cuáles van por rival. Con ellos, el "o" de un evento se
  // entiende sin el juego: en uno por rival es la casilla; en los demás, quien lo hace.
  bool por_rival[CONTADORES_MAX] = {};
  int inicios[CONTADORES_MAX] = {};
  int principal = 0;
  int colores[JUGADORES_MAX] = {};
  // Paso 62: los nombres de los jugadores ("" sin nombre). La línea lleva "nombres":[...] solo si
  // alguno tiene (sin ninguno, la cabecera es la de la 0.60, byte a byte); al leer, es opcional.
  char nombres[JUGADORES_MAX][NOMBRE_TAM] = {};
  // Paso 71: los marcadores del juego, todos (también los que no se juegan), con su tipo y cuáles
  // se juegan al empezar la partida (config_marcador_activo; paso 72: no filtran los eventos ni las
  // marcas del cierre, porque se pueden encender en la pausa). El "m" de un evento Marcador es su
  // índice aquí, el de la definición. Sin marcadores (n_marcadores 0), la línea no lleva "markers" ni
  // sus listas: la de un juego sin ellos es la de antes, byte a byte.
  int n_marcadores = 0;
  char marcadores[MARCADORES_MAX][JUEGO_ID_MAX + 1] = {};
  TipoMarcador tipos_marcador[MARCADORES_MAX] = {};
  bool marcadores_activos[MARCADORES_MAX] = {};
};

// La de la partida p (sin n ni uid).
CabeceraHistorial historial_cabecera(const Partida &p);

// true si c es de una partida como p: el mismo juego (id y huella), los mismos jugadores,
// colores, inicios y número de marcadores. Desde el paso 72 no compara los activos (pueden
// cambiar en la pausa). Si no, al reanudar se empieza otro fichero.
bool historial_cabecera_casa(const CabeceraHistorial &c, const Partida &p);

// Cómo se cierra un fichero (decisiones 5 y 6): ACABADA (la partida llegó al fin y se
// terminó, se reinició o se empezó otra tras él), SIN ACABAR (se empezó otra a medias) o
// DESCARTADA (DESCARTAR: el .ino borra el fichero).
enum class EstadoCierre : uint8_t { Acabada, SinAcabar, Descartada };

struct Cierre {
  EstadoCierre estado = EstadoCierre::SinAcabar;
  ResultadoPartida resultado;     // el de la partida al cerrar
  int empezo = -1;                // quién empezó (con TURNOS), o -1
  int turnos = 0;                 // los turnos jugados (0 sin TURNOS)
  uint32_t dur_s = 0;             // lo que ha durado
  int jugadores = 0;
  int fuera[JUGADORES_MAX] = {-1, -1, -1, -1};   // quién cayó, en orden (el primero, antes)
  int n_fuera = 0;
  int final_[JUGADORES_MAX] = {};                // el valor del contador principal de cada uno
  // Paso 71 ("marks"): cómo acabaron los marcadores, uno por cada marcador de la cabecera, con su
  // tipo (para escribirlo sin la definición) y el byte de app/marcadores (el dueño, el valor o la
  // máscara de los que lo tienen). Sin marcadores (n_marcadores 0), el cierre no lleva "marks".
  int n_marcadores = 0;
  TipoMarcador tipos_marcador[MARCADORES_MAX] = {};
  int8_t marcas[MARCADORES_MAX] = {MARCADOR_NADIE, MARCADOR_NADIE, MARCADOR_NADIE, MARCADOR_NADIE};
};

// Lo que avisa el historial al cerrarse (cerrar()): el .ino lleva lo que quede a la flash (o
// borra el fichero, si es DESCARTADA). ctx es lo que se dio en al_cerrar().
using AvisoHistorial = void (*)(void *ctx);

class Historial {
public:
  // El búfer de los eventos (max como mucho HISTORIAL_EVENTOS_MAX): sin él (nullptr o 0),
  // nada se apunta ni se lee, y todo da 0. Vacía lo que hubiera.
  void usar_bufer(Evento *eventos, int max);
  bool disponible() const { return ev_ != nullptr && max_ > 0; }

  // A quién avisar al cerrar (nullptr: a nadie).
  void al_cerrar(AvisoHistorial f, void *ctx) {
    aviso_ = f;
    aviso_ctx_ = ctx;
  }

  // Empieza el historial de una partida nueva con la cabecera c (n y uid, los de c): sin
  // eventos, nada escrito y activo. Lo que hubiera se pierde: el gestor lo cierra antes.
  void empezar(const CabeceraHistorial &c);
  // true desde empezar() (o una lectura sin cierre) hasta cerrar() u olvidar().
  bool activo() const { return activo_; }
  const CabeceraHistorial &cabecera() const { return cab_; }
  // El número de su fichero y la placa (los pone el .ino al crearlo).
  void poner_numero(uint32_t n, uint32_t uid) {
    cab_.n = n;
    cab_.uid = uid;
  }

  // Apunta e al final. false (y nada) si no está activo, si ya no cabe o si es de los que
  // la reserva no deja (Cambio, Efecto, Empieza, Pasar y Corregir desde
  // HISTORIAL_EVENTOS_MAX - HISTORIAL_RESERVA).
  bool apuntar(const Evento &e);
  // true desde que la reserva ya no deja apuntar cambios.
  bool lleno() const { return disponible() && n_ >= max_ - HISTORIAL_RESERVA; }

  // TURNO ATRÁS (decisión 8b): quita el último Pasar y todo lo de detrás. Devuelve cuántos
  // Cambio se han quitado, o -1 si no había ningún Pasar. Si se quita algo ya escrito en la
  // flash, el fichero hay que reescribirlo (reescribir()).
  int deshacer_pasar();
  // Cuántos Cambio hay (en la pausa: "87 CAMBIOS") y cuántos detrás del último Pasar.
  int cambios() const;
  int cambios_desde_pasar() const;

  // Apunta el cierre c y deja de estar activo; antes avisa (al_cerrar) para que el .ino lo
  // lleve a la flash. Sin estar activo, nada.
  void cerrar(const Cierre &c);
  bool cerrado() const { return cerrado_; }
  const Cierre &cierre() const { return cierre_; }
  // Lo deja sin nada y sin activo (no avisa).
  void olvidar();

  int eventos() const { return n_; }
  // El evento i (0 el primero); fuera de rango, uno vacío.
  const Evento &evento(int i) const;
  // Cuántos van ya en la flash (los demás se añaden en el próximo guardado).
  int escritos() const { return escritos_; }
  void marcar_escritos(int k);
  // true si el fichero de la flash ya no casa con lo de aquí (TURNO ATRÁS quitó algo
  // escrito, o se leyó con un resto que no vale) y hay que reescribirlo entero.
  bool reescribir() const { return reescribir_; }
  void marcar_reescribir() { reescribir_ = true; }
  // Si hay algo que merece un fichero (decisión 7): un Cambio, un Pasar o un Valor.
  bool con_algo() const;

  // En qué evento ha caído j por última vez sin volver detrás (su Fuera), o -1.
  int eliminado_en(int j) const;
  // Cuántas veces ha empezado de cero (empezar, olvidar o una lectura): el .ino lo mira para
  // saber si lo que ya ha contado por el Serial es de este.
  uint32_t serie() const { return serie_; }

  // Para historial_leer().
  friend struct LectorHistorial;

private:
  Evento *ev_ = nullptr;
  int max_ = 0;
  int n_ = 0;
  int escritos_ = 0;
  bool activo_ = false;
  bool cerrado_ = false;
  bool reescribir_ = false;
  uint32_t serie_ = 0;
  CabeceraHistorial cab_;
  Cierre cierre_;
  AvisoHistorial aviso_ = nullptr;
  void *aviso_ctx_ = nullptr;
};

// El cierre de la partida p con su historial h: el resultado, quién cayó y en qué orden (por
// sus Fuera, y detrás los que han perdido sin Fuera apuntado), los finales del contador
// principal y lo demás tal cual. Paso 71: con marcas (los marcadores de la partida), también
// cómo acabaron; sin ellas (nullptr), vacíos.
Cierre historial_hacer_cierre(const Historial &h, const Partida &p, EstadoCierre e, int empezo,
                              int turnos, uint32_t dur_s, const EstadoMarcadores *marcas = nullptr);

// Las líneas del fichero, con su '\n' y el '\0' (snprintf). Devuelven los bytes sin el '\0',
// o 0 si no cabe en tam (buf queda vacío).
size_t historial_linea_cabecera(const CabeceraHistorial &c, char *buf, size_t tam);
size_t historial_linea_evento(const Evento &e, char *buf, size_t tam);
size_t historial_linea_cierre(const Cierre &c, char *buf, size_t tam);

// Cómo ha ido leer un fichero (historial_leer).
struct LecturaHistorial {
  bool cabecera = false;       // la primera línea es una cabecera que vale
  bool formato_nuevo = false;  // es de un formato mayor: no se lee nada más
  int eventos = 0;             // los que valen, en orden (con h sin búfer, se cuentan igual)
  bool cierre = false;         // la última línea que vale es el cierre
  size_t bytes = 0;            // hasta el final de la última línea que vale
  bool resto = false;          // detrás hay bytes que no valen (una línea cortada o mala)
  uint32_t ultimo_s = 0;       // el tiempo y el turno del último evento que vale
  int ultimo_turno = 0;
};

// Lee un fichero (datos, n bytes): la cabecera y luego cada línea, hasta la primera que no
// vale. Deja en h la cabecera, los eventos (los que quepan en su búfer), el cierre si lo
// hay, los escritos (todos los leídos) y activo si no hay cierre; con resto, reescribir.
// Vale cada línea con su JSON (un objeto, con "e" y los campos de su tipo, en sus rangos:
// jugador de los de la cabecera, contador de los suyos, rival distinto del jugador, valor en
// JUEGO_VALOR_MIN..JUEGO_VALOR_MAX, turno hasta TURNOS_NUMERO_MAX y el tiempo sin bajar
// salvo en un Reanuda); con def de la misma huella, también el valor en el rango de su
// contador. Nada detrás del cierre.
LecturaHistorial historial_leer(const char *datos, size_t n, const DefinicionJuego *def,
                                Historial &h);

// El valor que dice h de la casilla (j, contador, rival): el del último Cambio, Efecto o Valor
// de ella, o inicio si no hay.
int historial_valor(const Historial &h, int j, int contador, int rival, int inicio);

// Al reanudar tras un reinicio (paso 60.4): apunta un Reanuda (en t_s y turno) y un Valor por
// cada casilla activa de p que no vale lo que dice h (lo que se cambió y no llegó a la flash).
// Devuelve cuántos Valor ha apuntado.
int historial_reanudar(Historial &h, const Partida &p, uint32_t t_s, int turno);

// Paso 71: lo que dicen los eventos Marcador de h de los marcadores de def, desde vacíos (como al
// empezar la partida): el dueño de cada marca, el valor de cada estado y quién tiene cada sí/no.
EstadoMarcadores historial_estado_marcadores(const Historial &h, const DefinicionJuego &def);

// Paso 71, al reanudar (detrás de historial_reanudar): un Marcador por cada marcador de def cuyo
// estado en e (lo guardado en la NVS, que manda) no casa con lo que dicen los eventos (lo que
// cambió y no llegó a la flash); en un sí/no, uno por cada jugador que no casa. Así el que lea
// el fichero llega al mismo estado que la placa. Devuelve cuántos ha apuntado.
int historial_marcadores(Historial &h, const DefinicionJuego &def, const EstadoMarcadores &e,
                         uint32_t t_s, int turno);

// Para el Serial (en español): el evento i de h, y si es un Cambio con su Efecto detrás, los
// dos ("J2 > J1 CMDR +3 (VIDAS 37), T7, 12:04", "J1 VIDAS -5 = 35, 3:10", "pasa a J3 (T8),
// turno 1:52", "fuera J4", "vuelve J4", "fin: gana J1", "fin: empate", "corregir", "se
// reanuda", "valor J1 VIDAS = 35" y, desde el paso 71, "MONARCA a J2 (de J1)", "DIA Y NOCHE =
// NOCHE", "BENDICION J3 si"). Devuelve cuántos eventos ha contado (1 o 2; 0 fuera de rango). Los
// nombres de los contadores, la etiqueta de la mesa de def; los de los marcadores, su nombre.
int historial_texto(const Historial &h, int i, const DefinicionJuego &def, char *buf,
                    size_t tam);

// "12:04" o "1:02:03" (s segundos), como formato_duracion de ui/formato_turno (aquí, sin ui/).
void historial_duracion(uint32_t s, char *buf, size_t tam);
