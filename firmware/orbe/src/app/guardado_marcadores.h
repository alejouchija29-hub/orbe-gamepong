// guardado_marcadores.h — Los bytes de lo que tienen los marcadores en la partida (paso 70,
// app/marcadores), en su propia clave de la NVS ("marcadores", ALMACEN_CLAVE_MARCADORES de
// hw/almacen.h), como los nombres (paso 62): así no cambian los bytes de la config ni de la
// partida (app/guardado no se toca, ni sube GUARDADO_VERSION).
// Formato (GUARDADO_MARCADORES_TAM bytes): la versión (GUARDADO_MARCADORES_VERSION) y un byte
// por marcador (MARCADORES_MAX, los que no hay a MARCADOR_NADIE), con signo: el dueño de una
// marca, el valor de un estado o la máscara de un sí/no.
// Se guarda con la partida (guardar_partida() del .ino) y se borra con ella (borrar_partida()).
// Son de la partida guardada y, con ella, del juego de su huella: el .ino solo los lee si lee
// la partida. Si no valen para el juego (otra versión, o bytes fuera de rango), los marcadores
// empiezan vacíos: no es grave, se vuelven a poner en la mesa.
// No depende de Arduino: se prueba en el PC (pruebas/prueba_guardado_marcadores.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "juego.h"
#include "marcadores.h"

constexpr uint8_t GUARDADO_MARCADORES_VERSION = 1;
constexpr size_t GUARDADO_MARCADORES_TAM = 1 + MARCADORES_MAX;

// Escribe e en bytes (de GUARDADO_MARCADORES_TAM).
void guardado_codificar_marcadores(const EstadoMarcadores &e,
                                   uint8_t (&bytes)[GUARDADO_MARCADORES_TAM]);

// Lee los n bytes en e, para el juego def. false (y e vacío, marcadores_reiniciar) si no
// miden GUARDADO_MARCADORES_TAM, son de otra versión o no valen para def.
bool guardado_decodificar_marcadores(const DefinicionJuego &def, const uint8_t *bytes, size_t n,
                                     EstadoMarcadores &e);
