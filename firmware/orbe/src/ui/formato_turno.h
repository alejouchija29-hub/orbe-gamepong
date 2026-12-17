// formato_turno.h — Los textos del turno y de los relojes (paso 59), sin LVGL.
// - "T7": el número del turno (el rótulo que sustituye ~1 s al icono del botón al pasar).
// - "2:14" y "1:05:12": una duración (M:SS por debajo de la hora, H:MM:SS desde ella;
//   decisión 11), hasta "99:59:59".
// - "T7 · 2:14": la línea del menú radial (el turno y lo que lleva).
// - "12 TURNOS · 34:12" / "12 TURNS · 34:12": la del fin (sin TURNOS, solo la duración).
// El separador es el punto medio (U+00B7, 2 bytes en UTF-8), que llevan la Montserrat 14 y
// la 24 desde el paso 59 (herramientas/fuentes/generar.sh). Las medidas, en prueba_turnos.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/idioma.h"
#include "../app/turnos.h"

// El punto medio, con un espacio a cada lado.
#define FORMATO_TURNO_SEPARADOR " \xC2\xB7 "

// Bytes de cada texto con su '\0': "T999" (5); "99:59:59" (9); "T999 · 99:59:59" (17);
// "999 TURNOS · 99:59:59" (23).
constexpr size_t FORMATO_TURNO_NUMERO_TAM = 6;
constexpr size_t FORMATO_DURACION_TAM = 10;
constexpr size_t FORMATO_TURNO_RADIAL_TAM = 20;
constexpr size_t FORMATO_TURNOS_FIN_TAM = 24;   // = PAGINA_TEXTO_TAM (texto2 del fin)

// "T7" (n de 1 a TURNOS_NUMERO_MAX; fuera, acotado).
void formato_turno_numero(int n, char (&buf)[FORMATO_TURNO_NUMERO_TAM]);

// "0:00".."59:59", "1:00:00".."99:59:59" (lo de más, "99:59:59").
void formato_duracion(uint32_t ms, char (&buf)[FORMATO_DURACION_TAM]);

// "T7 · 2:14": el turno de t y lo que lleva en ahora. Sin turno, "".
void formato_turno_radial(const Turnos &t, uint32_t ahora,
                          char (&buf)[FORMATO_TURNO_RADIAL_TAM]);

// "12 TURNOS · 34:12" (con_turnos y numero ≥ 1) o "34:12" (sin TURNOS o sin turno), en el
// idioma i. El número es el del turno en que acabó la partida.
void formato_turnos_fin(bool con_turnos, int numero, uint32_t ms, Idioma i,
                        char (&buf)[FORMATO_TURNOS_FIN_TAM]);

// El rótulo "Tn" en el botón (paso 59.7, decisión 13a): en el círculo del centro (boton
// false: FRENTE, MESA y DOS Y DOS, r 32) va en la Montserrat 24 hasta T99 y en la 14 desde
// T100; en el botón de abajo (boton true: UNO, LISTA y FOCO, r 25 desde el paso 69; antes, 19),
// en la 14 hasta T99 y, desde T100, solo el número ("100"): "T100" no cabía en el de r 19. Las
// pruebas miden el peor caso de cada uno (prueba_turnos).
struct RotuloTurno {
  char texto[FORMATO_TURNO_NUMERO_TAM] = "";
  int talla = 24;   // 24 o 14
  bool operator==(const RotuloTurno &) const = default;
};
RotuloTurno formato_turno_rotulo(int n, bool boton);
