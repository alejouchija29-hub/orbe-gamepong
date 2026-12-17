// carrusel.h — Una lista de opciones de la que se elige una, sin LVGL.
// Es la lógica del menú: la rueda o el dedo mueven la selección y la vista pinta la
// elegida en grande con la anterior y la siguiente alrededor.
// Con tope por defecto (desde el paso 64; antes, circular): en los extremos se queda quieto y
// avisa con Tope (para vibrar). Circular, al pasar de la última se vuelve a la primera y al
// revés. Hasta el paso 53.4 solo la pausa y el fin de la partida eran sin circular (dar la
// vuelta sin querer dejaría elegida la opción de la otra punta: DESCARTAR desde SEGUIR);
// desde el 53.4, todos los del gestor (ui/gestor_pantallas) salvo la marca del menú radial
// (paso 57), que pide la vuelta con circular = true. El de serie es el de la regla: un
// carrusel nuevo que no diga nada no da la vuelta sin querer.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include "navegacion.h"

class Carrusel {
public:
  // opciones < 1 se toma como 1; seleccion se acota a [0, opciones - 1].
  explicit Carrusel(int opciones = 1, int seleccion = 0, bool circular = false);

  int opciones() const { return opciones_; }
  int seleccion() const { return seleccion_; }
  bool circular() const { return circular_; }

  // Mueve la selección pasos posiciones (+ = siguiente). Devuelve SinCambio si
  // pasos == 0.
  // Circular: da la vuelta las veces que haga falta (de la última +1 a la primera, de
  // la primera -1 a la última) y devuelve Movido; con una sola opción no hay adónde ir:
  // Tope.
  // No circular: satura en los extremos y devuelve Tope si choca con uno, aunque se
  // haya movido algo por el camino (como Partida::sumar con su Tope); si no, Movido.
  // Con Tope la selección puede haber cambiado: para saber si repintar, compárala.
  ResultadoMover mover(int pasos);

private:
  int opciones_;
  int seleccion_;
  bool circular_;
};
