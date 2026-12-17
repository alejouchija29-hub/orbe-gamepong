// centro_mesa.h — El centro de la mesa (paso 55), sin LVGL: en FRENTE, MESA y DOS Y DOS, un
// círculo de MESA_CENTRO_RADIO px (ui/mesa) en el negro de las rayas (Tema::mesa_separador)
// con un borde de MESA_CENTRO_BORDE px en Tema::mesa_centro_borde. Dentro, el icono de la
// fila (el del contador de la navegación, DefContador::icono), de CENTRO_ICONO_LADO px, en el
// tono de la fila con su opacidad, girado hacia el jugador de la navegación como sus textos
// (en FRENTE, derecho; en MESA, el giro de su asiento; en DOS Y DOS con 4, 0° o 180°): en un
// contador por rival (COMANDANTE), hacia la víctima. Y en la pareja, por fuera del icono, la
// punta (un triángulo) hacia la víctima, en el tono de la fila opaco, y la muesca (una raya
// radial) hacia el rival elegido, en su acento. Ni la punta ni la muesca giran con el icono:
// cada una apunta al ángulo medio del sector de su jugador (mesa_angulo).
// Aquí se decide qué se ve, de qué color y dónde (CentroMesa, colores_centro y pose_centro_*);
// las imágenes del icono, ya girado, las genera la placa al arrancar (ui/iconos_centro); las
// de la punta, el script (src/recursos/centro). La vista (ui/vista_mesa) solo lo copia.
// Tocar el círculo abre el menú radial (paso 57, partida_boton_en: MESA_RADIO_MUERTO lo cubre).
// El estado a la vista (paso 70.4): con un estado del juego con valor (DIA Y NOCHE en DIA), el
// botón (el centro o el de abajo) enseña el icono de ese valor en su tono en lugar del de la fila.
// Con TURNOS, el aro sigue siendo el del que juega y el estado solo tiñe el icono; sin TURNOS, el
// aro toma el tono del valor. Con dos estados con valor, se alternan cada CENTRO_ESTADO_MS
// (centro_estado). "Tn" y la alerta de la batería mandan sobre él (lo tapan mientras duran).
// No depende de nada más que de la partida, la navegación y el tema: se prueba en el PC
// (pruebas/prueba_centro_mesa.cpp).

#pragma once

#include <stdint.h>
#include "../app/bateria.h"
#include "../app/marcadores.h"
#include "../app/partida.h"
#include "formato_turno.h"
#include "navegacion.h"
#include "tema.h"

// El lado del icono, en px (como los de los menús, dibujados a otra talla: el script los
// dibuja a 26 px). Cabe en el círculo con su tinta a r ≤ 19 (el script lo comprueba).
constexpr int CENTRO_ICONO_LADO = 26;
// La punta, en px desde el centro: un triángulo con el vértice a CENTRO_PUNTA_VERTICE y la
// base, de CENTRO_PUNTA_ANCHO px, a CENTRO_PUNTA_BASE; entre el icono (r 19) y el borde (r 30).
constexpr int CENTRO_PUNTA_VERTICE = 29;
constexpr int CENTRO_PUNTA_BASE = 21;
constexpr int CENTRO_PUNTA_ANCHO = 10;
// La muesca: una raya radial de CENTRO_MUESCA_DESDE a CENTRO_MUESCA_HASTA px del centro, de
// CENTRO_MUESCA_TRAZO px de grueso (lv_line con las puntas rectas).
constexpr int CENTRO_MUESCA_DESDE = 25;
constexpr int CENTRO_MUESCA_HASTA = 31;
constexpr int CENTRO_MUESCA_TRAZO = 3;

// El turno (paso 59), para el botón de la partida (el centro o el de abajo): el aro (el borde, en
// el acento del que juega, MESA_CENTRO_BORDE_TURNO px) y el rótulo "Tn", que sustituye al icono
// TURNO_ROTULO_MS al cambiar el turno (también al aviso de la batería). Lo arma el .ino con el
// gestor (sin TURNOS o sin turno, color -1 y sin rótulo).
struct IndicadorTurno {
  int color = -1;        // el color (índice de la paleta) del que juega; -1: sin aro
  bool rotulo = false;   // enseñar "Tn" en lugar del icono
  int numero = 0;        // el turno (formato_turno_rotulo)
};

// Lo que se pinta en el centro.
struct CentroMesa {
  bool visible = false;      // FRENTE, MESA y DOS Y DOS (no LISTA)
  int contador = -1;         // el de la fila (su índice en la definición): de qué icono
  int giro = 0;              // el del asiento de nav.jugador() (0 en FRENTE)
  TonoContador tono = TonoContador::Vidas;   // el de la fila, sin Letal ni Meta (como el
                                             // título de LISTA: es la fila, no un valor)
  bool pareja = false;       // contador por rival: con punta y muesca
  int angulo_punta = 0;      // mesa_angulo() de la víctima (solo en la pareja)
  int angulo_muesca = 0;     // mesa_angulo() del rival elegido (solo en la pareja)
  int muesca_color = 0;      // el color (índice de la paleta) del rival
  // Paso 68: en un contador atribuible (VIDAS, VENENO), la pareja es la víctima y su atacante
  // (AtacanteFila): sin atacante (nadie, o sin turno), ni punta ni muesca. Deducido del turno,
  // la muesca va a opa_secundario (elegido, opaca, como el rival de COMANDANTE).
  bool muesca_deducida = false;
  bool alerta = false;       // paso 57: la batería crítica, en esta fase del parpadeo
                             // (centro_alerta): el icono de la batería vacía en su rojo
  int turno_color = -1;      // paso 59: el aro del turno (IndicadorTurno::color)
  bool rotulo = false;       // paso 59: "Tn" en lugar del icono (y de la alerta)
  RotuloTurno rotulo_turno;  //   su texto y su talla (formato_turno_rotulo, del círculo)
  // Paso 70.4: el estado a la vista: la entrada de su valor en IconosCentro
  // (iconos_centro_estado(), ui/iconos_centro; -1, el icono de la fila) y su tono.
  int estado = -1;
  TonoContador estado_tono = TonoContador::Vidas;

  bool operator==(const CentroMesa &o) const;
};

// El aviso de la batería crítica en el botón de la partida (paso 57, decisión del autor): el
// icono del botón alterna cada CENTRO_ALERTA_MS entre el de la fila y el de la batería vacía
// (src/recursos/radial, en Tema::bateria_critica) mientras dure la crítica sin USB. true en la
// fase de la batería. Lo calcula el .ino en loop() con millis() y repinta al cambiar de fase.
constexpr uint32_t CENTRO_ALERTA_MS = 700;
bool centro_alerta(const EstadoBateria &e, uint32_t ahora);

// El botón de abajo de LISTA y FOCO (paso 57; en las mesas, el centro hace de botón): un
// aro de PARTIDA_BOTON_RADIO px en (0, PARTIDA_BOTON_DY) (ui/mesa), sin relleno (paso 69.9: sobre
// el fondo que haya; hasta el 69.8, un disco negro como el centro de la mesa), en el texto a
// Tema::boton_aro_opa de PARTIDA_BOTON_BORDE px, con el icono de la fila (paso 69: a 32 px,
// recursos/boton; derecho) en su tono; o, con la alerta, la batería vacía (también a 32) en su
// rojo.
struct BotonPartida {
  bool visible = false;
  int icono = -1;            // el de la fila: su índice en centro_iconos_a8 (y boton_iconos_a8,
                             // en el mismo orden; -1: ninguno)
  TonoContador tono = TonoContador::Vidas;
  bool alerta = false;
  int turno_color = -1;      // paso 59, como en CentroMesa
  bool rotulo = false;
  RotuloTurno rotulo_turno;  //   (formato_turno_rotulo, del botón: en la 14)
  bool estado = false;       // paso 70.4: icono y tono son los del valor de un estado
  bool operator==(const BotonPartida &o) const {
    return visible == o.visible && icono == o.icono && tono == o.tono && alerta == o.alerta &&
           turno_color == o.turno_color && rotulo == o.rotulo &&
           rotulo_turno == o.rotulo_turno && estado == o.estado;
  }
};

// Cada cuánto se alternan dos estados con valor en el botón (paso 70.4), en ms.
constexpr uint32_t CENTRO_ESTADO_MS = 3000;
// El estado que enseña el botón en ahora (millis()): el índice del marcador, o -1 si ningún
// estado tiene valor. Con dos o más, uno cada CENTRO_ESTADO_MS, en el orden del juego. Como
// centro_alerta(), lo calcula el .ino y repinta al cambiar.
int centro_estado(const DefinicionJuego &def, const EstadoMarcadores &e, uint32_t ahora);
// Pone el valor del estado m (de centro_estado; -1, nada) en el centro c y en el botón b (solo en
// el que se ve): el icono de su valor y su tono.
void centro_poner_estado(CentroMesa &c, BotonPartida &b, const DefinicionJuego &def,
                         const EstadoMarcadores &e, int m);

// Pone el turno t en el centro c y en el botón b (solo en el que se ve).
void centro_poner_turno(CentroMesa &c, BotonPartida &b, const IndicadorTurno &t);

// El botón de la partida p con la navegación nav (visible si partida_boton_abajo()), sin alerta.
BotonPartida boton_partida(const Partida &p, const Navegacion &nav);

// El índice en centro_iconos_a8 del icono con ese nombre (DefContador::icono), o -1.
int centro_icono_indice(const char *nombre);

// El centro de la partida p con la navegación nav y (paso 68) el atacante de la fila.
CentroMesa centro_mesa(const Partida &p, const Navegacion &nav, const AtacanteFila &a = {});

// Sus colores en el tema t (0xRRGGBB): el fondo, mesa_separador; el borde, mesa_centro_borde;
// con la alerta (paso 57), el icono en bateria_critica, opaco; si no, el icono, el tono de la fila con su opacidad (tema_tono: Vidas, el texto a opa_secundario);
// la punta, ese tono ya mezclado con el fondo y opaco (tema_mezcla: lv_image teñida no suma
// opacidades, pero así se ve igual que el icono); la muesca, el acento del rival (paso 68: o del
// atacante; deducido del turno, mezclado con el fondo a opa_secundario).
// Con el turno (paso 59), el borde es el acento del que juega, de MESA_CENTRO_BORDE_TURNO px (en
// el botón, PARTIDA_BOTON_BORDE_TURNO), y el rótulo "Tn", en ese mismo acento; sin él, el borde
// de siempre y el rótulo en el texto. En el centro, el fondo y el borde, opacos.
struct ColoresCentro {
  uint32_t fondo, borde, icono;
  uint8_t icono_opa;
  uint32_t punta, muesca;
  int borde_ancho = 0;
  uint32_t rotulo = 0;
  uint8_t fondo_opa = 255;   // paso 69.9: el botón de abajo, 0 (sin relleno)
  uint8_t borde_opa = 255;   //   y su aro sin turno, a Tema::boton_aro_opa
};
ColoresCentro colores_centro(const CentroMesa &c, const Tema &t);
// Los del botón de abajo (los mismos, sin punta ni muesca); con la alerta, el icono en
// bateria_critica, opaco. Desde el paso 69.9, sin relleno (fondo_opa 0) y, sin turno, el aro en
// el texto a boton_aro_opa; con turno, el del centro (el acento del que juega, opaco).
ColoresCentro colores_boton(const BotonPartida &b, const Tema &t);

// La muesca hacia angulo (grados, la convención de ui/mesa): de CENTRO_MUESCA_DESDE a
// CENTRO_MUESCA_HASTA px del centro en ese ángulo, en px respecto al centro de la pantalla,
// redondeados con lround (la vista la pone en el rectángulo justo de sus dos puntos).
struct MuescaCentro {
  int x0, y0, x1, y1;
};
MuescaCentro pose_centro_muesca(int angulo);

// La imagen de la punta hacia angulo: su índice en centro_puntas y centro_punta_caja
// (src/recursos/centro: una cada CENTRO_PUNTA_PASO_GEN grados, angulo / 15), o -1 si angulo no
// es uno de ellos (todos los de mesa_angulo() lo son: prueba_centro_mesa).
int pose_centro_punta(int angulo);

// El índice del giro giro (grados) en mesa_capsula_giro (los de MESA: 0, 90, 120, 180, 240 y
// 270; el de las imágenes de IconosCentro), o -1.
int centro_giro_indice(int giro);
