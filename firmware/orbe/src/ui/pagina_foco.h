// pagina_foco.h — Lo que pinta FOCO (paso 69.6), sin LVGL.
// FOCO, la franja: arriba, en el fondo de su jugador, el "de arriba" (el que juega con TURNOS, o
// el último que se ha tocado o arrastrado; lo lleva GestorPantallas::arriba()), con su nombre (o
// "JUGADOR n"), el número del contador y su rótulo; el aro de arriba mide ese contador. Debajo,
// sobre negro, una tarjeta por cada uno de los demás, en el orden del turno (el siguiente en
// jugar, a la izquierda), con su nombre (o "Jn") en la 14 y su número en la 24. Dónde va cada
// cosa, ui/mesa (mesa_tarjeta, MESA_FOCO_*).
// La víctima elegida (en un contador atribuible, arrastrando del de arriba a ella o de ella al de
// arriba): su tarjeta crece (92 × 64, el número en la 32) con un borde blanco, una flecha en el
// color del de arriba baja hacia ella y la franja se atenúa (su fondo hacia el negro,
// tema_atenuado, y sus textos y el aro a opa_atenuado): la rueda cambia ya lo de la víctima, a
// cuenta del de arriba.
// Las cápsulas del cambio acumulado (ui/capsulas_cambio): la del de arriba en lugar del pie (que
// se oculta mientras); la de una tarjeta, encima de su nombre.
// En un contador por rival (COMANDANTE, paso 69.7): el de arriba es quien ataca (el rival de la
// fila) y la víctima es siempre una tarjeta (la del jugador de la navegación). Arriba, su
// principal (VIDAS), atenuado como cualquier franja con víctima: es contexto. El pie dice solo el
// contador ("COMANDANTE", su nombre, si cabe en PAGINA_FOCO_PIE_MAX; si no, su etiqueta de la
// mesa, "CMDR") y, con el aro (que mide lo que el de arriba le ha hecho a la víctima), va sin
// atenuar, en el tono del contador (el ámbar; rojo si ese daño es letal): es lo que cambia la
// rueda (PaginaFoco::pareja). Cada tarjeta enseña lo que el de arriba le ha hecho, en el tono del
// contador (TarjetaFoco::numero_tono; letal en rojo), opaco como el blanco de VIDAS: en FOCO las
// tarjetas no se apagan. La cápsula del cambio, una sola, en la tarjeta de la víctima
// (ui/capsulas_cambio): la de las vidas que pierde no se enseña.
// Con un solo jugador (paso 85.5, SOLO), la misma página sin tarjetas: PaginaFoco::solo, la franja
// a pantalla completa, el nombre, el número y el pie en MESA_SOLO_*_DY y el aro, el anillo entero
// (mesa_aro_solo()). Sus textos, en el fondo del color del jugador como la franja de FOCO.
// Hasta el paso 69.5, FOCO era la celda de UNO con los demás en burbujas (borrada en el paso 73).
// No depende de nada: se prueba en el PC (pruebas/prueba_pagina_foco.cpp).

#pragma once

#include "fila_marcas.h"

#include <stdint.h>

#include "../app/nombres.h"
#include "../app/partida.h"
#include "ancho_texto.h"
#include "capsulas_cambio.h"
#include "centro_mesa.h"
#include "formato_contador.h"
#include "mesa.h"
#include "navegacion.h"
#include "tema.h"

// Las fuentes (las enlaza ui/vista_foco): el número de arriba en montserrat_foco_96 (línea tan
// alta como su tinta, 70); en la tarjeta, la 24 (normal) o la 32 (elegida); los nombres, la 24
// arriba y la 14 en las tarjetas.
constexpr int PAGINA_FOCO_TALLA_NUMERO = 96;
constexpr int PAGINA_FOCO_NUMERO_ALTO = 70;
constexpr int PAGINA_FOCO_TALLA_TARJETA = 24;
constexpr int PAGINA_FOCO_TALLA_ELEGIDA = 32;
constexpr int PAGINA_FOCO_TALLA_NOMBRE = 24;
constexpr int PAGINA_FOCO_TALLA_NOMBRE_TARJETA = 14;
// El pie de uno por rival (paso 69.7), en la 24: el nombre del contador si mide esto o menos (con
// ancho; sin él, se da por bueno); si no, su etiqueta de la mesa. Centrado en MESA_FOCO_PIE_DY,
// queda a r < 145 (prueba_pagina_foco).
constexpr int PAGINA_FOCO_PIE_MAX = 280;
// Dentro de la tarjeta, los centros de sus etiquetas respecto a su centro: el nombre arriba y el
// número abajo (normal y elegida). Medido en prueba_pagina_foco: la tinta, a 5 px o más de los
// bordes (de dentro del borde blanco en la elegida).
constexpr int PAGINA_FOCO_TARJETA_NOMBRE_DY = -13;
constexpr int PAGINA_FOCO_TARJETA_NUMERO_DY = 9;
constexpr int PAGINA_FOCO_ELEGIDA_NOMBRE_DY = -17;
constexpr int PAGINA_FOCO_ELEGIDA_NUMERO_DY = 10;
// La flecha: una lv_line (el palo y las dos alas) en una caja de PAGINA_FOCO_FLECHA_CAJA ×
// (MESA_FOCO_FLECHA_ABAJO - MESA_FOCO_FLECHA_ARRIBA), centrada en la x de la elegida, de
// PAGINA_FOCO_FLECHA_TRAZO px con las puntas redondas.
constexpr int PAGINA_FOCO_FLECHA_TRAZO = 4;
constexpr int PAGINA_FOCO_FLECHA_CAJA = 16;
struct PuntoFlecha {
  int x, y;
};
constexpr int PAGINA_FOCO_FLECHA_PUNTOS_N = 5;
constexpr PuntoFlecha PAGINA_FOCO_FLECHA_PUNTOS[PAGINA_FOCO_FLECHA_PUNTOS_N] = {
  {8, 2}, {8, 10}, {2, 4}, {8, 10}, {14, 4},
};

// Una tarjeta: otro jugador, en el hueco k de mesa_tarjeta (k - 1 en PaginaFoco::tarjeta).
struct TarjetaFoco {
  int jugador = -1;
  int color = 0;                                  // su color (índice de la paleta)
  char nombre[NOMBRE_TAM] = "";                   // el nombre (SitioNombre::Tarjeta) o "Jn"
  char numero[FORMATO_CONTADOR_TAM] = "";
  bool elegida = false;                           // la víctima elegida
  bool letal = false;                             // el número en rojo (ha perdido; en uno por
                                                  // rival, ese valor es letal)
  TonoContador numero_tono = TonoContador::Vidas; // el del número sin letal ni meta (en uno por
                                                  // rival, paso 69.7, el del contador: ámbar)
  bool meta = false;                              // en oro (paso 49)
  bool perdido = false;                           // su nombre en rojo
  TarjetaMesa caja = {};                          // mesa_tarjeta (la elegida, más grande)

  bool operator==(const TarjetaFoco &o) const;
};

struct FlechaFoco {
  bool visible = false;
  int x = 0;       // la x de la tarjeta elegida
  int color = 0;   // el del de arriba (índice de la paleta)

  bool operator==(const FlechaFoco &o) const = default;
};

static_assert(FORMATO_ROTULO_TAM >= static_cast<size_t>(NOMBRE_TAM), "un nombre cabe en el rótulo");

struct PaginaFoco {
  int jugadores = 2;
  bool solo = false;                              // paso 85.5: un jugador; sin tarjetas, la franja
                                                  // llena la pantalla y todo va más repartido
                                                  // (MESA_SOLO_*), con el anillo de aro
  int arriba = 0;                                 // el de la franja
  int color = 0;                                  // su color (índice de la paleta)
  bool atenuada = false;                          // con víctima elegida
  char nombre[FORMATO_ROTULO_TAM] = "";           // el nombre (SitioNombre::Foco) o "JUGADOR n"
  bool perdido = false;                           // el de arriba ha perdido
  char numero[FORMATO_CONTADOR_TAM] = "";
  TonoContador tono = TonoContador::Vidas;        // el del número (Letal, Meta o el suyo)
  char pie[FORMATO_ROTULO_TAM] = "";              // el rótulo del contador
  TonoContador pie_tono = TonoContador::Vidas;    // el del rótulo y el aro (lo que mide el aro)
  bool pie_oculto = false;                        // la cápsula del de arriba va en su sitio
  bool pareja = false;                            // uno por rival (paso 69.7): el pie y el aro,
                                                  // de la víctima, sin atenuar
  TramoMesa aro = mesa_aro_foco();
  int llenado = 0;                                // lo lleno del aro, en milésimas
  int tarjetas = 0;                               // jugadores - 1
  TarjetaFoco tarjeta[JUGADORES_MAX - 1];
  FlechaFoco flecha;
  CapsulaPartida capsulas[CAPSULAS_CAMBIO_MAX];
  BotonPartida boton;
  // Paso 70.8: las marcas del de arriba, a la derecha de su nombre, y la primera de cada tarjeta,
  // en su esquina de arriba a la derecha (pagina_foco_poner_marcas).
  FilaMarcas marcas;
  FilaMarcas marcas_tarjeta[JUGADORES_MAX - 1];

  // Solo cuentan las tarjetas que hay.
  bool operator==(const PaginaFoco &o) const;
};

// La página de FOCO de la partida p con la navegación nav y el de arriba arriba (sin víctima,
// nav.jugador() == arriba; con ella, nav.jugador() es la víctima; en uno por rival, el de arriba
// es el rival de la fila y arriba no cuenta). Los rótulos, en el idioma i; capsulas, las de
// GestorPantallas::capsulas(); alerta y turno, los del botón (como en UNO); ancho mide los
// nombres ("todos o ninguno": SitioNombre::Foco arriba y SitioNombre::Tarjeta en las tarjetas).
PaginaFoco pagina_foco(const Partida &p, const Navegacion &nav, int arriba, Idioma i,
                       const CapsulasCambio &capsulas = CapsulasCambio{}, bool alerta = false,
                       const IndicadorTurno &turno = IndicadorTurno{}, AnchoTexto ancho = nullptr);

// Sus colores (0xRRGGBB, los da el tema; la vista no tiene colores).
struct ColoresTarjeta {
  uint32_t fondo;    // el de su jugador
  uint32_t nombre;   // su acento; letal si ha perdido
  uint32_t numero;   // blanco (en uno por rival, el tono del contador); letal; meta
  uint32_t borde;    // la elegida: blanco
  bool operator==(const ColoresTarjeta &) const = default;
};
struct ColoresFoco {
  uint32_t fondo;          // el de la pantalla (lo de debajo de la franja): mesa_separador
  uint32_t franja;         // el fondo del de arriba; atenuado (tema_atenuado) con víctima
  uint32_t nombre;         // su acento; letal si ha perdido
  uint32_t numero;         // blanco; letal; meta
  uint32_t pie;            // el tono del contador (tema_tono)
  uint8_t textos_opa;      // los del nombre y el número: 255, o opa_atenuado con víctima
  uint8_t pie_opa;         // el del tono, y con víctima (salvo en la pareja), por opa_atenuado
  uint32_t aro;            // el medidor (tema_medidor con pie_tono); letal si ha perdido
  uint8_t aro_opa;         // lo lleno: 255, o opa_atenuado con víctima (salvo en la pareja)
  uint8_t aro_vacio_opa;   // lo vacío: opa_punto_inactivo
  uint32_t flecha;         // el acento del de arriba
  ColoresTarjeta tarjeta[JUGADORES_MAX - 1];
  bool operator==(const ColoresFoco &) const = default;
};
ColoresFoco colores_foco(const PaginaFoco &p, const Tema &t);

// Las marcas en FOCO (paso 70.8): las del de arriba, en la línea de su nombre (MESA_FOCO_NOMBRE_DY),
// a PAGINA_FOCO_MARCAS_AIRE px de él y a PAGINA_FOCO_MARCAS_PASO entre sí, a 20 px, solo las que
// quedan dentro de PAGINA_FOCO_MARCAS_RADIO_MAX; y en cada tarjeta, solo la primera, a 14 px, en su
// esquina de arriba a la derecha (su centro, a PAGINA_FOCO_MARCA_TARJETA_DENTRO px de cada borde).
constexpr int PAGINA_FOCO_MARCAS_PASO = 22;
constexpr int PAGINA_FOCO_MARCAS_AIRE = 8;
constexpr int PAGINA_FOCO_MARCAS_RADIO_MAX = 164;
constexpr int PAGINA_FOCO_MARCA_TARJETA_DENTRO = 10;
// Pone en x (de pagina_foco()) las marcas con los marcadores e, midiendo el nombre de arriba (en la
// 24) con ancho; sin ancho, sin la fila de arriba (las de las tarjetas, sí).
void pagina_foco_poner_marcas(PaginaFoco &x, const Partida &p, const EstadoMarcadores &e,
                              AnchoTexto ancho);
