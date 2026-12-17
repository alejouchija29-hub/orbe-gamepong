// nombre_jugador.h — Dónde sale el nombre de cada jugador (paso 62) y en qué talla, sin LVGL.
// La regla del autor, "todos o ninguno": en cada vista, o todos los jugadores de la partida salen
// con su nombre y en la MISMA talla, o todos con "Jn" (o "JUGADOR n"). Se decide con los nombres
// de verdad, midiéndolos (AnchoTexto; en la placa, la Montserrat real): primero la talla propia
// de la vista (24 o 32 según el sitio; en la ruleta, 24 en la ficha y 40 en el disco) y, si
// alguno no cabe, la siguiente que la vista admita (32, 24, 14); si alguno sigue sin caber, ninguno. Un jugador sin nombre lleva
// su "Jn" (es su nombre) en la talla elegida y no obliga a los demás a "Jn"; sin ningún nombre,
// como hasta el paso 62.
// Los huecos de cada sitio (cuánto mide como mucho el texto, en px) salen de la geometría de
// cada vista: los midió el paso 62.0 (pruebas/prueba_medidas_nombres, que comprueba que estos
// no pasan de lo medido). Siempre "Jn": la pareja por rival ("J2 → J1", "J1 / 31 VIDAS",
// "COMANDANTE Jn"), TURNO ATRÁS, las filas de HISTORIAL y su círculo, y HERRAMIENTAS.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include "../app/config_partida.h"
#include "ancho_texto.h"

enum class SitioNombre : uint8_t {
  Frente,      // la etiqueta de "Jn" de cada sector (24 o 14)
  Lista,       // "Jn" a la izquierda de cada fila (24 o 14)
  Foco,        // "JUGADOR n" en la franja de FOCO, encima del número del de arriba (24)
  Fin,         // "JUGADOR n" del ganador en el fin (32)
  Mesa,        // MESA: la imagen girada de "Jn" (24 o 14; ui/nombres_mesa)
  DosYDos,     // DOS Y DOS con 4 (24 o 14)
  Ficha,       // QUIÉN EMPIEZA: "Jn" en cada ficha del aro (24 o 14; paso 74.6)
  CentroRuleta,  // QUIÉN EMPIEZA: el nombre del elegido en el disco del centro (40, 32 o 24)
  Selector,    // dentro de cada círculo del selector a pantalla completa (paso 69.3; 20 o 14)
  PildoraLista,  // la píldora de la cabecera de LISTA, delante de " ATACA" / " ATTACKS" (paso
                 // 69.4; 20 o 14)
  Tarjeta,     // "Jn" en cada tarjeta de FOCO (paso 69.6; 14)
};

// Las tallas que admite el sitio s, de mayor a menor, y cuántas son (como mucho 4).
int nombre_tallas(SitioNombre s, int (&tallas)[4]);

// El hueco del texto en el sitio s con la talla talla y jugadores jugadores, en px; 0 si esa
// talla no vale ahí (o jugadores está fuera de 2..4).
int nombre_hueco(SitioNombre s, int talla, int jugadores);

// Lo que sale en un sitio: la talla (0: ninguno con nombre, "Jn" como siempre) y el nombre de
// cada jugador ("" si no tiene: lleva su "Jn" en esa talla).
struct NombresVista {
  int talla = 0;
  char nombre[JUGADORES_MAX][NOMBRE_TAM] = {};

  // true si el jugador j sale con su nombre.
  bool con_nombre(int j) const {
    return talla != 0 && j >= 0 && j < JUGADORES_MAX && nombre[j][0] != '\0';
  }
  bool operator==(const NombresVista &) const = default;
};

// La regla "todos o ninguno" para los jugadores de c en el sitio s, midiendo con ancho (sin él,
// nullptr, ninguno: talla 0).
NombresVista nombres_vista(const ConfigPartida &c, SitioNombre s, AnchoTexto ancho);
