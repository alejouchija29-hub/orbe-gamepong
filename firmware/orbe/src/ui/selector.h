// selector.h — El selector a pantalla completa (paso 69.3), sin LVGL: qué opciones lleva, dónde
// va cada una, a cuál toca un dedo, qué pinta y de qué color.
// Es la pieza común para elegir a un jugador encima de la partida: quién ataca a la víctima en
// UNO (tocar la píldora del paso 69.2 con dos o más rivales en pie), en la cabecera de LISTA
// (69.4) y, sin NADIE, en la de LISTA·COMANDANTE (69.5). Como el menú radial (paso 57): una pantalla del
// gestor (Pantalla::Selector) y una vista en lv_layer_top() (ui/vista_selector), con la
// partida debajo.
// De arriba abajo: el título (Texto::QuienAtaca, Montserrat 24, en SELECTOR_TITULO_DY) y un
// círculo de SELECTOR_LADO px por opción, centrado en selector_centro(): con 4, 2×2; con 3, en
// fila; con 2, juntos en el centro. Cada uno con el fondo de su jugador y el borde en su acento
// (tema_pildora, los de la píldora), y dentro "Jn" o el nombre (SitioNombre::Selector, "todos o
// ninguno", en la 20 o la 14). NADIE, en el negro con el borde gris de la píldora NADIE. El
// elegido, con el borde blanco de SELECTOR_BORDE_ELEGIDA px; el deducido del turno, apagado
// como la píldora deducida (LVGL no hace bordes discontinuos).
// Desde el paso 70.5 elige también a quién va un marcador del juego (desde su atajo del radial):
// una marca (PropositoSelector::Marca: todos los jugadores y NADIE; el que la tiene, con el borde
// blanco) o un sí/no (SiNo: todos, sin NADIE; los que lo tienen, con ✓: un círculo blanco con la
// marca dibujada con un lv_line). Los que han caído, atenuados como la deducida, pero se pueden
// elegir (el monarca puede quedarse en la mesa de alguien que ha perdido). El título es entonces
// el nombre del marcador, en la 24 o, si no cabe en SELECTOR_TITULO_ANCHO, en la 20 o la 14. Con 5
// opciones (4 jugadores y NADIE), dos arriba y tres abajo.
// Paso 72.4: también el valor de un estado del juego (PropositoSelector::Estado: DIA Y NOCHE): un
// círculo por valor (como mucho MARCADOR_VALORES_MAX) y NADA al final, así que caben en las 5
// posiciones de selector_centro(). Cada uno, en el negro (mesa_separador) con el borde en el tono
// del valor; arriba el icono de 32 px (los del botón, src/recursos/boton) en ese tono y debajo el
// nombre en la 14, en el texto. NADA, como NADIE: negro con el borde gris. El de ahora (o NADA, si
// no hay valor), con el borde blanco. El título es el nombre del marcador.
// No depende de LVGL: se prueba en el PC (pruebas/prueba_selector.cpp).

#pragma once

#include <stdint.h>

#include "../app/idioma.h"
#include "../app/marcadores.h"
#include "../app/nombres.h"
#include "../app/partida.h"
#include "ancho_texto.h"
#include "navegacion.h"
#include "tema.h"

// Para qué se abre.
enum class PropositoSelector : uint8_t {
  Atacante,        // quién ataca a la víctima de la fila, en un contador atribuible (NADIE o un
                   // rival; UNO, paso 69.3, y la cabecera de LISTA, 69.4)
  AtacanteRival,   // quién ataca en un contador por rival (paso 69.5, la cabecera de
                   // LISTA·COMANDANTE): cualquiera en pie, también la víctima, y sin NADIE (uno
                   // por rival siempre tiene atacante: el rival de la fila)
  Marca,           // paso 70.5: a quién pasa una marca (todos y NADIE)
  SiNo,            // paso 70.5: quién tiene un sí/no (todos, sin NADIE; desde el 72.2 se cierra al tocar, como Marca)
  Estado,          // paso 72.4: el valor de un estado (uno por valor y NADA)
};

// Todos los jugadores y NADIE (paso 70.5: una marca; hasta el 69, NADIE y hasta 3 rivales).
constexpr int SELECTOR_OPCIONES_MAX = JUGADORES_MAX + 1;
// El círculo de cada opción, su borde (el de elegida, más ancho) y lo que se toca a su alrededor.
constexpr int SELECTOR_LADO = 88;
constexpr int SELECTOR_BORDE = 2;
constexpr int SELECTOR_BORDE_ELEGIDA = 3;
constexpr int SELECTOR_TOQUE_R = 50;
// Hasta dónde llega lo de más lejos (los círculos con su borde), del centro de la pantalla.
constexpr int SELECTOR_RADIO_MAX = 166;
// El título: centro de su línea (Montserrat 24) y su búfer (en bytes: ¿ y É ocupan 2).
constexpr int SELECTOR_TITULO_DY = -110;
constexpr int SELECTOR_TITULO_TALLA = 24;
constexpr int SELECTOR_TITULO_TAM = 32;
// Paso 70.5: lo más ancho que puede ser el título (el nombre de un marcador), en px de avance: la
// cuerda a r 170 en lo alto de su línea (y −122), con margen.
constexpr int SELECTOR_TITULO_ANCHO = 230;
// El ✓ de un sí/no (paso 70.5): un círculo blanco de SELECTOR_MARCA_LADO px en lo alto a la
// derecha de la opción (su centro, a SELECTOR_MARCA_DX, SELECTOR_MARCA_DY del de la opción),
// dentro con la marca en el negro, de SELECTOR_MARCA_TRAZO px.
constexpr int SELECTOR_MARCA_LADO = 26;
constexpr int SELECTOR_MARCA_DX = 30;
constexpr int SELECTOR_MARCA_DY = -30;
constexpr int SELECTOR_MARCA_TRAZO = 3;
// Paso 72.4, un círculo de un estado: el centro del icono (32 px) y el de la línea del nombre
// (Montserrat 14), respecto al centro del círculo, y lo más ancho que puede ser el nombre: la
// cuerda del círculo (radio 44) a la altura del pie de la línea (dy 20 + 9), menos el borde y un
// margen.
constexpr int SELECTOR_ESTADO_ICONO_DY = -14;
constexpr int SELECTOR_ESTADO_NOMBRE_DY = 20;
constexpr int SELECTOR_ESTADO_NOMBRE_ANCHO = 58;
// El texto de cada círculo, en la 20 o en la 14, y cuánto sube respecto al centro del círculo
// para que las mayúsculas (con la cola de la 'Q') queden centradas.
constexpr int SELECTOR_TALLA = 20;
constexpr int SELECTOR_TALLA_PEQUENA = 14;
constexpr int SELECTOR_TEXTO_DY_20 = -2;
constexpr int SELECTOR_TEXTO_DY_14 = -1;
// "NO ONE", un nombre o "Jn", y '\0'; con un estado (paso 72.4), el nombre de un valor.
constexpr int SELECTOR_TEXTO_TAM =
    NOMBRE_TAM + 4 > JUEGO_TEXTO_MAX + 1 ? NOMBRE_TAM + 4 : JUEGO_TEXTO_MAX + 1;

// Una opción: el jugador (-1: NADIE), si es la elegida ahora (borde blanco) y si es la deducida
// del turno (apagada).
struct OpcionSelector {
  int jugador = -1;
  bool elegida = false;
  bool deducida = false;   // también (paso 70.5) un caído, en una marca o un sí/no
  bool marcada = false;    // paso 70.5: un sí/no que tiene (✓)
  // Paso 72.4, solo en un estado: el índice del valor (-1: NADA, y entonces lo demás no vale), su
  // icono (centro_icono_indice; -1 sin icono), su tono y su nombre (el del juego).
  int valor = -1;
  int icono = -1;
  TonoContador tono = TonoContador::Vidas;
  char nombre[JUEGO_TEXTO_MAX + 1] = "";
  bool operator==(const OpcionSelector &) const = default;
};

struct ListaSelector {
  int n = 0;
  OpcionSelector op[SELECTOR_OPCIONES_MAX];
  bool operator==(const ListaSelector &) const = default;
};

// Quién ataca a la víctima victima de la partida p: NADIE (con con_nadie) y cada rival en pie,
// en orden de jugador, sin la víctima (con victima -1, todos los que siguen en pie: la de
// LISTA·COMANDANTE, paso 69.5, sin NADIE). quien es el atacante de ahora (GestorPantallas::atacante()): elegido (o NADIE, sin
// nadie), con el borde blanco; deducido del turno, apagado.
ListaSelector selector_atacante(const Partida &p, int victima, AtacanteFila quien,
                                bool con_nadie = true);

// Paso 70.5: a quién va el marcador m (una marca o un sí/no) de la partida p con los marcadores e:
// cada jugador, en orden, y con una marca, NADIE al final. El que tiene la marca, elegida; los que
// tienen el sí/no, marcada; los que han caído, deducida (atenuados).
ListaSelector selector_marcador(const Partida &p, const EstadoMarcadores &e, int m);

// Paso 72.4: los valores del estado m (de la definición def con los marcadores e) y NADA: una opción por
// valor, en su orden, y NADA al final (valor -1). La de ahora va elegida (NADA, sin valor). Vacía
// si m no es un estado.
ListaSelector selector_estado(const DefinicionJuego &def, const EstadoMarcadores &e, int m);

// El centro del círculo k de n (2 a 5), en px respecto al centro de la pantalla (+y abajo):
// con 5 (paso 70.5), (±52, −40) arriba y (−96, +56), (0, +56) y (96, +56) abajo; con 4, (±58, −30)
// y (±58, +72); con 3, (−96, 0), (0, 0) y (96, 0); con 2, (±52, 0); con 1, (0, 0). Fuera de
// rango, (0, 0).
struct PuntoSelector {
  int x = 0;
  int y = 0;
  bool operator==(const PuntoSelector &) const = default;
};
PuntoSelector selector_centro(int n, int k);

// La opción de n que toca un dedo en (x, y): la de centro más cercano, si está a
// SELECTOR_TOQUE_R px o menos; -1 si ninguna.
int selector_opcion_en(int n, int x, int y);

// Lo que pinta una opción.
struct OpcionPaginaSelector {
  PuntoSelector pos;                       // el centro del círculo
  char texto[SELECTOR_TEXTO_TAM] = "";     // "J3", "ANA", "NADIE"
  int talla = SELECTOR_TALLA;              // 20 o 14
  int texto_dy = SELECTOR_TEXTO_DY_20;     // el centro de la línea, respecto al del círculo
  int color = 0;                           // el del jugador (índice de la paleta)
  bool nadie = false;
  bool elegida = false;
  bool deducida = false;
  bool marcada = false;                    // paso 70.5: con ✓
  int icono = -1;                          // paso 72.4: el de un valor (de 32 px); -1 sin icono
  TonoContador tono = TonoContador::Vidas; //   y su tono
  bool operator==(const OpcionPaginaSelector &o) const;
};

struct PaginaSelector {
  char titulo[SELECTOR_TITULO_TAM] = "";
  int titulo_dy = SELECTOR_TITULO_DY;
  int titulo_talla = SELECTOR_TITULO_TALLA;   // paso 70.5: 24, 20 o 14
  int n = 0;
  OpcionPaginaSelector op[SELECTOR_OPCIONES_MAX];
  bool operator==(const PaginaSelector &o) const;
};

// Lo que pinta el selector l con el propósito p, con los jugadores (colores y nombres) de c,
// en el idioma i. Los nombres, medidos con ancho ("todos o ninguno", SitioNombre::Selector; sin
// ancho, "Jn" en la 20). NADIE, en la talla de los nombres (la 20 si van "Jn") si cabe en el
// hueco de esa talla; si no, en la 14 ("NO ONE" no cabe en la 20).
// Con una marca, un sí/no (paso 70.5) o un estado (72.4), el título es el nombre del marcador
// (titulo; nullptr, ""). Con un estado, NADA (valor -1) en la talla de NADIE y cada valor con su
// icono, su tono y su nombre en la 14.
PaginaSelector pagina_selector(const ListaSelector &l, PropositoSelector p, const ConfigPartida &c,
                               Idioma i, AnchoTexto ancho, const char *titulo = nullptr);

// Sus colores (0xRRGGBB) en el tema t: el velo (mesa_separador a selector_velo_opa), el título
// (el texto) y cada círculo: fondo, borde (y su ancho) y texto, los de tema_pildora() con su
// jugador, deducida o NADIE; la elegida, con el borde en el texto (blanco) y más ancho.
struct ColoresOpcionSelector {
  uint32_t fondo = 0;
  uint32_t borde = 0;
  uint32_t texto = 0;
  int borde_ancho = SELECTOR_BORDE;
  uint32_t icono = 0;       // paso 72.4: el icono de un valor, en su tono (con su opacidad)
  uint8_t icono_opa = 255;
  bool operator==(const ColoresOpcionSelector &) const = default;
};
struct ColoresSelector {
  uint32_t velo = 0;
  uint8_t velo_opa = 0;
  uint32_t titulo = 0;
  uint32_t marca_fondo = 0;   // paso 70.5: el círculo del ✓, en el texto (blanco)
  uint32_t marca_trazo = 0;   //   y su marca, en el negro de las rayas
  ColoresOpcionSelector op[SELECTOR_OPCIONES_MAX];
  bool operator==(const ColoresSelector &) const = default;
};
ColoresSelector colores_selector(const PaginaSelector &p, const Tema &t);
