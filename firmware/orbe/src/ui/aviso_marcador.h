// aviso_marcador.h — El aviso de un marcador (paso 70.4), sin LVGL: al cambiar un estado del juego
// desde su selector (paso 72.4; DIA Y NOCHE pasa a NOCHE), se ve AVISO_MARCADOR_MS una píldora con el icono del
// valor y su nombre, encima de la partida, para que la mesa sepa qué ha cambiado sin mirar el
// botón de cerca. Una píldora de AVISO_ANCHO × AVISO_ALTO con radio AVISO_RADIO (los extremos,
// semicírculos), fondo negro (Tema::mesa_separador) y borde de AVISO_BORDE px en el tono del
// valor; dentro, el icono a 32 px (src/recursos/boton, los del botón de abajo) arriba, en su tono,
// y el nombre en la Montserrat 20, en el texto, debajo.
// Dónde: en las mesas (FRENTE, MESA y DOS Y DOS), centrada en el botón del centro, que tapa entero
// (r 30 < 38); en LISTA y FOCO, centrada a AVISO_ABAJO_DY (el botón está a PARTIDA_BOTON_DY,
// 140): lo tapa y, mientras se ve, esconde la fila de marcas (paso 70.8). Siempre derecha:
// lo cambia el que toca la placa, como el radial. No es clicable (lv_layer_top, ui/vista_aviso):
// tocar debajo sigue haciendo lo de siempre.
// NADA en su selector (quitar el valor) no avisa.
// Lo cuenta el .ino con una Espera (Reaccion::aviso_marcador). Se prueba en el PC
// (pruebas/prueba_aviso_marcador.cpp: cabe en el cristal y el texto más ancho de los juegos
// publicados cabe en la píldora).

#pragma once

#include <stdint.h>

#include "../app/config_partida.h"
#include "../app/juego.h"
#include "../app/marcadores.h"
#include "formato_contador.h"
#include "tema.h"

constexpr uint32_t AVISO_MARCADOR_MS = 1000;
constexpr int AVISO_ANCHO = 176;
constexpr int AVISO_ALTO = 76;
constexpr int AVISO_RADIO = 38;
constexpr int AVISO_BORDE = 2;
constexpr int AVISO_ABAJO_DY = 128;
// Dentro de la píldora, respecto a su centro: el centro del icono y el de la línea del nombre.
constexpr int AVISO_ICONO_DY = -14;
constexpr int AVISO_NOMBRE_DY = 20;
// Lo más ancho que puede ser el nombre (su avance en la 20): la parte recta de la píldora (176 −
// 2·38 = 100) más lo que cabe en los semicírculos a la altura del texto, dejando 8 px al borde.
constexpr int AVISO_NOMBRE_MAX = 140;

struct AvisoMarcador {
  bool visible = false;
  int x = 0, y = 0;          // el centro de la píldora, respecto al de la pantalla
  int icono = -1;            // su índice en boton_iconos_a8 (centro_icono_indice); -1: sin icono
  TonoContador tono = TonoContador::Vidas;
  char nombre[JUEGO_TEXTO_MAX + 1] = "";
  bool operator==(const AvisoMarcador &o) const;
};

// El aviso del marcador m (un estado con valor) en la disposición d; sin valor, o si m no es un
// estado, invisible.
AvisoMarcador aviso_marcador(const DefinicionJuego &def, const EstadoMarcadores &e, int m,
                             Disposicion d);

struct ColoresAviso {
  uint32_t fondo, borde, icono, nombre;
  uint8_t icono_opa;
};
ColoresAviso colores_aviso(const AvisoMarcador &a, const Tema &t);
