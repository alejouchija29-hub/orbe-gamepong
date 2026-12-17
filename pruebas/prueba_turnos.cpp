// prueba_turnos.cpp — El turno y los relojes (app/turnos) y sus textos (ui/formato_turno),
// paso 59: empezar, pasar con 2, 3 y 4 jugadores (con la vuelta y saltando a los
// eliminados), el número y su tope, deshacer un nivel, los relojes (también con la vuelta de
// millis() y lo descontado de la pantalla apagada), guardar y volver (estado/restaurar), las
// formas que valen y los textos, con sus anchos en las fuentes de verdad.

#include <cstdio>

#include "app/turnos.h"
#include "comprobar.h"
#include "medida_fuente.h"
#include "ui/formato_turno.h"
#include "ui/mesa.h"

static void prueba_empezar() {
  Turnos t;
  COMPROBAR(!t.empezado() && t.juega() == TURNOS_NINGUNO && t.numero() == 0);
  COMPROBAR(t.pasar(4, 0x0F, 0) == -1);   // sin turno, no se pasa
  COMPROBAR(!t.puede_deshacer() && !t.deshacer(0));
  t.empezar(2, 100);
  COMPROBAR(t.empezado() && t.juega() == 2 && t.empezo() == 2 && t.numero() == 1);
  COMPROBAR(!t.puede_deshacer());   // T1: nada que deshacer
  t.reiniciar();
  COMPROBAR(!t.empezado() && t.numero() == 0 && t.partida_ms(5000) == 0);
}

static void prueba_pasar() {
  // Con 2, 3 y 4: J1 -> J2 -> … -> Jn -> J1.
  for (int n = 2; n <= 4; n++) {
    Turnos t;
    const uint8_t todos = static_cast<uint8_t>((1u << n) - 1u);
    t.empezar(0, 0);
    for (int k = 1; k <= 2 * n; k++) {
      const int j = t.pasar(n, todos, 0);
      COMPROBAR(j == k % n);
      COMPROBAR(t.juega() == k % n && t.numero() == k + 1);
    }
  }
  // Saltando a los eliminados: con J2 fuera, de J1 a J3; con J3 y J4 fuera, de J2 a J1.
  Turnos t;
  t.empezar(0, 0);
  COMPROBAR(t.pasar(4, 0b1101, 0) == 2);
  COMPROBAR(t.pasar(4, 0b1101, 0) == 3);
  COMPROBAR(t.pasar(4, 0b1101, 0) == 0);
  Turnos u;
  u.empezar(1, 0);
  COMPROBAR(u.pasar(4, 0b0011, 0) == 0);
  // El que juega puede estar eliminado (decisión 2a): pasa igual al siguiente en pie.
  Turnos v;
  v.empezar(1, 0);
  COMPROBAR(v.pasar(3, 0b101, 0) == 2);
  // Nadie más en pie (solo él, o nadie): −1 y no cambia nada.
  Turnos w;
  w.empezar(2, 0);
  COMPROBAR(w.pasar(4, 0b0100, 0) == -1 && w.juega() == 2 && w.numero() == 1);
  COMPROBAR(w.pasar(4, 0, 0) == -1 && !w.puede_deshacer());
  COMPROBAR(w.pasar(1, 0x0F, 0) == -1);
  // El número se queda en TURNOS_NUMERO_MAX.
  Turnos x;
  x.empezar(0, 0);
  for (int k = 0; k < TURNOS_NUMERO_MAX + 5; k++) x.pasar(2, 0b11, 0);
  COMPROBAR(x.numero() == TURNOS_NUMERO_MAX);
}

static void prueba_deshacer() {
  Turnos t;
  t.correr(true, 0);
  t.empezar(0, 0);
  COMPROBAR(t.pasar(3, 0b111, 10000) == 1);   // J1 jugó 10 s
  COMPROBAR(t.puede_deshacer());
  COMPROBAR(t.turno_ms(13000) == 3000);
  COMPROBAR(t.deshacer(13000));                 // vuelve J1, con 10 + 3 s
  COMPROBAR(t.juega() == 0 && t.numero() == 1);
  COMPROBAR(t.turno_ms(13000) == 13000 && t.turno_ms(14000) == 14000);
  COMPROBAR(!t.puede_deshacer() && !t.deshacer(14000));   // un solo nivel
  COMPROBAR(t.partida_ms(14000) == 14000);    // la partida no se toca
  // Tras pasar otra vez, se puede deshacer otra vez (el último).
  COMPROBAR(t.pasar(3, 0b111, 20000) == 1);
  COMPROBAR(t.pasar(3, 0b111, 25000) == 2);
  COMPROBAR(t.deshacer(26000) && t.juega() == 1 && t.numero() == 2);
  COMPROBAR(t.turno_ms(26000) == 6000);
  // Empezar de nuevo lo olvida.
  COMPROBAR(t.pasar(3, 0b111, 27000) == 2);
  t.empezar(1, 27000);
  COMPROBAR(!t.puede_deshacer());
}

static void prueba_relojes() {
  Turnos t;
  // Parado, no cuenta; sin turno, el del turno da 0 (sin TURNOS solo cuenta la partida).
  COMPROBAR(t.partida_ms(1000) == 0 && !t.corriendo());
  t.correr(true, 1000);
  t.correr(true, 5000);   // ya en marcha: no vuelve a empezar
  COMPROBAR(t.corriendo() && t.partida_ms(4000) == 3000 && t.turno_ms(4000) == 0);
  t.correr(false, 6000);
  COMPROBAR(t.partida_ms(60000) == 5000);
  t.correr(false, 70000);
  COMPROBAR(t.partida_ms(80000) == 5000);
  t.correr(true, 100000);
  t.empezar(3, 101000);
  COMPROBAR(t.partida_ms(103000) == 8000 && t.turno_ms(103000) == 2000);
  // Al pasar, el del turno vuelve a 0; el de la partida sigue.
  t.pasar(4, 0x0F, 110000);
  COMPROBAR(t.turno_ms(110000) == 0 && t.turno_ms(111500) == 1500);
  COMPROBAR(t.partida_ms(111500) == 16500);

  // La vuelta de millis(): de 0xFFFFF000 a 0x00001000 son 8192 ms.
  Turnos v;
  v.correr(true, 0xFFFFF000u);
  v.empezar(0, 0xFFFFF000u);
  COMPROBAR(v.partida_ms(0x00001000u) == 8192 && v.turno_ms(0x00001000u) == 8192);
  v.correr(false, 0x00001000u);
  COMPROBAR(v.partida_ms(0x00002000u) == 8192);
  COMPROBAR(v.pasar(2, 0b11, 0x00003000u) == 1);

  // Descontar: lo apagado de más se quita del tramo en marcha, de los dos relojes, como mucho
  // lo que lleva; parado, nada.
  Turnos d;
  d.correr(true, 0);
  d.empezar(0, 0);
  d.descontar(4000, 10000);
  COMPROBAR(d.partida_ms(10000) == 6000 && d.turno_ms(10000) == 6000);
  d.descontar(999999, 10000);
  COMPROBAR(d.partida_ms(10000) == 0 && d.turno_ms(12000) == 2000);
  d.correr(false, 12000);
  d.descontar(1000, 20000);
  COMPROBAR(d.partida_ms(20000) == 2000);
  COMPROBAR(TURNOS_APAGADA_MAX_MS == 600000u);
}

static void prueba_estado() {
  Turnos t;
  t.correr(true, 0);
  t.empezar(1, 0);
  t.pasar(3, 0b111, 61500);
  const EstadoTurnos e = t.estado(65900);
  COMPROBAR(e.empezo == 1 && e.juega == 2 && e.numero == 2);
  COMPROBAR(e.partida_s == 65 && e.turno_s == 4);
  // Volver a él: parado, sin deshacer, con los segundos guardados.
  Turnos r;
  r.restaurar(e);
  COMPROBAR(!r.corriendo() && !r.puede_deshacer());
  COMPROBAR(r.juega() == 2 && r.empezo() == 1 && r.numero() == 2);
  COMPROBAR(r.partida_ms(0) == 65000 && r.turno_ms(0) == 4000);
  COMPROBAR(r.estado(123) == e);
  r.correr(true, 1000);
  COMPROBAR(r.partida_ms(3000) == 67000);
  // Sin turno: solo la partida.
  Turnos s;
  s.correr(true, 0);
  const EstadoTurnos f = s.estado(2500);
  COMPROBAR(f.empezo == TURNOS_NINGUNO && f.juega == TURNOS_NINGUNO && f.numero == 0);
  COMPROBAR(f.partida_s == 2 && f.turno_s == 0);
  // Muchos segundos no dan la vuelta en ms.
  EstadoTurnos g;
  g.partida_s = 0xFFFFFFFFu;
  Turnos h;
  h.restaurar(g);
  COMPROBAR(h.partida_ms(0) == 0xFFFFFFFFu);
}

static void prueba_valido() {
  EstadoTurnos sin;
  sin.partida_s = 1234;
  COMPROBAR(turnos_valido(sin, 4, false) && turnos_valido(sin, 4, true));
  EstadoTurnos con;
  con.empezo = 0;
  con.juega = 3;
  con.numero = 7;
  con.turno_s = 30;
  COMPROBAR(turnos_valido(con, 4, true));
  COMPROBAR(!turnos_valido(con, 4, false));   // sin TURNOS, sin turno
  COMPROBAR(!turnos_valido(con, 3, true));    // J4 no juega
  EstadoTurnos m = con;
  m.numero = 0;
  COMPROBAR(!turnos_valido(m, 4, true));
  m.numero = TURNOS_NUMERO_MAX + 1;
  COMPROBAR(!turnos_valido(m, 4, true));
  m.numero = TURNOS_NUMERO_MAX;
  COMPROBAR(turnos_valido(m, 4, true));
  m.juega = TURNOS_NINGUNO;
  COMPROBAR(!turnos_valido(m, 4, true));
  // Sin empezar, solo la forma única: nada de numero ni turno_s.
  EstadoTurnos n = sin;
  n.turno_s = 1;
  COMPROBAR(!turnos_valido(n, 4, true));
  n = sin;
  n.juega = 1;
  COMPROBAR(!turnos_valido(n, 4, true));
  n = sin;
  n.numero = 1;
  COMPROBAR(!turnos_valido(n, 4, false));
}

static void prueba_formatos() {
  char n[FORMATO_TURNO_NUMERO_TAM];
  formato_turno_numero(7, n);
  COMPROBAR(igual(n, "T7"));
  formato_turno_numero(TURNOS_NUMERO_MAX, n);
  COMPROBAR(igual(n, "T999"));
  formato_turno_numero(0, n);
  COMPROBAR(igual(n, "T1"));
  formato_turno_numero(123456, n);
  COMPROBAR(igual(n, "T999"));

  char d[FORMATO_DURACION_TAM];
  formato_duracion(0, d);
  COMPROBAR(igual(d, "0:00"));
  formato_duracion(134999, d);
  COMPROBAR(igual(d, "2:14"));
  formato_duracion(3599999, d);
  COMPROBAR(igual(d, "59:59"));
  formato_duracion(3600000, d);
  COMPROBAR(igual(d, "1:00:00"));
  formato_duracion(3912000, d);
  COMPROBAR(igual(d, "1:05:12"));
  formato_duracion(0xFFFFFFFFu, d);
  COMPROBAR(igual(d, "99:59:59"));

  char r[FORMATO_TURNO_RADIAL_TAM];
  Turnos t;
  formato_turno_radial(t, 0, r);
  COMPROBAR(igual(r, ""));
  t.correr(true, 0);
  t.empezar(0, 0);
  for (int k = 0; k < 6; k++) t.pasar(2, 0b11, 0);
  formato_turno_radial(t, 134000, r);
  COMPROBAR(igual(r, "T7 \xC2\xB7 2:14"));

  char f[FORMATO_TURNOS_FIN_TAM];
  formato_turnos_fin(true, 12, 2052000, ES, f);
  COMPROBAR(igual(f, "12 TURNOS \xC2\xB7 34:12"));
  formato_turnos_fin(true, 12, 2052000, EN, f);
  COMPROBAR(igual(f, "12 TURNS \xC2\xB7 34:12"));
  formato_turnos_fin(false, 12, 3912000, ES, f);
  COMPROBAR(igual(f, "1:05:12"));
  formato_turnos_fin(true, 0, 3912000, EN, f);
  COMPROBAR(igual(f, "1:05:12"));
  // El más largo cabe en su búfer (y en el texto2 del fin).
  formato_turnos_fin(true, TURNOS_NUMERO_MAX, 0xFFFFFFFFu, ES, f);
  COMPROBAR(igual(f, "999 TURNOS \xC2\xB7 99:59:59"));

  // El rótulo: círculo en la 24 hasta T99 y en la 14 desde T100; botón en la 14, y desde
  // T100, sin la "T".
  COMPROBAR(igual(formato_turno_rotulo(7, false).texto, "T7") &&
            formato_turno_rotulo(7, false).talla == 24);
  COMPROBAR(formato_turno_rotulo(99, false).talla == 24);
  COMPROBAR(igual(formato_turno_rotulo(100, false).texto, "T100") &&
            formato_turno_rotulo(100, false).talla == 14);
  COMPROBAR(igual(formato_turno_rotulo(99, true).texto, "T99") &&
            formato_turno_rotulo(99, true).talla == 14);
  COMPROBAR(igual(formato_turno_rotulo(100, true).texto, "100") &&
            formato_turno_rotulo(100, true).talla == 14);
  COMPROBAR(igual(formato_turno_rotulo(TURNOS_NUMERO_MAX, true).texto, "999"));
}

// El radio de la tinta del texto en la talla, centrado en su etiqueta (la vista lo centra
// en el círculo o el botón: la tinta de las mayúsculas y las cifras está centrada en la
// línea en la 14 y la 24).
static double s_radio(const char *t, int talla) {
  const lv_font_t &f = talla == 14 ? montserrat_texto_14 : montserrat_texto_24;
  return fuente_radio_tinta(f, t, fuente_ancho(f, t), fuente_alto(f) / 2.0);
}

// Que cada rótulo de 1 a TURNOS_NUMERO_MAX cabe: en el círculo, a r ≤ MESA_CENTRO_RADIO − el
// borde del turno − 1 (29); en el botón, a r ≤ PARTIDA_BOTON_RADIO − su borde − 1 (16).
static void prueba_rotulos_caben() {
  const double max_circulo = MESA_CENTRO_RADIO - 3 - 0.5;
  const double max_boton = PARTIDA_BOTON_RADIO - 3 - 0.5;
  double peor_c = 0, peor_b = 0;
  for (int n = 1; n <= TURNOS_NUMERO_MAX; n++) {
    const RotuloTurno c = formato_turno_rotulo(n, false);
    const RotuloTurno b = formato_turno_rotulo(n, true);
    const double rc = s_radio(c.texto, c.talla);
    const double rb = s_radio(b.texto, b.talla);
    COMPROBAR(rc > 0 && rc <= max_circulo);
    COMPROBAR(rb > 0 && rb <= max_boton);
    if (rc > peor_c) peor_c = rc;
    if (rb > peor_b) peor_b = rb;
  }
  // Por qué esa regla: "T100" en la 24 no cabe en el círculo, ni cabía "T100" en el botón de
  // r 19 (hasta el paso 68: r ≤ 15,5). Con el de r 25 (paso 69) ya cabe; la regla del botón se
  // queda como estaba (desde T100, "100").
  COMPROBAR(s_radio("T100", 24) > max_circulo);
  COMPROBAR(s_radio("T100", 14) > 19 - 3 - 0.5);
  COMPROBAR(s_radio("T100", 14) <= max_boton);
  std::printf("prueba_turnos: rotulo, en el circulo hasta r %.1f (de %.1f), en el boton hasta "
              "r %.1f (de %.1f)\n",
              peor_c, max_circulo, peor_b, max_boton);
}

// Paso 85.3, la partida de uno: PASAR vuelve al mismo (el 0) y suma una ronda; el reloj del turno
// vuelve a 0 y TURNO ATRÁS lo deshace; si el jugador ha caído, no se pasa.
static void prueba_un_jugador() {
  Turnos t;
  t.empezar(0, 0);
  for (int k = 1; k <= 5; k++) {
    COMPROBAR(t.pasar(1, 0x01, 0) == 0);
    COMPROBAR(t.juega() == 0 && t.numero() == k + 1 && t.turno_ms(0) == 0);
  }
  COMPROBAR(t.puede_deshacer() && t.deshacer(0) && t.numero() == 5 && t.juega() == 0);
  COMPROBAR(t.pasar(1, 0x00, 0) == -1 && t.numero() == 5);   // ha caído: nada
  Turnos sin;
  COMPROBAR(sin.pasar(1, 0x01, 0) == -1);   // sin turno, no se pasa
  COMPROBAR(sin.pasar(0, 0x00, 0) == -1);
}

int main() {
  prueba_un_jugador();
  prueba_empezar();
  prueba_pasar();
  prueba_deshacer();
  prueba_relojes();
  prueba_estado();
  prueba_valido();
  prueba_formatos();
  prueba_rotulos_caben();
  return comprobar_resumen("prueba_turnos");
}
