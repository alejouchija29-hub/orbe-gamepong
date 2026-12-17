// prueba_partida.cpp — Pruebas de app/partida y app/config_partida en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <climits>
#include <cstdio>

#include "app/juego_validar.h"
#include "app/partida.h"

#include "juego_magic.h"
#include "comprobar.h"

// Atajos para que las comprobaciones se lean mejor.
static constexpr ResultadoSuma SIN_CAMBIO = ResultadoSuma::SinCambio;
static constexpr ResultadoSuma CAMBIO = ResultadoSuma::Cambio;
static constexpr ResultadoSuma LETAL = ResultadoSuma::Letal;
static constexpr ResultadoSuma TOPE = ResultadoSuma::Tope;
static constexpr ResultadoSuma META = ResultadoSuma::Meta;
static constexpr Contador VIDAS = {MAGIC_VIDAS};
static constexpr Contador VENENO = {MAGIC_VENENO};

// Daño de comandante que hace el comandante del jugador rival.
static constexpr Contador cmd(int rival) {
  return {MAGIC_COMANDANTE, rival};
}

// Partida de duelo a 20 vidas, como las pruebas de antes: sumar vidas al jugador 0.
struct Duelo {
  Partida p{juego_magic(), config_estandar(juego_magic())};
  int vidas() const { return p.jugador(0).valor(MAGIC_VIDAS); }
  ResultadoSuma sumar_vidas(int delta) { return p.sumar(0, VIDAS, delta); }
  void reiniciar() { p.reiniciar(); }
};

// --- Configuración ---

static void prueba_config() {
  const ConfigPartida cmdr = config_commander(juego_magic());
  COMPROBAR(cmdr.jugadores == 4);
  COMPROBAR(cmdr.ajustes[MAGIC_VIDAS] == 40);
  COMPROBAR(cmdr.ajustes[MAGIC_VENENO]);
  COMPROBAR(cmdr.ajustes[MAGIC_COMANDANTE]);

  const ConfigPartida est = config_estandar(juego_magic());
  COMPROBAR(est.jugadores == 2);
  COMPROBAR(est.ajustes[MAGIC_VIDAS] == 20);
  COMPROBAR(est.ajustes[MAGIC_VENENO]);
  COMPROBAR(!est.ajustes[MAGIC_COMANDANTE]);

  ConfigPartida c = config_de_serie(juego_magic());
  c.jugadores = 1;   // Magic no admite 1 (su mínimo es 2, aunque el firmware sí)
  COMPROBAR(config_normalizada(juego_magic(), c).jugadores == MESA_JUGADORES_MIN);
  c.jugadores = 9;
  COMPROBAR(config_normalizada(juego_magic(), c).jugadores == JUGADORES_MAX);
  c.jugadores = 3;
  COMPROBAR(config_normalizada(juego_magic(), c).jugadores == 3);
  c.ajustes[MAGIC_VIDAS] = 0;
  COMPROBAR(config_normalizada(juego_magic(), c).ajustes[MAGIC_VIDAS] == 1);
  c.ajustes[MAGIC_VIDAS] = -50;
  COMPROBAR(config_normalizada(juego_magic(), c).ajustes[MAGIC_VIDAS] == 1);
  c.ajustes[MAGIC_VIDAS] = 5000;
  COMPROBAR(config_normalizada(juego_magic(), c).ajustes[MAGIC_VIDAS] == VIDAS_MAX);
  c.ajustes[MAGIC_VIDAS] = 30;
  COMPROBAR(config_normalizada(juego_magic(), c).ajustes[MAGIC_VIDAS] == 30);

  // Partida guarda la configuración ya normalizada.
  c.jugadores = 9;
  c.ajustes[MAGIC_VIDAS] = 0;
  Partida p(juego_magic(), c);
  COMPROBAR(p.jugadores() == 4);
  COMPROBAR(p.config().ajustes[MAGIC_VIDAS] == 1);
  COMPROBAR(p.jugador(3).valor(MAGIC_VIDAS) == 1);
}

static void prueba_inicio() {
  Partida p(juego_magic());   // por defecto, Commander
  COMPROBAR(p.jugadores() == 4);
  for (int j = 0; j < 4; j++) {
    COMPROBAR(p.jugador(j).valor(MAGIC_VIDAS) == 40);
    COMPROBAR(p.jugador(j).valor(MAGIC_VENENO) == 0);
    COMPROBAR(!p.jugador(j).ha_perdido());
    for (int r = 0; r < JUGADORES_MAX; r++) COMPROBAR(p.jugador(j).valor(MAGIC_COMANDANTE, r) == 0);
  }
  COMPROBAR(p.valor(1, VIDAS) == 40);
  COMPROBAR(p.valor(1, cmd(0)) == 0);

  Duelo d;
  COMPROBAR(d.vidas() == 20);
}

// Paso 72.6: poner_activables enciende y apaga a mitad de partida. Lo que se enciende ya estaba en
// su inicio; lo que se apaga vuelve a él (restaurar), también el comandante por rival; el resto de
// la config (vidas, jugadores, vista, colores) no cambia.
static void prueba_poner_activables() {
  const DefinicionJuego &def = juego_magic();
  ConfigPartida c = magic_commander();
  c.ajustes[MAGIC_VIDAS] = 30;
  c.disposicion = Disposicion::Lista;
  Partida p(def, c);
  p.sumar(1, {MAGIC_VENENO, -1}, 10);
  p.sumar(0, {MAGIC_COMANDANTE, 2}, 7);
  COMPROBAR(p.jugador(1).ha_perdido() && p.valor(0, {MAGIC_VIDAS, -1}) == 23);
  // Apagar VENENO y COMANDANTE y encender el IMPUESTO y el MONARCA.
  ConfigPartida q = p.config();
  q.ajustes[MAGIC_VENENO] = 0;
  q.ajustes[MAGIC_COMANDANTE] = 0;
  q.ajustes[MAGIC_IMPUESTO] = 1;
  q.marcadores = 0x01;
  q.ajustes[MAGIC_VIDAS] = 99;   // lo que no es activable no se copia
  q.jugadores = 2;
  q.disposicion = Disposicion::Foco;
  p.poner_activables(q);
  COMPROBAR(!p.contador_activo(MAGIC_VENENO) && !p.contador_activo(MAGIC_COMANDANTE));
  COMPROBAR(p.contador_activo(MAGIC_IMPUESTO) && config_marcador_activo(def, p.config(), 0));
  COMPROBAR(p.jugador(1).valor(MAGIC_VENENO) == 0 && !p.jugador(1).ha_perdido());
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 2) == 0);
  COMPROBAR(p.jugador(0).valor(MAGIC_IMPUESTO) == 0);   // empieza en su inicio
  COMPROBAR(p.valor(0, {MAGIC_VIDAS, -1}) == 23);       // las vidas, tal cual (el efecto no se devuelve)
  COMPROBAR(p.jugadores() == 4 && p.config().ajustes[MAGIC_VIDAS] == 30 &&
            p.config().disposicion == Disposicion::Lista);
  // Un sí/no mal (2) en el ajuste se acota a 0 o 1, y un bit de un marcador sin ajuste no entra.
  q = p.config();
  q.ajustes[MAGIC_VENENO] = 5;
  q.marcadores = 0xF0;
  p.poner_activables(q);
  COMPROBAR(p.config().ajustes[MAGIC_VENENO] == 1);
  COMPROBAR(p.config().marcadores == config_normalizada(def, p.config()).marcadores);
  // Y vuelve a poder perder con él.
  p.sumar(2, {MAGIC_VENENO, -1}, 10);
  COMPROBAR(p.jugador(2).ha_perdido());
}

static void prueba_letal() {
  COMPROBAR(!contador_es_letal(magic_contador(MAGIC_VIDAS), 1));
  COMPROBAR(contador_es_letal(magic_contador(MAGIC_VIDAS), 0));
  COMPROBAR(contador_es_letal(magic_contador(MAGIC_VIDAS), -5));
  COMPROBAR(!contador_es_letal(magic_contador(MAGIC_VENENO), 9));
  COMPROBAR(contador_es_letal(magic_contador(MAGIC_VENENO), 10));
  COMPROBAR(!contador_es_letal(magic_contador(MAGIC_COMANDANTE), 20));
  COMPROBAR(contador_es_letal(magic_contador(MAGIC_COMANDANTE), 21));
}

// --- Vidas (las pruebas de siempre, con Letal en vez de Cero) ---

static void prueba_sumar() {
  Duelo p;
  COMPROBAR(p.sumar_vidas(+1) == CAMBIO);
  COMPROBAR(p.vidas() == 21);
  COMPROBAR(p.sumar_vidas(0) == SIN_CAMBIO);
  COMPROBAR(p.vidas() == 21);
  COMPROBAR(p.sumar_vidas(-2) == CAMBIO);
  COMPROBAR(p.vidas() == 19);
}

static void prueba_saturar() {
  Duelo p;
  COMPROBAR(p.sumar_vidas(+5000) == TOPE);
  COMPROBAR(p.vidas() == VIDAS_MAX);
  COMPROBAR(p.vidas() == 999);
  COMPROBAR(p.sumar_vidas(+1) == TOPE);   // ya está en el máximo: no cambia, pero sigue empujando
  COMPROBAR(p.vidas() == 999);

  COMPROBAR(p.sumar_vidas(-5000) == TOPE);
  COMPROBAR(p.vidas() == VIDAS_MIN);
  COMPROBAR(p.vidas() == -99);
  COMPROBAR(p.sumar_vidas(-1) == TOPE);
  COMPROBAR(p.vidas() == -99);
}

static void prueba_tope_arriba() {
  Duelo p;
  COMPROBAR(p.sumar_vidas(+978) == CAMBIO);
  COMPROBAR(p.vidas() == 998);
  COMPROBAR(p.sumar_vidas(+1) == TOPE);    // llega al tope
  COMPROBAR(p.vidas() == 999);
  COMPROBAR(p.sumar_vidas(+1) == TOPE);    // sigue empujando: sin cambio
  COMPROBAR(p.vidas() == 999);
  COMPROBAR(p.sumar_vidas(0) == SIN_CAMBIO);   // en el tope, sin girar: nada
  COMPROBAR(p.sumar_vidas(-1) == CAMBIO);  // se aleja del tope
  COMPROBAR(p.vidas() == 998);
}

static void prueba_tope_abajo() {
  Duelo p;
  COMPROBAR(p.sumar_vidas(-20) == LETAL);  // 20 → 0
  COMPROBAR(p.sumar_vidas(-98) == CAMBIO); // 0 → -98 (ya estaba en 0)
  COMPROBAR(p.vidas() == -98);
  COMPROBAR(p.sumar_vidas(-1) == TOPE);
  COMPROBAR(p.vidas() == -99);
  COMPROBAR(p.sumar_vidas(-1) == TOPE);
  COMPROBAR(p.vidas() == -99);
  COMPROBAR(p.sumar_vidas(0) == SIN_CAMBIO);
  COMPROBAR(p.sumar_vidas(+1) == CAMBIO);
  COMPROBAR(p.vidas() == -98);
}

static void prueba_cero() {
  Duelo p;
  p.sumar_vidas(-19);                      // 20 → 1
  COMPROBAR(p.vidas() == 1);
  COMPROBAR(p.sumar_vidas(-1) == LETAL);   // 1 → 0
  COMPROBAR(p.vidas() == 0);
  COMPROBAR(p.p.jugador(0).ha_perdido());

  p.reiniciar();
  p.sumar_vidas(-18);                      // 20 → 2
  COMPROBAR(p.sumar_vidas(-3) == LETAL);   // 2 → -1: salta el 0, pero cuenta
  COMPROBAR(p.vidas() == -1);

  p.reiniciar();
  p.sumar_vidas(-20);                      // 20 → 0
  COMPROBAR(p.sumar_vidas(-1) == CAMBIO);  // 0 → -1: ya estaba en 0 o menos
  COMPROBAR(p.vidas() == -1);
  COMPROBAR(p.sumar_vidas(+2) == CAMBIO);  // -1 → 1: subir no es Letal
  COMPROBAR(p.vidas() == 1);
  COMPROBAR(!p.p.jugador(0).ha_perdido());
  COMPROBAR(p.sumar_vidas(-5000) == TOPE); // 1 → -99: Tope gana a Letal
  COMPROBAR(p.vidas() == -99);
}

static void prueba_sin_desbordar() {
  Duelo p;
  COMPROBAR(p.sumar_vidas(INT_MAX) == TOPE);
  COMPROBAR(p.vidas() == 999);
  COMPROBAR(p.sumar_vidas(INT_MAX) == TOPE);
  COMPROBAR(p.vidas() == 999);
  COMPROBAR(p.sumar_vidas(INT_MIN) == TOPE);
  COMPROBAR(p.vidas() == -99);
  COMPROBAR(p.sumar_vidas(INT_MIN) == TOPE);
  COMPROBAR(p.vidas() == -99);

  Partida c(juego_magic());
  COMPROBAR(c.sumar(0, VENENO, INT_MAX) == TOPE);
  COMPROBAR(c.jugador(0).valor(MAGIC_VENENO) == VENENO_MAX);
  COMPROBAR(c.sumar(0, VENENO, INT_MIN) == TOPE);
  COMPROBAR(c.jugador(0).valor(MAGIC_VENENO) == VENENO_MIN);
  COMPROBAR(c.sumar(0, cmd(1), INT_MAX) == TOPE);
  COMPROBAR(c.jugador(0).valor(MAGIC_COMANDANTE, 1) == COMANDANTE_MAX);
  COMPROBAR(c.sumar(0, cmd(1), INT_MIN) == TOPE);
  COMPROBAR(c.jugador(0).valor(MAGIC_COMANDANTE, 1) == COMANDANTE_MIN);
}

// --- Veneno ---

static void prueba_veneno() {
  Partida p(juego_magic());
  COMPROBAR(p.sumar(0, VENENO, -1) == TOPE);   // en 0 y bajando: no hay veneno negativo
  COMPROBAR(p.jugador(0).valor(MAGIC_VENENO) == 0);
  COMPROBAR(p.sumar(0, VENENO, +9) == CAMBIO);
  COMPROBAR(p.jugador(0).valor(MAGIC_VENENO) == 9);
  COMPROBAR(!p.jugador(0).ha_perdido());
  COMPROBAR(p.sumar(0, VENENO, +1) == LETAL);  // 9 → 10
  COMPROBAR(p.jugador(0).ha_perdido());
  COMPROBAR(p.jugador(0).valor(MAGIC_VIDAS) == 40);       // el veneno no toca las vidas
  COMPROBAR(p.sumar(0, VENENO, +1) == CAMBIO); // 10 → 11: ya era letal
  COMPROBAR(p.valor(0, VENENO) == 11);
  COMPROBAR(p.sumar(0, VENENO, -3) == CAMBIO); // 11 → 8: deja de ser letal
  COMPROBAR(!p.jugador(0).ha_perdido());
  COMPROBAR(p.sumar(0, VENENO, +5) == LETAL);  // 8 → 13: se salta el 10, pero cuenta
  COMPROBAR(p.sumar(0, VENENO, +200) == TOPE);
  COMPROBAR(p.jugador(0).valor(MAGIC_VENENO) == 99);
  COMPROBAR(p.sumar(0, VENENO, +1) == TOPE);
  COMPROBAR(p.jugador(0).valor(MAGIC_VENENO) == 99);
  COMPROBAR(p.sumar(0, VENENO, -99) == TOPE);  // 99 → 0: llega al mínimo
  COMPROBAR(p.jugador(0).valor(MAGIC_VENENO) == 0);
  COMPROBAR(p.sumar(0, VENENO, 0) == SIN_CAMBIO);
}

// --- Comandante ---

static void prueba_comandante() {
  Partida p(juego_magic());
  COMPROBAR(p.sumar(0, cmd(1), -1) == TOPE);   // en 0 y bajando
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 1) == 0);
  COMPROBAR(p.sumar(0, cmd(1), +20) == CAMBIO);
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 1) == 20);
  COMPROBAR(!p.jugador(0).ha_perdido());
  COMPROBAR(p.sumar(0, cmd(1), +1) == LETAL);  // 20 → 21
  COMPROBAR(p.jugador(0).ha_perdido());
  COMPROBAR(p.sumar(0, cmd(1), +1) == CAMBIO); // 21 → 22: ya era letal
  COMPROBAR(p.valor(0, cmd(1)) == 22);

  // Cada comandante rival cuenta por separado: 20 + 20 de dos rivales no llega a 21
  // de ninguno, aunque las 40 vidas sí se acaban (el daño también resta vidas).
  COMPROBAR(p.sumar(2, cmd(1), +20) == CAMBIO);
  COMPROBAR(p.sumar(2, cmd(3), +20) == LETAL);   // letal por las vidas: 40 → 0
  COMPROBAR(p.jugador(2).valor(MAGIC_COMANDANTE, 1) == 20);
  COMPROBAR(p.jugador(2).valor(MAGIC_COMANDANTE, 3) == 20);
  COMPROBAR(p.jugador(2).valor(MAGIC_COMANDANTE, 0) == 0);
  COMPROBAR(!contador_es_letal(magic_contador(MAGIC_COMANDANTE),
                               p.jugador(2).valor(MAGIC_COMANDANTE, 1)));
  COMPROBAR(p.jugador(2).valor(MAGIC_VIDAS) == 0);
  COMPROBAR(p.jugador(2).ha_perdido());

  COMPROBAR(p.sumar(0, cmd(1), +500) == TOPE);
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 1) == COMANDANTE_MAX);
}

static void prueba_no_validos() {
  Partida p(juego_magic());
  // El propio comandante no cuenta; rivales y jugadores fuera de rango, tampoco.
  COMPROBAR(p.sumar(0, cmd(0), +1) == SIN_CAMBIO);
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 0) == 0);
  COMPROBAR(p.sumar(0, cmd(-1), +1) == SIN_CAMBIO);
  COMPROBAR(p.sumar(0, cmd(4), +1) == SIN_CAMBIO);
  COMPROBAR(p.sumar(0, {MAGIC_COMANDANTE}, +1) == SIN_CAMBIO);   // rival por defecto: -1
  COMPROBAR(p.sumar(-1, VIDAS, +1) == SIN_CAMBIO);
  COMPROBAR(p.sumar(4, VIDAS, +1) == SIN_CAMBIO);
  COMPROBAR(p.valor(4, VIDAS) == 0);
  COMPROBAR(p.valor(0, cmd(0)) == 0);
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, -1) == 0);
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, JUGADORES_MAX) == 0);

  // Con 3 jugadores, el jugador 3 no existe ni como objetivo ni como rival.
  ConfigPartida c = config_commander(juego_magic());
  c.jugadores = 3;
  Partida tres(juego_magic(), c);
  COMPROBAR(tres.sumar(3, VIDAS, -1) == SIN_CAMBIO);
  COMPROBAR(tres.sumar(0, cmd(3), +1) == SIN_CAMBIO);
  COMPROBAR(tres.sumar(0, cmd(2), +1) == CAMBIO);
  COMPROBAR(tres.jugador(0).valor(MAGIC_VIDAS) == 39);   // solo el comandante válido resta vidas
  for (int j = 1; j < 3; j++) COMPROBAR(tres.jugador(j).valor(MAGIC_VIDAS) == 40);
}

static void prueba_desactivados() {
  Partida p(juego_magic(), config_estandar(juego_magic()));   // sin comandante
  COMPROBAR(p.sumar(0, cmd(1), +5) == SIN_CAMBIO);
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 1) == 0);
  COMPROBAR(p.jugador(0).valor(MAGIC_VIDAS) == 20);
  COMPROBAR(p.valor(0, cmd(1)) == 0);

  ConfigPartida c = config_commander(juego_magic());
  c.ajustes[MAGIC_VENENO] = false;
  Partida sin_veneno(juego_magic(), c);
  COMPROBAR(sin_veneno.sumar(0, VENENO, +5) == SIN_CAMBIO);
  COMPROBAR(sin_veneno.jugador(0).valor(MAGIC_VENENO) == 0);
  COMPROBAR(sin_veneno.sumar(0, VIDAS, -1) == CAMBIO);   // las vidas siempre están
}

// --- Comandante ligado a las vidas ---

static void prueba_comandante_vidas() {
  Partida p(juego_magic());
  COMPROBAR(p.sumar(0, cmd(1), +21) == LETAL);   // 40 → 19 vidas, comandante letal
  COMPROBAR(p.jugador(0).valor(MAGIC_VIDAS) == 19);
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 1) == 21);

  // Desde 20 vidas: el comandante y las vidas cruzan a la vez.
  Partida q(juego_magic());
  q.sumar(0, VIDAS, -20);
  COMPROBAR(q.sumar(0, cmd(1), +21) == LETAL);
  COMPROBAR(q.jugador(0).valor(MAGIC_VIDAS) == -1);

  // Solo las vidas cruzan: también es Letal.
  Partida r(juego_magic());
  r.sumar(0, VIDAS, -35);                         // 40 → 5
  COMPROBAR(r.sumar(0, cmd(2), +6) == LETAL);     // 5 → -1, comandante 6
  COMPROBAR(r.jugador(0).valor(MAGIC_VIDAS) == -1);

  // Bajar el comandante devuelve las vidas.
  Partida b(juego_magic());
  COMPROBAR(b.sumar(0, cmd(1), +8) == CAMBIO);
  COMPROBAR(b.jugador(0).valor(MAGIC_VIDAS) == 32);
  COMPROBAR(b.sumar(0, cmd(1), -5) == CAMBIO);
  COMPROBAR(b.jugador(0).valor(MAGIC_COMANDANTE, 1) == 3);
  COMPROBAR(b.jugador(0).valor(MAGIC_VIDAS) == 37);

  // En 0 y bajando: Tope y las vidas no se tocan.
  Partida c(juego_magic());
  COMPROBAR(c.sumar(0, cmd(1), -1) == TOPE);
  COMPROBAR(c.jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(c.jugador(0).valor(MAGIC_COMANDANTE, 1) == 0);

  // Bajar de 3 a 0 con -10: solo se devuelven las 3 que había (lo real, saturado).
  COMPROBAR(c.sumar(0, cmd(1), +3) == CAMBIO);
  COMPROBAR(c.sumar(0, cmd(1), -10) == TOPE);
  COMPROBAR(c.jugador(0).valor(MAGIC_VIDAS) == 40);

  // Al tope del comandante (99) solo se resta lo que ha subido de verdad.
  Partida t(juego_magic());
  COMPROBAR(t.sumar(0, cmd(1), +500) == TOPE);    // Tope gana a Letal
  COMPROBAR(t.jugador(0).valor(MAGIC_COMANDANTE, 1) == 99);
  COMPROBAR(t.jugador(0).valor(MAGIC_VIDAS) == 40 - 99);
  COMPROBAR(t.sumar(0, cmd(1), +1) == TOPE);      // sigue empujando: nada cambia
  COMPROBAR(t.jugador(0).valor(MAGIC_VIDAS) == -59);

  // Asimetría: si las vidas saturan en VIDAS_MIN, al bajar el comandante se
  // devuelve todo lo que bajó el comandante, no lo que bajaron las vidas.
  Partida a(juego_magic());
  a.sumar(0, VIDAS, -5000);                        // vidas en -99
  COMPROBAR(a.sumar(0, cmd(1), +5) == CAMBIO);     // el comandante cambia; las vidas, no
  COMPROBAR(a.jugador(0).valor(MAGIC_VIDAS) == VIDAS_MIN);
  COMPROBAR(a.sumar(0, cmd(1), -5) == TOPE);       // comandante a 0 (su mínimo)
  COMPROBAR(a.jugador(0).valor(MAGIC_VIDAS) == VIDAS_MIN + 5);

  // Sin comandante en la configuración, nada cambia.
  Partida e(juego_magic(), config_estandar(juego_magic()));
  COMPROBAR(e.sumar(0, cmd(1), +21) == SIN_CAMBIO);
  COMPROBAR(e.jugador(0).valor(MAGIC_VIDAS) == 20);
  COMPROBAR(e.jugador(0).valor(MAGIC_COMANDANTE, 1) == 0);
}

// --- Varios jugadores y reinicio ---

static void prueba_independientes() {
  Partida p(juego_magic());
  COMPROBAR(p.sumar(1, VIDAS, -7) == CAMBIO);
  COMPROBAR(p.sumar(2, VENENO, +3) == CAMBIO);
  COMPROBAR(p.sumar(3, cmd(0), +4) == CAMBIO);
  COMPROBAR(p.jugador(0).valor(MAGIC_VIDAS) == 40);
  COMPROBAR(p.jugador(1).valor(MAGIC_VIDAS) == 33);
  COMPROBAR(p.jugador(1).valor(MAGIC_VENENO) == 0);
  COMPROBAR(p.jugador(2).valor(MAGIC_VENENO) == 3);
  COMPROBAR(p.jugador(0).valor(MAGIC_VENENO) == 0);
  COMPROBAR(p.jugador(3).valor(MAGIC_COMANDANTE, 0) == 4);
  COMPROBAR(p.jugador(3).valor(MAGIC_VIDAS) == 36);        // el comandante también resta vidas
  COMPROBAR(p.jugador(0).valor(MAGIC_COMANDANTE, 3) == 0);   // no es simétrico
  COMPROBAR(p.valor(1, VIDAS) == 33);
  COMPROBAR(p.valor(2, VENENO) == 3);
  COMPROBAR(p.valor(3, cmd(0)) == 4);
}

static void prueba_reiniciar() {
  Duelo d;
  d.sumar_vidas(+37);
  d.reiniciar();
  COMPROBAR(d.vidas() == 20);

  Partida p(juego_magic());
  p.sumar(0, VIDAS, -50);
  p.sumar(1, VENENO, +12);
  p.sumar(2, cmd(3), +25);
  p.sumar(3, cmd(1), +3);
  p.reiniciar();
  for (int j = 0; j < 4; j++) {
    COMPROBAR(p.jugador(j).valor(MAGIC_VIDAS) == p.config().ajustes[MAGIC_VIDAS]);
    COMPROBAR(p.jugador(j).valor(MAGIC_VENENO) == 0);
    COMPROBAR(!p.jugador(j).ha_perdido());
    for (int r = 0; r < JUGADORES_MAX; r++) COMPROBAR(p.jugador(j).valor(MAGIC_COMANDANTE, r) == 0);
  }
}

static void prueba_estado_restaurar() {
  // estado() da una foto de todos los contadores.
  Partida p(juego_magic());
  p.sumar(0, VIDAS, -50);
  p.sumar(1, VENENO, +4);
  p.sumar(2, cmd(3), +6);
  const EstadoJugador e2 = p.jugador(2).estado();
  COMPROBAR(e2.valores[MAGIC_VIDAS][0] == 34);
  COMPROBAR(e2.valores[MAGIC_VENENO][0] == 0);
  COMPROBAR(e2.valores[MAGIC_COMANDANTE][3] == 6);
  COMPROBAR(e2.valores[MAGIC_COMANDANTE][2] == 0);   // la casilla propia
  COMPROBAR(p.jugador(0).estado().valores[MAGIC_VIDAS][0] == -10);
  COMPROBAR(p.jugador(1).estado().valores[MAGIC_VENENO][0] == 4);

  // Jugador::restaurar pone los valores y acota los que se salen.
  Jugador j;
  j.reiniciar(juego_magic(), {});   // con la definición de Magic y todo a 0
  EstadoJugador e;
  e.valores[MAGIC_VIDAS][0] = -7;
  e.valores[MAGIC_VENENO][0] = 9;
  e.valores[MAGIC_COMANDANTE][1] = 20;
  j.restaurar(e);
  COMPROBAR(j.valor(MAGIC_VIDAS) == -7);
  COMPROBAR(j.valor(MAGIC_VENENO) == 9);
  COMPROBAR(j.valor(MAGIC_COMANDANTE, 1) == 20);
  COMPROBAR(j.valor(MAGIC_COMANDANTE, 0) == 0);
  COMPROBAR(j.estado().valores[MAGIC_COMANDANTE][1] == 20);
  e.valores[MAGIC_VIDAS][0] = -500;
  e.valores[MAGIC_VENENO][0] = -3;
  e.valores[MAGIC_COMANDANTE][0] = 500;
  e.valores[MAGIC_COMANDANTE][1] = -1;
  j.restaurar(e);
  COMPROBAR(j.valor(MAGIC_VIDAS) == VIDAS_MIN);
  COMPROBAR(j.valor(MAGIC_VENENO) == VENENO_MIN);
  COMPROBAR(j.valor(MAGIC_COMANDANTE, 0) == COMANDANTE_MAX);
  COMPROBAR(j.valor(MAGIC_COMANDANTE, 1) == COMANDANTE_MIN);
  e.valores[MAGIC_VIDAS][0] = 5000;
  e.valores[MAGIC_VENENO][0] = 500;
  j.restaurar(e);
  COMPROBAR(j.valor(MAGIC_VIDAS) == VIDAS_MAX);
  COMPROBAR(j.valor(MAGIC_VENENO) == VENENO_MAX);
  COMPROBAR(j.ha_perdido());   // comandante 99 ya es letal

  // Partida::restaurar: jugador válido, y a 0 lo que la partida no usa.
  Partida q(juego_magic());   // Commander a 4
  EstadoJugador t;
  t.valores[MAGIC_VIDAS][0] = 12;
  t.valores[MAGIC_VENENO][0] = 3;
  t.valores[MAGIC_COMANDANTE][0] = 5;
  t.valores[MAGIC_COMANDANTE][1] = 30;   // la casilla propia del jugador 1
  t.valores[MAGIC_COMANDANTE][3] = 8;
  COMPROBAR(q.restaurar(1, t));
  COMPROBAR(q.valor(1, VIDAS) == 12);
  COMPROBAR(q.valor(1, VENENO) == 3);
  COMPROBAR(q.valor(1, cmd(0)) == 5);
  COMPROBAR(q.valor(1, cmd(3)) == 8);
  COMPROBAR(q.jugador(1).valor(MAGIC_COMANDANTE, 1) == 0);   // la propia no se restaura
  COMPROBAR(!q.jugador(1).ha_perdido());        // si no, 30 la haría perder sin verse
  COMPROBAR(q.jugador(0).valor(MAGIC_VIDAS) == 40);        // los demás no cambian
  COMPROBAR(!q.restaurar(-1, t));
  COMPROBAR(!q.restaurar(4, t));

  // Duelo estándar: sin comandante, y los rivales 2 y 3 no juegan.
  Partida d(juego_magic(), config_estandar(juego_magic()));
  t.valores[MAGIC_COMANDANTE][1] = 0;
  t.valores[MAGIC_COMANDANTE][2] = 7;
  COMPROBAR(d.restaurar(0, t));
  COMPROBAR(d.valor(0, VIDAS) == 12);
  COMPROBAR(d.valor(0, VENENO) == 3);
  for (int r = 0; r < JUGADORES_MAX; r++) COMPROBAR(d.jugador(0).valor(MAGIC_COMANDANTE, r) == 0);
  COMPROBAR(!d.restaurar(2, t));   // en un duelo solo hay jugadores 0 y 1

  // Sin veneno, el veneno se queda a 0; con comandante solo a 3, el rival 3 no cuenta.
  ConfigPartida c = config_commander(juego_magic());
  c.jugadores = 3;
  c.ajustes[MAGIC_VENENO] = false;
  Partida s(juego_magic(), c);
  t.valores[MAGIC_COMANDANTE][2] = 4;
  COMPROBAR(s.restaurar(0, t));
  COMPROBAR(s.jugador(0).valor(MAGIC_VENENO) == 0);
  COMPROBAR(s.jugador(0).valor(MAGIC_COMANDANTE, 2) == 4);
  COMPROBAR(s.jugador(0).valor(MAGIC_COMANDANTE, 3) == 0);
}

// Los ajustes de la pantalla FORMATO (config_sumar).
static void prueba_config_sumar() {
  constexpr ResultadoAjuste A_SIN = ResultadoAjuste::SinCambio;
  constexpr ResultadoAjuste A_CAMBIO = ResultadoAjuste::Cambio;
  constexpr ResultadoAjuste A_TOPE = ResultadoAjuste::Tope;
  constexpr FilaFormato JUGADORES = FilaMagic::Jugadores;
  constexpr FilaFormato AJ_VIDAS = FilaMagic::Vidas;
  constexpr FilaFormato AJ_VENENO = FilaMagic::Veneno;
  constexpr FilaFormato AJ_CMD = FilaMagic::Comandante;
  constexpr FilaFormato AJ_VISTA = FilaMagic::Vista;

  // Jugadores: de 1 en 1 entre MESA_JUGADORES_MIN y JUGADORES_MAX.
  ConfigPartida c = config_commander(juego_magic());
  COMPROBAR(config_sumar(juego_magic(), c, JUGADORES, 0) == A_SIN);
  COMPROBAR(c.jugadores == 4);
  COMPROBAR(config_sumar(juego_magic(), c, JUGADORES, 1) == A_TOPE);   // ya en el máximo
  COMPROBAR(c.jugadores == 4);
  COMPROBAR(config_sumar(juego_magic(), c, JUGADORES, -1) == A_CAMBIO);
  COMPROBAR(c.jugadores == 3);
  COMPROBAR(config_sumar(juego_magic(), c, JUGADORES, -5) == A_TOPE);  // se mueve hasta el mínimo
  COMPROBAR(c.jugadores == MESA_JUGADORES_MIN);
  COMPROBAR(config_sumar(juego_magic(), c, JUGADORES, -1) == A_TOPE);
  COMPROBAR(c.jugadores == MESA_JUGADORES_MIN);
  COMPROBAR(config_sumar(juego_magic(), c, JUGADORES, 2) == A_CAMBIO);
  COMPROBAR(c.jugadores == 4);

  // Vidas: de 1 en 1 entre 1 y VIDAS_MAX.
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, 1) == A_CAMBIO);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == 41);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, -21) == A_CAMBIO);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == 20);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, -19) == A_CAMBIO);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == 1);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, -1) == A_TOPE);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == 1);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, VIDAS_MAX - 1) == A_CAMBIO);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == VIDAS_MAX);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, 1) == A_TOPE);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == VIDAS_MAX);
  // Pasos enormes no desbordan: se queda en el límite.
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, INT_MIN) == A_TOPE);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == 1);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VIDAS, INT_MAX) == A_TOPE);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == VIDAS_MAX);
  COMPROBAR(config_sumar(juego_magic(), c, JUGADORES, INT_MIN) == A_TOPE);
  COMPROBAR(c.jugadores == MESA_JUGADORES_MIN);

  // Veneno y comandante: + pone SÍ, − pone NO; si ya estaba, Tope.
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VENENO, 0) == A_SIN);
  COMPROBAR(c.ajustes[MAGIC_VENENO]);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VENENO, 1) == A_TOPE);
  COMPROBAR(c.ajustes[MAGIC_VENENO]);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VENENO, -3) == A_CAMBIO);   // da igual cuántos pasos
  COMPROBAR(!c.ajustes[MAGIC_VENENO]);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VENENO, -1) == A_TOPE);
  COMPROBAR(!c.ajustes[MAGIC_VENENO]);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VENENO, 1) == A_CAMBIO);
  COMPROBAR(c.ajustes[MAGIC_VENENO]);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_CMD, INT_MIN) == A_CAMBIO);
  COMPROBAR(!c.ajustes[MAGIC_COMANDANTE]);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_CMD, INT_MAX) == A_CAMBIO);
  COMPROBAR(c.ajustes[MAGIC_COMANDANTE]);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_CMD, 2) == A_TOPE);
  // Cada ajuste toca solo lo suyo.
  COMPROBAR(c.ajustes[MAGIC_VENENO]);
  COMPROBAR(c.jugadores == MESA_JUGADORES_MIN);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == VIDAS_MAX);

  // Vista: de 1 en 1 por las disposiciones, con tope (no da la vuelta).
  COMPROBAR(DISPOSICIONES == 7);
  COMPROBAR(config_filas(juego_magic()) == 5);   // con TURNOS (59), sin COLORES (62), con MODO (65)
  COMPROBAR(c.disposicion == Disposicion::Frente);   // la de serie
  COMPROBAR(config_de_serie(juego_magic()).disposicion == Disposicion::Frente);
  COMPROBAR(config_estandar(juego_magic()).disposicion == Disposicion::Frente);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, 0) == A_SIN);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, -1) == A_TOPE);   // ya en la primera
  COMPROBAR(c.disposicion == Disposicion::Frente);
  // Con 4 jugadores (DOS Y DOS solo se ofrece con 4, paso 72.2) y sin UNO (reservado, 72.3):
  // FRENTE, LISTA, FOCO, MESA y DOS Y DOS.
  c.jugadores = 4;
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, 1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Lista);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, 1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Foco);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, 1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Alrededor);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, 1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::DosYDos);   // la última (paso 51)
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA,
                         1) == A_TOPE);    // ya en la última: no vuelve a Frente
  COMPROBAR(c.disposicion == Disposicion::DosYDos);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, -1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Alrededor);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, -1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Foco);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, -1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Lista);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, -5) == A_TOPE);   // se mueve hasta la primera
  COMPROBAR(c.disposicion == Disposicion::Frente);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, INT_MAX) == A_TOPE);
  COMPROBAR(c.disposicion == Disposicion::DosYDos);
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, INT_MIN) == A_TOPE);
  COMPROBAR(c.disposicion == Disposicion::Frente);
  // Con 3 jugadores la rueda no llega a DOS Y DOS (con 2 y 3 se ve como MESA).
  c.jugadores = 3;
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, INT_MAX) == A_TOPE);
  COMPROBAR(c.disposicion == Disposicion::Alrededor);
  // Con DOS Y DOS puesto, bajar de 4 lo deja en MESA y no vuelve solo (paso 72.2, pregunta 8).
  c.jugadores = 4;
  c.disposicion = Disposicion::DosYDos;
  const FilaFormato fila_jugadores = JUGADORES;
  COMPROBAR(config_sumar(juego_magic(), c, fila_jugadores, -1) == A_CAMBIO);
  COMPROBAR(c.jugadores == 3 && c.disposicion == Disposicion::Alrededor);
  COMPROBAR(config_sumar(juego_magic(), c, fila_jugadores, 1) == A_CAMBIO);
  COMPROBAR(c.jugadores == 4 && c.disposicion == Disposicion::Alrededor);
  // Poner ESTÁNDAR (2 jugadores) también.
  ConfigPartida con_modo = c;
  con_modo.disposicion = Disposicion::DosYDos;
  config_poner_modo(juego_magic(), con_modo, juego_preset(juego_magic(), "standard"));
  COMPROBAR(con_modo.jugadores == 2 && con_modo.disposicion == Disposicion::Alrededor);
  // Una guardada con DOS Y DOS y 3 jugadores se ve igual y la rueda parte de MESA.
  c.jugadores = 3;
  c.disposicion = Disposicion::DosYDos;
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, -1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Foco);
  // UNO, reservado (paso 72.3): config_sin_uno lo pasa a FOCO; la rueda desde él parte de FOCO.
  c.disposicion = Disposicion::Uno;
  COMPROBAR(config_sumar(juego_magic(), c, AJ_VISTA, 1) == A_CAMBIO);
  COMPROBAR(c.disposicion == Disposicion::Alrededor);
  c.disposicion = Disposicion::Uno;
  COMPROBAR(config_sin_uno(c) && c.disposicion == Disposicion::Foco);
  COMPROBAR(!config_sin_uno(c) && c.disposicion == Disposicion::Foco);
  c.jugadores = MESA_JUGADORES_MIN;
  c.disposicion = Disposicion::Frente;
  // Y no toca lo demás.
  COMPROBAR(c.ajustes[MAGIC_VENENO] && c.ajustes[MAGIC_COMANDANTE]);
  COMPROBAR(c.jugadores == MESA_JUGADORES_MIN);
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == VIDAS_MAX);

  // JUGADORES (paso 62; antes, COLORES): su página lleva a otra pantalla; config_sumar no
  // cambia nada.
  {
    ConfigPartida antes = c;
    COMPROBAR(config_sumar(juego_magic(), c, FilaMagic::GrupoJugadores, 1) == A_SIN);
    COMPROBAR(config_sumar(juego_magic(), c, FilaMagic::GrupoJugadores, -3) == A_SIN);
    COMPROBAR(config_sumar(juego_magic(), c, FilaMagic::GrupoJugadores, 0) == A_SIN);
    COMPROBAR(c == antes);
  }

  // Una disposición desconocida (de un firmware más nuevo) se acota al normalizar a la última (SOLO,
  // paso 85.2), que con 4 jugadores no vale y pasa a MESA (paso 85.1).
  ConfigPartida rara = config_de_serie(juego_magic());
  rara.disposicion = static_cast<Disposicion>(200);
  COMPROBAR(config_normalizada(juego_magic(), rara).disposicion == Disposicion::Alrededor);
  COMPROBAR(config_sumar(juego_magic(), rara, AJ_VISTA, -1) == A_CAMBIO);
  COMPROBAR(rara.disposicion == Disposicion::Foco);

  // Una config fuera de rango se normaliza antes de cambiarla.
  ConfigPartida mala = config_de_serie(juego_magic());
  mala.jugadores = 9;
  mala.ajustes[MAGIC_VIDAS] = -5;
  COMPROBAR(config_sumar(juego_magic(), mala, JUGADORES, -1) == A_CAMBIO);
  COMPROBAR(mala.jugadores == JUGADORES_MAX - 1);
  COMPROBAR(mala.ajustes[MAGIC_VIDAS] == 1);

  // Comparar configuraciones (lo usa el gestor para saber si guardarla).
  COMPROBAR(config_commander(juego_magic()) == config_commander(juego_magic()));
  COMPROBAR(!(config_commander(juego_magic()) == config_estandar(juego_magic())));
  ConfigPartida d = config_commander(juego_magic());
  d.ajustes[MAGIC_VENENO] = false;
  COMPROBAR(!(d == config_commander(juego_magic())));
  ConfigPartida v = config_commander(juego_magic());
  v.disposicion = Disposicion::Uno;
  COMPROBAR(!(v == config_commander(juego_magic())));   // la vista también cuenta
}

// Los colores de los jugadores (paso 32): siempre distintos, la rueda da la vuelta a la
// paleta saltando los de los otros activos y cambia el suyo con uno que no juega.
static bool s_colores_son(const ConfigPartida &c, int a, int b, int x, int y) {
  return c.colores[0] == a && c.colores[1] == b && c.colores[2] == x && c.colores[3] == y;
}

static void prueba_config_colores() {
  constexpr ResultadoAjuste A_SIN = ResultadoAjuste::SinCambio;
  constexpr ResultadoAjuste A_CAMBIO = ResultadoAjuste::Cambio;

  // De serie, J1..J4 = 0..3, y entran en la comparación.
  ConfigPartida c = config_de_serie(juego_magic());
  COMPROBAR(s_colores_son(c, 0, 1, 2, 3));
  COMPROBAR(s_colores_son(config_estandar(juego_magic()), 0, 1, 2, 3));
  ConfigPartida otra = config_de_serie(juego_magic());
  otra.colores[2] = 7;
  COMPROBAR(!(otra == c));

  // Con 4 activos, J1 (0) salta 1, 2 y 3 (los de los demás) y va al 4.
  COMPROBAR(config_color_sumar(c, 0, 0) == A_SIN);
  COMPROBAR(config_color_sumar(c, 0, 1) == A_CAMBIO);
  COMPROBAR(s_colores_son(c, 4, 1, 2, 3));
  // Hasta el 7 y da la vuelta: el siguiente libre tras el 7 es el 0.
  COMPROBAR(config_color_sumar(c, 0, 3) == A_CAMBIO);
  COMPROBAR(s_colores_son(c, 7, 1, 2, 3));
  COMPROBAR(config_color_sumar(c, 0, 1) == A_CAMBIO);
  COMPROBAR(s_colores_son(c, 0, 1, 2, 3));
  // Hacia atrás: J1 del 0 al 7; y J3, desde el 2, salta el 1 (de J2) y va al 0, que
  // J1 ha dejado libre; otro paso atrás salta el 7 (de J1) y va al 6.
  COMPROBAR(config_color_sumar(c, 0, -1) == A_CAMBIO);
  COMPROBAR(s_colores_son(c, 7, 1, 2, 3));
  COMPROBAR(config_color_sumar(c, 2, -1) == A_CAMBIO);
  COMPROBAR(s_colores_son(c, 7, 1, 0, 3));
  COMPROBAR(config_color_sumar(c, 2, -1) == A_CAMBIO);
  COMPROBAR(s_colores_son(c, 7, 1, 6, 3));
  // Una vuelta entera (5 elegibles con 4 activos) deja el mismo; con pasos enormes no se
  // cuelga y acaba en el mismo sitio que con su resto.
  COMPROBAR(config_color_sumar(c, 1, 5) == A_CAMBIO);
  COMPROBAR(s_colores_son(c, 7, 1, 6, 3));
  ConfigPartida e1 = c, e2 = c;
  COMPROBAR(config_color_sumar(e1, 3, INT_MAX) == A_CAMBIO);
  config_color_sumar(e2, 3, INT_MAX % 5);
  COMPROBAR(e1 == e2);
  COMPROBAR(config_color_sumar(e1, 3, INT_MIN) == A_CAMBIO);
  COMPROBAR(e1.colores[3] < CONFIG_COLORES);
  COMPROBAR(e1 == config_normalizada(juego_magic(), e1));   // siguen siendo distintos

  // Con 2 activos, J1 no salta los de J3 y J4: cae en el de J3 y se los cambian.
  ConfigPartida d = config_de_serie(juego_magic());
  d.jugadores = 2;
  COMPROBAR(config_color_sumar(d, 0, 2) == A_CAMBIO);   // 0 → (1 es de J2) 2 → 3
  COMPROBAR(s_colores_son(d, 3, 1, 2, 0));               // J4 se queda el 0
  COMPROBAR(config_color_sumar(d, 0, -1) == A_CAMBIO);  // 3 → 2, el de J3
  COMPROBAR(s_colores_son(d, 2, 1, 3, 0));

  // Paso 75 (colors.set): poner un color; si lo lleva otro (juegue o no), se intercambian.
  ConfigPartida cp = config_de_serie(juego_magic());
  COMPROBAR(config_color_poner(cp, 0, 5) && s_colores_son(cp, 5, 1, 2, 3));
  COMPROBAR(config_color_poner(cp, 1, 5) && s_colores_son(cp, 1, 5, 2, 3));   // J1 se queda el de J2
  COMPROBAR(config_color_poner(cp, 3, 3) && s_colores_son(cp, 1, 5, 2, 3));   // el mismo: nada
  COMPROBAR(!config_color_poner(cp, 4, 0) && !config_color_poner(cp, -1, 0));
  COMPROBAR(!config_color_poner(cp, 0, CONFIG_COLORES) && !config_color_poner(cp, 0, -1));
  COMPROBAR(s_colores_son(cp, 1, 5, 2, 3));
  cp.jugadores = 2;
  COMPROBAR(config_color_poner(cp, 3, 1) && s_colores_son(cp, 3, 5, 2, 1));   // J4 no juega, también
  // Uno que no juega (o fuera de rango) no cambia.
  COMPROBAR(config_color_sumar(d, 2, 1) == A_SIN);
  COMPROBAR(config_color_sumar(d, -1, 1) == A_SIN);
  COMPROBAR(config_color_sumar(d, JUGADORES_MAX, 1) == A_SIN);
  COMPROBAR(s_colores_son(d, 2, 1, 3, 0));

  // J4 conserva el suyo al bajar a 2 jugadores y al volver a 4.
  ConfigPartida f = config_de_serie(juego_magic());
  COMPROBAR(config_color_sumar(f, 3, 1) == A_CAMBIO);   // 3 → 4
  config_sumar(juego_magic(), f, FilaMagic::Jugadores, -2);
  COMPROBAR(f.jugadores == 2 && s_colores_son(f, 0, 1, 2, 4));
  config_sumar(juego_magic(), f, FilaMagic::Jugadores, 2);
  COMPROBAR(f.jugadores == 4 && s_colores_son(f, 0, 1, 2, 4));

  // Normalizar: fuera de rango o repetido con uno anterior → el primero que no lleve
  // ningún otro.
  ConfigPartida m = config_de_serie(juego_magic());
  m.colores[0] = 200;                                     // {200, 1, 2, 3}
  COMPROBAR(s_colores_son(config_normalizada(juego_magic(), m), 0, 1, 2, 3));
  m.colores[0] = 5;
  m.colores[2] = 5;                                       // {5, 1, 5, 3}: J3 repite
  COMPROBAR(s_colores_son(config_normalizada(juego_magic(), m), 5, 1, 0, 3));
  m.colores[0] = 0;
  m.colores[1] = 0;
  m.colores[2] = 1;
  m.colores[3] = 5;                                       // {0, 0, 1, 5}
  COMPROBAR(s_colores_son(config_normalizada(juego_magic(), m), 0, 2, 1, 5));
  m.colores[0] = m.colores[1] = m.colores[2] = m.colores[3] = 9;   // todos mal
  COMPROBAR(s_colores_son(config_normalizada(juego_magic(), m), 0, 1, 2, 3));
  // Partida guarda los colores ya normalizados, y config_color_sumar normaliza antes.
  m.colores[1] = 7;                                       // {9, 7, 9, 9}
  Partida p(juego_magic(), m);
  COMPROBAR(s_colores_son(p.config(), 0, 7, 1, 2));
  COMPROBAR(config_color_sumar(m, 1, 1) == A_CAMBIO);    // {0, 7, 1, 2}: 7 → 3
  COMPROBAR(s_colores_son(m, 0, 3, 1, 2));
}

// Fin de la partida: cuántos quedan en pie y si alguien gana o hay empate.
static void prueba_resultado() {
  // Recién empezada: todos en pie, en curso.
  Partida duelo(juego_magic(), config_estandar(juego_magic()));
  COMPROBAR(partida_en_pie(duelo) == 2);
  COMPROBAR(partida_resultado(duelo).estado == EstadoPartida::EnCurso);
  COMPROBAR(partida_resultado(duelo).ganador == -1);

  // A 2, uno a 0 vidas: gana el otro.
  duelo.sumar(0, VIDAS, -20);
  COMPROBAR(partida_en_pie(duelo) == 1);
  COMPROBAR(partida_resultado(duelo).estado == EstadoPartida::Gana);
  COMPROBAR(partida_resultado(duelo).ganador == 1);
  // Vuelve a tener vidas (CORREGIR): sigue en curso.
  duelo.sumar(0, VIDAS, 1);
  COMPROBAR(partida_resultado(duelo).estado == EstadoPartida::EnCurso);
  // Los dos fuera: empate, sin ganador.
  duelo.sumar(0, VIDAS, -1);
  duelo.sumar(1, VIDAS, -25);
  COMPROBAR(partida_en_pie(duelo) == 0);
  COMPROBAR(partida_resultado(duelo).estado == EstadoPartida::Empate);
  COMPROBAR(partida_resultado(duelo).ganador == -1);

  // Las tres causas: vidas, veneno y comandante.
  ConfigPartida c = config_commander(juego_magic());
  c.jugadores = 2;
  Partida veneno(juego_magic(), c);
  veneno.sumar(1, VENENO, VENENO_LETAL);
  COMPROBAR(partida_resultado(veneno).estado == EstadoPartida::Gana);
  COMPROBAR(partida_resultado(veneno).ganador == 0);
  Partida comandante(juego_magic(), c);
  comandante.sumar(0, cmd(1), COMANDANTE_LETAL);   // 21 de 40: le quedan 19 vidas
  COMPROBAR(comandante.jugador(0).valor(MAGIC_VIDAS) > 0);
  COMPROBAR(partida_resultado(comandante).estado == EstadoPartida::Gana);
  COMPROBAR(partida_resultado(comandante).ganador == 1);

  // A 4 con 2 fuera: aún en curso; con 3 fuera, gana el que queda.
  Partida cuatro(juego_magic(), config_commander(juego_magic()));
  cuatro.sumar(0, VIDAS, -40);
  cuatro.sumar(2, VENENO, VENENO_LETAL);
  COMPROBAR(partida_en_pie(cuatro) == 2);
  COMPROBAR(partida_resultado(cuatro).estado == EstadoPartida::EnCurso);
  cuatro.sumar(1, VIDAS, -40);
  COMPROBAR(partida_resultado(cuatro).estado == EstadoPartida::Gana);
  COMPROBAR(partida_resultado(cuatro).ganador == 3);

  // Los que no juegan no cuentan: a 2, los huecos 2 y 3 no se pueden tocar ni suman.
  Partida dos(juego_magic(), config_estandar(juego_magic()));
  EstadoJugador fuera;
  fuera.valores[MAGIC_VIDAS][0] = 0;
  COMPROBAR(!dos.restaurar(2, fuera));
  COMPROBAR(!dos.restaurar(3, fuera));
  COMPROBAR(dos.sumar(3, VIDAS, -99) == SIN_CAMBIO);
  COMPROBAR(partida_en_pie(dos) == 2);
  COMPROBAR(partida_resultado(dos).estado == EstadoPartida::EnCurso);
  // Ni el daño de comandante de un rival que no juega (restaurar lo deja a 0).
  EstadoJugador e = dos.jugador(0).estado();
  e.valores[MAGIC_COMANDANTE][3] = COMANDANTE_LETAL;
  COMPROBAR(dos.restaurar(0, e));
  COMPROBAR(partida_resultado(dos).estado == EstadoPartida::EnCurso);
}

// --- La meta (paso 49) ---

// pruebas/juegos/carrera.json: puntos 0..30 (principal, meta >= 10) y vidas 0..20 (5 al
// empezar, letales a 0); premios.json: premios 0..6 (6 al empezar, meta <= 0, inicio
// ajustable de 1 a 6). Leídos una vez.
static constexpr Contador PUNTOS = {0};
static constexpr Contador VIDAS_CARRERA = {1};
static const DefinicionJuego &carrera() {
  static JuegoCargado s;
  static bool leido = false;
  if (!leido) juego_de_fichero("pruebas/juegos/carrera.json", s);
  leido = true;
  return s.def;
}
static const DefinicionJuego &premios() {
  static JuegoCargado s;
  static bool leido = false;
  if (!leido) juego_de_fichero("pruebas/juegos/premios.json", s);
  leido = true;
  return s.def;
}

// r es ese resultado.
static bool es(const ResultadoPartida &r, EstadoPartida estado, int ganador,
               CausaFin causa) {
  return r == ResultadoPartida{estado, ganador, causa};
}

static void prueba_meta() {
  const DefContador &puntos = carrera().contadores[0];
  COMPROBAR(!contador_en_meta(puntos, 9) && contador_en_meta(puntos, 10));
  COMPROBAR(contador_en_meta(puntos, 30));
  COMPROBAR(!contador_en_meta(carrera().contadores[1], 20));   // sin meta
  COMPROBAR(!contador_en_meta(magic_contador(MAGIC_VENENO), 99));
  COMPROBAR(contador_en_meta(premios().contadores[0], 0));
  COMPROBAR(!contador_en_meta(premios().contadores[0], 1));

  // Gana al llegar: hasta 9, en curso; el que llega a 10 da Meta y gana, por la meta.
  Partida p(carrera());
  COMPROBAR(p.jugadores() == 2);
  COMPROBAR(p.sumar(0, PUNTOS, 9) == CAMBIO);
  COMPROBAR(!p.jugador(0).ha_ganado());
  COMPROBAR(partida_resultado(p) == ResultadoPartida{});
  COMPROBAR(p.sumar(0, PUNTOS, 1) == META);
  COMPROBAR(p.jugador(0).ha_ganado() && !p.jugador(1).ha_ganado());
  ResultadoPartida r = partida_resultado(p);
  COMPROBAR(es(r, EstadoPartida::Gana, 0, CausaFin::Meta));
  // Seguir sumando ya en la meta no vuelve a dar Meta; bajar de ella, tampoco (CORREGIR).
  COMPROBAR(p.sumar(0, PUNTOS, 1) == CAMBIO);
  COMPROBAR(p.sumar(0, PUNTOS, -5) == CAMBIO);
  COMPROBAR(partida_resultado(p).estado == EstadoPartida::EnCurso);
  // Saltándosela de golpe, también.
  p.reiniciar();
  COMPROBAR(p.sumar(1, PUNTOS, 15) == META);
  r = partida_resultado(p);
  COMPROBAR(es(r, EstadoPartida::Gana, 1, CausaFin::Meta));
  // Con la meta en el extremo del rango, llegar da Tope (va antes), pero se gana igual.
  DefinicionJuego al_tope = carrera();
  al_tope.contadores[0].meta = 30;
  Partida t(al_tope);
  COMPROBAR(t.sumar(0, PUNTOS, 40) == TOPE);
  COMPROBAR(t.jugador(0).ha_ganado());
  COMPROBAR(partida_resultado(t).estado == EstadoPartida::Gana);

  // Quien ha perdido no gana: en la meta pero sin vidas. A 2, gana el otro, en pie.
  p.reiniciar();
  COMPROBAR(p.sumar(0, VIDAS_CARRERA, -5) == TOPE);   // 0 es letal y también el mínimo
  COMPROBAR(p.sumar(0, PUNTOS, 12) == META);   // la suma lo cuenta; ganar, no
  COMPROBAR(p.jugador(0).ha_perdido() && !p.jugador(0).ha_ganado());
  r = partida_resultado(p);
  COMPROBAR(es(r, EstadoPartida::Gana, 1, CausaFin::EnPie));
  // A 3, con los otros dos en pie y fuera de la meta: sigue.
  ConfigPartida tres = config_de_serie(carrera());
  tres.jugadores = 3;
  Partida q(carrera(), tres);
  q.sumar(0, VIDAS_CARRERA, -5);
  q.sumar(0, PUNTOS, 12);
  COMPROBAR(partida_resultado(q).estado == EstadoPartida::EnCurso);
  // Uno en pie llega a la meta: gana aunque queden dos en pie.
  q.sumar(2, PUNTOS, 10);
  r = partida_resultado(q);
  COMPROBAR(es(r, EstadoPartida::Gana, 2, CausaFin::Meta));

  // Dos en la meta a la vez: empate, por la meta, sin ganador.
  EstadoJugador e = q.jugador(1).estado();
  e.valores[0][0] = 10;
  COMPROBAR(q.restaurar(1, e));
  r = partida_resultado(q);
  COMPROBAR(r.estado == EstadoPartida::Empate && r.ganador == -1 &&
            r.causa == CausaFin::Meta);
  ResultadoPartida empate;
  empate.estado = EstadoPartida::Empate;
  empate.causa = CausaFin::Meta;
  COMPROBAR(r == empate);
  empate.causa = CausaFin::EnPie;
  COMPROBAR(!(r == empate));

  // Restaurar en la meta: se gana igual que sumando (el .ino borra al arrancar la partida
  // que ya había acabado).
  Partida g(carrera());
  e = g.jugador(0).estado();
  e.valores[0][0] = 25;
  COMPROBAR(g.restaurar(0, e));
  COMPROBAR(g.jugador(0).valor(0) == 25 && g.jugador(0).ha_ganado());
  COMPROBAR(partida_resultado(g).estado == EstadoPartida::Gana);

  // Un contador desactivado no gana: un activable con meta (las vidas de carrera, sin
  // letal, con meta >= 10 y en NO de serie). Ni sumando ni restaurando.
  DefinicionJuego activable = carrera();
  DefContador &v = activable.contadores[1];
  v.letal = CuandoLetal::Nunca;
  v.gana = CuandoLetal::IgualOMas;
  v.meta = 10;
  v.ajuste.tipo = TipoAjuste::Activable;
  v.ajuste.de_serie = 0;
  Partida a(activable);
  COMPROBAR(!a.contador_activo(1));
  COMPROBAR(a.sumar(0, VIDAS_CARRERA, 10) == SIN_CAMBIO);
  e = a.jugador(0).estado();
  e.valores[1][0] = 15;
  COMPROBAR(a.restaurar(0, e));
  COMPROBAR(!a.jugador(0).ha_ganado());
  COMPROBAR(partida_resultado(a).estado == EstadoPartida::EnCurso);
  // Activado, sí.
  ConfigPartida si = config_de_serie(activable);
  si.ajustes[1] = 1;
  Partida b(activable, si);
  COMPROBAR(b.sumar(0, VIDAS_CARRERA, 5) == META);
  COMPROBAR(partida_resultado(b).ganador == 0);

  // Con un efecto, la meta del otro contador también cuenta: bajar vidas sube puntos.
  DefinicionJuego efecto = carrera();
  efecto.contadores[1].efecto = {.tipo = TipoEfecto::RestarDe, .contador = "points"};
  Partida f(efecto);
  COMPROBAR(f.sumar(0, PUNTOS, 8) == CAMBIO);
  COMPROBAR(f.sumar(0, VIDAS_CARRERA, -3) == META);
  COMPROBAR(f.jugador(0).valor(0) == 11 && f.jugador(0).ha_ganado());

  // Premios: a la baja, con el inicio de FORMATO (3).
  ConfigPartida c3 = config_de_serie(premios());
  c3.ajustes[0] = 3;
  Partida pr(premios(), c3);
  COMPROBAR(pr.jugador(0).valor(0) == 3);
  COMPROBAR(pr.sumar(1, Contador{0}, -2) == CAMBIO);
  COMPROBAR(pr.sumar(1, Contador{0}, -1) == TOPE);   // 0 es también el mínimo del rango
  r = partida_resultado(pr);
  COMPROBAR(es(r, EstadoPartida::Gana, 1, CausaFin::Meta));

  // Magic no tiene meta: nadie gana por ella, ni con todo al máximo.
  Partida m(juego_magic(), config_commander(juego_magic()));
  m.sumar(0, VIDAS, 999);
  m.sumar(0, VENENO, 9);
  COMPROBAR(!m.jugador(0).ha_ganado());
  COMPROBAR(partida_resultado(m) == ResultadoPartida{});
}

// La de serie y los presets salen de la definición (paso 37.3).
static void prueba_config_de_serie() {
  const DefinicionJuego &m = juego_magic();
  const ConfigPartida serie = config_de_serie(m);
  COMPROBAR(serie.jugadores == 4);
  COMPROBAR(serie.ajustes[MAGIC_VIDAS] == 40);
  COMPROBAR(serie.ajustes[MAGIC_VENENO] == 1 && serie.ajustes[MAGIC_COMANDANTE] == 1);
  COMPROBAR(serie.ajustes[MAGIC_IMPUESTO] == 1);   // el impuesto, en SÍ (paso 65)
  COMPROBAR(serie.ajustes[4] == 0);   // no hay quinto contador
  COMPROBAR(serie.disposicion == Disposicion::Frente);
  COMPROBAR(serie == config_commander(m));
  COMPROBAR(config_preset(m, "standard") == config_estandar(m));
  COMPROBAR(config_preset(m, "modern") == serie);   // id desconocido: la de serie
  COMPROBAR(config_preset(m, nullptr) == serie);
  // Lo activo y el inicio de cada contador.
  const ConfigPartida e = config_estandar(m);
  COMPROBAR(config_contador_activo(m, e, MAGIC_VIDAS));
  COMPROBAR(config_contador_activo(m, e, MAGIC_VENENO));
  COMPROBAR(!config_contador_activo(m, e, MAGIC_COMANDANTE));
  COMPROBAR(!config_contador_activo(m, e, MAGIC_IMPUESTO));
  COMPROBAR(config_contador_activo(m, serie, MAGIC_IMPUESTO));
  COMPROBAR(!config_contador_activo(m, e, 4) && !config_contador_activo(m, e, -1));
  COMPROBAR(config_contador_inicio(m, e, MAGIC_VIDAS) == 20);
  COMPROBAR(config_contador_inicio(m, e, MAGIC_VENENO) == 0);
  COMPROBAR(config_contador_inicio(m, e, MAGIC_IMPUESTO) == 0);
  COMPROBAR(config_contador_inicio(m, e, 4) == 0);
  // Normalizar: activables a 0/1 y lo que no existe a 0.
  ConfigPartida c = serie;
  c.ajustes[MAGIC_VENENO] = 7;
  c.ajustes[4] = 5;
  const ConfigPartida n = config_normalizada(m, c);
  COMPROBAR(n.ajustes[MAGIC_VENENO] == 1 && n.ajustes[4] == 0);
  // Las filas de FORMATO (paso 39): MODO (paso 65: Magic trae modos), JUGADORES (paso 62: el
  // grupo), CONTADORES, VISTA y TURNOS (paso 59); fuera de rango, una de contador sin contador.
  COMPROBAR(config_filas(m) == 5 && config_filas(m) == CONFIG_FILAS_MAX);
  const FilaFormato filas[] = {FilaMagic::Modo, FilaMagic::GrupoJugadores, FilaMagic::Contadores,
                               FilaMagic::Vista, FilaMagic::Turnos};
  for (int f = 0; f < 5; f++) COMPROBAR(config_fila(m, f) == filas[f]);
  const FilaFormato ninguna{TipoFilaFormato::Contador, -1};
  COMPROBAR(config_fila(m, -1) == ninguna && config_fila(m, 5) == ninguna);
  // TURNOS: sí/no, con tope en cada lado; de serie, SÍ desde el paso 65 (ningún juego lo
  // cambia, y un modo no lo toca). ConfigPartida{}, el punto de partida al leer lo guardado, en NO:
  // así una config v4 (sin TURNOS) sigue leyéndose sin turnos.
  ConfigPartida ct = config_de_serie(m);
  COMPROBAR(ct.turnos && config_preset(m, "standard").turnos && !ConfigPartida{}.turnos);
  COMPROBAR(config_sumar(m, ct, FilaMagic::Turnos, -1) == ResultadoAjuste::Cambio && !ct.turnos);
  COMPROBAR(config_sumar(m, ct, FilaMagic::Turnos, -1) == ResultadoAjuste::Tope && !ct.turnos);
  COMPROBAR(config_sumar(m, ct, FilaMagic::Turnos, 0) == ResultadoAjuste::SinCambio);
  COMPROBAR(config_sumar(m, ct, FilaMagic::Turnos, 3) == ResultadoAjuste::Cambio && ct.turnos);
  COMPROBAR(config_sumar(m, ct, FilaMagic::Turnos, 1) == ResultadoAjuste::Tope && ct.turnos);
  COMPROBAR(config_normalizada(m, ct).turnos);   // normalizar no lo toca
  COMPROBAR(config_sumar(m, ct, FilaMagic::Turnos, -1) == ResultadoAjuste::Cambio && !ct.turnos);
  // Dentro de CONTADORES, los que tienen ajuste, en orden: desde el paso 70.1, también los 4
  // marcadores de Magic (activables), detrás.
  COMPROBAR(config_contadores(m) == MAGIC_CONTADORES_AJUSTE);
  COMPROBAR(config_contador_fila(m, 0) == FilaMagic::Vidas);
  COMPROBAR(config_contador_fila(m, 1) == FilaMagic::Veneno);
  COMPROBAR(config_contador_fila(m, 2) == FilaMagic::Impuesto);
  COMPROBAR(config_contador_fila(m, 3) == FilaMagic::Comandante);
  COMPROBAR(config_contador_fila(m, 4) == (FilaFormato{TipoFilaFormato::Marcador, -1, 0}));
  COMPROBAR(config_contador_fila(m, 7) == (FilaFormato{TipoFilaFormato::Marcador, -1, 3}));
  COMPROBAR(config_contador_fila(m, -1) == ninguna && config_contador_fila(m, 8) == ninguna);
  // La rueda no hace nada en CONTADORES: su página lleva a otra pantalla.
  ConfigPartida sin_cambio = c;
  COMPROBAR(config_sumar(m, sin_cambio, FilaMagic::Contadores, 1) == ResultadoAjuste::SinCambio);
  // Sin modos, sin MODO: JUGADORES es la primera.
  DefinicionJuego sin = m;
  sin.n_presets = 0;
  // Y sin los marcadores activables (los de antes del paso 70.1), para contar solo contadores.
  for (int k = 0; k < sin.n_marcadores; k++) sin.marcadores[k].ajuste = {};
  COMPROBAR(config_filas(sin) == 4 && config_fila(sin, 0) == FilaMagic::GrupoJugadores);
  // Sin el ajuste de veneno, sale de CONTADORES y los de detrás suben.
  sin.contadores[MAGIC_VENENO].ajuste = {};
  COMPROBAR(config_filas(sin) == 4 && config_contadores(sin) == 3);
  COMPROBAR(config_fila(sin, 1) == FilaMagic::Contadores);
  COMPROBAR(config_contador_fila(sin, 1) == FilaMagic::Impuesto);
  COMPROBAR(config_contador_fila(sin, 2) == FilaMagic::Comandante);
  // Con uno solo no hay submenú: FORMATO lleva ese directamente.
  sin.contadores[MAGIC_IMPUESTO].ajuste = {};
  sin.contadores[MAGIC_COMANDANTE].ajuste = {};
  COMPROBAR(config_filas(sin) == 4 && config_contadores(sin) == 1);
  COMPROBAR(config_fila(sin, 1) == FilaMagic::Vidas);
  COMPROBAR(config_fila(sin, 2) == FilaMagic::Vista);
  // Sin ninguno, ni fila.
  sin.contadores[MAGIC_VIDAS].ajuste = {};
  COMPROBAR(config_filas(sin) == 3 && config_contadores(sin) == 0);
  COMPROBAR(config_fila(sin, 1) == FilaMagic::Vista);
  COMPROBAR(config_fila(sin, 2) == FilaMagic::Turnos);
  COMPROBAR(config_fila(sin, 3) == ninguna);
  // Un contador sin ajuste no cambia con la rueda.
  COMPROBAR(config_sumar_contador(m, c, 4, 1) == ResultadoAjuste::SinCambio);
}

// FORMATO › MODO (paso 65): el modo se deduce de la config (o PERSONALIZADO, -1); la rueda pasa
// de uno a otro con tope y, desde PERSONALIZADO, va al primero o al último. Poner un modo
// cambia los jugadores y los ajustes y nada más.
static void prueba_modos() {
  const DefinicionJuego &m = juego_magic();
  COMPROBAR(m.n_presets == 2 && igual(juego_texto(m.presets[0].nombre), "COMMANDER"));
  COMPROBAR(igual(juego_texto(m.presets[1].nombre), "ESTANDAR"));
  ConfigPartida c = config_de_serie(m);   // la de serie es la de COMMANDER
  COMPROBAR(config_modo(m, c) == 0);
  c.disposicion = Disposicion::Lista;
  c.turnos = true;
  c.colores[0] = 6;
  COMPROBAR(config_modo(m, c) == 0);   // la vista, los turnos y los colores no cuentan
  // +1: ESTANDAR (2 jugadores, 20 vidas, sin comandante), sin tocar lo demás.
  COMPROBAR(config_sumar(m, c, FilaMagic::Modo, 1) == ResultadoAjuste::Cambio);
  COMPROBAR(config_modo(m, c) == 1 && c.jugadores == 2 && c.ajustes[MAGIC_VIDAS] == 20);
  COMPROBAR(c.ajustes[MAGIC_COMANDANTE] == 0 && c.disposicion == Disposicion::Lista);
  COMPROBAR(c.turnos && c.colores[0] == 6);
  COMPROBAR(config_sumar(m, c, FilaMagic::Modo, 1) == ResultadoAjuste::Tope && config_modo(m, c) == 1);
  COMPROBAR(config_sumar(m, c, FilaMagic::Modo, 0) == ResultadoAjuste::SinCambio);
  // Pasarse de la punta la deja en ella, como los demás valores: un tope.
  COMPROBAR(config_sumar(m, c, FilaMagic::Modo, -5) == ResultadoAjuste::Tope && config_modo(m, c) == 0);
  COMPROBAR(config_sumar(m, c, FilaMagic::Modo, -1) == ResultadoAjuste::Tope);
  // A mano, 30 vidas: PERSONALIZADO. Desde ahí, +1 al primero y -1 al último.
  c.ajustes[MAGIC_VIDAS] = 30;
  COMPROBAR(config_modo(m, c) == -1);
  ConfigPartida a = c;
  COMPROBAR(config_sumar(m, a, FilaMagic::Modo, 1) == ResultadoAjuste::Cambio && config_modo(m, a) == 0);
  ConfigPartida b = c;
  COMPROBAR(config_sumar(m, b, FilaMagic::Modo, -1) == ResultadoAjuste::Cambio && config_modo(m, b) == 1);
  ConfigPartida d = c;
  COMPROBAR(config_sumar(m, d, FilaMagic::Modo, 9) == ResultadoAjuste::Cambio && config_modo(m, d) == 1);
  // Fuera de rango, nada; config_preset sigue siendo la de serie con el modo.
  ConfigPartida e = c;
  config_poner_modo(m, e, 2);
  config_poner_modo(m, e, -1);
  COMPROBAR(e == config_normalizada(m, c));
  COMPROBAR(config_preset(m, "standard") == config_estandar(m) && config_modo(m, config_estandar(m)) == 1);
  // Los turnos del juego (paso 65): de serie, según "turns"; sin turnos, FORMATO no los enseña y
  // la config nunca los lleva.
  DefinicionJuego off = m;
  off.turnos = TurnosJuego::Desactivados;
  COMPROBAR(!config_de_serie(off).turnos && config_filas(off) == 5);
  DefinicionJuego none = m;
  none.turnos = TurnosJuego::Ninguno;
  COMPROBAR(!config_de_serie(none).turnos && config_filas(none) == 4);
  COMPROBAR(config_fila(none, 3) == FilaMagic::Vista && config_fila(none, 4) == (FilaFormato{TipoFilaFormato::Contador, -1}));
  ConfigPartida con = config_de_serie(m);
  COMPROBAR(con.turnos && !config_normalizada(none, con).turnos);
  // Sin modos, la rueda no hace nada.
  DefinicionJuego sin = m;
  sin.n_presets = 0;
  ConfigPartida f = c;
  COMPROBAR(config_modo(sin, f) == -1);
  COMPROBAR(config_sumar(sin, f, FilaMagic::Modo, 1) == ResultadoAjuste::SinCambio && f == c);
}

// Paso 70.1: los marcadores activables en la config (un bit por marcador con ajuste) y en los
// modos (los que no nombra un modo no cambian ni cuentan para saber en qué modo se está).
static void prueba_marcadores_activables() {
  DefinicionJuego d = juego_magic();
  COMPROBAR(d.n_marcadores == 4);
  // MONARCA (0) e INICIATIVA (1) activables, en NO y en SÍ; DÍA Y NOCHE (2) sin ajuste; la
  // BENDICIÓN (3), activable en NO.
  d.marcadores[0].ajuste = {TipoAjuste::Activable, 0, 0, 1, 0};
  d.marcadores[1].ajuste = {TipoAjuste::Activable, 0, 0, 1, 1};
  d.marcadores[2].ajuste = {};
  d.marcadores[3].ajuste = {TipoAjuste::Activable, 0, 0, 1, 0};
  ConfigPartida c = config_de_serie(d);
  COMPROBAR(c.marcadores == 0x02);
  COMPROBAR(!config_marcador_activo(d, c, 0) && config_marcador_activo(d, c, 1));
  COMPROBAR(config_marcador_activo(d, c, 2) && !config_marcador_activo(d, c, 3));
  COMPROBAR(!config_marcador_activo(d, c, 4) && !config_marcador_activo(d, c, -1));
  // Normalizar quita los bits de los que no tienen ajuste (y de los que no hay).
  c.marcadores = 0xFF;
  COMPROBAR(config_normalizada(d, c).marcadores == 0x0B);
  // Los modos: COMMANDER no nombra ninguno; activar el monarca a mano lo deja en COMMANDER.
  c = config_de_serie(d);
  COMPROBAR(config_modo(d, c) == 0);
  c.marcadores = 0x03;
  COMPROBAR(config_modo(d, c) == 0);
  // Un modo que nombra uno: ponerlo lo cambia, y otro valor ya no es ese modo.
  PresetJuego &estandar = d.presets[1];
  estandar.valores[estandar.n_valores++] = {"monarch", 1};
  estandar.valores[estandar.n_valores++] = {"initiative", 0};
  COMPROBAR(juego_validar(d).vale());
  c = config_de_serie(d);
  config_poner_modo(d, c, 1);
  COMPROBAR(c.marcadores == 0x01 && config_modo(d, c) == 1);
  c.marcadores = 0x09;   // la bendición, que no nombra: sigue en ESTANDAR
  COMPROBAR(config_modo(d, c) == 1);
  c.marcadores = 0x08;   // sin el monarca: PERSONALIZADO
  COMPROBAR(config_modo(d, c) == -1);
  // Sin ajuste en ningún marcador, nada cambia (Magic hasta el paso 70.1).
  DefinicionJuego sin = juego_magic();
  for (int m = 0; m < sin.n_marcadores; m++) sin.marcadores[m].ajuste = {};
  COMPROBAR(config_de_serie(sin).marcadores == 0);
  for (int m = 0; m < sin.n_marcadores; m++) {
    COMPROBAR(config_marcador_activo(sin, config_de_serie(sin), m));
  }
}

// Paso 85.1: la tabla de rangos de vista (vista_vale) y que ninguna normalización deje una vista
// que no cabe con sus jugadores.
static void prueba_vista_vale() {
  // Con 2, 3 y 4 jugadores (lo de siempre): todas salvo UNO, y DOS Y DOS solo con 4.
  for (int n = 2; n <= 4; n++) {
    COMPROBAR(vista_vale(Disposicion::Frente, n));
    COMPROBAR(vista_vale(Disposicion::Lista, n));
    COMPROBAR(vista_vale(Disposicion::Foco, n));
    COMPROBAR(vista_vale(Disposicion::Alrededor, n));
    COMPROBAR(vista_vale(Disposicion::DosYDos, n) == (n == 4));
    COMPROBAR(!vista_vale(Disposicion::Uno, n));
  }
  // Los límites de la tabla.
  COMPROBAR(!vista_vale(Disposicion::Frente, VISTA_FRENTE_MAX + 1));
  COMPROBAR(!vista_vale(Disposicion::Lista, VISTA_LISTA_MIN - 1));
  COMPROBAR(vista_vale(Disposicion::Lista, VISTA_LISTA_MAX));
  COMPROBAR(!vista_vale(Disposicion::Alrededor, VISTA_MESA_MAX + 1));
  COMPROBAR(!vista_vale(Disposicion::DosYDos, 3) && !vista_vale(Disposicion::DosYDos, 5));
  // Ninguna normalización deja una vista inválida: la de serie, los modos y lo que llega de fuera.
  const DefinicionJuego &def = juego_magic();
  for (int p = 0; p < def.n_presets; p++) {
    ConfigPartida c = config_de_serie(def);
    c.disposicion = Disposicion::DosYDos;
    config_poner_modo(def, c, p);
    COMPROBAR(vista_vale(c.disposicion, c.jugadores));
  }
  COMPROBAR(vista_vale(config_de_serie(def).disposicion, config_de_serie(def).jugadores));
  for (int d = 0; d < DISPOSICIONES; d++) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      ConfigPartida c = config_de_serie(def);
      c.disposicion = static_cast<Disposicion>(d);
      c.jugadores = n;
      const ConfigPartida norm = config_normalizada(def, c);
      // UNO se lo deja a config_sin_uno; el resto, siempre válido.
      COMPROBAR(norm.disposicion == Disposicion::Uno || vista_vale(norm.disposicion, norm.jugadores));
      const ConfigPartida comun = config_normalizada_comun(c);
      COMPROBAR(comun.disposicion == Disposicion::Uno || vista_vale(comun.disposicion, comun.jugadores));
    }
  }
  // Un juego con un máximo de 2 jugadores baja DOS Y DOS aunque la config traiga 4.
  DefinicionJuego duelo = def;
  duelo.jugadores = {2, 2, 2};
  ConfigPartida c = config_de_serie(def);
  c.disposicion = Disposicion::DosYDos;
  c.jugadores = 4;
  const ConfigPartida norm = config_normalizada(duelo, c);
  COMPROBAR(norm.jugadores == 2 && norm.disposicion == Disposicion::Alrededor);
  // UNO sigue su camino: config_sin_uno lo pasa a FOCO.
  c = config_de_serie(def);
  c.disposicion = Disposicion::Uno;
  COMPROBAR(config_normalizada(def, c).disposicion == Disposicion::Uno);
  COMPROBAR(config_sin_uno(c) && c.disposicion == Disposicion::Foco);
}

// Paso 85.3, las reglas de la partida de uno (pruebas/juegos/solitario.json, de 1 a 4 jugadores).
static const DefinicionJuego &solitario() {
  static JuegoCargado s;
  static bool leido = false;
  if (!leido) juego_de_fichero("pruebas/juegos/solitario.json", s);
  leido = true;
  return s.def;
}

static void prueba_un_jugador() {
  const DefinicionJuego &d = solitario();
  ConfigPartida c = config_de_serie(d);
  COMPROBAR(c.jugadores == 1 && c.disposicion == Disposicion::Solo);
  // Con 1 jugador no hay rivales: COMANDANTE (por rival) no se juega, aunque su ajuste sea SÍ.
  COMPROBAR(c.ajustes[MAGIC_COMANDANTE] == 1 && !config_contador_activo(d, c, MAGIC_COMANDANTE));
  COMPROBAR(config_contador_activo(d, c, MAGIC_VIDAS) && config_contador_activo(d, c, MAGIC_VENENO));
  ConfigPartida dos = c;
  dos.jugadores = 2;
  COMPROBAR(config_contador_activo(d, dos, MAGIC_COMANDANTE));
  Partida p(d, c);
  COMPROBAR(p.jugadores() == 1 && !p.contador_activo(MAGIC_COMANDANTE) && p.contador_activo(MAGIC_VIDAS));
  // Al empezar, no ha ganado (quedar uno en pie no es ganar) ni ha perdido.
  COMPROBAR(partida_en_pie(p) == 1);
  COMPROBAR(partida_resultado(p) == ResultadoPartida{});
  // Llegar al letal acaba: Pierde, sin ganador (causa EnPie: no queda nadie).
  COMPROBAR(p.sumar(0, VIDAS, -39) == CAMBIO);
  COMPROBAR(partida_resultado(p) == ResultadoPartida{});
  COMPROBAR(p.sumar(0, VIDAS, -1) == LETAL);
  COMPROBAR(partida_resultado(p) == (ResultadoPartida{EstadoPartida::Pierde, -1, CausaFin::EnPie}));
  // CORREGIR: subir otra vez de 0 la deja en curso.
  COMPROBAR(p.sumar(0, VIDAS, 3) == CAMBIO);
  COMPROBAR(partida_resultado(p) == ResultadoPartida{});
  // Con 2 jugadores, lo de siempre: al caer uno, gana el otro.
  Partida q(d, dos);
  COMPROBAR(partida_resultado(q) == ResultadoPartida{});
  q.sumar(0, VIDAS, -40);
  COMPROBAR(partida_resultado(q) == (ResultadoPartida{EstadoPartida::Gana, 1, CausaFin::EnPie}));

  // La meta gana como siempre, también con 1 jugador (carrera: 10 puntos).
  DefinicionJuego meta = carrera();
  meta.jugadores = {1, 4, 1};
  ConfigPartida cm = config_de_serie(meta);
  COMPROBAR(cm.jugadores == 1);
  Partida m(meta, cm);
  COMPROBAR(partida_resultado(m) == ResultadoPartida{});
  COMPROBAR(m.sumar(0, PUNTOS, 10) == META);
  COMPROBAR(es(partida_resultado(m), EstadoPartida::Gana, 0, CausaFin::Meta));
}

int main() {
  prueba_un_jugador();
  prueba_vista_vale();
  prueba_poner_activables();
  prueba_config_de_serie();
  prueba_config();
  prueba_config_sumar();
  prueba_config_colores();
  prueba_inicio();
  prueba_letal();
  prueba_sumar();
  prueba_saturar();
  prueba_tope_arriba();
  prueba_tope_abajo();
  prueba_cero();
  prueba_sin_desbordar();
  prueba_veneno();
  prueba_comandante();
  prueba_no_validos();
  prueba_desactivados();
  prueba_comandante_vidas();
  prueba_independientes();
  prueba_reiniciar();
  prueba_estado_restaurar();
  prueba_resultado();
  prueba_meta();
  prueba_modos();
  prueba_marcadores_activables();

  return comprobar_resumen("prueba_partida");
}
