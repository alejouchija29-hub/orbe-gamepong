// prueba_centro_mesa.cpp — Pruebas de ui/centro_mesa en el PC, sin framework: el centro de la
// mesa (paso 55): cuándo se ve, qué icono y con qué giro, la punta y la muesca de la pareja, sus
// colores y sus imágenes. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "app/juego_json.h"
#include "app/partida.h"
#include "recursos/boton/boton_iconos.h"
#include "recursos/centro/centro_medidas.h"
#include "ui/aspecto_contador.h"
#include "ui/centro_mesa.h"
#include "ui/iconos_centro.h"
#include "ui/mesa.h"
#include "ui/navegacion.h"
#include "ui/tema.h"

#include "comprobar.h"
#include "juego_magic.h"

// Una partida de Commander con n jugadores en la disposición d.
static ConfigPartida config_de(Disposicion d, int n) {
  ConfigPartida c = magic_commander();
  c.jugadores = n;
  c.disposicion = d;
  return c;
}

static constexpr Disposicion TODAS[] = {Disposicion::Frente, Disposicion::Alrededor,
                                        Disposicion::DosYDos, Disposicion::Lista,
                                        Disposicion::Foco};

// Se ve en las mesas con sectores (FRENTE, MESA y DOS Y DOS) en todas las filas; en LISTA
// y FOCO, no.
static void prueba_visible() {
  for (const Disposicion d : TODAS) {
    const bool con = d == Disposicion::Frente || d == Disposicion::Alrededor ||
                     d == Disposicion::DosYDos;
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      const ConfigPartida c = config_de(d, n);
      const Partida p(juego_magic(), c);
      Navegacion nav(juego_magic(), c);
      for (int fila = 0; fila < juego_magic().n_contadores; fila++) {
        COMPROBAR(centro_mesa(p, nav).visible == con);
        nav.mover(Direccion::Abajo);
      }
    }
  }
}

// Los colores: el fondo en el negro de las rayas y el borde en su gris.
static void prueba_colores() {
  const Tema &t = tema_oscuro();
  const ConfigPartida c = config_de(Disposicion::Alrededor, 4);
  const Partida p(juego_magic(), c);
  const Navegacion nav(juego_magic(), c);
  const ColoresCentro k = colores_centro(centro_mesa(p, nav), t);
  COMPROBAR(k.fondo == t.mesa_separador);
  COMPROBAR(k.borde == t.mesa_centro_borde);
  // El centro de las mesas, opaco (el paso 69.9 solo quita el relleno del botón de abajo).
  COMPROBAR(k.fondo_opa == 255 && k.borde_opa == 255);
}

// Paso 69.9: el botón de abajo, sin relleno y con el aro en el texto (blanco) a boton_aro_opa;
// con el turno, el aro del acento del que juega, opaco y más grueso; el icono, como siempre (su
// tono o, con la alerta, la batería en su rojo, opaca).
static void prueba_colores_boton() {
  const Tema &t = tema_oscuro();
  BotonPartida b;
  b.visible = true;
  for (int k = 0; k <= static_cast<int>(TonoContador::Meta); k++) {
    b.tono = static_cast<TonoContador>(k);
    const ColoresCentro x = colores_boton(b, t);
    COMPROBAR(x.fondo_opa == 0);
    COMPROBAR(x.borde == t.texto && x.borde_opa == t.boton_aro_opa);
    COMPROBAR(x.borde_ancho == PARTIDA_BOTON_BORDE);
    const ColorTono tono = tema_tono(t, b.tono);
    COMPROBAR(x.icono == tono.color && x.icono_opa == tono.opa);
  }
  b.tono = TonoContador::Vidas;
  b.alerta = true;
  ColoresCentro x = colores_boton(b, t);
  COMPROBAR(x.icono == t.bateria_critica && x.icono_opa == 255 && x.fondo_opa == 0);
  COMPROBAR(x.borde == t.texto && x.borde_opa == t.boton_aro_opa);
  for (int color = 0; color < CONFIG_COLORES; color++) {
    b.turno_color = color;
    x = colores_boton(b, t);
    COMPROBAR(x.fondo_opa == 0);
    COMPROBAR(x.borde == tema_color(t, color).acento && x.borde_opa == 255);
    COMPROBAR(x.borde_ancho == PARTIDA_BOTON_BORDE_TURNO);
    COMPROBAR(x.rotulo == tema_color(t, color).acento);
    COMPROBAR(x.icono == t.bateria_critica);   // la alerta sigue en el icono
  }
  // Y el centro de las mesas, con o sin turno, sigue opaco y con su gris.
  CentroMesa c;
  c.visible = true;
  COMPROBAR(colores_centro(c, t).fondo_opa == 255 && colores_centro(c, t).borde_opa == 255);
  COMPROBAR(colores_centro(c, t).borde == t.mesa_centro_borde);
  c.turno_color = 3;
  COMPROBAR(colores_centro(c, t).fondo_opa == 255 && colores_centro(c, t).borde_opa == 255);
}

static void prueba_igualdad() {
  CentroMesa a, b;
  COMPROBAR(a == b);
  b.visible = true;
  COMPROBAR(!(a == b));
  b = a;
  b.muesca_color = 3;
  COMPROBAR(!(a == b));
}

// Las imágenes del script (paso 55.7): cada icono del catálogo (aspecto_icono_nombre) tiene
// el suyo a 26 px, y cada ángulo de mesa_angulo(), su punta, con su caja dentro del círculo.
static void prueba_recursos() {
  for (int i = 0; i < ASPECTO_ICONOS; i++) {
    const char *nombre = aspecto_icono_nombre(i);
    int hay = 0;
    for (int k = 0; k < CENTRO_ICONOS_N; k++) hay += igual(centro_icono_nombre[k], nombre);
    COMPROBAR(hay == 1);
  }
  COMPROBAR(CENTRO_ICONOS_N == ASPECTO_ICONOS);
  for (const Disposicion d : TODAS) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      for (int j = 0; j < n; j++) {
        const int a = mesa_angulo(d, n, j);
        if (a < 0) continue;
        COMPROBAR(a % CENTRO_PUNTA_PASO_GEN == 0 && a / CENTRO_PUNTA_PASO_GEN < CENTRO_PUNTAS_N);
      }
    }
  }
  for (int k = 0; k < CENTRO_PUNTAS_N; k++) {
    const int16_t *c = centro_punta_caja[k];
    COMPROBAR(c[0] > 0 && c[1] > 0 && c[0] % 2 == 0 && c[1] % 2 == 0);
  }
}

// Ir a la primera fila de un contador por rival (COMANDANTE en Magic).
static void ir_a_pareja(Navegacion &nav) {
  while (!nav.en_por_rival()) {
    if (nav.mover(Direccion::Abajo) != ResultadoMover::Movido) break;
  }
}

// El icono es el de la fila y mira al jugador de la navegación: FRENTE derecho, MESA con el giro
// de su asiento, DOS Y DOS con 4 a 0° o 180°; su tono, el del contador. Sin pareja, sin punta ni
// muesca.
static void prueba_giro_y_fila() {
  for (const Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos}) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      const ConfigPartida c = config_de(d, n);
      const Partida p(juego_magic(), c);
      for (int j = 0; j < n; j++) {
        Navegacion nav(juego_magic(), c);
        nav.elegir_jugador(j);
        const CentroMesa x = centro_mesa(p, nav);
        COMPROBAR(x.visible && x.contador == MAGIC_VIDAS && x.tono == TonoContador::Vidas);
        COMPROBAR(!x.pareja && x.angulo_punta == 0 && x.angulo_muesca == 0);
        const int giro = d == Disposicion::Frente ? 0 : mesa_asiento(d, n, j).giro;
        COMPROBAR(x.giro == giro);
        COMPROBAR(centro_giro_indice(x.giro) >= 0);
        if (mesa_cuadrada(d, n)) COMPROBAR(x.giro == (j < 2 ? 0 : 180));
        nav.mover(Direccion::Abajo);
        const CentroMesa y = centro_mesa(p, nav);
        COMPROBAR(y.contador == MAGIC_VENENO && y.tono == TonoContador::Veneno && y.giro == giro);
      }
    }
  }
  COMPROBAR(centro_giro_indice(45) == -1 && centro_giro_indice(270) >= 0);
}

// COMANDANTE: el icono mira a la víctima (el jugador de la navegación); la punta, hacia ella; la
// muesca, hacia el rival elegido y en su color. Los colores: la punta, el tono opaco ya mezclado;
// la muesca, el acento del rival.
static void prueba_pareja() {
  const Tema &t = tema_oscuro();
  for (const Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos}) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      ConfigPartida c = config_de(d, n);
      for (int j = 0; j < n; j++) c.colores[j] = static_cast<uint8_t>((j + 3) % TEMA_PALETA);
      const Partida p(juego_magic(), c);
      for (int v = 0; v < n; v++) {
        for (int r = 0; r < n; r++) {
          if (r == v) continue;
          Navegacion nav(juego_magic(), c);
          nav.elegir_jugador(v);
          ir_a_pareja(nav);
          COMPROBAR(nav.en_por_rival());
          nav.elegir_rival(r);
          COMPROBAR(nav.contador().rival == r && nav.jugador() == v);
          const CentroMesa x = centro_mesa(p, nav);
          COMPROBAR(x.visible && x.pareja && x.contador == MAGIC_COMANDANTE);
          COMPROBAR(x.tono == TonoContador::Comandante);
          COMPROBAR(x.giro == mesa_asiento(d, n, v).giro);
          COMPROBAR(x.angulo_punta == mesa_angulo(d, n, v));
          COMPROBAR(x.angulo_muesca == mesa_angulo(d, n, r));
          COMPROBAR(x.muesca_color == c.colores[r]);
          COMPROBAR(pose_centro_punta(x.angulo_punta) >= 0);
          const ColoresCentro k = colores_centro(x, t);
          const ColorTono tono = tema_tono(t, TonoContador::Comandante);
          COMPROBAR(k.icono == tono.color && k.icono_opa == tono.opa);
          COMPROBAR(k.punta == tema_mezcla(tono.color, t.mesa_separador, tono.opa));
          COMPROBAR(k.muesca == tema_color(t, c.colores[r]).acento);
        }
      }
    }
  }
  // VIDAS: el icono, en el texto a opa_secundario; la punta (si la hubiera), ya mezclada.
  const CentroMesa vidas = centro_mesa(Partida(juego_magic(), config_de(Disposicion::Frente, 2)),
                                       Navegacion(juego_magic(), config_de(Disposicion::Frente, 2)));
  const ColoresCentro k = colores_centro(vidas, t);
  COMPROBAR(k.icono == t.texto && k.icono_opa == t.opa_secundario);
  COMPROBAR(k.punta == tema_mezcla(t.texto, t.mesa_separador, t.opa_secundario));
}

// Paso 68: en VIDAS (atribuible), la pareja es la víctima y su atacante: elegido, la muesca en su
// acento; deducido del turno, mezclada a opa_secundario; sin atacante (o él mismo), nada. En
// IMPUESTO (no atribuible), nunca.
static void prueba_atacante() {
  const Tema &t = tema_oscuro();
  for (const Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos}) {
    ConfigPartida c = config_de(d, 4);
    c.ajustes[MAGIC_IMPUESTO] = 1;
    const Partida p(juego_magic(), c);
    Navegacion nav(juego_magic(), c);
    nav.elegir_jugador(2);
    COMPROBAR(!centro_mesa(p, nav).pareja && !centro_mesa(p, nav, {2, false}).pareja);
    const CentroMesa x = centro_mesa(p, nav, {1, false});
    COMPROBAR(x.pareja && x.angulo_punta == mesa_angulo(d, 4, 2));
    COMPROBAR(x.angulo_muesca == mesa_angulo(d, 4, 1) && x.muesca_color == c.colores[1]);
    COMPROBAR(!x.muesca_deducida);
    COMPROBAR(colores_centro(x, t).muesca == tema_color(t, c.colores[1]).acento);
    const CentroMesa y = centro_mesa(p, nav, {1, true});
    COMPROBAR(y.pareja && y.muesca_deducida && !(x == y));
    COMPROBAR(colores_centro(y, t).muesca ==
              tema_mezcla(tema_color(t, c.colores[1]).acento, t.mesa_separador, t.opa_secundario));
    nav.elegir_contador(MAGIC_IMPUESTO);
    COMPROBAR(!centro_mesa(p, nav, {1, false}).pareja);
  }
}

// La muesca, de r 25 a 31 en su ángulo (a medio píxel en diagonal, 0,71, por el redondeo). La
// punta: su tinta (la mide el script, CENTRO_*_TINTA_*), a 2 px o más de la del icono más
// grande y en el círculo (r ≤ 32); y la caja de cada una, hacia su ángulo.
static void prueba_poses() {
  for (int k = 0; k < CENTRO_PUNTAS_N; k++) {
    const int a = k * CENTRO_PUNTA_PASO_GEN;
    const MuescaCentro m = pose_centro_muesca(a);
    const double r = a * 3.14159265358979 / 180;
    COMPROBAR(std::hypot(m.x0 - CENTRO_MUESCA_DESDE * std::cos(r),
                         m.y0 - CENTRO_MUESCA_DESDE * std::sin(r)) <= 0.71);
    COMPROBAR(std::hypot(m.x1 - CENTRO_MUESCA_HASTA * std::cos(r),
                         m.y1 - CENTRO_MUESCA_HASTA * std::sin(r)) <= 0.71);
    COMPROBAR(pose_centro_punta(a) == k);
    const int16_t *c = centro_punta_caja[k];
    // El centro de su caja, hacia su ángulo (a menos de 15°) y entre la base y el vértice.
    COMPROBAR(std::cos(std::atan2(c[3], c[2]) - r) > std::cos(15 * 3.14159265358979 / 180));
    const double rc = std::hypot(c[2], c[3]);
    COMPROBAR(rc >= CENTRO_PUNTA_BASE - 1 && rc <= CENTRO_PUNTA_VERTICE + 1);
  }
  COMPROBAR(CENTRO_ICONO_TINTA_LEJOS_D <= 10 * CENTRO_ICONO_RADIO_MAX_GEN);
  COMPROBAR(CENTRO_PUNTA_TINTA_CERCA_D >= CENTRO_ICONO_TINTA_LEJOS_D + 20);
  COMPROBAR(CENTRO_PUNTA_TINTA_LEJOS_D <= 10 * MESA_CENTRO_RADIO);
  COMPROBAR(pose_centro_punta(7) == -1 && pose_centro_punta(-15) == -1 && pose_centro_punta(360) == -1);
  // Paso 69: los iconos del botón de abajo (32 px) y su aviso, dentro del círculo (r 25) sin
  // tocar el aro del turno (3 px) y con 1 px de aire; los mismos que los del centro.
  COMPROBAR(BOTON_ICONO_RADIO_MAX_GEN == PARTIDA_BOTON_RADIO - PARTIDA_BOTON_BORDE_TURNO - 1);
  COMPROBAR(BOTON_ICONO_TINTA_LEJOS_D <= 10 * BOTON_ICONO_RADIO_MAX_GEN);
  COMPROBAR(BOTON_ALERTA_TINTA_LEJOS_D <= 10 * BOTON_ICONO_RADIO_MAX_GEN);
  COMPROBAR(BOTON_ICONOS_N == CENTRO_ICONOS_N);
  std::printf("prueba_centro_mesa: la tinta del icono, hasta r %.1f; la de la punta, de r %.1f a"
              " %.1f\n", CENTRO_ICONO_TINTA_LEJOS_D / 10.0, CENTRO_PUNTA_TINTA_CERCA_D / 10.0,
              CENTRO_PUNTA_TINTA_LEJOS_D / 10.0);
}

// Con otro juego (Pokémon), lo mismo sin nombrar contadores: el icono y el tono de cada fila
// salen de su definición.
static void prueba_otro_juego() {
  static JuegoCargado j;
  juego_de_fichero("pruebas/juegos/es/pokemon.json", j);
  const DefinicionJuego &def = j.def;
  ConfigPartida c = config_de_serie(def);
  c.disposicion = Disposicion::Alrededor;
  const Partida p(def, c);
  Navegacion nav(def, c);
  for (int f = 0; f < nav.filas(); f++) {
    const CentroMesa x = centro_mesa(p, nav);
    const DefContador &dc = def.contadores[nav.contador().indice];
    TonoContador tono = TonoContador::Vidas;
    aspecto_tono(dc.tono, tono);
    COMPROBAR(x.visible && x.contador == nav.contador().indice && x.tono == tono);
    COMPROBAR(x.pareja == dc.por_rival);
    nav.mover(Direccion::Abajo);
  }
}

// La alerta de la batería crítica (paso 57): en fase cada CENTRO_ALERTA_MS (de 700 a 1399 ms,
// sí; de 0 a 699, no), solo crítica y sin USB; el icono en bateria_critica, opaco; la punta, igual.
static void prueba_alerta() {
  EstadoBateria e;
  e.conocido = true;
  e.critica = true;
  e.baja = true;
  e.porcentaje = 4;
  COMPROBAR(!centro_alerta(e, 0) && !centro_alerta(e, 699));
  COMPROBAR(centro_alerta(e, 700) && centro_alerta(e, 1399) && !centro_alerta(e, 1400));
  e.usb = true;
  COMPROBAR(!centro_alerta(e, 700));
  e.usb = false;
  e.critica = false;
  COMPROBAR(!centro_alerta(e, 700));
  const Tema &t = tema_oscuro();
  CentroMesa c;
  c.tono = TonoContador::Veneno;
  const ColoresCentro normal = colores_centro(c, t);
  c.alerta = true;
  const ColoresCentro alerta = colores_centro(c, t);
  COMPROBAR(alerta.icono == t.bateria_critica && alerta.icono_opa == 255);
  COMPROBAR(alerta.punta == normal.punta && alerta.fondo == normal.fondo);
  BotonPartida b;
  b.alerta = true;
  COMPROBAR(colores_boton(b, t).icono == t.bateria_critica);
  b.alerta = false;
  COMPROBAR(colores_boton(b, t).icono == t.texto && colores_boton(b, t).icono_opa == t.opa_secundario);
  // El botón de abajo: en LISTA y FOCO, con el icono de la fila.
  ConfigPartida k = magic_commander();
  k.disposicion = Disposicion::Foco;
  Partida p(juego_magic(), k);
  Navegacion nav(juego_magic(), k);
  BotonPartida u = boton_partida(p, nav);
  COMPROBAR(u.visible && u.icono == centro_icono_indice("heart") && u.icono == 0 && !u.alerta);
  nav.elegir_contador(MAGIC_VENENO);
  u = boton_partida(p, nav);
  COMPROBAR(u.icono == centro_icono_indice("drop") && u.tono == TonoContador::Veneno);
  k.disposicion = Disposicion::Frente;
  Partida f(juego_magic(), k);
  COMPROBAR(!boton_partida(f, nav).visible);
  COMPROBAR(centro_icono_indice(nullptr) == -1 && centro_icono_indice("nada") == -1);
}

// El turno (paso 59.6): el aro en el acento del que juega, de 3 px (2 sin turno), en el centro y en
// el botón; centro_poner_turno() lo pone solo en el que se ve; el rótulo, con su regla de tallas.
static void prueba_turno() {
  const Tema &t = tema_oscuro();
  CentroMesa c;
  c.visible = true;
  ColoresCentro k = colores_centro(c, t);
  COMPROBAR(k.borde == t.mesa_centro_borde && k.borde_ancho == MESA_CENTRO_BORDE);
  COMPROBAR(k.rotulo == t.texto);
  for (int color = 0; color < CONFIG_COLORES; color++) {
    c.turno_color = color;
    k = colores_centro(c, t);
    COMPROBAR(k.borde == tema_color(t, color).acento && k.borde_ancho == MESA_CENTRO_BORDE_TURNO);
    COMPROBAR(k.rotulo == tema_color(t, color).acento);
    COMPROBAR(k.fondo == t.mesa_separador);
    // Con la alerta, el icono sigue siendo la batería; el aro, el del turno.
    c.alerta = true;
    COMPROBAR(colores_centro(c, t).borde == k.borde && colores_centro(c, t).icono == t.bateria_critica);
    c.alerta = false;
  }
  BotonPartida b;
  b.visible = true;
  COMPROBAR(colores_boton(b, t).borde_ancho == PARTIDA_BOTON_BORDE);
  b.turno_color = 5;
  COMPROBAR(colores_boton(b, t).borde == tema_color(t, 5).acento &&
            colores_boton(b, t).borde_ancho == PARTIDA_BOTON_BORDE_TURNO);
  // Solo en el que se ve.
  IndicadorTurno it;
  it.color = 2;
  it.rotulo = true;
  it.numero = 123;
  CentroMesa centro;
  centro.visible = true;
  BotonPartida boton;
  centro_poner_turno(centro, boton, it);
  COMPROBAR(centro.turno_color == 2 && centro.rotulo && boton.turno_color == -1 && !boton.rotulo);
  COMPROBAR(igual(centro.rotulo_turno.texto, "T123") && centro.rotulo_turno.talla == 14);
  CentroMesa oculto;
  BotonPartida abajo;
  abajo.visible = true;
  centro_poner_turno(oculto, abajo, it);
  COMPROBAR(oculto.turno_color == -1 && abajo.turno_color == 2);
  COMPROBAR(igual(abajo.rotulo_turno.texto, "123") && abajo.rotulo_turno.talla == 14);
  // Cambiar el turno o el rótulo cambia la igualdad (la vista repinta).
  CentroMesa x = centro;
  x.rotulo = false;
  COMPROBAR(!(x == centro));
  BotonPartida y = abajo;
  y.turno_color = 1;
  COMPROBAR(!(y == abajo));
  // Con 3 px de aro, la punta sigue dentro (vértice a 29, por dentro del borde).
  COMPROBAR(CENTRO_PUNTA_VERTICE < MESA_CENTRO_RADIO - MESA_CENTRO_BORDE_TURNO + 1);
}

// El estado a la vista (paso 70.4): sin valor, el botón de siempre; con DIA, el sol en oro en el
// centro (su entrada de IconosCentro) y en el botón de abajo; con dos estados con valor, uno cada
// CENTRO_ESTADO_MS; el aro, sin turno, en el tono del valor; con turno, el del que juega; la
// alerta manda sobre el icono.
static void prueba_estado() {
  DefinicionJuego d = juego_magic();
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  COMPROBAR(centro_estado(d, e, 0) == -1);
  const ConfigPartida c = config_de(Disposicion::Frente, 4);
  const Partida p(d, c);
  Navegacion nav(d, c);
  CentroMesa x = centro_mesa(p, nav);
  BotonPartida b = boton_partida(p, nav);
  const CentroMesa antes = x;
  centro_poner_estado(x, b, d, e, centro_estado(d, e, 0));
  COMPROBAR(x == antes && x.estado == -1 && !b.visible && !b.estado);
  marcadores_poner_valor(d, e, 2, 0);   // DIA
  COMPROBAR(centro_estado(d, e, 0) == 2 && centro_estado(d, e, 99999) == 2);
  centro_poner_estado(x, b, d, e, 2);
  COMPROBAR(x.estado == iconos_centro_estado(2, 0) && x.estado_tono == TonoContador::Oro);
  COMPROBAR(x.contador == antes.contador && !(x == antes));
  const Tema &t = tema_oscuro();
  ColoresCentro k = colores_centro(x, t);
  COMPROBAR(k.icono == tema_tono(t, TonoContador::Oro).color);
  COMPROBAR(k.borde == tema_mezcla(tema_tono(t, TonoContador::Oro).color, t.mesa_separador,
                                   tema_tono(t, TonoContador::Oro).opa));
  // Con turno, el aro es del que juega; el icono sigue en oro.
  x.turno_color = 2;
  k = colores_centro(x, t);
  COMPROBAR(k.borde == tema_color(t, 2).acento && k.icono == tema_tono(t, TonoContador::Oro).color);
  // La alerta manda sobre el icono.
  x.alerta = true;
  COMPROBAR(colores_centro(x, t).icono == t.bateria_critica);

  // El botón de abajo (FOCO): el sol a 32 px y en oro; sin turno, el aro en oro y opaco.
  const ConfigPartida u = config_de(Disposicion::Foco, 4);
  const Partida pu(d, u);
  Navegacion nu(d, u);
  CentroMesa sin;
  BotonPartida bu = boton_partida(pu, nu);
  centro_poner_estado(sin, bu, d, e, 2);
  COMPROBAR(!sin.visible && sin.estado == -1);
  COMPROBAR(bu.estado && bu.icono == centro_icono_indice("sun") && bu.tono == TonoContador::Oro);
  ColoresCentro kb = colores_boton(bu, t);
  COMPROBAR(kb.icono == tema_tono(t, TonoContador::Oro).color && kb.borde_opa == 255);
  bu.turno_color = 1;
  kb = colores_boton(bu, t);
  COMPROBAR(kb.borde == tema_color(t, 1).acento);

  // Dos estados con valor: se alternan cada CENTRO_ESTADO_MS, en el orden del juego.
  d.marcadores[3] = d.marcadores[2];   // BENDICION pasa a ser otro estado
  e.v[3] = MARCADOR_SIN_VALOR;
  marcadores_poner_valor(d, e, 3, 1);   // NOCHE
  COMPROBAR(centro_estado(d, e, 0) == 2 && centro_estado(d, e, CENTRO_ESTADO_MS - 1) == 2);
  COMPROBAR(centro_estado(d, e, CENTRO_ESTADO_MS) == 3);
  COMPROBAR(centro_estado(d, e, 2 * CENTRO_ESTADO_MS) == 2);
  BotonPartida b2 = boton_partida(pu, nu);
  centro_poner_estado(sin, b2, d, e, 3);
  COMPROBAR(b2.icono == centro_icono_indice("moon") && b2.tono == TonoContador::Lila);
}

int main() {
  prueba_estado();
  prueba_colores_boton();
  prueba_turno();
  prueba_giro_y_fila();
  prueba_pareja();
  prueba_atacante();
  prueba_poses();
  prueba_otro_juego();
  prueba_recursos();
  prueba_visible();
  prueba_colores();
  prueba_igualdad();
  prueba_alerta();
  return comprobar_resumen("prueba_centro_mesa");
}
