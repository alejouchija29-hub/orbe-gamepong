// entrada.h — Lo que hace el usuario, ya traducido a algo que entienden las pantallas.
// La rueda y el táctil se convierten en una Entrada y cada pantalla decide qué hacer
// con ella; así la lógica de las pantallas no sabe de pines ni de LVGL.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include "navegacion.h"

enum class TipoEntrada {
  Rueda,            // un giro de la rueda: ver pasos
  Deslizar,         // el dedo se ha deslizado por la pantalla: ver direccion
  Toque,            // un toque corto (entrar, elegir)
  PulsacionLarga,   // el dedo se ha quedado apretado (pausa, volver)
  Arrastre,         // paso 58: el dedo se arrastra apoyado (apuntar del atacante a la
                    // víctima en la mesa): ver fase
};

// Las fases de un arrastre (paso 58): Empieza cuando el dedo pasa a arrastrado
// (PULSACION_ARRASTRE_PX, ui/pulsacion), Mueve en cada lectura con él apoyado y Suelta al
// levantarlo. El receptor solo las manda donde se puede arrastrar
// (GestorPantallas::arrastre_posible()).
enum class FaseArrastre { Empieza, Mueve, Suelta };

// Abajo significa "siguiente" en todas las pantallas (dedo hacia arriba, como una
// lista del móvil; ver navegacion.h), y Arriba "anterior".
struct Entrada {
  TipoEntrada tipo;
  int pasos = 0;                          // solo en Rueda: + horario, − antihorario
  Direccion direccion = Direccion::Abajo; // solo en Deslizar
  // Solo en Toque: dónde se ha tocado, en px respecto al centro de la pantalla (+x a la
  // derecha, +y hacia abajo). Respecto al centro porque la pantalla es redonda: así el
  // ángulo y la distancia al centro salen directos, sin saber cuánto mide.
  // En Arrastre, x e y son el dedo ahora (y en Suelta, donde se levanta).
  int x = 0;
  int y = 0;
  // Solo en Arrastre: la fase y, en Empieza, dónde se apoyó (respecto al centro, como x e y).
  FaseArrastre fase = FaseArrastre::Mueve;
  int x0 = 0;
  int y0 = 0;
};
