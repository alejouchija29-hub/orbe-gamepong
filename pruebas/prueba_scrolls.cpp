// prueba_scrolls.cpp — Pruebas de app/scrolls en el PC: PackBits (ida y vuelta, el peor caso,
// entradas malas), base64, la cabecera de 32 bytes, la decisión (nuevo, sustituye, igual, lleno),
// los bloques y el orden. Los vectores fijos en hex son los mismos que los de la web
// (webs/orbe, prueba_scrolls.js): si uno cambia, la web deja de entenderse con la placa.
// Además, que los topes de juegos/esquema_scrolls.json son los de app/scrolls.h.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "app/json.h"
#include "app/scrolls.h"

#include "comprobar.h"

using Bytes = std::vector<uint8_t>;

static Bytes de_hex(const char *h) {
  Bytes b;
  for (size_t i = 0; h[i] != '\0' && h[i + 1] != '\0'; i += 2) {
    unsigned v = 0;
    std::sscanf(h + i, "%2x", &v);
    b.push_back((uint8_t)v);
  }
  return b;
}

static std::string a_hex(const uint8_t *d, size_t n) {
  std::string s;
  char t[3];
  for (size_t i = 0; i < n; i++) {
    std::snprintf(t, sizeof t, "%02x", d[i]);
    s += t;
  }
  return s;
}

static std::string empaquetar_hex(const Bytes &in) {
  Bytes out(scroll_empaquetado_max(in.size()));
  const size_t n = scroll_empaquetar(in.data(), in.size(), out.data(), out.size());
  return a_hex(out.data(), n);
}

static bool ida_y_vuelta(const Bytes &in) {
  Bytes p(scroll_empaquetado_max(in.size()));
  const size_t n = scroll_empaquetar(in.data(), in.size(), p.data(), p.size());
  if (n == 0 || n > scroll_empaquetado_max(in.size())) return false;
  Bytes d(in.size());
  if (scroll_medir(p.data(), n) != in.size()) return false;
  return scroll_desempaquetar(p.data(), n, d.data(), d.size()) == in.size() && d == in;
}

// Los vectores fijos de PackBits (los de la web).
static void prueba_vectores_packbits() {
  // El ejemplo de Apple (TN1023), que da lo mismo con la regla de «3 o más iguales».
  COMPROBAR(empaquetar_hex(de_hex("aaaaaa80002aaaaaaaaa80002a22aaaaaaaaaaaaaaaaaaaa")) ==
            "feaa0280002afdaa0380002a22f7aa");
  // Dos filas en blanco: una repetición de 96.
  COMPROBAR(empaquetar_hex(Bytes(96, 0)) == "a100");
  // Una racha de 2 va en el literal.
  COMPROBAR(empaquetar_hex(de_hex("010102")) == "02010102");
  // 130 bytes distintos: un literal de 128 y otro de 2.
  Bytes cuenta;
  for (int i = 0; i < 130; i++) cuenta.push_back((uint8_t)i);
  std::string esperado = "7f";
  esperado += a_hex(cuenta.data(), 128);
  esperado += "018081";
  COMPROBAR(empaquetar_hex(cuenta) == esperado);
  // 240 filas en blanco (30 mm): 90 repeticiones de 128, 180 bytes.
  const std::string blanco = empaquetar_hex(Bytes(240 * SCROLL_BYTES_FILA, 0));
  COMPROBAR(blanco.size() == 360);
  std::string ochenta_uno;
  for (int i = 0; i < 90; i++) ochenta_uno += "8100";
  COMPROBAR(blanco == ochenta_uno);
}

static void prueba_packbits() {
  COMPROBAR(scroll_empaquetado_max(0) == 0);
  COMPROBAR(scroll_empaquetado_max(1) == 2);
  COMPROBAR(scroll_empaquetado_max(128) == 129);
  COMPROBAR(scroll_empaquetado_max(129) == 131);
  COMPROBAR(scroll_empaquetado_max((size_t)SCROLL_ALTO_MAX * SCROLL_BYTES_FILA) ==
            (size_t)SCROLL_DATOS_MAX);
  // Ida y vuelta: uno, dos, rachas en los bordes, ruido (el peor caso) y un tramado.
  COMPROBAR(ida_y_vuelta(Bytes{7}));
  COMPROBAR(ida_y_vuelta(Bytes{7, 7}));
  COMPROBAR(ida_y_vuelta(Bytes{7, 7, 7}));
  COMPROBAR(ida_y_vuelta(Bytes(129, 0xFF)));
  COMPROBAR(ida_y_vuelta(Bytes(257, 0x00)));
  uint32_t x = 12345;
  Bytes ruido;
  for (int i = 0; i < SCROLL_ALTO_MAX * SCROLL_BYTES_FILA; i++) {
    x = x * 1103515245u + 12345u;
    ruido.push_back((uint8_t)(x >> 16));
  }
  COMPROBAR(ida_y_vuelta(ruido));
  Bytes p(SCROLL_DATOS_MAX);
  const size_t n = scroll_empaquetar(ruido.data(), ruido.size(), p.data(), p.size());
  COMPROBAR(n > 0 && n <= (size_t)SCROLL_DATOS_MAX);
  COMPROBAR(scroll_datos_validos(p.data(), n, SCROLL_ALTO_MAX));
  Bytes tramado;
  for (int f = 0; f < 240; f++) {
    for (int c = 0; c < SCROLL_BYTES_FILA; c++) tramado.push_back(f % 2 ? 0xAA : (c < 24 ? 0x55 : 0));
  }
  COMPROBAR(ida_y_vuelta(tramado));
  // Sin sitio: 0. Sin nada: 0.
  Bytes poco(3);
  COMPROBAR(scroll_empaquetar(ruido.data(), 10, poco.data(), poco.size()) == 0);
  COMPROBAR(scroll_empaquetar(ruido.data(), 0, poco.data(), poco.size()) == 0);
  // Entradas malas: literal cortado, repetición sin byte, 0x80, más de lo que cabe.
  const Bytes cortado = de_hex("05010203");
  COMPROBAR(scroll_medir(cortado.data(), cortado.size()) == SCROLL_NO_VALE);
  const Bytes sin_byte = de_hex("ff");
  COMPROBAR(scroll_medir(sin_byte.data(), sin_byte.size()) == SCROLL_NO_VALE);
  const Bytes ochenta = de_hex("800000");
  COMPROBAR(scroll_medir(ochenta.data(), ochenta.size()) == SCROLL_NO_VALE);
  const Bytes cuatro = de_hex("fd07");
  uint8_t dos[2];
  COMPROBAR(scroll_desempaquetar(cuatro.data(), cuatro.size(), dos, sizeof dos) == SCROLL_NO_VALE);
  COMPROBAR(scroll_medir(cuatro.data(), cuatro.size()) == 4);
  COMPROBAR(scroll_medir(cuatro.data(), 0) == 0);
}

// Que los datos sean una imagen de alto filas: exactamente alto × 48, usando toda la entrada.
static void prueba_datos_validos() {
  const Bytes una = de_hex("d100");   // 48 ceros: una fila
  COMPROBAR(scroll_datos_validos(una.data(), una.size(), 1));
  COMPROBAR(!scroll_datos_validos(una.data(), una.size(), 2));
  COMPROBAR(!scroll_datos_validos(una.data(), una.size(), 0));
  COMPROBAR(!scroll_datos_validos(una.data(), una.size(), SCROLL_ALTO_MAX + 1));
  const Bytes con_cola = de_hex("d1000000");   // una fila y un byte más: sobra
  COMPROBAR(!scroll_datos_validos(con_cola.data(), con_cola.size(), 1));
  const Bytes corta = de_hex("d200");   // 47: falta uno
  COMPROBAR(!scroll_datos_validos(corta.data(), corta.size(), 1));
  COMPROBAR(!scroll_datos_validos(una.data(), 0, 1));
}

static std::string b64(const Bytes &in) {
  char t[64];
  const size_t n = base64_codificar(in.data(), in.size(), t, sizeof t);
  return std::string(t, n);
}

static bool de_b64(const char *s, Bytes &out) {
  uint8_t t[64];
  const size_t n = base64_decodificar(s, std::strlen(s), t, sizeof t);
  if (n == SCROLL_NO_VALE) return false;
  out.assign(t, t + n);
  return true;
}

static void prueba_base64() {
  // Los vectores de la RFC 4648 y uno con los dos últimos del alfabeto.
  COMPROBAR(b64({}) == "");
  COMPROBAR(b64({'f'}) == "Zg==");
  COMPROBAR(b64({'f', 'o'}) == "Zm8=");
  COMPROBAR(b64({'f', 'o', 'o'}) == "Zm9v");
  COMPROBAR(b64({'f', 'o', 'o', 'b', 'a', 'r'}) == "Zm9vYmFy");
  COMPROBAR(b64(de_hex("fbfffe")) == "+//+");
  COMPROBAR(b64(de_hex("feaa0280002afdaa0380002a22f7aa")) == "/qoCgAAq/aoDgAAqIveq");
  Bytes b;
  COMPROBAR(de_b64("Zm9vYmFy", b) && b == Bytes({'f', 'o', 'o', 'b', 'a', 'r'}));
  COMPROBAR(de_b64("Zg==", b) && b == Bytes({'f'}));
  COMPROBAR(de_b64("Zm8=", b) && b == Bytes({'f', 'o'}));
  COMPROBAR(de_b64("", b) && b.empty());
  COMPROBAR(de_b64("/qoCgAAq/aoDgAAqIveq", b) && b == de_hex("feaa0280002afdaa0380002a22f7aa"));
  // Malos: largo, alfabeto, '=' en medio o al principio de un grupo.
  COMPROBAR(!de_b64("Zm9", b));
  COMPROBAR(!de_b64("Zm9v-mFy", b));
  COMPROBAR(!de_b64("Zg==Zm9v", b));
  COMPROBAR(!de_b64("Z===", b));
  COMPROBAR(!de_b64("Zm=v", b));
  COMPROBAR(!de_b64("Zm9 ", b));
  // Sin sitio.
  uint8_t dos[2];
  COMPROBAR(base64_decodificar("Zm9v", 4, dos, sizeof dos) == SCROLL_NO_VALE);
  char poco[4];
  COMPROBAR(base64_codificar(dos, 2, poco, sizeof poco) == 0);
  // En el mismo búfer (como lo hace el protocolo con el "data").
  char mismo[] = "Zm9vYmFy";
  COMPROBAR(base64_decodificar(mismo, 8, (uint8_t *)mismo, sizeof mismo) == 6 &&
            std::memcmp(mismo, "foobar", 6) == 0);
  // Ida y vuelta de 256 bytes (el trozo más grande): 344 caracteres.
  Bytes todos;
  for (int i = 0; i < 256; i++) todos.push_back((uint8_t)i);
  char t[400];
  COMPROBAR(base64_codificar(todos.data(), todos.size(), t, sizeof t) == 344);
  uint8_t vuelta[256];
  COMPROBAR(base64_decodificar(t, 344, vuelta, sizeof vuelta) == 256 &&
            std::memcmp(vuelta, todos.data(), 256) == 0);
}

static void prueba_nombres() {
  COMPROBAR(scroll_id_valido("tesoro"));
  COMPROBAR(scroll_id_valido("a_1"));
  COMPROBAR(scroll_id_valido("abcdefghijklmno"));    // 15
  COMPROBAR(!scroll_id_valido("abcdefghijklmnop"));  // 16
  COMPROBAR(!scroll_id_valido(""));
  COMPROBAR(!scroll_id_valido(nullptr));
  COMPROBAR(!scroll_id_valido("Tesoro"));
  COMPROBAR(!scroll_id_valido("te-soro"));
  COMPROBAR(scroll_nombre_valido("TESORO"));
  COMPROBAR(scroll_nombre_valido("1/1 ZOMBI + [X]"));
  COMPROBAR(scroll_nombre_valido("ABCDEFGHIJKLMNOP"));    // 16
  COMPROBAR(!scroll_nombre_valido("ABCDEFGHIJKLMNOPQ"));  // 17
  COMPROBAR(!scroll_nombre_valido(""));
  COMPROBAR(!scroll_nombre_valido("tesoro"));
  COMPROBAR(!scroll_nombre_valido("DRAGÓN"));
  COMPROBAR(!scroll_nombre_valido("A\tB"));
}

// El vector fijo de la cabecera (el de la web).
static void prueba_cabecera() {
  CabeceraScroll c;
  c.alto = 240;
  c.orden = 0;
  std::strcpy(c.nombre, "TESORO");
  c.crc = 0x12345678;
  uint8_t b[SCROLL_CABECERA_TAM];
  scroll_cabecera_escribir(c, b);
  COMPROBAR(a_hex(b, sizeof b) ==
            "4f52534301018001f00000065445534f524f0000000000000000000078563412");
  CabeceraScroll l;
  COMPROBAR(scroll_cabecera_leer(b, sizeof b, l) == LecturaCabecera::Bien);
  COMPROBAR(l.alto == 240 && l.ancho == 384 && l.orden == 0 && l.crc == 0x12345678 &&
            std::strcmp(l.nombre, "TESORO") == 0);
  // Con 16 bytes de nombre y otro orden.
  std::strcpy(c.nombre, "ABCDEFGHIJKLMNOP");
  c.orden = 255;
  c.alto = SCROLL_ALTO_MAX;
  scroll_cabecera_escribir(c, b);
  COMPROBAR(scroll_cabecera_leer(b, sizeof b, l) == LecturaCabecera::Bien &&
            std::strcmp(l.nombre, "ABCDEFGHIJKLMNOP") == 0 && l.orden == 255 &&
            l.alto == SCROLL_ALTO_MAX);
  // La versión 2 (0.83.0, con campos): Bien, con la misma forma.
  uint8_t dos[SCROLL_CABECERA_TAM];
  std::memcpy(dos, b, sizeof dos);
  dos[4] = 2;
  COMPROBAR(scroll_cabecera_leer(dos, sizeof dos, l) == LecturaCabecera::Bien && l.version == 2 &&
            l.alto == SCROLL_ALTO_MAX);
  dos[5] = 9;
  COMPROBAR(scroll_cabecera_leer(dos, sizeof dos, l) == LecturaCabecera::Rota);
  // Otra versión: Desconocida (aunque lo demás no se entienda, y aunque sea corta).
  uint8_t otra[SCROLL_CABECERA_TAM];
  std::memcpy(otra, b, sizeof otra);
  otra[4] = 3;
  otra[5] = 9;
  COMPROBAR(scroll_cabecera_leer(otra, sizeof otra, l) == LecturaCabecera::Desconocida);
  COMPROBAR(scroll_cabecera_leer(otra, 6, l) == LecturaCabecera::Desconocida);
  // Rotas: corta, sin ORSC, otra compresión, otro ancho, alto 0 o 801, nombre largo, vacío o raro.
  const auto rota = [&](int i, uint8_t v) {
    uint8_t x[SCROLL_CABECERA_TAM];
    std::memcpy(x, b, sizeof x);
    x[i] = v;
    return scroll_cabecera_leer(x, sizeof x, l) == LecturaCabecera::Rota;
  };
  COMPROBAR(scroll_cabecera_leer(b, SCROLL_CABECERA_TAM - 1, l) == LecturaCabecera::Rota);
  COMPROBAR(scroll_cabecera_leer(b, 3, l) == LecturaCabecera::Rota);
  COMPROBAR(rota(0, 'X'));
  COMPROBAR(rota(5, 2));
  COMPROBAR(rota(6, 0x7F));
  uint8_t x[SCROLL_CABECERA_TAM];
  std::memcpy(x, b, sizeof x);
  x[8] = 0;
  x[9] = 0;
  COMPROBAR(scroll_cabecera_leer(x, sizeof x, l) == LecturaCabecera::Rota);   // alto 0
  x[8] = 0x21;
  x[9] = 0x03;
  COMPROBAR(scroll_cabecera_leer(x, sizeof x, l) == LecturaCabecera::Rota);   // alto 801
  COMPROBAR(rota(11, 17));
  COMPROBAR(rota(11, 0));
  COMPROBAR(rota(12, 'a'));
  COMPROBAR(rota(13, 0));   // un cero dentro del nombre
}

static FichaScroll ficha(const char *id, int orden, uint32_t bytes, uint32_t crc = 1) {
  FichaScroll f;
  std::strcpy(f.id, id);
  f.vale = true;
  f.cab.alto = 240;
  f.cab.orden = (uint8_t)orden;
  std::strcpy(f.cab.nombre, "X");
  f.cab.crc = crc;
  f.bytes = bytes;
  f.fichero = SCROLL_CABECERA_TAM + bytes;
  return f;
}

static void prueba_bloques_y_decision() {
  COMPROBAR(scroll_ocupa(0) == 4096);
  COMPROBAR(scroll_ocupa(1) == 4096);
  COMPROBAR(scroll_ocupa(4096) == 4096);
  COMPROBAR(scroll_ocupa(4097) == 8192);
  COMPROBAR(scroll_ocupa(SCROLL_CABECERA_TAM + SCROLL_DATOS_MAX) == 40960);   // 10 bloques
  ListaScrolls l;
  CabeceraScroll c = ficha("a", 0, 100).cab;
  COMPROBAR(scroll_decidir(l, "a", c, 100) == DecisionScroll::Nuevo);
  l.s[l.n++] = ficha("a", 0, 100);
  COMPROBAR(scrolls_ocupan(l) == 4096);
  COMPROBAR(scroll_decidir(l, "a", c, 100) == DecisionScroll::Igual);
  COMPROBAR(scroll_decidir(l, "a", c, 101) == DecisionScroll::Sustituye);
  CabeceraScroll otra = c;
  otra.orden = 1;
  COMPROBAR(scroll_decidir(l, "a", otra, 100) == DecisionScroll::Sustituye);
  otra = c;
  std::strcpy(otra.nombre, "Y");
  COMPROBAR(scroll_decidir(l, "a", otra, 100) == DecisionScroll::Sustituye);
  otra = c;
  otra.crc = 2;
  COMPROBAR(scroll_decidir(l, "a", otra, 100) == DecisionScroll::Sustituye);
  // Uno que no vale con ese id se sustituye (nunca es Igual).
  l.s[0].vale = false;
  COMPROBAR(scroll_decidir(l, "a", c, 100) == DecisionScroll::Sustituye);
  // El 17.º no cabe; con 16, sustituir sí.
  l = ListaScrolls{};
  char id[16];
  for (int i = 0; i < SCROLLS_MAX; i++) {
    std::snprintf(id, sizeof id, "s%d", i);
    l.s[l.n++] = ficha(id, i, 100);
  }
  COMPROBAR(scroll_decidir(l, "otro", c, 100) == DecisionScroll::Lleno);
  COMPROBAR(scroll_decidir(l, "s3", c, 100) == DecisionScroll::Sustituye);
  // Los bytes: dos de los más grandes (20 bloques) y caben 4 de un bloque, no 5.
  l = ListaScrolls{};
  l.s[l.n++] = ficha("g1", 0, SCROLL_DATOS_MAX);
  l.s[l.n++] = ficha("g2", 0, SCROLL_DATOS_MAX);
  COMPROBAR(scroll_decidir(l, "g3", c, SCROLL_DATOS_MAX) == DecisionScroll::Lleno);
  for (int i = 0; i < 4; i++) {
    std::snprintf(id, sizeof id, "p%d", i);
    COMPROBAR(scroll_decidir(l, id, c, 100) == DecisionScroll::Nuevo);
    l.s[l.n++] = ficha(id, 0, 100);
  }
  COMPROBAR(scrolls_ocupan(l) == (uint32_t)SCROLLS_JUEGO_BYTES_MAX);
  COMPROBAR(scroll_decidir(l, "p4", c, 100) == DecisionScroll::Lleno);
  // Sustituir uno grande por otro igual de grande cabe; por uno más grande, no.
  otra = c;
  otra.crc = 2;
  COMPROBAR(scroll_decidir(l, "g1", c, SCROLL_DATOS_MAX) == DecisionScroll::Igual);
  COMPROBAR(scroll_decidir(l, "g1", otra, SCROLL_DATOS_MAX) == DecisionScroll::Sustituye);
  COMPROBAR(scroll_decidir(l, "p0", c, 5000) == DecisionScroll::Lleno);
  COMPROBAR(scrolls_buscar(l, "p2") == 4 && scrolls_buscar(l, "nada") == -1);
}

static void prueba_orden() {
  ListaScrolls l;
  l.s[l.n++] = ficha("c", 2, 10);
  l.s[l.n++] = ficha("b", 1, 10);
  l.s[l.n++] = ficha("roto", 0, 10);
  l.s[2].vale = false;
  l.s[l.n++] = ficha("a", 1, 10);
  l.s[l.n++] = ficha("z", 0, 10);
  scrolls_ordenar(l);
  std::string orden;
  for (int i = 0; i < l.n; i++) orden += std::string(l.s[i].id) + " ";
  COMPROBAR(orden == "z a b c roto ");
}

// Los topes de juegos/esquema_scrolls.json son los de aquí.
static void prueba_esquema() {
  std::ifstream f("juegos/esquema_scrolls.json");
  std::stringstream s;
  s << f.rdbuf();
  const std::string texto = s.str();
  JsonDocument doc;
  COMPROBAR(deserializeJson(doc, texto) == DeserializationError::Ok);
  COMPROBAR(doc["properties"]["scrolls"]["maxItems"].as<int>() == SCROLLS_MAX);
  const JsonVariantConst sc = doc["$defs"]["scroll"]["properties"];
  char patron[40];
  std::snprintf(patron, sizeof patron, "^[a-z0-9_]{1,%d}$", SCROLL_ID_MAX);
  COMPROBAR(std::strcmp(sc["id"]["pattern"].as<const char *>(), patron) == 0);
  COMPROBAR(std::strcmp(doc["properties"]["game"]["pattern"].as<const char *>(), patron) == 0);
  std::snprintf(patron, sizeof patron, "^[ -_]{1,%d}$", SCROLL_NOMBRE_MAX);
  COMPROBAR(std::strcmp(sc["name"]["pattern"].as<const char *>(), patron) == 0);
  COMPROBAR(sc["order"]["maximum"].as<int>() == 255);
}

int main() {
  prueba_vectores_packbits();
  prueba_packbits();
  prueba_datos_validos();
  prueba_base64();
  prueba_nombres();
  prueba_cabecera();
  prueba_bloques_y_decision();
  prueba_orden();
  prueba_esquema();
  return comprobar_resumen("prueba_scrolls");
}
