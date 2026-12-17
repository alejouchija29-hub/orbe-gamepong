// protocolo.cpp — El protocolo del USB: JSON-RPC 2.0 por líneas, sin Arduino.

#include "protocolo.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "crc32.h"
#include "json.h"
#include "partida.h"
#include "scrolls_campos.h"
#include "tirada.h"
#include "version.h"

int protocolo_codigo(FalloOrbe f) { return -32000 - static_cast<int>(f); }

const char *protocolo_mensaje(FalloOrbe f) {
  switch (f) {
    case FalloOrbe::Ninguno: return "";
    case FalloOrbe::Ocupada: return "Busy";
    case FalloOrbe::Crc: return "Crc";
    case FalloOrbe::NoVale: return "Invalid";
    case FalloOrbe::Llena: return "Full";
    case FalloOrbe::NoExiste: return "NotFound";
    case FalloOrbe::Flash: return "Flash";
    case FalloOrbe::Memoria: return "Memory";
    case FalloOrbe::Grande: return "TooBig";
    case FalloOrbe::Activa: return "Active";
    case FalloOrbe::Offset: return "Offset";
  }
  return "";
}

static const char *s_mensaje_rpc(int codigo) {
  switch (codigo) {
    case RPC_PARSE: return "Parse error";
    case RPC_INVALIDA: return "Invalid request";
    case RPC_METODO: return "Method not found";
    case RPC_PARAMS: return "Invalid params";
    default: return "Internal error";
  }
}

static const char *const S_METODOS[PROTOCOLO_METODOS] = {
    "orbe.version",   "games.list",   "games.send",    "games.chunk", "games.delete",
    "games.read",     "history.list", "history.read",  "history.forget", "battery.get",
    "names.get",      "names.set",    "colors.set",    "live.start",  "live.stop",
    "log.start",      "log.stop",     "scrolls.list",  "scrolls.send", "scrolls.chunk",
    "scrolls.delete",
};

const char *protocolo_metodo_nombre(Metodo m) {
  const int i = static_cast<int>(m);
  return i >= 0 && i < PROTOCOLO_METODOS ? S_METODOS[i] : "";
}

// El "reason" de un error de forma (MotivoForma de app/juego_json).
static const char *s_motivo_forma(MotivoForma m) {
  switch (m) {
    case MotivoForma::Ninguno: return "None";
    case MotivoForma::Tamano: return "Size";
    case MotivoForma::Sintaxis: return "Syntax";
    case MotivoForma::Memoria: return "Memory";
    case MotivoForma::Objeto: return "Object";
    case MotivoForma::Lista: return "List";
    case MotivoForma::Cuantos: return "Count";
    case MotivoForma::Falta: return "Missing";
    case MotivoForma::Desconocida: return "Unknown";
    case MotivoForma::Repetida: return "Duplicate";
    case MotivoForma::Entero: return "Integer";
    case MotivoForma::Cadena: return "String";
    case MotivoForma::Booleano: return "Boolean";
    case MotivoForma::Valor: return "Value";
    case MotivoForma::Enum: return "Enum";
    case MotivoForma::Caracter: return "Char";
  }
  return "?";
}

const char *protocolo_pantalla_nombre(PantallaDirecto p) {
  switch (p) {
    case PantallaDirecto::Partida: return "game";
    case PantallaDirecto::Pausa: return "pause";
    case PantallaDirecto::Menu: return "menu";
    case PantallaDirecto::Fin: return "end";
    case PantallaDirecto::Herramientas: return "tools";
  }
  return "game";
}

// --- LectorLineas ------------------------------------------------------------------------

bool LectorLineas::recibir(char c) {
  if (lista_) {
    n_ = 0;
    larga_ = false;
    lista_ = false;
    buf_[0] = '\0';
  }
  if (c == '\r') return false;
  if (c == '\n') {
    if (n_ == 0 && !larga_) return false;   // vacía: no cuenta
    if (larga_) n_ = 0;
    buf_[n_] = '\0';
    lista_ = true;
    return true;
  }
  if (larga_) return false;
  if (n_ >= PROTOCOLO_LINEA_MAX) {
    larga_ = true;
    return false;
  }
  buf_[n_++] = c;
  return false;
}

void LectorLineas::descartar() {
  n_ = 0;
  larga_ = false;
  lista_ = false;
  buf_[0] = '\0';
}

// --- Leer una petición -------------------------------------------------------------------

static bool s_u32(JsonObjectConst o, const char *clave, uint32_t min, uint32_t &v) {
  const JsonVariantConst x = o[clave];
  if (!x.is<long long>()) return false;
  const long long n = x.as<long long>();
  if (n < (long long)min || n > 0xFFFFFFFFLL) return false;
  v = (uint32_t)n;
  return true;
}

static bool s_hex8(const char *s, uint32_t &v) {
  if (s == nullptr || strlen(s) != 8) return false;
  uint32_t r = 0;
  for (int i = 0; i < 8; i++) {
    const char c = s[i];
    uint32_t d;
    if (c >= '0' && c <= '9') d = (uint32_t)(c - '0');
    else if (c >= 'a' && c <= 'f') d = (uint32_t)(c - 'a' + 10);
    else if (c >= 'A' && c <= 'F') d = (uint32_t)(c - 'A' + 10);
    else return false;
    r = (r << 4) | d;
  }
  v = r;
  return true;
}

static void s_error(Peticion &p, int codigo, const char *campo = nullptr) {
  p.tipo = TipoLinea::Error;
  p.codigo = codigo;
  p.campo = campo;
}

// Un id de [a-z0-9_] de hasta max caracteres en ps[clave], copiado en dest (de max + 1).
static bool s_id(JsonObjectConst ps, const char *clave, size_t max, char *dest) {
  const JsonVariantConst v = ps[clave];
  const char *s = v.is<const char *>() ? v.as<const char *>() : nullptr;
  if (s == nullptr || strlen(s) > max || !scroll_id_valido(s)) return false;
  memcpy(dest, s, strlen(s) + 1);
  return true;
}

// Los de scrolls.send (0.78.0), en el orden del esquema.
static bool s_parametros_scroll(JsonObjectConst ps, Peticion &p) {
  if (!s_id(ps, "game", JUEGO_ID_MAX, p.juego)) {
    s_error(p, RPC_PARAMS, "game");
    return false;
  }
  if (!s_id(ps, "id", SCROLL_ID_MAX, p.scroll)) {
    s_error(p, RPC_PARAMS, "id");
    return false;
  }
  const JsonVariantConst nv = ps["name"];
  const char *nombre = nv.is<const char *>() ? nv.as<const char *>() : nullptr;
  if (nombre == nullptr || !scroll_nombre_valido(nombre)) {
    s_error(p, RPC_PARAMS, "name");
    return false;
  }
  memcpy(p.cab.nombre, nombre, strlen(nombre) + 1);
  uint32_t v = 0;
  if (!s_u32(ps, "order", 0, v) || v > 255) {
    s_error(p, RPC_PARAMS, "order");
    return false;
  }
  p.cab.orden = (uint8_t)v;
  if (!s_u32(ps, "w", 0, v) || v != (uint32_t)SCROLL_ANCHO) {
    s_error(p, RPC_PARAMS, "w");
    return false;
  }
  if (!s_u32(ps, "h", 1, v) || v > (uint32_t)SCROLL_ALTO_MAX) {
    s_error(p, RPC_PARAMS, "h");
    return false;
  }
  p.cab.alto = (uint16_t)v;
  if (!s_u32(ps, "size", 1, p.bytes)) {
    s_error(p, RPC_PARAMS, "size");
    return false;
  }
  const JsonVariantConst crc = ps["crc"];
  if (!crc.is<const char *>() || !s_hex8(crc.as<const char *>(), p.crc)) {
    s_error(p, RPC_PARAMS, "crc");
    return false;
  }
  p.cab.crc = p.crc;
  // fields (0.83.0), opcional: los datos son de la versión 2 (scrolls_campos), con esos campos.
  if (!ps["fields"].isNull()) {
    if (!s_u32(ps, "fields", 1, v) || v > (uint32_t)SCROLL_CAMPOS_MAX) {
      s_error(p, RPC_PARAMS, "fields");
      return false;
    }
    p.campos = (uint8_t)v;
    p.cab.version = SCROLL_VERSION_CAMPOS;
  }
  return true;
}

// Los parámetros de cada método; false (y el error en p) si alguno no vale.
static bool s_parametros(JsonObjectConst ps, Peticion &p) {
  switch (p.metodo) {
    case Metodo::ScrollsLista:
      if (!s_id(ps, "game", JUEGO_ID_MAX, p.juego)) {
        s_error(p, RPC_PARAMS, "game");
        return false;
      }
      return true;
    case Metodo::ScrollsEnviar: return s_parametros_scroll(ps, p);
    case Metodo::ScrollsTrozo: {
      if (!s_u32(ps, "offset", 0, p.offset)) {
        s_error(p, RPC_PARAMS, "offset");
        return false;
      }
      // El base64 se decodifica aquí, en p.datos: lo que no es base64, o pasa de 256 bytes, no vale.
      const JsonVariantConst d = ps["data"];
      const JsonString t = d.is<JsonString>() ? d.as<JsonString>() : JsonString();
      const size_t n = d.is<JsonString>() ? base64_decodificar(t.c_str(), t.size(),
                                                               reinterpret_cast<uint8_t *>(p.datos),
                                                               PROTOCOLO_TROZO_MAX)
                                          : SCROLL_NO_VALE;
      if (n == SCROLL_NO_VALE || n == 0) {
        s_error(p, RPC_PARAMS, "data");
        return false;
      }
      p.n_datos = n;
      return true;
    }
    case Metodo::ScrollsBorrar:
      if (!s_id(ps, "game", JUEGO_ID_MAX, p.juego)) {
        s_error(p, RPC_PARAMS, "game");
        return false;
      }
      if (!s_id(ps, "id", SCROLL_ID_MAX, p.scroll)) {
        s_error(p, RPC_PARAMS, "id");
        return false;
      }
      return true;
    case Metodo::JuegosEnviar: {
      if (!s_u32(ps, "size", 1, p.bytes)) {
        s_error(p, RPC_PARAMS, "size");
        return false;
      }
      const JsonVariantConst crc = ps["crc"];
      if (!crc.is<const char *>() || !s_hex8(crc.as<const char *>(), p.crc)) {
        s_error(p, RPC_PARAMS, "crc");
        return false;
      }
      return true;
    }
    case Metodo::JuegosTrozo: {
      if (!s_u32(ps, "offset", 0, p.offset)) {
        s_error(p, RPC_PARAMS, "offset");
        return false;
      }
      const JsonVariantConst d = ps["data"];
      if (!d.is<JsonString>()) {
        s_error(p, RPC_PARAMS, "data");
        return false;
      }
      const JsonString s = d.as<JsonString>();
      if (s.size() == 0 || s.size() >= sizeof p.datos) {
        s_error(p, RPC_PARAMS, "data");
        return false;
      }
      memcpy(p.datos, s.c_str(), s.size());
      p.datos[s.size()] = '\0';
      p.n_datos = s.size();
      return true;
    }
    case Metodo::JuegosBorrar: {
      const JsonVariantConst id = ps["id"];
      const char *s = id.is<const char *>() ? id.as<const char *>() : nullptr;
      if (s == nullptr || strlen(s) > (size_t)JUEGO_ID_MAX || !juego_id_valido(s)) {
        s_error(p, RPC_PARAMS, "id");
        return false;
      }
      memcpy(p.juego, s, strlen(s) + 1);
      return true;
    }
    case Metodo::JuegosLeer: {
      const JsonVariantConst id = ps["id"];
      const char *s = id.is<const char *>() ? id.as<const char *>() : nullptr;
      if (s == nullptr || strlen(s) > (size_t)JUEGO_ID_MAX || !juego_id_valido(s)) {
        s_error(p, RPC_PARAMS, "id");
        return false;
      }
      memcpy(p.juego, s, strlen(s) + 1);
      // offset es opcional: sin él, desde el principio.
      if (!ps["offset"].isNull() && !s_u32(ps, "offset", 0, p.offset)) {
        s_error(p, RPC_PARAMS, "offset");
        return false;
      }
      return true;
    }
    case Metodo::HistorialLeer:
      if (!s_u32(ps, "n", 1, p.n)) {
        s_error(p, RPC_PARAMS, "n");
        return false;
      }
      if (!s_u32(ps, "offset", 0, p.offset)) {
        s_error(p, RPC_PARAMS, "offset");
        return false;
      }
      return true;
    case Metodo::HistorialOlvidar:
      if (!s_u32(ps, "n", 1, p.n)) {
        s_error(p, RPC_PARAMS, "n");
        return false;
      }
      return true;
    case Metodo::NombresPoner: {
      const JsonVariantConst j = ps["p"];
      if (!j.is<int>() || j.as<int>() < 0 || j.as<int>() >= NOMBRES_JUGADORES) {
        s_error(p, RPC_PARAMS, "p");
        return false;
      }
      p.jugador = j.as<int>();
      const JsonVariantConst nv = ps["name"];
      const char *s = nv.is<const char *>() ? nv.as<const char *>() : nullptr;
      if (s == nullptr || strlen(s) > (size_t)NOMBRE_LETRAS_MAX) {
        s_error(p, RPC_PARAMS, "name");
        return false;
      }
      nombre_copiar(p.nombre, s);
      if (!nombre_valido(p.nombre) || strcmp(p.nombre, s) != 0) {
        s_error(p, RPC_PARAMS, "name");
        return false;
      }
      return true;
    }
    case Metodo::ColoresPoner: {
      const JsonVariantConst j = ps["p"];
      if (!j.is<int>() || j.as<int>() < 0 || j.as<int>() >= NOMBRES_JUGADORES) {
        s_error(p, RPC_PARAMS, "p");
        return false;
      }
      p.jugador = j.as<int>();
      const JsonVariantConst c = ps["color"];
      if (!c.is<int>() || c.as<int>() < 0 || c.as<int>() >= CONFIG_COLORES) {
        s_error(p, RPC_PARAMS, "color");
        return false;
      }
      p.color = c.as<int>();
      return true;
    }
    default:
      return true;   // sin parámetros: los que lleve se ignoran
  }
}

void protocolo_leer(const char *linea, size_t n, bool larga, Peticion &p) {
  p = Peticion{};
  if (larga) {
    s_error(p, RPC_INVALIDA);
    return;
  }
  if (linea == nullptr || n == 0 || linea[0] != '{') return;   // no es del protocolo
  JsonDocument doc;
  if (deserializeJson(doc, linea, n) != DeserializationError::Ok) {
    s_error(p, RPC_PARSE);
    return;
  }
  if (!doc.is<JsonObjectConst>()) {
    s_error(p, RPC_INVALIDA);
    return;
  }
  const JsonObjectConst o = doc.as<JsonObjectConst>();
  // Sin id es una notificación: no se contesta (ni aunque esté mal).
  bool con_id = false;
  for (JsonPairConst kv : o) {
    if (strcmp(kv.key().c_str(), "id") == 0) con_id = true;
  }
  if (!con_id) return;
  const JsonVariantConst id = o["id"];
  if (id.is<long long>() && id.as<long long>() >= 0 && id.as<long long>() <= 0x7FFFFFFFLL) {
    p.id.tipo = IdPeticion::Tipo::Entero;
    p.id.entero = (uint32_t)id.as<long long>();
  } else if (id.is<const char *>() && strlen(id.as<const char *>()) < sizeof p.id.cadena) {
    p.id.tipo = IdPeticion::Tipo::Cadena;
    memcpy(p.id.cadena, id.as<const char *>(), strlen(id.as<const char *>()) + 1);
  } else {
    s_error(p, RPC_INVALIDA);   // con el id a null: no vale
    return;
  }
  const JsonVariantConst version = o["jsonrpc"];
  const JsonVariantConst metodo = o["method"];
  if (!version.is<const char *>() || strcmp(version.as<const char *>(), "2.0") != 0 ||
      !metodo.is<const char *>()) {
    s_error(p, RPC_INVALIDA);
    return;
  }
  int m = -1;
  for (int i = 0; i < PROTOCOLO_METODOS; i++) {
    if (strcmp(metodo.as<const char *>(), S_METODOS[i]) == 0) m = i;
  }
  if (m < 0) {
    s_error(p, RPC_METODO);
    return;
  }
  p.metodo = static_cast<Metodo>(m);
  const JsonVariantConst params = o["params"];
  if (!params.isNull() && !params.is<JsonObjectConst>()) {
    s_error(p, RPC_PARAMS, "params");
    return;
  }
  if (!s_parametros(params.as<JsonObjectConst>(), p)) return;
  p.tipo = TipoLinea::Peticion;
}

// --- EscritorJson ------------------------------------------------------------------------

EscritorJson::EscritorJson(char *buf, size_t tam) : buf_(buf), tam_(tam) { vaciar(); }

void EscritorJson::vaciar() {
  largo_ = 0;
  ok_ = buf_ != nullptr && tam_ > 0;
  if (ok_) buf_[0] = '\0';
}

void EscritorJson::poner(char c) {
  if (!ok_) return;
  if (largo_ + 1 >= tam_) {
    ok_ = false;
    return;
  }
  buf_[largo_++] = c;
  buf_[largo_] = '\0';
}

void EscritorJson::texto(const char *s) {
  for (size_t i = 0; s != nullptr && s[i] != '\0'; i++) poner(s[i]);
}

void EscritorJson::f(const char *fmt, ...) {
  if (!ok_) return;
  va_list a;
  va_start(a, fmt);
  const int n = vsnprintf(buf_ + largo_, tam_ - largo_, fmt, a);
  va_end(a);
  if (n < 0 || largo_ + static_cast<size_t>(n) + 1 >= tam_) {
    ok_ = false;
    return;
  }
  largo_ += static_cast<size_t>(n);
}

void EscritorJson::cadena_n(const char *s, size_t n) {
  static const char HEX[] = "0123456789abcdef";
  poner('"');
  for (size_t i = 0; s != nullptr && i < n; i++) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    if (c == '"' || c == '\\') {
      poner('\\');
      poner((char)c);
    } else if (c == '\n') {
      poner('\\');
      poner('n');
    } else if (c == '\r') {
      poner('\\');
      poner('r');
    } else if (c == '\t') {
      poner('\\');
      poner('t');
    } else if (c < 0x20) {
      texto("\\u00");
      poner(HEX[c >> 4]);
      poner(HEX[c & 0xF]);
    } else {
      poner((char)c);   // UTF-8 tal cual
    }
  }
  poner('"');
}

void EscritorJson::cadena(const char *s) { cadena_n(s, s != nullptr ? strlen(s) : 0); }

void EscritorJson::hex8(uint32_t v) { f("\"%08lx\"", (unsigned long)v); }

void EscritorJson::id(const IdPeticion &id) {
  switch (id.tipo) {
    case IdPeticion::Tipo::Nulo: texto("null"); break;
    case IdPeticion::Tipo::Entero: f("%lu", (unsigned long)id.entero); break;
    case IdPeticion::Tipo::Cadena: cadena(id.cadena); break;
  }
}

// --- ColaSalida --------------------------------------------------------------------------
// Cada línea va con su largo delante (2 bytes, de menor a mayor peso): así se sabe lo que
// mide la siguiente sin buscar su '\n'.

bool ColaSalida::poner(const char *linea, size_t n, size_t reserva) {
  if (linea == nullptr || n == 0 || n > 0xFFFF) return false;
  if (usados_ + 2 + n + reserva > PROTOCOLO_COLA_TAM) return false;
  size_t fin = (inicio_ + usados_) % PROTOCOLO_COLA_TAM;
  const uint8_t cab[2] = {(uint8_t)(n & 0xFF), (uint8_t)(n >> 8)};
  for (size_t i = 0; i < 2; i++) {
    buf_[fin] = cab[i];
    fin = (fin + 1) % PROTOCOLO_COLA_TAM;
  }
  for (size_t i = 0; i < n; i++) {
    buf_[fin] = (uint8_t)linea[i];
    fin = (fin + 1) % PROTOCOLO_COLA_TAM;
  }
  usados_ += 2 + n;
  return true;
}

size_t ColaSalida::siguiente(char *copia, size_t tam) const {
  if (usados_ < 2) return 0;
  const size_t n = (size_t)buf_[inicio_] | ((size_t)buf_[(inicio_ + 1) % PROTOCOLO_COLA_TAM] << 8);
  if (copia != nullptr) {
    size_t p = (inicio_ + 2) % PROTOCOLO_COLA_TAM;
    for (size_t i = 0; i < n && i < tam; i++) {
      copia[i] = (char)buf_[p];
      p = (p + 1) % PROTOCOLO_COLA_TAM;
    }
  }
  return n;
}

size_t ColaSalida::trozo(size_t desde, const uint8_t *&p) const {
  const size_t n = siguiente(nullptr, 0);
  if (desde >= n) return 0;
  const size_t i = (inicio_ + 2 + desde) % PROTOCOLO_COLA_TAM;
  p = buf_ + i;
  const size_t hasta_fin = PROTOCOLO_COLA_TAM - i;
  return n - desde < hasta_fin ? n - desde : hasta_fin;
}

void ColaSalida::quitar() {
  const size_t n = siguiente(nullptr, 0);
  if (n == 0) return;
  inicio_ = (inicio_ + 2 + n) % PROTOCOLO_COLA_TAM;
  usados_ -= 2 + n;
  if (usados_ == 0) inicio_ = 0;
}

// --- Fichas y foto -----------------------------------------------------------------------

// Paso 76: la ficha de un fichero que esta placa no entiende (de otro formato, o más nuevo): de su
// primera línea, solo lo que no cambia entre formatos (orbe, format, game, uid y hash). false si no
// hay una primera línea entera con eso (la rota no sale en la lista).
static bool s_ficha_ajena(const char *datos, size_t bytes, FichaPartida &f) {
  size_t fin = 0;
  while (fin < bytes && datos[fin] != '\n') fin++;
  if (fin == 0 || fin >= bytes) return false;
  JsonDocument filtro;
  filtro["orbe"] = true;
  filtro["format"] = true;
  filtro["game"] = true;
  filtro["uid"] = true;
  filtro["hash"] = true;
  JsonDocument doc;
  if (deserializeJson(doc, datos, fin, DeserializationOption::Filter(filtro)) !=
      DeserializationError::Ok) {
    return false;
  }
  const JsonVariantConst orbe = doc["orbe"];
  if (!orbe.is<const char *>() || strcmp(orbe.as<const char *>(), "history") != 0) return false;
  const JsonVariantConst formato = doc["format"];
  if (!formato.is<int>() || formato.as<int>() < 1 || formato.as<int>() == HISTORIAL_FORMATO) {
    return false;
  }
  const JsonVariantConst juego = doc["game"];
  if (!juego.is<const char *>() || !juego_id_valido(juego.as<const char *>()) ||
      strlen(juego.as<const char *>()) > (size_t)JUEGO_ID_MAX) {
    return false;
  }
  f.formato = formato.as<int>();
  snprintf(f.juego, sizeof f.juego, "%s", juego.as<const char *>());
  s_hex8(doc["uid"].as<const char *>(), f.uid);       // sin ellos, 0
  s_hex8(doc["hash"].as<const char *>(), f.huella);
  f.estado = EstadoFichero::SinAcabar;
  return true;
}

bool protocolo_ficha(uint32_t n, const char *datos, size_t bytes, Historial &lector,
                     FichaPartida &f) {
  f = FichaPartida{};
  f.n = n;
  f.bytes = (uint32_t)bytes;
  f.crc = crc32_sumar(0, datos, bytes);
  const LecturaHistorial l = historial_leer(datos, bytes, nullptr, lector);
  if (!l.cabecera) {
    lector.olvidar();
    return s_ficha_ajena(datos, bytes, f);
  }
  f.formato = HISTORIAL_FORMATO;
  const CabeceraHistorial &c = lector.cabecera();
  f.uid = c.uid;
  f.huella = c.huella;
  snprintf(f.juego, sizeof f.juego, "%s", c.juego);
  if (l.cierre) {
    f.estado = lector.cierre().estado == EstadoCierre::Acabada ? EstadoFichero::Acabada
                                                                : EstadoFichero::SinAcabar;
    f.dur_s = lector.cierre().dur_s;
    f.turnos = lector.cierre().turnos;
  } else {
    f.estado = EstadoFichero::SinAcabar;
    f.dur_s = l.ultimo_s;
    f.turnos = l.ultimo_turno;
  }
  lector.olvidar();
  return true;
}

// El "sel" (en el state y en su evento): {"p","c","o"} y, si el atacante se deduce del turno
// (directo 3, paso 68), "by":"turn". Sin abrir, sin su '{' (el evento ya lo lleva abierto).
static void s_sel(EscritorJson &w, const SelDirecto &s, bool abrir = true) {
  w.f("%s\"p\":%d,\"c\":%d,\"o\":", abrir ? "{" : "", s.jugador, s.contador);
  if (s.rival >= 0) w.f("%d", s.rival);
  else w.texto("null");
  if (s.rival >= 0 && s.por_turno) w.texto(",\"by\":\"turn\"");
  w.texto("}");
}

// Paso 71: los marcadores del "state", solo en un juego que los tiene (los demás, como antes):
// "markers", las definiciones en su orden (el "m" de los eventos), para pintarlos sin conocer el
// juego; "marks", cómo están ahora (una marca, su dueño o null; un estado, su valor o null; un
// sí/no, la lista de los que lo tienen); y, si el juego lo dice, "order", el orden común de
// contadores y marcadores (sus ids, como en el JSON del juego). Añadir: el directo no sube.
static void s_marcadores(EscritorJson &w, const FotoDirecto &f) {
  static const char *const tipos[] = {"holder", "state", "flag"};
  const Partida &p = *f.partida;
  const DefinicionJuego &def = p.definicion();
  const int jug = p.jugadores();
  const int n = def.n_marcadores < MARCADORES_MAX ? def.n_marcadores : MARCADORES_MAX;
  w.texto(",\"markers\":[");
  for (int m = 0; m < n; m++) {
    const DefMarcador &d = def.marcadores[m];
    w.texto(m > 0 ? ",{\"id\":" : "{\"id\":");
    w.cadena(d.id);
    w.f(",\"type\":\"%s\",\"name\":", tipos[static_cast<int>(d.tipo)]);
    w.cadena(d.nombre.t);
    if (d.tipo == TipoMarcador::Estado) {
      w.texto(",\"values\":[");
      for (int k = 0; k < d.n_valores; k++) {
        w.texto(k > 0 ? ",{\"name\":" : "{\"name\":");
        w.cadena(d.valores[k].nombre.t);
        w.texto(",\"icon\":");
        w.cadena(d.valores[k].icono);
        w.texto(",\"tone\":");
        w.cadena(d.valores[k].tono);
        w.texto("}");
      }
      w.texto("]");
    } else {
      w.texto(",\"icon\":");
      w.cadena(d.icono);
      w.texto(",\"tone\":");
      w.cadena(d.tono);
    }
    if (d.suma.contador != nullptr && d.suma.valor > 0) {
      w.texto(",\"adds\":{\"counter\":");
      w.cadena(d.suma.contador);
      w.f(",\"value\":%d}", d.suma.valor);
    }
    w.f(",\"enabled\":%s}", config_marcador_activo(def, p.config(), m) ? "true" : "false");
  }
  w.texto("],\"marks\":[");
  for (int m = 0; m < n; m++) {
    if (m > 0) w.texto(",");
    const bool sino = def.marcadores[m].tipo == TipoMarcador::SiNo;
    const int v = f.marcas != nullptr ? f.marcas->v[m] : (sino ? 0 : MARCADOR_NADIE);
    if (sino) {
      w.texto("[");
      bool primero = true;
      for (int j = 0; j < jug && j < JUGADORES_MAX; j++) {
        if (((v >> j) & 1) == 0) continue;
        w.f("%s%d", primero ? "" : ",", j);
        primero = false;
      }
      w.texto("]");
    } else if (v >= 0) {
      w.f("%d", v);
    } else {
      w.texto("null");
    }
  }
  w.texto("]");
  if (def.n_orden > 0) {
    w.texto(",\"order\":[");
    for (int k = 0; k < def.n_orden && k < JUEGO_ORDEN_MAX; k++) {
      const ElementoJuego &e = def.orden[k];
      const bool es_contador = e.tipo == TipoElemento::Contador;
      const int max = es_contador ? def.n_contadores : n;
      const char *id = e.indice >= 0 && e.indice < max
                           ? (es_contador ? def.contadores[e.indice].id : def.marcadores[e.indice].id)
                           : "";
      if (k > 0) w.texto(",");
      w.cadena(id);
    }
    w.texto("]");
  }
}

void protocolo_escribir_foto(EscritorJson &w, const FotoDirecto &f) {
  const Partida &p = *f.partida;
  const DefinicionJuego &def = p.definicion();
  const ConfigPartida &cfg = p.config();
  const int jug = p.jugadores();
  w.texto("{\"e\":\"state\",\"game\":");
  w.cadena(def.id);
  w.texto(",\"name\":");
  w.cadena(def.nombre.t);
  w.texto(",\"hash\":");
  w.hex8(def.huella);
  w.f(",\"turns\":%s,\"players\":%d,\"names\":[", cfg.turnos ? "true" : "false", jug);
  for (int j = 0; j < jug; j++) {
    if (j > 0) w.texto(",");
    w.cadena(cfg.nombres[j]);
  }
  w.texto("],\"colors\":[");
  for (int j = 0; j < jug; j++) w.f("%s%d", j > 0 ? "," : "", cfg.colores[j]);
  w.texto("],\"counters\":[");
  for (int k = 0; k < def.n_contadores; k++) {
    const DefContador &c = def.contadores[k];
    w.texto(k > 0 ? ",{\"id\":" : "{\"id\":");
    w.cadena(c.id);
    w.texto(",\"name\":");
    w.cadena(c.nombre.t);
    w.texto(",\"table_label\":");
    w.cadena(c.etiqueta_mesa.t);
    // Desde la 0.68.1: el icono y el tono, por su nombre (los de juegos/esquema.json, S_ICONOS y
    // S_TONOS de ui/aspecto_contador, los del catálogo del editor de la web), para que quien
    // escucha pinte el contador sin conocer el juego. Añadir no sube el directo.
    w.texto(",\"icon\":");
    w.cadena(c.icono);
    w.texto(",\"tone\":");
    w.cadena(c.tono);
    w.f(",\"enabled\":%s,\"per_opponent\":%s,\"attributable\":%s}",
        p.contador_activo(k) ? "true" : "false", c.por_rival ? "true" : "false",
        c.atribuible ? "true" : "false");
  }
  w.texto("],\"values\":[");
  for (int j = 0; j < jug; j++) {
    w.texto(j > 0 ? ",[" : "[");
    for (int k = 0; k < def.n_contadores; k++) {
      if (k > 0) w.texto(",");
      const bool activo = p.contador_activo(k);
      if (def.contadores[k].por_rival) {
        w.texto("[");
        for (int r = 0; r < jug; r++) {
          const int v = activo && r != j ? p.valor(j, Contador{k, r}) : 0;
          w.f("%s%d", r > 0 ? "," : "", v);
        }
        w.texto("]");
      } else {
        w.f("%d", activo ? p.valor(j, Contador{k, -1}) : 0);
      }
    }
    w.texto("]");
  }
  w.texto("],\"out\":[");
  bool primero = true;
  for (int j = 0; j < jug; j++) {
    if (!p.jugador(j).ha_perdido()) continue;
    w.f("%s%d", primero ? "" : ",", j);
    primero = false;
  }
  // El turno, con el segundo en que empezó (directo 2): lo que lleva es t menos ese.
  w.texto("],\"turn\":");
  if (f.turnos.juega == TURNOS_NINGUNO) {
    w.texto("null");
  } else {
    const uint32_t inicio = f.turnos.partida_s > f.turnos.turno_s ? f.turnos.partida_s - f.turnos.turno_s : 0;
    w.f("{\"p\":%d,\"n\":%d,\"t\":%lu}", f.turnos.juega, f.turnos.numero, (unsigned long)inicio);
  }
  // El fin, como el evento "end" (sin t ni n); null si no se está en él.
  w.texto(",\"end\":");
  switch (f.fin.estado) {
    case EstadoPartida::Gana:
      w.f("{\"result\":\"win\",\"p\":%d,\"cause\":\"%s\"}", f.fin.ganador,
          f.fin.causa == CausaFin::Meta ? "goal" : "last_standing");
      break;
    case EstadoPartida::Empate:
      w.f("{\"result\":\"draw\",\"cause\":\"%s\"}", f.fin.causa == CausaFin::Meta ? "goal" : "last_standing");
      break;
    case EstadoPartida::Pierde:   // paso 85.3: la partida de uno; el que pierde es el 0
      w.f("{\"result\":\"loss\",\"p\":0,\"cause\":\"%s\"}", f.fin.causa == CausaFin::Meta ? "goal" : "last_standing");
      break;
    case EstadoPartida::EnCurso: w.texto("null"); break;
  }
  w.f(",\"t\":%lu", (unsigned long)f.partida_s);
  w.f(",\"screen\":\"%s\",\"sel\":", protocolo_pantalla_nombre(f.pantalla));
  s_sel(w, f.sel);
  if (def.n_marcadores > 0) s_marcadores(w, f);
  w.texto("}");
}

// --- Protocolo ---------------------------------------------------------------------------

void Protocolo::recibir(char c, uint32_t ahora) {
  if (lector_.recibir(c)) atender_linea(lector_.linea(), lector_.largo(), lector_.larga(), ahora);
}

void Protocolo::atender(uint32_t ahora) {
  if (recepcion_.atender(ahora).paso == PasoRecepcion::Tiempo) terminar_recepcion();
  if (listando_) siguiente_ficha();
  enviar_logs();
  // Un evento no cupo: en cuanto se vacíe la cola, la foto entera (con la cola vacía cabe siempre:
  // PROTOCOLO_EVENTO_MAX). Hasta la 0.68.0 pedía 2 × PROTOCOLO_RESERVA libres, más que la cola
  // entera: no salía nunca y el directo se quedaba callado.
  if (perdido_ && directo_ && cola_.vacia()) evento_foto();
}

bool Protocolo::mandar(EscritorJson &w, bool evento) {
  if (!w.ok()) return false;
  w.texto("\n");
  if (!w.ok()) return false;
  return cola_.poner(w.datos(), w.largo(), evento ? PROTOCOLO_RESERVA : 0);
}

void Protocolo::resultado(const IdPeticion &id, const char *objeto) {
  EscritorJson w(linea_, sizeof linea_);
  w.texto("{\"jsonrpc\":\"2.0\",\"id\":");
  w.id(id);
  w.texto(",\"result\":");
  w.texto(objeto);
  w.texto("}");
  mandar(w);
}

void Protocolo::error(const IdPeticion &id, int codigo, const char *mensaje, const char *data) {
  EscritorJson w(linea_, sizeof linea_);
  w.texto("{\"jsonrpc\":\"2.0\",\"id\":");
  w.id(id);
  w.f(",\"error\":{\"code\":%d,\"message\":", codigo);
  w.cadena(mensaje);
  if (data != nullptr) {
    w.texto(",\"data\":");
    w.texto(data);
  }
  w.texto("}}");
  mandar(w);
}

void Protocolo::error_orbe(const IdPeticion &id, FalloOrbe f, const char *data) {
  error(id, protocolo_codigo(f), protocolo_mensaje(f), data);
}

void Protocolo::atender_linea(const char *linea, size_t n, bool larga, uint32_t ahora) {
  Peticion &p = peticion_;
  protocolo_leer(linea, n, larga, p);
  if (p.tipo == TipoLinea::Ignorar) return;
  // Un juego o un scroll a medias solo admite sus trozos: cualquier otra petición lo abandona.
  const Metodo trozo = recibiendo_scroll_ ? Metodo::ScrollsTrozo : Metodo::JuegosTrozo;
  if (recepcion_.activa() && !(p.tipo == TipoLinea::Peticion && p.metodo == trozo)) {
    terminar_recepcion();
  }
  if (listando_) {
    error_orbe(p.id, FalloOrbe::Ocupada);
    return;
  }
  if (p.tipo == TipoLinea::Error) {
    char data[48];
    const char *d = nullptr;
    if (p.codigo == RPC_PARAMS && p.campo != nullptr) {
      snprintf(data, sizeof data, "{\"field\":\"%s\"}", p.campo);
      d = data;
    }
    error(p.id, p.codigo, s_mensaje_rpc(p.codigo), d);
    return;
  }
  responder(p, ahora);
}

void Protocolo::terminar_recepcion() {
  placa_.soltar_bufer(recepcion_.terminar());
  recibiendo_scroll_ = false;
}

void Protocolo::responder_juegos(const IdPeticion &id) {
  const CatalogoJuegos &c = placa_.catalogo();
  char obj[PROTOCOLO_SALIDA_MAX / 2];
  EscritorJson w(obj, sizeof obj);
  w.f("{\"max\":%d,\"active\":", JUEGOS_MAX);
  const char *activo = placa_.juego_activo();
  if (activo != nullptr && activo[0] != '\0') w.cadena(activo);
  else w.texto("null");
  w.f(",\"game_on\":%s,\"games\":[", placa_.partida_en_curso() ? "true" : "false");
  for (int i = 0; i < c.n; i++) {
    const EntradaCatalogo &e = c.entradas[i];
    w.texto(i > 0 ? ",{\"id\":" : "{\"id\":");
    w.cadena(e.id);
    w.f(",\"size\":%lu,\"hash\":", (unsigned long)e.bytes);
    w.hex8(e.huella);
    w.f(",\"valid\":%s", e.vale() ? "true" : "false");
    if (!e.vale()) {
      w.texto(",\"error\":");
      w.cadena(e.fallo);
    }
    w.texto(",\"name\":");
    if (e.nombre[0] != '\0') w.cadena(e.nombre);
    else w.texto("null");
    w.texto("}");
  }
  w.texto("]}");
  if (!w.ok()) {
    error(id, RPC_INTERNO, s_mensaje_rpc(RPC_INTERNO));
    return;
  }
  resultado(id, obj);
}

void Protocolo::empezar_juego(const Peticion &p, uint32_t ahora) {
  if (p.bytes > (uint32_t)JUEGO_JSON_MAX) {
    char data[24];
    snprintf(data, sizeof data, "{\"max\":%d}", (int)JUEGO_JSON_MAX);
    error_orbe(p.id, FalloOrbe::Grande, data);
    return;
  }
  char *b = placa_.pedir_bufer(p.bytes);
  if (b == nullptr || !recepcion_.empezar(b, p.bytes, p.crc, ahora)) {
    placa_.soltar_bufer(b);
    error_orbe(p.id, FalloOrbe::Memoria);
    return;
  }
  recibiendo_scroll_ = false;
  resultado(p.id, "{\"received\":0}");
}

void Protocolo::trozo_juego(const Peticion &p, uint32_t ahora) {
  const AccionRecepcion a = recepcion_.trozo(p.offset, p.datos, p.n_datos, ahora);
  char obj[160];
  switch (a.paso) {
    case PasoRecepcion::Confirmar:
      snprintf(obj, sizeof obj, "{\"received\":%u}", (unsigned)a.recibidos);
      resultado(p.id, obj);
      return;
    case PasoRecepcion::Crc:
      terminar_recepcion();
      error_orbe(p.id, FalloOrbe::Crc);
      return;
    case PasoRecepcion::Orden:
    case PasoRecepcion::Nada:
    case PasoRecepcion::Tiempo:
      terminar_recepcion();
      snprintf(obj, sizeof obj, "{\"received\":%u}", (unsigned)a.recibidos);
      error_orbe(p.id, FalloOrbe::Offset, obj);
      return;
    case PasoRecepcion::Completo: break;
  }
  EntradaCatalogo e;
  DetalleFallo detalle;
  Recepcion decision = Recepcion::Nuevo;
  const FalloOrbe f =
      placa_.guardar_juego(recepcion_.datos(), recepcion_.recibidos(), e, detalle, decision);
  terminar_recepcion();
  if (f != FalloOrbe::Ninguno) {
    error_orbe(p.id, f);
    return;
  }
  if (!e.vale()) {
    EscritorJson w(obj, sizeof obj);
    if (!detalle.forma.vale()) {
      w.texto("{\"shape\":");
      w.cadena(detalle.forma.ruta);
      w.f(",\"reason\":\"%s\"}", s_motivo_forma(detalle.forma.motivo));
    } else {
      w.texto("{\"rule\":");
      w.cadena(e.fallo);
      // "marker" (paso 70): el marcador que falla, como counter y preset (-1 si no va con uno).
      w.f(",\"counter\":%d,\"preset\":%d,\"marker\":%d", detalle.contador, detalle.preset,
          detalle.marcador);
      // Paso 76: con Formato, el que pide el juego y el que lee la placa.
      if (detalle.formato > 0) w.f(",\"format\":%d,\"supported\":%d", detalle.formato, juego_formato_actual());
      w.texto("}");
    }
    error_orbe(p.id, FalloOrbe::NoVale, w.ok() ? obj : nullptr);
    return;
  }
  if (decision == Recepcion::Lleno) {
    error_orbe(p.id, FalloOrbe::Llena);
    return;
  }
  const char *que = decision == Recepcion::Nuevo       ? "new"
                    : decision == Recepcion::Sustituye ? "replaced"
                                                       : "same";
  EscritorJson w(obj, sizeof obj);
  w.f("{\"result\":\"%s\",\"id\":", que);
  w.cadena(e.id);
  w.texto(",\"hash\":");
  w.hex8(e.huella);
  w.texto("}");
  resultado(p.id, obj);
  placa_.juego_recibido(e, decision);
}

// --- Los scrolls (0.78.0) ----------------------------------------------------------------

// scrolls.list: la lista entera, en una línea (16 scrolls son unos 1,7 KB).
void Protocolo::responder_scrolls(const Peticion &p) {
  if (catalogo_buscar(placa_.catalogo(), p.juego) < 0) {
    error_orbe(p.id, FalloOrbe::NoExiste);
    return;
  }
  const FalloOrbe f = placa_.scrolls(p.juego, scrolls_);
  if (f != FalloOrbe::Ninguno) {
    error_orbe(p.id, f);
    return;
  }
  scrolls_ordenar(scrolls_);
  EscritorJson w(linea_, sizeof linea_);
  w.texto("{\"jsonrpc\":\"2.0\",\"id\":");
  w.id(p.id);
  w.f(",\"result\":{\"max\":%d,\"bytes_max\":%d,\"used\":%lu,\"scrolls\":[", SCROLLS_MAX,
      SCROLLS_JUEGO_BYTES_MAX, (unsigned long)scrolls_ocupan(scrolls_));
  for (int i = 0; i < scrolls_.n; i++) {
    const FichaScroll &s = scrolls_.s[i];
    w.texto(i > 0 ? ",{\"id\":" : "{\"id\":");
    w.cadena(s.id);
    if (s.vale) {
      w.texto(",\"name\":");
      w.cadena(s.cab.nombre);
      w.f(",\"order\":%u,\"h\":%u,\"size\":%lu,\"crc\":", (unsigned)s.cab.orden,
          (unsigned)s.cab.alto, (unsigned long)s.bytes);
      w.hex8(s.cab.crc);
      if (s.campos > 0) w.f(",\"fields\":%u", (unsigned)s.campos);
      w.texto(",\"valid\":true}");
    } else {
      w.f(",\"size\":%lu,\"valid\":false}", (unsigned long)s.fichero);
    }
  }
  w.texto("]}}");
  if (!mandar(w)) error(p.id, RPC_INTERNO, s_mensaje_rpc(RPC_INTERNO));
}

// scrolls.send: el juego, el tope, si cabe con lo que ya tiene el juego, y el búfer.
void Protocolo::empezar_scroll(const Peticion &p, uint32_t ahora) {
  if (catalogo_buscar(placa_.catalogo(), p.juego) < 0) {
    error_orbe(p.id, FalloOrbe::NoExiste);
    return;
  }
  // Con campos (0.83.0), la META y M van delante de la imagen: otro tope.
  const int max = p.campos > 0 ? SCROLL_V2_DATOS_MAX : SCROLL_DATOS_MAX;
  if (recepcion_admitir(p.bytes, max) == Admision::Grande) {
    char data[24];
    snprintf(data, sizeof data, "{\"max\":%d}", max);
    error_orbe(p.id, FalloOrbe::Grande, data);
    return;
  }
  const FalloOrbe f = placa_.scrolls(p.juego, scrolls_);
  if (f != FalloOrbe::Ninguno) {
    error_orbe(p.id, f);
    return;
  }
  if (scroll_decidir(scrolls_, p.scroll, p.cab, p.bytes) == DecisionScroll::Lleno) {
    error_orbe(p.id, FalloOrbe::Llena);
    return;
  }
  char *b = placa_.pedir_bufer(p.bytes);
  if (b == nullptr || !recepcion_.empezar(b, p.bytes, p.crc, ahora, max)) {
    placa_.soltar_bufer(b);
    error_orbe(p.id, FalloOrbe::Memoria);
    return;
  }
  recibiendo_scroll_ = true;
  memcpy(scroll_juego_, p.juego, sizeof scroll_juego_);
  memcpy(scroll_id_, p.scroll, sizeof scroll_id_);
  scroll_cab_ = p.cab;
  scroll_campos_ = p.campos;
  resultado(p.id, "{\"received\":0}");
}

// scrolls.chunk: como games.chunk; con el último, comprobar la imagen y guardarla.
void Protocolo::trozo_scroll(const Peticion &p, uint32_t ahora) {
  // Sin un scroll a medias (no hay recepción: un games.chunk ya la habría cortado), Offset.
  const AccionRecepcion a = recibiendo_scroll_
                                ? recepcion_.trozo(p.offset, p.datos, p.n_datos, ahora)
                                : AccionRecepcion{PasoRecepcion::Orden, 0};
  char obj[96];
  switch (a.paso) {
    case PasoRecepcion::Confirmar:
      snprintf(obj, sizeof obj, "{\"received\":%u}", (unsigned)a.recibidos);
      resultado(p.id, obj);
      return;
    case PasoRecepcion::Crc:
      terminar_recepcion();
      error_orbe(p.id, FalloOrbe::Crc);
      return;
    case PasoRecepcion::Orden:
    case PasoRecepcion::Nada:
    case PasoRecepcion::Tiempo:
      terminar_recepcion();
      snprintf(obj, sizeof obj, "{\"received\":%u}", (unsigned)a.recibidos);
      error_orbe(p.id, FalloOrbe::Offset, obj);
      return;
    case PasoRecepcion::Completo: break;
  }
  const uint8_t *datos = reinterpret_cast<const uint8_t *>(recepcion_.datos());
  const size_t n = recepcion_.recibidos();
  if (scroll_campos_ > 0 ? !campos_datos_validos(datos, n, scroll_cab_.alto, scroll_campos_)
                         : !scroll_datos_validos(datos, n, scroll_cab_.alto)) {
    terminar_recepcion();
    error_orbe(p.id, FalloOrbe::NoVale);
    return;
  }
  CabeceraScroll c = scroll_cab_;
  c.crc = recepcion_.crc();
  DecisionScroll decision = DecisionScroll::Lleno;
  const FalloOrbe f = placa_.guardar_scroll(scroll_juego_, scroll_id_, c, datos, n, decision);
  terminar_recepcion();
  if (f != FalloOrbe::Ninguno) {
    error_orbe(p.id, f);
    return;
  }
  if (decision == DecisionScroll::Lleno) {
    error_orbe(p.id, FalloOrbe::Llena);
    return;
  }
  const char *que = decision == DecisionScroll::Nuevo       ? "new"
                    : decision == DecisionScroll::Sustituye ? "replaced"
                                                            : "same";
  EscritorJson w(obj, sizeof obj);
  w.f("{\"result\":\"%s\",\"id\":", que);
  w.cadena(scroll_id_);
  w.texto("}");
  resultado(p.id, obj);
}

void Protocolo::empezar_partidas(const IdPeticion &id) {
  placa_.historial_al_dia();
  n_partidas_ = placa_.partidas(partidas_, PROTOCOLO_PARTIDAS_MAX);
  if (n_partidas_ < 0) n_partidas_ = 0;
  i_partida_ = 0;
  escritas_ = 0;
  id_lista_ = id;
  EscritorJson w(lista_, sizeof lista_);
  w.texto("{\"jsonrpc\":\"2.0\",\"id\":");
  w.id(id);
  w.f(",\"result\":{\"max\":%d,\"active\":", HISTORIAL_PARTIDAS_MAX);
  const uint32_t activa = placa_.partida_activa();
  if (activa != 0) w.f("%lu", (unsigned long)activa);
  else w.texto("null");
  w.texto(",\"games\":[");
  largo_lista_ = w.largo();
  listando_ = true;
}

void Protocolo::siguiente_ficha() {
  EscritorJson w(lista_ + largo_lista_, sizeof lista_ - largo_lista_);
  if (i_partida_ < n_partidas_) {
    FichaPartida f;
    if (placa_.ficha_partida(partidas_[i_partida_++], f)) {
      static const char *const ESTADOS[] = {"finished", "unfinished", "ongoing"};
      w.f("%s{\"n\":%lu,\"uid\":", escritas_ > 0 ? "," : "", (unsigned long)f.n);
      w.hex8(f.uid);
      w.texto(",\"game\":");
      w.cadena(f.juego);
      w.texto(",\"hash\":");
      w.hex8(f.huella);
      w.f(",\"size\":%lu,\"crc\":", (unsigned long)f.bytes);
      w.hex8(f.crc);
      w.f(",\"format\":%d", f.formato);
      w.f(",\"status\":\"%s\",\"dur\":%lu,\"turns\":%d,\"ago\":null}",
          ESTADOS[static_cast<int>(f.estado)], (unsigned long)f.dur_s, f.turnos);
      // Si no cabe (no debería: PROTOCOLO_SALIDA_MAX va sobrado), no sale.
      if (w.ok()) {
        largo_lista_ += w.largo();
        escritas_++;
      } else {
        lista_[largo_lista_] = '\0';
      }
    }
    return;
  }
  listando_ = false;
  w.texto("]}}\n");
  if (!w.ok()) {
    error(id_lista_, RPC_INTERNO, s_mensaje_rpc(RPC_INTERNO));
    return;
  }
  cola_.poner(lista_, largo_lista_ + w.largo());
}

void Protocolo::responder(const Peticion &p, uint32_t ahora) {
  char obj[256];
  switch (p.metodo) {
    case Metodo::Version: {
      // El modelo, como texto JSON ya escrito: solo letras, cifras, «-» y «.» (PLACA_MODELO).
      char modelo[64] = "";
      if (placa_.modelo() != nullptr) snprintf(modelo, sizeof modelo, ",\"board\":\"%s\"", placa_.modelo());
      snprintf(obj, sizeof obj,
               "{\"version\":\"%s\",\"protocol\":%s,\"format\":%s,\"history\":%s,\"live\":%s%s%s%s}",
               ORBE_VERSION, ORBE_PROTOCOLO, ORBE_FORMATO, ORBE_HISTORIAL, ORBE_DIRECTO, modelo,
               placa_.tiene_ble() ? ",\"ble\":true" : "",
               placa_.tiene_impresora() ? ",\"print\":true,\"fields\":true" : "");
      resultado(p.id, obj);
      return;
    }
    case Metodo::JuegosLista: responder_juegos(p.id); return;
    case Metodo::JuegosEnviar: empezar_juego(p, ahora); return;
    case Metodo::JuegosTrozo: trozo_juego(p, ahora); return;
    case Metodo::JuegosBorrar: {
      const FalloOrbe f = placa_.borrar_juego(p.juego);
      if (f != FalloOrbe::Ninguno) error_orbe(p.id, f);
      else resultado(p.id, "{}");
      return;
    }
    case Metodo::JuegosLeer: leer_juego(p); return;
    case Metodo::HistorialLista:
      empezar_partidas(p.id);
      return;
    case Metodo::HistorialLeer: {
      char datos[PROTOCOLO_TROZO_MAX];
      size_t leidos = 0;
      uint32_t total = 0;
      const FalloOrbe f = placa_.leer_partida(p.n, p.offset, datos, sizeof datos, leidos, total);
      if (f != FalloOrbe::Ninguno) {
        error_orbe(p.id, f);
        return;
      }
      char o[PROTOCOLO_TROZO_MAX * 2 + 96];
      EscritorJson w(o, sizeof o);
      w.f("{\"size\":%lu,\"data\":", (unsigned long)total);
      w.cadena_n(datos, leidos);
      w.f(",\"end\":%s}", p.offset + leidos >= total ? "true" : "false");
      if (!w.ok()) error(p.id, RPC_INTERNO, s_mensaje_rpc(RPC_INTERNO));
      else resultado(p.id, o);
      return;
    }
    case Metodo::HistorialOlvidar: {
      const FalloOrbe f = placa_.olvidar_partida(p.n);
      if (f != FalloOrbe::Ninguno) error_orbe(p.id, f);
      else resultado(p.id, "{}");
      return;
    }
    case Metodo::Bateria: {
      EstadoBateria e;
      uint32_t mv = 0;
      const bool hay = placa_.bateria(e, mv);
      const bool pct = hay && e.conocido && !e.usb;
      char porcentaje[8] = "null";
      if (pct) snprintf(porcentaje, sizeof porcentaje, "%u", (unsigned)e.porcentaje);
      snprintf(obj, sizeof obj,
               "{\"usb\":%s,\"percent\":%s,\"mv\":%lu,\"low\":%s,\"critical\":%s}",
               hay && e.usb ? "true" : "false", porcentaje, (unsigned long)mv,
               pct && e.baja ? "true" : "false", pct && e.critica ? "true" : "false");
      resultado(p.id, obj);
      return;
    }
    case Metodo::NombresLeer: {
      char config[NOMBRES_JUGADORES][NOMBRE_TAM] = {};
      NombresRecientes r;
      placa_.nombres(config, r);
      char o[256];
      EscritorJson w(o, sizeof o);
      w.texto("{\"names\":[");
      for (int j = 0; j < NOMBRES_JUGADORES; j++) {
        if (j > 0) w.texto(",");
        w.cadena(config[j]);
      }
      w.texto("],\"recent\":[");
      const int k = nombres_recientes_cuantos(r);
      for (int i = 0; i < k; i++) {
        if (i > 0) w.texto(",");
        w.cadena(r.n[i]);
      }
      w.texto("],\"colors\":[");
      uint8_t colores[NOMBRES_JUGADORES] = {};
      placa_.colores(colores);
      for (int j = 0; j < NOMBRES_JUGADORES; j++) {
        if (j > 0) w.texto(",");
        w.f("%d", (int)colores[j]);
      }
      w.texto("]}");
      resultado(p.id, o);
      return;
    }
    case Metodo::ColoresPoner:
      placa_.poner_color(p.jugador, p.color);
      resultado(p.id, "{}");
      return;
    case Metodo::NombresPoner: {
      bool vale = p.nombre[0] == '\0' || placa_.nombre_cabe(p.nombre);
      if (vale && p.nombre[0] != '\0') {
        char config[NOMBRES_JUGADORES][NOMBRE_TAM] = {};
        NombresRecientes r;
        placa_.nombres(config, r);
        for (int j = 0; j < NOMBRES_JUGADORES; j++) {
          if (j != p.jugador && strcmp(config[j], p.nombre) == 0) vale = false;
        }
      }
      if (!vale) {
        error(p.id, RPC_PARAMS, s_mensaje_rpc(RPC_PARAMS), "{\"field\":\"name\"}");
        return;
      }
      placa_.poner_nombre(p.jugador, p.nombre);
      resultado(p.id, "{}");
      return;
    }
    case Metodo::DirectoEmpezar: {
      FotoDirecto f;
      if (!placa_.foto(f) || f.partida == nullptr) {
        error_orbe(p.id, FalloOrbe::NoExiste);
        return;
      }
      EscritorJson w(linea_, sizeof linea_);
      w.texto("{\"jsonrpc\":\"2.0\",\"id\":");
      w.id(p.id);
      w.texto(",\"result\":");
      protocolo_escribir_foto(w, f);
      w.texto("}");
      if (!mandar(w)) {
        error(p.id, RPC_INTERNO, s_mensaje_rpc(RPC_INTERNO));
        return;
      }
      directo_ = true;
      perdido_ = false;
      return;
    }
    case Metodo::DirectoParar:
      directo_ = false;
      perdido_ = false;
      resultado(p.id, "{}");
      return;
    case Metodo::LogEmpezar:
      // Primero la respuesta (ya en la cola) y luego, desde la línea más vieja que queda, lo
      // guardado y lo nuevo (enviar_logs(), en atender()).
      resultado(p.id, "{}");
      logs_ = true;
      log_siguiente_ = log_primera();
      return;
    case Metodo::LogParar:
      logs_ = false;
      resultado(p.id, "{}");
      return;
    case Metodo::ScrollsLista: responder_scrolls(p); return;
    case Metodo::ScrollsEnviar: empezar_scroll(p, ahora); return;
    case Metodo::ScrollsTrozo: trozo_scroll(p, ahora); return;
    case Metodo::ScrollsBorrar: {
      const FalloOrbe f = catalogo_buscar(placa_.catalogo(), p.juego) < 0
                              ? FalloOrbe::NoExiste
                              : placa_.borrar_scroll(p.juego, p.scroll);
      if (f != FalloOrbe::Ninguno) error_orbe(p.id, f);
      else resultado(p.id, "{}");
      return;
    }
  }
}

// games.read (paso 76): como history.read, pero un trozo nunca parte un carácter UTF-8 (se
// acorta hasta su último carácter entero) y el offset es opcional.
void Protocolo::leer_juego(const Peticion &p) {
  char datos[PROTOCOLO_TROZO_MAX];
  size_t leidos = 0;
  uint32_t total = 0;
  const FalloOrbe f = placa_.leer_juego(p.juego, p.offset, datos, sizeof datos, leidos, total);
  if (f != FalloOrbe::Ninguno) {
    error_orbe(p.id, f);
    return;
  }
  if (p.offset + leidos < total) {   // no es el final: sin partir el último carácter
    size_t i = leidos;
    while (i > 0 && (static_cast<uint8_t>(datos[i - 1]) & 0xC0) == 0x80) i--;
    if (i > 0) {
      const uint8_t lider = static_cast<uint8_t>(datos[i - 1]);
      const size_t largo = lider >= 0xF0 ? 4 : lider >= 0xE0 ? 3 : lider >= 0xC0 ? 2 : 1;
      leidos = i - 1 + largo <= leidos ? leidos : i - 1;
    }
  }
  char o[PROTOCOLO_TROZO_MAX * 2 + 96];
  EscritorJson w(o, sizeof o);
  w.f("{\"size\":%lu,\"data\":", (unsigned long)total);
  w.cadena_n(datos, leidos);
  w.f(",\"end\":%s}", p.offset + leidos >= total ? "true" : "false");
  if (!w.ok()) error(p.id, RPC_INTERNO, s_mensaje_rpc(RPC_INTERNO));
  else resultado(p.id, o);
}

// --- Los logs ----------------------------------------------------------------------------

// Las líneas de log.h que aún no se han mandado, como log.event, mientras quepan en la cola sin
// quitar el sitio de las respuestas (la reserva). Lo que no cabe espera a la vuelta siguiente.
void Protocolo::enviar_logs() {
  if (!logs_) return;
  for (int i = 0; i < PROTOCOLO_LOGS_VUELTA; i++) {
    LineaLog l;
    if (!log_leer(log_siguiente_, l)) return;
    EscritorJson w(linea_, sizeof linea_);
    w.texto("{\"jsonrpc\":\"2.0\",\"method\":\"log.event\",\"params\":{\"area\":");
    w.cadena(l.area);
    w.f(",\"level\":\"%s\",\"text\":", log_nivel_nombre(l.nivel));
    w.cadena(l.texto);
    w.texto("}}\n");
    if (w.ok() && !cola_.poner(w.datos(), w.largo(), PROTOCOLO_RESERVA)) return;
    log_siguiente_ = l.num + 1;
  }
}

// --- Las notificaciones del directo ------------------------------------------------------

void Protocolo::empezar_notificacion(EscritorJson &w) {
  w.texto("{\"jsonrpc\":\"2.0\",\"method\":\"live.event\",\"params\":");
}

void Protocolo::notificar(EscritorJson &w) {
  w.texto("}");
  if (!mandar(w, true)) perdido_ = true;
}

void Protocolo::evento(const Evento &e) {
  if (!directo_ || perdido_) return;
  char ev[HISTORIAL_LINEA_MAX];
  const size_t n = historial_linea_evento(e, ev, sizeof ev);
  if (n < 2) return;
  EscritorJson w(linea_, sizeof linea_);
  empezar_notificacion(w);
  ev[n - 1] = '\0';   // sin su '\n'
  w.texto(ev);
  notificar(w);
}

void Protocolo::evento_sel(const SelDirecto &s) {
  if (!directo_ || perdido_) return;
  EscritorJson w(linea_, sizeof linea_);
  empezar_notificacion(w);
  w.texto("{\"e\":\"sel\",");
  s_sel(w, s, false);
  notificar(w);
}

void Protocolo::evento_pantalla(PantallaDirecto p) {
  if (!directo_ || perdido_) return;
  EscritorJson w(linea_, sizeof linea_);
  empezar_notificacion(w);
  w.f("{\"e\":\"screen\",\"screen\":\"%s\"}", protocolo_pantalla_nombre(p));
  notificar(w);
}

void Protocolo::evento_dado(int caras, int n, const int *valores) {
  if (!directo_ || perdido_ || valores == nullptr) return;
  if (n < 1) n = 1;
  if (n > DADOS_MAX) n = DADOS_MAX;
  int total = 0;
  for (int i = 0; i < n; i++) total += valores[i];
  EscritorJson w(linea_, sizeof linea_);
  empezar_notificacion(w);
  w.f("{\"e\":\"dice\",\"sides\":%d,\"v\":%d", caras, total);
  if (n >= 2) {
    w.texto(",\"rolls\":[");
    for (int i = 0; i < n; i++) w.f(i == 0 ? "%d" : ",%d", valores[i]);
    w.texto("]");
  }
  w.texto("}");
  notificar(w);
}

void Protocolo::evento_moneda(bool cara) {
  if (!directo_ || perdido_) return;
  EscritorJson w(linea_, sizeof linea_);
  empezar_notificacion(w);
  w.f("{\"e\":\"coin\",\"v\":\"%s\"}", cara ? "heads" : "tails");
  notificar(w);
}

void Protocolo::evento_sorteo(int jugador) {
  if (!directo_ || perdido_) return;
  EscritorJson w(linea_, sizeof linea_);
  empezar_notificacion(w);
  w.f("{\"e\":\"pick\",\"p\":%d}", jugador);
  notificar(w);
}

void Protocolo::evento_foto() {
  if (!directo_) return;
  FotoDirecto f;
  if (!placa_.foto(f) || f.partida == nullptr) return;
  EscritorJson w(linea_, sizeof linea_);
  empezar_notificacion(w);
  protocolo_escribir_foto(w, f);
  w.texto("}");
  // Si sale, lo perdido queda al día; si no, se vuelve a intentar con la cola vacía.
  perdido_ = !mandar(w, true);
}
