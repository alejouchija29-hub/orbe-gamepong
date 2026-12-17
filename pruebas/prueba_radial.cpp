// prueba_radial.cpp — El menú radial (paso 57, ui/radial): sus opciones en Magic y en los
// juegos de un contador, los ángulos, que los discos de la marca no se pisan ni entran en el
// centro con cualquier número de opciones, el toque y la marcada al abrir. Desde el paso 70, un
// solo anillo con los marcadores (Magic llega a 12 opciones con TURNOS; desde el paso 80, a 13
// con SCROLLS).

#include <cmath>
#include <cstdio>
#include <string>

#include "ui/mesa.h"
#include "ui/radial.h"

#include "comprobar.h"
#include "juego_magic.h"

static bool es_contador(const OpcionRadial &o, int indice) {
  return o.tipo == TipoOpcionRadial::Contador && o.contador == indice;
}

static bool es_marcador(const OpcionRadial &o, int indice) {
  return o.tipo == TipoOpcionRadial::Marcador && o.marcador == indice && o.contador == -1;
}

// Los atajos fijos, detrás de los contadores y los marcadores: DADO, AL AZAR y MENÚ (sin TURNOS).
static void comprobar_atajos(const ListaRadial &l) {
  const int fijos = l.contadores + l.marcadores;
  COMPROBAR(l.n - fijos == 3);
  COMPROBAR(l.op[fijos].tipo == TipoOpcionRadial::Dado);
  COMPROBAR(l.op[fijos + 1].tipo == TipoOpcionRadial::AlAzar);
  COMPROBAR(l.op[fijos + 2].tipo == TipoOpcionRadial::Menu);
  for (int k = fijos; k < l.n; k++) COMPROBAR(l.op[k].contador == -1 && l.op[k].marcador == -1);
  for (int k = 0; k < l.marcadores; k++) COMPROBAR(es_marcador(l.op[l.contadores + k], k));
}

static void prueba_opciones_magic() {
  // De serie (Commander, sin IMPUESTO): VIDAS, VENENO y COMANDANTE (una sola entrada); y desde
  // el paso 70, los 4 marcadores de Magic (MONARCA, INICIATIVA, DIA Y NOCHE y BENDICION), aquí
  // activos (desde el paso 70.1 van en NO de serie: sin ellos, solo los contadores).
  COMPROBAR(radial_opciones(juego_magic(), magic_commander()).n == 6);
  const ListaRadial l = radial_opciones(juego_magic(), con_marcadores(magic_commander()));
  COMPROBAR(l.contadores == 3 && l.marcadores == 4 && l.n == 10);
  COMPROBAR(es_contador(l.op[0], MAGIC_VIDAS));
  COMPROBAR(es_contador(l.op[1], MAGIC_VENENO));
  COMPROBAR(es_contador(l.op[2], MAGIC_COMANDANTE));
  comprobar_atajos(l);
  ConfigPartida c = con_marcadores(magic_commander());
  c.ajustes[MAGIC_IMPUESTO] = 1;
  const ListaRadial i = radial_opciones(juego_magic(), c);
  COMPROBAR(i.contadores == 4 && i.n == 11);
  COMPROBAR(es_contador(i.op[2], MAGIC_IMPUESTO) && es_contador(i.op[3], MAGIC_COMANDANTE));
  comprobar_atajos(i);
  // Con TURNOS: 4 + 4 + 4 = 12; y con SCROLLS (paso 80), 13, lo más que cabe (RADIAL_OPCIONES_MAX).
  c.turnos = true;
  const ListaRadial t = radial_opciones(juego_magic(), c);
  COMPROBAR(t.n == 12);
  const ListaRadial ts = radial_opciones(juego_magic(), c, true);
  COMPROBAR(ts.n == 13 && ts.n == RADIAL_OPCIONES_MAX);
  // Estándar (2 jugadores, sin comandante ni veneno: solo VIDAS).
  const ListaRadial e = radial_opciones(juego_magic(), magic_estandar());
  COMPROBAR(e.contadores >= 1 && es_contador(e.op[0], MAGIC_VIDAS));
}

static void prueba_opciones_publicados() {
  // Catan, con sus dos marcas (paso 70; en SÍ de serie desde el 70.1); los demás, sin marcadores: como antes, pero en un solo
  // anillo.
  const char *juegos[] = {"catan", "fab", "lorcana", "pokemon", "riftbound"};
  for (const char *id : juegos) {
    static JuegoCargado s_juego;
    juego_de_fichero((std::string("pruebas/juegos/es/") + id + ".json").c_str(), s_juego);
    const ListaRadial l = radial_opciones(s_juego.def, serie_sin_turnos(s_juego.def));
    const int m = std::string(id) == "catan" ? 2 : 0;
    // Paso 72.2: con un solo contador activo, su icono no sale (solo marcadores y atajos).
    COMPROBAR(l.contadores == 0 && l.marcadores == m && l.n == 3 + m);
    for (int k = 0; k < l.n; k++) COMPROBAR(l.op[k].tipo != TipoOpcionRadial::Contador);
    comprobar_atajos(l);
  }
}

// Una lista de n opciones (para medir todas las formas): da igual de qué tipo, la posición solo
// depende del índice y de n.
static ListaRadial lista(int n) {
  ListaRadial l;
  for (int i = 0; i < n; i++) l.op[l.n++] = {TipoOpcionRadial::Dado, -1, -1};
  return l;
}

static void prueba_angulos() {
  // Un solo anillo (paso 70): la primera arriba (270°) y cada una 360/n más allá.
  const ListaRadial l = lista(6);
  const int esperado[] = {2700, 3300, 300, 900, 1500, 2100};
  for (int k = 0; k < 6; k++) COMPROBAR(radial_angulo_d(l, k) == esperado[k]);
  const ListaRadial p = lista(12);
  for (int k = 0; k < 12; k++) COMPROBAR(radial_angulo_d(p, k) == (2700 + 300 * k) % 3600);
  COMPROBAR(radial_angulo_d(p, -1) == -1 && radial_angulo_d(p, 12) == -1);
  const ListaRadial s = lista(7);   // 360/7: 51,4°, en décimas por defecto
  COMPROBAR(radial_angulo_d(s, 1) == 3214 && radial_angulo_d(s, 6) == 2185);
  // La primera, arriba; con 4, la tercera abajo.
  const PuntoRadial arriba = radial_posicion(lista(4), 0);
  COMPROBAR(arriba.x == 0 && arriba.y == -RADIAL_ICONO_R);
  const PuntoRadial abajo = radial_posicion(lista(4), 2);
  COMPROBAR(abajo.x == 0 && abajo.y == RADIAL_ICONO_R);
}

// Con todas las formas (de 4, lo menos, a RADIAL_OPCIONES_MAX): los discos de la marca de dos
// vecinos, a 13 px o más (hasta el paso 79, 14: el peor caso de los dos semicírculos; con 13 y
// los iconos a r 138 salen 14,05 sin redondear y 13,2 con los centros en px enteros); dentro de
// r 164 y fuera del toque del centro (r >= 84 + 4).
static void prueba_discos() {
  double peor = 1e9;
  for (int n = 1; n <= RADIAL_OPCIONES_MAX; n++) {
    const ListaRadial l = lista(n);
    for (int a = 0; a < l.n; a++) {
      for (int b = a + 1; b < l.n; b++) {
        const PuntoRadial pa = radial_posicion(l, a), pb = radial_posicion(l, b);
        const double d = std::hypot(pa.x - pb.x, pa.y - pb.y) - 2 * RADIAL_MARCA_R;
        COMPROBAR(d >= 13);
        if (d < peor) peor = d;
      }
    }
  }
  static_assert(RADIAL_OPCIONES_MAX == 13, "revisar la separación");
  COMPROBAR(RADIAL_ICONO_R + RADIAL_MARCA_R <= 164);
  COMPROBAR(RADIAL_ICONO_R - RADIAL_MARCA_R >= RADIAL_CENTRO_TOQUE + 4);
  std::printf("prueba_radial: entre dos discos de la marca, %.1f px como poco (13)\n", peor);
}

static void prueba_toque() {
  const ListaRadial l = lista(6);
  COMPROBAR(radial_toque(l, 0, 0) == RADIAL_CENTRO);
  COMPROBAR(radial_toque(l, 0, 83) == RADIAL_CENTRO);
  COMPROBAR(radial_toque(l, 0, 85) == -1);
  COMPROBAR(radial_toque(l, 0, 93) == 3);       // abajo: la cuarta (90°)
  COMPROBAR(radial_toque(l, 0, -93) == 0);      // arriba: la primera
  COMPROBAR(radial_toque(l, 0, 179) == -1);     // fuera del cristal
  COMPROBAR(radial_toque(l, 0, -178) == 0);
  // A la derecha (0°), entre 330 y 30: el más cercano por poco.
  COMPROBAR(radial_toque(l, 120, -5) == 1);
  COMPROBAR(radial_toque(l, 120, 5) == 2);
  // Cada icono, tocado en su sitio, es él mismo, con todas las formas.
  for (int n = 1; n <= RADIAL_OPCIONES_MAX; n++) {
    const ListaRadial x = lista(n);
    for (int o = 0; o < x.n; o++) {
      const PuntoRadial p = radial_posicion(x, o);
      COMPROBAR(radial_toque(x, p.x, p.y) == o);
    }
  }
}

// Un juego que no vale (más de JUEGO_RADIAL_HUECOS entre contadores y marcadores): los de más no
// entran, pero los atajos fijos sí y la lista no se sale.
static void prueba_tope() {
  DefinicionJuego d = juego_magic();
  ConfigPartida c = con_marcadores(magic_commander());
  c.ajustes[MAGIC_IMPUESTO] = 1;
  c.turnos = true;
  d.contadores[4] = d.contadores[MAGIC_VENENO];
  d.contadores[4].id = "c4";
  d.contadores[4].ajuste = {};
  d.n_contadores = 5;
  const ListaRadial l = radial_opciones(d, c, true);
  COMPROBAR(l.n == RADIAL_OPCIONES_MAX && l.contadores == 5 && l.marcadores == 3);
  COMPROBAR(l.op[l.n - 2].tipo == TipoOpcionRadial::Scrolls);
  COMPROBAR(l.op[l.n - 1].tipo == TipoOpcionRadial::Menu);
}

// Paso 80: SCROLLS solo si el gestor lo pide (scrolls en el juego e impresora recordada), entre AL
// AZAR y MENÚ; nunca marcada al abrir.
static void prueba_scrolls() {
  const ListaRadial sin = radial_opciones(juego_magic(), magic_commander());
  for (int k = 0; k < sin.n; k++) COMPROBAR(sin.op[k].tipo != TipoOpcionRadial::Scrolls);
  const ListaRadial con = radial_opciones(juego_magic(), magic_commander(), true);
  COMPROBAR(con.n == sin.n + 1);
  COMPROBAR(con.op[con.n - 3].tipo == TipoOpcionRadial::AlAzar);
  COMPROBAR(con.op[con.n - 2].tipo == TipoOpcionRadial::Scrolls);
  COMPROBAR(con.op[con.n - 2].contador == -1 && con.op[con.n - 2].marcador == -1);
  COMPROBAR(con.op[con.n - 1].tipo == TipoOpcionRadial::Menu);
  Navegacion nav(juego_magic(), magic_commander());
  COMPROBAR(con.op[radial_inicial(con, nav)].tipo != TipoOpcionRadial::Scrolls);
}

static void prueba_inicial() {
  ConfigPartida c = magic_commander();
  Navegacion nav(juego_magic(), c);
  const ListaRadial l = radial_opciones(juego_magic(), c);
  COMPROBAR(radial_inicial(l, nav) == 0);
  nav.elegir_contador(MAGIC_VENENO);
  COMPROBAR(radial_inicial(l, nav) == 1);
  nav.elegir_contador(MAGIC_COMANDANTE);
  nav.elegir_rival(3);
  COMPROBAR(radial_inicial(l, nav) == 2);
}

// Con TURNOS (paso 59): PASAR, el primer atajo fijo (tras los marcadores), y marcado al abrir.
static void prueba_pasar() {
  ConfigPartida c = con_marcadores(magic_commander());
  c.turnos = true;
  const ListaRadial l = radial_opciones(juego_magic(), c);
  COMPROBAR(l.contadores == 3 && l.marcadores == 4 && l.n == 11 && l.atajos() == 8);
  COMPROBAR(l.op[7].tipo == TipoOpcionRadial::Pasar && l.op[7].contador == -1);
  COMPROBAR(l.op[8].tipo == TipoOpcionRadial::Dado && l.op[10].tipo == TipoOpcionRadial::Menu);
  COMPROBAR(radial_angulo_d(l, 7) == (2700 + 7 * 3600 / 11) % 3600);
  Navegacion nav(juego_magic(), c);
  nav.elegir_contador(MAGIC_VENENO);
  COMPROBAR(radial_inicial(l, nav) == 7);
  // Tocar por donde está, PASAR.
  const PuntoRadial pt = radial_posicion(l, 7);
  COMPROBAR(radial_toque(l, pt.x, pt.y) == 7);
  // Sin TURNOS, no está.
  const ListaRadial sin = radial_opciones(juego_magic(), magic_commander());
  for (int k = 0; k < sin.n; k++) COMPROBAR(sin.op[k].tipo != TipoOpcionRadial::Pasar);
}

// Paso 70.1: los marcadores inactivos no salen, y con "order" los contadores y los marcadores van
// en ese orden (el principal, el primero).
static void prueba_orden_y_activos() {
  DefinicionJuego d = juego_magic();
  for (int m = 0; m < d.n_marcadores; m++) d.marcadores[m].ajuste = {TipoAjuste::Activable, 0, 0, 1, 0};
  ConfigPartida c = magic_commander();   // ninguno activo
  ListaRadial l = radial_opciones(d, c);
  COMPROBAR(l.contadores == 3 && l.marcadores == 0 && l.n == 6);
  comprobar_atajos(l);
  c.marcadores = (1u << 1) | (1u << 3);   // la iniciativa y la bendición
  l = radial_opciones(d, c);
  COMPROBAR(l.marcadores == 2 && es_marcador(l.op[3], 1) && es_marcador(l.op[4], 3));
  // Con "order": VIDAS, BENDICIÓN, VENENO, INICIATIVA, IMPUESTO, COMANDANTE, MONARCA y el día.
  const ElementoJuego orden[] = {{TipoElemento::Contador, MAGIC_VIDAS}, {TipoElemento::Marcador, 3},
                                 {TipoElemento::Contador, MAGIC_VENENO}, {TipoElemento::Marcador, 1},
                                 {TipoElemento::Contador, MAGIC_IMPUESTO},
                                 {TipoElemento::Contador, MAGIC_COMANDANTE},
                                 {TipoElemento::Marcador, 0}, {TipoElemento::Marcador, 2}};
  for (const ElementoJuego &e : orden) d.orden[d.n_orden++] = e;
  l = radial_opciones(d, c);
  COMPROBAR(l.n == 8 && l.contadores == 3 && l.marcadores == 2);
  COMPROBAR(es_contador(l.op[0], MAGIC_VIDAS) && es_marcador(l.op[1], 3));
  COMPROBAR(es_contador(l.op[2], MAGIC_VENENO) && es_marcador(l.op[3], 1));
  COMPROBAR(es_contador(l.op[4], MAGIC_COMANDANTE) && l.op[5].tipo == TipoOpcionRadial::Dado);
  // La marcada al abrir busca el contador de la fila en toda la lista.
  Navegacion nav(d, c);
  nav.elegir_contador(MAGIC_COMANDANTE);
  COMPROBAR(radial_inicial(l, nav) == 4);
}

// Paso 72.2: sin el icono del contador cuando es el único activo.
static void prueba_un_contador() {
  static JuegoCargado s_catan;
  juego_de_fichero("pruebas/juegos/es/catan.json", s_catan);
  const DefinicionJuego &d = s_catan.def;
  // Catán con TURNOS: sus dos marcas, PASAR, DADO, AL AZAR y MENÚ; ningún contador.
  ConfigPartida c = config_de_serie(d);
  c.turnos = true;
  const ListaRadial l = radial_opciones(d, c);
  COMPROBAR(l.contadores == 0 && l.marcadores == 2 && l.n == 6);
  int pasar = -1, dado = -1, marcas = 0, azar = 0, menu = 0;
  for (int k = 0; k < l.n; k++) {
    switch (l.op[k].tipo) {
      case TipoOpcionRadial::Pasar: pasar = k; break;
      case TipoOpcionRadial::Dado: dado = k; break;
      case TipoOpcionRadial::Marcador: marcas++; break;
      case TipoOpcionRadial::AlAzar: azar++; break;
      case TipoOpcionRadial::Menu: menu++; break;
      case TipoOpcionRadial::Contador:
      case TipoOpcionRadial::Scrolls: COMPROBAR(false); break;
    }
  }
  COMPROBAR(pasar >= 0 && dado >= 0 && marcas == 2 && azar == 1 && menu == 1);
  // Al abrir: con PASAR, PASAR; sin TURNOS, ni PASAR ni contador: el DADO (no el primer marcador).
  const Navegacion nav(d, c);
  COMPROBAR(radial_inicial(l, nav) == pasar);
  const ListaRadial sin = radial_opciones(d, serie_sin_turnos(d));
  const Navegacion nav_sin(d, serie_sin_turnos(d));
  COMPROBAR(sin.n == 5 && sin.op[radial_inicial(sin, nav_sin)].tipo == TipoOpcionRadial::Dado);
  // Magic con solo VIDAS activo: tampoco sale VIDAS (VIDAS, aquí, el único contador).
  ConfigPartida m = magic_commander();
  m.ajustes[MAGIC_VENENO] = 0;
  m.ajustes[MAGIC_COMANDANTE] = 0;
  m.ajustes[MAGIC_IMPUESTO] = 0;
  const ListaRadial v = radial_opciones(juego_magic(), m);
  COMPROBAR(v.contadores == 0 && v.marcadores == 0 && v.n == 3);
  // Con dos activos, vuelven los dos.
  m.ajustes[MAGIC_VENENO] = 1;
  const ListaRadial dos = radial_opciones(juego_magic(), m);
  COMPROBAR(dos.contadores == 2 && es_contador(dos.op[0], MAGIC_VIDAS) &&
            es_contador(dos.op[1], MAGIC_VENENO));
}

// Paso 85.3: con 1 jugador, sin AL AZAR (no hay a quién sortear), y los de por rival, fuera; la
// marcada al abrir sigue siendo PASAR o el contador.
static void prueba_un_jugador() {
  static JuegoCargado juego;
  juego_de_fichero("pruebas/juegos/solitario.json", juego);
  const DefinicionJuego &d = juego.def;
  ConfigPartida c = config_de_serie(d);
  COMPROBAR(c.jugadores == 1 && c.ajustes[MAGIC_COMANDANTE] == 1);   // el comandante, en SÍ, y aun así
  c.turnos = true;
  const ListaRadial l = radial_opciones(d, c);
  bool hay_azar = false, hay_pasar = false, hay_dado = false;
  for (int k = 0; k < l.n; k++) {
    hay_azar = hay_azar || l.op[k].tipo == TipoOpcionRadial::AlAzar;
    hay_pasar = hay_pasar || l.op[k].tipo == TipoOpcionRadial::Pasar;
    hay_dado = hay_dado || l.op[k].tipo == TipoOpcionRadial::Dado;
    COMPROBAR(!es_contador(l.op[k], MAGIC_COMANDANTE));
  }
  COMPROBAR(!hay_azar && hay_pasar && hay_dado);
  COMPROBAR(l.op[l.n - 1].tipo == TipoOpcionRadial::Menu);
  Navegacion nav(d, c);
  COMPROBAR(l.op[radial_inicial(l, nav)].tipo == TipoOpcionRadial::Pasar);
  // Sin TURNOS, la del contador de la fila (VIDAS).
  c.turnos = false;
  const ListaRadial s = radial_opciones(d, c);
  COMPROBAR(es_contador(s.op[radial_inicial(s, nav)], MAGIC_VIDAS));
  // Con 2 jugadores, AL AZAR vuelve (y COMANDANTE).
  c.jugadores = 2;
  const ListaRadial dos = radial_opciones(d, c);
  bool azar2 = false, cmd2 = false;
  for (int k = 0; k < dos.n; k++) {
    azar2 = azar2 || dos.op[k].tipo == TipoOpcionRadial::AlAzar;
    cmd2 = cmd2 || es_contador(dos.op[k], MAGIC_COMANDANTE);
  }
  COMPROBAR(azar2 && cmd2);
}

int main() {
  prueba_un_jugador();
  prueba_un_contador();
  prueba_orden_y_activos();
  prueba_pasar();
  prueba_opciones_magic();
  prueba_opciones_publicados();
  prueba_angulos();
  prueba_discos();
  prueba_toque();
  prueba_inicial();
  prueba_tope();
  prueba_scrolls();
  return comprobar_resumen("prueba_radial");
}
