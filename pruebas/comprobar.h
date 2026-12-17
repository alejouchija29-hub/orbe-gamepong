// comprobar.h — Lo común a todas las pruebas del PC, sin framework: COMPROBAR, sus
// contadores, igual() para textos, los idiomas y el resumen final. Solo cabecera: cada
// prueba es un programa aparte (pruebas/ejecutar.sh), así que los contadores son
// inline (uno por programa) y no hace falta enlazar nada más.

#pragma once

#include <cstdio>
#include <cstring>

#include "app/idioma.h"

// Comprobaciones hechas y fallidas en este programa.
inline int comprobar_hechas = 0;
inline int comprobar_fallos = 0;

// Si la condición es falsa, imprime dónde y cuál, y cuenta el fallo (sigue con el resto).
#define COMPROBAR(c)                                                  \
  do {                                                                \
    comprobar_hechas++;                                               \
    if (!(c)) {                                                       \
      comprobar_fallos++;                                             \
      std::printf("FALLO %s:%d: %s\n", __FILE__, __LINE__, #c);       \
    }                                                                 \
  } while (0)

// Dos textos C iguales, byte a byte.
inline bool igual(const char *a, const char *b) { return std::strcmp(a, b) == 0; }

// Los idiomas, para recorrerlos todos en las pruebas de textos.
inline constexpr Idioma ES = Idioma::Es;
inline constexpr Idioma EN = Idioma::En;
inline constexpr Idioma IDIOMAS_TODOS[] = {Idioma::Es, Idioma::En};
static_assert(sizeof IDIOMAS_TODOS / sizeof IDIOMAS_TODOS[0] == IDIOMAS,
              "IDIOMAS_TODOS: falta algún idioma");

// Imprime "nombre: N comprobaciones, M fallos" y devuelve el código de salida de main():
// 0 sin fallos, 1 con alguno.
inline int comprobar_resumen(const char *nombre) {
  std::printf("%s: %d comprobaciones, %d fallos\n", nombre, comprobar_hechas,
              comprobar_fallos);
  return comprobar_fallos == 0 ? 0 : 1;
}
