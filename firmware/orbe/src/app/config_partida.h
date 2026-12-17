// config_partida.h — Cómo es la partida: cuántos jugadores, con cuántas vidas y qué
// contadores se usan. La de NUEVA PARTIDA se cambia en la pantalla FORMATO
// (config_sumar) y se guarda en la flash; más adelante podrá rellenarla la web.
// No depende de Arduino ni de ESP-IDF: así se puede probar en el PC (pruebas/).

#pragma once

#include <stdint.h>

#include "juego.h"
#include "nombres.h"

constexpr int JUGADORES_MIN = 1;   // desde la 0.85 (paso 85.2): la partida de uno, vista SOLO
constexpr int JUGADORES_MAX = 4;   // tamaño de los arrays de Partida y Jugador
// Con menos de estos no hay mesa: las tablas de las vistas de mesa (FRENTE, MESA, LISTA, FOCO y
// DOS Y DOS: asientos, filas, tarjetas, glifos y huecos de los nombres) y el sorteo y la ruleta
// empiezan aquí, y a ellos no debe llegar un 1 (la partida de uno solo la pinta SOLO).
constexpr int MESA_JUGADORES_MIN = 2;
static_assert(MESA_JUGADORES_MIN > JUGADORES_MIN && MESA_JUGADORES_MIN <= JUGADORES_MAX,
              "config_partida.h: MESA_JUGADORES_MIN");
static_assert(NOMBRES_JUGADORES == JUGADORES_MAX, "app/nombres.h: NOMBRES_JUGADORES");

// Cómo se ve la partida: qué jugadores salen a la vez y cómo se colocan. Se elige en
// FORMATO (VISTA) y va con cada partida. Se llama así y no "vista" porque ya hay
// vistas de LVGL (ui/vista_mesa, vista_lista, vista_foco).
// El orden es el número que se guarda (app/guardado): las nuevas solo se añaden al
// final, nunca entre medias ni reordenando.
enum class Disposicion : uint8_t {
  Frente,   // dos a dos, cara a cara (la de serie)
  Uno,      // reservado (paso 72): ya no se elige; una config o partida guardada con él pasa a
            // FOCO al leerla (config_sin_uno). Un jugador cada vez, a pantalla completa
  Lista,    // una fila por jugador, de arriba abajo, con el anillo repartido en tramos
  Foco,     // la franja del de arriba y las tarjetas de los demás (paso 69.6; hasta el
            // 69.5, la celda del foco y los demás en burbujas alrededor)
  Alrededor,   // como FRENTE, pero cada sector girado hacia su jugador: alrededor de la
               // mesa ("MESA" en pantalla; aquí no, para no confundirla con ModoPartida::Mesa
               // ni con VistaMesa, que también la pinta)
  DosYDos,     // mesa cuadrada (paso 51): con 4, dos jugadores por lado, cada mitad como
               // FRENTE y la de arriba girada 180°; con 2 y 3, igual que MESA (desde el paso
               // 85.1 solo vale con 4: con menos se corrige a MESA)
  Solo,        // paso 85.2: la partida de un jugador, a pantalla completa. Solo vale con 1
               // jugador y es la única que vale con 1 (vista_vale)
};
constexpr int DISPOSICIONES = 7;   // cuántas hay hechas: 0..DISPOSICIONES - 1

// Con cuántos jugadores vale cada vista (paso 85.1): el único sitio de los rangos. Los fija el
// firmware y la web los lee (forma `constexpr int X = N;`). MESA es Disposicion::Alrededor. LISTA,
// FOCO y MESA dicen 6 porque su sitio no se acaba en 4; hoy el tope real lo pone JUGADORES_MAX.
// UNO está reservada y no vale con ninguno. SOLO (paso 85.2) solo con 1, y con 1 solo ella.
constexpr int VISTA_FRENTE_MIN = 2;
constexpr int VISTA_FRENTE_MAX = 4;
constexpr int VISTA_LISTA_MIN = 2;
constexpr int VISTA_LISTA_MAX = 6;
constexpr int VISTA_FOCO_MIN = 2;
constexpr int VISTA_FOCO_MAX = 6;
constexpr int VISTA_MESA_MIN = 2;
constexpr int VISTA_MESA_MAX = 6;
constexpr int VISTA_DOSYDOS_MIN = 4;
constexpr int VISTA_DOSYDOS_MAX = 4;
constexpr int VISTA_SOLO_MIN = 1;
constexpr int VISTA_SOLO_MAX = 1;

// true si la vista d se puede usar con ese número de jugadores (la tabla de arriba). Pura.
// Cada número de jugadores tiene al menos una vista (con 1, SOLO; con 2 o más, MESA).
bool vista_vale(Disposicion d, int jugadores);

// Cuántos colores puede llevar un jugador (paso 32): los de la paleta del tema (ui/tema,
// TEMA_PALETA). Aquí solo va el índice; qué color es lo dice el tema.
constexpr int CONFIG_COLORES = 8;

// Lo que se elige antes de empezar: cuántos jugadores, un valor por cada contador de la
// definición del juego que tenga ajuste (DefContador::ajuste) y cómo se ve. Sin la
// definición los valores no dicen nada: se crea con config_de_serie(def) o
// config_preset(def, id), y ConfigPartida{} solo sirve para rellenarla entera después.
struct ConfigPartida {
  int jugadores = JUGADORES_MAX;   // JUGADORES_MIN..JUGADORES_MAX (y los del juego)
  // Por contador, en el orden de la definición: con ajuste Inicio, con qué empieza (las
  // vidas de inicio); con Activable, 1 si se juega con él y 0 si no (veneno,
  // impuesto, comandante); sin ajuste, 0.
  int ajustes[CONTADORES_MAX] = {};
  // Los marcadores activables (paso 70.1): el bit m, 1 si se juega con el marcador m (en el orden
  // de la definición). Solo cuentan los que tienen ajuste; los demás bits, a 0 (siempre activos:
  // config_marcador_activo). Un byte basta: contadores + marcadores <= 8 (ReglaJuego::
  // HuecosRadial), así que nunca hay más de 4 marcadores.
  uint8_t marcadores = 0;
  Disposicion disposicion = Disposicion::Frente;   // cómo se ve la partida
  // El color de cada jugador, un índice de la paleta (0..CONFIG_COLORES - 1), siempre
  // distintos entre los 4 (también los que no juegan: así, al subir de jugadores, el que
  // entra ya tiene uno que no choca). De serie, J1..J4 = 0..3.
  uint8_t colores[JUGADORES_MAX] = {0, 1, 2, 3};
  // TURNOS (paso 59): si la partida lleva turnos (quién juega, PASAR y su reloj; app/turnos).
  // Aquí, NO: es lo que queda al leer una config v4, que no lo guardaba. La de serie
  // (config_de_serie) lo pone en SÍ desde el paso 65; ningún juego lo cambia (el JSON no lo dice).
  bool turnos = false;
  // Los nombres (paso 62, app/nombres): uno por jugador, "" sin nombre (se ve "Jn"). Van en la
  // RAM con la config pero NO en sus bytes ni en los de la partida (app/guardado): se guardan
  // en su propia clave ("nombres"). Válidos y, entre los que juegan, distintos
  // (config_normalizada_comun); los de los que no juegan se quedan (son los que tendrán si
  // entran). Como los colores, se cambian en FORMATO para la próxima NUEVA PARTIDA.
  char nombres[JUGADORES_MAX][NOMBRE_TAM] = {};

  // Dos configuraciones son iguales si lo son campo a campo. "= default" (C++20) hace que
  // el compilador escriba esa comparación: si un día se añade un campo, entra solo.
  bool operator==(const ConfigPartida &) const = default;
};

// La de serie del juego: sus jugadores de serie y el de serie de cada ajuste, en FRENTE y
// con los colores 0..3. En Magic, la de Commander.
ConfigPartida config_de_serie(const DefinicionJuego &def);

// La de serie con lo que diga el preset id (jugadores y el valor de cada ajuste); con un
// id que el juego no tiene, la de serie.
ConfigPartida config_preset(const DefinicionJuego &def, const char *id);

// Commander: 4 jugadores, 40 vidas, veneno y daño de comandante (el preset "commander").
ConfigPartida config_commander(const DefinicionJuego &def);

// Estándar (duelo): 2 jugadores, 20 vidas, veneno y sin comandante (el preset
// "standard").
ConfigPartida config_estandar(const DefinicionJuego &def);

// Devuelve c con los valores dentro de rango: jugadores en [JUGADORES_MIN, JUGADORES_MAX]
// y en los del juego; cada ajuste Inicio en el rango de su ajuste (en Magic, las vidas en
// [1, 999]: empezar con 0 o menos sería empezar perdido), cada Activable a 0 o 1, y los
// demás a 0. Una disposición desconocida (p. ej. de un firmware más nuevo) se acota a
// [0, DISPOSICIONES - 1] y, si no vale con sus jugadores (vista_vale), pasa a MESA (con 1 jugador,
// a SOLO; paso 85.1), salvo UNO, que lleva config_sin_uno. Un color fuera de rango, o repetido con
// el de un jugador anterior, pasa al primer índice que no lleve ningún otro jugador.
ConfigPartida config_normalizada(const DefinicionJuego &def, ConfigPartida c);

// Lo de config_normalizada que no depende del juego: jugadores en [JUGADORES_MIN,
// JUGADORES_MAX], la disposición (y su corrección a una que valga con esos jugadores), los colores y (paso 62) los nombres: uno que no vale pasa a
// "", y entre los que juegan, uno igual al de uno anterior también (nombres_normalizar). Los
// ajustes, sin tocar.
ConfigPartida config_normalizada_comun(ConfigPartida c);

// Paso 84.4: true si en def se elige cuántos juegan (su mínimo y su máximo, acotados a
// [JUGADORES_MIN, JUGADORES_MAX], son distintos): solo entonces NUEVA PARTIDA tiene JUGADORES.
bool config_elige_jugadores(const DefinicionJuego &def);

// true si el contador indice se juega con c: el principal y los que no tienen ajuste
// Activable, siempre; los Activable, si su ajuste no es 0. false si indice no existe y, con 1
// jugador (paso 85.3), si es por rival (sin rivales no hay de quién).
bool config_contador_activo(const DefinicionJuego &def, const ConfigPartida &c, int indice);

// Paso 70.1: true si el marcador m se juega con c: sin ajuste, siempre; con ajuste (Activable),
// si su bit está puesto. false si m no existe. Va aquí y no en app/marcadores, que el oráculo de
// la web no enlaza.
bool config_marcador_activo(const DefinicionJuego &def, const ConfigPartida &c, int m);

// Con qué empieza el contador indice con c: su ajuste si es de Inicio, su inicio en la
// definición si no. 0 si indice no existe.
int config_contador_inicio(const DefinicionJuego &def, const ConfigPartida &c, int indice);

// Lo que se puede cambiar en la pantalla FORMATO: cada fila es una página. Salen de la
// definición del juego (paso 37), en este orden: JUGADORES, CONTADORES, VISTA y TURNOS
// (paso 59: SÍ/NO, como un contador activable; de serie, NO).
// JUGADORES (paso 62: GrupoJugadores) no se cambia con config_sumar: su página (un círculo
// por jugador) lleva a otra pantalla, CUÁNTOS (el número, Jugadores, que sí se cambia con
// config_sumar) y una página por jugador, con su color (config_color_sumar) y su nombre.
// Hasta el paso 62 el número era la página y los colores iban en otra fila, COLORES.
// CONTADORES (paso 39) tampoco: su página lleva a otra pantalla, una por contador con ajuste y,
// desde el paso 70.1, por marcador con ajuste, en el orden común (juego_orden: en Magic, VIDAS,
// VENENO, IMPUESTO, COMANDANTE, MONARCA, INICIATIVA, DÍA Y NOCHE y BENDICIÓN;
// config_contador_fila).
// Con 1 solo, FORMATO lleva ese directamente; con ninguno, nada.
// Juego (paso 48.8) no sale de la definición ni de config_fila: es la primera página de
// FORMATO, la que elige con qué juego se jugará, y la antepone el gestor de pantallas
// (ui/gestor_pantallas), que es quien sabe qué juegos hay. Va al final del enum, aunque
// se vea la primera, para no cambiar el número de los demás. config_sumar no la cambia.
// El número de cada uno no se guarda (paso 62: se quita Colores, decisión D12).
enum class TipoFilaFormato : uint8_t {
  Jugadores,        // el número (CUÁNTOS, dentro de JUGADORES)
  Contador,
  Vista,
  Contadores,
  Juego,
  Turnos,           // paso 59
  GrupoJugadores,   // paso 62: la página JUGADORES de FORMATO (entra en CUÁNTOS y en cada uno)
  Modo,             // paso 65: MODO, la primera tras JUEGO si el juego trae modos
  Marcador,         // paso 70.1: un marcador activable, dentro de CONTADORES (SÍ/NO, como VENENO)
};

struct FilaFormato {
  TipoFilaFormato tipo = TipoFilaFormato::Jugadores;
  int contador = -1;   // con Contador, su índice en la definición (-1: ninguno)
  int marcador = -1;   // paso 70.1: con Marcador, su índice en la definición (-1: ninguno)

  bool operator==(const FilaFormato &) const = default;
};

// Cuántas filas puede tener FORMATO como mucho: MODO (paso 65, si el juego trae modos),
// JUGADORES, CONTADORES (o el único que haya), VISTA y TURNOS (paso 62: sin COLORES; paso 65:
// sin TURNOS en un juego que no tiene, "turns": "none").
constexpr int CONFIG_FILAS_MAX = 5;

// Cuántas páginas tiene CONTADORES: los contadores de def con ajuste y, desde el paso 70.1, los
// marcadores con ajuste (Magic: 4 + 4). Como mucho JUEGO_RADIAL_HUECOS (8).
int config_contadores(const DefinicionJuego &def);

// La fila de la i-ésima página de CONTADORES de def, en el orden común (juego_orden, paso 70.1):
// {Contador, c} o {Marcador, -1, m}. Fuera de [0, config_contadores(def)), {Contador, -1}.
FilaFormato config_contador_fila(const DefinicionJuego &def, int i);

// Paso 72.6: las páginas de CONTADORES en la pausa: las de config_contador_fila pero solo con los
// contadores Activable y los marcadores con ajuste (los Inicio, como VIDAS, no se cambian a mitad
// de partida). En el mismo orden común. Cuántas hay (0 en FaB, Lorcana, Pokémon y Riftbound: la
// pausa no lleva CONTADORES) y la i-ésima ({Contador, -1} si i no existe).
int config_activables(const DefinicionJuego &def);
FilaFormato config_activable_fila(const DefinicionJuego &def, int i);

// Cuántas filas tiene FORMATO con la definición def (Magic: 5). Depende de si trae modos
// (MODO, paso 65) y de cuántos contadores tienen ajuste: con 0, sin fila; con 1, esa misma
// (un submenú de una página sería un toque de más); con 2 o más, CONTADORES, que entra en
// su submenú.
int config_filas(const DefinicionJuego &def);

// La fila i de FORMATO con def: MODO (si hay modos), JUGADORES (GrupoJugadores), los
// contadores, VISTA y TURNOS. Fuera de [0, config_filas(def)) da una de contador sin contador
// ({Contador, -1}): sin rótulo ni valor.
FilaFormato config_fila(const DefinicionJuego &def, int i);

// El modo (paso 65) que lleva c con def: el índice del primero de def.presets con sus mismos
// jugadores y el mismo valor en cada contador con ajuste (y, desde el paso 70.1, en cada marcador
// que nombra: los que no nombra dan igual), o -1 si ninguno (PERSONALIZADO).
// No se guarda: se deduce cada vez. c se normaliza antes.
int config_modo(const DefinicionJuego &def, const ConfigPartida &c);

// Pone en c el modo p de def: sus jugadores, el valor de cada contador con ajuste y el de los
// marcadores que nombra (paso 70.1; los demás, como estaban). Lo demás (vista, colores, nombres,
// turnos) no cambia. Con p fuera de rango, nada. Normaliza c.
void config_poner_modo(const DefinicionJuego &def, ConfigPartida &c, int p);

// Qué ha pasado al cambiar un ajuste. Como ResultadoSuma (partida.h) pero sin Letal,
// que aquí no tiene sentido. Es un tipo aparte porque partida.h incluye este fichero:
// usar aquí ResultadoSuma haría que cada cabecera necesitase a la otra.
enum class ResultadoAjuste {
  SinCambio,   // pasos == 0: no se ha pedido nada
  Cambio,      // el ajuste ha cambiado
  Tope,        // se ha llegado a un límite, o ya se estaba en él (puede haber cambiado algo)
};

// Cambia la fila f de c con pasos de la rueda (+ = más), saturando en sus límites:
// - Jugadores, de 1 en 1 en [JUGADORES_MIN, JUGADORES_MAX] (y los del juego: 1 solo si el juego
//   lo admite, formato 9).
// - Contador, el ajuste de su contador (ver config_sumar_contador): en Magic, las vidas
//   de 1 en 1 en [1, 999]; veneno, impuesto y comandante, sí/no.
// - Marcador (paso 70.1), sí/no (config_sumar_marcador).
// - Vista, de 1 en 1 por las que valen con los jugadores de c (vista_vale: FRENTE, LISTA, FOCO, MESA
//   y, con 4, DOS Y DOS; con 1, solo SOLO; sin UNO desde el paso 72.3), sin dar la vuelta: como
//   JUGADORES, con tope en la primera y en la última.
// - Jugadores, Modo y Vista dejan la vista en MESA (Alrededor) si ya no vale con los jugadores que
//   quedan (DOS Y DOS con menos de 4, se ven igual), en SOLO si queda 1 y de SOLO a MESA si
//   vuelven a ser 2 o más (paso 85.1); no vuelve sola. config_poner_modo hace lo mismo.
// - GrupoJugadores no cambia nada: SinCambio (dentro, CUÁNTOS es Jugadores y cada color se
//   cambia con config_color_sumar).
// - Turnos, sí/no como un Activable: pasos > 0 SÍ, < 0 NO (Tope si ya estaba).
// - Juego, tampoco: la config no dice con qué juego se juega (lo elige el gestor).
// Devuelve Tope si choca con un límite, aunque se haya movido algo por el camino (como
// Partida::sumar y Carrusel::mover). Antes normaliza c (ver config_normalizada), para
// que un valor fuera de rango no se quede fuera.
ResultadoAjuste config_sumar(const DefinicionJuego &def, ConfigPartida &c, FilaFormato f,
                             int pasos);

// Paso 72.3: UNO ya no se elige. Si c lleva Disposicion::Uno, la pone en FOCO y devuelve true;
// si no, no toca nada y devuelve false. Pura: la llama el .ino al leer la config guardada.
bool config_sin_uno(ConfigPartida &c);

// Cambia el ajuste del contador indice con pasos de la rueda, saturando:
// - Inicio: pasos × su paso, en el rango del ajuste.
// - Activable: sí/no; pasos > 0 pone SÍ y pasos < 0 pone NO (da igual cuántos pasos). Si
//   ya estaba así, Tope: es su "límite".
// SinCambio con pasos == 0, sin ajuste o con un indice que no existe. Antes normaliza c.
ResultadoAjuste config_sumar_contador(const DefinicionJuego &def, ConfigPartida &c,
                                      int indice, int pasos);

// Paso 70.1: lo mismo con el marcador m (solo Activable: SÍ/NO, como VENENO).
ResultadoAjuste config_sumar_marcador(const DefinicionJuego &def, ConfigPartida &c, int m,
                                      int pasos);

// Cambia el color del jugador (0 = J1) con pasos de la rueda (+ = siguiente), dando la
// vuelta a la paleta: cada paso va al siguiente color que no lleve otro jugador activo
// (los c.jugadores primeros), así que dos que juegan nunca coinciden. Si cae en el de
// uno que no juega, se lo intercambian (el que no juega se queda el que tenía este).
// SinCambio con pasos == 0 o con un jugador que no juega (o fuera de rango); Cambio si
// no, también si da vueltas enteras y vuelve al mismo (nunca Tope: no hay límite). Antes
// normaliza c (config_normalizada_comun: los colores no dependen del juego).
ResultadoAjuste config_color_sumar(ConfigPartida &c, int jugador, int pasos);
// Paso 75 (colors.set): pone el color a ese jugador (0 = J1, de los JUGADORES_MAX, juegue o no);
// si lo lleva otro, se intercambian. false (sin tocar nada) con un jugador o un color fuera de
// rango. Antes normaliza c.
bool config_color_poner(ConfigPartida &c, int jugador, int color);
