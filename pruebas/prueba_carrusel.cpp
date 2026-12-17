// prueba_carrusel.cpp — Pruebas de ui/carrusel en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <climits>
#include <cstdio>
#include <initializer_list>

#include "ui/carrusel.h"
#include "ui/entrada.h"

#include "comprobar.h"

// Atajos para que las comprobaciones se lean mejor.
static constexpr ResultadoMover SIN_CAMBIO = ResultadoMover::SinCambio;
static constexpr ResultadoMover MOVIDO = ResultadoMover::Movido;
static constexpr ResultadoMover TOPE = ResultadoMover::Tope;

static void prueba_constructor() {
  Carrusel por_defecto;
  COMPROBAR(por_defecto.opciones() == 1);
  COMPROBAR(por_defecto.seleccion() == 0);

  COMPROBAR(!por_defecto.circular());   // con tope, desde el paso 64

  Carrusel c(4, 2);
  COMPROBAR(c.opciones() == 4);
  COMPROBAR(c.seleccion() == 2);
  COMPROBAR(!c.circular());
  COMPROBAR(Carrusel(4, 2, true).circular());

  // opciones < 1 se toma como 1.
  COMPROBAR(Carrusel(0).opciones() == 1);
  COMPROBAR(Carrusel(-5).opciones() == 1);
  COMPROBAR(Carrusel(-5, 3).seleccion() == 0);

  // La selección se acota por arriba y por abajo.
  COMPROBAR(Carrusel(4, 9).seleccion() == 3);
  COMPROBAR(Carrusel(4, -1).seleccion() == 0);
  COMPROBAR(Carrusel(4, INT_MAX).seleccion() == 3);
  COMPROBAR(Carrusel(4, INT_MIN).seleccion() == 0);
}

static void prueba_mover() {
  Carrusel c(4, 1);
  COMPROBAR(c.mover(1) == MOVIDO);
  COMPROBAR(c.seleccion() == 2);
  COMPROBAR(c.mover(-1) == MOVIDO);
  COMPROBAR(c.seleccion() == 1);
  COMPROBAR(c.mover(2) == MOVIDO);   // justo hasta la última, sin pasarse
  COMPROBAR(c.seleccion() == 3);
  COMPROBAR(c.mover(-3) == MOVIDO);  // justo hasta la primera
  COMPROBAR(c.seleccion() == 0);

  // pasos == 0 no hace nada.
  COMPROBAR(c.mover(0) == SIN_CAMBIO);
  COMPROBAR(c.seleccion() == 0);
}

// Sin circular (la confirmación NO/SÍ): en los extremos, Tope.
static void prueba_extremos() {
  // En la primera, hacia atrás: Tope sin moverse.
  Carrusel c(4, 0, false);
  COMPROBAR(c.mover(-1) == TOPE);
  COMPROBAR(c.seleccion() == 0);

  // En la última, hacia delante: Tope sin moverse.
  Carrusel d(4, 3, false);
  COMPROBAR(d.mover(1) == TOPE);
  COMPROBAR(d.seleccion() == 3);

  // Un salto que se pasa satura en el extremo y avisa con Tope aunque se haya movido.
  Carrusel e(4, 1, false);
  COMPROBAR(e.mover(5) == TOPE);
  COMPROBAR(e.seleccion() == 3);
  Carrusel f(4, 2, false);
  COMPROBAR(f.mover(-7) == TOPE);
  COMPROBAR(f.seleccion() == 0);
}

static void prueba_pasos_enormes() {
  // seleccion + pasos desbordaría un int: debe saturar sin desbordar.
  Carrusel c(4, 2, false);
  COMPROBAR(c.mover(INT_MAX) == TOPE);
  COMPROBAR(c.seleccion() == 3);
  COMPROBAR(c.mover(INT_MAX) == TOPE);
  COMPROBAR(c.seleccion() == 3);
  COMPROBAR(c.mover(INT_MIN) == TOPE);
  COMPROBAR(c.seleccion() == 0);
  COMPROBAR(c.mover(INT_MIN) == TOPE);
  COMPROBAR(c.seleccion() == 0);
}

static void prueba_una_opcion() {
  // Con una sola opción no hay adónde ir, circular o no: Tope.
  for (const bool circular : {true, false}) {
    Carrusel c(1, 0, circular);
    COMPROBAR(c.mover(0) == SIN_CAMBIO);
    COMPROBAR(c.mover(1) == TOPE);
    COMPROBAR(c.mover(-1) == TOPE);
    COMPROBAR(c.mover(INT_MAX) == TOPE);
    COMPROBAR(c.mover(INT_MIN) == TOPE);
    COMPROBAR(c.seleccion() == 0);
  }
}

// Circular (la marca del menú radial): pasada una punta, la otra, sin Tope.
static void prueba_vuelta() {
  Carrusel a(4, 0, true);
  COMPROBAR(a.mover(-1) == MOVIDO);   // de la primera hacia atrás, a la última
  COMPROBAR(a.seleccion() == 3);
  COMPROBAR(a.mover(1) == MOVIDO);    // y de la última hacia delante, a la primera
  COMPROBAR(a.seleccion() == 0);

  // Varias vueltas de una vez.
  Carrusel b(4, 1, true);
  COMPROBAR(b.mover(5) == MOVIDO);
  COMPROBAR(b.seleccion() == 2);
  Carrusel c(4, 0, true);
  COMPROBAR(c.mover(-9) == MOVIDO);
  COMPROBAR(c.seleccion() == 3);

  // Dentro, como siempre.
  Carrusel d(4, 1, true);
  COMPROBAR(d.mover(2) == MOVIDO);
  COMPROBAR(d.seleccion() == 3);

  // pasos == 0 no hace nada.
  COMPROBAR(d.mover(0) == SIN_CAMBIO);
  COMPROBAR(d.seleccion() == 3);

  // Pasos enormes: sin desbordar y siempre dentro. INT_MAX = 2147483647 = 4 * 536870911
  // + 3 e INT_MIN = -2147483648 = -4 * 536870912.
  Carrusel e(4, 2, true);
  COMPROBAR(e.mover(INT_MAX) == MOVIDO);
  COMPROBAR(e.seleccion() == 1);   // (2 + 3) mod 4
  COMPROBAR(e.mover(INT_MIN) == MOVIDO);
  COMPROBAR(e.seleccion() == 1);   // un múltiplo de 4: donde estaba
  Carrusel f(7, 6, true);
  COMPROBAR(f.mover(INT_MAX) == MOVIDO);
  COMPROBAR(f.seleccion() >= 0 && f.seleccion() < 7);
  COMPROBAR(f.mover(INT_MIN) == MOVIDO);
  COMPROBAR(f.seleccion() >= 0 && f.seleccion() < 7);
}

static void prueba_entrada() {
  // Valores por defecto de una Entrada (entrada.h no tiene .cpp: se comprueba aquí).
  Entrada e{TipoEntrada::Toque};
  COMPROBAR(e.tipo == TipoEntrada::Toque);
  COMPROBAR(e.pasos == 0);
  COMPROBAR(e.direccion == Direccion::Abajo);
}

int main() {
  prueba_constructor();
  prueba_mover();
  prueba_extremos();
  prueba_pasos_enormes();
  prueba_una_opcion();
  prueba_vuelta();
  prueba_entrada();

  return comprobar_resumen("prueba_carrusel");
}
