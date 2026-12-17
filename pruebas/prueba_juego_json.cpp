// prueba_juego_json.cpp — Pruebas de app/juego_json (paso 48.2) en el PC, sin framework.
// pruebas/juegos/es/magic.json leído dos veces (aquí y en pruebas/juego_magic) da la misma
// definición, campo a campo, cada una con sus cadenas (no comparten nada), y la huella de
// siempre; y cada forma inválida, su motivo y su ruta. Los valores de Magic los comprueba
// prueba_juego. Los casos inválidos son magic.json con un cambio.
// Se compila y ejecuta con pruebas/ejecutar.sh (desde la raíz del repo: lee juegos/).

#include <cstdio>
#include <cstring>
#include <string>

#include "app/crc32.h"
#include "app/juego_json.h"
#include "app/juego_validar.h"
#include "juego_magic.h"

#include "comprobar.h"

// Grande (algo más de JUEGO_JSON_MAX): estática, como en la placa.
static JuegoCargado s_cargado;

static std::string s_magic;   // pruebas/juegos/es/magic.json tal cual

static bool leer_fichero(const char *ruta, std::string &texto) {
  FILE *f = std::fopen(ruta, "rb");
  if (f == nullptr) return false;
  char buf[1024];
  size_t n;
  while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) texto.append(buf, n);
  std::fclose(f);
  return true;
}

static ErrorForma leer(const std::string &json) {
  return juego_leer_json(json.data(), json.size(), s_cargado);
}

// magic.json con el primer "de" cambiado por "a" (que tiene que estar, si no la prueba no
// prueba nada).
static std::string cambiar(const char *de, const char *a) {
  std::string t = s_magic;
  const size_t p = t.find(de);
  COMPROBAR(p != std::string::npos);
  if (p != std::string::npos) t.replace(p, std::strlen(de), a);
  return t;
}

// Que json no valga por motivo m en la ruta (si se da; nullptr: no se mira).
static bool falla(const std::string &json, MotivoForma m, const char *ruta = nullptr) {
  const ErrorForma e = leer(json);
  const bool bien = e.motivo == m && (ruta == nullptr || igual(e.ruta, ruta));
  if (!bien) {
    std::printf("  esperaba \"%s\" en \"%s\"; sale \"%s\" en \"%s\"\n", forma_motivo_texto(m),
                ruta != nullptr ? ruta : "*", forma_motivo_texto(e.motivo), e.ruta);
  }
  return bien;
}

// --- Las dos definiciones, campo a campo ---

static bool mismo_texto_c(const char *a, const char *b) {
  if (a == nullptr || b == nullptr) return a == b;
  return std::strcmp(a, b) == 0;
}

static bool mismo_texto(const TextoJuego &a, const TextoJuego &b) {
  return mismo_texto_c(a.t, b.t);
}

static void comprobar_contador(const DefContador &a, const DefContador &b) {
  COMPROBAR(mismo_texto_c(a.id, b.id));
  COMPROBAR(a.principal == b.principal);
  COMPROBAR(mismo_texto(a.nombre, b.nombre));
  COMPROBAR(mismo_texto(a.nombre_uno, b.nombre_uno));
  COMPROBAR(mismo_texto(a.etiqueta_mesa, b.etiqueta_mesa));
  COMPROBAR(mismo_texto_c(a.icono, b.icono));
  COMPROBAR(mismo_texto_c(a.tono, b.tono));
  COMPROBAR(a.por_rival == b.por_rival);
  COMPROBAR(a.minimo == b.minimo);
  COMPROBAR(a.maximo == b.maximo);
  COMPROBAR(a.inicio == b.inicio);
  COMPROBAR(a.paso_rueda == b.paso_rueda);
  COMPROBAR(a.letal == b.letal);
  COMPROBAR(a.umbral == b.umbral);
  COMPROBAR(a.gana == b.gana);
  COMPROBAR(a.meta == b.meta);
  COMPROBAR(a.medidor == b.medidor);
  COMPROBAR(a.subir_es_malo == b.subir_es_malo);
  COMPROBAR(a.efecto.tipo == b.efecto.tipo);
  COMPROBAR(mismo_texto_c(a.efecto.contador, b.efecto.contador));
  COMPROBAR(a.ajuste.tipo == b.ajuste.tipo);
  COMPROBAR(a.ajuste.minimo == b.ajuste.minimo);
  COMPROBAR(a.ajuste.maximo == b.ajuste.maximo);
  COMPROBAR(a.ajuste.paso == b.ajuste.paso);
  COMPROBAR(a.ajuste.de_serie == b.ajuste.de_serie);
}

static void comprobar_definicion(const DefinicionJuego &a, const DefinicionJuego &b) {
  COMPROBAR(mismo_texto_c(a.id, b.id));
  COMPROBAR(a.version == b.version);
  COMPROBAR(a.huella == b.huella);
  COMPROBAR(mismo_texto(a.nombre, b.nombre));
  COMPROBAR(a.jugadores.minimo == b.jugadores.minimo);
  COMPROBAR(a.jugadores.maximo == b.jugadores.maximo);
  COMPROBAR(a.jugadores.de_serie == b.jugadores.de_serie);
  COMPROBAR(a.perder == b.perder);
  COMPROBAR(a.acabar == b.acabar);
  COMPROBAR(a.ganar == b.ganar);
  COMPROBAR(a.n_contadores == b.n_contadores);
  for (int i = 0; i < CONTADORES_MAX; i++) comprobar_contador(a.contadores[i], b.contadores[i]);
  COMPROBAR(a.n_presets == b.n_presets);
  for (int i = 0; i < PRESETS_MAX; i++) {
    const PresetJuego &p = a.presets[i];
    const PresetJuego &q = b.presets[i];
    COMPROBAR(mismo_texto_c(p.id, q.id));
    COMPROBAR(p.jugadores == q.jugadores);
    COMPROBAR(p.n_valores == q.n_valores);
    for (int k = 0; k < CONTADORES_MAX; k++) {
      COMPROBAR(mismo_texto_c(p.valores[k].contador, q.valores[k].contador));
      COMPROBAR(p.valores[k].valor == q.valores[k].valor);
    }
  }
}

// --- Las pruebas ---

static void prueba_crc32() {
  // Los de zlib.crc32() de Python.
  COMPROBAR(crc32_sumar(0, "", 0) == 0x00000000u);
  COMPROBAR(crc32_sumar(0, "123456789", 9) == 0xCBF43926u);
  COMPROBAR(crc32_sumar(0, "a", 1) == 0xE8B7BE43u);
  // Por trozos da lo mismo.
  COMPROBAR(crc32_sumar(crc32_sumar(0, "1234", 4), "56789", 5) == 0xCBF43926u);
}

static void prueba_magic() {
  const ErrorForma e = leer(s_magic);
  COMPROBAR(e.vale());
  COMPROBAR(igual(e.ruta, ""));
  comprobar_definicion(s_cargado.def, juego_magic());
  COMPROBAR(s_cargado.def.id != juego_magic().id);   // cada una, con sus cadenas
  COMPROBAR(s_cargado.def.huella == MAGIC_HUELLA);
  COMPROBAR(s_cargado.def.huella == 0x53768105u);
  // Las cadenas, en textos, que caben con holgura.
  COMPROBAR(s_cargado.usados > 0 && s_cargado.usados < s_magic.size());
  COMPROBAR(s_cargado.def.id >= s_cargado.textos &&
            s_cargado.def.id < s_cargado.textos + sizeof s_cargado.textos);
  // Y vale para el firmware.
  COMPROBAR(juego_validar(s_cargado.def).vale());
  // Leer otra vez empieza de cero (no se acumulan los textos ni los contadores).
  const size_t usados = s_cargado.usados;
  COMPROBAR(leer(s_magic).vale());
  COMPROBAR(s_cargado.usados == usados);
  COMPROBAR(s_cargado.def.n_contadores == 4);
}

static void prueba_huella() {
  // Reformatear no la cambia: sin espacios, o con otros, o en otro orden.
  std::string compacto;
  bool en_cadena = false;
  for (char c : s_magic) {
    if (c == '"') en_cadena = !en_cadena;   // magic.json no tiene \" dentro de cadenas
    if (!en_cadena && (c == ' ' || c == '\n')) continue;
    compacto += c;
  }
  COMPROBAR(leer(compacto).vale());
  COMPROBAR(s_cargado.def.huella == MAGIC_HUELLA);
  COMPROBAR(leer(cambiar("\"game\": \"magic\",\n  \"version\": 7,",
                         "\"version\": 7,\n  \"game\": \"magic\",")).vale());
  COMPROBAR(s_cargado.def.huella == MAGIC_HUELLA);
  COMPROBAR(leer(" \r\n\t" + s_magic + "\n\n").vale());
  COMPROBAR(s_cargado.def.huella == MAGIC_HUELLA);
  // Un valor, sí. Los esperados, de json.dumps(sort_keys=True) y zlib.crc32() de Python
  // (lo que hace enviar_juego.py).
  COMPROBAR(leer(cambiar("\"start\": 40,", "\"start\": 41,")).vale());
  COMPROBAR(s_cargado.def.huella == 0x13B7D896u);
  // Los escapes: \" y \\ se escriben escapados; \/ no (es "/").
  COMPROBAR(leer(cambiar("\"icon\": \"heart\"", "\"icon\": \"a\\\"b\\\\c\\/d\"")).vale());
  COMPROBAR(igual(s_cargado.def.contadores[0].icono, "a\"b\\c/d"));
  COMPROBAR(s_cargado.def.huella == 0x13D6AE1Du);
  // Fuera de ASCII va tal cual en UTF-8, escrito con \u o sin escapar (también fuera del
  // plano básico, con sus dos mitades de UTF-16).
  COMPROBAR(leer(cambiar("\"tone\": \"neutral\"", "\"tone\": \"\\u00e9\\ud83d\\ude00\\u00f1\""))
                .vale());
  COMPROBAR(igual(s_cargado.def.contadores[0].tono, "\xC3\xA9\xF0\x9F\x98\x80\xC3\xB1"));
  COMPROBAR(s_cargado.def.huella == 0x78173730u);
  COMPROBAR(leer(cambiar("\"tone\": \"neutral\"", "\"tone\": \"\xC3\xA9\xF0\x9F\x98\x80\xC3\xB1\""))
                .vale());
  COMPROBAR(s_cargado.def.huella == 0x78173730u);
}

// La meta (paso 49): "winning" en un contador y "end.win", los dos opcionales.
static void prueba_meta() {
  // Magic no tiene ninguna de las dos: lo de serie (y su huella no cambia, prueba_magic).
  COMPROBAR(leer(s_magic).vale());
  COMPROBAR(s_cargado.def.ganar == FinGanar::Nunca);
  for (const DefContador &c : s_cargado.def.contadores) {
    COMPROBAR(c.gana == CuandoLetal::Nunca && c.meta == 0);
  }

  // Los juegos de prueba (pruebas/juegos/), con sus huellas (json.dumps(sort_keys=True) y
  // zlib.crc32() de Python, como enviar_juego.py).
  std::string carrera;
  std::string premios;
  COMPROBAR(leer_fichero("pruebas/juegos/carrera.json", carrera));
  COMPROBAR(leer_fichero("pruebas/juegos/premios.json", premios));
  COMPROBAR(leer(carrera).vale());
  COMPROBAR(s_cargado.def.ganar == FinGanar::CualquierMeta);
  COMPROBAR(s_cargado.def.contadores[0].gana == CuandoLetal::IgualOMas);
  COMPROBAR(s_cargado.def.contadores[0].meta == 10);
  COMPROBAR(s_cargado.def.contadores[1].gana == CuandoLetal::Nunca);
  COMPROBAR(s_cargado.def.contadores[1].letal == CuandoLetal::IgualOMenos);
  COMPROBAR(s_cargado.def.huella == 0xCAF5B7E2u);
  COMPROBAR(juego_validar(s_cargado.def).vale());
  COMPROBAR(leer(premios).vale());
  COMPROBAR(s_cargado.def.contadores[0].gana == CuandoLetal::IgualOMenos);
  COMPROBAR(s_cargado.def.contadores[0].meta == 0);
  COMPROBAR(s_cargado.def.huella == 0x77CD97A4u);
  COMPROBAR(juego_validar(s_cargado.def).vale());

  // "winning" en Magic (la forma vale; si tiene sentido lo dice juego_validar).
  const char *impuesto = "\"rising_is_bad\": true,";
  COMPROBAR(leer(cambiar(impuesto, "\"winning\": { \"when\": \"at_or_above\", "
                                   "\"value\": 15 },")).vale());
  COMPROBAR(s_cargado.def.contadores[2].gana == CuandoLetal::IgualOMas);
  COMPROBAR(s_cargado.def.contadores[2].meta == 15);
  COMPROBAR(s_cargado.def.huella != MAGIC_HUELLA);
  // Su forma, la de "lethal".
  COMPROBAR(falla(cambiar(impuesto, "\"winning\": { \"when\": \"at_or_above\" },"),
                  MotivoForma::Falta, "counters[2].winning.value"));
  COMPROBAR(falla(cambiar(impuesto, "\"winning\": { \"value\": 15 },"),
                  MotivoForma::Falta, "counters[2].winning.when"));
  COMPROBAR(falla(cambiar(impuesto, "\"winning\": { \"when\": \"above\", "
                                    "\"value\": 15 },"),
                  MotivoForma::Enum, "counters[2].winning.when"));
  COMPROBAR(falla(cambiar(impuesto, "\"winning\": { \"when\": \"at_or_above\", "
                                    "\"value\": \"15\" },"),
                  MotivoForma::Entero, "counters[2].winning.value"));
  COMPROBAR(falla(cambiar(impuesto, "\"winning\": { \"when\": \"at_or_above\", "
                                    "\"value\": 15, \"step\": 1 },"),
                  MotivoForma::Desconocida, "counters[2].winning.step"));
  COMPROBAR(falla(cambiar(impuesto, "\"winning\": 15,"), MotivoForma::Objeto,
                  "counters[2].winning"));
  // Las claves desconocidas se siguen rechazando ("win" solo vale en "end").
  COMPROBAR(falla(cambiar(impuesto, "\"win\": 15,"), MotivoForma::Desconocida,
                  "counters[2].win"));
  COMPROBAR(falla(cambiar("\"version\": 7,",
                          "\"version\": 7, \"win\": \"any_counter_winning\","),
                  MotivoForma::Desconocida, "win"));

  // "end.win".
  const char *fin = "\"finish\": \"one_left_standing\" }";
  COMPROBAR(leer(cambiar(fin, "\"finish\": \"one_left_standing\", "
                              "\"win\": \"any_counter_winning\" }")).vale());
  COMPROBAR(s_cargado.def.ganar == FinGanar::CualquierMeta);
  COMPROBAR(falla(cambiar(fin, "\"finish\": \"one_left_standing\", \"win\": \"first\" }"),
                  MotivoForma::Enum, "end.win"));
  COMPROBAR(falla(cambiar(fin, "\"finish\": \"one_left_standing\", \"win\": true }"),
                  MotivoForma::Cadena, "end.win"));
  COMPROBAR(falla(cambiar(fin, "\"finish\": \"one_left_standing\", \"draw\": \"x\" }"),
                  MotivoForma::Desconocida, "end.draw"));
  // "lose" y "finish" siguen siendo obligatorias.
  COMPROBAR(falla(cambiar("\"lose\": \"any_counter_lethal\", ", ""), MotivoForma::Falta,
                  "end.lose"));
}

static void prueba_tamano() {
  COMPROBAR(falla("", MotivoForma::Tamano, ""));
  COMPROBAR(juego_leer_json(nullptr, 10, s_cargado).motivo == MotivoForma::Tamano);
  // Justo JUEGO_JSON_MAX vale (con espacios detrás); uno más, no.
  std::string justo = s_magic;
  justo.resize(JUEGO_JSON_MAX, ' ');
  COMPROBAR(leer(justo).vale());
  COMPROBAR(falla(justo + " ", MotivoForma::Tamano, ""));
}

static void prueba_sintaxis() {
  // Lo que ArduinoJson acepta y el JSON estricto no.
  COMPROBAR(falla(cambiar("\"game\":", "game:"), MotivoForma::Sintaxis, ""));
  COMPROBAR(falla(cambiar("\"game\": \"magic\"", "'game': 'magic'"), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": +2"), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": 02"), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": 7."), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": NaN"), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": 0x2"), MotivoForma::Sintaxis));
  COMPROBAR(falla(s_magic + "x", MotivoForma::Sintaxis));
  COMPROBAR(falla(s_magic + "{}", MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\tDAS\""), MotivoForma::Caracter));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\\qDAS\""), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\\u12G4\""), MotivoForma::Sintaxis));
  // Lo que ya rechaza ArduinoJson: comas, dos puntos, llaves.
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7,,"), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\" 2,"), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7"), MotivoForma::Sintaxis));
  COMPROBAR(falla(cambiar("\"standard\": {", "\"standard\": ["), MotivoForma::Sintaxis));
  COMPROBAR(falla(s_magic.substr(0, s_magic.size() / 2), MotivoForma::Sintaxis));
  COMPROBAR(falla("{\"game\": \"magic\"", MotivoForma::Sintaxis));
  COMPROBAR(falla("{\"game\": \"magic", MotivoForma::Sintaxis));
  // Demasiado anidado.
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": [[[[[[[[[[[[[[[[[[2]]]]]]]]]]]]]]]]]]"),
                  MotivoForma::Sintaxis));
}

static void prueba_caracteres() {
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\\u0000DAS\""), MotivoForma::Caracter,
                  "counters[0].name"));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\\nDAS\""), MotivoForma::Caracter,
                  "counters[0].name"));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\\ud800DAS\""), MotivoForma::Caracter, ""));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\\udc00DAS\""), MotivoForma::Caracter, ""));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\\ud800\\u0041\""), MotivoForma::Caracter, ""));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\xFF" "DAS\""), MotivoForma::Caracter,
                  "counters[0].name"));
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\xC0\xAF\""), MotivoForma::Caracter));   // forma larga
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\xED\xA0\x80\""), MotivoForma::Caracter));   // D800
  COMPROBAR(falla(cambiar("\"VIDAS\"", "\"VI\xC3\""), MotivoForma::Caracter));   // a medias
  COMPROBAR(falla(cambiar("\"commander\": {", "\"comm\xFF\": {"), MotivoForma::Caracter,
                  "presets.comm\xFF"));
  COMPROBAR(falla(cambiar("\"life\": 40", "\"li\\u0000fe\": 40"), MotivoForma::Caracter));
}

static void prueba_tipos_de_objeto() {
  COMPROBAR(falla("[1, 2]", MotivoForma::Objeto, ""));
  COMPROBAR(falla("\"magic\"", MotivoForma::Objeto, ""));
  COMPROBAR(falla(cambiar("\"players\": { \"min\": 2, \"max\": 4, \"default\": 4 }",
                          "\"players\": 4"),
                  MotivoForma::Objeto, "players"));
  COMPROBAR(falla(cambiar("\"range\": { \"min\": -99, \"max\": 999 }", "\"range\": [-99, 999]"),
                  MotivoForma::Objeto, "counters[0].range"));
  COMPROBAR(falla(cambiar("\"setting\": { \"type\": \"toggle\", \"default\": true }",
                          "\"setting\": true"),
                  MotivoForma::Objeto, "counters[1].setting"));
  COMPROBAR(falla(cambiar("\"standard\": {", "\"standard\": 2, \"x\": {"), MotivoForma::Objeto,
                  "presets.standard"));
  {
    const size_t p = s_magic.find(",\n  \"presets\"");
    const std::string lista = s_magic.substr(0, p) + ",\n  \"presets\": []\n}\n";
    COMPROBAR(falla(lista, MotivoForma::Objeto, "presets"));
  }
  COMPROBAR(falla(cambiar("\"effects\": [ { \"on_add\": \"subtract_from\", \"counter\": \"life\" } ]",
                          "\"effects\": [ 3 ]"),
                  MotivoForma::Objeto, "counters[3].effects[0]"));
}

static void prueba_listas() {
  // counters: lista de 1 a CONTADORES_MAX.
  const size_t ini = s_magic.find("\"counters\": [");
  const size_t fin = s_magic.find("\"presets\"");
  const std::string sin_lista =
      s_magic.substr(0, ini) + "\"counters\": {\"a\": 1},\n  " + s_magic.substr(fin);
  COMPROBAR(falla(sin_lista, MotivoForma::Lista, "counters"));
  std::string vacia = s_magic.substr(0, ini) + "\"counters\": [],\n  " + s_magic.substr(fin);
  COMPROBAR(falla(vacia, MotivoForma::Cuantos, "counters"));
  // Con el de las vidas repetido: seis contadores aún son forma válida (los ids repetidos
  // los ve juego_validar); siete, demasiados.
  const size_t c0 = s_magic.find("    {", ini);
  const size_t c1 = s_magic.find("    {", c0 + 1);
  const std::string uno = s_magic.substr(c0, c1 - c0);   // con su coma
  std::string seis = s_magic;
  for (int i = 0; i < CONTADORES_MAX - 4; i++) seis.insert(c0, uno);
  COMPROBAR(leer(seis).vale());
  COMPROBAR(s_cargado.def.n_contadores == CONTADORES_MAX);
  COMPROBAR(!juego_validar(s_cargado.def).vale());
  std::string siete = seis;
  siete.insert(c0, uno);
  COMPROBAR(falla(siete, MotivoForma::Cuantos, "counters"));
  // effects: lista de 0 o 1.
  const char *efecto = "\"effects\": [ { \"on_add\": \"subtract_from\", \"counter\": \"life\" } ]";
  COMPROBAR(falla(cambiar(efecto, "\"effects\": { \"on_add\": \"subtract_from\" }"),
                  MotivoForma::Lista, "counters[3].effects"));
  COMPROBAR(leer(cambiar(efecto, "\"effects\": []")).vale());
  COMPROBAR(s_cargado.def.contadores[3].efecto.tipo == TipoEfecto::Ninguno);
  COMPROBAR(falla(cambiar(efecto,
                          "\"effects\": [ { \"on_add\": \"subtract_from\", \"counter\": \"life\" }, "
                          "{ \"on_add\": \"subtract_from\", \"counter\": \"life\" } ]"),
                  MotivoForma::Cuantos, "counters[3].effects"));
  // presets: PRESETS_MAX como mucho, y PRESET_VALORES_MAX valores en cada uno (desde el paso
  // 70.1, uno por contador y por marcador).
  const char *p2 = "\"standard\": { \"name\": \"ESTANDAR\", \"players\": 2, \"life\": 20, "
                   "\"poison\": true, \"tax\": false, \"commander\": false }";
  std::string cuatro = cambiar(p2, (std::string(p2) + ", \"a\": { \"name\": \"A\", \"players\": 2 }, "
                                    "\"b\": { \"name\": \"B\", \"players\": 2 }").c_str());
  COMPROBAR(leer(cuatro).vale());
  COMPROBAR(s_cargado.def.n_presets == 4);
  std::string cinco = cuatro;
  cinco.replace(cinco.find("\"a\": {"), 6, "\"c\": { \"name\": \"C\", \"players\": 2 }, \"a\": {");
  COMPROBAR(falla(cinco, MotivoForma::Cuantos, "presets"));
  static_assert(PRESET_VALORES_MAX == 10, "revisar los casos");
  const char *diez = "\"commander\": false, \"u\": 1, \"v\": 2, \"w\": 3, \"x\": 4, \"y\": 5, \"z\": 6 }";
  COMPROBAR(leer(cambiar("\"commander\": false }", diez)).vale());
  COMPROBAR(s_cargado.def.presets[1].n_valores == 10);
  COMPROBAR(falla(cambiar("\"commander\": false }",
                          "\"commander\": false, \"u\": 1, \"v\": 2, \"w\": 3, \"x\": 4, "
                          "\"y\": 5, \"z\": 6, \"zz\": 7 }"),
                  MotivoForma::Cuantos, "presets.standard"));
  // Los turnos del juego (paso 65, formato 4): opcional, "on" sin él; "off" y "none".
  COMPROBAR(leer(s_magic).vale() && s_cargado.def.turnos == TurnosJuego::Activados);
  COMPROBAR(leer(cambiar("\"version\": 7,", "\"version\": 7, \"turns\": \"off\",")).vale());
  COMPROBAR(s_cargado.def.turnos == TurnosJuego::Desactivados);
  COMPROBAR(leer(cambiar("\"version\": 7,", "\"version\": 7, \"turns\": \"none\",")).vale());
  COMPROBAR(s_cargado.def.turnos == TurnosJuego::Ninguno);
  COMPROBAR(leer(cambiar("\"version\": 7,", "\"version\": 7, \"turns\": \"on\",")).vale());
  COMPROBAR(s_cargado.def.turnos == TurnosJuego::Activados);
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7, \"turns\": \"sometimes\","), MotivoForma::Enum, "turns"));
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7, \"turns\": true,"), MotivoForma::Cadena, "turns"));
  // El nombre de un modo (paso 65, formato 4): obligatorio y una cadena; no cuenta como valor.
  COMPROBAR(leer(s_magic).vale() && igual(juego_texto(s_cargado.def.presets[1].nombre), "ESTANDAR"));
  COMPROBAR(s_cargado.def.presets[1].n_valores == 4);
  COMPROBAR(falla(cambiar("\"name\": \"ESTANDAR\", ", ""), MotivoForma::Falta, "presets.standard.name"));
  COMPROBAR(falla(cambiar("\"name\": \"ESTANDAR\"", "\"name\": 3"), MotivoForma::Cadena,
                  "presets.standard.name"));
}

// El formato (paso 76, formato 8; la placa, el 9): "format" obligatorio, un entero >= 1, y una mayor que la de la
// placa se lee antes que nada (la forma vale aunque traiga claves que esta placa no conoce).
static void prueba_formato() {
  COMPROBAR(leer(s_magic).vale() && s_cargado.def.formato == 8);
  COMPROBAR(falla(cambiar("\"format\": 8,", ""), MotivoForma::Falta, "format"));
  COMPROBAR(falla(cambiar("\"format\": 8", "\"format\": \"8\""), MotivoForma::Entero, "format"));
  COMPROBAR(falla(cambiar("\"format\": 8", "\"format\": 8.0"), MotivoForma::Entero, "format"));
  COMPROBAR(falla(cambiar("\"format\": 8", "\"format\": 0"), MotivoForma::Entero, "format"));
  COMPROBAR(falla(cambiar("\"format\": 8", "\"format\": -1"), MotivoForma::Entero, "format"));
  // Uno menor vale por la forma (la regla es de juego_validar: no hay compatibilidad hacia atrás
  // en la placa, la web convierte).
  COMPROBAR(leer(cambiar("\"format\": 8", "\"format\": 7")).vale() && s_cargado.def.formato == 7);
  // Uno mayor: forma buena, sin leer lo demás, y juego_validar dice Formato.
  COMPROBAR(leer(cambiar("\"format\": 8", "\"format\": 10")).vale());
  COMPROBAR(s_cargado.def.formato == 10 && juego_validar(s_cargado.def).regla == ReglaJuego::Formato);
  COMPROBAR(leer(cambiar("\"format\": 8,", "\"format\": 10, \"novedad\": {\"a\": [1, 2]},")).vale());
  COMPROBAR(juego_validar(s_cargado.def).regla == ReglaJuego::Formato);
  // Pero un formato mayor con algo que no es un objeto o con la sintaxis rota sigue fallando.
  COMPROBAR(falla("[{\"format\": 10}]", MotivoForma::Objeto));
  COMPROBAR(falla("{\"format\": 10", MotivoForma::Sintaxis));
  // La huella lleva el "format" (es el documento tal cual).
  COMPROBAR(leer(cambiar("\"format\": 8", "\"format\": 7")).vale() &&
            s_cargado.def.huella != MAGIC_HUELLA);
}

static void prueba_claves() {
  // Las que faltan.
  COMPROBAR(falla(cambiar("\"game\": \"magic\",", ""), MotivoForma::Falta, "game"));
  COMPROBAR(falla(cambiar("\"end\": { \"lose\": \"any_counter_lethal\", \"finish\": \"one_left_standing\" },", ""),
                  MotivoForma::Falta, "end"));
  COMPROBAR(falla(cambiar("\"gauge\": \"drains\",", ""), MotivoForma::Falta, "counters[0].gauge"));
  COMPROBAR(falla(cambiar("\"range\": { \"min\": -99, \"max\": 999 }", "\"range\": { \"min\": -99 }"),
                  MotivoForma::Falta, "counters[0].range.max"));
  COMPROBAR(falla(cambiar("\"name\": \"MAGIC\",", ""), MotivoForma::Falta, "name"));
  COMPROBAR(falla(cambiar("\"table_label\": \"VIDAS\",", ""), MotivoForma::Falta,
                  "counters[0].table_label"));
  // name_one es opcional: sin él, vale (y sin singular).
  COMPROBAR(leer(cambiar("\"name_one\": \"VIDA\",", "")).vale());
  COMPROBAR(s_cargado.def.contadores[0].nombre_uno.t == nullptr);
  COMPROBAR(falla(cambiar("\"step\": 1, \"default\": 40", "\"default\": 40"), MotivoForma::Falta,
                  "counters[0].setting.step"));
  COMPROBAR(falla(cambiar("\"setting\": { \"type\": \"toggle\", \"default\": true }",
                          "\"setting\": { \"default\": true }"),
                  MotivoForma::Falta, "counters[1].setting.type"));
  COMPROBAR(falla(cambiar("\"ESTANDAR\", \"players\": 2,", "\"ESTANDAR\","), MotivoForma::Falta,
                  "presets.standard.players"));
  COMPROBAR(falla(cambiar("\"lethal\": { \"when\": \"at_or_below\", \"value\": 0 }",
                          "\"lethal\": { \"when\": \"at_or_below\" }"),
                  MotivoForma::Falta, "counters[0].lethal.value"));
  COMPROBAR(falla(cambiar("{ \"on_add\": \"subtract_from\", \"counter\": \"life\" }",
                          "{ \"on_add\": \"subtract_from\" }"),
                  MotivoForma::Falta, "counters[3].effects[0].counter"));
  // Las opcionales pueden faltar, con el valor de serie.
  COMPROBAR(leer(cambiar("\"primary\": true,", "")).vale());
  COMPROBAR(!s_cargado.def.contadores[0].principal);
  COMPROBAR(leer(cambiar("\"presets\": {", "\"x\": 1, \"presets\": {")).motivo ==
            MotivoForma::Desconocida);
  {
    const size_t p = s_magic.find(",\n  \"presets\"");
    const size_t f = s_magic.rfind('}');
    std::string sin_presets = s_magic.substr(0, p) + "\n" + s_magic.substr(f);
    COMPROBAR(leer(sin_presets).vale());
    COMPROBAR(s_cargado.def.n_presets == 0);
  }
  COMPROBAR(leer(cambiar("\"presets\": {", "\"presets\": {}, \"zz\": {")).motivo ==
            MotivoForma::Desconocida);
  // Las desconocidas.
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7, \"extra\": 1,"),
                  MotivoForma::Desconocida, "extra"));
  COMPROBAR(falla(cambiar("\"icon\": \"heart\",", "\"icon\": \"heart\", \"colour\": \"red\","),
                  MotivoForma::Desconocida, "counters[0].colour"));
  COMPROBAR(falla(cambiar("\"type\": \"toggle\", \"default\": true", "\"type\": \"toggle\", \"min\": 1, \"default\": true"),
                  MotivoForma::Desconocida, "counters[1].setting.min"));
  COMPROBAR(falla(cambiar("\"wheel\": { \"step\": 1 }", "\"wheel\": { \"step\": 1, \"fast\": 5 }"),
                  MotivoForma::Desconocida, "counters[0].wheel.fast"));
  // Las repetidas (ArduinoJson se quedaría con la última sin decir nada).
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7, \"version\": 7,"),
                  MotivoForma::Repetida, ""));
  COMPROBAR(falla(cambiar("\"range\": { \"min\": -99, \"max\": 999 }",
                          "\"range\": { \"min\": -99, \"max\": 999, \"min\": 1 }"),
                  MotivoForma::Repetida, "counters[0].range"));
  COMPROBAR(falla(cambiar("\"commander\": false }", "\"commander\": false, \"life\": 30 }"),
                  MotivoForma::Repetida, "presets.standard"));
  // Con escapes, la misma clave escrita de otra forma también está repetida.
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7, \"vers\\u0069on\": 2,"),
                  MotivoForma::Repetida, ""));
  // Una repetida dentro de un objeto que a su vez está repetido.
  COMPROBAR(falla(cambiar("\"version\": 7,", "\"version\": 7, \"x\": {\"a\": 1, \"a\": 2}, "
                                             "\"x\": {\"b\": 1},"),
                  MotivoForma::Repetida, ""));
}

static void prueba_tipos() {
  // Enteros: que lo sean y que quepan en un int.
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": \"2\""), MotivoForma::Entero, "version"));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": 7.0"), MotivoForma::Entero, "version"));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": 7e0"), MotivoForma::Entero, "version"));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": true"), MotivoForma::Entero, "version"));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": null"), MotivoForma::Entero, "version"));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": 2147483648"), MotivoForma::Entero, "version"));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": -2147483649"), MotivoForma::Entero, "version"));
  COMPROBAR(falla(cambiar("\"version\": 7", "\"version\": 99999999999999999999999"),
                  MotivoForma::Entero, "version"));
  COMPROBAR(leer(cambiar("\"version\": 7", "\"version\": 2147483647")).vale());
  COMPROBAR(s_cargado.def.version == 2147483647);
  COMPROBAR(leer(cambiar("\"version\": 7", "\"version\": -2147483648")).vale());
  COMPROBAR(s_cargado.def.version == -2147483648);
  COMPROBAR(leer(cambiar("\"version\": 7", "\"version\": -0")).vale());
  COMPROBAR(s_cargado.def.version == 0);
  COMPROBAR(falla(cambiar("\"start\": 40", "\"start\": 40.5"), MotivoForma::Entero, "counters[0].start"));
  COMPROBAR(falla(cambiar("\"min\": 2, \"max\": 4", "\"min\": 2, \"max\": [4]"), MotivoForma::Entero,
                  "players.max"));
  COMPROBAR(falla(cambiar("\"players\": 2, \"life\": 20", "\"players\": 2.5, \"life\": 20"),
                  MotivoForma::Entero, "presets.standard.players"));
  // Cadenas.
  COMPROBAR(falla(cambiar("\"game\": \"magic\"", "\"game\": 5"), MotivoForma::Cadena, "game"));
  COMPROBAR(falla(cambiar("\"icon\": \"heart\"", "\"icon\": null"), MotivoForma::Cadena, "counters[0].icon"));
  COMPROBAR(falla(cambiar("\"name\": \"VIDAS\"", "\"name\": [\"VIDAS\"]"), MotivoForma::Cadena,
                  "counters[0].name"));
  // Un texto por idioma, como hasta el paso 62 (FORMATO 2): un objeto donde va una cadena.
  // Ni se traduce ni se coge uno: no vale (paso 63).
  COMPROBAR(falla(cambiar("\"name\": \"MAGIC\"", "\"name\": { \"es\": \"MAGIC\", \"en\": \"MAGIC\" }"),
                  MotivoForma::Cadena, "name"));
  COMPROBAR(falla(cambiar("\"name_one\": \"VIDA\"", "\"name_one\": { \"es\": \"VIDA\", \"en\": \"LIFE\" }"),
                  MotivoForma::Cadena, "counters[0].name_one"));
  COMPROBAR(falla(cambiar("\"table_label\": \"CMDR\"", "\"table_label\": { \"es\": \"CMDR\" }"),
                  MotivoForma::Cadena, "counters[3].table_label"));
  COMPROBAR(falla(cambiar("\"name\": \"VIDAS\"", "\"name\": null"), MotivoForma::Cadena,
                  "counters[0].name"));
  COMPROBAR(falla(cambiar("\"counter\": \"life\"", "\"counter\": 0"), MotivoForma::Cadena,
                  "counters[3].effects[0].counter"));
  // Booleanos.
  COMPROBAR(falla(cambiar("\"primary\": true", "\"primary\": 1"), MotivoForma::Booleano, "counters[0].primary"));
  COMPROBAR(falla(cambiar("\"type\": \"toggle\", \"default\": true", "\"type\": \"toggle\", \"default\": \"true\""),
                  MotivoForma::Booleano, "counters[1].setting.default"));
  COMPROBAR(falla(cambiar("\"per_opponent\": true", "\"per_opponent\": null"), MotivoForma::Booleano,
                  "counters[3].per_opponent"));
  // Los valores de un preset: enteros o true/false (que pasan a 1 y 0).
  COMPROBAR(falla(cambiar("\"life\": 20", "\"life\": \"20\""), MotivoForma::Valor, "presets.standard.life"));
  COMPROBAR(falla(cambiar("\"life\": 20", "\"life\": null"), MotivoForma::Valor, "presets.standard.life"));
  COMPROBAR(falla(cambiar("\"life\": 20", "\"life\": 20.0"), MotivoForma::Valor, "presets.standard.life"));
  // Los enums.
  COMPROBAR(falla(cambiar("\"gauge\": \"drains\"", "\"gauge\": \"empties\""), MotivoForma::Enum,
                  "counters[0].gauge"));
  COMPROBAR(falla(cambiar("\"gauge\": \"drains\"", "\"gauge\": \"Drains\""), MotivoForma::Enum,
                  "counters[0].gauge"));
  COMPROBAR(falla(cambiar("\"gauge\": \"drains\"", "\"gauge\": 0"), MotivoForma::Cadena,
                  "counters[0].gauge"));
  COMPROBAR(falla(cambiar("\"at_or_below\"", "\"below\""), MotivoForma::Enum, "counters[0].lethal.when"));
  COMPROBAR(falla(cambiar("\"any_counter_lethal\"", "\"all\""), MotivoForma::Enum, "end.lose"));
  COMPROBAR(falla(cambiar("\"one_left_standing\"", "\"never\""), MotivoForma::Enum, "end.finish"));
  COMPROBAR(falla(cambiar("\"subtract_from\"", "\"add_to\""), MotivoForma::Enum,
                  "counters[3].effects[0].on_add"));
  COMPROBAR(falla(cambiar("\"type\": \"start\"", "\"type\": \"range\""), MotivoForma::Enum,
                  "counters[0].setting.type"));
}

static void prueba_textos() {
  // forma_motivo_texto: uno para cada motivo, ASCII.
  for (int m = 0; m <= static_cast<int>(MotivoForma::Caracter); m++) {
    const char *t = forma_motivo_texto(static_cast<MotivoForma>(m));
    COMPROBAR(t != nullptr && t[0] != '\0' && !igual(t, "?"));
    for (const char *p = t; *p; ++p) COMPROBAR(*p >= 0x20 && *p < 0x7F);
  }
  // La ruta se corta, sin salirse, con una clave desconocida muy larga.
  const std::string larga(300, 'k');
  const ErrorForma e = leer(cambiar("\"version\": 7,", ("\"version\": 7, \"" + larga + "\": 1,").c_str()));
  COMPROBAR(e.motivo == MotivoForma::Desconocida);
  COMPROBAR(std::strlen(e.ruta) == JUEGO_JSON_RUTA_MAX - 1);
}

// --- Los marcadores (paso 70, formato 6) ---------------------------------------------

// Un juego pequeño (un contador) con esos marcadores (el texto de la lista, sin corchetes; ""
// es sin la clave "markers"). No depende de magic.json, que lleva los suyos desde el 70.2.
static std::string con_marcadores(const char *lista, bool con_clave = true) {
  std::string t =
      "{\"format\":8,\"game\":\"prueba\",\"version\":1,\"name\":\"PRUEBA\","
      "\"players\":{\"min\":2,\"max\":4,\"default\":4},"
      "\"end\":{\"lose\":\"any_counter_lethal\",\"finish\":\"one_left_standing\"},"
      "\"counters\":[{\"id\":\"points\",\"primary\":true,\"name\":\"PUNTOS\","
      "\"table_label\":\"PUNTOS\",\"icon\":\"tower\",\"tone\":\"commander\","
      "\"range\":{\"min\":0,\"max\":20},\"start\":2,\"wheel\":{\"step\":1},\"gauge\":\"fills\"}]";
  if (con_clave) {
    t += ",\"markers\":[";
    t += lista;
    t += "]";
  }
  return t + "}";
}

static const char *const S_MARCA =
    "{\"id\":\"army\",\"type\":\"holder\",\"name\":\"EJERCITO\",\"icon\":\"sword\","
    "\"tone\":\"gold\",\"adds\":{\"counter\":\"points\",\"value\":2}}";
static const char *const S_ESTADO =
    "{\"id\":\"daynight\",\"type\":\"state\",\"name\":\"DIA Y NOCHE\",\"values\":["
    "{\"name\":\"DIA\",\"icon\":\"sun\",\"tone\":\"gold\"},"
    "{\"name\":\"NOCHE\",\"icon\":\"moon\",\"tone\":\"lilac\"}]}";
static const char *const S_SINO =
    "{\"id\":\"blessing\",\"type\":\"flag\",\"name\":\"BENDICION\",\"icon\":\"gem\","
    "\"tone\":\"mint\"}";

static void prueba_marcadores() {
  // Sin "markers", ninguno; y la huella es la del documento tal cual (la de siempre).
  COMPROBAR(leer(con_marcadores("", false)).vale());
  COMPROBAR(s_cargado.def.n_marcadores == 0);
  const uint32_t sin = s_cargado.def.huella;
  // Lista vacía: vale, sin marcadores, pero es otro documento (otra huella).
  COMPROBAR(leer(con_marcadores("")).vale());
  COMPROBAR(s_cargado.def.n_marcadores == 0 && s_cargado.def.huella != sin);

  // Los tres tipos, campo a campo.
  const std::string tres = std::string(S_MARCA) + "," + S_ESTADO + "," + S_SINO;
  COMPROBAR(leer(con_marcadores(tres.c_str())).vale());
  const DefinicionJuego &d = s_cargado.def;
  COMPROBAR(d.n_marcadores == 3);
  COMPROBAR(igual(d.marcadores[0].id, "army") && d.marcadores[0].tipo == TipoMarcador::Marca);
  COMPROBAR(igual(d.marcadores[0].nombre.t, "EJERCITO"));
  COMPROBAR(igual(d.marcadores[0].icono, "sword") && igual(d.marcadores[0].tono, "gold"));
  COMPROBAR(igual(d.marcadores[0].suma.contador, "points") && d.marcadores[0].suma.valor == 2);
  COMPROBAR(d.marcadores[0].n_valores == 0);
  COMPROBAR(d.marcadores[1].tipo == TipoMarcador::Estado && d.marcadores[1].n_valores == 2);
  COMPROBAR(d.marcadores[1].icono == nullptr && d.marcadores[1].suma.contador == nullptr);
  COMPROBAR(igual(d.marcadores[1].valores[0].nombre.t, "DIA"));
  COMPROBAR(igual(d.marcadores[1].valores[1].icono, "moon"));
  COMPROBAR(igual(d.marcadores[1].valores[1].tono, "lilac"));
  COMPROBAR(d.marcadores[2].tipo == TipoMarcador::SiNo && igual(d.marcadores[2].icono, "gem"));
  COMPROBAR(juego_marcador(d, "daynight") == 1 && juego_marcador(d, "nope") < 0);
  COMPROBAR(juego_validar(d).vale());
  // La huella, la de json.dumps(sort_keys=True) y zlib.crc32() de Python.
  COMPROBAR(d.huella == 0xC761D863u);

  // La forma: una lista de como mucho MARCADORES_MAX objetos con un "type" conocido.
  COMPROBAR(falla(con_marcadores("", false).replace(0, 1, "{\"markers\":{},"),
                  MotivoForma::Lista, "markers"));
  const std::string cinco = tres + "," + S_SINO + "," + S_SINO;
  COMPROBAR(falla(con_marcadores(cinco.c_str()), MotivoForma::Cuantos, "markers"));
  COMPROBAR(falla(con_marcadores("3"), MotivoForma::Objeto, "markers[0]"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"a\"}"), MotivoForma::Falta, "markers[0].type"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"a\",\"type\":\"counter\"}"), MotivoForma::Enum,
                  "markers[0].type"));
  // Las claves de cada tipo: "adds" solo en la marca, "values" solo en el estado, "icon" y
  // "tone" en la marca y el sí/no.
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"flag\",\"name\":\"B\",\"icon\":\"gem\","
                                 "\"tone\":\"mint\",\"adds\":{\"counter\":\"points\",\"value\":1}}"),
                  MotivoForma::Desconocida, "markers[0].adds"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"holder\",\"name\":\"B\",\"icon\":\"gem\","
                                 "\"tone\":\"mint\",\"values\":[]}"),
                  MotivoForma::Desconocida, "markers[0].values"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"state\",\"name\":\"B\",\"icon\":\"gem\","
                                 "\"values\":[{\"name\":\"X\",\"icon\":\"sun\",\"tone\":\"gold\"}]}"),
                  MotivoForma::Desconocida, "markers[0].icon"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"flag\",\"name\":\"B\",\"icon\":\"gem\"}"),
                  MotivoForma::Falta, "markers[0].tone"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"state\",\"name\":\"B\"}"),
                  MotivoForma::Falta, "markers[0].values"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"state\",\"name\":\"B\",\"values\":[]}"),
                  MotivoForma::Cuantos, "markers[0].values"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"state\",\"name\":\"B\",\"values\":"
                                 "[{\"name\":\"X\",\"icon\":\"sun\"}]}"),
                  MotivoForma::Falta, "markers[0].values[0].tone"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"state\",\"name\":\"B\",\"values\":"
                                 "[{\"name\":\"X\",\"icon\":\"sun\",\"tone\":\"gold\",\"x\":1}]}"),
                  MotivoForma::Desconocida, "markers[0].values[0].x"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"holder\",\"name\":\"B\",\"icon\":\"gem\","
                                 "\"tone\":\"mint\",\"adds\":{\"counter\":\"points\"}}"),
                  MotivoForma::Falta, "markers[0].adds.value"));
  COMPROBAR(falla(con_marcadores("{\"id\":\"b\",\"type\":\"holder\",\"name\":\"B\",\"icon\":\"gem\","
                                 "\"tone\":\"mint\",\"adds\":{\"counter\":\"points\",\"value\":true}}"),
                  MotivoForma::Entero, "markers[0].adds.value"));
  COMPROBAR(falla(con_marcadores("{\"id\":7,\"type\":\"flag\",\"name\":\"B\",\"icon\":\"gem\","
                                 "\"tone\":\"mint\"}"),
                  MotivoForma::Cadena, "markers[0].id"));
}

// --- El ajuste de un marcador y el orden común (paso 70.1, formato 7) ------------------

// El juego pequeño de con_marcadores() con "order" (el texto de la lista, sin corchetes).
static std::string con_orden(const char *marcadores, const char *orden) {
  std::string t = con_marcadores(marcadores);
  t.insert(t.size() - 1, std::string(",\"order\":[") + orden + "]");
  return t;
}

static void prueba_ajuste_y_orden() {
  // "setting" en los tres tipos, solo "toggle".
  const std::string ajuste = ",\"setting\":{\"type\":\"toggle\",\"default\":false}}";
  std::string marca(S_MARCA), estado(S_ESTADO), sino(S_SINO);
  marca.replace(marca.size() - 1, 1, ajuste);
  estado.replace(estado.size() - 1, 1, ajuste);
  sino.replace(sino.size() - 1, 1, ",\"setting\":{\"type\":\"toggle\",\"default\":true}}");
  const std::string tres = marca + "," + estado + "," + sino;
  COMPROBAR(leer(con_marcadores(tres.c_str())).vale());
  const DefinicionJuego &d = s_cargado.def;
  COMPROBAR(d.marcadores[0].ajuste.tipo == TipoAjuste::Activable && d.marcadores[0].ajuste.de_serie == 0);
  COMPROBAR(d.marcadores[1].ajuste.tipo == TipoAjuste::Activable && d.marcadores[1].ajuste.de_serie == 0);
  COMPROBAR(d.marcadores[2].ajuste.tipo == TipoAjuste::Activable && d.marcadores[2].ajuste.de_serie == 1);
  COMPROBAR(juego_validar(d).vale() && d.n_orden == 0);
  // Sin "setting", sin ajuste (siempre activo).
  COMPROBAR(leer(con_marcadores(S_SINO)).vale());
  COMPROBAR(s_cargado.def.marcadores[0].ajuste.tipo == TipoAjuste::Ninguno);
  // La forma del ajuste: un objeto, con "type" (solo toggle: "start" no es de un marcador) y
  // "default" booleano, y nada más.
  std::string mal(S_SINO);
  mal.replace(mal.size() - 1, 1, ",\"setting\":true}");
  COMPROBAR(falla(con_marcadores(mal.c_str()), MotivoForma::Objeto, "markers[0].setting"));
  mal = S_SINO;
  mal.replace(mal.size() - 1, 1, ",\"setting\":{\"default\":true}}");
  COMPROBAR(falla(con_marcadores(mal.c_str()), MotivoForma::Falta, "markers[0].setting.type"));
  mal = S_SINO;
  mal.replace(mal.size() - 1, 1,
              ",\"setting\":{\"type\":\"start\",\"min\":0,\"max\":1,\"step\":1,\"default\":0}}");
  COMPROBAR(falla(con_marcadores(mal.c_str()), MotivoForma::Enum, "markers[0].setting.type"));
  mal = S_SINO;
  mal.replace(mal.size() - 1, 1, ",\"setting\":{\"type\":\"toggle\",\"default\":1}}");
  COMPROBAR(falla(con_marcadores(mal.c_str()), MotivoForma::Booleano, "markers[0].setting.default"));
  mal = S_SINO;
  mal.replace(mal.size() - 1, 1, ",\"setting\":{\"type\":\"toggle\",\"default\":true,\"x\":1}}");
  COMPROBAR(falla(con_marcadores(mal.c_str()), MotivoForma::Desconocida, "markers[0].setting.x"));

  // "order": una lista de cadenas, resueltas a su contador o su marcador.
  const std::string dos = marca + "," + sino;
  COMPROBAR(leer(con_orden(dos.c_str(), "\"points\",\"blessing\",\"army\"")).vale());
  COMPROBAR(s_cargado.def.n_orden == 3);
  COMPROBAR(s_cargado.def.orden[0] == (ElementoJuego{TipoElemento::Contador, 0}));
  COMPROBAR(s_cargado.def.orden[1] == (ElementoJuego{TipoElemento::Marcador, 1}));
  COMPROBAR(s_cargado.def.orden[2] == (ElementoJuego{TipoElemento::Marcador, 0}));
  COMPROBAR(juego_validar(s_cargado.def).vale());
  const uint32_t con = s_cargado.def.huella;
  COMPROBAR(leer(con_marcadores(dos.c_str())).vale() && s_cargado.def.huella != con);
  // Un id que no es de nadie: la forma vale (índice -1); lo rechaza juego_validar (OrderIds).
  COMPROBAR(leer(con_orden(dos.c_str(), "\"points\",\"blessing\",\"nope\"")).vale());
  COMPROBAR(s_cargado.def.orden[2].indice == -1);
  COMPROBAR(juego_validar(s_cargado.def).regla == ReglaJuego::OrdenIds);
  COMPROBAR(leer(con_orden(dos.c_str(), "\"blessing\",\"points\",\"army\"")).vale());
  COMPROBAR(juego_validar(s_cargado.def).regla == ReglaJuego::OrdenIds);
  // La forma.
  std::string t = con_marcadores(dos.c_str());
  t.insert(t.size() - 1, ",\"order\":\"points\"");
  COMPROBAR(falla(t, MotivoForma::Lista, "order"));
  COMPROBAR(falla(con_orden(dos.c_str(), ""), MotivoForma::Cuantos, "order"));
  COMPROBAR(falla(con_orden(dos.c_str(), "\"a\",\"a\",\"a\",\"a\",\"a\",\"a\",\"a\",\"a\",\"a\",\"a\",\"a\""),
                  MotivoForma::Cuantos, "order"));
  COMPROBAR(falla(con_orden(dos.c_str(), "\"points\",3"), MotivoForma::Cadena, "order[1]"));

  // Un modo con un marcador, por su id.
  std::string m = con_marcadores(dos.c_str());
  m.insert(m.size() - 1, ",\"presets\":{\"a\":{\"name\":\"A\",\"players\":2,\"army\":true}}");
  COMPROBAR(leer(m).vale() && juego_validar(s_cargado.def).vale());
  COMPROBAR(s_cargado.def.presets[0].n_valores == 1 && s_cargado.def.presets[0].valores[0].valor == 1);
}

int main() {
  if (!leer_fichero("pruebas/juegos/es/magic.json", s_magic)) {
    std::printf("prueba_juego_json: no encuentro pruebas/juegos/es/magic.json (ejecutar desde la raíz)\n");
    return 1;
  }
  prueba_crc32();
  prueba_formato();
  prueba_magic();
  prueba_huella();
  prueba_meta();
  prueba_tamano();
  prueba_sintaxis();
  prueba_caracteres();
  prueba_tipos_de_objeto();
  prueba_listas();
  prueba_claves();
  prueba_tipos();
  prueba_textos();
  prueba_marcadores();
  prueba_ajuste_y_orden();
  return comprobar_resumen("prueba_juego_json");
}
