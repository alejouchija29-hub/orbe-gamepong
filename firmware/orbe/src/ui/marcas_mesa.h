// marcas_mesa.h — Dónde van las marcas de cada jugador en las mesas (paso 70.7), sin LVGL: en FRENTE,
// MESA y DOS Y DOS, quien tiene una marca o un sí/no (app/marcadores, marcadores_de_jugador) lleva
// su icono en el borde de su sector: una fila en el arco, a MARCAS_MESA_R px del centro, centrada
// en el ángulo medio de su asiento (mesa_angulo) y en el orden de los marcadores del juego, de
// izquierda a derecha tal como lo lee ese jugador. En el medio queda un hueco (marcas_mesa_hueco()
// grados a cada lado) para la etiqueta y la cápsula, que van hacia el borde y, con 2 jugadores, para
// el número, que es enorme: dos huecos a cada lado, a MARCAS_MESA_PASO grados uno de otro (con 1
// marca, la de la derecha; con 2, las de dentro; con 3, las de dentro y la de fuera de la derecha). Cada icono, de MARCAS_MESA_LADO px (src/recursos/marcas, los de los contadores
// dibujados a esa talla), con el giro de su asiento (en FRENTE, derechos; en MESA, hacia él; en DOS
// Y DOS con 4, 0° o 180°), en el tono del marcador.
// Por qué ahí: es el único sitio de la mesa que no usa nadie más (el número, "Jn", la etiqueta y la
// cápsula están más adentro; el arco del medidor, por fuera; las rayas, a los lados), y queda junto
// al jugador. prueba_pose_mesa y prueba_pagina_mesa miden que, con las 4 marcas, quedan dentro del
// cristal, lejos de las rayas y sin pisar el número, "Jn", la etiqueta ni la cápsula.
// Las imágenes, ya giradas, las genera la placa al arrancar (ui/iconos_marcas); aquí, solo dónde.
// Se prueba en el PC.

#pragma once

#include <stdint.h>

#include "../app/config_partida.h"
#include "../app/juego.h"
#include "../app/marcadores.h"
#include "../app/partida.h"
#include "formato_contador.h"

constexpr int MARCAS_MESA_R = 153;
constexpr int MARCAS_MESA_PASO = 11;   // grados
constexpr int MARCAS_MESA_LADO = 20;

struct MarcaMesa {
  int marcador = -1;   // su índice en la definición
  int x = 0, y = 0;    // el centro del icono, en px respecto al centro de la pantalla
  int giro = 0;        // el del asiento (uno de mesa_capsula_giro)
  bool operator==(const MarcaMesa &o) const {
    return marcador == o.marcador && x == o.x && y == o.y && giro == o.giro;
  }
};

struct MarcasJugadorMesa {
  int n = 0;
  MarcaMesa m[MARCADORES_MAX];
  bool operator==(const MarcasJugadorMesa &o) const;
};

// Cuántos grados deja libres a cada lado del ángulo medio la mesa de d con jugadores.
int marcas_mesa_hueco(Disposicion d, int jugadores);

// Las del jugador j de la mesa de la disposición d con jugadores, con los marcadores de bits (bit
// m: tiene el marcador m; marcadores_de_jugador). Sin sectores (LISTA, UNO, FOCO), ninguna.
MarcasJugadorMesa marcas_mesa(Disposicion d, int jugadores, int j, uint8_t bits);

// Las de todos los jugadores de la partida p con los marcadores e (los que no juegan, ninguna), y
// el tono de cada marcador (el suyo; un estado, Vidas: no sale).
void marcas_de_mesa(const Partida &p, const EstadoMarcadores &e,
                    MarcasJugadorMesa (&marcas)[JUGADORES_MAX], TonoContador (&tonos)[MARCADORES_MAX]);
