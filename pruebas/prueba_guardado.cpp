// prueba_guardado.cpp — Pruebas de app/guardado en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>
#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "app/guardado.h"

#include "juego_magic.h"
#include <tuple>

#include "comprobar.h"

// Lo que ocupan la configuración y la partida de Magic (el formato sale de la definición,
// app/guardado; prueba_config_ida_vuelta y prueba_partida_bytes lo comprueban): los 11 y
// 55 bytes de la versión 5 (paso 59: el byte de TURNOS y el bloque del turno); y los 10 y
// 42 de la 4, que se migra.
static constexpr size_t GUARDADO_CONFIG_TAM = 11;
static constexpr size_t GUARDADO_PARTIDA_TAM = 55;
static constexpr size_t CONFIG_V4_TAM = 10;
static constexpr size_t PARTIDA_V4_TAM = 42;

static constexpr Contador VIDAS = {MAGIC_VIDAS};
static constexpr Contador VENENO = {MAGIC_VENENO};
static constexpr Contador IMPUESTO = {MAGIC_IMPUESTO};

static constexpr Contador cmd(int rival) {
  return {MAGIC_COMANDANTE, rival};
}

// Campo a campo (también los colores): lo mismo que el == de ConfigPartida, pero
// escrito aquí para que la prueba no dependa de él.
static bool s_config_igual(const ConfigPartida &a, const ConfigPartida &b) {
  for (int j = 0; j < JUGADORES_MAX; j++) {
    if (a.colores[j] != b.colores[j]) return false;
  }
  return a.jugadores == b.jugadores && a.ajustes[MAGIC_VIDAS] == b.ajustes[MAGIC_VIDAS] &&
         a.ajustes[MAGIC_VENENO] == b.ajustes[MAGIC_VENENO] &&
         a.ajustes[MAGIC_IMPUESTO] == b.ajustes[MAGIC_IMPUESTO] &&
         a.ajustes[MAGIC_COMANDANTE] == b.ajustes[MAGIC_COMANDANTE] &&
         a.disposicion == b.disposicion && a.turnos == b.turnos;
}

// Dos partidas son iguales si tienen la misma config y cada jugador que juega tiene los
// mismos contadores (estado() incluye las casillas que la partida no usa).
static bool s_partida_igual(const Partida &a, const Partida &b) {
  if (!s_config_igual(a.config(), b.config())) return false;
  for (int j = 0; j < a.jugadores(); j++) {
    const EstadoJugador ea = a.jugador(j).estado();
    const EstadoJugador eb = b.jugador(j).estado();
    if (ea.valores[MAGIC_VIDAS][0] != eb.valores[MAGIC_VIDAS][0] ||
        ea.valores[MAGIC_VENENO][0] != eb.valores[MAGIC_VENENO][0] ||
        ea.valores[MAGIC_IMPUESTO][0] != eb.valores[MAGIC_IMPUESTO][0]) {
      return false;
    }
    for (int r = 0; r < JUGADORES_MAX; r++) {
      if (ea.valores[MAGIC_COMANDANTE][r] != eb.valores[MAGIC_COMANDANTE][r]) return false;
    }
  }
  return true;
}

// Codifica c, la decodifica y dice si sale la misma (ya normalizada).
static bool s_ida_vuelta_config(const ConfigPartida &c) {
  uint8_t b[GUARDADO_CONFIG_TAM];
  guardado_codificar_config(juego_magic(), c, b, sizeof b);
  ConfigPartida leida = config_de_serie(juego_magic());
  leida.jugadores = 3;   // valores distintos de c, para ver que se sobrescriben
  leida.ajustes[MAGIC_VIDAS] = 7;
  leida.disposicion = c.disposicion == Disposicion::Frente ? Disposicion::Uno
                                                           : Disposicion::Frente;
  leida.colores[0] = 6;   // y colores que no son los de serie
  leida.colores[3] = 0;
  return guardado_decodificar_config(juego_magic(), b, sizeof b, leida) &&
         s_config_igual(leida, config_normalizada(juego_magic(), c));
}

static bool s_ida_vuelta_partida(const Partida &p) {
  uint8_t b[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(p, b, sizeof b);
  Partida leida(juego_magic(), magic_estandar());
  leida.sumar(0, VIDAS, -3);
  return guardado_decodificar_partida(b, sizeof b, leida) && s_partida_igual(leida, p);
}

// Llama a f con la definición de cada juego publicado (juegos_publicados(), paso 63), por
// idioma y nombre, uno a uno en la misma estática (como prueba_juegos_publicados).
template <typename F>
static void s_cada_juego(F f) {
  const std::vector<std::string> ficheros = juegos_publicados();
  COMPROBAR(ficheros.size() % 2 == 0);   // sin publicados, ninguno
  static JuegoCargado s_juego;
  for (const std::string &n : ficheros) {
    juego_de_fichero(n.c_str(), s_juego);
    f(s_juego.def);
  }
}

// --- Configuración ---

static void prueba_config_ida_vuelta() {
  COMPROBAR(guardado_config_tam(juego_magic()) == GUARDADO_CONFIG_TAM);
  COMPROBAR(GUARDADO_CONFIG_MAX >= GUARDADO_CONFIG_TAM);
  COMPROBAR(s_ida_vuelta_config(magic_commander()));
  COMPROBAR(s_ida_vuelta_config(magic_estandar()));

  // Extremos de cada campo, todas las combinaciones de banderas y cada disposición.
  ConfigPartida c = config_de_serie(juego_magic());
  for (int j = MESA_JUGADORES_MIN; j <= JUGADORES_MAX; j++) {
    for (int v : {1, 2, 255, 256, VIDAS_MAX}) {
      for (int banderas = 0; banderas < 8; banderas++) {
        for (int d = 0; d < DISPOSICIONES; d++) {
          c.jugadores = j;
          c.ajustes[MAGIC_VIDAS] = v;
          c.ajustes[MAGIC_VENENO] = (banderas & 1) != 0;
          c.ajustes[MAGIC_IMPUESTO] = (banderas & 2) != 0;
          c.ajustes[MAGIC_COMANDANTE] = (banderas & 4) != 0;
          c.disposicion = static_cast<Disposicion>(d);
          c.turnos = (banderas + d) % 2 == 0;   // TURNOS, SÍ y NO
          COMPROBAR(s_ida_vuelta_config(c));
        }
      }
    }
  }

  // Los colores: de serie, permutados y con los 4 últimos de la paleta.
  const uint8_t colores[][JUGADORES_MAX] = {{0, 1, 2, 3}, {7, 4, 5, 6}, {3, 2, 1, 0},
                                            {4, 5, 6, 7}};
  for (const auto &col : colores) {
    ConfigPartida cc = config_de_serie(juego_magic());
    for (int j = 0; j < JUGADORES_MAX; j++) cc.colores[j] = col[j];
    COMPROBAR(s_ida_vuelta_config(cc));
  }

  // Fuera de rango se guarda normalizada.
  c.jugadores = 9;
  c.ajustes[MAGIC_VIDAS] = -4;
  c.disposicion = static_cast<Disposicion>(77);
  c.colores[1] = 200;   // {0, 200, 2, 7}: J2 → el primero libre (sin 0, 2 ni 7), 1
  c.colores[3] = 7;
  COMPROBAR(s_ida_vuelta_config(c));
  ConfigPartida leida = config_de_serie(juego_magic());
  uint8_t b[GUARDADO_CONFIG_TAM];
  guardado_codificar_config(juego_magic(), c, b, sizeof b);
  COMPROBAR(guardado_decodificar_config(juego_magic(), b, sizeof b, leida));
  COMPROBAR(leida.jugadores == JUGADORES_MAX);
  COMPROBAR(leida.ajustes[MAGIC_VIDAS] == 1);
  // Un 77 se acota a la última (SOLO, paso 85.2) y, con 4 jugadores, que no vale, pasa a MESA (85.1).
  COMPROBAR(leida.disposicion == Disposicion::Alrededor);
  COMPROBAR(leida.colores[0] == 0 && leida.colores[1] == 1);
  COMPROBAR(leida.colores[2] == 2 && leida.colores[3] == 7);
}

static void prueba_config_bytes() {
  // Fija el formato: si alguien lo cambia sin querer, esto falla.
  uint8_t b[GUARDADO_CONFIG_TAM];
  guardado_codificar_config(juego_magic(), magic_commander(), b, sizeof b);
  // 40 = 0x0028, FRENTE y los colores de serie (0, 1, 2, 3).
  // Los activables: bit 0 veneno, bit 1 impuesto, bit 2 comandante.
  // El último, TURNOS (paso 59): NO de serie.
  const uint8_t commander[] = {0x05, 0x04, 0x28, 0x00, 0x05, 0x00, 0x00, 0x01, 0x02, 0x03,
                               0x00};
  static_assert(sizeof commander == GUARDADO_CONFIG_TAM, "");
  COMPROBAR(std::memcmp(b, commander, sizeof b) == 0);

  guardado_codificar_config(juego_magic(), magic_estandar(), b, sizeof b);
  // 20 = 0x0014, veneno; J3 y J4 no juegan, pero sus colores se guardan igual.
  const uint8_t estandar[] = {0x05, 0x02, 0x14, 0x00, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03,
                              0x00};
  COMPROBAR(std::memcmp(b, estandar, sizeof b) == 0);

  ConfigPartida uno = magic_commander();
  uno.disposicion = Disposicion::Uno;
  guardado_codificar_config(juego_magic(), uno, b, sizeof b);
  uno.turnos = true;
  guardado_codificar_config(juego_magic(), uno, b, sizeof b);
  const uint8_t con_uno[] = {0x05, 0x04, 0x28, 0x00, 0x05, 0x01, 0x00, 0x01, 0x02, 0x03,
                             0x01};
  COMPROBAR(std::memcmp(b, con_uno, sizeof b) == 0);

  ConfigPartida c = config_de_serie(juego_magic());
  c.jugadores = 3;
  c.ajustes[MAGIC_VIDAS] = VIDAS_MAX;   // 999 = 0x03E7: byte bajo primero
  c.ajustes[MAGIC_VENENO] = false;
  c.colores[0] = 7;   // FUCSIA, y los demás en otro orden
  c.colores[1] = 4;
  c.colores[2] = 5;
  c.colores[3] = 6;
  guardado_codificar_config(juego_magic(), c, b, sizeof b);
  // Los activables: sin veneno, con impuesto (de serie desde el paso 65) y comandante: 0x06.
  const uint8_t tres[] = {0x05, 0x03, 0xE7, 0x03, 0x06, 0x00, 0x07, 0x04, 0x05, 0x06,
                          0x01};   // la de serie, con TURNOS (paso 65)
  COMPROBAR(std::memcmp(b, tres, sizeof b) == 0);
}

// true si decodificar b falla y deja la config tal cual estaba.
static bool s_rechaza_config(const uint8_t *b, size_t tam) {
  ConfigPartida salida = config_de_serie(juego_magic());
  salida.jugadores = 3;
  salida.ajustes[MAGIC_VIDAS] = 33;
  salida.ajustes[MAGIC_VENENO] = false;
  salida.ajustes[MAGIC_COMANDANTE] = true;
  salida.disposicion = Disposicion::Uno;
  salida.colores[0] = 5;
  salida.colores[2] = 0;
  const ConfigPartida antes = salida;
  return !guardado_decodificar_config(juego_magic(), b, tam, salida) &&
         s_config_igual(salida, antes);
}

static void prueba_config_rechazos() {
  uint8_t bien[GUARDADO_CONFIG_TAM];
  guardado_codificar_config(juego_magic(), magic_commander(), bien, sizeof bien);

  // Tamaño: ni uno menos ni uno más, ni puntero nulo.
  uint8_t largo[GUARDADO_CONFIG_TAM + 1] = {};
  std::memcpy(largo, bien, sizeof bien);
  COMPROBAR(s_rechaza_config(bien, sizeof bien - 1));
  COMPROBAR(s_rechaza_config(largo, sizeof largo));
  COMPROBAR(s_rechaza_config(bien, 0));
  COMPROBAR(s_rechaza_config(nullptr, GUARDADO_CONFIG_TAM));

  // Cambia el byte i por v en una copia de bien y comprueba que se rechaza.
  auto rechaza_con = [&](size_t i, uint8_t v) {
    uint8_t b[GUARDADO_CONFIG_TAM];
    std::memcpy(b, bien, sizeof b);
    b[i] = v;
    return s_rechaza_config(b, sizeof b);
  };
  COMPROBAR(rechaza_con(0, 0));      // versión distinta
  COMPROBAR(rechaza_con(0, 1));      // la v1 no se migra: se rechaza
  COMPROBAR(rechaza_con(0, 2));      // ni la v2
  COMPROBAR(rechaza_con(0, 3));      // la v3 mide 10
  COMPROBAR(rechaza_con(0, 4));      // y la v4 también
  COMPROBAR(rechaza_con(0, 6));
  COMPROBAR(rechaza_con(1, 1));      // jugadores < MESA_JUGADORES_MIN
  COMPROBAR(rechaza_con(1, 5));      // jugadores > JUGADORES_MAX
  COMPROBAR(rechaza_con(1, 0));
  // Paso 70.1: los bits 3 a 6 son los 4 marcadores de Magic; el 7, desconocido.
  COMPROBAR(!rechaza_con(4, 0x08) && !rechaza_con(4, 0x7F));
  COMPROBAR(rechaza_con(4, 0x80));
  COMPROBAR(rechaza_con(4, 0xFF));
  COMPROBAR(rechaza_con(5, DISPOSICIONES));   // disposición que no existe
  COMPROBAR(rechaza_con(5, 0xFF));
  COMPROBAR(!rechaza_con(5, DISPOSICIONES - 1));   // la última sí vale
  COMPROBAR(!rechaza_con(5, 5) && !rechaza_con(5, 6) && rechaza_con(5, 7));   // DOS Y DOS (51) y SOLO (85.2) sí; un 7, no
  COMPROBAR(rechaza_con(6, CONFIG_COLORES));   // color que no existe
  COMPROBAR(rechaza_con(9, 0xFF));
  COMPROBAR(rechaza_con(7, 0));                // J2 con el color de J1
  COMPROBAR(rechaza_con(9, 2));                // J4 con el de J3
  COMPROBAR(!rechaza_con(9, CONFIG_COLORES - 1));   // el último, libre, sí vale
  COMPROBAR(!rechaza_con(6, 4));
  COMPROBAR(rechaza_con(10, 0x02));            // TURNOS ni SÍ ni NO
  COMPROBAR(rechaza_con(10, 0xFF));
  COMPROBAR(!rechaza_con(10, 0x01));           // SÍ

  // Una configuración guardada con la v1 (5 bytes, sin disposición) se rechaza: ni el
  // tamaño ni la versión son los de ahora. Se usa la de serie y se vuelve a escribir.
  const uint8_t v1[] = {0x01, 0x04, 0x28, 0x00, 0x03};
  COMPROBAR(s_rechaza_config(v1, sizeof v1));
  uint8_t v1_largo[CONFIG_V4_TAM] = {0x01, 0x04, 0x28, 0x00, 0x03, 0x00};
  COMPROBAR(s_rechaza_config(v1_largo, sizeof v1_largo));   // aunque mida 10

  // Ni una de la v2 (6 bytes, sin colores): por el tamaño y, aunque se alargue con los
  // colores, por la versión.
  const uint8_t v2[] = {0x02, 0x04, 0x28, 0x00, 0x03, 0x00};
  COMPROBAR(s_rechaza_config(v2, sizeof v2));
  uint8_t v2_largo[CONFIG_V4_TAM] = {0x02, 0x04, 0x28, 0x00, 0x03, 0x00,
                                     0x00, 0x01, 0x02, 0x03};
  COMPROBAR(s_rechaza_config(v2_largo, sizeof v2_largo));

  // vidas_inicio: 0 y VIDAS_MAX + 1 (1000 = 0x03E8).
  uint8_t b[GUARDADO_CONFIG_TAM];
  std::memcpy(b, bien, sizeof b);
  b[2] = 0x00;
  b[3] = 0x00;
  COMPROBAR(s_rechaza_config(b, sizeof b));
  b[2] = 0xE8;
  b[3] = 0x03;
  COMPROBAR(s_rechaza_config(b, sizeof b));
  b[2] = 0xE7;   // 999 sí vale
  ConfigPartida c = config_de_serie(juego_magic());
  COMPROBAR(guardado_decodificar_config(juego_magic(), b, sizeof b, c));
  COMPROBAR(c.ajustes[MAGIC_VIDAS] == VIDAS_MAX);
}

// La configuración v3 de Magic se migra (paso 42): lo mismo, con el impuesto en NO.
static void prueba_config_v3() {
  const uint8_t v3[GUARDADO_CONFIG_V3_TAM] = {0x03, 0x03, 0xE7, 0x03, 0x03,
                                              0x02, 0x07, 0x04, 0x05, 0x06};
  // Las 4 combinaciones: bit 0 veneno, bit 1 comandante.
  for (uint8_t bits = 0; bits < 4; bits++) {
    uint8_t b[GUARDADO_CONFIG_V3_TAM];
    std::memcpy(b, v3, sizeof b);
    b[GUARDADO_CONFIG_V3_BITS] = bits;
    ConfigPartida c = config_de_serie(juego_magic());
    c.ajustes[MAGIC_IMPUESTO] = true;   // que se pisa
    COMPROBAR(guardado_decodificar_config(juego_magic(), b, sizeof b, c));
    COMPROBAR(c.jugadores == 3 && c.ajustes[MAGIC_VIDAS] == VIDAS_MAX);
    COMPROBAR(c.ajustes[MAGIC_VENENO] == ((bits & 1) != 0));
    COMPROBAR(c.ajustes[MAGIC_COMANDANTE] == ((bits & 2) != 0));
    COMPROBAR(!c.ajustes[MAGIC_IMPUESTO]);
    COMPROBAR(c.disposicion == static_cast<Disposicion>(2));
    COMPROBAR(c.colores[0] == 7 && c.colores[1] == 4 && c.colores[2] == 5 && c.colores[3] == 6);
    // No toca lo leído (lo guardado sigue en v3 hasta que se guarda FORMATO).
    COMPROBAR(b[0] == 3 && b[GUARDADO_CONFIG_V3_BITS] == bits);
    COMPROBAR(!c.turnos);   // y sin TURNOS: pasa por la v4
    // Y al escribirla ya sale en v5.
    uint8_t nueva[GUARDADO_CONFIG_TAM];
    COMPROBAR(guardado_codificar_config(juego_magic(), c, nueva, sizeof nueva) == sizeof nueva);
    COMPROBAR(nueva[0] == GUARDADO_VERSION);
    COMPROBAR(nueva[GUARDADO_CONFIG_V3_BITS] == ((bits & 1) | ((bits & 2) << 1)));
    COMPROBAR(nueva[10] == 0x00);
  }
  // Un bit de más: no es una v3 de Magic.
  uint8_t mala[GUARDADO_CONFIG_V3_TAM];
  std::memcpy(mala, v3, sizeof mala);
  mala[GUARDADO_CONFIG_V3_BITS] = 0x04;
  COMPROBAR(s_rechaza_config(mala, sizeof mala));
  // Lo demás se valida igual.
  std::memcpy(mala, v3, sizeof mala);
  mala[6] = CONFIG_COLORES;
  COMPROBAR(s_rechaza_config(mala, sizeof mala));
  // Solo Magic: otro juego que mida lo mismo no la lee.
  DefinicionJuego otro = juego_magic();
  otro.id = "otro";
  ConfigPartida c = config_de_serie(juego_magic());
  COMPROBAR(!guardado_decodificar_config(otro, v3, sizeof v3, c));
  // Con el tamaño de la v3 y la v4 sigue valiendo lo normal (de la v4).
  uint8_t v4[CONFIG_V4_TAM];
  std::memcpy(v4, v3, sizeof v4);
  v4[0] = 4;
  v4[GUARDADO_CONFIG_V3_BITS] = 0x02;   // el impuesto, en v4
  c.turnos = true;                      // que se pisa
  COMPROBAR(guardado_decodificar_config(juego_magic(), v4, sizeof v4, c));
  COMPROBAR(c.ajustes[MAGIC_IMPUESTO] && !c.ajustes[MAGIC_COMANDANTE] && !c.turnos);
  // Con el tamaño de la v4, la v5 no; ni con el de la v5, la v4.
  v4[0] = 5;
  COMPROBAR(s_rechaza_config(v4, sizeof v4));
  uint8_t v4_largo[GUARDADO_CONFIG_TAM] = {};
  std::memcpy(v4_largo, v3, sizeof v3);
  v4_largo[0] = 4;
  COMPROBAR(s_rechaza_config(v4_largo, sizeof v4_largo));
}

// La configuración v4 de cada juego publicado se migra (paso 59): sus bytes, sin el último de
// la v5, con la versión a 4, dan lo mismo con TURNOS en NO.
static void prueba_config_v4_juegos() {
  COMPROBAR(guardado_config_v4_tam(juego_magic()) == CONFIG_V4_TAM);
  s_cada_juego([](const DefinicionJuego &d) {
    const DefinicionJuego *def = &d;
    const size_t tam = guardado_config_tam(*def);
    COMPROBAR(guardado_config_v4_tam(*def) == tam - 1);
    ConfigPartida c = config_de_serie(*def);
    c.colores[0] = 6;
    c.colores[1] = 2;
    c.colores[2] = 7;
    c.colores[3] = 1;
    c.turnos = true;
    uint8_t b[GUARDADO_CONFIG_MAX];
    COMPROBAR(guardado_codificar_config(*def, c, b, sizeof b) == tam);
    // Un juego sin turnos ("none", Friday) los escribe en NO.
    COMPROBAR(b[tam - 1] == (config_normalizada(*def, c).turnos ? 0x01 : 0x00));
    b[0] = 4;
    ConfigPartida leida = config_de_serie(*def);
    leida.turnos = true;
    COMPROBAR(guardado_decodificar_config(*def, b, tam - 1, leida));
    ConfigPartida esperada = config_normalizada(*def, c);
    esperada.turnos = false;
    COMPROBAR(leida == esperada);
  });
}

// El mecanismo de migración de la configuración (paso 76): una fila por versión que se lee, de
// GUARDADO_CONFIG_DESDE a GUARDADO_VERSION, sin huecos. Para subir GUARDADO_VERSION: una fila nueva
// con el lector de la anterior (docs/development.md, «What is saved») y su caso aquí.
static void prueba_config_versiones() {
  const DefinicionJuego &magic = juego_magic();
  COMPROBAR(GUARDADO_CONFIG_DESDE <= GUARDADO_VERSION);
  for (int v = GUARDADO_CONFIG_DESDE; v <= GUARDADO_VERSION; v++) {
    COMPROBAR(guardado_config_tam_version(magic, static_cast<uint8_t>(v)) != 0);   // sin huecos
  }
  COMPROBAR(guardado_config_tam_version(magic, GUARDADO_VERSION) == guardado_config_tam(magic));
  COMPROBAR(guardado_config_tam_version(magic, GUARDADO_VERSION - 1) == guardado_config_v4_tam(magic));
  COMPROBAR(guardado_config_tam_version(magic, GUARDADO_VERSION + 1) == 0);      // una más nueva
  COMPROBAR(guardado_config_tam_version(magic, GUARDADO_CONFIG_DESDE - 1) == 0);  // una ya sin leer
  COMPROBAR(guardado_config_tam_version(magic, 0) == 0);
  // La v3 solo es de Magic.
  DefinicionJuego otro = magic;
  otro.id = "otro";
  COMPROBAR(guardado_config_tam_version(otro, GUARDADO_CONFIG_V3) == 0);
  COMPROBAR(guardado_config_tam_version(otro, GUARDADO_VERSION) == guardado_config_tam(otro));

  // La configuración de la versión actual, tratada como si fuera de una más nueva (no la leería
  // esta placa) o de una anterior que ya no se migra: se rechaza, no se lee mal.
  uint8_t b[GUARDADO_CONFIG_MAX];
  const size_t tam = guardado_codificar_config(magic, magic_commander(), b, sizeof b);
  ConfigPartida c = config_de_serie(magic);
  COMPROBAR(guardado_decodificar_config(magic, b, tam, c));
  b[0] = GUARDADO_VERSION + 1;
  COMPROBAR(s_rechaza_config(b, tam));
  b[0] = GUARDADO_CONFIG_DESDE - 1;
  COMPROBAR(s_rechaza_config(b, tam));
  b[0] = 0;
  COMPROBAR(s_rechaza_config(b, tam));
  COMPROBAR(!guardado_decodificar_config(magic, b, 0, c) && !guardado_decodificar_config(magic, nullptr, tam, c));

  // ORBE_PARTIDA_DESDE (version.h): N.N.N, y no posterior a la versión.
  int a = 0, m = 0, r = 0, a2 = 0, m2 = 0, r2 = 0;
  COMPROBAR(std::sscanf(ORBE_PARTIDA_DESDE, "%d.%d.%d", &a, &m, &r) == 3);
  COMPROBAR(std::sscanf(ORBE_VERSION, "%d.%d.%d", &a2, &m2, &r2) == 3);
  COMPROBAR(std::make_tuple(a, m, r) <= std::make_tuple(a2, m2, r2));
}

// --- Partida ---

static void prueba_partida_ida_vuelta() {
  COMPROBAR(guardado_partida_tam(juego_magic()) == GUARDADO_PARTIDA_TAM);
  COMPROBAR(GUARDADO_PARTIDA_MAX >= GUARDADO_PARTIDA_TAM);

  // Recién empezadas.
  COMPROBAR(s_ida_vuelta_partida(Partida(juego_magic())));
  COMPROBAR(s_ida_vuelta_partida(Partida(juego_magic(), magic_estandar())));

  // Commander a 4 con de todo: vidas negativas y máximas, veneno, comandante de varios.
  Partida p(juego_magic());
  p.sumar(0, VIDAS, -1000);   // VIDAS_MIN
  p.sumar(1, VIDAS, +1000);   // VIDAS_MAX
  p.sumar(1, VENENO, +9);
  p.sumar(2, VENENO, +200);   // VENENO_MAX
  p.sumar(1, IMPUESTO, +1000);   // no se juega: se queda en 0
  p.sumar(2, cmd(0), +7);
  p.sumar(2, cmd(1), +21);
  p.sumar(2, cmd(3), +99);    // COMANDANTE_MAX
  p.sumar(3, cmd(2), +1);
  COMPROBAR(s_ida_vuelta_partida(p));

  // Paso 72.6: tras cambiar los activables a mitad de partida (Partida::poner_activables), lo que
  // se apaga ya vale su inicio y la partida se guarda y se lee igual, con su config nueva.
  {
    Partida a(juego_magic());
    a.sumar(1, VENENO, +9);
    a.sumar(2, cmd(0), +7);
    ConfigPartida q = a.config();
    q.ajustes[MAGIC_VENENO] = 0;
    q.ajustes[MAGIC_COMANDANTE] = 0;
    q.ajustes[MAGIC_IMPUESTO] = 1;
    q.marcadores = 0x05;
    a.poner_activables(q);
    COMPROBAR(s_ida_vuelta_partida(a));
    uint8_t b[GUARDADO_PARTIDA_MAX];
    const size_t n = guardado_codificar_partida(a, b, sizeof b);
    Partida leida(juego_magic());
    COMPROBAR(n > 0 && guardado_decodificar_partida(b, n, leida));
    COMPROBAR(leida.config().marcadores == 0x05 && !leida.contador_activo(MAGIC_VENENO) &&
              leida.contador_activo(MAGIC_IMPUESTO));
  }

  // Con el impuesto activo, hasta su tope.
  ConfigPartida ci = magic_commander();
  ci.ajustes[MAGIC_IMPUESTO] = true;
  Partida con_impuesto(juego_magic(), ci);
  con_impuesto.sumar(0, IMPUESTO, +1000);   // IMPUESTO_MAX
  con_impuesto.sumar(1, IMPUESTO, +4);
  COMPROBAR(con_impuesto.valor(0, IMPUESTO) == IMPUESTO_MAX);
  COMPROBAR(s_ida_vuelta_partida(con_impuesto));

  // Duelo estándar con vidas negativas y veneno.
  Partida d(juego_magic(), magic_estandar());
  d.sumar(0, VIDAS, -25);
  d.sumar(1, VENENO, +10);
  COMPROBAR(s_ida_vuelta_partida(d));

  // Tres jugadores, sin veneno, comandante entre ellos.
  ConfigPartida c = magic_commander();
  c.jugadores = 3;
  c.ajustes[MAGIC_VIDAS] = 30;
  c.ajustes[MAGIC_VENENO] = false;
  Partida t(juego_magic(), c);
  t.sumar(0, cmd(1), +5);
  t.sumar(0, cmd(2), +12);
  t.sumar(1, VIDAS, +600);
  t.sumar(2, cmd(0), +30);
  COMPROBAR(s_ida_vuelta_partida(t));

  // La disposición va con la partida.
  ConfigPartida cu = magic_commander();
  cu.disposicion = Disposicion::Uno;
  Partida u(juego_magic(), cu);
  u.sumar(1, VIDAS, -7);
  COMPROBAR(s_ida_vuelta_partida(u));
  {
    uint8_t bu[GUARDADO_PARTIDA_TAM];
    guardado_codificar_partida(u, bu, sizeof bu);
    Partida leida_u(juego_magic());
    COMPROBAR(guardado_decodificar_partida(bu, sizeof bu, leida_u));
    COMPROBAR(leida_u.config().disposicion == Disposicion::Uno);
  }

  // Y los colores también.
  ConfigPartida cc = magic_estandar();
  cc.colores[0] = 7;
  cc.colores[1] = 4;
  cc.colores[2] = 5;
  cc.colores[3] = 6;
  Partida con_colores(juego_magic(), cc);
  con_colores.sumar(0, VIDAS, -3);
  COMPROBAR(s_ida_vuelta_partida(con_colores));

  // Lo leído se comporta igual: perdidos, valores y que se puede seguir jugando.
  uint8_t b[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(p, b, sizeof b);
  Partida leida(juego_magic());
  COMPROBAR(guardado_decodificar_partida(b, sizeof b, leida));
  for (int j = 0; j < 4; j++) COMPROBAR(leida.jugador(j).ha_perdido() == p.jugador(j).ha_perdido());
  COMPROBAR(leida.jugador(0).valor(MAGIC_VIDAS) == VIDAS_MIN);
  COMPROBAR(leida.jugador(1).valor(MAGIC_VIDAS) == VIDAS_MAX);
  COMPROBAR(leida.valor(2, cmd(3)) == COMANDANTE_MAX);
  COMPROBAR(leida.sumar(3, VIDAS, -1) == p.sumar(3, VIDAS, -1));
  COMPROBAR(s_partida_igual(leida, p));
}

static void prueba_partida_bytes() {
  // Commander a 4 con un poco de todo, para fijar el formato byte a byte (sin TURNOS).
  Partida p(juego_magic(), magic_commander());
  p.sumar(0, VIDAS, -45);    // 40 - 45 = -5 = 0xFFFB
  p.sumar(1, VENENO, +7);
  p.sumar(2, cmd(0), +21);   // y sus vidas bajan a 19 = 0x0013
  p.sumar(3, VIDAS, +260);   // 300 = 0x012C
  uint8_t b[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(p, b, sizeof b);
  const uint8_t esperado[GUARDADO_PARTIDA_TAM] = {
      0x05,                                       // versión
      0x04, 0x28, 0x00, 0x05, 0x00,               // 4 jugadores, 40 vidas, veneno y cmd, FRENTE
      0x00, 0x01, 0x02, 0x03,                     // colores de serie
      0x00,                                       // TURNOS: NO
      0xFB, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // J1: -5 vidas
      0x28, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00,   // J2: 40 vidas, 7 de veneno
      0x13, 0x00, 0x00, 0x00, 0x15, 0x00, 0x00, 0x00,   // J3: 19 vidas, 21 del comandante de J1
      0x2C, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // J4: 300 vidas
      0xFF, 0xFF, 0x00, 0x00,                     // sin turno
      0x00, 0x00, 0x00, 0x00,                     // la partida, 0 s
      0x00, 0x00, 0x00, 0x00,                     // el turno, 0 s
  };
  COMPROBAR(std::memcmp(b, esperado, sizeof b) == 0);

  // Con TURNOS y un turno (paso 59): T7 de J3, que empezó J2, a los 754 s (0x02F2) de partida
  // y 70 000 s (0x00011170) de turno.
  ConfigPartida ct = magic_commander();
  ct.turnos = true;
  EstadoTurnos t;
  t.empezo = 1;
  t.juega = 2;
  t.numero = 7;
  t.partida_s = 754;
  t.turno_s = 70000;
  COMPROBAR(guardado_codificar_partida(Partida(juego_magic(), ct), t, b, sizeof b) == sizeof b);
  const uint8_t turno[] = {0x01, 0x02, 0x07, 0x00, 0xF2, 0x02, 0x00, 0x00,
                           0x70, 0x11, 0x01, 0x00};
  COMPROBAR(b[10] == 0x01);
  COMPROBAR(std::memcmp(b + 43, turno, sizeof turno) == 0);
  // Un turno que no vale no se escribe: sin TURNOS, o J4 en un duelo.
  COMPROBAR(guardado_codificar_partida(Partida(juego_magic(), magic_commander()), t, b, sizeof b) == 0);
  EstadoTurnos t4 = t;
  t4.juega = 3;
  ConfigPartida dt = magic_estandar();
  dt.turnos = true;
  COMPROBAR(guardado_codificar_partida(Partida(juego_magic(), dt), t4, b, sizeof b) == 0);

  // El impuesto va en su byte, entre el veneno y el comandante.
  ConfigPartida ci = magic_commander();
  ci.ajustes[MAGIC_IMPUESTO] = true;
  Partida con_impuesto(juego_magic(), ci);
  con_impuesto.sumar(1, IMPUESTO, +6);
  guardado_codificar_partida(con_impuesto, b, sizeof b);
  COMPROBAR(b[4] == 0x07);            // los tres activables
  COMPROBAR(b[19 + 3] == 6);          // J2: impuesto 6
  COMPROBAR(b[19 + 2] == 0 && b[19 + 4] == 0);

  // Duelo: los jugadores 3 y 4 no juegan y van enteros a 0.
  guardado_codificar_partida(Partida(juego_magic(), magic_estandar()), b, sizeof b);
  const uint8_t duelo[GUARDADO_PARTIDA_TAM] = {
      0x05, 0x02, 0x14, 0x00, 0x01, 0x00,
      0x00, 0x01, 0x02, 0x03, 0x00,
      0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
      0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  };
  COMPROBAR(std::memcmp(b, duelo, sizeof b) == 0);
}

// true si decodificar b falla y deja la partida tal cual estaba.
static bool s_rechaza_partida(const uint8_t *b, size_t tam) {
  ConfigPartida c = magic_commander();
  c.jugadores = 3;
  Partida salida(juego_magic(), c);
  salida.sumar(1, VIDAS, -8);
  salida.sumar(2, cmd(0), +4);
  const Partida antes = salida;
  return !guardado_decodificar_partida(b, tam, salida) && s_partida_igual(salida, antes);
}

static void prueba_partida_rechazos() {
  // Una partida válida (sin TURNOS) de la que se estropea un byte cada vez.
  Partida p(juego_magic(), magic_commander());
  p.sumar(0, VIDAS, -3);
  p.sumar(2, cmd(1), +6);
  uint8_t bien[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(p, bien, sizeof bien);
  {
    Partida leida(juego_magic());
    COMPROBAR(guardado_decodificar_partida(bien, sizeof bien, leida));
  }

  uint8_t largo[GUARDADO_PARTIDA_TAM + 1] = {};
  std::memcpy(largo, bien, sizeof bien);
  COMPROBAR(s_rechaza_partida(bien, sizeof bien - 1));
  COMPROBAR(s_rechaza_partida(largo, sizeof largo));
  COMPROBAR(s_rechaza_partida(bien, 0));
  COMPROBAR(s_rechaza_partida(nullptr, GUARDADO_PARTIDA_TAM));
  COMPROBAR(s_rechaza_partida(bien, 38));   // la v3 no se migra: medía 38
  COMPROBAR(s_rechaza_partida(bien, PARTIDA_V4_TAM));   // con 42, solo la v4

  // Cambia los bytes [i, i + n) de una copia de bien por los de v y mira si se rechaza.
  auto rechaza_con = [&](const uint8_t (&origen)[GUARDADO_PARTIDA_TAM], size_t i,
                         std::initializer_list<uint8_t> v) {
    uint8_t b[GUARDADO_PARTIDA_TAM];
    std::memcpy(b, origen, sizeof b);
    for (uint8_t x : v) b[i++] = x;
    return s_rechaza_partida(b, sizeof b);
  };
  // Offset del byte k del bloque del jugador j.
  auto at = [](int j, int k) { return static_cast<size_t>(11 + j * 8 + k); };

  COMPROBAR(rechaza_con(bien, 0, {0x00}));          // versión
  COMPROBAR(rechaza_con(bien, 0, {0x01}));          // la v1 no se migra
  COMPROBAR(rechaza_con(bien, 0, {0x02}));          // ni la v2
  COMPROBAR(rechaza_con(bien, 0, {0x03}));          // la partida v3 no se migra
  COMPROBAR(rechaza_con(bien, 0, {0x04}));          // la v4 mide 42, no 55
  COMPROBAR(rechaza_con(bien, 0, {0x06}));
  COMPROBAR(rechaza_con(bien, 10, {0x02}));         // TURNOS ni SÍ ni NO
  // El turno (paso 59): sin TURNOS, solo sin turno (0xFF, 0xFF, 0, la duración, 0).
  COMPROBAR(!rechaza_con(bien, 47, {0x78, 0x56, 0x34, 0x12}));   // la duración, cualquiera
  COMPROBAR(rechaza_con(bien, 43, {0x00, 0x00, 0x01, 0x00}));    // un turno sin TURNOS
  COMPROBAR(rechaza_con(bien, 43, {0xFF, 0x00}));                // medio turno
  COMPROBAR(rechaza_con(bien, 43, {0x00, 0xFF}));
  COMPROBAR(rechaza_con(bien, 45, {0x01, 0x00}));                // número sin turno
  COMPROBAR(rechaza_con(bien, 51, {0x01}));                      // reloj del turno sin turno
  COMPROBAR(rechaza_con(bien, 1, {0x01}));          // jugadores
  COMPROBAR(rechaza_con(bien, 1, {0x05}));
  COMPROBAR(rechaza_con(bien, 2, {0x00, 0x00}));    // vidas_inicio 0
  COMPROBAR(rechaza_con(bien, 2, {0xE8, 0x03}));    // vidas_inicio 1000
  COMPROBAR(rechaza_con(bien, 4, {0x08}));          // bandera desconocida
  COMPROBAR(rechaza_con(bien, 5, {DISPOSICIONES})); // disposición que no existe
  COMPROBAR(!rechaza_con(bien, 5, {0x01}));         // UNO sí vale
  COMPROBAR(!rechaza_con(bien, 5, {0x04}));         // MESA (Alrededor) también
  COMPROBAR(!rechaza_con(bien, 5, {0x05}));         // DOS Y DOS (paso 51)
  COMPROBAR(!rechaza_con(bien, 5, {0x06}));         // SOLO, la última (paso 85.2)
  COMPROBAR(rechaza_con(bien, 5, {0x07}));          // y la siguiente, no
  COMPROBAR(rechaza_con(bien, 6, {CONFIG_COLORES})); // color que no existe
  COMPROBAR(rechaza_con(bien, 8, {0x01}));          // J3 con el color de J2
  COMPROBAR(!rechaza_con(bien, 6, {0x07}));         // J1 con uno libre sí vale
  COMPROBAR(rechaza_con(bien, at(0, 0), {0x9C, 0xFF}));   // vidas -100
  COMPROBAR(rechaza_con(bien, at(1, 0), {0xE8, 0x03}));   // vidas 1000
  COMPROBAR(rechaza_con(bien, at(1, 0), {0x00, 0x80}));   // vidas -32768
  COMPROBAR(rechaza_con(bien, at(2, 2), {100}));          // veneno 100
  COMPROBAR(rechaza_con(bien, at(0, 3), {2}));            // impuesto desactivado
  COMPROBAR(rechaza_con(bien, at(3, 4), {100}));          // comandante 100
  COMPROBAR(rechaza_con(bien, at(1, 4 + 1), {1}));        // casilla propia (J2, rival J2)
  COMPROBAR(!rechaza_con(bien, at(0, 0), {0x9D, 0xFF}));  // -99 sí vale
  COMPROBAR(!rechaza_con(bien, at(1, 0), {0xE7, 0x03}));  // 999 sí vale
  COMPROBAR(!rechaza_con(bien, at(2, 2), {99}));          // veneno 99 sí vale
  COMPROBAR(!rechaza_con(bien, at(3, 4), {99}));          // comandante 99 sí vale

  // Con el impuesto activo: hasta 20.
  ConfigPartida ci = magic_commander();
  ci.ajustes[MAGIC_IMPUESTO] = true;
  uint8_t con_impuesto[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(Partida(juego_magic(), ci), con_impuesto, sizeof con_impuesto);
  COMPROBAR(!rechaza_con(con_impuesto, at(0, 3), {IMPUESTO_MAX}));
  COMPROBAR(rechaza_con(con_impuesto, at(0, 3), {IMPUESTO_MAX + 1}));

  // Duelo estándar: sin comandante, y los jugadores 3 y 4 no juegan.
  uint8_t duelo[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(Partida(juego_magic(), magic_estandar()), duelo, sizeof duelo);
  COMPROBAR(rechaza_con(duelo, at(0, 4 + 1), {1}));   // comandante desactivado
  COMPROBAR(rechaza_con(duelo, at(1, 4 + 0), {1}));
  COMPROBAR(rechaza_con(duelo, at(2, 0), {0x14}));    // J3 no juega: todo a 0
  COMPROBAR(rechaza_con(duelo, at(3, 7), {1}));
  COMPROBAR(!rechaza_con(duelo, at(1, 2), {5}));      // veneno sí está activo

  // Tres jugadores sin veneno: veneno a 0, y el rival 4 no juega.
  ConfigPartida c = magic_commander();
  c.jugadores = 3;
  c.ajustes[MAGIC_VENENO] = false;
  uint8_t tres[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(Partida(juego_magic(), c), tres, sizeof tres);
  COMPROBAR(rechaza_con(tres, at(0, 2), {1}));        // veneno desactivado
  COMPROBAR(rechaza_con(tres, at(0, 4 + 3), {1}));    // comandante del rival 4
  COMPROBAR(!rechaza_con(tres, at(0, 4 + 2), {1}));   // el del rival 3 sí vale

  // Con TURNOS a 3: sin turno vale, y con turno, J1..J3 y T1..T999.
  c.turnos = true;
  uint8_t con_turnos[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(Partida(juego_magic(), c), con_turnos, sizeof con_turnos);
  COMPROBAR(con_turnos[10] == 0x01);
  COMPROBAR(!rechaza_con(con_turnos, 43, {0x00, 0x02, 0x01, 0x00}));   // empezó J1, juega J3, T1
  COMPROBAR(!rechaza_con(con_turnos, 43, {0x02, 0x00, 0xE7, 0x03, 9, 9, 9, 9, 9, 9, 9, 9}));
  COMPROBAR(rechaza_con(con_turnos, 43, {0x00, 0x03, 0x01, 0x00}));    // J4 no juega
  COMPROBAR(rechaza_con(con_turnos, 43, {0x03, 0x00, 0x01, 0x00}));
  COMPROBAR(rechaza_con(con_turnos, 43, {0x00, 0x00, 0x00, 0x00}));    // T0
  COMPROBAR(rechaza_con(con_turnos, 43, {0x00, 0x00, 0xE8, 0x03}));    // T1000
  COMPROBAR(rechaza_con(con_turnos, 43, {0xFF, 0xFF, 0x00, 0x00, 0, 0, 0, 0, 1, 0, 0, 0}));
}

// La partida v4 (42 bytes en Magic) se migra (paso 59): lo mismo, con TURNOS en NO, sin turno
// y la duración a 0. En los 6 juegos publicados, en los dos idiomas.
static void prueba_partida_v4() {
  COMPROBAR(guardado_partida_v4_tam(juego_magic()) == PARTIDA_V4_TAM);
  s_cada_juego([](const DefinicionJuego &def) {
    const size_t tam = guardado_partida_tam(def);
    const size_t tam4 = guardado_partida_v4_tam(def);
    COMPROBAR(tam4 == tam - 13);
    ConfigPartida c = config_de_serie(def);
    Partida p(def, c);
    const int principal = juego_principal(def);
    p.sumar(1, Contador{principal, -1}, -3);
    uint8_t b[GUARDADO_PARTIDA_MAX];
    COMPROBAR(guardado_codificar_partida(p, b, sizeof b) == tam);
    // A mano, la v4: la versión a 4, sin el byte de TURNOS (el último de la config) ni el
    // bloque del turno.
    const size_t config = guardado_config_tam(def);
    uint8_t v4[GUARDADO_PARTIDA_MAX];
    std::memcpy(v4, b, config - 1);
    std::memcpy(v4 + config - 1, b + config, tam4 - (config - 1));
    v4[0] = 4;
    Partida leida(def);
    EstadoTurnos t;
    t.numero = 5;   // que se pisa
    t.partida_s = 99;
    COMPROBAR(guardado_decodificar_partida(v4, tam4, leida, t));
    COMPROBAR(t == EstadoTurnos{});
    COMPROBAR(!leida.config().turnos);
    COMPROBAR(leida.valor(1, Contador{principal, -1}) == p.valor(1, Contador{principal, -1}));
    // Con la versión 5 y el tamaño de la 4, no.
    v4[0] = 5;
    COMPROBAR(!guardado_decodificar_partida(v4, tam4, leida, t));
  });
}

// Ida y vuelta con el turno: lo que se escribe se lee igual (y deja el turno en salida).
static void prueba_partida_turno() {
  ConfigPartida c = magic_commander();
  c.turnos = true;
  Partida p(juego_magic(), c);
  p.sumar(2, VIDAS, -10);
  EstadoTurnos t;
  t.empezo = 3;
  t.juega = 0;
  t.numero = TURNOS_NUMERO_MAX;
  t.partida_s = 0xFFFFFFFFu;
  t.turno_s = 12345;
  uint8_t b[GUARDADO_PARTIDA_TAM];
  COMPROBAR(guardado_codificar_partida(p, t, b, sizeof b) == sizeof b);
  Partida leida(juego_magic());
  EstadoTurnos lt;
  COMPROBAR(guardado_decodificar_partida(b, sizeof b, leida, lt));
  COMPROBAR(lt == t && leida.config().turnos && s_partida_igual(leida, p));
  // Con TURNOS y sin empezar (la ruleta del principio sin confirmar): sin turno, con duración.
  EstadoTurnos sin;
  sin.partida_s = 42;
  COMPROBAR(guardado_codificar_partida(p, sin, b, sizeof b) == sizeof b);
  COMPROBAR(guardado_decodificar_partida(b, sizeof b, leida, lt) && lt == sin);
  // Si falla, ni la partida ni el turno cambian.
  b[44] = 7;
  EstadoTurnos antes = lt;
  COMPROBAR(!guardado_decodificar_partida(b, sizeof b, leida, lt) && lt == antes);
}

// --- Ajustes de la pantalla ---

// Codifica a, la decodifica y dice si salen los mismos (ya normalizados).
static bool s_ida_vuelta_ajustes(const AjustesPantalla &a) {
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a, b);
  AjustesPantalla leidos;
  leidos.brillo = 2;   // valores distintos, para ver que se sobrescriben
  leidos.atenuar = 3;
  leidos.apagar = 4;
  leidos.bateria_porcentaje = !a.bateria_porcentaje;
  leidos.idioma = a.idioma == Idioma::Es ? Idioma::En : Idioma::Es;
  leidos.bluetooth = !a.bluetooth;
  leidos.vibracion = !a.vibracion;
  return guardado_decodificar_ajustes(b, sizeof b, leidos) &&
         leidos == ajustes_normalizados(a);
}

static void prueba_ajustes_ida_vuelta() {
  COMPROBAR(GUARDADO_AJUSTES_TAM == 8);
  COMPROBAR(GUARDADO_AJUSTES_VERSION == 6);   // paso 82.1: VIBRACIÓN
  COMPROBAR(s_ida_vuelta_ajustes(AjustesPantalla{}));

  // Todas las combinaciones válidas.
  AjustesPantalla a;
  for (int br = AJUSTES_BRILLO_MIN; br <= AJUSTES_BRILLO_MAX; br++) {
    for (int at = 0; at < AJUSTES_ATENUAR_OPCIONES; at++) {
      for (int ap = 0; ap < AJUSTES_APAGAR_OPCIONES; ap++) {
        for (bool bp : {false, true}) {
          for (Idioma id : {Idioma::Es, Idioma::En}) {
            for (bool bt : {false, true}) {
              for (bool vi : {false, true}) {
                a.brillo = br;
                a.atenuar = at;
                a.apagar = ap;
                a.bateria_porcentaje = bp;
                a.idioma = id;
                a.bluetooth = bt;
                a.vibracion = vi;
                COMPROBAR(s_ida_vuelta_ajustes(a));
              }
            }
          }
        }
      }
    }
  }

  // Fuera de rango se guardan normalizados.
  a.brillo = 300;
  a.atenuar = -2;
  a.apagar = 7;
  a.idioma = static_cast<Idioma>(9);
  COMPROBAR(s_ida_vuelta_ajustes(a));
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a, b);
  AjustesPantalla leidos;
  COMPROBAR(guardado_decodificar_ajustes(b, sizeof b, leidos));
  COMPROBAR(leidos.brillo == AJUSTES_BRILLO_MAX);
  COMPROBAR(leidos.atenuar == 0);
  COMPROBAR(leidos.apagar == AJUSTES_APAGAR_OPCIONES - 1);
  COMPROBAR(leidos.idioma == IDIOMA_DEFECTO);   // un idioma que no hay: el de serie
}

static void prueba_ajustes_bytes() {
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(AjustesPantalla{}, b);
  // Versión 6, 4, 30 S, 2 MIN, SÍ, ES, el byte 6, BLUETOOTH (paso 77): NO de serie, y el 7,
  // VIBRACIÓN (paso 82.1): SÍ de serie.
  const uint8_t defecto[] = {0x06, 0x04, 0x01, 0x01, 0x01, 0x00, 0x00, 0x01};
  static_assert(sizeof defecto == GUARDADO_AJUSTES_TAM, "");
  COMPROBAR(std::memcmp(b, defecto, sizeof b) == 0);

  AjustesPantalla a;
  a.brillo = 2;
  a.atenuar = 3;   // NUNCA
  a.apagar = 4;    // NUNCA
  a.bateria_porcentaje = false;
  guardado_codificar_ajustes(a, b);
  const uint8_t nunca_no[] = {0x06, 0x02, 0x03, 0x04, 0x00, 0x00, 0x00, 0x01};
  COMPROBAR(std::memcmp(b, nunca_no, sizeof b) == 0);

  a.bateria_porcentaje = true;
  guardado_codificar_ajustes(a, b);
  const uint8_t nunca_si[] = {0x06, 0x02, 0x03, 0x04, 0x01, 0x00, 0x00, 0x01};
  COMPROBAR(std::memcmp(b, nunca_si, sizeof b) == 0);

  a.idioma = Idioma::En;
  guardado_codificar_ajustes(a, b);
  const uint8_t nunca_si_en[] = {0x06, 0x02, 0x03, 0x04, 0x01, 0x01, 0x00, 0x01};
  COMPROBAR(std::memcmp(b, nunca_si_en, sizeof b) == 0);

  a.bluetooth = true;
  guardado_codificar_ajustes(a, b);
  const uint8_t con_bluetooth[] = {0x06, 0x02, 0x03, 0x04, 0x01, 0x01, 0x01, 0x01};
  COMPROBAR(std::memcmp(b, con_bluetooth, sizeof b) == 0);

  a.vibracion = false;
  guardado_codificar_ajustes(a, b);
  const uint8_t sin_vibracion[] = {0x06, 0x02, 0x03, 0x04, 0x01, 0x01, 0x01, 0x00};
  COMPROBAR(std::memcmp(b, sin_vibracion, sizeof b) == 0);
}

// true si decodificar b falla y deja los ajustes tal cual estaban (unos que no son los
// de serie, para notar si se tocan).
static bool s_rechaza_ajustes(const uint8_t *b, size_t tam) {
  AjustesPantalla salida;
  salida.brillo = 3;
  salida.atenuar = 2;
  salida.apagar = 0;
  salida.bateria_porcentaje = false;
  salida.idioma = Idioma::En;
  salida.bluetooth = true;
  salida.vibracion = false;
  const AjustesPantalla antes = salida;
  return !guardado_decodificar_ajustes(b, tam, salida) && salida == antes;
}

static void prueba_ajustes_rechazos() {
  uint8_t bien[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(AjustesPantalla{}, bien);

  uint8_t largo[GUARDADO_AJUSTES_TAM + 1] = {};
  std::memcpy(largo, bien, sizeof bien);
  // Con 7 bytes y la versión 6 no es ni la v6 (tamaño) ni la v5 (versión).
  COMPROBAR(s_rechaza_ajustes(bien, sizeof bien - 1));
  COMPROBAR(s_rechaza_ajustes(bien, sizeof bien - 2));
  COMPROBAR(s_rechaza_ajustes(largo, sizeof largo));
  COMPROBAR(s_rechaza_ajustes(bien, 0));
  COMPROBAR(s_rechaza_ajustes(nullptr, GUARDADO_AJUSTES_TAM));
  COMPROBAR(s_rechaza_ajustes(nullptr, GUARDADO_AJUSTES_V5_TAM));
  COMPROBAR(s_rechaza_ajustes(nullptr, GUARDADO_AJUSTES_V3_TAM));
  COMPROBAR(s_rechaza_ajustes(nullptr, GUARDADO_AJUSTES_V2_TAM));
  COMPROBAR(s_rechaza_ajustes(nullptr, GUARDADO_AJUSTES_V1_TAM));

  // Cambia el byte i por v en una copia de bien y comprueba que se rechaza.
  auto rechaza_con = [&](size_t i, uint8_t v) {
    uint8_t b[GUARDADO_AJUSTES_TAM];
    std::memcpy(b, bien, sizeof b);
    b[i] = v;
    return s_rechaza_ajustes(b, sizeof b);
  };
  COMPROBAR(rechaza_con(0, 0));      // versión distinta
  COMPROBAR(rechaza_con(0, 1));      // la v1 mide 4 bytes, no 8
  COMPROBAR(rechaza_con(0, 2));      // la v2 mide 5 bytes, no 8
  COMPROBAR(rechaza_con(0, 3));      // la v3 mide 6 bytes, no 8
  COMPROBAR(rechaza_con(0, 4));      // la v4 mide 7 bytes, no 8
  COMPROBAR(rechaza_con(0, 5));      // la v5 mide 7 bytes, no 8
  COMPROBAR(rechaza_con(0, 7));      // una versión que aún no existe
  COMPROBAR(rechaza_con(1, 0));      // brillo < AJUSTES_BRILLO_MIN
  COMPROBAR(rechaza_con(1, 6));      // brillo > AJUSTES_BRILLO_MAX
  COMPROBAR(rechaza_con(1, 0xFF));
  COMPROBAR(rechaza_con(2, 4));      // atenuar: solo hay 4 opciones (0..3)
  COMPROBAR(rechaza_con(2, 0xFF));
  COMPROBAR(rechaza_con(3, 5));      // apagar: solo hay 5 opciones (0..4)
  COMPROBAR(rechaza_con(3, 0xFF));
  COMPROBAR(rechaza_con(4, 2));      // porcentaje: solo 0x00 (NO) o 0x01 (SÍ)
  COMPROBAR(rechaza_con(4, 0xFF));
  COMPROBAR(rechaza_con(5, 2));      // idioma: solo hay 2 (0 = ES, 1 = EN)
  COMPROBAR(rechaza_con(5, 0xFF));
  COMPROBAR(rechaza_con(6, 2));      // BLUETOOTH: solo 0x00 (NO) o 0x01 (SÍ)
  COMPROBAR(rechaza_con(6, 0xFF));
  COMPROBAR(rechaza_con(7, 2));      // VIBRACIÓN: solo 0x00 (NO) o 0x01 (SÍ)
  COMPROBAR(rechaza_con(7, 0xFF));
  COMPROBAR(!rechaza_con(1, 1));     // los extremos sí valen
  COMPROBAR(!rechaza_con(1, 5));
  COMPROBAR(!rechaza_con(2, 0));
  COMPROBAR(!rechaza_con(2, 3));
  COMPROBAR(!rechaza_con(3, 0));
  COMPROBAR(!rechaza_con(3, 4));
  COMPROBAR(!rechaza_con(4, 0));
  COMPROBAR(!rechaza_con(4, 1));
  COMPROBAR(!rechaza_con(5, 0));
  COMPROBAR(!rechaza_con(5, 1));
  COMPROBAR(!rechaza_con(6, 0));
  COMPROBAR(!rechaza_con(6, 1));
  COMPROBAR(!rechaza_con(7, 0));
  COMPROBAR(!rechaza_con(7, 1));
}

// La v5 de los ajustes (7 bytes, pasos 77 a 81): sin el byte 7, VIBRACIÓN. Se lee con todo lo suyo
// y VIBRACIÓN en SÍ (la de serie: hasta la v6 siempre vibraba), y al reescribirla sale la v6, con el
// byte 7 a 0x01. Es lo que tienen todas las placas de la 0.77 a la 0.81.
static void prueba_ajustes_migrar_v5() {
  COMPROBAR(GUARDADO_AJUSTES_V5 == 5);
  COMPROBAR(GUARDADO_AJUSTES_V5_TAM == 7);
  // brillo 2, NUNCA, NUNCA, NO, EN y BLUETOOTH en SÍ: todo lo contrario de los de serie.
  const uint8_t v5[] = {0x05, 0x02, 0x03, 0x04, 0x00, 0x01, 0x01};
  AjustesPantalla a;
  a.vibracion = false;   // para ver que la migración la pone en SÍ
  COMPROBAR(guardado_decodificar_ajustes(v5, sizeof v5, a));
  COMPROBAR(a.brillo == 2 && a.atenuar == 3 && a.apagar == 4 && !a.bateria_porcentaje &&
            a.idioma == Idioma::En && a.bluetooth && a.vibracion);
  // Lo migrado se vuelve a escribir ya en la v6, y se lee igual (ida y vuelta).
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a, b);
  const uint8_t v6[] = {0x06, 0x02, 0x03, 0x04, 0x00, 0x01, 0x01, 0x01};
  COMPROBAR(std::memcmp(b, v6, sizeof b) == 0);
  AjustesPantalla otra;
  COMPROBAR(guardado_decodificar_ajustes(b, sizeof b, otra) && otra == a);
  // Con BLUETOOTH en NO también.
  const uint8_t v5_no[] = {0x05, 0x02, 0x03, 0x04, 0x00, 0x01, 0x00};
  COMPROBAR(guardado_decodificar_ajustes(v5_no, sizeof v5_no, a));
  COMPROBAR(!a.bluetooth && a.vibracion);
  // Los de serie de la v5 son los de serie de ahora.
  const uint8_t v5_defecto[] = {0x05, 0x04, 0x01, 0x01, 0x01, 0x00, 0x00};
  AjustesPantalla d;
  d.brillo = 1;
  d.vibracion = false;
  COMPROBAR(guardado_decodificar_ajustes(v5_defecto, sizeof v5_defecto, d));
  COMPROBAR(d == AjustesPantalla{});
  // Una v5 mal formada se rechaza sin tocar salida.
  const uint8_t bt_2[] = {0x05, 0x02, 0x03, 0x04, 0x00, 0x01, 0x02};
  const uint8_t brillo_0[] = {0x05, 0x00, 0x03, 0x04, 0x00, 0x01, 0x01};
  const uint8_t version_6[] = {0x06, 0x02, 0x03, 0x04, 0x00, 0x01, 0x01};   // la v6 mide 8
  COMPROBAR(s_rechaza_ajustes(bt_2, sizeof bt_2));
  COMPROBAR(s_rechaza_ajustes(brillo_0, sizeof brillo_0));
  COMPROBAR(s_rechaza_ajustes(version_6, sizeof version_6));
  // Y una v6 con 7 bytes, o una v5 con 8, tampoco: tamaño y versión van juntos.
  const uint8_t v5_largo[] = {0x05, 0x02, 0x03, 0x04, 0x00, 0x01, 0x01, 0x01};
  COMPROBAR(s_rechaza_ajustes(v5_largo, sizeof v5_largo));
}

// La v4 de los ajustes (7 bytes, paso 77): su byte 6 fue la AYUDA (SÍ o NO, del 53.6 al 60) y
// luego no se usaba. La v5 lo usa para BLUETOOTH, así que una v4 se lee con BLUETOOTH en NO, sea
// 0x00 o 0x01 su byte 6; otro valor se rechaza; y al reescribirla sale la v6 con el byte 6 a 0x00 (y el 7, VIBRACIÓN, a 0x01).
static void prueba_ajustes_migrar_v4() {
  COMPROBAR(GUARDADO_AJUSTES_V4 == 4);
  COMPROBAR(GUARDADO_AJUSTES_V4_TAM == 7);
  const uint8_t con_si[] = {0x04, 0x02, 0x03, 0x04, 0x00, 0x01, 0x01};
  const uint8_t con_no[] = {0x04, 0x02, 0x03, 0x04, 0x00, 0x01, 0x00};
  AjustesPantalla a_si;
  AjustesPantalla a_no;
  a_si.bluetooth = true;   // para ver que la migración lo pone en NO
  a_no.bluetooth = true;
  COMPROBAR(guardado_decodificar_ajustes(con_si, sizeof con_si, a_si));
  COMPROBAR(guardado_decodificar_ajustes(con_no, sizeof con_no, a_no));
  COMPROBAR(a_si == a_no);
  COMPROBAR(a_no.brillo == 2 && a_no.atenuar == 3 && a_no.apagar == 4 &&
            !a_no.bateria_porcentaje && a_no.idioma == Idioma::En && !a_no.bluetooth);
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a_no, b);
  const uint8_t v6[] = {0x06, 0x02, 0x03, 0x04, 0x00, 0x01, 0x00, 0x01};
  COMPROBAR(std::memcmp(b, v6, sizeof b) == 0);
  const uint8_t con_2[] = {0x04, 0x02, 0x03, 0x04, 0x00, 0x01, 0x02};
  COMPROBAR(s_rechaza_ajustes(con_2, sizeof con_2));
  // Los demás campos de la v4 se validan como siempre.
  const uint8_t brillo_0[] = {0x04, 0x00, 0x03, 0x04, 0x00, 0x01, 0x01};
  const uint8_t idioma_2[] = {0x04, 0x02, 0x03, 0x04, 0x00, 0x02, 0x01};
  COMPROBAR(s_rechaza_ajustes(brillo_0, sizeof brillo_0));
  COMPROBAR(s_rechaza_ajustes(idioma_2, sizeof idioma_2));
}

// Ajustes guardados con la v1 (4 bytes, sin el % de la batería): se migran.
static void prueba_ajustes_migrar_v1() {
  COMPROBAR(GUARDADO_AJUSTES_V1 == 1);
  COMPROBAR(GUARDADO_AJUSTES_V1_TAM == 4);

  const uint8_t v1[] = {0x01, 0x02, 0x03, 0x04};
  AjustesPantalla a;
  a.bateria_porcentaje = false;   // para ver que la migración pone el de serie
  COMPROBAR(guardado_decodificar_ajustes(v1, sizeof v1, a));
  COMPROBAR(a.brillo == 2);
  COMPROBAR(a.atenuar == 3);
  COMPROBAR(a.apagar == 4);
  COMPROBAR(a.bateria_porcentaje == true);
  COMPROBAR(a.idioma == IDIOMA_DEFECTO);

  // Lo migrado se vuelve a escribir ya en la v6, con BLUETOOTH en NO.
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a, b);
  const uint8_t v6[] = {0x06, 0x02, 0x03, 0x04, 0x01, 0x00, 0x00, 0x01};
  COMPROBAR(std::memcmp(b, v6, sizeof b) == 0);

  // Los de serie de la v1 son los de serie de ahora.
  const uint8_t v1_defecto[] = {0x01, 0x04, 0x01, 0x01};
  AjustesPantalla d;
  d.brillo = 1;
  d.bateria_porcentaje = false;
  d.idioma = Idioma::En;
  COMPROBAR(guardado_decodificar_ajustes(v1_defecto, sizeof v1_defecto, d));
  COMPROBAR(d == AjustesPantalla{});

  // Una v1 mal formada se rechaza sin tocar salida.
  const uint8_t brillo_0[] = {0x01, 0x00, 0x01, 0x01};
  const uint8_t brillo_6[] = {0x01, 0x06, 0x01, 0x01};
  const uint8_t atenuar_4[] = {0x01, 0x04, 0x04, 0x01};
  const uint8_t apagar_5[] = {0x01, 0x04, 0x01, 0x05};
  const uint8_t version_0[] = {0x00, 0x04, 0x01, 0x01};
  const uint8_t version_2[] = {0x02, 0x04, 0x01, 0x01};   // la v2 mide 5 bytes, no 4
  const uint8_t version_3[] = {0x03, 0x04, 0x01, 0x01};   // la v3 mide 6 bytes, no 4
  const uint8_t version_4[] = {0x04, 0x04, 0x01, 0x01};   // la v4 mide 7 bytes, no 4
  COMPROBAR(s_rechaza_ajustes(brillo_0, sizeof brillo_0));
  COMPROBAR(s_rechaza_ajustes(brillo_6, sizeof brillo_6));
  COMPROBAR(s_rechaza_ajustes(atenuar_4, sizeof atenuar_4));
  COMPROBAR(s_rechaza_ajustes(apagar_5, sizeof apagar_5));
  COMPROBAR(s_rechaza_ajustes(version_0, sizeof version_0));
  COMPROBAR(s_rechaza_ajustes(version_2, sizeof version_2));
  COMPROBAR(s_rechaza_ajustes(version_3, sizeof version_3));
  COMPROBAR(s_rechaza_ajustes(version_4, sizeof version_4));
  COMPROBAR(s_rechaza_ajustes(v1, sizeof v1 - 1));   // 3 bytes
}

// Ajustes guardados con la v2 (5 bytes, sin el idioma): se migran con el de serie.
static void prueba_ajustes_migrar_v2() {
  COMPROBAR(GUARDADO_AJUSTES_V2 == 2);
  COMPROBAR(GUARDADO_AJUSTES_V2_TAM == 5);

  // brillo 2, NUNCA, NUNCA, NO: todo lo contrario de los de serie, para ver que se
  // conserva.
  const uint8_t v2[] = {0x02, 0x02, 0x03, 0x04, 0x00};
  AjustesPantalla a;
  a.idioma = Idioma::En;   // para ver que la migración pone el de serie
  COMPROBAR(guardado_decodificar_ajustes(v2, sizeof v2, a));
  COMPROBAR(a.brillo == 2);
  COMPROBAR(a.atenuar == 3);
  COMPROBAR(a.apagar == 4);
  COMPROBAR(a.bateria_porcentaje == false);
  COMPROBAR(a.idioma == IDIOMA_DEFECTO);
  COMPROBAR(a.idioma == Idioma::Es);

  // Lo migrado se vuelve a escribir ya en la v6, con el idioma en el byte 5 y BLUETOOTH (byte 6)
  // en NO.
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a, b);
  const uint8_t v6[] = {0x06, 0x02, 0x03, 0x04, 0x00, 0x00, 0x00, 0x01};
  COMPROBAR(std::memcmp(b, v6, sizeof b) == 0);

  // Con SÍ también.
  const uint8_t v2_si[] = {0x02, 0x05, 0x00, 0x00, 0x01};
  COMPROBAR(guardado_decodificar_ajustes(v2_si, sizeof v2_si, a));
  COMPROBAR(a.brillo == 5);
  COMPROBAR(a.atenuar == 0);
  COMPROBAR(a.apagar == 0);
  COMPROBAR(a.bateria_porcentaje == true);
  COMPROBAR(a.idioma == IDIOMA_DEFECTO);

  // Los de serie de la v2 son los de serie de ahora.
  const uint8_t v2_defecto[] = {0x02, 0x04, 0x01, 0x01, 0x01};
  AjustesPantalla d;
  d.brillo = 1;
  d.bateria_porcentaje = false;
  d.idioma = Idioma::En;
  COMPROBAR(guardado_decodificar_ajustes(v2_defecto, sizeof v2_defecto, d));
  COMPROBAR(d == AjustesPantalla{});

  // Una v2 mal formada se rechaza sin tocar salida.
  const uint8_t brillo_0[] = {0x02, 0x00, 0x01, 0x01, 0x01};
  const uint8_t atenuar_4[] = {0x02, 0x04, 0x04, 0x01, 0x01};
  const uint8_t apagar_5[] = {0x02, 0x04, 0x01, 0x05, 0x01};
  const uint8_t porcentaje_2[] = {0x02, 0x04, 0x01, 0x01, 0x02};
  const uint8_t version_1[] = {0x01, 0x04, 0x01, 0x01, 0x01};   // la v1 mide 4 bytes
  const uint8_t version_3[] = {0x03, 0x04, 0x01, 0x01, 0x01};   // la v3 mide 6 bytes
  COMPROBAR(s_rechaza_ajustes(brillo_0, sizeof brillo_0));
  COMPROBAR(s_rechaza_ajustes(atenuar_4, sizeof atenuar_4));
  COMPROBAR(s_rechaza_ajustes(apagar_5, sizeof apagar_5));
  COMPROBAR(s_rechaza_ajustes(porcentaje_2, sizeof porcentaje_2));
  COMPROBAR(s_rechaza_ajustes(version_1, sizeof version_1));
  COMPROBAR(s_rechaza_ajustes(version_3, sizeof version_3));
}

// Ajustes guardados con la v3 (6 bytes, sin el byte 6, que fue la ayuda del paso 53.6): se
// migran conservando todo. Es lo que tienen las placas de la 0.34 a la 0.52.
static void prueba_ajustes_migrar_v3() {
  COMPROBAR(GUARDADO_AJUSTES_V3 == 3);
  COMPROBAR(GUARDADO_AJUSTES_V3_TAM == 6);

  // brillo 2, NUNCA, NUNCA, NO, EN: todo lo contrario de los de serie.
  const uint8_t v3[] = {0x03, 0x02, 0x03, 0x04, 0x00, 0x01};
  AjustesPantalla a;
  COMPROBAR(guardado_decodificar_ajustes(v3, sizeof v3, a));
  COMPROBAR(a.brillo == 2);
  COMPROBAR(a.atenuar == 3);
  COMPROBAR(a.apagar == 4);
  COMPROBAR(a.bateria_porcentaje == false);
  COMPROBAR(a.idioma == Idioma::En);

  // Lo migrado se vuelve a escribir ya en la v6, con BLUETOOTH (byte 6) en NO.
  uint8_t b[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a, b);
  const uint8_t v6[] = {0x06, 0x02, 0x03, 0x04, 0x00, 0x01, 0x00, 0x01};
  COMPROBAR(std::memcmp(b, v6, sizeof b) == 0);

  // Los de serie de la v3 son los de serie de ahora.
  const uint8_t v3_defecto[] = {0x03, 0x04, 0x01, 0x01, 0x01, 0x00};
  AjustesPantalla d;
  d.brillo = 1;
  d.idioma = Idioma::En;
  COMPROBAR(guardado_decodificar_ajustes(v3_defecto, sizeof v3_defecto, d));
  COMPROBAR(d == AjustesPantalla{});

  // Una v3 mal formada se rechaza sin tocar salida.
  const uint8_t porcentaje_2[] = {0x03, 0x04, 0x01, 0x01, 0x02, 0x00};
  const uint8_t idioma_2[] = {0x03, 0x04, 0x01, 0x01, 0x01, 0x02};
  const uint8_t version_2[] = {0x02, 0x04, 0x01, 0x01, 0x01, 0x00};   // la v2 mide 5
  const uint8_t version_4[] = {0x04, 0x04, 0x01, 0x01, 0x01, 0x00};   // la v4 mide 7
  COMPROBAR(s_rechaza_ajustes(porcentaje_2, sizeof porcentaje_2));
  COMPROBAR(s_rechaza_ajustes(idioma_2, sizeof idioma_2));
  COMPROBAR(s_rechaza_ajustes(version_2, sizeof version_2));
  COMPROBAR(s_rechaza_ajustes(version_4, sizeof version_4));

  // Y una v3 con un byte de más no es una v4: la versión no casa.
  const uint8_t v3_largo[] = {0x03, 0x04, 0x01, 0x01, 0x01, 0x00, 0x01};
  COMPROBAR(s_rechaza_ajustes(v3_largo, sizeof v3_largo));
}

// Cada clave tiene su versión: la de la configuración y la partida (5, con TURNOS)
// y la de los ajustes (6, con el byte 7, VIBRACIÓN, paso 82.1; el 6, que fue la ayuda, es BLUETOOTH
// desde el 77) suben por separado: VIBRACIÓN no toca la config ni la partida.
static void prueba_versiones() {
  COMPROBAR(GUARDADO_VERSION == 5);
  COMPROBAR(GUARDADO_AJUSTES_VERSION == 6);
  // La configuración (11 bytes; 10 la v4) y los ajustes (8, o 7, 6, 5 y 4 los viejos) no miden lo
  // mismo: unos bytes de configuración no se leen como ajustes, ni al revés.
  COMPROBAR(GUARDADO_CONFIG_TAM != GUARDADO_AJUSTES_TAM);
  COMPROBAR(GUARDADO_CONFIG_TAM != GUARDADO_AJUSTES_V5_TAM);
  COMPROBAR(GUARDADO_CONFIG_TAM != GUARDADO_AJUSTES_V3_TAM);
  COMPROBAR(GUARDADO_CONFIG_TAM != GUARDADO_AJUSTES_V2_TAM);
  COMPROBAR(GUARDADO_CONFIG_TAM != GUARDADO_AJUSTES_V1_TAM);
  COMPROBAR(CONFIG_V4_TAM != GUARDADO_AJUSTES_TAM && CONFIG_V4_TAM != GUARDADO_AJUSTES_V3_TAM);
  uint8_t config[GUARDADO_CONFIG_TAM];
  guardado_codificar_config(juego_magic(), magic_commander(), config, sizeof config);
  COMPROBAR(s_rechaza_ajustes(config, sizeof config));
  ConfigPartida por_defecto = config_de_serie(juego_magic());
  guardado_codificar_config(juego_magic(), por_defecto, config, sizeof config);
  COMPROBAR(s_rechaza_ajustes(config, sizeof config));

  uint8_t ajustes[GUARDADO_AJUSTES_TAM];
  ConfigPartida c = config_de_serie(juego_magic());
  const ConfigPartida antes = c;
  guardado_codificar_ajustes(AjustesPantalla{}, ajustes);
  COMPROBAR(!guardado_decodificar_config(juego_magic(), ajustes, sizeof ajustes, c));
  AjustesPantalla a;
  a.bateria_porcentaje = false;
  guardado_codificar_ajustes(a, ajustes);
  COMPROBAR(!guardado_decodificar_config(juego_magic(), ajustes, sizeof ajustes, c));
  COMPROBAR(s_config_igual(c, antes));

  // Y unos ajustes v1 (4 bytes, versión 1) tampoco pasan por configuración: no miden 10.
  const uint8_t v1[] = {0x01, 0x04, 0x01, 0x01};
  COMPROBAR(!guardado_decodificar_config(juego_magic(), v1, sizeof v1, c));
  // Ni unos v2 (5 bytes, versión 2).
  const uint8_t v2[] = {0x02, 0x04, 0x01, 0x01, 0x01};
  COMPROBAR(!guardado_decodificar_config(juego_magic(), v2, sizeof v2, c));
  COMPROBAR(s_config_igual(c, antes));
}

// El formato sale de la definición (paso 37.3): otra definición, otros bytes.
static void prueba_formato_derivado() {
  // Sin comandante: la config igual (sigue el byte de los activables, con un bit), y el
  // bloque de jugador sin sus 4 casillas: 3 bytes.
  DefinicionJuego sin = juego_magic();
  sin.n_contadores = 2;
  for (PresetJuego &p : sin.presets) p.n_valores = 2;
  COMPROBAR(guardado_config_tam(sin) == 11);
  COMPROBAR(guardado_partida_tam(sin) == 11 + 4 * 3 + GUARDADO_TURNO_TAM);
  Partida p(sin, config_de_serie(sin));
  p.sumar(0, VIDAS, -5);
  p.sumar(1, VENENO, 7);
  uint8_t b[GUARDADO_PARTIDA_MAX];
  const size_t n = guardado_codificar_partida(p, b, sizeof b);
  COMPROBAR(n == 35);
  COMPROBAR(b[11] == 35 && b[12] == 0 && b[13] == 0);   // J1: vidas 35, veneno 0
  COMPROBAR(b[14] == 40 && b[15] == 0 && b[16] == 7);   // J2: vidas 40, veneno 7
  Partida leida(sin);
  COMPROBAR(guardado_decodificar_partida(b, n, leida));
  COMPROBAR(leida.valor(0, VIDAS) == 35 && leida.valor(1, VENENO) == 7);
  COMPROBAR(!guardado_decodificar_partida(b, n + 1, leida));
  // No cabe: no escribe nada.
  uint8_t poco[34];
  COMPROBAR(guardado_codificar_partida(p, poco, sizeof poco) == 0);
  COMPROBAR(guardado_codificar_config(sin, p.config(), nullptr, 10) == 0);

  // Un rango que no cabe en un byte pasa a 2: veneno hasta 300.
  DefinicionJuego ancho = juego_magic();
  ancho.contadores[MAGIC_VENENO].maximo = 300;
  COMPROBAR(guardado_partida_tam(ancho) == 11 + 4 * 9 + GUARDADO_TURNO_TAM);
  // Sin ajustes: la config sin vidas de inicio ni byte de activables.
  DefinicionJuego fijo = juego_magic();
  for (int i = 0; i < fijo.n_contadores; i++) fijo.contadores[i].ajuste = {};
  for (int m = 0; m < fijo.n_marcadores; m++) fijo.marcadores[m].ajuste = {};   // paso 70.1
  fijo.n_presets = 0;
  COMPROBAR(guardado_config_tam(fijo) == 1 + 1 + 1 + 4 + 1);
  uint8_t c[GUARDADO_CONFIG_MAX];
  const size_t m = guardado_codificar_config(fijo, config_de_serie(fijo), c, sizeof c);
  COMPROBAR(m == 8);
  ConfigPartida cl = config_de_serie(juego_magic());
  COMPROBAR(guardado_decodificar_config(fijo, c, m, cl));
  COMPROBAR(cl == config_de_serie(fijo));
}

// El juego activo y la huella (paso 48.5): sus bytes, sus rechazos y cuándo la config y
// la partida guardadas son del juego que se va a jugar.
static void prueba_juego_y_huella() {
  uint8_t b[GUARDADO_JUEGO_TAM];
  COMPROBAR(guardado_codificar_juego("magic", b));
  const uint8_t esperado[GUARDADO_JUEGO_TAM] = {'m', 'a', 'g', 'i', 'c'};
  COMPROBAR(std::memcmp(b, esperado, sizeof b) == 0);
  char id[GUARDADO_JUEGO_TAM];
  COMPROBAR(guardado_decodificar_juego(b, sizeof b, id) && igual(id, "magic"));
  // El más largo (JUEGO_ID_MAX) cabe, con su '\0'.
  COMPROBAR(guardado_codificar_juego("abcdefghijklmno", b));
  COMPROBAR(guardado_decodificar_juego(b, sizeof b, id) && igual(id, "abcdefghijklmno"));
  // Ids que no valen no se escriben (b no cambia).
  COMPROBAR(!guardado_codificar_juego("abcdefghijklmnop", b));
  COMPROBAR(!guardado_codificar_juego("Magic", b));
  COMPROBAR(!guardado_codificar_juego("", b));
  COMPROBAR(!guardado_codificar_juego(nullptr, b));
  COMPROBAR(guardado_decodificar_juego(b, sizeof b, id) && igual(id, "abcdefghijklmno"));
  // Al leer: otro tamaño, sin '\0', algo detrás del '\0', vacío o con letras que no.
  COMPROBAR(guardado_codificar_juego("magic", b));
  COMPROBAR(!guardado_decodificar_juego(b, sizeof b - 1, id) && igual(id, ""));
  COMPROBAR(!guardado_decodificar_juego(nullptr, sizeof b, id));
  uint8_t mal[GUARDADO_JUEGO_TAM];
  std::memset(mal, 'a', sizeof mal);
  COMPROBAR(!guardado_decodificar_juego(mal, sizeof mal, id));
  std::memcpy(mal, b, sizeof mal);
  mal[GUARDADO_JUEGO_TAM - 1] = 'x';
  COMPROBAR(!guardado_decodificar_juego(mal, sizeof mal, id));
  std::memset(mal, 0, sizeof mal);
  COMPROBAR(!guardado_decodificar_juego(mal, sizeof mal, id));
  mal[0] = 'M';
  COMPROBAR(!guardado_decodificar_juego(mal, sizeof mal, id) && igual(id, ""));

  // La huella, en little-endian.
  uint8_t h[GUARDADO_HUELLA_TAM];
  guardado_codificar_huella(0x55806E33u, h);
  COMPROBAR(h[0] == 0x33 && h[1] == 0x6E && h[2] == 0x80 && h[3] == 0x55);
  COMPROBAR(guardado_decodificar_huella(h) == 0x55806E33u);
  guardado_codificar_huella(0xFFFFFFFFu, h);
  COMPROBAR(guardado_decodificar_huella(h) == 0xFFFFFFFFu);

  // La de antes del paso 48.5 es la de magic.json v2 (el único juego hasta la 0.47).
  COMPROBAR(GUARDADO_HUELLA_ANTERIOR == MAGIC_V2_HUELLA);
  // Desde el paso 63 ningún juego la tiene (magic.json v3 es otro fichero).
  COMPROBAR(juego_magic().huella != GUARDADO_HUELLA_ANTERIOR);
  COMPROBAR(juego_magic_en().huella != GUARDADO_HUELLA_ANTERIOR);
  // Con huella guardada manda ella; sin ella, la anterior: una placa de la 0.47 que
  // recibía magic.json v2 conservaba lo suyo, y con otro juego empieza de cero.
  COMPROBAR(guardado_es_del_juego(true, 0x12345678u, 0x12345678u));
  COMPROBAR(!guardado_es_del_juego(true, 0x12345678u, MAGIC_V2_HUELLA));
  COMPROBAR(guardado_es_del_juego(false, 0, MAGIC_V2_HUELLA));
  COMPROBAR(guardado_es_del_juego(false, 0x12345678u, MAGIC_V2_HUELLA));
  COMPROBAR(!guardado_es_del_juego(false, 0, 0x12345678u));
}

// Paso 62: los nombres de los jugadores van en la RAM con la config y la partida, pero NO en sus
// bytes (tienen su propia clave, app/nombres): con nombres, los mismos bytes y del mismo
// tamaño, y al leerlos salen sin nombres.
static void prueba_nombres_fuera() {
  const DefinicionJuego &def = juego_magic();
  ConfigPartida sin = config_de_serie(def);
  ConfigPartida con = sin;
  nombre_copiar(con.nombres[0], "ANA");
  nombre_copiar(con.nombres[1], "LUIS");
  nombre_copiar(con.nombres[3], "WWWWWWG");
  uint8_t a[GUARDADO_CONFIG_MAX], b[GUARDADO_CONFIG_MAX];
  const size_t na = guardado_codificar_config(def, sin, a, sizeof a);
  const size_t nb = guardado_codificar_config(def, con, b, sizeof b);
  COMPROBAR(na == GUARDADO_CONFIG_TAM && nb == na);
  COMPROBAR(std::memcmp(a, b, na) == 0);
  ConfigPartida leida = con;
  COMPROBAR(guardado_decodificar_config(def, b, nb, leida));
  COMPROBAR(leida == sin);
  for (int j = 0; j < JUGADORES_MAX; j++) COMPROBAR(leida.nombres[j][0] == '\0');

  Partida p_sin(def, sin), p_con(def, con);
  COMPROBAR(igual(p_con.config().nombres[1], "LUIS"));
  uint8_t pa[GUARDADO_PARTIDA_MAX], pb[GUARDADO_PARTIDA_MAX];
  const size_t npa = guardado_codificar_partida(p_sin, pa, sizeof pa);
  const size_t npb = guardado_codificar_partida(p_con, pb, sizeof pb);
  COMPROBAR(npa == GUARDADO_PARTIDA_TAM && npb == npa);
  COMPROBAR(std::memcmp(pa, pb, npa) == 0);
  Partida p_leida(def);
  COMPROBAR(guardado_decodificar_partida(pb, npb, p_leida));
  for (int j = 0; j < JUGADORES_MAX; j++) COMPROBAR(p_leida.config().nombres[j][0] == '\0');
  // Y el .ino se los pone (Partida::poner_nombres), limpios como en la config.
  p_leida.poner_nombres(con.nombres);
  COMPROBAR(p_leida.config() == p_con.config());
}

// Paso 70.1: los marcadores activables, en el byte de los activables detrás de los contadores
// (Magic: bits 3 a 6), sin subir GUARDADO_VERSION ni cambiar lo que mide Magic. Un juego sin
// contadores activables (Catán) gana ese byte.
static void prueba_marcadores_activables() {
  DefinicionJuego d = juego_magic();
  for (int m = 0; m < d.n_marcadores; m++) d.marcadores[m].ajuste = {TipoAjuste::Activable, 0, 0, 1, 0};
  d.marcadores[2].ajuste = {};   // DÍA Y NOCHE, sin ajuste: no ocupa bit
  COMPROBAR(guardado_config_tam(d) == 11 && guardado_partida_tam(d) == 55);
  ConfigPartida c = sin_turnos(config_commander(d));
  c.ajustes[MAGIC_IMPUESTO] = 0;
  c.marcadores = 0x09;   // el monarca y la bendición
  uint8_t b[GUARDADO_CONFIG_TAM];
  COMPROBAR(guardado_codificar_config(d, c, b, sizeof b) == GUARDADO_CONFIG_TAM);
  // Veneno y comandante (0x05) y, detrás, monarca (bit 3) y bendición (bit 5; la iniciativa es
  // el 4): 0x05 | 0x08 | 0x20.
  COMPROBAR(b[4] == 0x2D);
  ConfigPartida leida = config_de_serie(d);
  COMPROBAR(guardado_decodificar_config(d, b, sizeof b, leida) && leida == c);
  b[4] = 0x45;   // un bit de más (con 3 contadores y 3 marcadores activables, el 6)
  COMPROBAR(!guardado_decodificar_config(d, b, sizeof b, leida));

  // Un juego solo con marcadores activables: el byte aparece.
  DefinicionJuego fijo = d;
  for (int i = 0; i < fijo.n_contadores; i++) fijo.contadores[i].ajuste = {};
  fijo.n_presets = 0;
  COMPROBAR(guardado_config_tam(fijo) == 1 + 1 + 1 + 1 + 4 + 1);
  ConfigPartida f = config_de_serie(fijo);
  f.marcadores = 0x02;
  uint8_t g[GUARDADO_CONFIG_MAX];
  const size_t n = guardado_codificar_config(fijo, f, g, sizeof g);
  COMPROBAR(n == 9 && g[2] == 0x02);
  ConfigPartida fl = config_de_serie(fijo);
  COMPROBAR(guardado_decodificar_config(fijo, g, n, fl) && fl == f);
}

// Paso 72.3: UNO ya no se elige, pero lo guardado con él se lee (el número 1 sigue valiendo) y
// el .ino lo pasa a FOCO con config_sin_uno() y Partida::poner_disposicion().
static void prueba_uno_reservado() {
  // Una config v5 con la disposición 1 (la de arriba: con_uno).
  uint8_t b[GUARDADO_CONFIG_MAX];
  ConfigPartida uno = magic_commander();
  uno.disposicion = Disposicion::Uno;
  const size_t n = guardado_codificar_config(juego_magic(), uno, b, sizeof b);
  COMPROBAR(b[5] == 1);   // el byte de la disposición
  ConfigPartida leida = config_de_serie(juego_magic());
  COMPROBAR(guardado_decodificar_config(juego_magic(), b, n, leida));
  COMPROBAR(leida.disposicion == Disposicion::Uno);
  COMPROBAR(config_sin_uno(leida));
  COMPROBAR(leida.disposicion == Disposicion::Foco);
  COMPROBAR(!config_sin_uno(leida));
  // Y la partida guardada con UNO.
  Partida p(juego_magic(), uno);
  uint8_t bp[GUARDADO_PARTIDA_TAM];
  guardado_codificar_partida(p, bp, sizeof bp);
  Partida q(juego_magic());
  COMPROBAR(guardado_decodificar_partida(bp, sizeof bp, q));
  COMPROBAR(q.config().disposicion == Disposicion::Uno);
  q.poner_disposicion(Disposicion::Foco);
  COMPROBAR(q.config().disposicion == Disposicion::Foco);
  // Guardada otra vez, ya sale FOCO, con lo demás igual.
  guardado_codificar_partida(q, bp, sizeof bp);
  Partida r(juego_magic());
  COMPROBAR(guardado_decodificar_partida(bp, sizeof bp, r));
  COMPROBAR(r.config().disposicion == Disposicion::Foco && r.jugadores() == q.jugadores());
}

// Paso 73.5: un juego de 10 filas (pruebas/juegos/diez_filas.json: 6 contadores, dos por rival,
// 4 jugadores): la config y la partida, con todas las casillas por rival distintas, se guardan y
// se leen iguales, y caben en GUARDADO_PARTIDA_MAX.
static void prueba_diez_filas() {
  static JuegoCargado juego;
  juego_de_fichero("pruebas/juegos/diez_filas.json", juego);
  const DefinicionJuego &d = juego.def;
  ConfigPartida c = config_de_serie(d);
  COMPROBAR(c.jugadores == 4 && d.n_contadores == 6);
  uint8_t cb[GUARDADO_CONFIG_MAX];
  const size_t nc = guardado_codificar_config(d, c, cb, sizeof cb);
  ConfigPartida cl = config_de_serie(d);
  cl.jugadores = 2;
  COMPROBAR(nc > 0 && guardado_decodificar_config(d, cb, nc, cl) && s_config_igual(cl, c));

  Partida p(d, c);
  int n = 1;
  for (int j = 0; j < 4; j++) {
    for (int k = 4; k < 6; k++) {
      for (int r = 0; r < 4; r++) {
        if (r != j) p.sumar(j, Contador{k, r}, n++ % 9 + 1);
      }
    }
    p.sumar(j, Contador{1, -1}, j + 1);
  }
  uint8_t pb[GUARDADO_PARTIDA_MAX];
  const size_t np = guardado_codificar_partida(p, pb, sizeof pb);
  COMPROBAR(np > 0 && np <= GUARDADO_PARTIDA_MAX);
  Partida leida(d, c);
  COMPROBAR(guardado_decodificar_partida(pb, np, leida));
  for (int j = 0; j < 4; j++) {
    for (int k = 0; k < 6; k++) {
      for (int r = (d.contadores[k].por_rival ? 0 : -1); r < (d.contadores[k].por_rival ? 4 : 0); r++) {
        if (d.contadores[k].por_rival && r == j) continue;
        COMPROBAR(leida.valor(j, Contador{k, r}) == p.valor(j, Contador{k, r}));
      }
    }
  }
}

// Paso 85.2: un juego de 1 jugador (pruebas/juegos/solitario.json, de 1 a 4): la config con 1
// jugador y la vista SOLO (6), y su partida, van y vuelven iguales; con más jugadores SOLO se
// corrige al normalizar (a MESA) y con 1 cualquier vista pasa a SOLO.
static void prueba_un_jugador() {
  static JuegoCargado juego;
  juego_de_fichero("pruebas/juegos/solitario.json", juego);
  const DefinicionJuego &d = juego.def;
  ConfigPartida c = config_de_serie(d);
  COMPROBAR(c.jugadores == 1 && c.disposicion == Disposicion::Solo &&
            static_cast<int>(c.disposicion) == 6);
  uint8_t cb[GUARDADO_CONFIG_MAX];
  const size_t nc = guardado_codificar_config(d, c, cb, sizeof cb);
  ConfigPartida cl = config_commander(d);
  COMPROBAR(nc > 0 && guardado_decodificar_config(d, cb, nc, cl) && s_config_igual(cl, c));
  COMPROBAR(cl.jugadores == 1 && cl.disposicion == Disposicion::Solo);
  // Cualquier vista con 1 jugador se guarda como SOLO; SOLO con 4 se guarda como MESA.
  for (int v = 0; v < DISPOSICIONES; v++) {
    ConfigPartida x = c;
    x.disposicion = static_cast<Disposicion>(v);
    x.jugadores = 1;
    const size_t n = guardado_codificar_config(d, x, cb, sizeof cb);
    ConfigPartida y = config_de_serie(d);
    COMPROBAR(n > 0 && guardado_decodificar_config(d, cb, n, y));
    COMPROBAR(y.jugadores == 1 && (v == 1 ? true : y.disposicion == Disposicion::Solo));
    x.jugadores = 4;
    x.disposicion = Disposicion::Solo;
    guardado_codificar_config(d, x, cb, sizeof cb);
    COMPROBAR(guardado_decodificar_config(d, cb, n, y) && y.jugadores == 4 &&
              y.disposicion == Disposicion::Alrededor);
  }
  // La partida de uno: se guarda y se lee igual.
  Partida p(d, c);
  p.sumar(0, Contador{0, -1}, -7);
  uint8_t pb[GUARDADO_PARTIDA_MAX];
  const size_t np = guardado_codificar_partida(p, pb, sizeof pb);
  Partida leida(d, config_commander(d));
  COMPROBAR(np > 0 && guardado_decodificar_partida(pb, np, leida));
  COMPROBAR(leida.jugadores() == 1 && leida.config().disposicion == Disposicion::Solo);
  COMPROBAR(leida.valor(0, Contador{0, -1}) == p.valor(0, Contador{0, -1}));
  // Un juego de 2 a 4 (Magic) no lee una config de 1: no es suya.
  guardado_codificar_config(d, c, cb, sizeof cb);
  ConfigPartida m = config_de_serie(juego_magic());
  COMPROBAR(!guardado_decodificar_config(juego_magic(), cb, guardado_config_tam(juego_magic()), m));
}

int main() {
  prueba_un_jugador();
  prueba_diez_filas();
  prueba_uno_reservado();
  prueba_marcadores_activables();
  prueba_nombres_fuera();
  prueba_formato_derivado();
  prueba_config_ida_vuelta();
  prueba_config_bytes();
  prueba_config_rechazos();
  prueba_config_v3();
  prueba_config_v4_juegos();
  prueba_config_versiones();
  prueba_partida_ida_vuelta();
  prueba_partida_bytes();
  prueba_partida_rechazos();
  prueba_partida_v4();
  prueba_partida_turno();
  prueba_ajustes_ida_vuelta();
  prueba_ajustes_bytes();
  prueba_ajustes_migrar_v5();
  prueba_ajustes_migrar_v4();
  prueba_ajustes_rechazos();
  prueba_ajustes_migrar_v1();
  prueba_ajustes_migrar_v2();
  prueba_ajustes_migrar_v3();
  prueba_versiones();
  prueba_juego_y_huella();

  return comprobar_resumen("prueba_guardado");
}
