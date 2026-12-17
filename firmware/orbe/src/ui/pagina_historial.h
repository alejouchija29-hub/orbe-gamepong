// pagina_historial.h — Qué pinta la pantalla HISTORIAL (paso 60), sin LVGL: un título arriba,
// cinco filas de 44 px y un pie ("12 / 87"), con una barrita de posición a la derecha cuando
// hay más de cinco filas. Lo más reciente arriba y, al abrir, marcado (decisión 15).
// Cada fila (la maqueta del autor, decisión 16b):
// - un cambio: a la izquierda el turno ("T7") o el tiempo ("12:04"), en gris (la 14); un círculo
//   de r 13 en el color del jugador con "J2" (14); el cambio en la 24, rojo si acerca a perder y
//   verde si no (formato_cambio_malo); y el detalle en la 14: "VIDAS 37" (la etiqueta de la mesa
//   del contador y el valor) o, en un contador por rival, "CMDR > J1 · 34": el círculo es quien
//   ataca, "J1" la víctima (en su color) y 34 las vidas que le quedan (el efecto: con él, el cambio
//   que se ve es el de las vidas, "−3");
// - lo demás, el círculo (si es de un jugador) y un texto en la 14: "TURNO DE J3", "EMPIEZA J2",
//   "J4 FUERA" (coral), "J4 VUELVE", "GANA J1" (oro), "EMPATE" (oro), "CORREGIR", "SE REANUDA";
// - en el fin (60.8), delante, una fila por jugador (el resumen): el círculo, el valor final del
//   contador principal en la 24 y "GANA" / "EMPATE" (oro), "FUERA T23" o "FUERA 31:02" (coral) o
//   la etiqueta del principal (los que siguen en pie sin ganar: la meta de otro).
// El tiempo, "12:04" y, desde la hora, "1H02" (horas y minutos: "1:02:03" no cabe delante del
// círculo).
// La columna de la izquierda alterna entre turno y tiempo al tocar (con TURNOS; sin él, siempre
// el tiempo): tiempo. El pie dice un momento qué enseña ("TURNO" / "TIEMPO": modo).
// Los efectos (van dentro de su cambio) y los valores de la reanudación no tienen fila.
// Las x de cada texto se calculan aquí con lo que mide cada uno (ancho: el de la placa, o el
// de pruebas/medida_fuente), y la vista solo las pone.
// No depende de LVGL: se prueba en el PC (pruebas/prueba_pagina_historial.cpp).

#pragma once

#include <stdint.h>

#include "../app/historial.h"
#include "../app/idioma.h"
#include "../app/partida.h"

constexpr int HISTORIAL_FILAS = 5;
constexpr int HISTORIAL_FILA_ALTO = 44;
constexpr int HISTORIAL_FILA_Y0 = -88;    // el centro de la primera (y desde el centro)
constexpr int HISTORIAL_TITULO_Y = -140;  // el centro del título
constexpr int HISTORIAL_PIE_Y = 124;      // y el del pie (por encima de la batería, +142)
constexpr int HISTORIAL_DESLIZAR = 4;     // filas por cada deslizar (decisión 21)
// La barrita de posición (más de HISTORIAL_FILAS filas): en x = 156, de y -90 a +90, de 4 px;
// el tramo marcado mide lo que se ve (como poco 12) y baja con la seleccionada.
constexpr int HISTORIAL_BARRA_X = 156;
constexpr int HISTORIAL_BARRA_Y0 = -90;
constexpr int HISTORIAL_BARRA_ALTO = 180;
constexpr int HISTORIAL_BARRA_MIN = 12;
constexpr int HISTORIAL_BARRA_ANCHO = 4;
// La marca de la fila elegida: una píldora de 280 × 38 con borde de 2.
constexpr int HISTORIAL_MARCA_ANCHO = 280;
constexpr int HISTORIAL_MARCA_ALTO = 38;
// Las x (desde el centro, el borde izquierdo de cada texto salvo los centrados).
constexpr int HISTORIAL_IZQ_X = -128;       // turno o tiempo
constexpr int HISTORIAL_CIRCULO_X = -72;    // el centro del círculo
constexpr int HISTORIAL_CIRCULO_R = 13;
constexpr int HISTORIAL_NUMERO_X = -54;     // el cambio (24): 5 px tras el círculo
constexpr int HISTORIAL_DETALLE_HUECO = 8;  // del cambio al detalle
constexpr int HISTORIAL_TEXTO_X = -48;      // el texto de las filas que no son cambios
constexpr int HISTORIAL_RESUMEN_CIRCULO_X = -104;
constexpr int HISTORIAL_RESUMEN_NUMERO_X = -60;   // el centro del valor
constexpr int HISTORIAL_RESUMEN_TEXTO_X = -30;
// Lo que se ve el pie con el modo (TURNO / TIEMPO) tras tocar.
constexpr uint32_t HISTORIAL_MODO_MS = 1000;

// El ancho de un texto en la Montserrat de esa talla (14 o 24), en px (como AnchoRadial).
using AnchoHistorial = int (*)(const char *utf8, int talla);

// Paso 62: lo más que puede medir (en la 14) la fila de un PASAR con el nombre ("TURNO DE ANA",
// "ANA TURN"), en px: lo que deja su sitio (lo mide prueba_medidas_nombres). Si la de alguno con
// nombre no cabe, todas con "Jn" ("todos o ninguno"); las demás filas, siempre "Jn".
constexpr int HISTORIAL_TURNO_NOMBRE_MAX = 183;

enum class TonoFila : uint8_t {
  Secundario,   // el texto a la opacidad de lo secundario
  Fuera,        // coral (el acento de HERRAMIENTAS)
  Oro,          // la meta
};

constexpr int HISTORIAL_TROZOS = 3;
constexpr size_t HISTORIAL_TROZO_TAM = 20;

struct FilaHistorial {
  bool hay = false;
  char izq[12] = "";              // "T7", "12:04"; "" en el resumen
  int color = -1;                 // el color (paleta) del círculo; -1 sin círculo
  int circulo_x = HISTORIAL_CIRCULO_X;
  char circulo[4] = "";           // "J2"
  char numero[12] = "";           // "−3" / "+2" o el valor del resumen (24); "" sin él
  int numero_x = HISTORIAL_NUMERO_X;
  bool numero_malo = false;       // rojo (letal) o verde; el del resumen, en blanco
  bool numero_cambio = false;     // es un cambio (rojo/verde); si no, en el color del texto
  // El detalle o el texto, en hasta tres trozos de la 14 seguidos; el del medio, en el color
  // de otro jugador si trozo_color >= 0 ("CMDR > " "J1" " · 34").
  char trozo[HISTORIAL_TROZOS][HISTORIAL_TROZO_TAM] = {};
  int trozo_x[HISTORIAL_TROZOS] = {};
  int trozo_color = -1;
  TonoFila tono = TonoFila::Secundario;
  bool operator==(const FilaHistorial &) const = default;
};

struct PaginaHistorial {
  char titulo[16] = "";
  FilaHistorial filas[HISTORIAL_FILAS];
  int marcada = -1;               // cuál de las filas lleva la marca
  int marca_color = -1;           // su color (paleta); -1: el gris neutro
  char pie[16] = "";
  bool barra = false;
  int barra_y = 0;                // el tramo marcado: dónde empieza y lo que mide
  int barra_alto = 0;
  bool operator==(const PaginaHistorial &) const = default;
};

// Cuántas filas tiene: las del resumen (con resumen, una por jugador) y una por evento que
// se ve. h puede ser nullptr (sin historial: solo el resumen, o ninguna).
int historial_filas(const Historial *h, const Partida &p, bool resumen);

// La página con la fila seleccion (0 = la de arriba del todo) marcada: las cinco que se ven
// (la marcada, la tercera salvo en las puntas), el título, el pie ("12 / 87", o "TURNO" /
// "TIEMPO" con modo, o "SIN CAMBIOS" sin ninguna) y la barrita. tiempo: la columna de la
// izquierda dice el tiempo (si no, el turno).
PaginaHistorial pagina_historial(const Historial *h, const Partida &p, bool resumen,
                                 int seleccion, bool tiempo, bool modo, Idioma i,
                                 AnchoHistorial ancho);
