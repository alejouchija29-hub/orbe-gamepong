// prueba_historial.cpp — El historial de la partida (paso 60, app/historial): las líneas
// exactas, ida y vuelta, un corte a mitad de línea, un tipo desconocido, los rangos, la
// reserva, el orden de eliminación con un vuelve, TURNO ATRÁS (quitar el último PASAR), el
// cierre y que las líneas más largas caben. Desde el paso 71, los marcadores: su evento, la
// cabecera, el cierre ("marks") y lo que se apunta al reanudar.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "app/historial.h"
#include "comprobar.h"
#include "juego_magic.h"

static Evento s_ev[HISTORIAL_EVENTOS_MAX];

static Evento ev(TipoEvento t, int j, int c, int r, int d, int v, uint32_t s, int n) {
  Evento e;
  e.tipo = t;
  e.jugador = (int8_t)j;
  e.contador = (int8_t)c;
  e.rival = (int8_t)r;
  e.delta = d;
  e.valor = (int16_t)v;
  e.t_s = s;
  e.turno = (uint16_t)n;
  return e;
}

// Lo mismo, con el atacante deducido del turno (paso 68, "by":"turn").
static Evento ev_turno(Evento e) {
  e.por_turno = 1;
  return e;
}

static std::string linea(const Evento &e) {
  char b[HISTORIAL_LINEA_MAX];
  const size_t n = historial_linea_evento(e, b, sizeof b);
  return std::string(b, n);
}

// El fichero entero de h (como lo escribe el .ino).
static std::string fichero(const Historial &h) {
  std::string s;
  char b[HISTORIAL_CABECERA_MAX];
  s += std::string(b, historial_linea_cabecera(h.cabecera(), b, sizeof b));
  for (int i = 0; i < h.eventos(); i++) s += linea(h.evento(i));
  if (h.cerrado()) {
    char c[HISTORIAL_CIERRE_MAX];
    s += std::string(c, historial_linea_cierre(h.cierre(), c, sizeof c));
  }
  return s;
}

static Partida s_partida() {
  ConfigPartida c = config_de_serie(juego_magic());
  c.turnos = true;
  c.ajustes[MAGIC_IMPUESTO] = 0;   // sin impuesto, como la de serie hasta el paso 65
  return Partida(juego_magic(), c);
}

static void prueba_lineas() {
  COMPROBAR(linea(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, -1, -5, 35, 190, 3)) ==
            "{\"e\":\"change\",\"p\":0,\"c\":0,\"d\":-5,\"v\":35,\"t\":190,\"n\":3}\n");
  COMPROBAR(linea(ev(TipoEvento::Cambio, 0, MAGIC_COMANDANTE, 1, 3, 3, 724, 7)) ==
            "{\"e\":\"change\",\"p\":0,\"c\":3,\"o\":1,\"d\":3,\"v\":3,\"t\":724,\"n\":7}\n");
  COMPROBAR(linea(ev(TipoEvento::Efecto, 0, MAGIC_VIDAS, -1, -3, 37, 724, 7)) ==
            "{\"e\":\"effect\",\"p\":0,\"c\":0,\"d\":-3,\"v\":37,\"t\":724,\"n\":7}\n");
  COMPROBAR(linea(ev(TipoEvento::Pasar, 2, -1, -1, 112, 0, 836, 8)) ==
            "{\"e\":\"turn\",\"p\":2,\"dur\":112,\"t\":836,\"n\":8}\n");
  COMPROBAR(linea(ev(TipoEvento::Empieza, 1, -1, -1, 0, 0, 0, 1)) ==
            "{\"e\":\"first\",\"p\":1,\"t\":0,\"n\":1}\n");
  COMPROBAR(linea(ev(TipoEvento::Fuera, 3, 0, -1, 0, 0, 900, 9)) ==
            "{\"e\":\"out\",\"p\":3,\"c\":0,\"t\":900,\"n\":9}\n");
  // Paso 68: quién lo hace, en un atribuible (deducido del turno o elegido), el efecto y la caída.
  COMPROBAR(linea(ev_turno(ev(TipoEvento::Cambio, 2, MAGIC_VIDAS, 1, -4, 36, 700, 7))) ==
            "{\"e\":\"change\",\"p\":2,\"c\":0,\"o\":1,\"by\":\"turn\",\"d\":-4,\"v\":36,\"t\":700,\"n\":7}\n");
  COMPROBAR(linea(ev(TipoEvento::Cambio, 2, MAGIC_VENENO, 3, 2, 2, 701, 7)) ==
            "{\"e\":\"change\",\"p\":2,\"c\":1,\"o\":3,\"d\":2,\"v\":2,\"t\":701,\"n\":7}\n");
  COMPROBAR(linea(ev(TipoEvento::Efecto, 0, MAGIC_VIDAS, 1, -3, 37, 724, 7)) ==
            "{\"e\":\"effect\",\"p\":0,\"c\":0,\"o\":1,\"d\":-3,\"v\":37,\"t\":724,\"n\":7}\n");
  COMPROBAR(linea(ev_turno(ev(TipoEvento::Fuera, 3, 0, 1, 0, 0, 900, 9))) ==
            "{\"e\":\"out\",\"p\":3,\"c\":0,\"o\":1,\"by\":\"turn\",\"t\":900,\"n\":9}\n");
  Evento fin = ev(TipoEvento::Fin, -1, -1, -1, 0, 0, 1000, 10);
  fin.delta = 1;
  COMPROBAR(linea(fin) == "{\"e\":\"end\",\"result\":\"draw\",\"cause\":\"goal\",\"t\":1000,\"n\":10}\n");
  COMPROBAR(linea(ev(TipoEvento::Reanuda, -1, -1, -1, 0, 0, 5, 0)) ==
            "{\"e\":\"restore\",\"t\":5}\n");
  COMPROBAR(linea(ev(TipoEvento::Valor, 1, 3, 0, 0, 7, 5, 0)) ==
            "{\"e\":\"fix\",\"p\":1,\"c\":3,\"o\":0,\"v\":7,\"t\":5}\n");

  // La cabecera de Magic a 4, con TURNOS.
  CabeceraHistorial c = historial_cabecera(s_partida());
  c.n = 31;
  c.uid = 0x1a2b3c4d;
  char b[HISTORIAL_CABECERA_MAX];
  const size_t n = historial_linea_cabecera(c, b, sizeof b);
  const std::string esperada =
      "{\"orbe\":\"history\",\"format\":4,\"n\":31,\"uid\":\"1a2b3c4d\","
      "\"game\":\"magic\",\"version\":" + std::to_string(MAGIC_VERSION) +
      ",\"hash\":\"53768105\",\"name\":\"MAGIC\",\"players\":4,"
      "\"view\":0,\"turns\":true,\"counters\":[\"life\",\"poison\",\"tax\",\"commander\"],"
      "\"enabled\":[true,true,false,true],\"per_opponent\":[false,false,false,true],"
      "\"initial\":[40,0,0,0],\"primary\":0,"
      "\"colors\":[0,1,2,3],\"names\":[\"\",\"\",\"\",\"\"],"
      // Paso 71: todos los marcadores de Magic, con los que se juegan (de serie, ninguno).
      "\"markers\":[\"monarch\",\"initiative\",\"daynight\",\"blessing\"],"
      "\"marker_types\":[\"holder\",\"holder\",\"state\",\"flag\"],"
      "\"marker_enabled\":[false,false,false,false]}\n";
  COMPROBAR(std::string(b, n) == esperada);
  if (std::string(b, n) != esperada) std::printf("  cabecera: %s", b);

  // No cabe: vacía y 0.
  char chica[10];
  COMPROBAR(historial_linea_evento(ev(TipoEvento::Cambio, 0, 0, -1, -5, 35, 190, 3), chica,
                                   sizeof chica) == 0);
  COMPROBAR(chica[0] == '\0');
}

// Las líneas más largas que pueden salir caben en sus búferes.
static void prueba_largos() {
  const Evento peor = ev(TipoEvento::Cambio, 3, 5, 2, -1098, -99, 0xFFFFFFFFu, TURNOS_NUMERO_MAX);
  char b[HISTORIAL_LINEA_MAX];
  const size_t n = historial_linea_evento(peor, b, sizeof b);
  COMPROBAR(n > 0);
  std::printf("  evento más largo: %zu bytes (de %zu)\n", n, HISTORIAL_LINEA_MAX - 1);
  Cierre c;
  c.estado = EstadoCierre::SinAcabar;
  c.resultado.estado = EstadoPartida::Gana;
  c.resultado.ganador = 3;
  c.resultado.causa = CausaFin::Meta;
  c.empezo = 3;
  c.turnos = TURNOS_NUMERO_MAX;
  c.dur_s = 0xFFFFFFFFu;
  c.jugadores = 4;
  for (int j = 0; j < 4; j++) {
    c.fuera[j] = j;
    c.final_[j] = -99;
  }
  c.n_fuera = 4;
  char cb[HISTORIAL_CIERRE_MAX];
  // Paso 71: con 4 sí/no que tienen los 4 (lo más largo de "marks").
  c.n_marcadores = MARCADORES_MAX;
  for (int m = 0; m < MARCADORES_MAX; m++) {
    c.tipos_marcador[m] = TipoMarcador::SiNo;
    c.marcas[m] = 0x0F;
  }
  const size_t nc = historial_linea_cierre(c, cb, sizeof cb);
  COMPROBAR(nc > 0);
  std::printf("  cierre más largo: %zu bytes (de %zu)\n", nc, HISTORIAL_CIERRE_MAX - 1);
  // Paso 71: el evento de una marca más largo.
  Evento marca = ev(TipoEvento::Marcador, 3, MARCADORES_MAX - 1, 2, 0, -1, 0xFFFFFFFFu, TURNOS_NUMERO_MAX);
  char mb[HISTORIAL_LINEA_MAX];
  const size_t nm = historial_linea_evento(marca, mb, sizeof mb);
  COMPROBAR(nm > 0 && nm <= n);
  std::printf("  marcador más largo: %zu bytes (de %zu)\n", nm, HISTORIAL_LINEA_MAX - 1);
  CabeceraHistorial h;
  h.n = 99999999;
  h.uid = 0xFFFFFFFF;
  std::memset(h.juego, 'x', JUEGO_ID_MAX);
  std::memset(h.nombre, 'W', JUEGO_NOMBRE_MAX);
  h.version = 999999;
  h.jugadores = 4;
  h.disposicion = DISPOSICIONES - 1;
  h.n_contadores = CONTADORES_MAX;
  for (int k = 0; k < CONTADORES_MAX; k++) {
    std::memset(h.contadores[k], 'y', JUEGO_ID_MAX);
    h.inicios[k] = -99;
    h.activos[k] = false;
  }
  for (int j = 0; j < 4; j++) h.colores[j] = 7;
  // Paso 62: con los nombres más largos (7 letras cada uno).
  for (int j = 0; j < 4; j++) nombre_copiar(h.nombres[j], "WWWWWWW");
  char hb[HISTORIAL_CABECERA_MAX];
  const size_t nh = historial_linea_cabecera(h, hb, sizeof hb);
  COMPROBAR(nh > 0);
  std::printf("  cabecera más larga sin marcadores: %zu bytes (de %zu)\n", nh,
              HISTORIAL_CABECERA_MAX - 1);
  // Paso 71: contadores + marcadores <= 8 (ReglaJuego::RadialSlots): con 6 + 2 y con 4 + 4, los
  // ids de 15, "holder" (el tipo más largo) y "false".
  for (int nmar : {2, 4}) {
    CabeceraHistorial hm = h;
    hm.n_contadores = 8 - nmar;
    hm.n_marcadores = nmar;
    for (int m = 0; m < nmar; m++) {
      std::memset(hm.marcadores[m], 'z', JUEGO_ID_MAX);
      hm.tipos_marcador[m] = TipoMarcador::Marca;
      hm.marcadores_activos[m] = false;
    }
    const size_t nhm = historial_linea_cabecera(hm, hb, sizeof hb);
    COMPROBAR(nhm > 0);
    std::printf("  cabecera más larga con %d contadores y %d marcadores: %zu bytes (de %zu)\n",
                8 - nmar, nmar, nhm, HISTORIAL_CABECERA_MAX - 1);
  }
  std::printf("  fichero más grande: %zu bytes\n", HISTORIAL_FICHERO_MAX);
}

// Una partida corta, apuntada como lo hace el gestor.
// Paso 68: J2 empieza y le quita 5 a J1 en su turno (deducido); J3 hace 3 de comandante a J1
// (que le restan 3 vidas, con el mismo atacante) y tumba a J4 en su turno (deducido).
static void s_apuntar_partida(Historial &h, const Partida &p = s_partida()) {
  h.empezar(historial_cabecera(p));
  h.apuntar(ev(TipoEvento::Empieza, 1, -1, -1, 0, 0, 0, 1));
  h.apuntar(ev_turno(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, 1, -5, 35, 30, 1)));
  h.apuntar(ev(TipoEvento::Pasar, 2, -1, -1, 60, 0, 60, 2));
  h.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_COMANDANTE, 2, 3, 3, 90, 2));
  h.apuntar(ev(TipoEvento::Efecto, 0, MAGIC_VIDAS, 2, -3, 32, 90, 2));
  h.apuntar(ev_turno(ev(TipoEvento::Cambio, 3, MAGIC_VIDAS, 2, -40, 0, 100, 2)));
  h.apuntar(ev_turno(ev(TipoEvento::Fuera, 3, MAGIC_VIDAS, 2, 0, 0, 100, 2)));
}

static void prueba_ida_y_vuelta() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  s_apuntar_partida(h);
  COMPROBAR(h.activo());
  COMPROBAR(h.eventos() == 7);
  COMPROBAR(h.cambios() == 3);
  COMPROBAR(h.cambios_desde_pasar() == 2);
  COMPROBAR(h.con_algo());
  COMPROBAR(h.eliminado_en(3) == 6);
  const std::string f = fichero(h);

  static Evento otro[HISTORIAL_EVENTOS_MAX];
  Historial g;
  g.usar_bufer(otro, HISTORIAL_EVENTOS_MAX);
  const LecturaHistorial r = historial_leer(f.data(), f.size(), &juego_magic(), g);
  COMPROBAR(r.cabecera && !r.cierre && !r.resto && !r.formato_nuevo);
  COMPROBAR(r.eventos == 7);
  COMPROBAR(r.bytes == f.size());
  COMPROBAR(g.activo());
  COMPROBAR(g.escritos() == 7 && !g.reescribir());
  COMPROBAR(fichero(g) == f);
  COMPROBAR(historial_cabecera_casa(g.cabecera(), s_partida()));
  // Otra config no casa.
  ConfigPartida c3 = config_de_serie(juego_magic());
  c3.jugadores = 3;
  c3.turnos = true;
  COMPROBAR(!historial_cabecera_casa(g.cabecera(), Partida(juego_magic(), c3)));

  // Sin búfer, se cuentan igual.
  Historial sin;
  const LecturaHistorial rs = historial_leer(f.data(), f.size(), nullptr, sin);
  COMPROBAR(rs.cabecera && rs.eventos == 7 && sin.eventos() == 0 && !sin.activo());

  // Cortada a mitad de la última línea: se leen las 6 primeras y hay resto (reescribir).
  const std::string cortada = f.substr(0, f.size() - 10);
  const LecturaHistorial rc = historial_leer(cortada.data(), cortada.size(), &juego_magic(), g);
  COMPROBAR(rc.cabecera && rc.eventos == 6 && rc.resto);
  COMPROBAR(g.eventos() == 6 && g.reescribir());

  // Un tipo desconocido a mitad: se para ahí.
  std::string mala = f;
  const size_t p = mala.find("\"e\":\"turn\"") + 4;
  mala.replace(p, 6, "\"skip\"");
  const LecturaHistorial rm = historial_leer(mala.data(), mala.size(), &juego_magic(), g);
  COMPROBAR(rm.eventos == 2 && rm.resto);

  // Un valor fuera del rango del contador (con la definición): se para.
  std::string rango = f;
  rango.replace(rango.find("\"v\":3,"), 6, "\"v\":100,");
  COMPROBAR(historial_leer(rango.data(), rango.size(), &juego_magic(), g).eventos == 3);
  // Sin la definición vale (100 está en JUEGO_VALOR_MIN..MAX).
  COMPROBAR(historial_leer(rango.data(), rango.size(), nullptr, g).eventos == 7);
  // Un rival igual al jugador, no.
  std::string rival = f;
  rival.replace(rival.find("\"o\":2"), 5, "\"o\":0");
  COMPROBAR(historial_leer(rival.data(), rival.size(), nullptr, g).eventos == 3);
  // El tiempo no baja.
  std::string tiempo = f;
  tiempo.replace(tiempo.find("\"t\":90,"), 7, "\"t\":10,");
  COMPROBAR(historial_leer(tiempo.data(), tiempo.size(), nullptr, g).eventos == 3);
  // Salvo en un reanuda.
  Historial h2;
  static Evento ev2[64];
  h2.usar_bufer(ev2, 64);
  h2.empezar(historial_cabecera(s_partida()));
  h2.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, -1, -1, 39, 50, 0));
  h2.apuntar(ev(TipoEvento::Reanuda, -1, -1, -1, 0, 0, 40, 0));
  const std::string f2 = fichero(h2);
  COMPROBAR(historial_leer(f2.data(), f2.size(), nullptr, g).eventos == 2);
  // Paso 68: quién lo hace. "by" sin "o", no; en uno por rival, no; "o" en uno que no es
  // atribuible (IMPUESTO), con la definición, no (sin ella, sí); "by" que no es "turn", no.
  const auto eventos_con = [&](const char *de, const char *a, const DefinicionJuego *d) {
    std::string x = f;
    const size_t i = x.find(de);
    if (i == std::string::npos) return -1;
    x.replace(i, std::strlen(de), a);
    return historial_leer(x.data(), x.size(), d, g).eventos;
  };
  COMPROBAR(eventos_con("\"o\":1,\"by\":\"turn\",", "\"by\":\"turn\",", &juego_magic()) == 1);
  COMPROBAR(eventos_con("\"c\":3,\"o\":2,", "\"c\":3,\"o\":2,\"by\":\"turn\",", &juego_magic()) == 3);
  COMPROBAR(eventos_con("\"c\":3,\"o\":2,", "\"c\":3,", &juego_magic()) == 3);
  COMPROBAR(eventos_con("\"c\":0,\"o\":1,", "\"c\":2,\"o\":1,", &juego_magic()) == 1);
  COMPROBAR(eventos_con("\"c\":0,\"o\":1,", "\"c\":2,\"o\":1,", nullptr) == 7);
  COMPROBAR(eventos_con("\"by\":\"turn\"", "\"by\":\"drag\"", nullptr) == 1);
  // Lo leído es lo apuntado: el atacante deducido y quién tumba a quién.
  COMPROBAR(historial_leer(f.data(), f.size(), &juego_magic(), g).eventos == 7);
  COMPROBAR(g.evento(1).rival == 1 && g.evento(1).por_turno == 1);
  COMPROBAR(g.evento(4).tipo == TipoEvento::Efecto && g.evento(4).rival == 2 && g.evento(4).por_turno == 0);
  COMPROBAR(g.evento(6).tipo == TipoEvento::Fuera && g.evento(6).rival == 2 && g.evento(6).por_turno == 1);
  // Un jugador de más (Magic a 4: el 4 no existe).
  std::string jug = f;
  jug.replace(jug.find("\"p\":3"), 5, "\"p\":4");
  COMPROBAR(historial_leer(jug.data(), jug.size(), nullptr, g).eventos == 5);
  // Un formato anterior (paso 66: sin compatibilidad): nada, y no es "nuevo".
  std::string viejo = f;
  viejo.replace(viejo.find("\"format\":4"), 10, "\"format\":3");
  const LecturaHistorial rv = historial_leer(viejo.data(), viejo.size(), nullptr, g);
  COMPROBAR(!rv.cabecera && !rv.formato_nuevo && rv.eventos == 0);
  // Un formato nuevo: nada.
  std::string nuevo = f;
  nuevo.replace(nuevo.find("\"format\":4"), 10, "\"format\":5");
  const LecturaHistorial rn = historial_leer(nuevo.data(), nuevo.size(), nullptr, g);
  COMPROBAR(!rn.cabecera && rn.formato_nuevo && rn.eventos == 0 && !g.activo());
  // Basura: nada.
  COMPROBAR(!historial_leer("hola\n", 5, nullptr, g).cabecera);
}

// Paso 62: los nombres en la cabecera ("" el que no tiene; desde el formato 3, siempre), se
// leen y se validan.
static void prueba_nombres() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  s_apuntar_partida(h);
  const std::string sin = fichero(h);
  COMPROBAR(sin.find(",\"names\":[\"\",\"\",\"\",\"\"],") != std::string::npos);
  ConfigPartida c = s_partida().config();   // la de s_partida(), con nombres
  nombre_copiar(c.nombres[0], "ANA");
  nombre_copiar(c.nombres[2], "LUIS 2");
  const Partida p(juego_magic(), c);
  s_apuntar_partida(h, p);
  const std::string con = fichero(h);
  COMPROBAR(con.find(",\"names\":[\"ANA\",\"\",\"LUIS 2\",\"\"],") != std::string::npos);
  static Evento otro[HISTORIAL_EVENTOS_MAX];
  Historial g;
  g.usar_bufer(otro, HISTORIAL_EVENTOS_MAX);
  const LecturaHistorial r = historial_leer(con.data(), con.size(), &juego_magic(), g);
  COMPROBAR(r.cabecera && r.eventos == 7);
  COMPROBAR(igual(g.cabecera().nombres[0], "ANA") && igual(g.cabecera().nombres[2], "LUIS 2"));
  COMPROBAR(fichero(g) == con);
  // Casa igual con otros nombres (no se miran).
  COMPROBAR(historial_cabecera_casa(g.cabecera(), s_partida()));
  // Uno que no vale, o de más o de menos: no se lee la cabecera.
  for (const char *malo : {"\"ana\"", "\"ABCDEFGH\"", "3", "\" ANA\""}) {
    std::string m = con;
    m.replace(m.find("\"ANA\""), 5, malo);
    COMPROBAR(!historial_leer(m.data(), m.size(), nullptr, g).cabecera);
  }
  std::string corta = con;
  corta.replace(corta.find(",\"\"],\"markers\""), 5, "]");
  COMPROBAR(!historial_leer(corta.data(), corta.size(), nullptr, g).cabecera);
}

static int s_avisos = 0;
static void s_aviso(void *ctx) {
  s_avisos++;
  const Historial *h = static_cast<const Historial *>(ctx);
  COMPROBAR(h->cerrado() && !h->activo());
}

static void prueba_cierre() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  h.al_cerrar(s_aviso, &h);
  s_apuntar_partida(h);
  // J4 vuelve (CORREGIR) y vuelve a caer, después J2.
  h.apuntar(ev(TipoEvento::Vuelve, 3, MAGIC_VIDAS, -1, 0, 0, 110, 2));
  h.apuntar(ev(TipoEvento::Fuera, 1, MAGIC_VIDAS, -1, 0, 0, 120, 2));
  h.apuntar(ev(TipoEvento::Fuera, 3, MAGIC_VIDAS, -1, 0, 0, 130, 2));
  COMPROBAR(h.eliminado_en(3) == 9);
  Partida p = s_partida();
  p.sumar(1, p.principal(), -40);
  p.sumar(3, p.principal(), -40);
  p.sumar(2, p.principal(), -40);   // J3 ha perdido sin Fuera apuntado: al final
  const Cierre c = historial_hacer_cierre(h, p, EstadoCierre::Acabada, 1, 2, 130);
  COMPROBAR(c.n_fuera == 3 && c.fuera[0] == 1 && c.fuera[1] == 3 && c.fuera[2] == 2);
  COMPROBAR(c.resultado.estado == EstadoPartida::Gana && c.resultado.ganador == 0);
  COMPROBAR(c.final_[0] == 40 && c.final_[1] == 0);
  s_avisos = 0;
  h.cerrar(c);
  COMPROBAR(s_avisos == 1);
  COMPROBAR(!h.activo() && h.cerrado());
  h.cerrar(c);   // ya cerrado: nada
  COMPROBAR(s_avisos == 1);
  char b[HISTORIAL_CIERRE_MAX];
  historial_linea_cierre(c, b, sizeof b);
  COMPROBAR(igual(b, "{\"e\":\"close\",\"status\":\"finished\",\"result\":\"win\",\"p\":0,"
                     "\"cause\":\"last_standing\",\"out\":[1,3,2],\"first\":1,\"turns\":2,"
                     "\"dur\":130,\"final\":[40,0,0,0],\"marks\":[null,null,null,[]]}\n"));
  const std::string f = fichero(h);
  static Evento otro[HISTORIAL_EVENTOS_MAX];
  Historial g;
  g.usar_bufer(otro, HISTORIAL_EVENTOS_MAX);
  const LecturaHistorial r = historial_leer(f.data(), f.size(), &juego_magic(), g);
  COMPROBAR(r.cabecera && r.cierre && !r.resto && r.eventos == 10);
  COMPROBAR(!g.activo() && g.cerrado());
  COMPROBAR(g.cierre().n_fuera == 3 && g.cierre().empezo == 1 && g.cierre().dur_s == 130);
  COMPROBAR(fichero(g) == f);
  // Nada detrás del cierre.
  const std::string mas = f + linea(ev(TipoEvento::Corregir, -1, -1, -1, 0, 0, 140, 2));
  COMPROBAR(historial_leer(mas.data(), mas.size(), nullptr, g).resto);
  // Sin activo, no se apunta nada.
  COMPROBAR(!h.apuntar(ev(TipoEvento::Corregir, -1, -1, -1, 0, 0, 140, 2)));
}

static void prueba_turno_atras() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  s_apuntar_partida(h);
  h.marcar_escritos(5);   // los 5 primeros ya en la flash (el Pasar, el 3)
  COMPROBAR(!h.reescribir());
  COMPROBAR(h.deshacer_pasar() == 2);   // dos Cambio detrás del Pasar
  COMPROBAR(h.eventos() == 2);
  COMPROBAR(h.escritos() == 2 && h.reescribir());
  COMPROBAR(h.eliminado_en(3) == -1);
  COMPROBAR(h.deshacer_pasar() == -1);  // ya no hay Pasar
  COMPROBAR(h.eventos() == 2);
  h.marcar_escritos(2);
  COMPROBAR(!h.reescribir());
  // Sin nada escrito detrás, no hay que reescribir.
  h.apuntar(ev(TipoEvento::Pasar, 2, -1, -1, 60, 0, 60, 2));
  h.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, -1, -1, 34, 70, 2));
  COMPROBAR(h.deshacer_pasar() == 1 && !h.reescribir() && h.eventos() == 2);
}

static void prueba_reserva() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  h.empezar(historial_cabecera(s_partida()));
  int n = 0;
  while (h.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, -1, -1, 39, 1, 0))) n++;
  COMPROBAR(n == HISTORIAL_EVENTOS_MAX - HISTORIAL_RESERVA);
  COMPROBAR(h.lleno());
  COMPROBAR(!h.apuntar(ev(TipoEvento::Pasar, 1, -1, -1, 1, 0, 2, 2)));
  COMPROBAR(h.apuntar(ev(TipoEvento::Fuera, 1, 0, -1, 0, 0, 2, 0)));
  COMPROBAR(h.apuntar(ev(TipoEvento::Fin, 0, -1, -1, 0, 0, 2, 0)));
  int resto = 0;
  while (h.apuntar(ev(TipoEvento::Valor, 0, 0, -1, 0, 1, 3, 0))) resto++;
  COMPROBAR(h.eventos() == HISTORIAL_EVENTOS_MAX);
  COMPROBAR(resto == HISTORIAL_RESERVA - 2);
  // Sin búfer, nada.
  Historial sin;
  sin.empezar(historial_cabecera(s_partida()));
  COMPROBAR(!sin.activo() && !sin.apuntar(ev(TipoEvento::Corregir, -1, -1, -1, 0, 0, 0, 0)));
}

static void prueba_texto() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  s_apuntar_partida(h);
  char b[96];
  COMPROBAR(historial_texto(h, 1, juego_magic(), b, sizeof b) == 1);
  COMPROBAR(igual(b, "J2 > J1 VIDAS -5 (turno), T1, 0:30"));
  COMPROBAR(historial_texto(h, 3, juego_magic(), b, sizeof b) == 2);
  COMPROBAR(igual(b, "J3 > J1 CMDR +3 (VIDAS 32), T2, 1:30"));
  COMPROBAR(historial_texto(h, 2, juego_magic(), b, sizeof b) == 1);
  COMPROBAR(igual(b, "pasa a J3 (T2), turno 1:00"));
  COMPROBAR(historial_texto(h, 6, juego_magic(), b, sizeof b) == 1);
  COMPROBAR(igual(b, "fuera J4 por J3 (turno), T2, 1:40"));
  COMPROBAR(historial_texto(h, 99, juego_magic(), b, sizeof b) == 0);
  historial_duracion(3723, b, sizeof b);
  COMPROBAR(igual(b, "1:02:03"));
}

// Reanudar (paso 60.4): un Reanuda y un Valor por casilla que no casa con lo apuntado.
static void prueba_reanudar() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  s_apuntar_partida(h);   // J1 a 32 (Efecto), J1 CMDR de J3 a 3, J4 a 0
  Partida p = s_partida();
  p.sumar(0, p.principal(), -5);                 // 35, y el comandante resta 3: 32
  p.sumar(0, {MAGIC_COMANDANTE, 2}, 3);          // 3: casa
  p.sumar(3, p.principal(), -40);                // 0: casa
  COMPROBAR(historial_valor(h, 0, MAGIC_VIDAS, -1, 40) == 32);
  COMPROBAR(historial_valor(h, 0, MAGIC_COMANDANTE, 2, 0) == 3);
  COMPROBAR(historial_valor(h, 1, MAGIC_VIDAS, -1, 40) == 40);
  const int antes = h.eventos();
  COMPROBAR(historial_reanudar(h, p, 200, 2) == 0);
  COMPROBAR(h.eventos() == antes + 1 && h.evento(antes).tipo == TipoEvento::Reanuda);
  // Lo que no llegó a la flash: J2 a 35 y su veneno a 2.
  p.sumar(1, p.principal(), -5);
  p.sumar(1, {MAGIC_VENENO, -1}, 2);
  COMPROBAR(historial_reanudar(h, p, 300, 2) == 2);
  const Evento &v = h.evento(h.eventos() - 2);
  COMPROBAR(v.tipo == TipoEvento::Valor && v.jugador == 1 && v.contador == MAGIC_VIDAS && v.valor == 35);
  COMPROBAR(historial_valor(h, 1, MAGIC_VENENO, -1, 0) == 2);
  // Y ya casan.
  COMPROBAR(historial_reanudar(h, p, 400, 2) == 0);
}

// Paso 71: los marcadores. Magic a 4 con los 4 activos: MONARCA (0) e INICIATIVA (1) son marcas,
// DIA Y NOCHE (2) un estado y BENDICION (3) un sí/no.
static Partida s_partida_marcas() {
  ConfigPartida c = con_marcadores(s_partida().config());
  return Partida(juego_magic(), c);
}

static Evento ev_marca(int m, int j, int de, int v, uint32_t s, int n) {
  return ev(TipoEvento::Marcador, j, m, de, 0, v, s, n);
}

static void prueba_marcadores() {
  // Las líneas: cada tipo con lo suyo.
  COMPROBAR(linea(ev_marca(0, 2, 0, -1, 50, 3)) == "{\"e\":\"marker\",\"m\":0,\"p\":2,\"from\":0,\"t\":50,\"n\":3}\n");
  COMPROBAR(linea(ev_marca(0, 2, -1, -1, 50, 3)) == "{\"e\":\"marker\",\"m\":0,\"p\":2,\"t\":50,\"n\":3}\n");
  COMPROBAR(linea(ev_marca(1, -1, 1, -1, 51, 0)) == "{\"e\":\"marker\",\"m\":1,\"from\":1,\"t\":51}\n");
  COMPROBAR(linea(ev_marca(2, -1, -1, 1, 52, 3)) == "{\"e\":\"marker\",\"m\":2,\"v\":1,\"t\":52,\"n\":3}\n");
  COMPROBAR(linea(ev_marca(2, -1, -1, -1, 53, 3)) == "{\"e\":\"marker\",\"m\":2,\"t\":53,\"n\":3}\n");
  COMPROBAR(linea(ev_marca(3, 2, -1, 1, 54, 3)) == "{\"e\":\"marker\",\"m\":3,\"p\":2,\"v\":1,\"t\":54,\"n\":3}\n");

  // La cabecera, con los que se juegan.
  const Partida p = s_partida_marcas();
  const CabeceraHistorial c = historial_cabecera(p);
  COMPROBAR(c.n_marcadores == 4 && c.marcadores_activos[0] && c.marcadores_activos[3]);
  COMPROBAR(c.tipos_marcador[2] == TipoMarcador::Estado && igual(c.marcadores[3], "blessing"));
  // Paso 72: otros activos (contadores o marcadores) siguen siendo la misma partida: se cambian en
  // la pausa › CONTADORES. Otros inicios, no.
  COMPROBAR(historial_cabecera_casa(c, p));
  COMPROBAR(historial_cabecera_casa(c, s_partida()));
  {
    ConfigPartida otra = p.config();
    otra.ajustes[MAGIC_IMPUESTO] = !otra.ajustes[MAGIC_IMPUESTO];
    COMPROBAR(historial_cabecera_casa(c, Partida(juego_magic(), otra)));
    otra.ajustes[MAGIC_VIDAS] = 30;
    COMPROBAR(!historial_cabecera_casa(c, Partida(juego_magic(), otra)));
  }

  // Ida y vuelta: una partida con todo, cerrada con sus marcas.
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  h.empezar(c);
  h.apuntar(ev(TipoEvento::Empieza, 1, -1, -1, 0, 0, 0, 1));
  h.apuntar(ev_marca(0, 1, -1, -1, 10, 1));    // J2 es el monarca
  h.apuntar(ev_marca(2, -1, -1, 0, 20, 1));    // día
  h.apuntar(ev_marca(3, 2, -1, 1, 30, 1));     // J3 con la bendición
  h.apuntar(ev_marca(0, 3, 1, -1, 40, 1));     // el monarca, de J2 a J4
  h.apuntar(ev_marca(2, -1, -1, 1, 50, 1));    // noche
  h.apuntar(ev_marca(3, 0, -1, 1, 60, 1));     // J1 también
  h.apuntar(ev_marca(3, 2, -1, 0, 70, 1));     // J3 ya no
  h.apuntar(ev_marca(1, 0, -1, -1, 80, 1));    // J1 con la iniciativa
  h.apuntar(ev_marca(1, -1, 0, -1, 90, 1));    // y nadie
  COMPROBAR(h.con_algo());
  const EstadoMarcadores dice = historial_estado_marcadores(h, juego_magic());
  COMPROBAR(dice.v[0] == 3 && dice.v[1] == MARCADOR_NADIE && dice.v[2] == 1 && dice.v[3] == 0x01);
  h.cerrar(historial_hacer_cierre(h, p, EstadoCierre::SinAcabar, 1, 1, 100, &dice));
  COMPROBAR(h.cierre().n_marcadores == 4 && h.cierre().marcas[0] == 3);
  const std::string f = fichero(h);
  COMPROBAR(f.find(",\"marks\":[3,null,1,[0]]}\n") != std::string::npos);
  static Evento otro[HISTORIAL_EVENTOS_MAX];
  Historial g;
  g.usar_bufer(otro, HISTORIAL_EVENTOS_MAX);
  const LecturaHistorial r = historial_leer(f.data(), f.size(), &juego_magic(), g);
  COMPROBAR(r.cabecera && r.cierre && !r.resto && r.eventos == 10);
  COMPROBAR(fichero(g) == f);
  COMPROBAR(g.cabecera().n_marcadores == 4 && g.cierre().marcas[3] == 0x01);
  COMPROBAR(g.evento(1).tipo == TipoEvento::Marcador && g.evento(1).contador == 0 &&
            g.evento(1).jugador == 1 && g.evento(1).rival == -1 && g.evento(1).valor == -1);
  COMPROBAR(g.evento(4).rival == 1 && g.evento(4).jugador == 3);
  // Sin cierre, los marcadores salen de los eventos.
  COMPROBAR(historial_estado_marcadores(g, juego_magic()) == dice);

  // Las que no valen: se para en esa línea (los eventos de delante, sí).
  const auto eventos_con = [&](const char *de, const char *a) {
    std::string x = f;
    const size_t i = x.find(de);
    if (i == std::string::npos) return -1;
    x.replace(i, std::strlen(de), a);
    return historial_leer(x.data(), x.size(), &juego_magic(), g).eventos;
  };
  COMPROBAR(eventos_con("\"m\":0,\"p\":1,", "\"m\":4,\"p\":1,") == 1);           // m fuera
  COMPROBAR(eventos_con("\"m\":0,\"p\":3,\"from\":1", "\"m\":0,\"p\":3,\"from\":3") == 4);   // p == from
  COMPROBAR(eventos_con("\"m\":0,\"p\":1,", "\"m\":0,\"p\":1,\"v\":0,") == 1);   // una marca con v
  COMPROBAR(eventos_con("\"m\":1,\"from\":0,", "\"m\":1,") == 9);                 // ni p ni from
  COMPROBAR(eventos_con("\"m\":2,\"v\":0", "\"m\":2,\"v\":2") == 2);              // DIA Y NOCHE: 0 y 1
  COMPROBAR(eventos_con("\"m\":2,\"v\":0", "\"m\":2,\"p\":0,\"v\":0") == 2);    // un estado con p
  COMPROBAR(eventos_con("\"m\":3,\"p\":2,\"v\":1", "\"m\":3,\"p\":2,\"v\":2") == 3);   // sí/no: 0 o 1
  COMPROBAR(eventos_con("\"m\":3,\"p\":2,\"v\":1", "\"m\":3,\"v\":1") == 3);    // sí/no sin p
  COMPROBAR(eventos_con("\"m\":3,\"p\":2,\"v\":1", "\"m\":3,\"p\":4,\"v\":1") == 3);   // J5
  // Sin la definición, un estado admite hasta MARCADOR_VALORES_MAX valores.
  {
    std::string x = f;
    x.replace(x.find("\"m\":2,\"v\":0"), 11, "\"m\":2,\"v\":3");
    COMPROBAR(historial_leer(x.data(), x.size(), nullptr, g).eventos == 10);
  }
  // Paso 72: marker_enabled es «al empezar»: el evento y la marca del cierre de uno apagado al
  // empezar (encendido en la pausa) valen.
  {
    std::string x = f;
    const char *a = "\"marker_enabled\":[true,true,true,true]";
    x.replace(x.find(a), std::strlen(a), "\"marker_enabled\":[true,true,true,false]");
    const LecturaHistorial rx = historial_leer(x.data(), x.size(), nullptr, g);
    COMPROBAR(rx.cabecera && rx.eventos == 10 && rx.cierre && !rx.resto);
  }
  // La cabecera: las tres listas, del mismo largo, y tipos que existen.
  for (const auto &m : {std::pair<const char *, const char *>{"\"flag\"]", "\"flags\"]"},
                        {"\"blessing\"]", "\"blessing\",\"otro\"]"},
                        {",\"marker_types\":[\"holder\",\"holder\",\"state\",\"flag\"]", ""}}) {
    std::string x = f;
    x.replace(x.find(m.first), std::strlen(m.first), m.second);
    COMPROBAR(!historial_leer(x.data(), x.size(), nullptr, g).cabecera);
  }
  // El cierre: "marks" del largo de los marcadores, y con lo suyo cada uno.
  for (const auto &m : {std::pair<const char *, const char *>{"[3,null,1,[0]]", "[3,null,1]"},
                        {"[3,null,1,[0]]", "[3,null,1,0]"},
                        {"[3,null,1,[0]]", "[4,null,1,[0]]"},
                        {"[3,null,1,[0]]", "[3,null,1,[0,0]]"},
                        {",\"marks\":[3,null,1,[0]]", ""}}) {
    std::string x = f;
    x.replace(x.find(m.first), std::strlen(m.first), m.second);
    const LecturaHistorial rx = historial_leer(x.data(), x.size(), nullptr, g);
    COMPROBAR(rx.eventos == 10 && !rx.cierre && rx.resto);
  }
  // Un juego sin marcadores: ni "markers" en la cabecera ni "marks" en el cierre.
  CabeceraHistorial sin = c;
  sin.n_marcadores = 0;
  char b[HISTORIAL_CABECERA_MAX];
  historial_linea_cabecera(sin, b, sizeof b);
  COMPROBAR(std::strstr(b, "marker") == nullptr && std::strstr(b, "\"names\":[\"\",\"\",\"\",\"\"]}\n") != nullptr);
  Cierre cs = h.cierre();
  cs.n_marcadores = 0;
  char cb[HISTORIAL_CIERRE_MAX];
  historial_linea_cierre(cs, cb, sizeof cb);
  COMPROBAR(std::strstr(cb, "marks") == nullptr);

  // El Serial.
  char t[96];
  COMPROBAR(historial_texto(h, 4, juego_magic(), t, sizeof t) == 1);
  COMPROBAR(igual(t, "MONARCA a J4 (de J2), T1, 0:40"));
  historial_texto(h, 9, juego_magic(), t, sizeof t);
  COMPROBAR(igual(t, "INICIATIVA a nadie (de J1), T1, 1:30"));
  historial_texto(h, 5, juego_magic(), t, sizeof t);
  COMPROBAR(igual(t, "DIA Y NOCHE = NOCHE, T1, 0:50"));
  historial_texto(h, 3, juego_magic(), t, sizeof t);
  COMPROBAR(igual(t, "BENDICION J3 si, T1, 0:30"));

  // Reanudar: lo guardado manda. Un marcador por cada uno que no casa (en un sí/no, uno por
  // jugador), y luego ya casan.
  Historial a;
  a.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  a.empezar(c);
  a.apuntar(ev_marca(0, 1, -1, -1, 10, 1));
  EstadoMarcadores guardado = historial_estado_marcadores(a, juego_magic());
  COMPROBAR(historial_marcadores(a, juego_magic(), guardado, 20, 1) == 0);
  guardado.v[0] = 2;      // el monarca pasó a J3 y no llegó a la flash
  guardado.v[2] = 0;      // ni el día
  guardado.v[3] = 0x05;   // ni la bendición de J1 y J3
  const int antes = a.eventos();
  COMPROBAR(historial_marcadores(a, juego_magic(), guardado, 20, 1) == 4);
  COMPROBAR(a.evento(antes).contador == 0 && a.evento(antes).jugador == 2 && a.evento(antes).rival == 1);
  COMPROBAR(a.evento(antes + 1).contador == 2 && a.evento(antes + 1).valor == 0);
  COMPROBAR(a.evento(antes + 2).contador == 3 && a.evento(antes + 2).jugador == 0 && a.evento(antes + 2).valor == 1);
  COMPROBAR(historial_estado_marcadores(a, juego_magic()) == guardado);
  COMPROBAR(historial_marcadores(a, juego_magic(), guardado, 30, 1) == 0);
  // Quitado al reanudar: el estado sin "v", la marca a nadie.
  guardado.v[0] = MARCADOR_NADIE;
  guardado.v[2] = MARCADOR_SIN_VALOR;
  COMPROBAR(historial_marcadores(a, juego_magic(), guardado, 40, 1) == 2);
  COMPROBAR(linea(a.evento(a.eventos() - 2)) == "{\"e\":\"marker\",\"m\":0,\"from\":2,\"t\":40,\"n\":1}\n");
  COMPROBAR(linea(a.evento(a.eventos() - 1)) == "{\"e\":\"marker\",\"m\":2,\"t\":40,\"n\":1}\n");
  // Como un cambio, la reserva no lo deja.
  Historial lleno;
  lleno.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  lleno.empezar(c);
  while (lleno.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, -1, -1, 39, 1, 0))) {
  }
  COMPROBAR(!lleno.apuntar(ev_marca(0, 1, -1, -1, 2, 0)));
}

// El historial de ejemplo del protocolo (protocolo/datos/partida_1.jsonl: lo usan las
// conversaciones de referencia y la placa simulada de la web): una partida corta cerrada, tal
// cual va a la flash. Tiene que ser lo que sale de aquí; con ESCRIBIR_EJEMPLO=1 en el entorno,
// se escribe de nuevo (y entonces hay que rehacer protocolo/conversaciones/04_historial.txt).
static void prueba_ejemplo() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  // Paso 62 (decisión D9): con nombres (J1 ANA, J3 LUIS; J2 y J4 sin él).
  ConfigPartida cn = s_partida().config();   // Magic a 4 con TURNOS, sin impuesto
  nombre_copiar(cn.nombres[0], "ANA");
  nombre_copiar(cn.nombres[2], "LUIS");
  // Paso 71: con MONARCA y DIA Y NOCHE activos; J3 se hace monarca y se hace de día.
  cn.marcadores = 0x05;
  s_apuntar_partida(h, Partida(juego_magic(), cn));
  h.apuntar(ev_marca(0, 2, -1, -1, 110, 2));
  h.apuntar(ev_marca(2, -1, -1, 0, 120, 2));
  h.poner_numero(1, 0x1a2b3c4d);
  Partida p(juego_magic(), cn);
  p.sumar(0, p.principal(), -5);
  p.sumar(0, {MAGIC_COMANDANTE, 2}, 3);
  p.sumar(3, p.principal(), -40);
  const EstadoMarcadores marcas = historial_estado_marcadores(h, juego_magic());
  h.cerrar(historial_hacer_cierre(h, p, EstadoCierre::SinAcabar, 1, 2, 130, &marcas));
  const std::string t = fichero(h);
  const char *ruta = "protocolo/datos/partida_1.jsonl";
  if (std::getenv("ESCRIBIR_EJEMPLO") != nullptr) {
    FILE *w = std::fopen(ruta, "wb");
    if (w != nullptr) {
      std::fwrite(t.data(), 1, t.size(), w);
      std::fclose(w);
    }
  }
  std::string leido;
  FILE *r = std::fopen(ruta, "rb");
  if (r != nullptr) {
    char c[4096];
    size_t n;
    while ((n = std::fread(c, 1, sizeof c, r)) > 0) leido.append(c, n);
    std::fclose(r);
  }
  COMPROBAR(leido == t);
  if (leido != t) std::printf("  %s no es lo que sale (ESCRIBIR_EJEMPLO=1 lo rehace)\n", ruta);
}

// Paso 85.2 y 85.3: una partida de un jugador (pruebas/juegos/solitario.json: de 1 a 4, de serie 1):
// la cabecera lleva "players":1 y "view":6 (SOLO), se lee igual y casa con su partida; y su cierre
// ("loss" con "p":0) y el evento del fin.
static void prueba_un_jugador() {
  static JuegoCargado juego;
  juego_de_fichero("pruebas/juegos/solitario.json", juego);
  const DefinicionJuego &d = juego.def;
  ConfigPartida c = config_de_serie(d);
  c.turnos = true;
  COMPROBAR(c.jugadores == 1 && c.disposicion == Disposicion::Solo);
  const Partida p(d, c);
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  h.empezar(historial_cabecera(p));
  h.apuntar(ev(TipoEvento::Empieza, 0, -1, -1, 0, 0, 0, 1));
  h.apuntar(ev(TipoEvento::Cambio, 0, 0, -1, -5, 35, 30, 1));
  const std::string f = fichero(h);
  COMPROBAR(f.find("\"players\":1,\"view\":6,") != std::string::npos);
  static Evento otro[HISTORIAL_EVENTOS_MAX];
  Historial g;
  g.usar_bufer(otro, HISTORIAL_EVENTOS_MAX);
  const LecturaHistorial r = historial_leer(f.data(), f.size(), &d, g);
  COMPROBAR(r.cabecera && !r.resto && r.eventos == 2);
  COMPROBAR(g.cabecera().jugadores == 1 && fichero(g) == f);
  COMPROBAR(historial_cabecera_casa(g.cabecera(), p));
  // Con 1 jugador la única vista que vale es SOLO.
  ConfigPartida otra_vista = c;
  otra_vista.disposicion = Disposicion::Foco;
  COMPROBAR(config_normalizada(d, otra_vista).disposicion == Disposicion::Solo);
  // 0 jugadores o una vista que no existe: no se lee la cabecera.
  std::string mala = f;
  mala.replace(mala.find("\"players\":1"), 11, "\"players\":0");
  COMPROBAR(!historial_leer(mala.data(), mala.size(), &d, g).cabecera);
  mala = f;
  mala.replace(mala.find("\"view\":6"), 8, "\"view\":7");
  COMPROBAR(!historial_leer(mala.data(), mala.size(), &d, g).cabecera);

  // El cierre con 1 jugador (paso 85.3): sin letal no ha perdido; al caer, "loss" con "p":0.
  Partida q = p;
  COMPROBAR(partida_resultado(q).estado == EstadoPartida::EnCurso);
  q.sumar(0, q.principal(), -40);
  COMPROBAR(partida_resultado(q) == (ResultadoPartida{EstadoPartida::Pierde, -1, CausaFin::EnPie}));
  Evento fin = ev(TipoEvento::Fin, 0, -1, -1, 0, 1, 60, 1);   // jugador 0, valor 1: pierde
  COMPROBAR(linea(fin).find("\"result\":\"loss\",\"p\":0,\"cause\":\"last_standing\"") != std::string::npos);
  h.apuntar(ev(TipoEvento::Fuera, 0, 0, -1, 0, 0, 60, 1));
  h.apuntar(fin);
  const Cierre cierre = historial_hacer_cierre(h, q, EstadoCierre::Acabada, 0, 1, 60);
  COMPROBAR(cierre.resultado.estado == EstadoPartida::Pierde && cierre.n_fuera == 1);
  char cb[HISTORIAL_CIERRE_MAX];
  historial_linea_cierre(cierre, cb, sizeof cb);
  COMPROBAR(std::string(cb).find("\"result\":\"loss\",\"p\":0,\"cause\":\"last_standing\",\"out\":[0]") !=
            std::string::npos);
  h.cerrar(cierre);
  const std::string cerrado = fichero(h);
  Historial cg;
  cg.usar_bufer(otro, HISTORIAL_EVENTOS_MAX);
  const LecturaHistorial rc = historial_leer(cerrado.data(), cerrado.size(), &d, cg);
  COMPROBAR(rc.cabecera && rc.cierre && !rc.resto && rc.eventos == 4);
  COMPROBAR(cg.cierre().resultado == cierre.resultado && fichero(cg) == cerrado);
  COMPROBAR(cg.evento(3).tipo == TipoEvento::Fin && cg.evento(3).jugador == 0 && cg.evento(3).valor == 1);
  // Un "loss" con otro "p" que el 0 no vale (ni en el cierre ni en el evento).
  std::string x = cerrado;
  const size_t k = x.rfind("\"loss\",\"p\":0");
  COMPROBAR(k != std::string::npos);
  x.replace(k + 7, 5, "\"p\":1");
  COMPROBAR(!historial_leer(x.data(), x.size(), &d, cg).cierre);
}

int main() {
  prueba_un_jugador();
  prueba_nombres();
  prueba_ejemplo();
  prueba_reanudar();
  prueba_lineas();
  prueba_largos();
  prueba_ida_y_vuelta();
  prueba_cierre();
  prueba_turno_atras();
  prueba_reserva();
  prueba_texto();
  prueba_marcadores();
  return comprobar_resumen("prueba_historial");
}
