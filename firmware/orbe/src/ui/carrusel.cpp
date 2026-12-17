// carrusel.cpp — Una lista de opciones de la que se elige una, sin LVGL.

#include "carrusel.h"

#include <algorithm>

Carrusel::Carrusel(int opciones, int seleccion, bool circular)
    : opciones_(std::max(opciones, 1)),
      seleccion_(std::clamp(seleccion, 0, opciones_ - 1)),
      circular_(circular) {}

ResultadoMover Carrusel::mover(int pasos) {
  if (pasos == 0) return ResultadoMover::SinCambio;
  // En long long para que seleccion_ + pasos no desborde con pasos enormes.
  const long long destino = static_cast<long long>(seleccion_) + pasos;
  if (circular_) {
    if (opciones_ == 1) return ResultadoMover::Tope;
    // El resto de C++ conserva el signo del dividendo (-1 % 4 == -1): se le suma n y se
    // vuelve a tomar el resto para que quede en [0, n - 1].
    const long long n = opciones_;
    seleccion_ = static_cast<int>((destino % n + n) % n);
    return ResultadoMover::Movido;
  }
  const long long ultima = opciones_ - 1;
  if (destino < 0 || destino > ultima) {
    seleccion_ = destino < 0 ? 0 : opciones_ - 1;
    return ResultadoMover::Tope;
  }
  seleccion_ = static_cast<int>(destino);
  return ResultadoMover::Movido;
}
