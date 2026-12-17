// arrastre.h — Apuntar arrastrando del atacante a la víctima (paso 58), sin LVGL.
// En FRENTE, MESA y DOS Y DOS (y, desde el paso 68.a, en LISTA y FOCO), estando en una fila de un contador
// por rival (COMANDANTE de Magic), apoyar el dedo en el sector de un jugador y arrastrarlo al
// de otro fija la pareja: la víctima es el de destino y el rival, el de origen (el gestor llama
// a Navegacion::elegir_pareja). Aquí, el estado del arrastre (Arrastre: de quién sale y a quién
// apunta el dedo) y lo que se pinta mientras dura (pose_arrastre y colores_arrastre); la vista
// (ui/vista_arrastre) solo copia los números.
// La línea (decidida tras la maqueta): una curva (Bézier cuadrática) desde el ancla del atacante
// (a ARRASTRE_ANCLA_R px del centro, en el ángulo medio de su sector, mesa_angulo) hasta el
// extremo, con el punto de control en el centro de la pantalla, en ARRASTRE_CURVA_PUNTOS puntos.
// Encima, por encima del círculo del centro. La primera mitad, en el acento del atacante; la
// segunda y la punta (un triángulo relleno en la dirección del último tramo), en el tono del
// contador; debajo, la misma curva en negro (Tema::mesa_separador) más ancha y translúcida (el
// halo), para que se lea sobre cualquier fondo. Sin candidato, el extremo sigue al dedo (con la
// punta a ARRASTRE_RADIO_MAX px del centro como mucho), la segunda mitad y la punta van al 72 %
// (Tema::opa_secundario) y bajo el dedo hay un aro; sobre un candidato, se engancha a su ancla,
// opaca y sin aro (y deja de moverse aunque el dedo tiemble: no se repinta).
// Paso 68.a, en LISTA y FOCO:
// - LISTA, de fila a fila (mesa_jugador_en, por bandas). El ancla de cada fila, en su borde
//   izquierdo (ARRASTRE_LISTA_ANCLA_DX px por dentro), y el control de la curva, a la izquierda
//   de las dos puntas (ARRASTRE_LISTA_COMBA px), para que la curva no tape los números.
// - FOCO (paso 69.6), entre las tarjetas y la franja (arrastre_jugador_en): el ancla de una
//   tarjeta, el centro de su borde de arriba (desde el 69.7, el de su tamaño: la elegida, más
//   grande, lo tiene más arriba), y la de la franja (el de arriba), su número (0,
//   MESA_FOCO_NUMERO_DY). Hasta el 69.5, entre las burbujas y el foco.
// En todas, el control se acota a ARRASTRE_EXTREMO_MAX px del centro: la curva cae en el
// triángulo de sus tres puntos y así nunca pasa de ahí.
// No depende de nada más que de la config, la mesa y el tema: se prueba en el PC
// (pruebas/prueba_arrastre.cpp).

#pragma once

#include <stdint.h>

#include "../app/config_partida.h"
#include "../app/juego.h"
#include "mesa.h"
#include "tema.h"

// El ancla de cada jugador, en px desde el centro, en mesa_angulo(): cerca del centro, para que
// la curva salga suave de él y no tape el número.
constexpr int ARRASTRE_ANCLA_R = 70;
// Nada de la línea pasa de aquí (px desde el centro): por dentro del arco de los sectores, que
// empieza en r 167.
constexpr int ARRASTRE_RADIO_MAX = 162;
// El grosor de la línea y el del halo (4 px más), en px; el halo, a ARRASTRE_HALO_OPA (~55 %).
constexpr int ARRASTRE_TRAZO = 8;
constexpr int ARRASTRE_HALO = ARRASTRE_TRAZO + 4;
constexpr uint8_t ARRASTRE_HALO_OPA = 140;
// La curva: 16 tramos (17 puntos); la primera mitad, de 0 a ARRASTRE_MITAD, y la segunda, de
// ARRASTRE_MITAD al último.
constexpr int ARRASTRE_CURVA_PUNTOS = 17;
constexpr int ARRASTRE_MITAD = 8;
// La punta, un triángulo alrededor del extremo E en la dirección u del último tramo (largo ≈
// 2,6 × trazo, a ±28°, como la maqueta): el vértice en E + ARRASTRE_PUNTA_DELANTE·u y la base,
// de 2 × ARRASTRE_PUNTA_MEDIO_ANCHO px, en E − ARRASTRE_PUNTA_ATRAS·u. lv_line no rellena: se
// pinta como un abanico (una lv_line de ARRASTRE_PUNTA_TRAZO px con las puntas redondas que va
// y viene del vértice a ARRASTRE_PUNTA_RADIOS puntos de la base), con el triángulo encogido
// ARRASTRE_PUNTA_TRAZO / 2 px: con el trazo vuelve a dar esas medidas, casi con el pico. Es lo
// más barato: un objeto más, sin imágenes ni lv_canvas. Así, sin candidato, el extremo se
// recorta a ARRASTRE_RADIO_MAX − ARRASTRE_PUNTA_DELANTE.
constexpr int ARRASTRE_PUNTA_DELANTE = 12;
constexpr int ARRASTRE_PUNTA_ATRAS = 18;
constexpr int ARRASTRE_PUNTA_MEDIO_ANCHO = 10;
constexpr int ARRASTRE_PUNTA_TRAZO = 4;
constexpr int ARRASTRE_PUNTA_RADIOS = 8;   // entre dos, en la base, poco más de la mitad del trazo
// El abanico: vértice, dos de la base, vértice, dos de la base… (12 puntos).
constexpr int ARRASTRE_PUNTA_PUNTOS = ARRASTRE_PUNTA_RADIOS / 2 * 3;
constexpr int ARRASTRE_EXTREMO_MAX = ARRASTRE_RADIO_MAX - ARRASTRE_PUNTA_DELANTE;   // 150
// Paso 68.a: en LISTA y FOCO la curva no siempre llega desde el centro, así que la punta puede
// mirar hacia dentro y su base quedar más lejos que el extremo (hasta √(18² + 10²) ≈ 20,6 px).
// Ahí el dedo suelto se recorta a esto, para que toda la punta quede a r ≤ ARRASTRE_RADIO_MAX.
constexpr int ARRASTRE_EXTREMO_LIBRE = ARRASTRE_RADIO_MAX - 21;   // 141
// El aro bajo el dedo sin candidato: de radio ARRASTRE_ARO_R (por el medio del trazo) y
// ARRASTRE_ARO_TRAZO px, en el tono del contador a ARRASTRE_ARO_OPA (~80 %).
constexpr int ARRASTRE_ARO_R = 9;
constexpr int ARRASTRE_ARO_TRAZO = 2;
constexpr uint8_t ARRASTRE_ARO_OPA = 204;

// Paso 68.a: LISTA. El ancla, ARRASTRE_LISTA_ANCLA_DX px por dentro del borde izquierdo de la
// fila (con 4, en x = −95); el control, ARRASTRE_LISTA_COMBA px a la izquierda de la punta que
// más a la izquierda quede, a media altura.
constexpr int ARRASTRE_LISTA_ANCLA_DX = 12;
constexpr int ARRASTRE_LISTA_COMBA = 40;

// A qué jugador toca (x, y) (px respecto al centro, como Entrada) para arrastrar, con la config c
// y, en FOCO, el de arriba arriba: en las mesas y en LISTA, el de mesa_jugador_en; en FOCO (paso
// 69.6), el de su tarjeta (mesa_tarjeta_en) o, en la franja (mesa_franja_en), el de arriba. -1 si
// ninguno.
int arrastre_jugador_en(const ConfigPartida &c, int arriba, int x, int y);

// A quién apunta el dedo en (x, y) saliendo de origen, con la config c y el de arriba arriba: el de
// arrastre_jugador_en, salvo el propio origen y los que no siguen (bit a 0 en en_juego: el bit j
// es Jj+1, como en Sorteo::empezar), que dan -1 (también el centro, una raya o fuera del
// cristal).
int arrastre_candidato(const ConfigPartida &c, int arriba, int origen, uint8_t en_juego, int x,
                       int y);

class Arrastre {
public:
  // El dedo, apoyado en (x0, y0), ya se ha arrastrado hasta (x, y). Empieza si se apoyó en el sector (la fila,
  // la tarjeta o la franja) de alguien que sigue: true (y activo). Si no (el centro, una raya, fuera del cristal o un
  // eliminado), false e inactivo. arriba: en FOCO, el de arriba, y elegida, la víctima elegida
  // (-1 sin ella: su tarjeta es la grande, arrastre_ancla); en las demás no cuentan.
  bool empezar(const ConfigPartida &c, uint8_t en_juego, int x0, int y0, int x, int y,
               int arriba = 0, int elegida = -1);
  // El dedo, ahora en (x, y): true si el candidato cambia a uno válido (para el Clic); temblar
  // dentro del mismo, salir de él o no estar activo, false. Siempre guarda el punto.
  bool mover(int x, int y);
  // El dedo se levanta en (x, y): el destino (el candidato en ese punto) o -1 si se cancela;
  // deja el arrastre inactivo, con origen() y candidato() (el destino) para contarlo.
  int soltar(int x, int y);
  // Sin más: inactivo (al cambiar de pantalla o empezar la espera del fin).
  void cancelar() { activo_ = false; }

  bool activo() const { return activo_; }
  int origen() const { return origen_; }
  int arriba() const { return arriba_; }
  int elegida() const { return elegida_; }
  int candidato() const { return candidato_; }
  int x() const { return x_; }
  int y() const { return y_; }

private:
  bool activo_ = false;
  ConfigPartida config_{};
  uint8_t en_juego_ = 0;
  int arriba_ = 0;
  int elegida_ = -1;
  int origen_ = -1;
  int candidato_ = -1;
  int x_ = 0;
  int y_ = 0;
};

// Un punto, en px respecto al centro de la pantalla (+y hacia abajo).
struct PuntoArrastre {
  int x, y;
  bool operator==(const PuntoArrastre &o) const { return x == o.x && y == o.y; }
};

// Lo que se pinta.
struct PoseArrastre {
  bool visible = false;
  PuntoArrastre curva[ARRASTRE_CURVA_PUNTOS] = {};   // del ancla del origen al extremo
  PuntoArrastre punta[ARRASTRE_PUNTA_PUNTOS] = {};   // el abanico (ver arriba)
  bool enganchado = false;   // el extremo es el ancla de un candidato
  bool aro = false;          // sin candidato: el aro, centrado en el dedo (aro_x, aro_y)
  int aro_x = 0, aro_y = 0;
  int color_origen = 0;      // el índice de la paleta del atacante (ConfigPartida::colores)
  int contador = -1;         // el contador por rival, de cuyo tono es la segunda mitad

  bool operator==(const PoseArrastre &o) const;
};

// El ancla del jugador j con la config c: a ARRASTRE_ANCLA_R px en mesa_angulo() (redondeada).
// Paso 68.a: en LISTA, en el borde izquierdo de su fila; en FOCO (paso 69.6), con el de arriba
// arriba, su número en la franja (0, MESA_FOCO_NUMERO_DY) o el centro del borde de arriba de su
// tarjeta (paso 69.7: la de la víctima elegida, de la grande).
PuntoArrastre arrastre_ancla(const ConfigPartida &c, int j, int arriba = 0, int elegida = -1);

// El punto de control de la curva del ancla a al extremo e: el centro (0, 0) y, en LISTA, a la
// izquierda (ver arriba); acotado a ARRASTRE_EXTREMO_MAX del centro.
PuntoArrastre arrastre_control(const ConfigPartida &c, PuntoArrastre a, PuntoArrastre e);

// La línea del arrastre a con la config c y el contador por rival contador; sin arrastre activo,
// no visible.
PoseArrastre pose_arrastre(const ConfigPartida &c, const Arrastre &a, int contador);

// Sus colores en el tema t con la definición def (0xRRGGBB): el halo, mesa_separador a
// ARRASTRE_HALO_OPA; la primera mitad, el acento del atacante (tema_color), opaco; la segunda y
// la punta, el tono del contador (tema_tono, con su opacidad) ya mezclado sobre el negro y
// opaco: entero enganchado y a opa_secundario sin enganchar (tema_mezcla: una lv_line con
// opa < 255 suma la opacidad en cada junta de sus tramos y ahí se verían cuentas más marcadas;
// debajo está el halo, casi negro, así que se ve igual que translúcida). El aro, el tono a
// ARRASTRE_ARO_OPA (un borde de lv_obj, que se pinta una sola vez).
struct ColoresArrastre {
  uint32_t halo;
  uint8_t halo_opa;
  uint32_t desde, hasta, aro;
  uint8_t aro_opa;
  bool operator==(const ColoresArrastre &o) const {
    return halo == o.halo && halo_opa == o.halo_opa && desde == o.desde && hasta == o.hasta &&
           aro == o.aro && aro_opa == o.aro_opa;
  }
};
ColoresArrastre colores_arrastre(const PoseArrastre &p, const DefinicionJuego &def,
                                 const Tema &t);
