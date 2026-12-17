// aspecto_contador.h — Cómo se ve cada contador de la definición del juego (paso 37): su
// icono y su tono, que app/juego.h lleva por nombre ("heart", "neutral"…) porque app/ no
// sabe de pantallas. Aquí se resuelven a los de la pantalla (IconoMenu, TonoContador); el
// color de cada tono lo sigue dando ui/tema.
// No depende de LVGL: se prueba en el PC (pruebas/).

#pragma once

#include "../app/juego.h"
#include "formato_contador.h"
#include "pagina_menu.h"

// Cuántos nombres hay (paso 44: los del catálogo del editor de la web): 52 iconos (28 más
// desde el paso 79) y 12 tonos.
constexpr int ASPECTO_ICONOS = 52;
constexpr int ASPECTO_TONOS = 12;

// El icono con ese nombre ("heart" → Corazon, "drop" → Gota, "crown" → Corona, "pip" →
// Impuesto, "skull" → Calavera, "sun" → Sol…). false, sin tocar icono, si no hay ninguno
// así (o nombre es nullptr).
bool aspecto_icono(const char *nombre, IconoMenu &icono);

// El tono con ese nombre ("neutral" → Vidas, "poison" → Veneno, "commander" →
// Comandante, "tax" → Impuesto, "gold" → Oro, "sky" → Cielo…). Letal y Meta no tienen
// nombre: no los elige el juego, salen del valor. false, sin tocar tono, si no hay
// ninguno así.
bool aspecto_tono(const char *nombre, TonoContador &tono);

// El nombre del icono o del tono i (0..ASPECTO_ICONOS-1 o 0..ASPECTO_TONOS-1), en el orden
// del catálogo; nullptr fuera de rango. Para recorrerlos en las pruebas.
const char *aspecto_icono_nombre(int i);
const char *aspecto_tono_nombre(int i);

// Qué falla del aspecto de una definición.
enum class ReglaAspecto : unsigned char {
  Ninguna,            // vale
  IconoDesconocido,   // un icono que aspecto_icono no conoce
  TonoDesconocido,    // un tono que aspecto_tono no conoce
};

struct ErrorAspecto {
  ReglaAspecto regla = ReglaAspecto::Ninguna;
  int contador = -1;   // el que falla
  int marcador = -1;   // paso 70: o el marcador que falla (el suyo, o el de uno de sus valores)

  bool vale() const { return regla == ReglaAspecto::Ninguna; }
};

// Comprueba que cada contador de def tiene un icono y un tono que existen (el resto de
// reglas, en juego_validar), y después cada marcador (paso 70): los suyos, o los de cada
// valor en un estado. Son los mismos nombres (S_ICONOS, S_TONOS): un marcador no trae iconos
// propios. Devuelve el primero que falla.
ErrorAspecto aspecto_validar(const DefinicionJuego &def);

// El nombre de la regla, para el Serial: ASCII, nunca nullptr.
const char *aspecto_regla_texto(ReglaAspecto r);

// El código de la regla ("UnknownIcon"), una palabra sin espacios y en inglés (paso 66), para las
// respuestas del protocolo (como juego_regla_nombre).
const char *aspecto_regla_nombre(ReglaAspecto r);
