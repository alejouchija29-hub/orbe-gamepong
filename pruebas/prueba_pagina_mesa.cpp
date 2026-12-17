// prueba_pagina_mesa.cpp — Pruebas de ui/pagina_mesa en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <initializer_list>

#include "app/partida.h"
#include "ui/mesa.h"
#include "ui/navegacion.h"
#include "ui/pagina_mesa.h"
#include "ui/marcas_mesa.h"
#include "recursos/marcas/marcas_iconos.h"
#include "ui/tema.h"

#include "medida_fuente.h"
#include "juego_magic.h"
#include "comprobar.h"

static constexpr Contador VIDAS = {MAGIC_VIDAS};
static constexpr Contador VENENO = {MAGIC_VENENO};
static constexpr Contador cmd(int rival) {
  return {MAGIC_COMANDANTE, rival};
}


// Una partida de Commander (40 vidas, veneno y comandante) con n jugadores, en FRENTE.
static ConfigPartida config_de(int n) {
  ConfigPartida c = magic_commander();
  c.jugadores = n;
  c.disposicion = Disposicion::Frente;
  return c;
}

static void prueba_textos() {
  const ConfigPartida c = config_de(4);
  Partida p(juego_magic(), c);
  Navegacion n(juego_magic(), c);
  n.elegir_jugador(2);
  const PaginaMesa m = pagina_mesa(p, n, Idioma::Es);
  COMPROBAR(m.disposicion == Disposicion::Frente);
  COMPROBAR(m.jugadores == 4);
  COMPROBAR(m.elegido == 2);
  const char *rotulos[] = {"J1", "J2", "J3", "J4"};
  for (int j = 0; j < 4; j++) {
    const SectorMesa &s = m.sectores[j];
    COMPROBAR(s.jugador == j);
    COMPROBAR(s.valor == 40);
    COMPROBAR(igual(s.numero, "40"));
    COMPROBAR(igual(s.rotulo, rotulos[j]));
    COMPROBAR(igual(s.etiqueta, "VIDAS"));
    COMPROBAR(s.elegido == (j == 2));
    COMPROBAR(s.lleva_etiqueta == (j == 2));   // VIDAS solo debajo del elegido
    COMPROBAR(!s.perdido);
  }

  // Negativo y de tres cifras.
  p.sumar(0, VIDAS, -45);
  p.sumar(1, VIDAS, 900);
  const PaginaMesa m2 = pagina_mesa(p, n, Idioma::Es);
  COMPROBAR(igual(m2.sectores[0].numero, "-5") && m2.sectores[0].valor == -5);
  COMPROBAR(igual(m2.sectores[1].numero, "940"));

  // En inglés (paso 34): "Pn"; lo demás, igual. La etiqueta es la del juego (paso 63): con
  // el Magic en español, "VIDAS" también con la placa en inglés.
  const PaginaMesa en = pagina_mesa(p, n, Idioma::En);
  const char *pn[] = {"P1", "P2", "P3", "P4"};
  for (int j = 0; j < 4; j++) {
    COMPROBAR(igual(en.sectores[j].rotulo, pn[j]));
    COMPROBAR(igual(en.sectores[j].etiqueta, "VIDAS"));
    COMPROBAR(igual(en.sectores[j].numero, m2.sectores[j].numero));
    COMPROBAR(en.sectores[j].lleva_etiqueta == m2.sectores[j].lleva_etiqueta);
  }
  COMPROBAR(!(en == m2));   // otro idioma, otra página: la vista repinta los textos

  // Con 2, los sectores de J3 y J4 no se rellenan.
  const ConfigPartida c2 = config_de(2);
  const PaginaMesa d = pagina_mesa(Partida(juego_magic(), c2), Navegacion(juego_magic(), c2),
                                   Idioma::Es);
  COMPROBAR(d.jugadores == 2 && d.elegido == 0);
  COMPROBAR(d.sectores[0].elegido && !d.sectores[1].elegido);
  COMPROBAR(igual(d.sectores[2].numero, "") && igual(d.sectores[3].rotulo, ""));
}

// Pierde por cualquier causa: vidas a 0 o menos, 10 de veneno o 21 de un comandante (que
// también le quita vidas, pero de 40 le quedan 19: pierde por el comandante).
static void prueba_perdido() {
  const ConfigPartida c = config_de(4);
  Partida p(juego_magic(), c);
  p.sumar(0, VIDAS, -40);
  p.sumar(1, VENENO, 10);
  p.sumar(2, cmd(0), 21);
  const PaginaMesa m = pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es);
  COMPROBAR(m.sectores[0].perdido && m.sectores[0].valor == 0);
  COMPROBAR(m.sectores[1].perdido && m.sectores[1].valor == 40);
  COMPROBAR(m.sectores[2].perdido && m.sectores[2].valor == 19);
  COMPROBAR(!m.sectores[3].perdido);

  // Y vuelve si se corrige.
  p.sumar(0, VIDAS, 1);
  COMPROBAR(!pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es).sectores[0].perdido);
}

static void prueba_comparar() {
  const ConfigPartida c = config_de(3);
  Partida p(juego_magic(), c);
  Navegacion n(juego_magic(), c);
  const PaginaMesa a = pagina_mesa(p, n, Idioma::Es);
  COMPROBAR(a == pagina_mesa(p, n, Idioma::Es));

  Partida q(juego_magic(), c);
  q.sumar(2, VIDAS, -1);
  COMPROBAR(!(a == pagina_mesa(q, n, Idioma::Es)));   // cambia un número

  Navegacion otro(juego_magic(), c);
  otro.elegir_jugador(1);
  COMPROBAR(!(a == pagina_mesa(p, otro, Idioma::Es)));   // cambia el elegido

  Partida r(juego_magic(), c);
  r.sumar(1, VENENO, 10);
  COMPROBAR(!(a == pagina_mesa(r, n, Idioma::Es)));   // pierde uno sin cambiar sus vidas

  // Lo de más allá de los que juegan no cuenta.
  PaginaMesa b = a;
  std::strcpy(b.sectores[3].numero, "99");
  COMPROBAR(a == b);
  b.disposicion = Disposicion::Lista;
  COMPROBAR(!(a == b));
  PaginaMesa e = a;
  e.sectores[0].llenado = 999;
  COMPROBAR(!(a == e));   // el llenado también cuenta
}

static void prueba_colores(int n) {
  const Tema &t = tema_oscuro();
  const ConfigPartida c = config_de(n);
  Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  nav.elegir_jugador(n - 1);
  p.sumar(0, VIDAS, -40);   // J1 pierde (y no es el elegido)
  const PaginaMesa m = pagina_mesa(p, nav, Idioma::Es);
  for (int j = 0; j < n; j++) {
    const SectorMesa &s = m.sectores[j];
    const ColoresSector k = colores_sector(s, t);
    const ColoresJugador cj = tema_color(t, j);
    // El fondo siempre el suyo, también si ha perdido: el del elegido tal cual y el de los
    // demás, atenuado hacia el negro (paso 54).
    COMPROBAR(k.fondo == (j == n - 1 ? cj.fondo : tema_atenuado(t, cj.fondo)));
    COMPROBAR(k.fondo != cj.fondo || j == n - 1);
    COMPROBAR(k.separador == t.mesa_separador);
    if (j == 0) {
      // Ha perdido sin ser el elegido: rojo opaco (no se atenúa) y arco fino, entero.
      COMPROBAR(k.numero == t.letal && k.numero_opa == 255);
      COMPROBAR(k.etiqueta == t.letal && k.etiqueta_opa == 255);
      COMPROBAR(k.rotulo == t.letal);
      COMPROBAR(k.arco_visible && k.arco == t.letal && k.arco_ancho == MESA_ARCO_PERDIDO);
      COMPROBAR(k.arco_vacio_opa == 255);
    } else if (j == n - 1) {
      // El elegido: blanco opaco, "Jn" y arco grueso en su acento.
      COMPROBAR(k.numero == t.texto && k.numero_opa == 255);
      COMPROBAR(k.etiqueta == t.texto && k.etiqueta_opa == t.opa_secundario);
      COMPROBAR(k.rotulo == cj.acento);
      COMPROBAR(k.arco_visible && k.arco == cj.acento && k.arco_ancho == MESA_ARCO_ELEGIDO);
    } else {
      // Los demás: blanco atenuado (paso 54), "Jn" en su acento y sin arco.
      COMPROBAR(k.numero == t.texto && k.numero_opa == t.opa_atenuado);
      COMPROBAR(k.etiqueta == t.texto && k.etiqueta_opa == t.opa_secundario);
      COMPROBAR(k.rotulo == cj.acento);
      COMPROBAR(!k.arco_visible && k.arco_ancho == 0);
    }
  }

  // El elegido que ha perdido: rojo (también VIDAS, opaco como el rótulo letal de la
  // celda) con el arco grueso.
  Navegacion n0(juego_magic(), c);
  const SectorMesa s0 = pagina_mesa(p, n0, Idioma::Es).sectores[0];
  COMPROBAR(s0.elegido && s0.perdido && s0.lleva_etiqueta);
  const ColoresSector k0 = colores_sector(s0, t);
  COMPROBAR(k0.numero == t.letal && k0.numero_opa == 255 && k0.rotulo == t.letal);
  COMPROBAR(k0.etiqueta == t.letal && k0.etiqueta_opa == 255);
  COMPROBAR(k0.arco_visible && k0.arco == t.letal && k0.arco_ancho == MESA_ARCO_ELEGIDO);
  COMPROBAR(k0.fondo == tema_color(t, 0).fondo);
}

static void prueba_tallas() {
  COMPROBAR(mesa_textos(2).talla == MESA_TALLA_2);
  COMPROBAR(mesa_textos(3).talla == MESA_TALLA_3);
  COMPROBAR(mesa_textos(4).talla == MESA_TALLA_4);
  COMPROBAR(mesa_textos(1).talla == MESA_TALLA_2);   // acotados, como mesa_asiento
  COMPROBAR(mesa_textos(9).talla == MESA_TALLA_4);
  // Más jugadores, sectores más estrechos: número igual o más pequeño (desde el paso 55, la
  // 58 con 2 y 3).
  COMPROBAR(MESA_TALLA_2 >= MESA_TALLA_3 && MESA_TALLA_3 >= MESA_TALLA_4);
  // El alto medido de cada fuente va con su talla.
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    COMPROBAR(mesa_textos(n).numero_alto == mesa_numero_alto(mesa_textos(n).talla));
  }
  COMPROBAR(mesa_numero_alto(72) == 53 && mesa_numero_alto(64) == 47);
  COMPROBAR(mesa_numero_alto(58) == 42 && mesa_numero_alto(52) == 38);
  // Y es la línea de cada fuente (con solo dígitos, tan alta como su tinta).
  COMPROBAR(fuente_alto(montserrat_mesa_72) == MESA_NUMERO_ALTO_72);
  COMPROBAR(fuente_alto(montserrat_mesa_64) == MESA_NUMERO_ALTO_64);
  COMPROBAR(fuente_alto(montserrat_mesa_58) == MESA_NUMERO_ALTO_58);
  COMPROBAR(fuente_alto(montserrat_mesa_52) == MESA_NUMERO_ALTO_52);
}

// --- Medidas: que "Jn" y "VIDAS" caben en el sector ---
// Los anchos (px) se miden al momento con las fuentes que los pintan (medida_fuente):
// "Jn" en la Montserrat 24 y "VIDAS" en la 14.
static int s_ancho_jn(const char *texto) { return fuente_ancho(montserrat_texto_24, texto); }
static int s_ancho_vidas(const char *texto) { return fuente_ancho(montserrat_texto_14, texto); }

// Hasta dónde puede llegar un texto desde el centro: el borde de dentro del arco del
// elegido (el anillo de 348 px: r = 174 menos sus 7 px, 167) con 3 px de margen.
static constexpr double TEXTO_RADIO_MAX = 174 - MESA_ARCO_ELEGIDO - 3;
// Lo que se deja entre un texto y el borde de la raya (de MESA_SEPARADOR_ANCHO px).
static constexpr double SEPARADOR_MARGEN = 4;

// El rectángulo de w × h centrado en (cx, cy) cabe en el sector a1..a2: sus cuatro
// esquinas (el sector, como mucho de 180°, y el círculo son convexos: si caben las
// esquinas, cabe todo) quedan del lado de dentro de las dos rayas, a su margen, y dentro
// del radio. El lado de dentro con la convención de mesa.h (y abajo, grados en el sentido
// de las agujas del reloj): girando de a1 hacia a2, el producto vectorial d(a1) × P es
// positivo, y P × d(a2) también; su valor es la distancia a la raya.
// La caja de x0..x1 × y0..y1 (px respecto al centro de la pantalla) cabe en el sector.
static bool s_cabe_caja(int a1, int a2, double x0, double x1, double y0, double y1) {
  const double pi = 3.14159265358979;
  const double r1 = a1 * pi / 180, r2 = a2 * pi / 180;
  const double ux = std::cos(r1), uy = std::sin(r1), vx = std::cos(r2), vy = std::sin(r2);
  const double raya = MESA_SEPARADOR_ANCHO / 2.0 + SEPARADOR_MARGEN;
  for (int i = 0; i < 4; i++) {
    const double x = i & 1 ? x1 : x0;
    const double y = i & 2 ? y1 : y0;
    if (ux * y - uy * x < raya) return false;
    if (x * vy - y * vx < raya) return false;
    if (std::sqrt(x * x + y * y) > TEXTO_RADIO_MAX) return false;
  }
  return true;
}

static bool s_cabe(int a1, int a2, double cx, double cy, double w, double h) {
  return s_cabe_caja(a1, a2, cx - w / 2, cx + w / 2, cy - h / 2, cy + h / 2);
}

// --- Medidas del número (montserrat_mesa_72, _64, _58 y _52) ---
// Se miden al momento sobre sus .c (medida_fuente): el ancho como lo mide LVGL (los
// avances con el kerning con el siguiente, cada glifo redondeado a px) y hasta dónde
// llega la tinta en x, con las cajas de los glifos (lv_font_conv las recorta a su tinta;
// alguna, como la de '-' en la 72, deja 1 px sin tinta: la caja es la cota segura).
struct FuenteMesa {
  int talla;
  const lv_font_t *fuente;
};
static const FuenteMesa s_fuentes[] = {
  {72, &montserrat_mesa_72},
  {64, &montserrat_mesa_64},
  {58, &montserrat_mesa_58},
  {52, &montserrat_mesa_52},
};

static const FuenteMesa *s_fuente(int talla) {
  for (const FuenteMesa &f : s_fuentes) {
    if (f.talla == talla) return &f;
  }
  return nullptr;
}

// Ancho del número como lo mide LVGL y hasta dónde llega su tinta en x, respecto al
// centro de su etiqueta (de ancho par, centrada en cx, con el texto centrado: LVGL
// empieza a escribir en (ancho_etiqueta - ancho) / 2, es decir, a -(ancho + 1) / 2
// del centro).
struct MedidaNumero {
  int ancho, izquierda, derecha;
};
// Lo mismo con la pluma empezando en x (el borde izquierdo de la etiqueta).
static MedidaNumero s_medir_desde(const FuenteMesa &f, const char *texto, int pluma) {
  const TintaFuente t = fuente_caja(*f.fuente, texto);
  return {fuente_ancho(*f.fuente, texto), pluma + t.izquierda, pluma + t.derecha};
}

static MedidaNumero s_medir(const FuenteMesa &f, const char *texto) {
  const int ancho = s_medir_desde(f, texto, 0).ancho;
  return s_medir_desde(f, texto, -((ancho + 1) / 2));
}

static void prueba_medidas() {
  // La cuenta: un cuadrado de 10 en el sector de la derecha con 2, y fuera si pisa la raya.
  COMPROBAR(s_cabe(270, 450, 88, 0, 10, 10));
  COMPROBAR(!s_cabe(270, 450, 4, 0, 10, 10));
  COMPROBAR(!s_cabe(270, 450, 165, 0, 10, 10));

  // Lo que se midió sobre los .c (avance de LVGL; tinta): "444", el más ancho de todos en
  // las cuatro, y "999" y "-99".
  const FuenteMesa &f72 = *s_fuente(72), &f64 = *s_fuente(64), &f52 = *s_fuente(52);
  COMPROBAR(s_medir(f72, "444").ancho == 147);
  COMPROBAR(s_medir(f72, "444").derecha - s_medir(f72, "444").izquierda == 145);
  COMPROBAR(s_medir(f72, "999").ancho == 135 && s_medir(f72, "-99").ancho == 118);
  COMPROBAR(s_medir(f64, "444").ancho == 129);
  COMPROBAR(s_medir(f64, "444").derecha - s_medir(f64, "444").izquierda == 127);
  const FuenteMesa &f58 = *s_fuente(58);
  COMPROBAR(s_medir(f58, "444").ancho == 117);
  COMPROBAR(s_medir(f58, "444").derecha - s_medir(f58, "444").izquierda == 116);
  COMPROBAR(s_medir(f52, "444").ancho == 105);
  COMPROBAR(s_medir(f52, "444").derecha - s_medir(f52, "444").izquierda == 104);

  // FRENTE, con sus tallas (MESA, con los textos girados, en prueba_pose_mesa).
  const Disposicion d = Disposicion::Frente;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = config_de(n);
    const PaginaMesa m = pagina_mesa(Partida(juego_magic(), c), Navegacion(juego_magic(), c),
                                     Idioma::Es);
    const TextosMesa tx = mesa_textos(n);
    const FuenteMesa *f = s_fuente(tx.talla);
    COMPROBAR(f != nullptr);   // hay fuente convertida de esa talla
    if (f == nullptr) continue;
    // En vertical, los tres sin pisarse: "Jn", el hueco, el número, el hueco y "VIDAS".
    COMPROBAR(tx.numero_dy == 0);
    COMPROBAR((tx.rotulo_dy + MESA_JN_ALTO / 2.0) + MESA_TEXTOS_HUECO <=
              tx.numero_dy - tx.numero_alto / 2.0);
    COMPROBAR(tx.numero_dy + tx.numero_alto / 2.0 + MESA_TEXTOS_HUECO <=
              tx.etiqueta_dy - MESA_ETIQUETA_ALTO / 2.0);
    // Todas las vidas posibles, en su sector.
    for (int v = VIDAS_MIN; v <= VIDAS_MAX; v++) {
      char texto[FORMATO_CONTADOR_TAM];
      formato_contador_texto(v, texto);
      const MedidaNumero mn = s_medir(*f, texto);
      for (int j = 0; j < n; j++) {
        const AsientoMesa a = mesa_asiento(d, n, j);
        const int jn = s_ancho_jn(m.sectores[j].rotulo);
        const int vidas = s_ancho_vidas(m.sectores[j].etiqueta);
        COMPROBAR(jn > 0 && vidas > 0);   // con todos sus glifos
        COMPROBAR(s_cabe(a.a1, a.a2, a.cx, a.cy + tx.rotulo_dy, jn, MESA_JN_ALTO));
        COMPROBAR(s_cabe(a.a1, a.a2, a.cx, a.cy + tx.etiqueta_dy, vidas, MESA_ETIQUETA_ALTO));
        // El número entero (su tinta, de izquierda a derecha y con el alto de los
        // dígitos), en su sector.
        const double y = a.cy + tx.numero_dy;
        const bool cabe = s_cabe_caja(a.a1, a.a2, a.cx + mn.izquierda, a.cx + mn.derecha,
                                      y - tx.numero_alto / 2.0, y + tx.numero_alto / 2.0);
        COMPROBAR(cabe);
        if (!cabe) {
          std::printf("  no cabe %s con %d jugadores (J%d, disposición %d)\n", texto, n,
                      j + 1, static_cast<int>(d));
        }
      }
    }
    // En inglés (paso 34): "Pn" y "LIFE" de pagina_mesa, en el mismo sitio.
    const PaginaMesa en = pagina_mesa(Partida(juego_magic(), c), Navegacion(juego_magic(), c),
                                      Idioma::En);
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(d, n, j);
      const int pn = s_ancho_jn(en.sectores[j].rotulo);
      const int life = s_ancho_vidas(en.sectores[j].etiqueta);
      COMPROBAR(pn > 0 && life > 0);
      COMPROBAR(s_cabe(a.a1, a.a2, a.cx, a.cy + tx.rotulo_dy, pn, MESA_JN_ALTO));
      COMPROBAR(s_cabe(a.a1, a.a2, a.cx, a.cy + tx.etiqueta_dy, life, MESA_ETIQUETA_ALTO));
    }
  }
}

// --- El cambio acumulado (paso 36; desde el 54, una o dos cápsulas: ui/capsulas_cambio) ---

// El color de las cápsulas en cada contador (paso 39): en VENENO, subir es malo. En COMANDANTE
// (paso 54), dos: verde en quien ataca al subir (bueno para él) y roja en la víctima con las
// vidas que pierde; al deshacer, al revés. En LISTA (paso 69.5), las dos en la víctima (su fila
// y el rótulo de arriba) y las dos suyas: roja la del daño al subir.
static void prueba_cambio_color(const Tema &t) {
  for (Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::Lista}) {
    ConfigPartida c = config_de(4);
    c.disposicion = d;
    Partida p(juego_magic(), c);
    Navegacion n(juego_magic(), c);
    for (int fila = 0; fila < 3; fila++) {
      const bool pareja = fila == 2;
      const bool sube_malo = fila == 1;
      // En la pareja, la víctima pierde lo mismo que sube el daño.
      const PaginaMesa sube = pagina_mesa(p, n, Idioma::Es, 3, pareja ? -3 : 0);
      const PaginaMesa baja = pagina_mesa(p, n, Idioma::Es, -3, pareja ? 3 : 0);
      const int victima = n.jugador();
      if (d == Disposicion::Frente) {
        const SectorMesa &a = sube.sectores[sube.elegido];
        const SectorMesa &b = baja.sectores[baja.elegido];
        COMPROBAR(a.lleva_cambio && b.lleva_cambio);
        COMPROBAR(colores_sector(a, t).cambio == (sube_malo ? t.cambio_malo : t.cambio_bueno));
        COMPROBAR(colores_sector(b, t).cambio == (sube_malo ? t.cambio_bueno : t.cambio_malo));
        if (pareja) {
          const SectorMesa &v = sube.sectores[victima], &w = baja.sectores[victima];
          COMPROBAR(v.lleva_cambio && igual(v.cambio, FORMATO_MENOS "3") && !v.lleva_etiqueta);
          COMPROBAR(colores_sector(v, t).cambio == t.cambio_malo);
          COMPROBAR(w.lleva_cambio && igual(w.cambio, "+3"));
          COMPROBAR(colores_sector(w, t).cambio == t.cambio_bueno);
        }
        COMPROBAR(sube.capsulas.n == 0);   // en FRENTE las llevan los sectores
      } else {
        COMPROBAR(sube.capsulas.n == (pareja ? 2 : 1));
        const bool malo = sube_malo || (pareja && d == Disposicion::Lista);
        COMPROBAR(sube.capsulas.c[0].malo == malo && baja.capsulas.c[0].malo == !malo);
        COMPROBAR(sube.capsulas.c[0].jugador == sube.elegido);
        // En LISTA, el elegido de la pareja es la víctima (paso 69.5); en MESA, el rival.
        if (pareja) COMPROBAR((sube.elegido == victima) == (d == Disposicion::Lista));
        if (pareja) {
          COMPROBAR(sube.capsulas.c[1].jugador == victima && sube.capsulas.c[1].malo);
          COMPROBAR(!baja.capsulas.c[1].malo);
        }
      }
      n.mover(Direccion::Abajo);
    }
  }
}

// Dónde va cada cápsula de MESA (paso 54, R7): en el sector de su jugador, que oculta su
// etiqueta mientras; en un contador por rival, la de quien ataca en el rival elegido y la de la
// víctima en el jugador de la navegación.
static void prueba_cambio_jugador() {
  ConfigPartida c = config_de(4);
  c.disposicion = Disposicion::Alrededor;
  Partida p(juego_magic(), c);
  Navegacion n(juego_magic(), c);
  n.elegir_jugador(1);
  PaginaMesa m = pagina_mesa(p, n, Idioma::Es, 3);
  COMPROBAR(m.capsulas.n == 1 && m.capsulas.c[0].jugador == 1 && m.elegido == 1);   // VIDAS
  COMPROBAR(!m.sectores[1].lleva_etiqueta);
  n.mover(Direccion::Abajo);
  m = pagina_mesa(p, n, Idioma::Es, 3);
  COMPROBAR(m.capsulas.n == 1 && m.capsulas.c[0].jugador == 1);   // VENENO
  n.mover(Direccion::Abajo);
  m = pagina_mesa(p, n, Idioma::Es, 3, -3);
  // COMANDANTE: J2 es la víctima; el elegido, el rival.
  COMPROBAR(m.elegido != 1 && m.capsulas.n == 2);
  COMPROBAR(m.capsulas.c[0].jugador == m.elegido && m.capsulas.c[1].jugador == 1);
  COMPROBAR(!m.sectores[1].lleva_etiqueta && !m.sectores[m.elegido].lleva_etiqueta);
  const PaginaMesa antes = m;
  const int rival = m.elegido == 0 ? 2 : 0;
  n.elegir_rival(rival);
  m = pagina_mesa(p, n, Idioma::Es, 3, -3);
  COMPROBAR(m.elegido == rival && m.capsulas.c[0].jugador == rival);   // con el rival
  COMPROBAR(m.capsulas.c[1].jugador == 1 && !(m == antes));
  n.mover(Direccion::Derecha);
  m = pagina_mesa(p, n, Idioma::Es, 3, -3);
  COMPROBAR(m.capsulas.c[1].jugador == 2);   // deslizar cambia de víctima
  // Sin cambio, las etiquetas de los dos a la vista.
  m = pagina_mesa(p, n, Idioma::Es);
  COMPROBAR(m.sectores[2].lleva_etiqueta && m.sectores[m.elegido].lleva_etiqueta);
  // operator== lo ve: el único campo que difiere.
  PaginaMesa x = pagina_mesa(p, n, Idioma::Es, 3, -3), y = x;
  COMPROBAR(x == y);
  y.capsulas.c[1].malo = !y.capsulas.c[1].malo;
  COMPROBAR(!(x == y));
}

static Navegacion nav_en(const DefinicionJuego &def, const ConfigPartida &c, int j, int f);

// En FRENTE, cada sector con cápsula la lleva en lugar de "VIDAS"; en MESA y DOS Y DOS (paso
// 54), en la página, y la etiqueta también se oculta; en LISTA, en la página, y los sectores no
// cambian.
static void prueba_cambio() {
  const Tema &t = tema_oscuro();
  for (Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::Lista}) {
    ConfigPartida c = config_de(4);
    c.disposicion = d;
    Partida p(juego_magic(), c);
    Navegacion n(juego_magic(), c);
    n.elegir_jugador(1);
    const PaginaMesa sin = pagina_mesa(p, n, Idioma::Es);
    const PaginaMesa con = pagina_mesa(p, n, Idioma::Es, -7);
    const bool frente = d == Disposicion::Frente;
    for (int j = 0; j < 4; j++) {
      const SectorMesa &a = sin.sectores[j], &b = con.sectores[j];
      COMPROBAR(!a.lleva_cambio && igual(a.cambio, ""));
      COMPROBAR(a.lleva_etiqueta == (j == 1));
      COMPROBAR(a.etiqueta_contador == MAGIC_VIDAS);
      COMPROBAR(b.lleva_cambio == (frente && j == 1));
      COMPROBAR(igual(b.cambio, frente && j == 1 ? FORMATO_MENOS "7" : ""));
      // "VIDAS" se oculta mientras se ve la cápsula en su sitio (FRENTE y MESA); en LISTA no
      // se pinta (la cápsula va en el título).
      COMPROBAR(b.lleva_etiqueta == (j == 1 && d == Disposicion::Lista));
      COMPROBAR(colores_sector(b, t).cambio == (b.lleva_cambio ? t.cambio_malo : t.cambio_bueno));
      COMPROBAR(colores_sector(b, t).cambio_texto == t.texto);
    }
    COMPROBAR(sin.capsulas.n == 0);
    COMPROBAR(con.capsulas.n == (frente ? 0 : 1));
    if (!frente) {
      COMPROBAR(igual(con.capsulas.c[0].texto, FORMATO_MENOS "7") && con.capsulas.c[0].malo);
      COMPROBAR(con.capsulas.c[0].jugador == 1);
    }
    // Otra página: se repinta. Subir no es lo mismo que bajar.
    COMPROBAR(!(sin == con));
    COMPROBAR(!(pagina_mesa(p, n, Idioma::Es, 7) == con));
    // Las dos formas dicen lo mismo.
    COMPROBAR(pagina_mesa(p, n, Idioma::Es, capsulas_cambio(p, n, -7)) == con);
  }
  // Con 0, como sin cambio; con perdido, la cápsula sigue siendo la del contador.
  ConfigPartida c = config_de(2);
  Partida p(juego_magic(), c);
  COMPROBAR(pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es, 0) ==
            pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es));
  p.sumar(0, VIDAS, -45);
  const SectorMesa s = pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::En, 999).sectores[0];
  COMPROBAR(s.perdido && s.lleva_cambio && igual(s.cambio, "+999"));
  COMPROBAR(colores_sector(s, t).cambio == t.cambio_bueno);
  prueba_cambio_color(t);
  COMPROBAR(colores_sector(s, t).numero == t.letal);
}

// Distancia del centro de la pantalla a la caja x0..x1 × y0..y1 (0 si lo contiene).
static double s_al_centro(double x0, double x1, double y0, double y1) {
  const double dx = x0 > 0 ? x0 : (x1 < 0 ? -x1 : 0);
  const double dy = y0 > 0 ? y0 : (y1 < 0 ? -y1 : 0);
  return std::sqrt(dx * dx + dy * dy);
}

// Distancia del punto (x, y) al segmento de (x0, y) a (x1, y), horizontal (x0 <= x1).
static double s_a_segmento(double x, double y, double x0, double x1, double y0) {
  const double cx = x < x0 ? x0 : (x > x1 ? x1 : x);
  return std::hypot(x - cx, y - y0);
}

// El ancho más grande que puede tener una etiqueta de la mesa (ETIQUETA_MESA_MAX de
// prueba_juegos_publicados, el tope del editor de la web): con él también tiene que dejar
// libre el centro.
static constexpr int ETIQUETA_MESA_MAX_FRENTE = 106;

// El centro de la mesa (paso 55): en FRENTE, ningún texto de ningún asiento entra en la zona
// libre (a menos de MESA_CENTRO_LIBRE px del centro): la tinta del número con todas las vidas,
// "Jn" y "Pn", la etiqueta ("VIDAS", "LIFE" y una del ancho más grande que deja el editor).
// Imprime el peor aire.
static void prueba_centro_libre() {
  double peor_numero = 1e9, peor_jn = 1e9, peor_etiqueta = 1e9;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = config_de(n);
    const TextosMesa tx = mesa_textos(n);
    const FuenteMesa *f = s_fuente(tx.talla);
    COMPROBAR(f != nullptr);
    if (f == nullptr) continue;
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(Disposicion::Frente, n, j);
      for (int v = VIDAS_MIN; v <= VIDAS_MAX; v++) {
        char texto[FORMATO_CONTADOR_TAM];
        formato_contador_texto(v, texto);
        const MedidaNumero mn = s_medir(*f, texto);
        const double y = a.cy + tx.numero_dy;
        peor_numero = std::fmin(peor_numero,
                                s_al_centro(a.cx + mn.izquierda, a.cx + mn.derecha,
                                            y - tx.numero_alto / 2.0, y + tx.numero_alto / 2.0));
      }
      for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
        const PaginaMesa m = pagina_mesa(Partida(juego_magic(), c), Navegacion(juego_magic(), c),
                                         idioma);
        const double jn = s_ancho_jn(m.sectores[j].rotulo) / 2.0;
        const double yj = a.cy + tx.rotulo_dy;
        peor_jn = std::fmin(peor_jn, s_al_centro(a.cx - jn, a.cx + jn, yj - MESA_JN_ALTO / 2.0,
                                                 yj + MESA_JN_ALTO / 2.0));
        const double ye = a.cy + tx.etiqueta_dy;
        for (const double ancho : {static_cast<double>(s_ancho_vidas(m.sectores[j].etiqueta)),
                                   static_cast<double>(ETIQUETA_MESA_MAX_FRENTE)}) {
          peor_etiqueta = std::fmin(peor_etiqueta,
                                    s_al_centro(a.cx - ancho / 2, a.cx + ancho / 2,
                                                ye - MESA_ETIQUETA_ALTO / 2.0,
                                                ye + MESA_ETIQUETA_ALTO / 2.0));
        }
      }
    }
  }
  COMPROBAR(peor_numero >= MESA_CENTRO_LIBRE);
  COMPROBAR(peor_jn >= MESA_CENTRO_LIBRE);
  COMPROBAR(peor_etiqueta >= MESA_CENTRO_LIBRE);
  std::printf("prueba_pagina_mesa: centro libre en FRENTE: numero a %.1f px, Jn a %.1f, etiqueta"
              " a %.1f (de r %d)\n", peor_numero, peor_jn, peor_etiqueta, MESA_CENTRO_LIBRE);
}

// Dónde cae la cápsula en FRENTE: la caja de cada cambio (de −999 a +999, y −1098 y +1098, que
// salen igual que ±999; el ancho en la Montserrat 24 más sus márgenes, centrada en x = cx, con
// el alto de su línea), en el sitio de "VIDAS" de cada asiento, con 2, 3 y 4 jugadores y en los
// dos idiomas (la cifra no depende del idioma, pero se recorre igual): a 4 px o más de las
// rayas y a r <= TEXTO_RADIO_MAX con la caja (s_cabe_caja), y a 2 px o más del número. Y como
// píldora (el segmento entre los centros de sus puntas redondas, de radio
// FORMATO_CAPSULA_ALTO / 2), fuera del centro de la mesa (paso 55, r >= MESA_CENTRO_LIBRE; como
// caja, la de "+444" de FRENTE 4 entraría) y a r <= TEXTO_RADIO_MAX.
static void prueba_cambio_medidas() {
  COMPROBAR(fuente_alto(montserrat_texto_24) == 27);
  double peor_hueco = 1e9, peor_centro = 1e9, peor_radio = 0;
  const double radio = FORMATO_CAPSULA_ALTO / 2.0;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = config_de(n);
    const TextosMesa tx = mesa_textos(n);
    COMPROBAR(tx.cambio_dy == tx.etiqueta_dy + 4);
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(Disposicion::Frente, n, j);
      Navegacion nav(juego_magic(), c);
      nav.elegir_jugador(j);
      const Partida p(juego_magic(), c);
      for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
        for (int cambio = -FORMATO_CAMBIO_MAX - 99; cambio <= FORMATO_CAMBIO_MAX + 99; cambio++) {
          if (cambio == 0) continue;
          if (idioma == Idioma::En && cambio % 37 != 0) continue;   // en inglés, una muestra
          const SectorMesa sm = pagina_mesa(p, nav, idioma, cambio).sectores[j];
          COMPROBAR(sm.lleva_cambio);
          const int ancho = fuente_ancho(montserrat_texto_24, sm.cambio);
          COMPROBAR(ancho > 0);   // con todos sus glifos
          const double medio = ancho / 2.0 + FORMATO_CAPSULA_PAD;
          const double yc = a.cy + tx.cambio_dy;
          const double arriba = yc - FORMATO_CAPSULA_ALTO / 2.0;
          const double abajo = arriba + FORMATO_CAPSULA_ALTO;
          const bool cabe = s_cabe_caja(a.a1, a.a2, a.cx - medio, a.cx + medio, arriba, abajo);
          COMPROBAR(cabe);
          if (!cabe) {
            std::printf("  no cabe el cambio %s con %d jugadores (J%d)\n", sm.cambio, n, j + 1);
          }
          peor_hueco = std::fmin(peor_hueco, arriba - (a.cy + tx.numero_dy + tx.numero_alto / 2.0));
          // La píldora: los centros de sus puntas, a medio - radio de cx.
          const double x0 = a.cx - medio + radio, x1 = a.cx + medio - radio;
          peor_centro = std::fmin(peor_centro, s_a_segmento(0, 0, x0, x1, yc) - radio);
          for (const double x : {x0, x1}) {
            peor_radio = std::fmax(peor_radio, std::hypot(x, yc) + radio);
          }
        }
      }
    }
  }
  COMPROBAR(peor_hueco >= 2);
  COMPROBAR(peor_centro >= MESA_CENTRO_LIBRE);
  COMPROBAR(peor_radio <= TEXTO_RADIO_MAX);
  std::printf("prueba_pagina_mesa: capsula en FRENTE a %.1f px del numero, a %.1f del centro"
              " (como pildora), r hasta %.1f\n", peor_hueco, peor_centro, peor_radio);
}

// La cápsula en LISTA, en el sitio del título (centrada en MESA_LISTA_TITULO_DY), a 8 px o
// más de la primera fila y a r <= LISTA_RADIO_MAX, con todos los jugadores.
static void prueba_cambio_lista() {
  double peor_fila = 1e9, peor_radio = 0;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    ConfigPartida c = config_de(n);
    c.disposicion = Disposicion::Lista;
    const Partida p(juego_magic(), c);
    const Navegacion nav(juego_magic(), c);
    for (int cambio : {-1098, -999, 999, 1098, -3}) {
      const PaginaMesa m = pagina_mesa(p, nav, Idioma::Es, cambio);
      COMPROBAR(m.capsulas.n == 1 && lista_capsulas(m).titulo == &m.capsulas.c[0]);
      const int ancho = fuente_ancho(montserrat_texto_24, m.capsulas.c[0].texto);
      COMPROBAR(ancho > 0);
      const double x = ancho / 2.0 + FORMATO_CAPSULA_PAD;
      const double arriba = lista_textos(n).titulo_dy - FORMATO_CAPSULA_ALTO / 2.0;
      const double abajo = arriba + FORMATO_CAPSULA_ALTO;
      const FilaMesa f = mesa_fila(n, 0);
      peor_fila = std::fmin(peor_fila, (f.cy - f.alto / 2.0) - abajo);
      peor_radio = std::fmax(peor_radio, std::sqrt(x * x + arriba * arriba));
    }
  }
  COMPROBAR(peor_fila >= 8);
  COMPROBAR(peor_radio <= 163);
  std::printf("prueba_pagina_mesa: capsula en LISTA a %.1f px de la fila, r %.1f\n", peor_fila,
              peor_radio);
}

// --- El contador de la fila (paso 38) ---

// Navegación con el jugador j en la fila f.
static Navegacion nav_en(const DefinicionJuego &def, const ConfigPartida &c, int j, int f) {
  Navegacion n(def, c);
  n.elegir_jugador(j);
  for (int i = 0; i < f; i++) n.mover(Direccion::Abajo);
  return n;
}

// En una fila normal, cada sector con el contador de la fila, con su tono y su medidor.
static void prueba_fila_normal() {
  const Tema &t = tema_oscuro();
  const ConfigPartida c = config_de(4);
  Partida p(juego_magic(), c);
  p.sumar(0, VENENO, 4);
  p.sumar(3, VENENO, 7);
  p.sumar(2, VIDAS, -40);   // J3 pierde por vidas, con 2 de veneno
  p.sumar(2, VENENO, 2);
  const PaginaMesa m = pagina_mesa(p, nav_en(juego_magic(), c, 0, 1), Idioma::Es);
  COMPROBAR(m.elegido == 0);
  COMPROBAR(igual(m.titulo, "VENENO") && m.titulo_tono == TonoContador::Veneno);
  COMPROBAR(lista_titulo_color(m, t).color == t.contador_veneno);
  COMPROBAR(igual(m.sectores[0].numero, "4") && igual(m.sectores[3].numero, "7"));
  COMPROBAR(igual(m.sectores[0].etiqueta, "VENENO") && m.sectores[0].lleva_etiqueta);
  COMPROBAR(!m.sectores[3].lleva_etiqueta && !m.sectores[0].victima);
  COMPROBAR(m.sectores[0].llenado == 400 && m.sectores[3].llenado == 700);
  COMPROBAR(m.sectores[0].tono == TonoContador::Veneno);
  ColoresSector k = colores_sector(m.sectores[0], t);
  COMPROBAR(k.etiqueta == t.contador_veneno && k.etiqueta_opa == 255);
  COMPROBAR(k.arco == t.contador_veneno && k.arco_ancho == MESA_ARCO_ELEGIDO);
  COMPROBAR(k.arco_vacio_opa == t.opa_punto_inactivo);
  COMPROBAR(colores_fila(m.sectores[3], t).tramo == t.contador_veneno);
  // J3 ha perdido por vidas: en VENENO, en rojo, con su valor real en el medidor.
  const SectorMesa &j3 = m.sectores[2];
  COMPROBAR(j3.perdido && j3.letal && igual(j3.numero, "2") && j3.llenado == 200);
  k = colores_sector(j3, t);
  COMPROBAR(k.numero == t.letal && k.numero_opa == 255 && k.rotulo == t.letal);
  // Sin elegir, el arco en rojo, fino y entero.
  COMPROBAR(k.arco == t.letal && k.arco_ancho == MESA_ARCO_PERDIDO && k.arco_vacio_opa == 255);
  // Elegido, mide en rojo y de 7 px.
  const SectorMesa e = pagina_mesa(p, nav_en(juego_magic(), c, 2, 1), Idioma::Es).sectores[2];
  k = colores_sector(e, t);
  COMPROBAR(k.arco == t.letal && k.arco_ancho == MESA_ARCO_ELEGIDO);
  COMPROBAR(k.arco_vacio_opa == t.opa_punto_inactivo);
  COMPROBAR(colores_fila(j3, t).tramo == t.letal && j3.llenado == 200);
  // Sin elegir ni perder, sin arco: solo mide el elegido.
  k = colores_sector(m.sectores[3], t);
  COMPROBAR(!k.arco_visible && k.arco_ancho == 0);
  // Con 10 de veneno, letal: lleno y en rojo.
  p.sumar(0, VENENO, 6);
  const SectorMesa l = pagina_mesa(p, nav_en(juego_magic(), c, 0, 1), Idioma::Es).sectores[0];
  COMPROBAR(l.letal && l.llenado == 1000 && l.tono == TonoContador::Letal);
  COMPROBAR(colores_sector(l, t).arco == t.letal && colores_sector(l, t).etiqueta == t.letal);
}

// En una fila por rival: la víctima (el jugador de la navegación) enseña el principal, el
// elegido es el rival y cada rival enseña su casilla de la víctima.
static void prueba_por_rival() {
  const Tema &t = tema_oscuro();
  const ConfigPartida c = config_de(4);
  Partida p(juego_magic(), c);
  p.sumar(0, VIDAS, -1);
  p.sumar(0, cmd(1), 8);    // J2 a J1: 8 (y le quita 8 vidas: 31)
  p.sumar(0, cmd(3), 14);   // J4 a J1: 14 (17 vidas)
  p.sumar(2, VIDAS, -40);   // J3 pierde por vidas, sin hacerle daño a J1
  PaginaMesa m = pagina_mesa(p, nav_en(juego_magic(), c, 0, 2), Idioma::Es);
  COMPROBAR(m.elegido == 1);
  COMPROBAR(igual(m.titulo, "CMDR") && m.titulo_tono == TonoContador::Comandante);
  COMPROBAR(lista_titulo_color(m, t).color == t.contador_comandante);
  COMPROBAR(igual(pagina_mesa(p, nav_en(juego_magic(), c, 0, 2), Idioma::En).titulo, "CMDR"));
  // La víctima: sus vidas, en lo suyo, sin ser la elegida ni llevar píldora.
  const SectorMesa &v = m.sectores[0];
  COMPROBAR(v.victima && !v.elegido && v.valor == 17 && igual(v.etiqueta, "VIDAS"));
  COMPROBAR(v.lleva_etiqueta && v.tono == TonoContador::Vidas && v.llenado == 425);
  // En MESA, la imagen de su etiqueta: la del principal (paso 50).
  COMPROBAR(v.etiqueta_contador == MAGIC_VIDAS);
  ColoresSector k = colores_sector(v, t);
  COMPROBAR(k.numero == t.texto && k.numero_opa == 255);
  COMPROBAR(k.arco == tema_color(t, 0).acento && k.arco_ancho == MESA_ARCO_ELEGIDO);
  // El rival de la fila: el elegido, con su daño a J1.
  const SectorMesa &e = m.sectores[1];
  COMPROBAR(e.elegido && !e.victima && e.valor == 8 && igual(e.etiqueta, "CMDR"));
  COMPROBAR(e.lleva_etiqueta && e.llenado == 380);
  COMPROBAR(e.etiqueta_contador == MAGIC_COMANDANTE);
  // Cambiar de contador cambia la página aunque el texto fuera el mismo.
  {
    SectorMesa otro = e;
    otro.etiqueta_contador = MAGIC_VIDAS;
    COMPROBAR(!(otro == e));
  }
  k = colores_sector(e, t);
  COMPROBAR(k.arco == t.contador_comandante && k.arco_ancho == MESA_ARCO_ELEGIDO);
  COMPROBAR(k.etiqueta == t.contador_comandante);
  COMPROBAR(colores_fila(e, t).pildora_visible);
  COMPROBAR(e.rival && !e.apagado && !v.rival && !v.apagado);
  COMPROBAR(k.fondo == tema_color(t, 1).fondo && k.numero == t.texto && k.numero_opa == 255);
  COMPROBAR(k.rotulo == tema_color(t, 1).acento);
  COMPROBAR(colores_sector(v, t).fondo == tema_color(t, 0).fondo);
  // Otro rival, fuera de la pareja: su daño a J1, apagado, sin etiqueta y sin arco.
  COMPROBAR(m.sectores[3].valor == 14 && !m.sectores[3].lleva_etiqueta);
  COMPROBAR(m.sectores[3].rival && m.sectores[3].apagado);
  k = colores_sector(m.sectores[3], t);
  COMPROBAR(!k.arco_visible);
  COMPROBAR(k.fondo == t.mesa_apagado_fondo);
  COMPROBAR(k.numero == t.mesa_apagado_texto && k.numero_opa == 255);
  COMPROBAR(k.rotulo == t.mesa_apagado_texto);
  COMPROBAR(colores_fila(m.sectores[3], t).tramo == t.contador_comandante);
  // J3 ha perdido por vidas: su 0 no va en rojo (ese daño no mata), su "Jn" sí; sin arco (un
  // rival solo mide su daño).
  const SectorMesa &j3 = m.sectores[2];
  COMPROBAR(j3.perdido && !j3.letal && j3.valor == 0 && j3.apagado);
  k = colores_sector(j3, t);
  COMPROBAR(k.fondo == t.mesa_apagado_fondo);
  COMPROBAR(k.numero == t.mesa_apagado_texto && k.numero_opa == 255 && k.rotulo == t.letal);
  COMPROBAR(!k.arco_visible);
  // Elegido, sigue en ámbar midiendo su daño, con el "Jn" en rojo y su fondo.
  const SectorMesa j3e = pagina_mesa(p, nav_en(juego_magic(), c, 0, 3), Idioma::Es).sectores[2];
  COMPROBAR(j3e.elegido && j3e.perdido && !j3e.apagado);
  k = colores_sector(j3e, t);
  COMPROBAR(k.fondo == tema_color(t, 2).fondo && k.numero == t.texto && k.rotulo == t.letal);
  COMPROBAR(k.arco_visible && k.arco == t.contador_comandante && k.arco_ancho == MESA_ARCO_ELEGIDO);
  COMPROBAR(k.arco_vacio_opa == t.opa_punto_inactivo);
  // La víctima que ha perdido, como cualquiera: arco en rojo, midiendo.
  const SectorMesa vp = pagina_mesa(p, nav_en(juego_magic(), c, 2, 2), Idioma::Es).sectores[2];
  COMPROBAR(vp.victima && vp.perdido && !vp.apagado);
  k = colores_sector(vp, t);
  COMPROBAR(k.fondo == tema_color(t, 2).fondo && k.rotulo == t.letal);
  COMPROBAR(k.arco_visible && k.arco == t.letal && k.arco_ancho == MESA_ARCO_ELEGIDO);
  // Fuera de la pareja, el daño letal se sigue leyendo en rojo.
  SectorMesa ap = m.sectores[3];
  ap.letal = true;
  k = colores_sector(ap, t);
  COMPROBAR(k.fondo == t.mesa_apagado_fondo && k.numero == t.letal && k.numero_opa == 255);
  COMPROBAR(!k.arco_visible);
  // Con 2 jugadores, solo está la pareja.
  const ConfigPartida c2 = config_de(2);
  const PaginaMesa m2 = pagina_mesa(Partida(juego_magic(), c2), nav_en(juego_magic(), c2, 0, 2),
                                    Idioma::Es);
  COMPROBAR(!m2.sectores[0].apagado && !m2.sectores[1].apagado);
  COMPROBAR(m2.sectores[1].rival && m2.sectores[0].victima);
  // El cambio, en el rival elegido.
  const PaginaMesa con = pagina_mesa(p, nav_en(juego_magic(), c, 0, 2), Idioma::Es, 2);
  COMPROBAR(con.sectores[1].lleva_cambio && !con.sectores[1].lleva_etiqueta);
  COMPROBAR(!con.sectores[0].lleva_cambio && con.sectores[0].lleva_etiqueta);
  // Ese daño, letal: en rojo.
  p.sumar(0, cmd(3), 7);
  m = pagina_mesa(p, nav_en(juego_magic(), c, 0, 4), Idioma::Es);
  COMPROBAR(m.elegido == 3 && m.sectores[3].letal && m.sectores[3].llenado == 1000);
  COMPROBAR(colores_sector(m.sectores[3], t).numero == t.letal);
  COMPROBAR(colores_sector(m.sectores[3], t).arco == t.letal);
  // Lo nuevo cuenta para repintar.
  PaginaMesa a = m;
  COMPROBAR(a == m);
  a.sectores[1].letal = !a.sectores[1].letal;
  COMPROBAR(!(a == m));
  a = m;
  a.sectores[1].victima = !a.sectores[1].victima;
  COMPROBAR(!(a == m));
  a = m;
  a.sectores[1].rival = !a.sectores[1].rival;
  COMPROBAR(!(a == m));
  a = m;
  a.sectores[1].apagado = !a.sectores[1].apagado;
  COMPROBAR(!(a == m));
  a = m;
  a.sectores[1].tono = TonoContador::Letal;
  COMPROBAR(!(a == m));
  a = m;
  a.titulo[0] = 'X';
  COMPROBAR(!(a == m));
  a = m;
  a.titulo_tono = TonoContador::Letal;
  COMPROBAR(!(a == m));
}

// ui/ pinta datos, no Magic: una definición inventada con un contador sin letal que se llena
// y otro por rival sin efecto, sin ninguna rama por su nombre.
static void prueba_otro_juego() {
  const Tema &t = tema_oscuro();
  DefinicionJuego d = juego_magic();
  DefContador &corona = d.contadores[MAGIC_VENENO];
  corona.id = "crowns";
  corona.letal = CuandoLetal::Nunca;
  corona.maximo = 100;
  corona.medidor = Medidor::SeLlena;
  corona.tono = "commander";
  DefContador &marca = d.contadores[MAGIC_COMANDANTE];
  marca.id = "marks";
  marca.efecto = {};
  marca.letal = CuandoLetal::Nunca;
  marca.maximo = 50;
  marca.medidor = Medidor::SeLlena;
  marca.tono = "poison";
  d.n_presets = 0;
  ConfigPartida c = config_de_serie(d);
  c.ajustes[MAGIC_IMPUESTO] = 0;   // sin impuesto, como la de serie hasta el paso 65
  c.jugadores = 3;
  c.disposicion = Disposicion::Frente;
  c.ajustes[MAGIC_VENENO] = 1;
  c.ajustes[MAGIC_COMANDANTE] = 1;
  Partida p(d, c);
  const int vidas = p.valor(0, p.principal());
  p.sumar(1, Contador{MAGIC_VENENO}, 50);
  p.sumar(0, Contador{MAGIC_COMANDANTE, 2}, 25);
  // El de las coronas: se llena hasta el final del rango, sin letal.
  PaginaMesa m = pagina_mesa(p, nav_en(d, c, 1, 1), Idioma::Es);
  COMPROBAR(m.elegido == 1 && m.sectores[1].valor == 50 && m.sectores[1].llenado == 500);
  COMPROBAR(!m.sectores[1].letal && m.sectores[1].tono == TonoContador::Comandante);
  COMPROBAR(colores_sector(m.sectores[1], t).arco == t.contador_comandante);
  // Su etiqueta, en FRENTE y en MESA (paso 50; en el 48.11 y el 49, en MESA ninguna).
  COMPROBAR(m.sectores[1].lleva_etiqueta);
  {
    ConfigPartida cm = c;
    cm.disposicion = Disposicion::Alrededor;
    const Partida pm(d, cm);
    const PaginaMesa mm = pagina_mesa(pm, nav_en(d, cm, 1, 1), Idioma::Es);
    COMPROBAR(mm.sectores[1].lleva_etiqueta && mm.sectores[1].etiqueta_contador == 1);
  }
  // El de las marcas, por rival: la víctima con el principal; sin efecto no pierde vidas.
  m = pagina_mesa(p, nav_en(d, c, 0, 3), Idioma::Es);
  COMPROBAR(m.elegido == 2 && m.sectores[2].valor == 25 && m.sectores[2].llenado == 500);
  COMPROBAR(m.sectores[0].victima && m.sectores[0].valor == vidas);
  COMPROBAR(m.titulo_tono == TonoContador::Veneno);
  COMPROBAR(lista_titulo_color(m, t).color == t.contador_veneno);
  // Sin letal ni efecto, la pareja es la misma: el otro rival, apagado; el elegido, en su tono.
  COMPROBAR(m.sectores[1].apagado && !m.sectores[2].apagado && !m.sectores[0].apagado);
  COMPROBAR(colores_sector(m.sectores[1], t).fondo == t.mesa_apagado_fondo);
  COMPROBAR(colores_sector(m.sectores[2], t).arco == t.contador_veneno);

  // En LISTA (paso 69.5), sin ninguna rama por él: quien ataca (J3) arriba, en la píldora, con
  // su nombre encima ("MARKS" no está: el del JSON, COMANDANTE), y las víctimas en las filas, con
  // el número y el tramo en el tono del contador (el verde del veneno).
  ConfigPartida cl = c;
  cl.disposicion = Disposicion::Lista;
  Partida pl(d, cl);
  pl.sumar(0, Contador{MAGIC_COMANDANTE, 2}, 25);
  m = pagina_mesa(pl, nav_en(d, cl, 0, 3), Idioma::Es);
  COMPROBAR(m.pareja && m.filas == 2 && m.fila_jugador[0] == 0 && m.fila_jugador[1] == 1);
  COMPROBAR(m.pildora.visible && igual(m.pildora.texto, "J3 ATACA"));
  COMPROBAR(igual(m.titulo, juego_texto(d.contadores[MAGIC_COMANDANTE].nombre)));
  COMPROBAR(m.sectores[0].valor == 25 && m.sectores[0].elegido && m.sectores[0].numero_tono);
  COMPROBAR(colores_fila(m.sectores[0], t).tramo == t.contador_veneno);
  COMPROBAR(colores_fila(m.sectores[0], t).numero == t.contador_veneno);
}

// VIDAS y VENENO no cambian con el paso 41: con 2 a 4 jugadores y las disposiciones de la mesa,
// sin apagar a nadie, con una fila por jugador en su orden y sin cabecera.
// El impuesto de comandante (paso 42) en FRENTE, MESA y LISTA: una fila normal, sin pareja,
// con su etiqueta y su tono, medidor de 0 a 20 y cápsula roja al subir.
static void prueba_impuesto() {
  const Tema &t = tema_oscuro();
  for (const Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::Lista}) {
    ConfigPartida c = config_de(4);
    c.disposicion = d;
    c.ajustes[MAGIC_IMPUESTO] = true;
    Partida p(juego_magic(), c);
    p.sumar(0, {MAGIC_IMPUESTO}, 6);
    const Navegacion nav = nav_en(juego_magic(), c, 0, 2);
    COMPROBAR(nav.contador().indice == MAGIC_IMPUESTO);
    const PaginaMesa m = pagina_mesa(p, nav, Idioma::Es, 2);
    const PaginaMesa en = pagina_mesa(p, nav, Idioma::En, 2);
    COMPROBAR(!m.pareja && m.filas == 4);
    COMPROBAR(igual(m.titulo, "IMPUESTO") && igual(en.titulo, "IMPUESTO"));   // paso 63
    COMPROBAR(m.titulo_tono == TonoContador::Impuesto);
    COMPROBAR(lista_titulo_color(m, t).color == t.contador_impuesto);
    const SectorMesa &s = m.sectores[0];
    COMPROBAR(s.elegido && s.valor == 6 && s.tono == TonoContador::Impuesto && s.llenado == 300);
    COMPROBAR(igual(s.etiqueta, "IMPUESTO") && igual(en.sectores[0].etiqueta, "IMPUESTO"));
    COMPROBAR(m.sectores[1].valor == 0 && m.sectores[1].llenado == 0);
    const ColoresSector k = colores_sector(s, t);
    COMPROBAR(k.etiqueta == t.contador_impuesto && k.arco == t.contador_impuesto);
    const PaginaMesa baja = pagina_mesa(p, nav, Idioma::Es, -2);
    if (d == Disposicion::Frente) {
      COMPROBAR(s.lleva_cambio && k.cambio == t.cambio_malo);
      COMPROBAR(colores_sector(baja.sectores[0], t).cambio == t.cambio_bueno);
    } else {
      COMPROBAR(m.capsulas.c[0].malo && !baja.capsulas.c[0].malo);
    }
    COMPROBAR(colores_fila(s, t).tramo == t.contador_impuesto);
  }
}

static void prueba_filas_normales() {
  const Tema &t = tema_oscuro();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (const Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::Lista}) {
      ConfigPartida c = config_de(n);
      c.disposicion = d;
      const Partida p(juego_magic(), c);
      for (int j = 0; j < n; j++) {
        for (int fila = 0; fila < 2; fila++) {
          const PaginaMesa m = pagina_mesa(p, nav_en(juego_magic(), c, j, fila), Idioma::Es);
          COMPROBAR(!m.pareja && m.filas == n);
          for (int i = 0; i < n; i++) {
            const SectorMesa &s = m.sectores[i];
            COMPROBAR(m.fila_jugador[i] == i && !s.apagado && !s.rival && !s.victima);
            const ColoresSector k = colores_sector(s, t);
            const uint32_t f = tema_color(t, c.colores[i]).fondo;
            COMPROBAR(k.fondo == (s.elegido ? f : tema_atenuado(t, f)));
            COMPROBAR(k.numero_opa == (s.elegido || s.letal || s.meta ? 255 : t.opa_atenuado));
            COMPROBAR(k.rotulo == tema_color(t, c.colores[i]).acento);
          }
        }
      }
    }
  }
}

// Las etiquetas de todos los contadores, las del Magic en los dos idiomas (paso 63: uno
// por fichero), caben en cada asiento de FRENTE (en la Montserrat 14), y el título de
// LISTA, en el círculo, por encima de la primera fila.
static void prueba_etiquetas_medidas() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const TextosMesa tx = mesa_textos(n);
    for (const DefinicionJuego *def : {&juego_magic(), &juego_magic_en()}) {
      for (int i = 0; i < def->n_contadores; i++) {
        const char *e = juego_texto(def->contadores[i].etiqueta_mesa);
        const int ancho = s_ancho_vidas(e);
        COMPROBAR(ancho > 0);   // con todos sus glifos
        for (int j = 0; j < n; j++) {
          const AsientoMesa a = mesa_asiento(Disposicion::Frente, n, j);
          const bool cabe = s_cabe(a.a1, a.a2, a.cx, a.cy + tx.etiqueta_dy, ancho,
                                   MESA_ETIQUETA_ALTO);
          COMPROBAR(cabe);
          if (!cabe) std::printf("  no cabe %s con %d jugadores (J%d)\n", e, n, j + 1);
        }
      }
    }
    // El título: cada fila, cada jugador y los dos idiomas.
    ConfigPartida c = config_de(n);
    c.disposicion = Disposicion::Lista;
    c.ajustes[MAGIC_IMPUESTO] = true;   // todas las filas: viene en NO
    for (const DefinicionJuego *def : {&juego_magic(), &juego_magic_en()}) {
      const Partida p(*def, c);
      Navegacion nav(*def, c);
      for (int f = 0; f < nav.filas(); f++) {
        for (int j = 0; j < n; j++) {
          for (const Idioma idioma : {Idioma::Es, Idioma::En}) {
            const PaginaMesa m = pagina_mesa(p, nav_en(*def, c, j, f), idioma);
            const double w = s_ancho_vidas(m.titulo) / 2.0;
            const double y = std::fabs(lista_textos(n).titulo_dy) + MESA_ETIQUETA_ALTO / 2.0;
            COMPROBAR(w > 0 && std::sqrt(w * w + y * y) <= 163);
            COMPROBAR(std::strlen(m.titulo) + 1 <= PAGINA_MESA_TITULO_TAM);
          }
        }
      }
    }
  }
}

// --- LISTA (paso 29) ---

// Commander con n jugadores en LISTA, empezando con inicio vidas.
static ConfigPartida config_lista(int n, int inicio) {
  ConfigPartida c = config_de(n);
  c.disposicion = Disposicion::Lista;
  c.ajustes[MAGIC_VIDAS] = inicio;
  return c;
}

static void prueba_llenado() {
  const ConfigPartida c = config_lista(4, 40);
  Partida p(juego_magic(), c);
  COMPROBAR(pagina_mesa(p, Navegacion(juego_magic(), c),
                        Idioma::Es).sectores[0].llenado == 1000);   // al empezar
  p.sumar(0, VIDAS, 10);    // 50: más que al empezar, lleno (no se pasa)
  p.sumar(1, VIDAS, -27);   // 13: 325
  p.sumar(2, VIDAS, -45);   // -5: negativas (y perdido)
  p.sumar(3, VENENO, 10);   // 40 vidas, pero ha perdido por veneno
  PaginaMesa m = pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es);
  COMPROBAR(m.sectores[0].llenado == 1000);
  COMPROBAR(m.sectores[1].llenado == 325);
  COMPROBAR(m.sectores[2].llenado == 0 && m.sectores[2].perdido);
  COMPROBAR(m.sectores[3].llenado == 0 && m.sectores[3].valor == 40);
  p.sumar(1, VIDAS, -13);   // 0
  COMPROBAR(pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es).sectores[1].llenado == 0);

  // Redondea hacia abajo: 1 de 3 son 333 y 2 de 3, 666.
  const ConfigPartida c3 = config_lista(2, 3);
  Partida q(juego_magic(), c3);
  q.sumar(0, VIDAS, -2);
  q.sumar(1, VIDAS, -1);
  m = pagina_mesa(q, Navegacion(juego_magic(), c3), Idioma::Es);
  COMPROBAR(m.sectores[0].llenado == 333 && m.sectores[1].llenado == 666);

  // Con 1 vida al empezar: 1 o más, lleno; 0, vacío.
  const ConfigPartida c1 = config_lista(2, 1);
  Partida r(juego_magic(), c1);
  r.sumar(0, VIDAS, 998);   // 999 (VIDAS_MAX)
  m = pagina_mesa(r, Navegacion(juego_magic(), c1), Idioma::Es);
  COMPROBAR(m.sectores[0].llenado == 1000 && m.sectores[1].llenado == 1000);
  r.sumar(1, VIDAS, -1);
  COMPROBAR(pagina_mesa(r, Navegacion(juego_magic(), c1), Idioma::Es).sectores[1].llenado == 0);
}

static void prueba_colores_fila(int n) {
  const Tema &t = tema_oscuro();
  const uint32_t neutro = tema_seccion(t, SeccionMenu::Neutro).fondo;
  const ConfigPartida c = config_lista(n, 40);
  Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  nav.elegir_jugador(n - 1);
  p.sumar(0, VIDAS, -40);   // J1 pierde (y no es el elegido)
  const PaginaMesa m = pagina_mesa(p, nav, Idioma::Es);
  for (int j = 0; j < n; j++) {
    const SectorMesa &s = m.sectores[j];
    const ColoresFila k = colores_fila(s, t);
    const ColoresJugador cj = tema_color(t, j);
    // Lo de todas: la pantalla en Neutro y lo lleno del tramo, opaco.
    COMPROBAR(k.pantalla == neutro);
    COMPROBAR(k.tramo_opa == 255);
    COMPROBAR(k.tramo_vacio_opa == t.opa_punto_inactivo);
    COMPROBAR(k.pildora == cj.fondo);
    if (j == 0) {
      // Ha perdido sin ser el elegido: sin píldora, rojo opaco y el tramo vacío.
      COMPROBAR(!k.pildora_visible);
      COMPROBAR(k.rotulo == t.letal && k.numero == t.letal && k.numero_opa == 255);
      COMPROBAR(k.borde == t.letal);
      COMPROBAR(s.llenado == 0);
      COMPROBAR(k.tramo == t.letal);   // vacío y en rojo apagado (paso 38)
    } else if (j == n - 1) {
      // El elegido: píldora con su fondo y borde en su acento, número blanco opaco.
      COMPROBAR(k.pildora_visible && k.borde == cj.acento);
      COMPROBAR(k.rotulo == cj.acento);
      COMPROBAR(k.numero == t.texto && k.numero_opa == 255);
      COMPROBAR(s.llenado == 1000);
      COMPROBAR(k.tramo == cj.acento);
    } else {
      // Los demás: sin píldora, "Jn" en su acento y el número apagado.
      COMPROBAR(!k.pildora_visible);
      COMPROBAR(k.rotulo == cj.acento);
      COMPROBAR(k.numero == t.texto && k.numero_opa == t.opa_apagado);
      COMPROBAR(k.tramo == cj.acento);
    }
  }
  // El título de VIDAS, en su tono: blanco a opa_secundario.
  COMPROBAR(igual(m.titulo, "VIDAS"));
  COMPROBAR(lista_titulo_color(m, t).color == t.texto);
  COMPROBAR(lista_titulo_color(m, t).opa == t.opa_secundario);

  // El elegido que ha perdido: píldora en su fondo con el borde en rojo.
  const SectorMesa s0 = pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es).sectores[0];
  COMPROBAR(s0.elegido && s0.perdido);
  const ColoresFila k0 = colores_fila(s0, t);
  COMPROBAR(k0.pildora_visible && k0.pildora == tema_color(t, 0).fondo);
  COMPROBAR(k0.borde == t.letal && k0.rotulo == t.letal);
  COMPROBAR(k0.numero == t.letal && k0.numero_opa == 255);
  COMPROBAR(k0.tramo == t.letal);
}

static void prueba_lista_tallas() {
  COMPROBAR(lista_textos(2).talla == 64);
  COMPROBAR(lista_textos(3).talla == 52 && lista_textos(4).talla == 52);
  COMPROBAR(lista_textos(1).talla == 64 && lista_textos(9).talla == 52);   // acotados
  COMPROBAR(lista_textos(2).numero_alto == 47);   // el de la 64 (MESA_NUMERO_ALTO_64)
  COMPROBAR(lista_textos(3).numero_alto == 38 && lista_textos(4).numero_alto == 38);
  COMPROBAR(lista_textos(2).rotulo_x == -94 && lista_textos(2).numero_x == 94);
  COMPROBAR(lista_textos(3).rotulo_x == -88 && lista_textos(3).numero_x == 88);
  COMPROBAR(lista_textos(4).rotulo_x == -83 && lista_textos(4).numero_x == 83);
  COMPROBAR(lista_textos(4).fila_cy[0] == -72 && lista_textos(4).fila_cy[3] == 84);
  COMPROBAR(lista_textos(2).fila_cy[1] == 58 && lista_textos(2).fila_cy[2] == 0);
  COMPROBAR(lista_textos(3).titulo_dy == MESA_LISTA_TITULO_DY);
}

// La tinta de "Jn" en la Montserrat 24 desde el borde izquierdo de su etiqueta, con las
// cajas de sus glifos: la 'J' empieza 1 px a la izquierda de la pluma (ofs_x -1) y el
// dígito acaba donde dice su caja.
static TintaFuente s_tinta_jn(const char *texto) { return fuente_caja(montserrat_texto_24, texto); }

// Lo que se exige: hueco entre "Jn" y el número, margen por dentro del borde de la
// píldora (radio alto / 2) y radio máximo (el borde interior del tramo menos 3).
static constexpr double LISTA_HUECO_MIN = 12;
static constexpr double LISTA_PILDORA_MARGEN = 4;
static constexpr double LISTA_RADIO_MAX = 163;

// Cuánto queda del punto (x, y) al borde de dentro (sin el borde de MESA_FILA_BORDE) de
// la píldora de la fila f: negativo si se sale.
static double s_holgura_pildora(const FilaMesa &f, double x, double y) {
  const double r = f.alto / 2.0;
  const double recto = f.ancho / 2.0 - r;   // donde empiezan las puntas redondas
  double dx = std::fabs(x) - recto;
  if (dx < 0) dx = 0;
  const double dy = y - f.cy;
  return r - MESA_FILA_BORDE - std::sqrt(dx * dx + dy * dy);
}

// El peor caso de cada n, medido (paso 69, lo imprime la prueba): con 2 (la 64), hueco 31 px,
// 10,4 px por dentro del borde y r 124,4; con 3 (la 52), 42, 10,0 y 129,5; con 4 (la 52), 29,
// 4,9 (una esquina de la tinta del número junto a la punta redonda: el más justo; con 50 de
// alto quedaba a 3,9, por eso las filas de 4 siguen en 52) y 132,3.
struct PeorLista {
  double hueco = 1e9, pildora = 1e9, radio = 0;
};

// La caja x0..x1 × y0..y1 en la fila f: cuánto le queda a la píldora y el radio de sus
// esquinas (la píldora y el círculo son convexos: basta con las esquinas).
static void s_caja_lista(const FilaMesa &f, double x0, double x1, double y0, double y1,
                         PeorLista &peor) {
  for (int i = 0; i < 4; i++) {
    const double x = i & 1 ? x1 : x0;
    const double y = i & 2 ? y1 : y0;
    const double h = s_holgura_pildora(f, x, y);
    const double r = std::sqrt(x * x + y * y);
    if (h < peor.pildora) peor.pildora = h;
    if (r > peor.radio) peor.radio = r;
  }
}

static void prueba_lista_medidas() {
  // La cuenta de la píldora: su centro y las puntas.
  const FilaMesa f4 = mesa_fila(4, 0);
  COMPROBAR(std::fabs(s_holgura_pildora(f4, 0, f4.cy) - (26 - MESA_FILA_BORDE)) < 1e-9);
  COMPROBAR(std::fabs(s_holgura_pildora(f4, 107, f4.cy) + MESA_FILA_BORDE) < 1e-9);
  // La tinta de "Jn" no pasa de su avance, y su alto (y el de "VIDAS" en la 14) es el de
  // pagina_mesa.h: las mayúsculas, de 5 a 22 en la línea de 27 de la 24 y de 3 a 13 en la
  // de 16 de la 14.
  for (const char *jn : {"J1", "J2", "J3", "J4"}) {
    const TintaFuente t = s_tinta_jn(jn);
    COMPROBAR(t.hay && t.derecha <= s_ancho_jn(jn));
    COMPROBAR(t.abajo - t.arriba == MESA_JN_ALTO);
    COMPROBAR(t.arriba + t.abajo == fuente_alto(montserrat_texto_24));   // centrada en su línea
  }
  const TintaFuente vidas = fuente_caja(montserrat_texto_14, "VIDAS");
  COMPROBAR(vidas.abajo - vidas.arriba == MESA_ETIQUETA_ALTO);
  COMPROBAR(vidas.arriba + vidas.abajo == fuente_alto(montserrat_texto_14));

  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const ConfigPartida c = config_lista(n, 40);
    const PaginaMesa m = pagina_mesa(Partida(juego_magic(), c), Navegacion(juego_magic(), c),
                                     Idioma::Es);
    const PaginaMesa en = pagina_mesa(Partida(juego_magic(), c), Navegacion(juego_magic(), c),
                                      Idioma::En);
    const TextosLista tx = lista_textos(n);
    const FuenteMesa *f = s_fuente(tx.talla);
    COMPROBAR(f != nullptr);
    if (f == nullptr) continue;
    PeorLista peor;
    for (int j = 0; j < n; j++) {
      const FilaMesa fila = mesa_fila(n, j);
      COMPROBAR(tx.fila_cy[j] == fila.cy);
      // "Jn" en español y "Pn" en inglés (paso 34).
      for (const char *rotulo : {m.sectores[j].rotulo, en.sectores[j].rotulo}) {
        const TintaFuente jn = s_tinta_jn(rotulo);
        COMPROBAR(jn.hay);
        if (!jn.hay) continue;
        const double y = tx.fila_cy[j];
        // "Jn", con su borde izquierdo en rotulo_x.
        const double jn_der = tx.rotulo_x + jn.derecha;
        s_caja_lista(fila, tx.rotulo_x + jn.izquierda, jn_der, y - MESA_JN_ALTO / 2.0,
                     y + MESA_JN_ALTO / 2.0, peor);
        for (int v = VIDAS_MIN; v <= VIDAS_MAX; v++) {
          char texto[FORMATO_CONTADOR_TAM];
          formato_contador_texto(v, texto);
          // Alineado a la derecha: la etiqueta acaba en numero_x y empieza ancho antes.
          const int ancho = s_medir_desde(*f, texto, 0).ancho;
          const MedidaNumero mn = s_medir_desde(*f, texto, tx.numero_x - ancho);
          s_caja_lista(fila, mn.izquierda, mn.derecha, y - tx.numero_alto / 2.0,
                       y + tx.numero_alto / 2.0, peor);
          const double hueco = mn.izquierda - jn_der;
          if (hueco < peor.hueco) peor.hueco = hueco;
          COMPROBAR(hueco >= LISTA_HUECO_MIN);
          COMPROBAR(mn.derecha <= tx.numero_x);   // la tinta no pasa de su etiqueta
        }
      }
    }
    COMPROBAR(peor.pildora >= LISTA_PILDORA_MARGEN);
    COMPROBAR(peor.radio <= LISTA_RADIO_MAX);
    std::printf("prueba_pagina_mesa: LISTA con %d: hueco %.1f, %.1f por dentro, r %.1f\n", n,
                peor.hueco, peor.pildora, peor.radio);
    // El título, dentro del círculo.
    const double ty = std::fabs(tx.titulo_dy) + MESA_ETIQUETA_ALTO / 2.0;
    for (const char *titulo : {m.sectores[0].etiqueta, en.sectores[0].etiqueta}) {
      const double tw = s_ancho_vidas(titulo) / 2.0;
      COMPROBAR(tw > 0 && std::sqrt(tw * tw + ty * ty) <= LISTA_RADIO_MAX);
    }
  }
}

// LISTA en un contador por rival (paso 69.5; desde el 41, al revés): quien ataca (el rival de la
// fila) arriba, en la píldora de la cabecera, con el rótulo del contador encima, y una fila por
// cada una de sus víctimas, con lo que les ha hecho, en ámbar; la víctima de la navegación, la
// elegida, con el borde blanco.
static void prueba_lista_pareja() {
  const Tema &t = tema_oscuro();
  ConfigPartida c = config_lista(4, 40);
  Partida p(juego_magic(), c);
  p.sumar(1, cmd(0), 8);   // J1 a J2: 8
  p.sumar(3, cmd(0), 5);   // J1 a J4: 5
  p.sumar(2, cmd(3), 7);   // J4 a J3: 7 (no es de J1: no sale)
  // J2 víctima de J1: las filas, J2, J3 y J4.
  PaginaMesa m = pagina_mesa(p, nav_en(juego_magic(), c, 1, 2), Idioma::Es);
  COMPROBAR(m.pareja && m.filas == 3);
  COMPROBAR(m.fila_jugador[0] == 1 && m.fila_jugador[1] == 2 && m.fila_jugador[2] == 3);
  COMPROBAR(m.elegido == 1 && m.sectores[1].elegido && m.sectores[1].atacada);
  COMPROBAR(m.sectores[1].valor == 8 && m.sectores[2].valor == 0 && m.sectores[3].valor == 5);
  COMPROBAR(igual(m.sectores[1].numero, "8") && igual(m.sectores[3].numero, "5"));
  for (int j : {1, 2, 3}) COMPROBAR(m.sectores[j].numero_tono && m.sectores[j].rival);
  COMPROBAR(!m.sectores[2].elegido && !m.sectores[3].atacada && !m.sectores[1].victima);
  // Arriba: la píldora de J1 (su color, nunca deducida) y "COMANDANTE"; en inglés, igual.
  COMPROBAR(m.pildora.visible && igual(m.pildora.texto, "J1 ATACA") && !m.pildora.deducida);
  COMPROBAR(m.pildora.color == c.colores[0] && igual(m.titulo, "COMANDANTE"));
  COMPROBAR(m.titulo_tono == TonoContador::Comandante);
  {
    ConfigPartida ce = c;
    const Partida pe(juego_magic_en(), ce);
    const PaginaMesa en = pagina_mesa(pe, nav_en(juego_magic_en(), ce, 1, 2), Idioma::En);
    COMPROBAR(igual(en.pildora.texto, "P1 ATTACKS") && igual(en.titulo, "COMMANDER"));
  }
  // Los colores: el número en ámbar (el de su tono), opaco el de la elegida y a opa_secundario
  // el de las demás (a opa_apagado no se leería: prueba_tema); el tramo, también; la elegida, en su píldora con el borde blanco; las demás, sin.
  ColoresFila f = colores_fila(m.sectores[1], t);
  COMPROBAR(f.pildora_visible && f.numero == t.contador_comandante && f.numero_opa == 255);
  COMPROBAR(f.borde == t.texto && f.pildora == tema_color(t, c.colores[1]).fondo);
  COMPROBAR(f.tramo == t.contador_comandante && f.rotulo == tema_color(t, c.colores[1]).acento);
  f = colores_fila(m.sectores[2], t);
  COMPROBAR(!f.pildora_visible && f.numero == t.contador_comandante);
  COMPROBAR(f.numero_opa == t.opa_secundario && f.tramo == t.contador_comandante);
  // Fuera de la pareja (VIDAS), el número sigue en blanco.
  COMPROBAR(colores_fila(pagina_mesa(p, nav_en(juego_magic(), c, 1, 0), Idioma::Es).sectores[1], t)
                .numero == t.texto);
  // Cada víctima y cada atacante: las filas, todos menos quien ataca, en orden; la elegida, la
  // víctima.
  for (int v = 0; v < 4; v++) {
    Navegacion n = nav_en(juego_magic(), c, v, 2);
    for (int k = 0; k < 3; k++) {
      const int a = n.contador().rival;
      const PaginaMesa x = pagina_mesa(p, n, Idioma::Es);
      COMPROBAR(x.filas == 3 && x.elegido == v && a != v);
      for (int fi = 0; fi < 3; fi++) COMPROBAR(x.fila_jugador[fi] == (fi < a ? fi : fi + 1));
      for (int fi = 0; fi < 3; fi++) {
        const int j = x.fila_jugador[fi];
        COMPROBAR(x.sectores[j].valor == p.valor(j, cmd(a)));
        COMPROBAR(x.sectores[j].elegido == (j == v) && x.sectores[j].atacada == (j == v));
      }
      n.mover(Direccion::Abajo);
    }
  }
  // Con 2 y 3, 1 y 2 filas: con J1 víctima, quien ataca es J2.
  for (int n = 2; n <= 3; n++) {
    const ConfigPartida cn = config_lista(n, 40);
    const PaginaMesa x = pagina_mesa(Partida(juego_magic(), cn), nav_en(juego_magic(), cn, 0, 2),
                                     Idioma::Es);
    COMPROBAR(x.pareja && x.filas == n - 1 && x.fila_jugador[0] == 0);
    COMPROBAR(n == 2 || x.fila_jugador[1] == 2);
    COMPROBAR(igual(x.pildora.texto, "J2 ATACA"));
  }
  // Fuera de LISTA, sin pareja ni píldora: una fila por jugador (no las pintan).
  for (const Disposicion d : {Disposicion::Frente, Disposicion::Alrededor}) {
    ConfigPartida cn = config_de(4);
    cn.disposicion = d;
    const PaginaMesa x = pagina_mesa(Partida(juego_magic(), cn), nav_en(juego_magic(), cn, 0, 2),
                                     Idioma::Es);
    COMPROBAR(!x.pareja && x.filas == 4 && !x.pildora.visible && igual(x.titulo, "CMDR"));
  }

  // Una víctima que ha perdido: "Jn" en rojo; el borde (blanco, la elegida) y el tramo siguen
  // midiendo su daño, en ámbar.
  Partida q(juego_magic(), c);
  q.sumar(1, VENENO, 10);   // J2 ha perdido
  q.sumar(1, cmd(0), 5);    // J1 a J2: 5
  m = pagina_mesa(q, nav_en(juego_magic(), c, 1, 2), Idioma::Es);
  COMPROBAR(m.elegido == 1 && m.sectores[1].perdido && !m.sectores[1].letal);
  f = colores_fila(m.sectores[1], t);
  COMPROBAR(f.pildora_visible && f.rotulo == t.letal && f.numero == t.contador_comandante);
  COMPROBAR(f.borde == t.texto && f.tramo == t.contador_comandante);
  COMPROBAR(m.sectores[1].llenado == 5 * 1000 / 21);
  // Letal (21): todo en rojo, también el borde de la elegida; en otra fila, el número opaco.
  q.sumar(1, cmd(0), 16);
  q.sumar(3, cmd(0), 21);
  m = pagina_mesa(q, nav_en(juego_magic(), c, 1, 2), Idioma::Es);
  COMPROBAR(m.sectores[1].letal && m.sectores[1].llenado == 1000);
  f = colores_fila(m.sectores[1], t);
  COMPROBAR(f.numero == t.letal && f.tramo == t.letal && f.borde == t.letal);
  f = colores_fila(m.sectores[3], t);
  COMPROBAR(m.sectores[3].letal && f.numero == t.letal && f.numero_opa == 255 && !f.pildora_visible);
  // Quien ataca ha perdido: sigue arriba, en su píldora.
  q.sumar(0, VIDAS, -40);
  m = pagina_mesa(q, nav_en(juego_magic(), c, 1, 2), Idioma::Es);
  COMPROBAR(m.pildora.visible && igual(m.pildora.texto, "J1 ATACA") && m.filas == 3);

  // Cuenta para repintar.
  const PaginaMesa a = m;
  PaginaMesa b = a;
  COMPROBAR(a == b);
  b.pareja = !a.pareja;
  COMPROBAR(!(a == b));
  b = a;
  b.filas = 1;
  COMPROBAR(!(a == b));
  b = a;
  b.fila_jugador[1] = 0;
  COMPROBAR(!(a == b));
  b = a;
  b.sectores[2].numero_tono = !a.sectores[2].numero_tono;
  COMPROBAR(!(a == b));
}

// El rótulo de la pareja (paso 69.5): el nombre del contador ("COMANDANTE") si cabe en
// MESA_LISTA_PAREJA_ROTULO_MAX en la 14; si no, su etiqueta de la mesa; sin medir, el nombre. Los
// de los juegos publicados con contadores por rival (hoy, Magic) caben en los dos idiomas; un
// nombre que no cabe, a "CMDR".
static int s_ancho_14(const char *t, int talla) {
  return talla == 14 ? fuente_ancho(montserrat_texto_14, t) : 0;
}
static void prueba_lista_pareja_rotulo() {
  for (const DefinicionJuego *def : {&juego_magic(), &juego_magic_en()}) {
    ConfigPartida c = config_lista(4, 40);
    const Partida p(*def, c);
    const PaginaMesa m = pagina_mesa(p, nav_en(*def, c, 0, 2), Idioma::Es, CapsulasCambio{},
                                     false, IndicadorTurno{}, s_ancho_14);
    const char *nombre = juego_texto(def->contadores[MAGIC_COMANDANTE].nombre);
    COMPROBAR(igual(m.titulo, nombre));
    std::printf("prueba_pagina_mesa: rotulo de la pareja \"%s\", %d px (de %d)\n", nombre,
                fuente_ancho(montserrat_texto_14, nombre), MESA_LISTA_PAREJA_ROTULO_MAX);
  }
  // Los juegos publicados: todo contador por rival, con su nombre (o su etiqueta) en el hueco.
  int vistos = 0, juegos = 0;
  {
    for (const std::string &ruta : juegos_publicados()) {
      static JuegoCargado j;
      juego_de_fichero(ruta.c_str(), j);
      juegos++;
      for (int i = 0; i < j.def.n_contadores; i++) {
        const DefContador &dc = j.def.contadores[i];
        if (!dc.por_rival) continue;
        vistos++;
        COMPROBAR(fuente_ancho(montserrat_texto_14, juego_texto(dc.nombre)) <=
                  MESA_LISTA_PAREJA_ROTULO_MAX);
      }
    }
  }
  COMPROBAR(juegos == 0 || (juegos >= 2 && vistos >= 2));   // Magic, en los dos idiomas (sin publicados, nada)
  // La etiqueta de la mesa (el respaldo) cabe siempre: su tope (ETIQUETA_MESA_MAX).
  COMPROBAR(ETIQUETA_MESA_MAX_FRENTE <= MESA_LISTA_PAREJA_ROTULO_MAX);
  // Uno que no cabe: la etiqueta.
  DefinicionJuego d = juego_magic();
  d.contadores[MAGIC_COMANDANTE].nombre.t = "WWWWWWWWWWWW";
  ConfigPartida c = config_lista(4, 40);
  const Partida p(d, c);
  COMPROBAR(fuente_ancho(montserrat_texto_14, "WWWWWWWWWWWW") > MESA_LISTA_PAREJA_ROTULO_MAX);
  PaginaMesa m = pagina_mesa(p, nav_en(d, c, 0, 2), Idioma::Es, CapsulasCambio{}, false,
                             IndicadorTurno{}, s_ancho_14);
  COMPROBAR(igual(m.titulo, "CMDR"));
  // Sin medir, el nombre (como el radial).
  m = pagina_mesa(p, nav_en(d, c, 0, 2), Idioma::Es);
  COMPROBAR(igual(m.titulo, "WWWWWWWWWWWW"));
  // Su tinta (las mayúsculas en la 14, centradas en MESA_LISTA_ETIQUETA_DY), con el más ancho que
  // se admite, a r <= 163, y a 4 px o más de la píldora de quien ataca.
  const TintaFuente k = fuente_caja(montserrat_texto_14, "COMANDANTE");
  const double alto = k.abajo - k.arriba;
  const double arriba = MESA_LISTA_ETIQUETA_DY - alto / 2.0, abajo = arriba + alto;
  const double medio = MESA_LISTA_PAREJA_ROTULO_MAX / 2.0;
  COMPROBAR(std::hypot(medio, arriba) <= LISTA_RADIO_MAX);
  COMPROBAR((MESA_LISTA_PILDORA_CY - MESA_LISTA_PILDORA_ALTO / 2.0) - abajo >= 4);
  std::printf("prueba_pagina_mesa: rotulo de la pareja, tinta de %.0f a %.0f, r %.1f\n", arriba,
              abajo, std::hypot(medio, arriba));
}

// Las filas de una fila por rival (paso 41; desde el 69.5, las víctimas): hueco entre "Jn" y el
// número, dentro de la píldora y del círculo; la cápsula de arriba, encima de la píldora de quien
// ataca y dentro del círculo.
static void prueba_lista_rivales_medidas() {
  COMPROBAR(lista_textos_rivales(1).talla == 64 && lista_textos_rivales(2).talla == 52);
  COMPROBAR(lista_textos_rivales(3).talla == 52 && lista_textos_rivales(9).talla == 52);
  COMPROBAR(lista_textos_rivales(0).talla == 64);
  COMPROBAR(lista_textos_rivales(1).numero_alto == 47 && lista_textos_rivales(3).numero_alto == 38);
  COMPROBAR(lista_textos_rivales(3).fila_cy[2] == 74 && lista_textos_rivales(3).fila_cy[3] == 0);
  COMPROBAR(lista_textos_rivales(2).titulo_dy == MESA_LISTA_ETIQUETA_DY);
  for (int r = 1; r <= 3; r++) {
    const TextosLista tx = lista_textos_rivales(r);
    const FuenteMesa *f = s_fuente(tx.talla);
    COMPROBAR(f != nullptr);
    if (f == nullptr) continue;
    PeorLista peor;
    for (int k = 0; k < r; k++) {
      const FilaMesa fila = mesa_fila_rival(r, k);
      COMPROBAR(tx.fila_cy[k] == fila.cy);
      for (const char *rotulo : {"J1", "J2", "J3", "J4", "P1", "P2", "P3", "P4"}) {
        const TintaFuente jn = s_tinta_jn(rotulo);
        COMPROBAR(jn.hay);
        const double jn_der = tx.rotulo_x + jn.derecha;
        const double y = tx.fila_cy[k];
        s_caja_lista(fila, tx.rotulo_x + jn.izquierda, jn_der, y - MESA_JN_ALTO / 2.0,
                     y + MESA_JN_ALTO / 2.0, peor);
        for (int v = VIDAS_MIN; v <= VIDAS_MAX; v++) {
          char texto[FORMATO_CONTADOR_TAM];
          formato_contador_texto(v, texto);
          const int ancho = s_medir_desde(*f, texto, 0).ancho;
          const MedidaNumero mn = s_medir_desde(*f, texto, tx.numero_x - ancho);
          s_caja_lista(fila, mn.izquierda, mn.derecha, y - tx.numero_alto / 2.0,
                       y + tx.numero_alto / 2.0, peor);
          peor.hueco = std::fmin(peor.hueco, mn.izquierda - jn_der);
        }
      }
    }
    COMPROBAR(peor.hueco >= LISTA_HUECO_MIN);
    COMPROBAR(peor.pildora >= LISTA_PILDORA_MARGEN);
    COMPROBAR(peor.radio <= LISTA_RADIO_MAX);
    std::printf("prueba_pagina_mesa: %d rivales: hueco %.1f, %.1f por dentro, r %.1f\n", r,
                peor.hueco, peor.pildora, peor.radio);
  }
  // Paso 69.5: la cápsula del sitio del rótulo (las vidas de la víctima), con la más ancha
  // ("−999"), a 2 px o más de la píldora de quien ataca y con sus puntas redondas a r <= 163.
  COMPROBAR(lista_textos_rivales(2).capsula_dy == MESA_LISTA_PAREJA_CAPSULA_DY);
  COMPROBAR(lista_textos(4).capsula_dy == MESA_LISTA_TITULO_DY);
  const int capsula = fuente_ancho(montserrat_texto_24, FORMATO_MENOS "999");
  COMPROBAR(capsula > 0);
  const double rc = FORMATO_CAPSULA_ALTO / 2.0;
  const double punta = (capsula + 2.0 * FORMATO_CAPSULA_PAD) / 2.0 - rc;
  const double abajo = MESA_LISTA_PAREJA_CAPSULA_DY + rc;
  const double hasta_pildora = (MESA_LISTA_PILDORA_CY - MESA_LISTA_PILDORA_ALTO / 2.0) - abajo;
  const double r = std::hypot(punta, MESA_LISTA_PAREJA_CAPSULA_DY) + rc;
  COMPROBAR(hasta_pildora >= 2);
  COMPROBAR(r <= LISTA_RADIO_MAX);
  std::printf("prueba_pagina_mesa: capsula de la pareja a %.1f de la pildora, r %.1f\n",
              hasta_pildora, r);
}

// Los colores de cada sector y cada fila son los de la config de la partida (paso 32),
// no los de su número: con {7, 4, 5, 6}, J1 en FUCSIA, J2 en PLATA, etc.
static void prueba_colores_permutados() {
  const Tema &t = tema_oscuro();
  const uint8_t colores[JUGADORES_MAX] = {7, 4, 5, 6};
  for (const Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::Lista}) {
    ConfigPartida c = config_de(4);
    c.disposicion = d;
    for (int j = 0; j < JUGADORES_MAX; j++) c.colores[j] = colores[j];
    Partida p(juego_magic(), c);
    Navegacion nav(juego_magic(), c);
    nav.elegir_jugador(1);
    const PaginaMesa m = pagina_mesa(p, nav, Idioma::Es);
    for (int j = 0; j < JUGADORES_MAX; j++) {
      const SectorMesa &s = m.sectores[j];
      const ColoresJugador cj = tema_color(t, colores[j]);
      COMPROBAR(s.color == colores[j]);
      const ColoresSector k = colores_sector(s, t);
      COMPROBAR(k.fondo == (s.elegido ? cj.fondo : tema_atenuado(t, cj.fondo)));
      COMPROBAR(k.rotulo == cj.acento);
      if (s.elegido) COMPROBAR(k.arco == cj.acento);
      const ColoresFila f = colores_fila(s, t);
      COMPROBAR(f.pildora == cj.fondo && f.rotulo == cj.acento && f.tramo == cj.acento);
      if (s.elegido) COMPROBAR(f.borde == cj.acento);
    }
    // Con otros colores, otra mesa (la vista repinta).
    ConfigPartida serie = config_de(4);
    serie.disposicion = d;
    COMPROBAR(!(pagina_mesa(Partida(juego_magic(), serie), Navegacion(juego_magic(), serie),
                            Idioma::Es) ==
                pagina_mesa(p, Navegacion(juego_magic(), c), Idioma::Es)));
    SectorMesa otro = m.sectores[0];
    otro.color = 0;
    COMPROBAR(!(otro == m.sectores[0]));
  }
}

// La meta (paso 49), con CARRERA a 2: el sector en la meta lleva en el oro de Tema::meta
// lo mismo que el letal: el número (opaco, también si no es el elegido), la etiqueta y el
// arco; "Jn", en su acento. En FRENTE, en MESA (sin etiqueta: el número y el arco) y en
// LISTA (el número, el borde y el tramo).
static void prueba_meta() {
  static JuegoCargado carrera;
  juego_de_fichero("pruebas/juegos/carrera.json", carrera);
  const DefinicionJuego &d = carrera.def;
  const Tema &t = tema_oscuro();
  for (Disposicion disp :
       {Disposicion::Frente, Disposicion::Alrededor, Disposicion::Lista}) {
    ConfigPartida c = config_de_serie(d);
    c.jugadores = 2;
    c.disposicion = disp;
    Partida p(d, c);
    p.sumar(0, Contador{0}, 10);
    p.sumar(1, Contador{0}, 4);
    const ColoresJugador j1 = tema_color(t, c.colores[0]);
    // J1 elegido, en la meta.
    PaginaMesa m = pagina_mesa(p, nav_en(d, c, 0, 0), Idioma::Es);
    const SectorMesa &s0 = m.sectores[0];
    COMPROBAR(s0.meta && !s0.letal && s0.tono == TonoContador::Meta);
    COMPROBAR(s0.llenado == 1000);
    COMPROBAR(!m.sectores[1].meta && m.sectores[1].tono == TonoContador::Oro);
    COMPROBAR(m.titulo_tono == TonoContador::Oro);   // el título de LISTA: sin Meta
    const ColoresSector k = colores_sector(s0, t);
    COMPROBAR(k.numero == t.meta && k.numero_opa == 255);
    COMPROBAR(k.etiqueta == t.meta && k.etiqueta_opa == 255);
    COMPROBAR(k.arco_visible && k.arco == t.meta && k.arco_ancho == MESA_ARCO_ELEGIDO);
    COMPROBAR(k.rotulo == j1.acento && k.fondo == j1.fondo);
    COMPROBAR(colores_sector(m.sectores[1], t).numero == t.texto);
    const ColoresFila f = colores_fila(s0, t);
    COMPROBAR(f.numero == t.meta && f.numero_opa == 255);
    COMPROBAR(f.tramo == t.meta && f.borde == t.meta && f.rotulo == j1.acento);
    COMPROBAR(colores_fila(m.sectores[1], t).numero == t.texto);
    // J2 elegido: el número de J1 sigue en oro y opaco (un aviso, no se apaga), sin arco.
    m = pagina_mesa(p, nav_en(d, c, 1, 0), Idioma::Es);
    const ColoresSector n = colores_sector(m.sectores[0], t);
    COMPROBAR(m.sectores[0].meta && !m.sectores[0].elegido);
    COMPROBAR(n.numero == t.meta && n.numero_opa == 255 && !n.arco_visible);
    COMPROBAR(n.fondo == tema_atenuado(t, j1.fondo));   // el fondo sí se atenúa (paso 54)
    COMPROBAR(colores_fila(m.sectores[0], t).numero == t.meta);
    // Cambiar de meta cambia el sector (la vista repinta).
    SectorMesa otro = m.sectores[0];
    otro.meta = false;
    COMPROBAR(!(otro == m.sectores[0]));
    // Si J1 además ha perdido, manda el rojo.
    p.sumar(0, Contador{1}, -5);
    m = pagina_mesa(p, nav_en(d, c, 0, 0), Idioma::Es);
    COMPROBAR(m.sectores[0].letal && !m.sectores[0].meta);
    COMPROBAR(colores_sector(m.sectores[0], t).numero == t.letal);
    COMPROBAR(colores_sector(m.sectores[0], t).arco == t.letal);
  }
}

// DOS Y DOS (paso 51): con 4, las cápsulas de la página van en el sector de su jugador, como en
// MESA desde el paso 54, con su etiqueta oculta; con 2 y 3, exactamente como MESA.
static void prueba_dos_y_dos() {
  for (int jugadores = 2; jugadores <= 4; jugadores++) {
    ConfigPartida c = config_de(jugadores);
    c.disposicion = Disposicion::DosYDos;
    ConfigPartida cm = c;
    cm.disposicion = Disposicion::Alrededor;
    Partida p(juego_magic(), c);
    const Partida pm(juego_magic(), cm);
    Navegacion n(juego_magic(), c);
    n.elegir_jugador(1);
    const PaginaMesa sin = pagina_mesa(p, n, Idioma::Es);
    const PaginaMesa con = pagina_mesa(p, n, Idioma::Es, -7);
    const PaginaMesa mesa = pagina_mesa(pm, n, Idioma::Es, -7);
    COMPROBAR(con.capsulas.n == 1 && igual(con.capsulas.c[0].texto, FORMATO_MENOS "7"));
    COMPROBAR(con.capsulas.c[0].malo && con.capsulas.c[0].jugador == 1);
    COMPROBAR(sin.capsulas.n == 0 && !(sin == con));
    COMPROBAR(con.capsulas == mesa.capsulas);
    for (int j = 0; j < jugadores; j++) {
      const SectorMesa &a = sin.sectores[j], &b = con.sectores[j];
      COMPROBAR(a.lleva_etiqueta == (j == 1));
      COMPROBAR(!b.lleva_cambio && igual(b.cambio, ""));   // la lleva la página
      COMPROBAR(!b.lleva_etiqueta);                        // la del elegido, en su sitio
      COMPROBAR(b == mesa.sectores[j]);
    }
  }
  // En un contador por rival: las dos de la pareja, en el rival elegido y en la víctima.
  for (int jugadores = 3; jugadores <= 4; jugadores++) {
    ConfigPartida c = config_de(jugadores);
    c.disposicion = Disposicion::DosYDos;
    Partida p(juego_magic(), c);
    Navegacion n(juego_magic(), c);
    n.elegir_jugador(1);
    n.mover(Direccion::Abajo);
    n.mover(Direccion::Abajo);   // COMANDANTE: J2 es la víctima
    const PaginaMesa m = pagina_mesa(p, n, Idioma::Es, 3, -3);
    COMPROBAR(m.elegido != 1 && m.capsulas.n == 2 && igual(m.capsulas.c[0].texto, "+3"));
    COMPROBAR(m.capsulas.c[0].jugador == m.elegido && m.capsulas.c[1].jugador == 1);
    COMPROBAR(!m.sectores[m.elegido].lleva_etiqueta && !m.sectores[1].lleva_etiqueta);
  }
}

// LISTA en la pareja de COMANDANTE (paso 69.5; desde el 54, la de quien ataca en su fila): la del
// daño (la primera, de la víctima) en la fila de la víctima, tapando su "Jn", si caben ella y el
// número (dos cifras como mucho, como en el 69.4); la de sus vidas (la segunda), en el sitio del
// rótulo. Con un daño de tres cifras, la del daño arriba y la de las vidas no se ve. Con la más
// ancha que va en la fila (de −99 a 99) queda dentro de la píldora de la fila (a 4 px o más por
// dentro de su borde), a 12 px o más del daño más ancho (de 0 a 99) y a r <= 163, en todas las
// filas.
static void prueba_cambio_lista_pareja() {
  for (int jugadores = MESA_JUGADORES_MIN; jugadores <= JUGADORES_MAX; jugadores++) {
    ConfigPartida c = config_de(jugadores);
    c.disposicion = Disposicion::Lista;
    const Partida p(juego_magic(), c);
    for (int v = 0; v < jugadores; v++) {
      Navegacion n = nav_en(juego_magic(), c, v, 2);
      COMPROBAR(n.en_por_rival());
      for (int r = 0; r < jugadores - 1; r++) {
        PaginaMesa m = pagina_mesa(p, n, Idioma::Es, 3, -3);
        COMPROBAR(m.pareja && m.capsulas.n == 2 && m.elegido == v);
        COMPROBAR(m.capsulas.c[0].jugador == v && m.capsulas.c[1].jugador == v);
        COMPROBAR(igual(m.capsulas.c[0].texto, "+3") && m.capsulas.c[0].malo);
        CapsulasLista k = lista_capsulas(m);
        COMPROBAR(k.fila == &m.capsulas.c[0] && k.hueco >= 0 && m.fila_jugador[k.hueco] == v);
        COMPROBAR(k.titulo == &m.capsulas.c[1] && !k.tapa_pildora);
        const TextosLista tx = lista_textos_rivales(m.filas);
        COMPROBAR(k.x == tx.rotulo_x - FORMATO_CAPSULA_PAD && k.cy == tx.fila_cy[k.hueco]);
        // Sin efecto (las vidas en su tope), solo la de la fila.
        m = pagina_mesa(p, n, Idioma::Es, 3, 0);
        k = lista_capsulas(m);
        COMPROBAR(m.capsulas.n == 1 && k.fila == &m.capsulas.c[0] && k.titulo == nullptr);
        // Tres cifras: arriba, sin la de las vidas.
        m = pagina_mesa(p, n, Idioma::Es, 100, -100);
        k = lista_capsulas(m);
        COMPROBAR(k.fila == nullptr && k.titulo == &m.capsulas.c[0] && !k.tapa_pildora);
        n.mover(Direccion::Abajo);
      }
    }
  }
  // Un daño de 99 ya hecho y un cambio de dos cifras: en la fila.
  {
    ConfigPartida c = config_lista(4, 40);
    Partida p(juego_magic(), c);
    p.sumar(0, cmd(1), 99);
    const PaginaMesa m = pagina_mesa(p, nav_en(juego_magic(), c, 0, 2), Idioma::Es, -12, 12);
    COMPROBAR(igual(m.sectores[0].numero, "99") && lista_capsulas(m).fila != nullptr);
  }
  // Las medidas, con todos los cambios y valores que van en la fila.
  double peor_borde = 1e9, peor_numero = 1e9, peor_radio = 0;
  int capsula = 0;   // la más ancha de −99 a 99
  for (int cambio = -99; cambio <= 99; cambio++) {
    if (cambio == 0) continue;
    char t[FORMATO_CAMBIO_TAM];
    formato_cambio(cambio, t);
    capsula = std::max(capsula, fuente_ancho(montserrat_texto_24, t));
  }
  for (int filas = 1; filas <= JUGADORES_MAX - 1; filas++) {
    const TextosLista tx = lista_textos_rivales(filas);
    int numero = 0;   // el daño más ancho, de 0 a 99
    for (int d = COMANDANTE_MIN; d <= COMANDANTE_MAX; d++) {
      char t[FORMATO_CONTADOR_TAM];
      formato_contador_texto(d, t);
      numero = std::max(numero, fuente_ancho(*s_fuente(tx.talla)->fuente, t));
    }
    for (int k = 0; k < filas; k++) {
      const FilaMesa f = mesa_fila_rival(filas, k);
      const double izq = tx.rotulo_x - FORMATO_CAPSULA_PAD;
      const double der = izq + capsula + 2.0 * FORMATO_CAPSULA_PAD;
      const double cy = tx.fila_cy[k];
      const double abajo = cy + FORMATO_CAPSULA_ALTO / 2.0;
      // Dentro de la píldora de la fila (un estadio de radio alto / 2): el centro de su punta
      // izquierda, a la distancia del de la punta de la fila.
      const double rf = f.alto / 2.0, rc = FORMATO_CAPSULA_ALTO / 2.0;
      const double cf = -f.ancho / 2.0 + rf, cc = izq + rc;
      peor_borde = std::fmin(peor_borde, (cc - cf) + (rf - rc) - MESA_FILA_BORDE);
      peor_borde = std::fmin(peor_borde, (f.cy + f.alto / 2.0 - MESA_FILA_BORDE) - abajo);
      peor_numero = std::fmin(peor_numero, (tx.numero_x - numero) - der);
      for (double x : {izq + rc, der - rc}) {
        peor_radio = std::fmax(peor_radio, std::hypot(x, cy) + rc);
      }
    }
  }
  COMPROBAR(peor_borde >= 4);
  COMPROBAR(peor_numero >= 12);
  COMPROBAR(peor_radio <= 163);
  std::printf("prueba_pagina_mesa: capsula del dano en la fila de la victima (LISTA): %.1f px"
              " por dentro de su fila, a %.1f del numero, r %.1f\n", peor_borde, peor_numero,
              peor_radio);
}

// El botón (paso 57): en LISTA, abajo; en FRENTE, MESA y DOS Y DOS, el centro. La alerta, en el
// que se vea.
static void prueba_boton() {
  ConfigPartida c = magic_commander();
  c.disposicion = Disposicion::Lista;
  Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  PaginaMesa x = pagina_mesa(p, nav, ES, CapsulasCambio{}, true);
  COMPROBAR(x.boton.visible && x.boton.alerta && !x.centro.visible && !x.centro.alerta);
  c.disposicion = Disposicion::Frente;
  Partida f(juego_magic(), c);
  x = pagina_mesa(f, nav, ES, CapsulasCambio{}, true);
  COMPROBAR(!x.boton.visible && !x.boton.alerta && x.centro.visible && x.centro.alerta);
  COMPROBAR(!pagina_mesa(f, nav, ES).centro.alerta);
}

// El turno (paso 59.6 y 59.7): el aro y "Tn" van al centro en FRENTE, MESA y DOS Y DOS, y al
// botón de abajo en LISTA; sin turno, nada.
static void prueba_turno() {
  IndicadorTurno t;
  t.color = 6;
  t.rotulo = true;
  t.numero = 42;
  for (Disposicion d : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos,
                        Disposicion::Lista}) {
    ConfigPartida c = magic_commander();
    c.disposicion = d;
    const Partida p(juego_magic(), c);
    const Navegacion nav(juego_magic(), c);
    const PaginaMesa x = pagina_mesa(p, nav, ES, CapsulasCambio{}, false, t);
    const bool lista = d == Disposicion::Lista;
    COMPROBAR(x.centro.turno_color == (lista ? -1 : 6) && x.centro.rotulo == !lista);
    COMPROBAR(x.boton.turno_color == (lista ? 6 : -1) && x.boton.rotulo == lista);
    if (!lista) COMPROBAR(igual(x.centro.rotulo_turno.texto, "T42") && x.centro.rotulo_turno.talla == 24);
    if (lista) COMPROBAR(igual(x.boton.rotulo_turno.texto, "T42") && x.boton.rotulo_turno.talla == 14);
    const PaginaMesa sin = pagina_mesa(p, nav, ES, CapsulasCambio{}, false);
    COMPROBAR(sin.centro.turno_color == -1 && !sin.centro.rotulo && !sin.boton.rotulo);
    COMPROBAR(!(sin == x));
  }
}

// La medida de la placa (ancho_radial) con las tablas de las fuentes.
static int s_ancho_nombres(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : talla == 20 ? montserrat_texto_20
                      : talla == 32 ? montserrat_texto_32
                      : talla == 40 ? montserrat_texto_40 : montserrat_texto_24, t);
}

// Paso 62: en FRENTE y LISTA, el nombre en el rótulo (la 24 o la 14, la misma en todos) si
// caben todos; sin medir, o si no caben, "Jn" en la 24. En MESA (imágenes) y en la pareja de
// LISTA, "Jn".
static void prueba_nombres() {
  ConfigPartida c = config_de(3);
  nombre_copiar(c.nombres[0], "ANA");
  nombre_copiar(c.nombres[2], "LUIS");
  Partida p(juego_magic(), c);
  Navegacion n(juego_magic(), c);
  PaginaMesa m = pagina_mesa(p, n, Idioma::Es);   // sin medir
  COMPROBAR(igual(m.sectores[0].rotulo, "J1") && m.sectores[0].rotulo_talla == 24);
  m = pagina_mesa(p, n, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres);
  COMPROBAR(igual(m.sectores[0].rotulo, "ANA") && igual(m.sectores[1].rotulo, "J2") &&
            igual(m.sectores[2].rotulo, "LUIS"));
  for (int j = 0; j < 3; j++) COMPROBAR(m.sectores[j].rotulo_talla == 24);
  // Uno largo: todos a la 14; en inglés, "P2" para el que no tiene.
  nombre_copiar(c.nombres[1], "MARTINA");
  p = Partida(juego_magic(), c);
  m = pagina_mesa(p, n, Idioma::En, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres);
  COMPROBAR(igual(m.sectores[1].rotulo, "MARTINA") && m.sectores[1].rotulo_talla == 14);
  COMPROBAR(m.sectores[0].rotulo_talla == 14 && m.sectores[2].rotulo_talla == 14);
  // Uno que no cabe ni en la 14 (94 con 3): todos "Jn".
  nombre_copiar(c.nombres[1], "WWWWWWG");
  p = Partida(juego_magic(), c);
  m = pagina_mesa(p, n, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres);
  COMPROBAR(igual(m.sectores[0].rotulo, "J1") && igual(m.sectores[1].rotulo, "J2"));
  COMPROBAR(m.sectores[1].rotulo_talla == 24);
  // LISTA: ANA y MARTA (89 en la 24, 51 en la 14), en la 14 (60 con 3); en la pareja
  // (comandante; paso 69.5, las víctimas de quien ataca), también.
  c.disposicion = Disposicion::Lista;
  nombre_copiar(c.nombres[1], "");
  nombre_copiar(c.nombres[2], "MARTA");
  p = Partida(juego_magic(), c);
  m = pagina_mesa(p, n, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres);
  COMPROBAR(igual(m.sectores[0].rotulo, "ANA") && m.sectores[0].rotulo_talla == 14);
  const Navegacion pareja = nav_en(juego_magic(), c, 0, 3);
  m = pagina_mesa(p, pareja, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{},
                  s_ancho_nombres);
  COMPROBAR(m.pareja && igual(m.sectores[0].rotulo, "ANA") && m.sectores[0].rotulo_talla == 14);
  COMPROBAR(igual(m.sectores[1].rotulo, "J2") && m.sectores[1].rotulo_talla == 14);
  COMPROBAR(m.filas == 2 && m.fila_jugador[1] == 1);   // con 3, quien ataca (J3) sin fila
  COMPROBAR(igual(m.pildora.texto, "MARTA ATACA"));
  // MESA: "Jn" (las imágenes son de ui/nombres_mesa).
  c.disposicion = Disposicion::Alrededor;
  p = Partida(juego_magic(), c);
  m = pagina_mesa(p, n, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres);
  COMPROBAR(igual(m.sectores[0].rotulo, "J1"));
  // Cambiar un nombre cambia la página (para repintar).
  const PaginaMesa a = pagina_mesa(Partida(juego_magic(), config_de(2)), Navegacion(juego_magic(), config_de(2)), Idioma::Es,
                                   CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres);
  ConfigPartida d = config_de(2);
  nombre_copiar(d.nombres[0], "ANA");
  const PaginaMesa b = pagina_mesa(Partida(juego_magic(), d), Navegacion(juego_magic(), d), Idioma::Es,
                                   CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres);
  COMPROBAR(!(a == b));
}

// Paso 69.4: en LISTA, en un contador atribuible con atacante, la píldora "J3 ATACA" arriba (en
// lugar del título), la fila de quien ataca atenuada y sin borde, y la víctima con el borde blanco;
// deducido, la píldora apagada. En las mesas, en COMANDANTE o sin atacante, nada de eso.
static void prueba_lista_atacante() {
  const Tema &t = tema_oscuro();
  ConfigPartida c = config_lista(4, 40);
  Partida p(juego_magic(), c);
  const Navegacion nav = nav_en(juego_magic(), c, 0, 0);   // J1 VIDAS
  PaginaMesa m = pagina_mesa(p, nav, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{},
                             nullptr, AtacanteFila{2, false});
  for (int j = 0; j < 4; j++) {
    COMPROBAR(m.sectores[j].atacante == (j == 2));
    COMPROBAR(m.sectores[j].atacada == (j == 0));
  }
  // La píldora: "J3 ATACA" en la 20, del color de J3, elegida.
  COMPROBAR(m.pildora.visible && igual(m.pildora.texto, "J3 ATACA"));
  COMPROBAR(m.pildora.talla == MESA_LISTA_PILDORA_TALLA && m.pildora.color == c.colores[2]);
  COMPROBAR(!m.pildora.deducida);
  const ColoresPildora kp = colores_pildora_lista(m, t);
  const ColoresPildora up = tema_pildora(t, c.colores[2], false, false);
  COMPROBAR(kp.fondo == up.fondo && kp.borde == up.borde && kp.texto == up.texto);
  COMPROBAR(igual(pagina_mesa(p, nav, Idioma::En, CapsulasCambio{}, false, IndicadorTurno{},
                              nullptr, AtacanteFila{2, false}).pildora.texto, "P3 ATTACKS"));
  // La fila del atacante: atenuada, sin borde (el de su fondo), "Jn" en su acento y el número
  // apagado (no es el elegido).
  ColoresFila k = colores_fila(m.sectores[2], t);
  const ColoresJugador j3 = tema_color(t, c.colores[2]);
  COMPROBAR(k.pildora_visible && k.pildora == tema_atenuado(t, j3.fondo) && k.borde == k.pildora);
  COMPROBAR(k.pildora != k.pantalla && k.rotulo == j3.acento);
  COMPROBAR(k.numero == t.texto && k.numero_opa == t.opa_apagado);
  // La víctima: su píldora de siempre, con el borde blanco.
  const ColoresFila v = colores_fila(m.sectores[0], t);
  COMPROBAR(v.pildora_visible && v.pildora == tema_color(t, c.colores[0]).fondo);
  COMPROBAR(v.borde == t.texto && v.numero_opa == 255);
  // Los demás, como siempre.
  COMPROBAR(!colores_fila(m.sectores[1], t).pildora_visible);
  // Deducido: la píldora apagada; las filas, igual.
  const PaginaMesa d = pagina_mesa(p, nav, Idioma::Es, CapsulasCambio{}, false,
                                   IndicadorTurno{}, nullptr, AtacanteFila{2, true});
  COMPROBAR(d.pildora.visible && d.pildora.deducida && !(d == m));
  const ColoresPildora kd = colores_pildora_lista(d, t);
  COMPROBAR(kd.borde == tema_pildora(t, c.colores[2], true, false).borde);
  COMPROBAR(d.sectores[2].atacante && colores_fila(d.sectores[2], t).pildora == k.pildora);
  // El atacante que ha perdido: el rojo en "Jn" y el número, sin borde; la víctima que ha perdido,
  // el borde en rojo (manda el aviso).
  Partida pp(juego_magic(), c);
  pp.sumar(2, VIDAS, -40);
  pp.sumar(0, VIDAS, -40);
  const PaginaMesa mp = pagina_mesa(pp, nav, Idioma::Es, CapsulasCambio{}, false,
                                    IndicadorTurno{}, nullptr, AtacanteFila{2, false});
  k = colores_fila(mp.sectores[2], t);
  COMPROBAR(k.rotulo == t.letal && k.numero == t.letal && k.borde == k.pildora);
  COMPROBAR(colores_fila(mp.sectores[0], t).borde == t.letal);
  // Sin atacante (o él mismo): ni píldora (se ve el título), ni filas marcadas, y la víctima con
  // su acento.
  for (const AtacanteFila a : {AtacanteFila{}, AtacanteFila{0, false}, AtacanteFila{4, false}}) {
    const PaginaMesa n = pagina_mesa(p, nav, Idioma::Es, CapsulasCambio{}, false,
                                     IndicadorTurno{}, nullptr, a);
    COMPROBAR(!n.pildora.visible && igual(n.titulo, "VIDAS"));
    for (int j = 1; j < 4; j++) COMPROBAR(!colores_fila(n.sectores[j], t).pildora_visible);
    COMPROBAR(!n.sectores[0].atacada);
    COMPROBAR(colores_fila(n.sectores[0], t).borde == tema_color(t, c.colores[0]).acento);
  }
  // En VENENO, también.
  const PaginaMesa vn = pagina_mesa(p, nav_en(juego_magic(), c, 1, 1), Idioma::Es,
                                    CapsulasCambio{}, false, IndicadorTurno{}, nullptr,
                                    AtacanteFila{3, true});
  COMPROBAR(vn.pildora.visible && igual(vn.pildora.texto, "J4 ATACA") && vn.sectores[3].atacante);
  // En IMPUESTO (no atribuible), nada aunque llegue un atacante. En COMANDANTE (paso 69.5), la
  // píldora es la del rival de la fila (J2, el primero), no la del atacante que llegue, y ninguna
  // fila es de atacante: la víctima, con el borde blanco.
  ConfigPartida ci = c;
  ci.ajustes[MAGIC_IMPUESTO] = 1;
  Partida pi(juego_magic(), ci);
  for (int fila : {2, 3}) {
    const Navegacion ni = nav_en(juego_magic(), ci, 0, fila);
    const PaginaMesa x = pagina_mesa(pi, ni, Idioma::Es, CapsulasCambio{}, false,
                                     IndicadorTurno{}, nullptr, AtacanteFila{2, false});
    const bool cmdr = ni.en_por_rival();
    COMPROBAR(cmdr == (fila == 3));
    COMPROBAR(x.pildora.visible == cmdr);
    COMPROBAR(!cmdr || igual(x.pildora.texto, "J2 ATACA"));
    for (int j = 0; j < 4; j++) {
      COMPROBAR(!x.sectores[j].atacante && x.sectores[j].atacada == (cmdr && j == 0));
    }
  }
  // En FRENTE, tampoco (ahí lo dice la muesca del centro).
  ConfigPartida cf = c;
  cf.disposicion = Disposicion::Frente;
  Partida pf(juego_magic(), cf);
  const PaginaMesa f = pagina_mesa(pf, nav_en(juego_magic(), cf, 0, 0), Idioma::Es,
                                   CapsulasCambio{}, false, IndicadorTurno{}, nullptr,
                                   AtacanteFila{2, false});
  COMPROBAR(!f.sectores[2].atacante && !f.pildora.visible && f.centro.pareja);
  // Con nombres ("todos o ninguno", SitioNombre::PildoraLista): ANA en la 20; si uno no cabe en
  // la 20, todos en la 14; el que no tiene, "Jn".
  nombre_copiar(c.nombres[2], "ANA");
  p = Partida(juego_magic(), c);
  m = pagina_mesa(p, nav, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres,
                  AtacanteFila{2, false});
  COMPROBAR(igual(m.pildora.texto, "ANA ATACA") && m.pildora.talla == 20);
  m = pagina_mesa(p, nav, Idioma::Es, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres,
                  AtacanteFila{1, false});
  COMPROBAR(igual(m.pildora.texto, "J2 ATACA") && m.pildora.talla == 20);
  nombre_copiar(c.nombres[1], "WWWWWWG");
  p = Partida(juego_magic(), c);
  m = pagina_mesa(p, nav, Idioma::En, CapsulasCambio{}, false, IndicadorTurno{}, s_ancho_nombres,
                  AtacanteFila{2, false});
  COMPROBAR(igual(m.pildora.texto, "ANA ATTACKS") && m.pildora.talla == 14);
}

// Paso 69.4: la píldora de la cabecera, entre el borde del cristal y la primera fila (4 px o más
// con cualquier lista) y su texto centrado en lo de dentro de su borde (la tinta de las
// mayúsculas, a 4 px o más arriba y abajo, y lo mismo a los dos lados, como mucho 1 de
// diferencia).
static void prueba_lista_pildora_medidas() {
  const double arriba = MESA_LISTA_PILDORA_CY - MESA_LISTA_PILDORA_ALTO / 2.0;
  const double abajo = arriba + MESA_LISTA_PILDORA_ALTO;
  COMPROBAR(arriba == -130 && abajo == -102);
  double peor = 1e9;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const FilaMesa f = mesa_fila(n, 0);
    peor = std::fmin(peor, (f.cy - f.alto / 2.0) - abajo);
  }
  COMPROBAR(peor >= 4);
  const int dentro = MESA_LISTA_PILDORA_ALTO - 2 * MESA_LISTA_PILDORA_BORDE;
  for (int talla : {20, 14}) {
    const lv_font_t &fu = talla == 20 ? montserrat_texto_20 : montserrat_texto_14;
    const int dy = talla == 20 ? MESA_LISTA_PILDORA_TEXTO_DY_20 : 0;
    // Como LVGL centra la etiqueta (de alto su línea) en lo de dentro: (dentro - línea) / 2.
    const int caja = (dentro - fuente_alto(fu)) / 2 + dy;
    const TintaFuente k = fuente_caja(fu, "ATTACKS");
    const int libre_arriba = caja + k.arriba;
    const int libre_abajo = dentro - (caja + k.abajo);
    COMPROBAR(k.hay && libre_arriba >= 4 && libre_abajo >= 4);
    COMPROBAR(std::abs(libre_arriba - libre_abajo) <= 1);
    std::printf("prueba_pagina_mesa: pildora de LISTA en la %d: %d px libres arriba y %d abajo\n",
                talla, libre_arriba, libre_abajo);
  }
  std::printf("prueba_pagina_mesa: pildora de LISTA a %.0f px de la primera fila\n", peor);
}

// Paso 69.4: con la píldora de la cabecera, la cápsula de la víctima va en su fila, sobre su "Jn"
// (como la de quien ataca en la pareja), si el cambio y el número tienen dos cifras como mucho;
// si no, en el sitio del título, tapando la píldora. En su fila, con cualquier cambio y valor de
// −99 a 99, queda a 4 px o más por dentro de la píldora de la fila, a 12 px o más del número y a
// r <= 163.
static void prueba_cambio_lista_atacante() {
  ConfigPartida c = config_lista(4, 40);
  Partida p(juego_magic(), c);
  const Navegacion nav = nav_en(juego_magic(), c, 1, 0);   // J2 VIDAS
  const auto pagina = [&](const Partida &q, int cambio, AtacanteFila a) {
    return pagina_mesa(q, nav, Idioma::Es, capsulas_cambio(q, nav, cambio), false,
                       IndicadorTurno{}, nullptr, a);
  };
  PaginaMesa m = pagina(p, -3, AtacanteFila{0, true});
  CapsulasLista k = lista_capsulas(m);
  COMPROBAR(k.titulo == nullptr && k.fila == &m.capsulas.c[0] && k.hueco == 1);
  COMPROBAR(k.x == lista_textos(4).rotulo_x - FORMATO_CAPSULA_PAD && k.cy == mesa_fila(4, 1).cy);
  COMPROBAR(!k.tapa_pildora);
  // Sin atacante, en el sitio del título, como siempre.
  m = pagina(p, -3, AtacanteFila{});
  k = lista_capsulas(m);
  COMPROBAR(k.titulo == &m.capsulas.c[0] && k.fila == nullptr && !k.tapa_pildora);
  // Un cambio de tres cifras, o unas vidas de tres cifras: encima de la píldora.
  m = pagina(p, -100, AtacanteFila{0, true});
  k = lista_capsulas(m);
  COMPROBAR(k.titulo == &m.capsulas.c[0] && k.fila == nullptr && k.tapa_pildora);
  Partida g(juego_magic(), c);
  g.sumar(1, VIDAS, 70);   // 110
  m = pagina(g, 5, AtacanteFila{0, true});
  k = lista_capsulas(m);
  COMPROBAR(k.titulo != nullptr && k.tapa_pildora);
  // −99 y 99 (dos cifras, con el signo), en la fila.
  Partida e(juego_magic(), c);
  e.sumar(1, VIDAS, 59);   // 99
  m = pagina(e, -99, AtacanteFila{0, true});
  COMPROBAR(lista_capsulas(m).fila != nullptr);

  // Las medidas, con todos los cambios y valores que van en la fila.
  double peor_borde = 1e9, peor_numero = 1e9, peor_radio = 0;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const TextosLista tx = lista_textos(n);
    const lv_font_t &fn = *s_fuente(tx.talla)->fuente;
    int capsula = 0;   // la más ancha de −99 a 99
    for (int cambio = -99; cambio <= 99; cambio++) {
      if (cambio == 0) continue;
      char t[FORMATO_CAMBIO_TAM];
      formato_cambio(cambio, t);
      capsula = std::max(capsula, fuente_ancho(montserrat_texto_24, t));
    }
    int numero = 0;    // el número más ancho de −99 a 99
    for (int v = -99; v <= 99; v++) {
      char t[FORMATO_CONTADOR_TAM];
      formato_contador_texto(v, t);
      numero = std::max(numero, fuente_ancho(fn, t));
    }
    for (int j = 0; j < n; j++) {
      const FilaMesa f = mesa_fila(n, j);
      const double izq = tx.rotulo_x - FORMATO_CAPSULA_PAD;
      const double der = izq + capsula + 2.0 * FORMATO_CAPSULA_PAD;
      const double cy = tx.fila_cy[j];
      const double abajo = cy + FORMATO_CAPSULA_ALTO / 2.0;
      const double rf = f.alto / 2.0, rc = FORMATO_CAPSULA_ALTO / 2.0;
      const double cf = -f.ancho / 2.0 + rf, cc = izq + rc;
      peor_borde = std::fmin(peor_borde, (cc - cf) + (rf - rc) - MESA_FILA_BORDE);
      peor_borde = std::fmin(peor_borde, (f.cy + f.alto / 2.0 - MESA_FILA_BORDE) - abajo);
      peor_numero = std::fmin(peor_numero, (tx.numero_x - numero) - der);
      for (double x : {izq + rc, der - rc}) {
        peor_radio = std::fmax(peor_radio, std::hypot(x, cy) + rc);
      }
    }
  }
  COMPROBAR(peor_borde >= 4);
  COMPROBAR(peor_numero >= 12);
  COMPROBAR(peor_radio <= 163);
  std::printf("prueba_pagina_mesa: capsula de la victima en su fila (LISTA con atacante): %.1f px"
              " por dentro, a %.1f del numero, r %.1f\n", peor_borde, peor_numero, peor_radio);
}

// Paso 70.7: las 4 marcas de cada jugador en FRENTE (las de MESA y DOS Y DOS, en prueba_pose_mesa),
// con 2, 3 y 4: dentro del cristal (por dentro del arco del elegido, r 167), lejos de las rayas, y
// sin pisar "Jn", el número más ancho ("444" y "-99", con su tinta), la etiqueta más ancha que deja
// el editor (106 px) ni la cápsula del cambio más ancha ("−999" con su relleno), con 3 px de aire
// (la tinta de cada marca, como un círculo; prueba_pose_mesa, MARGEN_MARCA).
// La distancia del punto (x, y) a la caja x0..x1 × y0..y1 (0 dentro).
static double s_punto_caja(double x, double y, double x0, double x1, double y0, double y1) {
  const double dx = std::fmax(0.0, std::fmax(x0 - x, x - x1));
  const double dy = std::fmax(0.0, std::fmax(y0 - y, y - y1));
  return std::hypot(dx, dy);
}

static void prueba_marcas_frente() {
  // La tinta de una marca: un círculo de l alrededor de su centro.
  const double l = MARCAS_GRANDE_TINTA_LEJOS_D / 10.0;
  double peor = 1e9, peor_raya = 1e9;
  const double pi = 3.14159265358979;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const TextosMesa tx = mesa_textos(n);
    const FuenteMesa *f = s_fuente(tx.talla);
    if (f == nullptr) continue;
    const MedidaNumero anchos[] = {s_medir(*f, "444"), s_medir(*f, "-99"), s_medir(*f, "999")};
    const int capsula = fuente_ancho(montserrat_texto_24, FORMATO_MENOS "999") + 2 * FORMATO_CAPSULA_PAD;
    for (int j = 0; j < n; j++) {
      const AsientoMesa a = mesa_asiento(Disposicion::Frente, n, j);
      const MarcasJugadorMesa m = marcas_mesa(Disposicion::Frente, n, j, 0b1111);
      COMPROBAR(m.n == 4);
      for (int k = 0; k < m.n; k++) {
        const double x = m.m[k].x, y = m.m[k].y;
        COMPROBAR(m.m[k].giro == 0);
        // Por dentro del arco del elegido (174 − 7).
        COMPROBAR(std::hypot(x, y) + l <= 174 - MESA_ARCO_ELEGIDO);
        // Las rayas: la distancia del centro a cada una, menos la tinta y media raya.
        for (int raya : {a.a1, a.a2}) {
          const double ux = std::cos(raya * pi / 180), uy = std::sin(raya * pi / 180);
          const double d = std::fabs(ux * y - uy * x) - l - MESA_SEPARADOR_ANCHO / 2.0;
          peor_raya = std::fmin(peor_raya, d);
          COMPROBAR(d >= SEPARADOR_MARGEN);
        }
        // Los textos del sector.
        const auto lejos = [&](double cx, double cy, double w, double h) {
          const double d = s_punto_caja(x, y, cx - w / 2, cx + w / 2, cy - h / 2, cy + h / 2) - l;
          peor = std::fmin(peor, d);
          return d >= 3;
        };
        COMPROBAR(lejos(a.cx, a.cy + tx.rotulo_dy, s_ancho_jn("J4"), MESA_JN_ALTO));
        COMPROBAR(lejos(a.cx, a.cy + tx.etiqueta_dy, 106, MESA_ETIQUETA_ALTO));
        COMPROBAR(lejos(a.cx, a.cy + tx.cambio_dy, capsula, FORMATO_CAPSULA_ALTO));
        for (const MedidaNumero &mn : anchos) {
          const double yn = a.cy + tx.numero_dy;
          const double d = s_punto_caja(x, y, a.cx + mn.izquierda, a.cx + mn.derecha,
                                        yn - tx.numero_alto / 2.0, yn + tx.numero_alto / 2.0) - l;
          peor = std::fmin(peor, d);
          COMPROBAR(d >= 3);
        }
      }
    }
  }
  std::printf("prueba_pagina_mesa: las marcas de FRENTE, a %.1f px de los textos y %.1f de las rayas\n",
              peor, peor_raya);
}

// Paso 70.7: las marcas de cada uno (marcas_de_mesa): las del que tiene la marca o el sí/no, en el
// orden del juego y de izquierda a derecha tal como lo lee él; el tono, el del marcador.
static void prueba_marcas_de_mesa() {
  const DefinicionJuego &d = juego_magic();
  ConfigPartida c = config_de(4);
  c.disposicion = Disposicion::Alrededor;
  const Partida p(d, c);
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  marcadores_pasar(d, e, 0, 0);      // MONARCA a J1 (abajo)
  marcadores_alternar(d, e, 3, 0);   // y BENDICION
  marcadores_alternar(d, e, 3, 2);   // BENDICION también a J3 (arriba)
  marcadores_poner_valor(d, e, 2, 0);        // un estado: no sale en nadie
  MarcasJugadorMesa m[JUGADORES_MAX];
  TonoContador tonos[MARCADORES_MAX];
  marcas_de_mesa(p, e, m, tonos);
  COMPROBAR(m[0].n == 2 && m[1].n == 0 && m[2].n == 1 && m[3].n == 0);
  COMPROBAR(m[0].m[0].marcador == 0 && m[0].m[1].marcador == 3 && m[2].m[0].marcador == 3);
  // J1, abajo y derecho: MONARCA a su izquierda (x < 0), BENDICION a su derecha.
  COMPROBAR(m[0].m[0].x < 0 && m[0].m[1].x > 0 && m[0].m[0].y > 100 && m[0].m[0].giro == 0);
  // J3, arriba y girado 180°: su izquierda es la derecha de la pantalla; con una sola, la de la
  // derecha de su hueco (x < 0).
  COMPROBAR(m[2].m[0].giro == 180 && m[2].m[0].x < 0 && m[2].m[0].y < -100);
  COMPROBAR(tonos[0] == TonoContador::Oro && tonos[3] == TonoContador::Menta);
  // En LISTA y FOCO, ninguna en la mesa.
  for (Disposicion x : {Disposicion::Lista, Disposicion::Foco}) {
    c.disposicion = x;
    marcas_de_mesa(Partida(d, c), e, m, tonos);
    COMPROBAR(m[0].n == 0);
  }
}

// Paso 70.8: LISTA con marcas: detrás del nombre medido, a 22 px, solo las que caben antes del
// número más ancho de la talla (que lista_numero_ancho guarda: es el avance de "444").
static int s_ancho_lista(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : montserrat_texto_24, t);
}

static void prueba_marcas_lista() {
  // Lo guardado, con cada número de cifras, no se queda corto con ningún valor (ni con su tinta).
  for (const FuenteMesa &f : s_fuentes) {
    for (int v = VIDAS_MIN; v <= VIDAS_MAX; v++) {
      char t[FORMATO_CONTADOR_TAM];
      formato_contador_texto(v, t);
      const MedidaNumero mn = s_medir_desde(f, t, 0);
      const int reserva = lista_numero_ancho(f.talla, static_cast<int>(std::strlen(t)));
      COMPROBAR(mn.ancho <= reserva && mn.derecha - mn.izquierda <= reserva);
    }
  }
  const DefinicionJuego &d = juego_magic();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    ConfigPartida c = config_de(n);
    c.disposicion = Disposicion::Lista;
    const Partida p(d, c);
    const Navegacion nav(d, c);
    EstadoMarcadores e;
    marcadores_reiniciar(d, e);
    marcadores_pasar(d, e, 0, 0);
    marcadores_pasar(d, e, 1, 0);
    marcadores_alternar(d, e, 3, 0);
    PaginaMesa x = pagina_mesa(p, nav, Idioma::Es);
    pagina_mesa_poner_marcas(x, p, e, s_ancho_lista);
    const TextosLista tx = lista_textos(n);
    const FilaMarcas &m = x.marcas_lista[0];
    COMPROBAR(m.n >= 1 && m.y == tx.fila_cy[0]);
    const int w = s_ancho_lista(x.sectores[0].rotulo, x.sectores[0].rotulo_talla);
    COMPROBAR(m.x[0] - 10 == tx.rotulo_x + w + MESA_LISTA_MARCAS_AIRE);
    for (int k = 0; k < m.n; k++) {
      COMPROBAR(m.x[k] + 10 <= tx.numero_x - lista_numero_ancho(tx.talla, 2) - MESA_LISTA_MARCAS_AIRE);
      if (k > 0) COMPROBAR(m.x[k] - m.x[k - 1] == MESA_LISTA_MARCAS_PASO);
    }
    COMPROBAR(x.marcas_lista[1].n == 0);
    std::printf("prueba_pagina_mesa: LISTA con %d: caben %d marcas tras \"%s\"\n", n, m.n,
                x.sectores[0].rotulo);
  }
}

int main() {
  prueba_marcas_lista();
  prueba_marcas_de_mesa();
  prueba_marcas_frente();
  prueba_lista_atacante();
  prueba_lista_pildora_medidas();
  prueba_cambio_lista_atacante();
  prueba_nombres();
  prueba_turno();
  prueba_dos_y_dos();
  prueba_cambio();
  prueba_cambio_jugador();
  prueba_cambio_lista_pareja();
  prueba_cambio_medidas();
  prueba_centro_libre();
  prueba_cambio_lista();
  prueba_fila_normal();
  prueba_por_rival();
  prueba_otro_juego();
  prueba_impuesto();
  prueba_filas_normales();
  prueba_etiquetas_medidas();
  prueba_textos();
  prueba_perdido();
  prueba_comparar();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) prueba_colores(n);
  prueba_tallas();
  prueba_medidas();
  prueba_llenado();
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) prueba_colores_fila(n);
  prueba_lista_tallas();
  prueba_lista_medidas();
  prueba_lista_pareja();
  prueba_lista_pareja_rotulo();
  prueba_lista_rivales_medidas();
  prueba_colores_permutados();
  prueba_meta();

  prueba_boton();
  return comprobar_resumen("prueba_pagina_mesa");
}
