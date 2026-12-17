// capsulas_cambio.h — Qué cápsulas del cambio acumulado se pintan, en qué jugador y de qué
// color (paso 54), sin LVGL. Va aparte de formato_contador (que la web vigila): aquí no hay
// reglas del JSON, solo a quién se le pinta lo que ya dicen GestorPantallas::cambio() y
// cambio_efecto().
//
// - Un contador normal (VIDAS, VENENO): una cápsula en el jugador de la navegación, con el
//   cambio ("−3") y su color (formato_cambio_malo: roja si acerca a perder), como antes del
//   paso 54.
// - Un contador por rival con efecto RestarDe (el daño de comandante, que también resta
//   vidas): dos, una en cada lado de la pareja.
//   · La del rival (el que ataca), con el cambio de su daño y el color al revés: lo que
//     acerca a perder a la víctima es bueno para quien ataca (verde «+3»).
//   · La de la víctima (el jugador de la navegación), con lo que de verdad le cambia el
//     contador de destino (cambio_efecto: «−3» rojo en sus vidas) y el color de ese
//     contador. Si no le cambia nada (sus vidas ya estaban en su tope, −99), no sale.
//   Deshacer (girar al revés) da lo contrario: «−2» rojo en quien ataca y «+2» verde en la
//   víctima.
//   Paso 69.5, en LISTA: las filas son las víctimas de quien ataca (ui/pagina_mesa), así que la
//   del daño va en la fila de la víctima y es suya: con el jugador de la navegación y el color
//   sin invertir, como la de VIDAS en su fila («+3» rojo: le acerca al letal; deshacer, «−2»
//   verde). La segunda, igual. Las dos van, pues, en la víctima: la primera (c[0]) es siempre la
//   del daño y la segunda (c[1]), la de su efecto (lista_capsulas las distingue por eso, no por
//   el jugador). En las demás disposiciones, como siempre.
//   Paso 69.7, en FOCO: una sola, la del daño, en la tarjeta de la víctima y suya (como en LISTA,
//   sin invertir). La de las vidas que pierde no sale (D3): su tarjeta lo dice en VIDAS, y dos
//   cápsulas en la misma tarjeta no caben.
// - Uno por rival sin efecto (ningún juego publicado lo tiene) o con un efecto en uno que no
//   es por rival: una sola, en el elegido (el rival o el jugador), como antes.
// Sin cambio (0), ninguna. Cada vista decide dónde va cada una (ui/pagina_mesa y
// ui/pagina_foco). No depende de LVGL: se prueba en el PC (pruebas/).

#pragma once

#include "../app/partida.h"
#include "formato_contador.h"
#include "navegacion.h"

// Cuántas cápsulas puede haber a la vez: las dos de una pareja.
constexpr int CAPSULAS_CAMBIO_MAX = 2;

struct CapsulaCambio {
  int jugador = -1;                       // en quién va (0 = J1)
  char texto[FORMATO_CAMBIO_TAM] = "";    // "+3", "−3" (formato_cambio)
  bool malo = false;                      // su fondo: tema_cambio(t, malo)

  bool operator==(const CapsulaCambio &o) const;
};

struct CapsulasCambio {
  int n = 0;                              // cuántas se ven (0..CAPSULAS_CAMBIO_MAX)
  CapsulaCambio c[CAPSULAS_CAMBIO_MAX];   // la primera, la del elegido (en una pareja, el
                                          // rival; en LISTA, paso 69.5, y FOCO, 69.7, la
                                          // víctima); la segunda, la de la víctima (su
                                          // efecto; en FOCO, no sale)

  // La del jugador j, o nullptr si no lleva.
  const CapsulaCambio *de(int j) const;

  // Solo cuentan las n primeras.
  bool operator==(const CapsulasCambio &o) const;
};

// Las cápsulas de la celda de nav en la partida p con el cambio acumulado cambio y el de su
// efecto cambio_efecto (ver arriba).
CapsulasCambio capsulas_cambio(const Partida &p, const Navegacion &nav, int cambio,
                               int cambio_efecto = 0);

// Si el contador de nav en p forma una pareja con dos cápsulas: por rival y con un efecto
// RestarDe en un contador que existe.
bool capsulas_cambio_pareja(const Partida &p, const Navegacion &nav);

// Una cápsula del cambio acumulado ya colocada en una pantalla (paso 54): su texto ("" si no se ve), su color y
// dónde va, en px respecto al centro de la pantalla: (x, y) es su centro (Centro) o el centro de su
// borde izquierdo (Izquierda) o derecho (Derecha). El ancho lo da su texto (FORMATO_CAPSULA_PAD
// a cada lado).
enum class AnclaCapsula : uint8_t { Centro, Izquierda, Derecha };
struct CapsulaPartida {
  char texto[FORMATO_CAMBIO_TAM] = "";
  bool malo = false;
  int x = 0, y = 0;
  AnclaCapsula ancla = AnclaCapsula::Centro;

  bool operator==(const CapsulaPartida &o) const;
};
