// idioma.h — El idioma de los textos de la pantalla (paso 34). Solo el enum: qué dice
// cada texto en cada idioma no va aquí.
// Va en app/ y no en ui/ porque se guarda con los ajustes (app/guardado), y app/ no
// puede depender de ui/. No depende de Arduino ni de ESP-IDF.
//
// El orden es el número que se guarda: los nuevos solo se añaden al final, nunca entre
// medias ni reordenando, y se sube IDIOMAS.

#pragma once

#include <stdint.h>

enum class Idioma : uint8_t {
  Es,   // español (el de serie)
  En,   // inglés
};
constexpr int IDIOMAS = 2;   // cuántos hay: 0..IDIOMAS - 1

constexpr Idioma IDIOMA_DEFECTO = Idioma::Es;
