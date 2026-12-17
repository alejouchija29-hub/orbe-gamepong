// centro_mesa.cpp — El centro de la mesa (ver centro_mesa.h), sin LVGL.

#include "centro_mesa.h"

#include <math.h>
#include <string.h>

#include "../recursos/centro/centro_medidas.h"
#include "../recursos/mesa/mesa_medidas.h"
#include "aspecto_contador.h"
#include "iconos_centro.h"
#include "mesa.h"

// Las medidas del script (src/recursos/centro), las de aquí.
static_assert(CENTRO_ICONO_LADO == CENTRO_ICONO_LADO_GEN, "el lado del icono, el del script");
static_assert(CENTRO_PUNTA_VERTICE == CENTRO_PUNTA_VERTICE_GEN &&
                  CENTRO_PUNTA_BASE == CENTRO_PUNTA_BASE_GEN &&
                  CENTRO_PUNTA_ANCHO == CENTRO_PUNTA_ANCHO_GEN,
              "la punta, la del script");
static_assert(CENTRO_PUNTAS_N * CENTRO_PUNTA_PASO_GEN == 360, "una punta cada paso, la vuelta");
static_assert(CENTRO_ICONO_RADIO_MAX_GEN < CENTRO_PUNTA_BASE &&
                  CENTRO_PUNTA_VERTICE < MESA_CENTRO_RADIO - MESA_CENTRO_BORDE_TURNO + 1 &&
                  CENTRO_MUESCA_HASTA <= MESA_CENTRO_RADIO,
              "el icono, la punta y la muesca, dentro del círculo y sin pisarse");

bool CentroMesa::operator==(const CentroMesa &o) const {
  return visible == o.visible && contador == o.contador && giro == o.giro && tono == o.tono &&
         pareja == o.pareja && angulo_punta == o.angulo_punta &&
         angulo_muesca == o.angulo_muesca && muesca_color == o.muesca_color &&
         muesca_deducida == o.muesca_deducida && alerta == o.alerta &&
         turno_color == o.turno_color && rotulo == o.rotulo && rotulo_turno == o.rotulo_turno &&
         estado == o.estado && estado_tono == o.estado_tono;
}

int centro_estado(const DefinicionJuego &def, const EstadoMarcadores &e, uint32_t ahora) {
  int con_valor[MARCADORES_MAX];
  int n = 0;
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (marcadores_valor(def, e, m) >= 0) con_valor[n++] = m;
  }
  if (n == 0) return -1;
  return con_valor[(ahora / CENTRO_ESTADO_MS) % static_cast<uint32_t>(n)];
}

void centro_poner_estado(CentroMesa &c, BotonPartida &b, const DefinicionJuego &def,
                         const EstadoMarcadores &e, int m) {
  const int v = marcadores_valor(def, e, m);
  if (v < 0) return;
  const ValorMarcador &vm = def.marcadores[m].valores[v];
  TonoContador tono = TonoContador::Vidas;
  aspecto_tono(vm.tono, tono);
  if (c.visible) {
    c.estado = iconos_centro_estado(m, v);
    c.estado_tono = tono;
  }
  if (b.visible) {
    const int icono = centro_icono_indice(vm.icono);
    if (icono >= 0) {
      b.icono = icono;
      b.tono = tono;
      b.estado = true;
    }
  }
}

void centro_poner_turno(CentroMesa &c, BotonPartida &b, const IndicadorTurno &t) {
  if (c.visible) {
    c.turno_color = t.color;
    c.rotulo = t.rotulo;
    if (t.rotulo) c.rotulo_turno = formato_turno_rotulo(t.numero, false);
  }
  if (b.visible) {
    b.turno_color = t.color;
    b.rotulo = t.rotulo;
    if (t.rotulo) b.rotulo_turno = formato_turno_rotulo(t.numero, true);
  }
}

bool centro_alerta(const EstadoBateria &e, uint32_t ahora) {
  if (!e.conocido || e.usb || !e.critica) return false;
  return (ahora / CENTRO_ALERTA_MS) % 2 == 1;
}

int centro_icono_indice(const char *nombre) {
  if (nombre == nullptr) return -1;
  for (int k = 0; k < CENTRO_ICONOS_N; k++) {
    if (strcmp(centro_icono_nombre[k], nombre) == 0) return k;
  }
  return -1;
}

// El tono de la definición del contador (sin Letal ni Meta: es la fila, no un valor), como el
// título de LISTA (pagina_mesa).
static TonoContador s_tono(const DefContador &d) {
  TonoContador t = TonoContador::Vidas;   // uno desconocido (aspecto_validar lo avisa)
  aspecto_tono(d.tono, t);
  return t;
}

CentroMesa centro_mesa(const Partida &p, const Navegacion &nav, const AtacanteFila &a) {
  CentroMesa x;
  const Disposicion d = p.config().disposicion;
  const int n = p.jugadores();
  // Las mesas con sectores: las que tienen ángulo (no LISTA, UNO ni FOCO).
  if (mesa_angulo(d, n, 0) < 0) return x;
  x.visible = true;
  const Contador c = nav.contador();
  const DefContador &dc = p.definicion().contadores[c.indice];
  x.contador = c.indice;
  x.tono = s_tono(dc);
  // Mira al jugador de la navegación (en un contador por rival, la víctima), como sus textos:
  // el giro de su asiento (0 en FRENTE; 0 o 180 en DOS Y DOS con 4).
  const int j = nav.jugador();
  x.giro = mesa_asiento(d, n, j).giro;
  if (dc.por_rival && c.rival >= 0 && c.rival < n) {
    x.pareja = true;
    x.angulo_punta = mesa_angulo(d, n, j);
    x.angulo_muesca = mesa_angulo(d, n, c.rival);
    x.muesca_color = p.config().colores[c.rival];
  } else if (dc.atribuible && a.o >= 0 && a.o < n && a.o != j) {
    // Paso 68: la víctima y quien la ataca, como la pareja de COMANDANTE.
    x.pareja = true;
    x.angulo_punta = mesa_angulo(d, n, j);
    x.angulo_muesca = mesa_angulo(d, n, a.o);
    x.muesca_color = p.config().colores[a.o];
    x.muesca_deducida = a.por_turno;
  }
  return x;
}

BotonPartida boton_partida(const Partida &p, const Navegacion &nav) {
  BotonPartida b;
  b.visible = partida_boton_abajo(p.config());
  if (!b.visible) return b;
  const DefContador &dc = p.definicion().contadores[nav.contador().indice];
  b.icono = centro_icono_indice(dc.icono);
  b.tono = s_tono(dc);
  return b;
}

ColoresCentro colores_boton(const BotonPartida &b, const Tema &t) {
  CentroMesa c;
  c.tono = b.tono;
  c.alerta = b.alerta;
  c.turno_color = b.turno_color;
  if (b.estado) {   // paso 70.4: el tono del valor (ya en b.tono)
    c.estado = 0;
    c.estado_tono = b.tono;
  }
  ColoresCentro x = colores_centro(c, t);
  const bool turno = b.turno_color >= 0;
  x.borde_ancho = turno ? PARTIDA_BOTON_BORDE_TURNO : PARTIDA_BOTON_BORDE;
  // Paso 69.9: sin relleno, solo el aro (el disco negro parecía una pegatina sobre el color del
  // jugador). Sin turno, el texto (blanco) translúcido; con él, el acento opaco de siempre.
  x.fondo_opa = 0;
  if (!turno && !b.estado) {
    x.borde = t.texto;
    x.borde_opa = t.boton_aro_opa;
  }
  return x;
}

ColoresCentro colores_centro(const CentroMesa &c, const Tema &t) {
  ColoresCentro x;
  x.fondo = t.mesa_separador;
  x.borde = t.mesa_centro_borde;
  // Paso 70.4: con un estado a la vista, el icono en el tono de su valor (la alerta manda).
  const ColorTono tono = c.alerta         ? ColorTono{t.bateria_critica, 255}
                         : c.estado >= 0 ? tema_tono(t, c.estado_tono)
                                         : tema_tono(t, c.tono);
  x.icono = tono.color;
  x.icono_opa = tono.opa;
  const ColorTono fila = tema_tono(t, c.tono);   // la punta, siempre en el de la fila
  x.punta = tema_mezcla(fila.color, t.mesa_separador, fila.opa);
  x.muesca = tema_color(t, c.muesca_color).acento;
  if (c.muesca_deducida) x.muesca = tema_mezcla(x.muesca, t.mesa_separador, t.opa_secundario);
  // El aro del turno (paso 59): el acento del que juega, más grueso; y "Tn", en él.
  const bool turno = c.turno_color >= 0;
  x.borde = turno ? tema_color(t, c.turno_color).acento : t.mesa_centro_borde;
  // Paso 70.4: sin turno, el aro en el tono del valor del estado (opaco: mezclado con el fondo).
  if (!turno && c.estado >= 0) {
    const ColorTono e = tema_tono(t, c.estado_tono);
    x.borde = tema_mezcla(e.color, t.mesa_separador, e.opa);
  }
  x.borde_ancho = turno ? MESA_CENTRO_BORDE_TURNO : MESA_CENTRO_BORDE;
  x.rotulo = turno ? tema_color(t, c.turno_color).acento : t.texto;
  return x;
}

MuescaCentro pose_centro_muesca(int angulo) {
  const double r = angulo * 3.14159265358979323846 / 180.0;
  const double c = cos(r), s = sin(r);
  return {static_cast<int>(lround(CENTRO_MUESCA_DESDE * c)),
          static_cast<int>(lround(CENTRO_MUESCA_DESDE * s)),
          static_cast<int>(lround(CENTRO_MUESCA_HASTA * c)),
          static_cast<int>(lround(CENTRO_MUESCA_HASTA * s))};
}

int pose_centro_punta(int angulo) {
  if (angulo < 0 || angulo % CENTRO_PUNTA_PASO_GEN != 0) return -1;
  const int k = angulo / CENTRO_PUNTA_PASO_GEN;
  return k < CENTRO_PUNTAS_N ? k : -1;
}

int centro_giro_indice(int giro) {
  for (int k = 0; k < MESA_GLIFOS_GIROS; k++) {
    if (mesa_capsula_giro[k] == giro) return k;
  }
  return -1;
}
