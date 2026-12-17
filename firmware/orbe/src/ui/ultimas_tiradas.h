// ultimas_tiradas.h — Las últimas tiradas de una visita a DADO o MONEDA (paso 74.2), sin
// LVGL ni Arduino.
// Un búfer de valores pequeños, de más vieja a más nueva: el pie del dado enseña las 5
// últimas totales (ULTIMAS_DADO) y la moneda, sus 6 (ULTIMAS_MAX; 1 = CARA, 0 = CRUZ). Tiene
// sitio para una más (ULTIMAS_CAPACIDAD): la tirada en curso, que aún no se enseña (la
// vista la deja fuera con "ocultas"), no echa del pie a la más vieja mientras rueda. Al
// llenarse olvida la más vieja. Vive en el gestor; se borra al entrar, al cambiar de dado
// o de cuántos y al salir. En línea (sin .cpp): se prueba con el gestor y con
// pruebas/prueba_herramientas.cpp.

#pragma once

#include <stdint.h>

constexpr int ULTIMAS_MAX = 6;      // las que enseña la moneda
constexpr int ULTIMAS_DADO = 5;     // las que enseña el dado (el total de cada tirada, hasta 80)
constexpr int ULTIMAS_CAPACIDAD = ULTIMAS_MAX + 1;   // con la que rueda, que aún no se enseña

class UltimasTiradas {
public:
  int cuantas() const { return n_; }
  // La i-ésima, de 0 (la más vieja) a cuantas() - 1 (la última). Fuera de rango, 0.
  int valor(int i) const { return i >= 0 && i < n_ ? v_[i] : 0; }

  void borrar() { n_ = 0; }

  // Apunta una más al final; con el búfer lleno olvida la más vieja.
  void apuntar(int valor) {
    if (n_ == ULTIMAS_CAPACIDAD) {
      for (int i = 1; i < ULTIMAS_CAPACIDAD; i++) v_[i - 1] = v_[i];
      n_--;
    }
    v_[n_++] = static_cast<uint8_t>(valor < 0 ? 0 : (valor > 255 ? 255 : valor));
  }

  // Cambia la última (tirar otra vez antes de que se viera la anterior). Sin ninguna,
  // apunta.
  void cambiar_ultima(int valor) {
    if (n_ == 0) {
      apuntar(valor);
    } else {
      v_[n_ - 1] = static_cast<uint8_t>(valor < 0 ? 0 : (valor > 255 ? 255 : valor));
    }
  }

private:
  uint8_t v_[ULTIMAS_CAPACIDAD] = {};
  int n_ = 0;
};
