// radial.h — El menú radial (paso 57), sin LVGL: qué opciones lleva, dónde va cada una y a
// cuál se ha tocado. Se abre en la partida tocando el botón (el círculo del centro en FRENTE,
// MESA y DOS Y DOS; el de abajo en UNO, LISTA y FOCO: partida_boton_en, ui/mesa) y se pinta
// encima de ella (ui/pagina_radial, ui/vista_radial).
// Las opciones, desde el paso 70 en UN SOLO ANILLO (decisión del autor: «todo son iconos»; hasta
// el 69 eran dos semicírculos, los contadores arriba y los atajos abajo). En este orden:
// - los contadores activos del juego (config_contador_activo; COMANDANTE es una sola entrada) y
//   un atajo por cada marcador activo (paso 70: el monarca, el día y la noche…; desde el 70.1,
//   solo los que están en SÍ en FORMATO, config_marcador_activo), en el orden común (paso 70.1,
//   juego_orden: el de "order" o, sin él, primero los contadores y luego los marcadores), con el
//   principal siempre el primero;
// - con TURNOS, PASAR (paso 59); DADO y AL AZAR; con scrolls en el juego activo e impresora
//   recordada, SCROLLS (paso 80: abre su lista, y mantener vuelve a la partida); y MENÚ.
// Las n se reparten por igual: la primera arriba (-90°) y las demás en el sentido de las agujas,
// a 360/n grados (con 7, cada 51,4°; con 13, cada 27,7°). La posición sale solo del índice en la
// lista y de n: así, el día que haya más de 12 se podrán hacer páginas de 12 sin cambiar la
// navegación (la rueda seguiría recorriendo la lista). Las páginas no se hacen ahora: con
// contadores + marcadores <= 8 (ReglaJuego::HuecosRadial) y los 5 atajos fijos (PASAR y SCROLLS,
// solo a veces), nunca pasan de 13.
// Los ángulos, con la convención de ui/mesa (0° a las 3 y en el sentido de las agujas, 90°
// abajo). En el sentido de la rueda el orden es el de la lista y vuelta a empezar: la marca da
// la vuelta (decisión del autor: sin tope en el radial). Siempre derecho, en todas
// las vistas (retoque del paso 59): mira a la placa, como lo que abre (DADO, AL AZAR, la pausa);
// lo de la mesa (sectores, números, el icono del centro, "Tn") es lo que mira al jugador.
// Medidas: el centro de cada icono a RADIAL_ICONO_R; el disco de la marca, de RADIAL_MARCA_R
// de radio (de r 102 a 154); el disco del centro, de RADIAL_CENTRO_R (con su borde de
// RADIAL_CENTRO_BORDE). Con 13 (lo peor, RADIAL_OPCIONES_MAX; paso 80, con los iconos de r 128 a
// 138 para no perder separación), dos iconos vecinos quedan a 66 px de centro a centro: dos discos
// de marca dejan 13,2 px entre ellos con los centros en px enteros (con 12 y r 128 eran 14, el peor
// caso de los dos semicírculos); prueba_radial lo mide con todos (13 o más).
// El toque (radial_toque): a menos de RADIAL_CENTRO_TOQUE px, el centro (ejecuta la marcada);
// de RADIAL_ANILLO_DESDE a MESA_RADIO_CRISTAL, el icono de ángulo más cercano (sin zonas
// muertas: tocar solo marca, así que equivocarse no cuesta nada); lo demás, nada.
// No depende de nada más que de la partida, la navegación y ui/mesa: se prueba en el PC
// (pruebas/prueba_radial.cpp).

#pragma once

#include "../app/config_partida.h"
#include "../app/juego.h"
#include "../app/juego_validar.h"
#include "navegacion.h"

// Qué hace una opción al ejecutarla (tocar el centro con ella marcada).
enum class TipoOpcionRadial {
  Contador,   // ir a su fila (Navegacion::elegir_contador) y volver a la partida
  Dado,       // DADO (como en HERRAMIENTAS), y mantener vuelve a la partida
  AlAzar,     // la ruleta de QUIÉN EMPIEZA con los de la partida
  Menu,       // la pausa (como mantener en la partida)
  Pasar,      // paso 59, solo con TURNOS: el turno, al siguiente que sigue en pie
  Marcador,   // paso 70: un marcador del juego. Abre su selector: a quién (una marca o un
              // sí/no, 70.5) o su valor (un estado, 72.4); mantener solo cierra
  Scrolls,    // paso 80: la lista de scrolls del juego (como HERRAMIENTAS › SCROLLS), y
              // mantener en ella vuelve a la partida
};

struct OpcionRadial {
  TipoOpcionRadial tipo = TipoOpcionRadial::Contador;
  int contador = -1;   // con Contador, su índice en la definición; si no, -1
  int marcador = -1;   // paso 70: con Marcador, su índice en la definición; si no, -1
};

// Los atajos: uno por marcador (paso 70) y PASAR, DADO, AL AZAR, SCROLLS y MENÚ.
constexpr int RADIAL_ATAJOS_FIJOS = 5;
constexpr int RADIAL_ATAJOS_MAX = MARCADORES_MAX + RADIAL_ATAJOS_FIJOS;   // 9
// Contadores + marcadores <= JUEGO_RADIAL_HUECOS (8, juego_validar), y los 5 fijos: 13.
constexpr int RADIAL_OPCIONES_MAX = JUEGO_RADIAL_HUECOS + RADIAL_ATAJOS_FIJOS;   // 13

// Las opciones: los contadores y los marcadores en el orden común (contadores y marcadores de
// ellas; desde el paso 70.1 pueden ir mezclados) y luego los atajos fijos.
struct ListaRadial {
  int n = 0;
  int contadores = 0;
  int marcadores = 0;   // paso 70
  OpcionRadial op[RADIAL_OPCIONES_MAX];
  int atajos() const { return n - contadores; }   // los marcadores y los fijos
};

// Las del juego def con la config c (la de la partida): sus contadores y marcadores activos (paso
// 70; el orden y los inactivos, paso 70.1; los contadores solo si hay más de uno activo, paso
// 72.2: con uno solo no sale su icono) y, con TURNOS (paso 59), PASAR; DADO y AL AZAR (este, solo
// con 2 o más jugadores, paso 85.3); con
// scrolls (paso 80: el juego activo tiene alguno y hay impresora recordada; lo sabe el gestor),
// SCROLLS; y MENÚ. Si el juego no vale (más de JUEGO_RADIAL_HUECOS entre contadores y
// marcadores), los de más no entran: los atajos fijos siempre.
ListaRadial radial_opciones(const DefinicionJuego &def, const ConfigPartida &c,
                            bool scrolls = false);

// La que está marcada al abrir (R5): con PASAR, PASAR (paso 59: lo normal al abrirlo con
// turnos es pasar); si no, la del contador de la fila de nav (en una fila por rival, la del
// contador por rival); si no está (paso 72.2: con un solo contador activo no sale), el DADO.
int radial_inicial(const ListaRadial &l, const Navegacion &nav);

// Medidas, en px (ver arriba).
constexpr int RADIAL_ICONO_R = 138;   // paso 80 (antes 128): con 13, 13,2 px entre marcas
constexpr int RADIAL_MARCA_R = 26;
constexpr int RADIAL_CENTRO_R = 76;
constexpr int RADIAL_CENTRO_BORDE = 2;
constexpr int RADIAL_CENTRO_TOQUE = 84;
constexpr int RADIAL_ANILLO_DESDE = 92;
constexpr int RADIAL_CENTRO = -2;   // radial_toque: el centro
// El nombre de la marcada en el centro (ui/pagina_radial), en la Montserrat 24: como mucho
// tan ancho (su tinta, a r <= 72 en su línea, de y = -4 a +23, dentro del disco).
constexpr int RADIAL_NOMBRE_MAX = 136;

// El ángulo de la opción k sin girar, en décimas de grado ([0, 3600)); -1 fuera de rango.
int radial_angulo_d(const ListaRadial &l, int k);

// El centro del icono de la opción k, en px respecto al centro de la pantalla (redondeado);
// (0, 0) fuera de rango.
struct PuntoRadial {
  int x, y;
};
PuntoRadial radial_posicion(const ListaRadial &l, int k);

// A qué corresponde un toque en (x, y) (px respecto al centro, como Entrada): RADIAL_CENTRO, la
// opción k o -1 (ver arriba).
int radial_toque(const ListaRadial &l, int x, int y);
