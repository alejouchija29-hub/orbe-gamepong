// juego_json.cpp — La definición de un juego desde su JSON: forma y huella.
// Tres pasadas sobre el JSON, y en cada una el primer fallo es el veredicto:
// 1. Léxica, sobre los bytes (repasar_lexico()): lo que ArduinoJson tolera y el JSON
//    estricto no (claves sin comillas, comillas simples, "+1", "01", caracteres de
//    control sin escapar, \uD800 suelto, algo detrás del documento). Cuenta además las
//    claves de cada objeto, para ver las repetidas.
// 2. ArduinoJson lee el documento (la sintaxis: comas, dos puntos, llaves). Una clave
//    repetida se queda en una sola, así que si un objeto tiene menos claves que las
//    contadas en la pasada léxica, tenía alguna repetida (contar_repetidas()).
// 3. La forma (Lectura), en el orden de las claves de juegos/esquema.json (el de leer() de
//    generar_juego.py, que convertía el JSON en C++ hasta el paso 48.5), copiando a la
//    vez cada valor a la definición.
// Y la huella, recorriendo el documento en el orden canónico (Huella).

#include "juego_json.h"

#include <stdio.h>
#include <string.h>

#include "crc32.h"
#include "json.h"

namespace {

// Los nombres de los enums en el JSON, en el orden de juegos/esquema.json. Una fila por
// nombre, con el nombre entre comillas justo tras la llave, como S_ICONOS
// (ui/aspecto_contador.cpp): así un script los puede leer con una expresión regular
// (pruebas/ejecutar.sh comprueba que son los del esquema, y la web los lee de aquí). Uno
// nuevo: su fila aquí y en juegos/esquema.json. Hasta el paso 62 estaban también los
// idiomas (S_IDIOMAS, las claves de cada texto); desde el 63 un texto es una cadena.
template <typename E>
struct NombreEnum {
  const char *nombre;
  E valor;
};

constexpr NombreEnum<CuandoLetal> S_CUANDO_LETAL[] = {
    {"at_or_below", CuandoLetal::IgualOMenos},
    {"at_or_above", CuandoLetal::IgualOMas},
};

constexpr NombreEnum<Medidor> S_MEDIDOR[] = {
    {"drains", Medidor::SeVacia},
    {"fills", Medidor::SeLlena},
};

constexpr NombreEnum<TipoAjuste> S_TIPO_AJUSTE[] = {
    {"start", TipoAjuste::Inicio},
    {"toggle", TipoAjuste::Activable},
};

constexpr NombreEnum<TipoEfecto> S_TIPO_EFECTO[] = {
    {"subtract_from", TipoEfecto::RestarDe},
};

constexpr NombreEnum<TurnosJuego> S_TURNOS[] = {
    {"on", TurnosJuego::Activados},
    {"off", TurnosJuego::Desactivados},
    {"none", TurnosJuego::Ninguno},
};

// El ajuste de un marcador (paso 70.1, formato 7): solo SÍ/NO, como VENENO. Un marcador no
// tiene valor con que empezar, así que "start" no es de esta tabla (forma, Enum).
constexpr NombreEnum<TipoAjuste> S_TIPO_AJUSTE_MARCADOR[] = {
    {"toggle", TipoAjuste::Activable},
};

// El tipo de un marcador (paso 70, formato 6).
constexpr NombreEnum<TipoMarcador> S_TIPO_MARCADOR[] = {
    {"holder", TipoMarcador::Marca},
    {"state", TipoMarcador::Estado},
    {"flag", TipoMarcador::SiNo},
};

constexpr NombreEnum<FinPerder> S_FIN_PERDER[] = {
    {"any_counter_lethal", FinPerder::CualquierLetal},
};

constexpr NombreEnum<FinAcabar> S_FIN_ACABAR[] = {
    {"one_left_standing", FinAcabar::UnoEnPie},
};

constexpr NombreEnum<FinGanar> S_FIN_GANAR[] = {
    {"any_counter_winning", FinGanar::CualquierMeta},
};

// Las claves de cada objeto: las obligatorias y las opcionales.
struct Claves {
  const char *const *obligatorias;
  size_t n_obligatorias;
  const char *const *opcionales;
  size_t n_opcionales;
};

template <size_t N, size_t M>
constexpr Claves claves(const char *const (&ob)[N], const char *const (&op)[M]) {
  return {ob, N, op, M};
}
template <size_t N>
constexpr Claves claves(const char *const (&ob)[N]) {
  return {ob, N, nullptr, 0};
}

// format: paso 76 (formato 8), la primera: lo que falta de ella se dice antes que nada.
constexpr const char *S_JUEGO_OB[] = {"format", "game", "version", "name", "players", "end", "counters"};
// turns: paso 65; markers: paso 70; order: paso 70.1.
constexpr const char *S_JUEGO_OP[] = {"presets", "turns", "markers", "order"};
constexpr const char *S_JUGADORES[] = {"min", "max", "default"};
constexpr const char *S_FIN_OB[] = {"lose", "finish"};
constexpr const char *S_FIN_OP[] = {"win"};   // paso 49
constexpr const char *S_CONTADOR_OB[] = {"id",    "name",  "table_label", "icon", "tone",
                                         "range", "start", "wheel",       "gauge"};
constexpr const char *S_CONTADOR_OP[] = {"primary",       "name_one", "per_opponent",
                                         "lethal",        "winning",  "rising_is_bad",
                                         "effects",       "setting",  "attributable"};
constexpr const char *S_RANGO[] = {"min", "max"};
constexpr const char *S_RUEDA[] = {"step"};
constexpr const char *S_LETAL[] = {"when", "value"};   // también las de "winning"
constexpr const char *S_EFECTO[] = {"on_add", "counter"};
constexpr const char *S_AJUSTE_INICIO[] = {"type", "min", "max", "step", "default"};
constexpr const char *S_AJUSTE_ACTIVABLE[] = {"type", "default"};
// Los marcadores (paso 70): cada tipo, sus claves. "adds" solo en una marca, "values" solo
// en un estado, e "icon" y "tone" en la marca y el sí/no (el estado los lleva en cada valor).
// "setting" (paso 70.1), opcional en los tres.
constexpr const char *S_MARCA_OB[] = {"id", "type", "name", "icon", "tone"};
constexpr const char *S_MARCA_OP[] = {"adds", "setting"};
constexpr const char *S_ESTADO_OB[] = {"id", "type", "name", "values"};
constexpr const char *S_SINO_OB[] = {"id", "type", "name", "icon", "tone"};
constexpr const char *S_MARCADOR_OP[] = {"setting"};
constexpr const char *S_VALOR_MARCADOR[] = {"name", "icon", "tone"};
constexpr const char *S_SUMA[] = {"counter", "value"};

// Los objetos que se cuentan en la pasada léxica. Magic tiene 34 y el juego más grande
// que cabe en la forma (6 contadores con todo, 4 presets y, desde el paso 70, 4 estados de 4
// valores, con su "setting" desde el 70.1), 74 (69 hasta el paso 62, con un objeto por
// texto): con más, ya no es un juego (y no hay que leerlo para saberlo).
constexpr int S_OBJETOS_MAX = 96;
// Anidamiento: un juego llega a 4 (counters[n].effects[n]); ArduinoJson para en 10.
constexpr int S_PROFUNDIDAD_MAX = 16;

// --- 1. La pasada léxica --------------------------------------------------------------

bool es_espacio(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
bool es_cifra(char c) { return c >= '0' && c <= '9'; }
bool es_de_escalar(char c) {
  return es_cifra(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '+' ||
         c == '-' || c == '.';
}

int valor_hex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// Las 4 cifras de un \uXXXX en p (hay al menos 4 bytes), o -1.
long leer_u(const char *p) {
  long v = 0;
  for (int i = 0; i < 4; i++) {
    const int h = valor_hex(p[i]);
    if (h < 0) return -1;
    v = v * 16 + h;
  }
  return v;
}

// Un número del JSON estricto: -?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?
bool es_numero(const char *p, size_t n) {
  size_t i = 0;
  if (i < n && p[i] == '-') i++;
  if (i >= n || !es_cifra(p[i])) return false;
  if (p[i] == '0') {
    i++;
  } else {
    while (i < n && es_cifra(p[i])) i++;
  }
  if (i < n && p[i] == '.') {
    i++;
    if (i >= n || !es_cifra(p[i])) return false;
    while (i < n && es_cifra(p[i])) i++;
  }
  if (i < n && (p[i] == 'e' || p[i] == 'E')) {
    i++;
    if (i < n && (p[i] == '+' || p[i] == '-')) i++;
    if (i >= n || !es_cifra(p[i])) return false;
    while (i < n && es_cifra(p[i])) i++;
  }
  return i == n;
}

bool es_palabra(const char *p, size_t n, const char *palabra) {
  return strlen(palabra) == n && memcmp(p, palabra, n) == 0;
}

// Lo que cuenta la pasada léxica: las claves de cada objeto, en el orden en que se abren
// (el mismo en que los recorre contar_repetidas()).
struct Recuento {
  uint8_t claves[S_OBJETOS_MAX] = {};
  int objetos = 0;
};

// Una cadena que empieza en p[i] (la comilla). Deja i tras la comilla del final.
MotivoForma repasar_cadena(const char *p, size_t n, size_t &i) {
  i++;   // la comilla
  while (i < n) {
    const unsigned char c = static_cast<unsigned char>(p[i]);
    if (c == '"') {
      i++;
      return MotivoForma::Ninguno;
    }
    // Sin escapar, el JSON no admite caracteres de control (ArduinoJson sí).
    if (c < 0x20) return MotivoForma::Caracter;
    if (c != '\\') {
      i++;
      continue;
    }
    if (i + 1 >= n) return MotivoForma::Sintaxis;
    const char e = p[i + 1];
    if (e != 'u') {
      if (strchr("\"\\/bfnrt", e) == nullptr || e == '\0') return MotivoForma::Sintaxis;
      i += 2;
      continue;
    }
    if (i + 6 > n) return MotivoForma::Sintaxis;
    const long u = leer_u(p + i + 2);
    if (u < 0) return MotivoForma::Sintaxis;
    i += 6;
    if (u >= 0xDC00 && u <= 0xDFFF) return MotivoForma::Caracter;   // la segunda mitad, sola
    if (u >= 0xD800 && u <= 0xDBFF) {
      // La primera mitad de un carácter fuera del plano básico: tiene que seguir la
      // segunda (ArduinoJson tira la mitad suelta sin decir nada).
      if (i + 6 > n || p[i] != '\\' || p[i + 1] != 'u') return MotivoForma::Caracter;
      const long v = leer_u(p + i + 2);
      if (v < 0xDC00 || v > 0xDFFF) return MotivoForma::Caracter;
      i += 6;
    }
  }
  return MotivoForma::Sintaxis;   // sin la comilla del final
}

MotivoForma repasar_lexico(const char *p, size_t n, Recuento &r) {
  // Qué hay abierto: true si es un objeto. Y el índice en r.claves de cada objeto abierto.
  bool es_objeto[S_PROFUNDIDAD_MAX];
  int objeto[S_PROFUNDIDAD_MAX];
  int profundidad = 0;
  bool espera_clave = false;   // lo próximo, en un objeto, es una clave
  bool terminado = false;      // ya se ha cerrado el documento: solo quedan espacios
  size_t i = 0;
  while (i < n) {
    const char c = p[i];
    if (es_espacio(c)) {
      i++;
      continue;
    }
    if (terminado) return MotivoForma::Sintaxis;
    if (c == '"') {
      if (profundidad > 0 && es_objeto[profundidad - 1] && espera_clave) {
        // Hasta 255 claves por objeto: con más, ya no es ningún objeto de un juego.
        uint8_t &k = r.claves[objeto[profundidad - 1]];
        if (k == 255) return MotivoForma::Sintaxis;
        k++;
        espera_clave = false;
      }
      const MotivoForma m = repasar_cadena(p, n, i);
      if (m != MotivoForma::Ninguno) return m;
      if (profundidad == 0) terminado = true;
      continue;
    }
    if (c == '{' || c == '[') {
      if (profundidad == S_PROFUNDIDAD_MAX) return MotivoForma::Sintaxis;
      es_objeto[profundidad] = c == '{';
      if (c == '{') {
        if (r.objetos == S_OBJETOS_MAX) return MotivoForma::Sintaxis;
        objeto[profundidad] = r.objetos++;
      }
      profundidad++;
      espera_clave = c == '{';
      i++;
      continue;
    }
    if (c == '}' || c == ']') {
      if (profundidad == 0 || es_objeto[profundidad - 1] != (c == '}')) {
        return MotivoForma::Sintaxis;
      }
      profundidad--;
      espera_clave = false;
      if (profundidad == 0) terminado = true;
      i++;
      continue;
    }
    if (c == ',') {
      espera_clave = profundidad > 0 && es_objeto[profundidad - 1];
      i++;
      continue;
    }
    if (c == ':') {
      espera_clave = false;
      i++;
      continue;
    }
    if (es_de_escalar(c)) {
      // Una palabra o un número entero: tiene que ser true, false, null o un número
      // estricto (una clave sin comillas también acaba aquí, y no lo es).
      const size_t inicio = i;
      while (i < n && es_de_escalar(p[i])) i++;
      const char *t = p + inicio;
      const size_t largo = i - inicio;
      if (!es_palabra(t, largo, "true") && !es_palabra(t, largo, "false") &&
          !es_palabra(t, largo, "null") && !es_numero(t, largo)) {
        return MotivoForma::Sintaxis;
      }
      if (profundidad == 0) terminado = true;
      continue;
    }
    return MotivoForma::Sintaxis;   // comillas simples, barras, cualquier otra cosa
  }
  return terminado ? MotivoForma::Ninguno : MotivoForma::Sintaxis;
}

// --- La ruta del error ---------------------------------------------------------------

// "counters[1].range.min": se añade un trozo al bajar y se vuelve al largo de antes al
// subir. Lo que no cabe se corta (siempre con su '\0').
class Ruta {
public:
  size_t largo() const { return largo_; }
  const char *texto() const { return buf_; }
  void volver(size_t largo) {
    largo_ = largo;
    buf_[largo_] = '\0';
  }
  void clave(const char *k, size_t n) {
    if (largo_ > 0) poner(".", 1);
    poner(k, n);
  }
  void clave(const char *k) { clave(k, strlen(k)); }
  void indice(size_t i) {
    char t[16];
    const int n = snprintf(t, sizeof t, "[%u]", static_cast<unsigned>(i));
    if (n > 0) poner(t, static_cast<size_t>(n));
  }

private:
  void poner(const char *t, size_t n) {
    for (size_t i = 0; i < n && largo_ + 1 < sizeof buf_; i++) buf_[largo_++] = t[i];
    buf_[largo_] = '\0';
  }
  char buf_[JUEGO_JSON_RUTA_MAX] = {};
  size_t largo_ = 0;
};

ErrorForma error(MotivoForma m, const Ruta &ruta) {
  ErrorForma e;
  e.motivo = m;
  snprintf(e.ruta, sizeof e.ruta, "%s", ruta.texto());
  return e;
}

// --- 2. Las claves repetidas ----------------------------------------------------------

// Recorre los objetos en el orden en que se abren en el texto (primero el padre, luego
// sus valores en orden) y compara sus claves con las contadas. Mientras ninguno haya
// perdido claves, el documento tiene la misma forma que el texto, así que el orden de
// los objetos coincide; el primero que tiene menos tenía una repetida.
bool contar_repetidas(JsonVariantConst v, const Recuento &r, int &k, Ruta &ruta) {
  if (v.is<JsonObjectConst>()) {
    const JsonObjectConst o = v.as<JsonObjectConst>();
    if (k >= r.objetos || o.size() != r.claves[k]) return false;
    k++;
    for (JsonPairConst par : o) {
      const size_t antes = ruta.largo();
      ruta.clave(par.key().c_str(), par.key().size());
      if (!contar_repetidas(par.value(), r, k, ruta)) return false;
      ruta.volver(antes);
    }
  } else if (v.is<JsonArrayConst>()) {
    size_t i = 0;
    for (JsonVariantConst e : v.as<JsonArrayConst>()) {
      const size_t antes = ruta.largo();
      ruta.indice(i++);
      if (!contar_repetidas(e, r, k, ruta)) return false;
      ruta.volver(antes);
    }
  }
  return true;
}

// --- 3. La forma ----------------------------------------------------------------------

bool clave_es(JsonString k, const char *nombre) {
  return k.size() == strlen(nombre) && memcmp(k.c_str(), nombre, k.size()) == 0;
}

// El valor de la clave en o; false si no está.
bool buscar(JsonObjectConst o, const char *clave, JsonVariantConst &v) {
  for (JsonPairConst par : o) {
    if (clave_es(par.key(), clave)) {
      v = par.value();
      return true;
    }
  }
  return false;
}

// UTF-8 válido (sin formas largas ni mitades de UTF-16, hasta U+10FFFF) y sin caracteres
// de control (< 0x20, también el '\0': las cadenas de la definición acaban en él).
bool caracteres_validos(JsonString s) {
  const unsigned char *p = reinterpret_cast<const unsigned char *>(s.c_str());
  const size_t n = s.size();
  size_t i = 0;
  while (i < n) {
    const unsigned char c = p[i];
    if (c < 0x20) return false;
    if (c < 0x80) {
      i++;
      continue;
    }
    size_t largo;
    uint32_t cp;
    if (c >= 0xC2 && c <= 0xDF) {
      largo = 2;
      cp = c & 0x1F;
    } else if (c >= 0xE0 && c <= 0xEF) {
      largo = 3;
      cp = c & 0x0F;
    } else if (c >= 0xF0 && c <= 0xF4) {
      largo = 4;
      cp = c & 0x07;
    } else {
      return false;
    }
    if (i + largo > n) return false;
    for (size_t k = 1; k < largo; k++) {
      if ((p[i + k] & 0xC0) != 0x80) return false;
      cp = (cp << 6) | (p[i + k] & 0x3F);
    }
    if ((largo == 3 && cp < 0x800) || (largo == 4 && (cp < 0x10000 || cp > 0x10FFFF))) {
      return false;   // forma larga o fuera de Unicode
    }
    if (cp >= 0xD800 && cp <= 0xDFFF) return false;   // mitad de UTF-16
    i += largo;
  }
  return true;
}

// Lee la forma de un documento en out.def, siempre en el mismo orden (el primer fallo es
// el veredicto: el mismo que da forma.js del editor de la web).
// Cada función devuelve false al primer fallo, con el error en error_.
class Lectura {
public:
  explicit Lectura(JuegoCargado &out) : out_(out) {}

  const ErrorForma &error_forma() const { return error_; }

  bool juego(JsonVariantConst raiz) {
    DefinicionJuego &d = out_.def;
    JsonObjectConst o;
    if (!objeto(raiz, o)) return false;
    // Paso 76: el formato, antes que nada. Uno mayor que el de esta placa puede traer claves que
    // no conoce: no se lee el resto (daría Desconocida) y juego_validar dice Formato.
    JsonVariantConst f;
    if (buscar(o, "format", f) && f.is<int>() && f.as<int>() > juego_formato_actual()) {
      d.formato = f.as<int>();
      return true;
    }
    if (!revisar(o, claves(S_JUEGO_OB, S_JUEGO_OP))) return false;
    if (!entero(o, "format", d.formato)) return false;
    if (d.formato < 1) return fallo_en(MotivoForma::Entero, "format");
    if (!cadena(o, "game", d.id) || !entero(o, "version", d.version) ||
        !texto(o, "name", d.nombre)) {
      return false;
    }
    JsonObjectConst jug;
    if (!bajar_objeto(o, "players", jug, claves(S_JUGADORES))) return false;
    if (!entero(jug, "min", d.jugadores.minimo) || !entero(jug, "max", d.jugadores.maximo) ||
        !entero(jug, "default", d.jugadores.de_serie)) {
      return false;
    }
    subir();
    JsonObjectConst fin;
    if (!bajar_objeto(o, "end", fin, claves(S_FIN_OB, S_FIN_OP))) return false;
    if (!enumerado(fin, "lose", S_FIN_PERDER, d.perder) ||
        !enumerado(fin, "finish", S_FIN_ACABAR, d.acabar)) {
      return false;
    }
    JsonVariantConst w;
    if (buscar(fin, "win", w) && !enumerado(fin, "win", S_FIN_GANAR, d.ganar)) {
      return false;
    }
    subir();
    // Los turnos (paso 65, formato 4): opcional; sin él, "on".
    JsonVariantConst t;
    if (buscar(o, "turns", t) && !enumerado(o, "turns", S_TURNOS, d.turnos)) return false;

    JsonVariantConst v;
    buscar(o, "counters", v);
    bajar("counters");
    if (!v.is<JsonArrayConst>()) return fallo(MotivoForma::Lista);
    const JsonArrayConst lista = v.as<JsonArrayConst>();
    if (lista.size() < 1 || lista.size() > CONTADORES_MAX) return fallo(MotivoForma::Cuantos);
    for (JsonVariantConst c : lista) {
      const size_t antes = ruta_.largo();
      ruta_.indice(static_cast<size_t>(d.n_contadores));
      if (!contador(c, d.contadores[d.n_contadores])) return false;
      ruta_.volver(antes);
      d.n_contadores++;
    }
    subir();

    if (buscar(o, "presets", v)) {
      bajar("presets");
      if (!presets(v)) return false;
      subir();
    }

    // Los marcadores (paso 70, formato 6): opcional. Sin ellos, el documento es el de
    // siempre, y su huella también (la huella recorre el documento tal cual).
    if (buscar(o, "markers", v)) {
      bajar("markers");
      if (!v.is<JsonArrayConst>()) return fallo(MotivoForma::Lista);
      const JsonArrayConst ms = v.as<JsonArrayConst>();
      if (ms.size() > MARCADORES_MAX) return fallo(MotivoForma::Cuantos);
      for (JsonVariantConst m : ms) {
        const size_t antes = ruta_.largo();
        ruta_.indice(static_cast<size_t>(d.n_marcadores));
        if (!marcador(m, d.marcadores[d.n_marcadores])) return false;
        ruta_.volver(antes);
        d.n_marcadores++;
      }
      subir();
    }

    // El orden común (paso 70.1, formato 7): opcional, y el último, porque nombra a los
    // contadores y a los marcadores.
    if (buscar(o, "order", v)) {
      bajar("order");
      if (!orden(v)) return false;
      subir();
    }
    return true;
  }

private:
  // --- Ayudas: la ruta y el error ---

  bool fallo(MotivoForma m) {
    error_ = error(m, ruta_);
    return false;
  }
  // El fallo es de la clave k, dentro de donde se está.
  bool fallo_en(MotivoForma m, const char *k, size_t n) {
    const size_t antes = ruta_.largo();
    ruta_.clave(k, n);
    fallo(m);
    ruta_.volver(antes);
    return false;
  }
  bool fallo_en(MotivoForma m, const char *k) { return fallo_en(m, k, strlen(k)); }

  void bajar(const char *k) {
    pila_[nivel_++] = ruta_.largo();
    ruta_.clave(k);
  }
  void subir() { ruta_.volver(pila_[--nivel_]); }

  // --- Ayudas: los tipos ---

  bool objeto(JsonVariantConst v, JsonObjectConst &o) {
    if (!v.is<JsonObjectConst>()) return fallo(MotivoForma::Objeto);
    o = v.as<JsonObjectConst>();
    return true;
  }

  // Primero las que faltan (en su orden) y luego las desconocidas.
  bool revisar(JsonObjectConst o, const Claves &c) {
    JsonVariantConst v;
    for (size_t i = 0; i < c.n_obligatorias; i++) {
      if (!buscar(o, c.obligatorias[i], v)) return fallo_en(MotivoForma::Falta, c.obligatorias[i]);
    }
    for (JsonPairConst par : o) {
      bool conocida = false;
      for (size_t i = 0; i < c.n_obligatorias && !conocida; i++) {
        conocida = clave_es(par.key(), c.obligatorias[i]);
      }
      for (size_t i = 0; i < c.n_opcionales && !conocida; i++) {
        conocida = clave_es(par.key(), c.opcionales[i]);
      }
      if (!conocida) {
        return fallo_en(MotivoForma::Desconocida, par.key().c_str(), par.key().size());
      }
    }
    return true;
  }

  // Baja a la clave k de o (que está: la han mirado las claves de o), que tiene que ser un
  // objeto con esas claves. Al acabar con él, subir().
  bool bajar_objeto(JsonObjectConst o, const char *k, JsonObjectConst &hijo, const Claves &c) {
    JsonVariantConst v;
    buscar(o, k, v);
    bajar(k);
    return objeto(v, hijo) && revisar(hijo, c);
  }

  // Copia s a out_.textos. nullptr si no cabe (no pasa: ver JUEGO_JSON_MAX).
  const char *guardar(JsonString s) {
    if (out_.usados + s.size() + 1 > sizeof out_.textos) return nullptr;
    char *destino = out_.textos + out_.usados;
    memcpy(destino, s.c_str(), s.size());
    destino[s.size()] = '\0';
    out_.usados += s.size() + 1;
    return destino;
  }

  bool cadena_de(JsonVariantConst v, const char *k, const char *&destino) {
    if (!v.is<JsonString>()) return fallo_en(MotivoForma::Cadena, k);
    const JsonString s = v.as<JsonString>();
    if (!caracteres_validos(s)) return fallo_en(MotivoForma::Caracter, k);
    destino = guardar(s);
    if (destino == nullptr) return fallo_en(MotivoForma::Tamano, k);
    return true;
  }

  // Las de valor: la clave k de o (que está, salvo en las opcionales, que se miran antes).
  bool cadena(JsonObjectConst o, const char *k, const char *&destino) {
    JsonVariantConst v;
    buscar(o, k, v);
    return cadena_de(v, k, destino);
  }

  bool entero(JsonObjectConst o, const char *k, int &destino) {
    JsonVariantConst v;
    buscar(o, k, v);
    // is<int>: un entero del JSON que cabe en un int (1.0 y 1e2 son números con decimales;
    // true no es un entero).
    if (!v.is<int>()) return fallo_en(MotivoForma::Entero, k);
    destino = v.as<int>();
    return true;
  }

  bool booleano(JsonObjectConst o, const char *k, bool &destino) {
    JsonVariantConst v;
    buscar(o, k, v);
    if (!v.is<bool>()) return fallo_en(MotivoForma::Booleano, k);
    destino = v.as<bool>();
    return true;
  }

  // La opcional k, si está; si no, destino no cambia.
  bool booleano_opcional(JsonObjectConst o, const char *k, bool &destino) {
    JsonVariantConst v;
    return !buscar(o, k, v) || booleano(o, k, destino);
  }

  template <typename E, size_t N>
  bool enumerado(JsonObjectConst o, const char *k, const NombreEnum<E> (&tabla)[N], E &destino) {
    JsonVariantConst v;
    buscar(o, k, v);
    if (!v.is<JsonString>()) return fallo_en(MotivoForma::Cadena, k);
    const JsonString s = v.as<JsonString>();
    for (const NombreEnum<E> &fila : tabla) {
      if (clave_es(s, fila.nombre)) {
        destino = fila.valor;
        return true;
      }
    }
    return fallo_en(MotivoForma::Enum, k);
  }

  // Un texto del juego: una cadena (paso 63). El {"es": …, "en": …} de hasta el paso 62
  // ya no vale: es un objeto donde va una cadena (MotivoForma::Cadena), sin traducción
  // automática. Un juego del formato 2 se vuelve a escribir (el editor de la web lo
  // convierte al abrirlo).
  bool texto(JsonObjectConst o, const char *k, TextoJuego &destino) {
    return cadena(o, k, destino.t);
  }

  // --- Las partes del juego ---

  bool contador(JsonVariantConst v, DefContador &c) {
    JsonObjectConst o;
    if (!objeto(v, o) || !revisar(o, claves(S_CONTADOR_OB, S_CONTADOR_OP))) return false;
    JsonVariantConst x;
    if (!cadena(o, "id", c.id) || !booleano_opcional(o, "primary", c.principal) ||
        !texto(o, "name", c.nombre)) {
      return false;
    }
    if (buscar(o, "name_one", x) && !texto(o, "name_one", c.nombre_uno)) return false;
    if (!texto(o, "table_label", c.etiqueta_mesa) || !cadena(o, "icon", c.icono) ||
        !cadena(o, "tone", c.tono) || !booleano_opcional(o, "per_opponent", c.por_rival) ||
        !entero(o, "start", c.inicio) || !enumerado(o, "gauge", S_MEDIDOR, c.medidor) ||
        !booleano_opcional(o, "rising_is_bad", c.subir_es_malo) ||
        !booleano_opcional(o, "attributable", c.atribuible)) {   // paso 68
      return false;
    }

    JsonObjectConst r;
    if (!bajar_objeto(o, "range", r, claves(S_RANGO))) return false;
    if (!entero(r, "min", c.minimo) || !entero(r, "max", c.maximo)) return false;
    subir();
    JsonObjectConst w;
    if (!bajar_objeto(o, "wheel", w, claves(S_RUEDA))) return false;
    if (!entero(w, "step", c.paso_rueda)) return false;
    subir();

    if (buscar(o, "lethal", x)) {
      JsonObjectConst l;
      if (!bajar_objeto(o, "lethal", l, claves(S_LETAL))) return false;
      if (!enumerado(l, "when", S_CUANDO_LETAL, c.letal) || !entero(l, "value", c.umbral)) {
        return false;
      }
      subir();
    }

    // La meta (paso 49): la misma forma que "lethal".
    if (buscar(o, "winning", x)) {
      JsonObjectConst g;
      if (!bajar_objeto(o, "winning", g, claves(S_LETAL))) return false;
      if (!enumerado(g, "when", S_CUANDO_LETAL, c.gana) || !entero(g, "value", c.meta)) {
        return false;
      }
      subir();
    }

    if (buscar(o, "effects", x)) {
      bajar("effects");
      if (!x.is<JsonArrayConst>()) return fallo(MotivoForma::Lista);
      const JsonArrayConst efectos = x.as<JsonArrayConst>();
      if (efectos.size() > 1) return fallo(MotivoForma::Cuantos);
      for (JsonVariantConst e : efectos) {
        const size_t antes = ruta_.largo();
        ruta_.indice(0);
        JsonObjectConst eo;
        if (!objeto(e, eo) || !revisar(eo, claves(S_EFECTO))) return false;
        if (!enumerado(eo, "on_add", S_TIPO_EFECTO, c.efecto.tipo) ||
            !cadena(eo, "counter", c.efecto.contador)) {
          return false;
        }
        ruta_.volver(antes);
      }
      subir();
    }

    if (buscar(o, "setting", x)) {
      bajar("setting");
      JsonObjectConst s;
      JsonVariantConst tipo;
      // Primero que sea un objeto con "type" y que el tipo sea uno conocido; luego, las
      // claves de ese tipo.
      if (!x.is<JsonObjectConst>()) return fallo(MotivoForma::Objeto);
      s = x.as<JsonObjectConst>();
      if (!buscar(s, "type", tipo)) return fallo_en(MotivoForma::Falta, "type");
      if (!enumerado(s, "type", S_TIPO_AJUSTE, c.ajuste.tipo)) return false;
      if (c.ajuste.tipo == TipoAjuste::Inicio) {
        if (!revisar(s, claves(S_AJUSTE_INICIO)) || !entero(s, "min", c.ajuste.minimo) ||
            !entero(s, "max", c.ajuste.maximo) || !entero(s, "step", c.ajuste.paso) ||
            !entero(s, "default", c.ajuste.de_serie)) {
          return false;
        }
      } else {
        bool de_serie = false;
        if (!revisar(s, claves(S_AJUSTE_ACTIVABLE)) || !booleano(s, "default", de_serie)) {
          return false;
        }
        // Como lo generado: rango 0..0 y paso 1 (los de serie de AjusteContador).
        c.ajuste.de_serie = de_serie ? 1 : 0;
      }
      subir();
    }
    return true;
  }

  // "presets": { "<id>": { "name": "…", "players": n, "<contador>": valor… }… }, en su orden.
  // Desde el paso 70.1, también "<marcador>": valor (la forma no los distingue: un id es un id).
  // "name" (paso 65, formato 4) es obligatorio: es lo que sale en FORMATO › MODO.
  bool presets(JsonVariantConst v) {
    DefinicionJuego &d = out_.def;
    if (!v.is<JsonObjectConst>()) return fallo(MotivoForma::Objeto);
    const JsonObjectConst o = v.as<JsonObjectConst>();
    if (o.size() > PRESETS_MAX) return fallo(MotivoForma::Cuantos);
    for (JsonPairConst par : o) {
      PresetJuego &p = d.presets[d.n_presets];
      const size_t antes = ruta_.largo();
      ruta_.clave(par.key().c_str(), par.key().size());
      if (!caracteres_validos(par.key())) return fallo(MotivoForma::Caracter);
      p.id = guardar(par.key());
      if (p.id == nullptr) return fallo(MotivoForma::Tamano);
      JsonObjectConst po;
      if (!objeto(par.value(), po)) return false;
      JsonVariantConst x;
      if (!buscar(po, "players", x)) return fallo_en(MotivoForma::Falta, "players");
      if (!buscar(po, "name", x)) return fallo_en(MotivoForma::Falta, "name");
      for (JsonPairConst valor : po) {
        if (clave_es(valor.key(), "players") || clave_es(valor.key(), "name")) continue;
        const char *k = valor.key().c_str();
        const size_t kn = valor.key().size();
        if (!valor.value().is<bool>() && !valor.value().is<int>()) {
          return fallo_en(MotivoForma::Valor, k, kn);
        }
        if (!caracteres_validos(valor.key())) return fallo_en(MotivoForma::Caracter, k, kn);
        // Uno por contador y, desde el paso 70.1, por marcador (PRESET_VALORES_MAX).
        if (p.n_valores == PRESET_VALORES_MAX) return fallo(MotivoForma::Cuantos);
        ValorPreset &vp = p.valores[p.n_valores++];
        vp.contador = guardar(valor.key());
        if (vp.contador == nullptr) return fallo(MotivoForma::Tamano);
        vp.valor = valor.value().is<bool>() ? (valor.value().as<bool>() ? 1 : 0)
                                            : valor.value().as<int>();
      }
      if (!entero(po, "players", p.jugadores) || !texto(po, "name", p.nombre)) return false;
      ruta_.volver(antes);
      d.n_presets++;
    }
    return true;
  }

  // Un marcador (paso 70): como "setting", primero que sea un objeto con un "type" conocido y
  // luego las claves de ese tipo; después, sus valores en el orden de las claves.
  bool marcador(JsonVariantConst v, DefMarcador &m) {
    if (!v.is<JsonObjectConst>()) return fallo(MotivoForma::Objeto);
    const JsonObjectConst o = v.as<JsonObjectConst>();
    JsonVariantConst x;
    if (!buscar(o, "type", x)) return fallo_en(MotivoForma::Falta, "type");
    if (!enumerado(o, "type", S_TIPO_MARCADOR, m.tipo)) return false;
    switch (m.tipo) {
      case TipoMarcador::Marca:
        if (!revisar(o, claves(S_MARCA_OB, S_MARCA_OP))) return false;
        break;
      case TipoMarcador::Estado:
        if (!revisar(o, claves(S_ESTADO_OB, S_MARCADOR_OP))) return false;
        break;
      case TipoMarcador::SiNo:
        if (!revisar(o, claves(S_SINO_OB, S_MARCADOR_OP))) return false;
        break;
    }
    if (!cadena(o, "id", m.id) || !texto(o, "name", m.nombre)) return false;
    if (m.tipo != TipoMarcador::Estado &&
        (!cadena(o, "icon", m.icono) || !cadena(o, "tone", m.tono))) {
      return false;
    }
    if (m.tipo == TipoMarcador::Estado) {
      buscar(o, "values", x);
      bajar("values");
      if (!x.is<JsonArrayConst>()) return fallo(MotivoForma::Lista);
      const JsonArrayConst vs = x.as<JsonArrayConst>();
      if (vs.size() < 1 || vs.size() > MARCADOR_VALORES_MAX) return fallo(MotivoForma::Cuantos);
      for (JsonVariantConst e : vs) {
        const size_t antes = ruta_.largo();
        ruta_.indice(static_cast<size_t>(m.n_valores));
        JsonObjectConst vo;
        ValorMarcador &vm = m.valores[m.n_valores];
        if (!objeto(e, vo) || !revisar(vo, claves(S_VALOR_MARCADOR)) ||
            !texto(vo, "name", vm.nombre) || !cadena(vo, "icon", vm.icono) ||
            !cadena(vo, "tone", vm.tono)) {
          return false;
        }
        ruta_.volver(antes);
        m.n_valores++;
      }
      subir();
    }
    if (m.tipo == TipoMarcador::Marca && buscar(o, "adds", x)) {
      JsonObjectConst a;
      if (!bajar_objeto(o, "adds", a, claves(S_SUMA))) return false;
      if (!cadena(a, "counter", m.suma.contador) || !entero(a, "value", m.suma.valor)) {
        return false;
      }
      subir();
    }
    // Su ajuste (paso 70.1): como el "setting" de un contador, pero solo "toggle".
    if (buscar(o, "setting", x)) {
      bajar("setting");
      if (!x.is<JsonObjectConst>()) return fallo(MotivoForma::Objeto);
      const JsonObjectConst s = x.as<JsonObjectConst>();
      JsonVariantConst tipo;
      if (!buscar(s, "type", tipo)) return fallo_en(MotivoForma::Falta, "type");
      if (!enumerado(s, "type", S_TIPO_AJUSTE_MARCADOR, m.ajuste.tipo)) return false;
      bool de_serie = false;
      if (!revisar(s, claves(S_AJUSTE_ACTIVABLE)) || !booleano(s, "default", de_serie)) {
        return false;
      }
      m.ajuste.de_serie = de_serie ? 1 : 0;
      subir();
    }
    return true;
  }

  // "order" (paso 70.1): una lista de ids, cada uno resuelto a su contador o su marcador (los
  // dos ya leídos). Un id que no es de nadie queda con índice -1, y que estén todos una sola
  // vez y el principal el primero lo dice juego_validar (ReglaJuego::OrdenIds): la forma solo
  // mira que sea una lista de cadenas.
  bool orden(JsonVariantConst v) {
    DefinicionJuego &d = out_.def;
    if (!v.is<JsonArrayConst>()) return fallo(MotivoForma::Lista);
    const JsonArrayConst lista = v.as<JsonArrayConst>();
    if (lista.size() < 1 || lista.size() > JUEGO_ORDEN_MAX) return fallo(MotivoForma::Cuantos);
    for (JsonVariantConst e : lista) {
      const size_t antes = ruta_.largo();
      ruta_.indice(static_cast<size_t>(d.n_orden));
      if (!e.is<JsonString>()) return fallo(MotivoForma::Cadena);
      const JsonString s = e.as<JsonString>();
      if (!caracteres_validos(s)) return fallo(MotivoForma::Caracter);
      ElementoJuego &el = d.orden[d.n_orden++];
      el = {TipoElemento::Contador, -1};
      for (int c = 0; c < d.n_contadores && el.indice < 0; c++) {
        if (clave_es(s, d.contadores[c].id)) el = {TipoElemento::Contador, c};
      }
      for (int m = 0; m < d.n_marcadores && el.indice < 0; m++) {
        if (clave_es(s, d.marcadores[m].id)) el = {TipoElemento::Marcador, m};
      }
      ruta_.volver(antes);
    }
    return true;
  }

  JuegoCargado &out_;
  ErrorForma error_;
  Ruta ruta_;
  size_t pila_[8] = {};   // el largo de la ruta antes de cada bajar() (llega a 4 niveles)
  int nivel_ = 0;
};

// --- La huella ------------------------------------------------------------------------

// El CRC32 del JSON canónico de un documento, el de canonico() de enviar_juego.py:
// json.dumps(datos, sort_keys=True, separators=(",", ":"), ensure_ascii=False) en UTF-8.
// Se va sumando al CRC trozo a trozo, sin escribir el JSON canónico entero.
class Huella {
public:
  uint32_t crc() const { return crc_; }

  void valor(JsonVariantConst v) {
    if (v.is<JsonObjectConst>()) {
      objeto(v.as<JsonObjectConst>());
    } else if (v.is<JsonArrayConst>()) {
      sumar("[", 1);
      bool primero = true;
      for (JsonVariantConst e : v.as<JsonArrayConst>()) {
        if (!primero) sumar(",", 1);
        primero = false;
        valor(e);
      }
      sumar("]", 1);
    } else if (v.is<JsonString>()) {
      cadena(v.as<JsonString>());
    } else if (v.is<bool>()) {
      if (v.as<bool>()) {
        sumar("true", 4);
      } else {
        sumar("false", 5);
      }
    } else if (v.is<int>()) {
      // Con la forma ya mirada, todos los números son enteros que caben en un int.
      char t[16];
      const int n = snprintf(t, sizeof t, "%d", v.as<int>());
      if (n > 0) sumar(t, static_cast<size_t>(n));
    } else {
      sumar("null", 4);
    }
  }

private:
  void sumar(const char *t, size_t n) { crc_ = crc32_sumar(crc_, t, n); }

  // Antes, por bytes (sin signo; con UTF-8 es el mismo orden que el de los puntos de
  // código, el de sort_keys de Python); a igualdad, la más corta.
  static bool menor(JsonString a, JsonString b) {
    const size_t n = a.size() < b.size() ? a.size() : b.size();
    const int c = memcmp(a.c_str(), b.c_str(), n);
    return c != 0 ? c < 0 : a.size() < b.size();
  }

  // Las claves en orden, sin ordenarlas en un búfer: cada vez, la menor de las que van
  // detrás de la anterior (las claves no se repiten: lo ha mirado contar_repetidas()).
  // Son pocas (16 como mucho en un contador): da igual que sea cuadrático.
  void objeto(JsonObjectConst o) {
    sumar("{", 1);
    JsonString anterior;
    for (size_t i = 0; i < o.size(); i++) {
      bool hay = false;
      JsonPairConst elegido = *o.begin();
      for (JsonPairConst par : o) {
        if (i > 0 && !menor(anterior, par.key())) continue;
        if (!hay || menor(par.key(), elegido.key())) {
          elegido = par;
          hay = true;
        }
      }
      if (i > 0) sumar(",", 1);
      cadena(elegido.key());
      sumar(":", 1);
      valor(elegido.value());
      anterior = elegido.key();
    }
    sumar("}", 1);
  }

  // Entre comillas y con los escapes de json.dumps(ensure_ascii=False): \" \\ \n \r \t
  // \b \f y \u00XX (en minúsculas) para el resto de caracteres de control; lo demás tal
  // cual, en UTF-8.
  void cadena(JsonString s) {
    sumar("\"", 1);
    const char *p = s.c_str();
    size_t tramo = 0;   // bytes seguidos sin escapar, que se suman de una vez
    for (size_t i = 0; i < s.size(); i++) {
      const unsigned char c = static_cast<unsigned char>(p[i]);
      char escape[8];
      size_t n = 0;
      switch (c) {
        case '"': n = 2, escape[0] = '\\', escape[1] = '"'; break;
        case '\\': n = 2, escape[0] = '\\', escape[1] = '\\'; break;
        case '\n': n = 2, escape[0] = '\\', escape[1] = 'n'; break;
        case '\r': n = 2, escape[0] = '\\', escape[1] = 'r'; break;
        case '\t': n = 2, escape[0] = '\\', escape[1] = 't'; break;
        case '\b': n = 2, escape[0] = '\\', escape[1] = 'b'; break;
        case '\f': n = 2, escape[0] = '\\', escape[1] = 'f'; break;
        default:
          if (c < 0x20) n = static_cast<size_t>(snprintf(escape, sizeof escape, "\\u%04x", c));
      }
      if (n == 0) {
        tramo++;
        continue;
      }
      sumar(p + i - tramo, tramo);
      tramo = 0;
      sumar(escape, n);
    }
    sumar(p + s.size() - tramo, tramo);
    sumar("\"", 1);
  }

  uint32_t crc_ = 0;
};

// Lee el JSON de un búfer con su largo (sin buscar el '\0').
struct LectorBufer {
  const char *p;
  size_t n;
  size_t i = 0;

  int read() { return i < n ? static_cast<unsigned char>(p[i++]) : -1; }
  size_t readBytes(char *destino, size_t cuantos) {
    size_t k = 0;
    while (k < cuantos && i < n) destino[k++] = p[i++];
    return k;
  }
};

}  // namespace

ErrorForma juego_leer_json(const char *json, size_t n, JuegoCargado &out) {
  out.def = DefinicionJuego{};
  out.usados = 0;
  Ruta raiz;
  if (json == nullptr || n == 0 || n > static_cast<size_t>(JUEGO_JSON_MAX)) {
    return error(MotivoForma::Tamano, raiz);
  }

  // 1. Léxica.
  Recuento recuento;
  const MotivoForma lexico = repasar_lexico(json, n, recuento);
  if (lexico != MotivoForma::Ninguno) return error(lexico, raiz);

  // 2. ArduinoJson, y las claves repetidas.
  JsonDocument doc;
  LectorBufer lector{json, n};
  const DeserializationError e = deserializeJson(doc, lector);
  if (e == DeserializationError::NoMemory) return error(MotivoForma::Memoria, raiz);
  if (e) return error(MotivoForma::Sintaxis, raiz);
  if (doc.overflowed()) return error(MotivoForma::Memoria, raiz);
  Ruta ruta;
  int k = 0;
  if (!contar_repetidas(doc.as<JsonVariantConst>(), recuento, k, ruta)) {
    return error(MotivoForma::Repetida, ruta);
  }

  // 3. La forma.
  Lectura lectura(out);
  if (!lectura.juego(doc.as<JsonVariantConst>())) return lectura.error_forma();

  Huella h;
  h.valor(doc.as<JsonVariantConst>());
  out.def.huella = h.crc();
  return ErrorForma{};
}

const char *forma_motivo_texto(MotivoForma m) {
  switch (m) {
    case MotivoForma::Ninguno: return "vale";
    case MotivoForma::Tamano: return "vacio o demasiado grande";
    case MotivoForma::Sintaxis: return "no es JSON valido";
    case MotivoForma::Memoria: return "sin memoria para leerlo";
    case MotivoForma::Objeto: return "tiene que ser un objeto";
    case MotivoForma::Lista: return "tiene que ser una lista";
    case MotivoForma::Cuantos: return "demasiados elementos (o ninguno)";
    case MotivoForma::Falta: return "falta la clave";
    case MotivoForma::Desconocida: return "clave desconocida";
    case MotivoForma::Repetida: return "clave repetida";
    case MotivoForma::Entero: return "tiene que ser un entero";
    case MotivoForma::Cadena: return "tiene que ser una cadena";
    case MotivoForma::Booleano: return "tiene que ser true o false";
    case MotivoForma::Valor: return "tiene que ser un entero o true/false";
    case MotivoForma::Enum: return "no es uno de los nombres conocidos";
    case MotivoForma::Caracter: return "caracter no permitido";
  }
  return "?";
}
