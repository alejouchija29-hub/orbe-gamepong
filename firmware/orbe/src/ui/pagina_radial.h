// pagina_radial.h — Qué pinta el menú radial (paso 57) y de qué color, sin LVGL.
// Encima de la partida (que se sigue viendo debajo), un velo: el negro de las rayas
// (Tema::mesa_separador) a Tema::radial_velo_opa. Sobre él, en el anillo (ui/radial), el icono
// de cada opción (src/recursos/radial, 40 px) en el texto a opa_secundario; la marcada, en un
// disco de RADIAL_MARCA_R px en el acento del jugador activo, con su icono en el negro. En el
// centro, un disco como el de la mesa pero más grande ("el botón crece"): RADIAL_CENTRO_R px,
// fondo mesa_separador y borde mesa_centro_borde; dentro, de arriba abajo, el icono de la
// marcada (en el texto, opaco), su nombre (Montserrat 24; si no cabe en RADIAL_NOMBRE_MAX, el
// table_label del contador en la 24 y, si tampoco, en la 14: COMANDANTE pasa a "CMDR") y la
// batería, icono y % (formato_bateria con BATERÍA siempre en SÍ: es el único sitio de la
// partida donde se ve, decisión 7), en su color (normal, baja o crítica).
// Con un ordenador aceptado por Bluetooth (paso 77, bluetooth), el símbolo de Bluetooth
// (LV_SYMBOL_BLUETOOTH, el glifo U+F293 de montserrat_bluetooth_16) va en la fila de la batería, a
// su izquierda, con PAGINA_RADIAL_BT_HUECO px de aire, en el acento de DISPOSITIVO; las dos piezas
// quedan centradas juntas (la vista las mide con lv_text_get_size(): el % cambia de ancho).
// Desde el paso 70 las opciones van en un solo anillo (ui/radial), también los marcadores: el icono
// de una marca o de un sí/no es el suyo; el de un estado, el de su valor actual (o el del primero,
// si aún no tiene); su nombre en el centro, el del marcador, medido como el de un contador (en la
// 24 y, si no cabe, en la 14: un marcador no tiene etiqueta corta).
// Siempre derecho, en todas las vistas (retoque del paso 59: mira a la placa, como DADO, AL AZAR o
// la pausa que abre; antes, en MESA y DOS Y DOS, iba girado hacia el jugador activo). Del
// jugador activo solo toma el color de la marca.
// No depende de LVGL: se prueba en el PC (pruebas/prueba_pagina_radial.cpp).

#pragma once

#include <stdint.h>

#include "../app/bateria.h"
#include "../app/idioma.h"
#include "../app/marcadores.h"
#include "../app/partida.h"
#include "formato_bateria.h"
#include "formato_turno.h"
#include "navegacion.h"
#include "radial.h"
#include "tema.h"

// Bytes del nombre del centro: un texto de contador (JUEGO_TEXTO_MAX) o de ui/textos y '\0'.
constexpr int PAGINA_RADIAL_NOMBRE_TAM = 24;
// Dónde va cada cosa del centro, en px por debajo de su centro (el centro de la tinta del icono,
// de la línea del nombre y de la de la batería).
constexpr int PAGINA_RADIAL_ICONO_DY = -30;
constexpr int PAGINA_RADIAL_NOMBRE_DY = 10;
constexpr int PAGINA_RADIAL_BATERIA_DY = 42;
constexpr int PAGINA_RADIAL_BT_HUECO = 6;
// Con TURNOS (paso 59.8), arriba del todo la línea del turno, "T7 · 2:14" (el turno y lo que
// lleva), en la Montserrat 14; el icono baja y el nombre, un poco (la batería se queda). Si no
// cabe en PAGINA_RADIAL_TURNO_MAX px (la tinta, a r <= 72), solo lo que lleva ("1:05:12").
constexpr int PAGINA_RADIAL_TURNO_DY = -50;
constexpr int PAGINA_RADIAL_TURNO_ICONO_DY = -21;
constexpr int PAGINA_RADIAL_TURNO_NOMBRE_DY = 13;
constexpr int PAGINA_RADIAL_TURNO_MAX = 90;

// El ancho de un texto (UTF-8) en la Montserrat de esa talla (24 o 14), en px, como lo pinta
// LVGL (lv_text_get_width; en el PC, pruebas/medida_fuente). -1 si no lo puede medir.
using AnchoRadial = int (*)(const char *utf8, int talla);

struct OpcionPaginaRadial {
  PuntoRadial pos{0, 0};   // el centro de su icono
  int icono = -1;          // su índice en radial_iconos_a8 (-1: sin icono)
  bool operator==(const OpcionPaginaRadial &o) const {
    return pos.x == o.pos.x && pos.y == o.pos.y && icono == o.icono;
  }
};

struct PaginaRadial {
  int n = 0;
  OpcionPaginaRadial op[RADIAL_OPCIONES_MAX];
  int marca = 0;               // la marcada
  int color_marca = 0;         // el color (índice de la paleta) del jugador activo
  int centro_icono = -1;       // el de la marcada
  PuntoRadial icono_pos{0, PAGINA_RADIAL_ICONO_DY};
  char nombre[PAGINA_RADIAL_NOMBRE_TAM] = "";
  int nombre_talla = 24;       // 24 o 14
  PuntoRadial nombre_pos{0, PAGINA_RADIAL_NOMBRE_DY};
  IndicadorBateria bateria;
  PuntoRadial bateria_pos{0, PAGINA_RADIAL_BATERIA_DY};   // el centro de la fila (batería sola o con BT)
  bool bluetooth = false;                                 // paso 77: el símbolo, con un ordenador aceptado
  char turno[FORMATO_TURNO_RADIAL_TAM] = "";   // paso 59.8: "" sin turno
  PuntoRadial turno_pos{0, PAGINA_RADIAL_TURNO_DY};
  int turno_color = 0;                         //   en el acento del que juega

  bool operator==(const PaginaRadial &o) const;
};

// El índice en radial_iconos_a8 del icono de la opción o del juego def (un contador, por su
// DefContador::icono; un atajo, el suyo; un marcador, paso 70, el suyo o el del valor de su
// estado en marcas: sin marcas, o sin valor, el del primero); -1 si no lo hay.
int radial_icono(const DefinicionJuego &def, const OpcionRadial &o,
                 const EstadoMarcadores *marcas = nullptr);
// El índice en radial_iconos_a8 del icono con ese nombre ("heart"), o -1.
int radial_icono_por_nombre(const char *nombre);

// El nombre de la opción o en el centro y su talla (ver arriba), en el idioma i, medido con
// ancho (nullptr: siempre el nombre, en la 24). Copia en nombre (de PAGINA_RADIAL_NOMBRE_TAM).
int radial_nombre(const DefinicionJuego &def, const OpcionRadial &o, Idioma i, AnchoRadial ancho,
                  char *nombre);

// Lo que pinta el menú l con la marca en marca, sobre la partida p con la navegación nav (el
// jugador activo y su color), con los textos en el idioma i y la batería e.
// Con turnos (paso 59.8; nullptr o sin turno, nada), la línea del turno en ahora. Con marcas
// (paso 70), el icono de cada estado es el de su valor.
PaginaRadial pagina_radial(const ListaRadial &l, int marca, const Partida &p,
                           const Navegacion &nav, Idioma i, const EstadoBateria &e,
                           AnchoRadial ancho, const Turnos *turnos = nullptr, uint32_t ahora = 0,
                           const EstadoMarcadores *marcas = nullptr, bool bluetooth = false);

// Sus colores (0xRRGGBB) en el tema t.
struct ColoresRadial {
  uint32_t velo;
  uint8_t velo_opa;
  uint32_t icono;          // los del anillo…
  uint8_t icono_opa;       // …a opa_secundario
  uint32_t marca;          // el disco de la marcada: el acento del activo
  uint32_t icono_marcado;  // su icono: el negro
  uint32_t centro_fondo, centro_borde;
  uint32_t centro_icono;   // el texto, opaco
  uint32_t nombre;         // el texto
  uint32_t bateria;        // bateria_normal, _baja o _critica
  uint32_t bluetooth;      // paso 77: el acento de DISPOSITIVO
  uint32_t turno;          // paso 59.8: la línea del turno, en el acento del que juega
  bool operator==(const ColoresRadial &o) const;
};
ColoresRadial colores_radial(const PaginaRadial &p, const Tema &t);

// El color del indicador de la batería c en el tema t (el de vista_bateria).
uint32_t tema_bateria(const Tema &t, ColorBateria c);
