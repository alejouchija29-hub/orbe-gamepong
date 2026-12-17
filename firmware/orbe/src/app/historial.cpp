// historial.cpp — El historial de la partida, en la RAM y en JSON por líneas.

#include "historial.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "config_partida.h"
#include "json.h"

static const char *const S_TIPOS[HISTORIAL_TIPOS] = {
    "change", "effect", "first", "turn",    "out",
    "back",   "end",    "reopen", "restore", "fix",
    "marker",   // paso 71
};

// Los tipos de marcador en la cabecera (paso 71): los mismos nombres que el "type" del juego
// (juegos/esquema.json), en el orden de TipoMarcador.
static const char *const S_TIPOS_MARCADOR[] = {"holder", "state", "flag"};
static_assert(sizeof S_TIPOS_MARCADOR / sizeof S_TIPOS_MARCADOR[0] ==
                  static_cast<size_t>(TipoMarcador::SiNo) + 1,
              "un nombre por TipoMarcador");

const char *historial_tipo_nombre(TipoEvento t) {
  const int i = static_cast<int>(t);
  return i >= 0 && i < HISTORIAL_TIPOS ? S_TIPOS[i] : "";
}

// Copia s en dst (de tam bytes, con su '\0'), cortando si no cabe; nullptr, "".
static void s_copiar(char *dst, size_t tam, const char *s) {
  if (tam == 0) return;
  size_t i = 0;
  for (; s != nullptr && s[i] != '\0' && i + 1 < tam; i++) dst[i] = s[i];
  dst[i] = '\0';
}

CabeceraHistorial historial_cabecera(const Partida &p) {
  CabeceraHistorial c;
  const DefinicionJuego &def = p.definicion();
  const ConfigPartida &cfg = p.config();
  s_copiar(c.juego, sizeof c.juego, def.id);
  s_copiar(c.nombre, sizeof c.nombre, def.nombre.t);
  c.version = def.version;
  c.huella = def.huella;
  c.jugadores = p.jugadores();
  c.disposicion = static_cast<int>(cfg.disposicion);
  c.turnos = cfg.turnos;
  c.n_contadores = def.n_contadores < CONTADORES_MAX ? def.n_contadores : CONTADORES_MAX;
  for (int k = 0; k < c.n_contadores; k++) {
    s_copiar(c.contadores[k], sizeof c.contadores[k], def.contadores[k].id);
    c.activos[k] = p.contador_activo(k);
    c.por_rival[k] = def.contadores[k].por_rival;
    c.inicios[k] = config_contador_inicio(def, cfg, k);
  }
  c.principal = p.principal().indice;
  for (int j = 0; j < JUGADORES_MAX; j++) c.colores[j] = cfg.colores[j];
  for (int j = 0; j < JUGADORES_MAX; j++) nombre_copiar(c.nombres[j], cfg.nombres[j]);   // paso 62
  // Paso 71: todos los marcadores, con los que se juegan.
  c.n_marcadores = def.n_marcadores < MARCADORES_MAX ? def.n_marcadores : MARCADORES_MAX;
  for (int m = 0; m < c.n_marcadores; m++) {
    s_copiar(c.marcadores[m], sizeof c.marcadores[m], def.marcadores[m].id);
    c.tipos_marcador[m] = def.marcadores[m].tipo;
    c.marcadores_activos[m] = config_marcador_activo(def, cfg, m);
  }
  return c;
}

bool historial_cabecera_casa(const CabeceraHistorial &c, const Partida &p) {
  const CabeceraHistorial q = historial_cabecera(p);
  if (strcmp(c.juego, q.juego) != 0 || c.huella != q.huella || c.jugadores != q.jugadores ||
      c.n_contadores != q.n_contadores || c.turnos != q.turnos) {
    return false;
  }
  for (int j = 0; j < c.jugadores && j < JUGADORES_MAX; j++) {
    if (c.colores[j] != q.colores[j]) return false;
  }
  // Paso 72: los activos (contadores y marcadores) son los de al empezar y pueden cambiar a mitad
  // de partida (la pausa › CONTADORES): no se comparan.
  for (int k = 0; k < c.n_contadores; k++) {
    if (c.inicios[k] != q.inicios[k]) return false;
  }
  if (c.n_marcadores != q.n_marcadores) return false;
  return true;
}

// --- La RAM -----------------------------------------------------------------------------

void Historial::usar_bufer(Evento *eventos, int max) {
  ev_ = eventos;
  max_ = eventos == nullptr || max < 0 ? 0 : (max > HISTORIAL_EVENTOS_MAX ? HISTORIAL_EVENTOS_MAX : max);
  olvidar();
}

void Historial::empezar(const CabeceraHistorial &c) {
  olvidar();
  cab_ = c;
  activo_ = disponible();
}

void Historial::olvidar() {
  serie_++;
  n_ = 0;
  escritos_ = 0;
  activo_ = false;
  cerrado_ = false;
  reescribir_ = false;
  cab_ = CabeceraHistorial{};
  cierre_ = Cierre{};
}

// Los que la reserva no deja apuntar.
static bool s_de_reserva(TipoEvento t) {
  switch (t) {
    case TipoEvento::Cambio:
    case TipoEvento::Efecto:
    case TipoEvento::Empieza:
    case TipoEvento::Pasar:
    case TipoEvento::Corregir:
    case TipoEvento::Marcador: return false;   // paso 71: como un cambio
    case TipoEvento::Fuera:
    case TipoEvento::Vuelve:
    case TipoEvento::Fin:
    case TipoEvento::Reanuda:
    case TipoEvento::Valor: return true;
  }
  return false;
}

bool Historial::apuntar(const Evento &e) {
  if (!activo_ || n_ >= max_) return false;
  if (lleno() && !s_de_reserva(e.tipo)) return false;
  ev_[n_++] = e;
  return true;
}

int Historial::deshacer_pasar() {
  int k = -1;
  for (int i = n_ - 1; i >= 0; i--) {
    if (ev_[i].tipo == TipoEvento::Pasar) {
      k = i;
      break;
    }
  }
  if (k < 0) return -1;
  int quitados = 0;
  for (int i = k; i < n_; i++) {
    if (ev_[i].tipo == TipoEvento::Cambio) quitados++;
  }
  n_ = k;
  if (escritos_ > k) {
    escritos_ = k;
    reescribir_ = true;
  }
  return quitados;
}

int Historial::cambios() const {
  int c = 0;
  for (int i = 0; i < n_; i++) {
    if (ev_[i].tipo == TipoEvento::Cambio) c++;
  }
  return c;
}

int Historial::cambios_desde_pasar() const {
  int c = 0;
  for (int i = n_ - 1; i >= 0 && ev_[i].tipo != TipoEvento::Pasar; i--) {
    if (ev_[i].tipo == TipoEvento::Cambio) c++;
  }
  return c;
}

void Historial::cerrar(const Cierre &c) {
  if (!activo_) return;
  cierre_ = c;
  cerrado_ = true;
  activo_ = false;
  if (aviso_ != nullptr) aviso_(aviso_ctx_);
}

const Evento &Historial::evento(int i) const {
  static const Evento s_vacio;
  return i >= 0 && i < n_ ? ev_[i] : s_vacio;
}

void Historial::marcar_escritos(int k) {
  escritos_ = k < 0 ? 0 : (k > n_ ? n_ : k);
  if (escritos_ == n_) reescribir_ = false;
}

bool Historial::con_algo() const {
  for (int i = 0; i < n_; i++) {
    const TipoEvento t = ev_[i].tipo;
    // Paso 71: pasar una marca o cambiar el día también es algo.
    if (t == TipoEvento::Cambio || t == TipoEvento::Pasar || t == TipoEvento::Valor ||
        t == TipoEvento::Marcador) {
      return true;
    }
  }
  return false;
}

int Historial::eliminado_en(int j) const {
  int en = -1;
  for (int i = 0; i < n_; i++) {
    if (ev_[i].jugador != j) continue;
    if (ev_[i].tipo == TipoEvento::Fuera) en = i;
    if (ev_[i].tipo == TipoEvento::Vuelve) en = -1;
  }
  return en;
}

Cierre historial_hacer_cierre(const Historial &h, const Partida &p, EstadoCierre e, int empezo,
                              int turnos, uint32_t dur_s, const EstadoMarcadores *marcas) {
  Cierre c;
  c.estado = e;
  c.resultado = partida_resultado(p);
  c.empezo = empezo;
  c.turnos = turnos;
  c.dur_s = dur_s;
  c.jugadores = p.jugadores();
  // Los que han perdido, por el evento en que cayeron (los que no lo tienen apuntado, al
  // final, en su orden).
  int en[JUGADORES_MAX];
  for (int j = 0; j < c.jugadores && j < JUGADORES_MAX; j++) {
    en[j] = p.jugador(j).ha_perdido() ? h.eliminado_en(j) : -2;
    c.final_[j] = p.valor(j, p.principal());
  }
  for (;;) {
    int mejor = -1;
    for (int j = 0; j < c.jugadores && j < JUGADORES_MAX; j++) {
      if (en[j] == -2) continue;
      const int a = en[j] < 0 ? HISTORIAL_EVENTOS_MAX + j : en[j];
      const int b = mejor < 0 ? 0 : (en[mejor] < 0 ? HISTORIAL_EVENTOS_MAX + mejor : en[mejor]);
      if (mejor < 0 || a < b) mejor = j;
    }
    if (mejor < 0) break;
    c.fuera[c.n_fuera++] = mejor;
    en[mejor] = -2;
  }
  // Paso 71: los marcadores, tal cual los tiene la partida (sin ellos, vacíos: un sí/no, a nadie).
  const DefinicionJuego &def = p.definicion();
  c.n_marcadores = def.n_marcadores < MARCADORES_MAX ? def.n_marcadores : MARCADORES_MAX;
  for (int m = 0; m < c.n_marcadores; m++) {
    c.tipos_marcador[m] = def.marcadores[m].tipo;
    const int8_t vacio = c.tipos_marcador[m] == TipoMarcador::SiNo ? 0 : MARCADOR_NADIE;
    c.marcas[m] = marcas != nullptr ? marcas->v[m] : vacio;
  }
  return c;
}

// --- Escribir ---------------------------------------------------------------------------

// Un escritor de una línea en un búfer: lo que no cabe la deja vacía (ok_ false).
class Linea {
public:
  Linea(char *buf, size_t tam) : buf_(buf), tam_(tam) {
    if (buf_ != nullptr && tam_ > 0) buf_[0] = '\0';
    ok_ = buf_ != nullptr && tam_ > 0;
  }
  void f(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
  // Una cadena del JSON, con sus comillas y con " y \ escapados (lo demás, tal cual: UTF-8).
  void cadena(const char *s) {
    poner('"');
    for (size_t i = 0; s != nullptr && s[i] != '\0'; i++) {
      const char c = s[i];
      if (c == '"' || c == '\\') poner('\\');
      if (static_cast<unsigned char>(c) < 0x20) continue;   // no hay: los ids no los admiten
      poner(c);
    }
    poner('"');
  }
  size_t terminar() {
    poner('\n');
    if (!ok_) {
      if (buf_ != nullptr && tam_ > 0) buf_[0] = '\0';
      return 0;
    }
    return largo_;
  }

private:
  void poner(char c) {
    if (!ok_) return;
    if (largo_ + 1 >= tam_) {
      ok_ = false;
      return;
    }
    buf_[largo_++] = c;
    buf_[largo_] = '\0';
  }
  char *buf_;
  size_t tam_;
  size_t largo_ = 0;
  bool ok_ = false;
};

void Linea::f(const char *fmt, ...) {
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

size_t historial_linea_cabecera(const CabeceraHistorial &c, char *buf, size_t tam) {
  Linea l(buf, tam);
  l.f("{\"orbe\":\"history\",\"format\":%d,\"n\":%lu,\"uid\":\"%08lx\",\"game\":",
      HISTORIAL_FORMATO, (unsigned long)c.n, (unsigned long)c.uid);
  l.cadena(c.juego);
  l.f(",\"version\":%d,\"hash\":\"%08lx\",\"name\":", c.version,
      (unsigned long)c.huella);
  l.cadena(c.nombre);
  l.f(",\"players\":%d,\"view\":%d,\"turns\":%s,\"counters\":[", c.jugadores,
      c.disposicion, c.turnos ? "true" : "false");
  for (int k = 0; k < c.n_contadores; k++) {
    if (k > 0) l.f(",");
    l.cadena(c.contadores[k]);
  }
  l.f("],\"enabled\":[");
  for (int k = 0; k < c.n_contadores; k++) l.f("%s%s", k > 0 ? "," : "", c.activos[k] ? "true" : "false");
  l.f("],\"per_opponent\":[");
  for (int k = 0; k < c.n_contadores; k++) l.f("%s%s", k > 0 ? "," : "", c.por_rival[k] ? "true" : "false");
  l.f("],\"initial\":[");
  for (int k = 0; k < c.n_contadores; k++) l.f("%s%d", k > 0 ? "," : "", c.inicios[k]);
  l.f("],\"primary\":%d,\"colors\":[", c.principal);
  for (int j = 0; j < c.jugadores && j < JUGADORES_MAX; j++) l.f("%s%d", j > 0 ? "," : "", c.colores[j]);
  l.f("],\"names\":[");
  for (int j = 0; j < c.jugadores && j < JUGADORES_MAX; j++) {
    if (j > 0) l.f(",");
    l.cadena(c.nombres[j]);
  }
  l.f("]");
  // Paso 71: los marcadores, en listas paralelas como "counters" y "enabled"; solo si los hay.
  if (c.n_marcadores > 0) {
    l.f(",\"markers\":[");
    for (int m = 0; m < c.n_marcadores; m++) {
      if (m > 0) l.f(",");
      l.cadena(c.marcadores[m]);
    }
    l.f("],\"marker_types\":[");
    for (int m = 0; m < c.n_marcadores; m++) {
      l.f("%s\"%s\"", m > 0 ? "," : "", S_TIPOS_MARCADOR[static_cast<int>(c.tipos_marcador[m])]);
    }
    l.f("],\"marker_enabled\":[");
    for (int m = 0; m < c.n_marcadores; m++) {
      l.f("%s%s", m > 0 ? "," : "", c.marcadores_activos[m] ? "true" : "false");
    }
    l.f("]");
  }
  l.f("}");
  return l.terminar();
}

static const char *s_causa(int causa) { return causa == 1 ? "goal" : "last_standing"; }

// Quien lo hace (paso 68): "o" y, si se dedujo del turno, "by":"turn".
static void s_quien(Linea &l, const Evento &e) {
  if (e.rival < 0) return;
  l.f(",\"o\":%d", e.rival);
  if (e.por_turno) l.f(",\"by\":\"turn\"");
}

size_t historial_linea_evento(const Evento &e, char *buf, size_t tam) {
  Linea l(buf, tam);
  l.f("{\"e\":\"%s\"", historial_tipo_nombre(e.tipo));
  switch (e.tipo) {
    case TipoEvento::Cambio:
    case TipoEvento::Valor:
      l.f(",\"p\":%d,\"c\":%d", e.jugador, e.contador);
      s_quien(l, e);
      if (e.tipo == TipoEvento::Cambio) l.f(",\"d\":%ld", (long)e.delta);
      l.f(",\"v\":%d", e.valor);
      break;
    case TipoEvento::Efecto:
      l.f(",\"p\":%d,\"c\":%d", e.jugador, e.contador);
      s_quien(l, e);
      l.f(",\"d\":%ld,\"v\":%d", (long)e.delta, e.valor);
      break;
    case TipoEvento::Empieza: l.f(",\"p\":%d", e.jugador); break;
    case TipoEvento::Pasar: l.f(",\"p\":%d,\"dur\":%ld", e.jugador, (long)e.delta); break;
    case TipoEvento::Fuera:
    case TipoEvento::Vuelve:
      l.f(",\"p\":%d", e.jugador);
      if (e.contador >= 0) l.f(",\"c\":%d", e.contador);
      if (e.tipo == TipoEvento::Fuera) s_quien(l, e);
      break;
    case TipoEvento::Fin:
      if (e.jugador >= 0 && e.valor == 1) {   // paso 85.3: valor 1 = pierde (partida de uno)
        l.f(",\"result\":\"loss\",\"p\":%d", e.jugador);
      } else if (e.jugador >= 0) {
        l.f(",\"result\":\"win\",\"p\":%d", e.jugador);
      } else {
        l.f(",\"result\":\"draw\"");
      }
      l.f(",\"cause\":\"%s\"", s_causa(e.delta == 1 ? 1 : 0));
      break;
    case TipoEvento::Corregir:
    case TipoEvento::Reanuda: break;
    case TipoEvento::Marcador:
      // Paso 71: sin la definición, por lo que lleva: "p" si hay jugador (el dueño nuevo, o el del
      // sí/no), "from" si había dueño y "v" si hay valor (el de un estado, o 1/0 en un sí/no).
      // Una marca va siempre con valor -1, y un estado sin jugador: así cada tipo sale con lo suyo.
      l.f(",\"m\":%d", e.contador);
      if (e.jugador >= 0) l.f(",\"p\":%d", e.jugador);
      if (e.rival >= 0) l.f(",\"from\":%d", e.rival);
      if (e.valor >= 0) l.f(",\"v\":%d", e.valor);
      break;
  }
  // El turno, solo si lo hay (sin TURNOS, o antes de que empiece el primero, es 0).
  l.f(",\"t\":%lu", (unsigned long)e.t_s);
  if (e.turno > 0) l.f(",\"n\":%u", (unsigned)e.turno);
  l.f("}");
  return l.terminar();
}

static const char *s_estado(EstadoCierre e) {
  switch (e) {
    case EstadoCierre::Acabada: return "finished";
    case EstadoCierre::SinAcabar: return "unfinished";
    case EstadoCierre::Descartada: return "discarded";
  }
  return "";
}

size_t historial_linea_cierre(const Cierre &c, char *buf, size_t tam) {
  Linea l(buf, tam);
  l.f("{\"e\":\"close\",\"status\":\"%s\"", s_estado(c.estado));
  switch (c.resultado.estado) {
    case EstadoPartida::Gana:
      l.f(",\"result\":\"win\",\"p\":%d,\"cause\":\"%s\"", c.resultado.ganador,
          s_causa(c.resultado.causa == CausaFin::Meta ? 1 : 0));
      break;
    case EstadoPartida::Empate:
      l.f(",\"result\":\"draw\",\"cause\":\"%s\"",
          s_causa(c.resultado.causa == CausaFin::Meta ? 1 : 0));
      break;
    case EstadoPartida::Pierde:   // paso 85.3: la partida de uno; el que pierde es el único, el 0
      l.f(",\"result\":\"loss\",\"p\":0,\"cause\":\"%s\"",
          s_causa(c.resultado.causa == CausaFin::Meta ? 1 : 0));
      break;
    case EstadoPartida::EnCurso: l.f(",\"result\":\"ongoing\""); break;
  }
  l.f(",\"out\":[");
  for (int k = 0; k < c.n_fuera; k++) l.f("%s%d", k > 0 ? "," : "", c.fuera[k]);
  l.f("]");
  if (c.empezo >= 0) l.f(",\"first\":%d", c.empezo);
  l.f(",\"turns\":%d,\"dur\":%lu,\"final\":[", c.turnos, (unsigned long)c.dur_s);
  for (int j = 0; j < c.jugadores && j < JUGADORES_MAX; j++) l.f("%s%d", j > 0 ? "," : "", c.final_[j]);
  l.f("]");
  // Paso 71: cómo acabaron los marcadores, como los "marks" del directo: una marca, su dueño o
  // null; un estado, su valor o null; un sí/no, la lista de los que lo tienen.
  if (c.n_marcadores > 0) {
    l.f(",\"marks\":[");
    for (int m = 0; m < c.n_marcadores; m++) {
      if (m > 0) l.f(",");
      const int v = c.marcas[m];
      if (c.tipos_marcador[m] == TipoMarcador::SiNo) {
        l.f("[");
        bool primero = true;
        for (int j = 0; j < c.jugadores && j < JUGADORES_MAX; j++) {
          if (((v >> j) & 1) == 0) continue;
          l.f("%s%d", primero ? "" : ",", j);
          primero = false;
        }
        l.f("]");
      } else if (v >= 0) {
        l.f("%d", v);
      } else {
        l.f("null");
      }
    }
    l.f("]");
  }
  l.f("}");
  return l.terminar();
}

// --- Leer -------------------------------------------------------------------------------

// Un entero de o[clave] en [min, max]; false si no está o no vale.
static bool s_entero(JsonObjectConst o, const char *clave, long long min, long long max,
                     long long &v) {
  const JsonVariantConst x = o[clave];
  if (!x.is<long long>()) return false;
  v = x.as<long long>();
  return v >= min && v <= max;
}

// Una cadena de 8 cifras hexadecimales.
static bool s_hex8(JsonObjectConst o, const char *clave, uint32_t &v) {
  const JsonVariantConst x = o[clave];
  if (!x.is<const char *>()) return false;
  const char *s = x.as<const char *>();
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

static bool s_cadena(JsonObjectConst o, const char *clave, char *dst, size_t tam) {
  const JsonVariantConst x = o[clave];
  if (!x.is<const char *>()) return false;
  const char *s = x.as<const char *>();
  if (s == nullptr || strlen(s) >= tam) return false;
  s_copiar(dst, tam, s);
  return true;
}

static bool s_leer_cabecera(JsonObjectConst o, CabeceraHistorial &c, bool &nuevo) {
  nuevo = false;
  const JsonVariantConst orbe = o["orbe"];
  if (!orbe.is<const char *>() || strcmp(orbe.as<const char *>(), "history") != 0) return false;
  long long v;
  if (!o["format"].is<long long>()) return false;
  if (o["format"].as<long long>() > HISTORIAL_FORMATO) {
    nuevo = true;
    return false;
  }
  // Sin compatibilidad (paso 66): una de formato anterior no se lee.
  if (!s_entero(o, "format", HISTORIAL_FORMATO, HISTORIAL_FORMATO, v)) return false;
  if (!s_entero(o, "n", 0, 99999999, v)) return false;
  c.n = (uint32_t)v;
  if (!s_hex8(o, "uid", c.uid) || !s_hex8(o, "hash", c.huella)) return false;
  if (!s_cadena(o, "game", c.juego, sizeof c.juego) || !juego_id_valido(c.juego)) return false;
  if (!s_entero(o, "version", 0, 1000000, v)) return false;
  c.version = (int)v;
  if (!s_cadena(o, "name", c.nombre, sizeof c.nombre)) return false;
  if (!s_entero(o, "players", JUGADORES_MIN, JUGADORES_MAX, v)) return false;
  c.jugadores = (int)v;
  if (!s_entero(o, "view", 0, DISPOSICIONES - 1, v)) return false;
  c.disposicion = (int)v;
  if (!o["turns"].is<bool>()) return false;
  c.turnos = o["turns"].as<bool>();
  const JsonArrayConst cont = o["counters"];
  const JsonArrayConst act = o["enabled"];
  const JsonArrayConst riv = o["per_opponent"];
  const JsonArrayConst ini = o["initial"];
  const JsonArrayConst col = o["colors"];
  const JsonArrayConst nom = o["names"];
  if (cont.isNull() || act.isNull() || riv.isNull() || ini.isNull() || col.isNull() || nom.isNull()) {
    return false;
  }
  const int n = (int)cont.size();
  if (n < 1 || n > CONTADORES_MAX || (int)act.size() != n || (int)riv.size() != n || (int)ini.size() != n ||
      (int)col.size() != c.jugadores || (int)nom.size() != c.jugadores) {
    return false;
  }
  c.n_contadores = n;
  for (int k = 0; k < n; k++) {
    if (!cont[k].is<const char *>() || !act[k].is<bool>() || !riv[k].is<bool>() || !ini[k].is<int>()) {
      return false;
    }
    c.por_rival[k] = riv[k].as<bool>();
    const char *id = cont[k].as<const char *>();
    if (id == nullptr || !juego_id_valido(id)) return false;
    s_copiar(c.contadores[k], sizeof c.contadores[k], id);
    c.activos[k] = act[k].as<bool>();
    c.inicios[k] = ini[k].as<int>();
    if (c.inicios[k] < JUEGO_VALOR_MIN || c.inicios[k] > JUEGO_VALOR_MAX) return false;
  }
  if (!s_entero(o, "primary", 0, n - 1, v)) return false;
  c.principal = (int)v;
  for (int j = 0; j < c.jugadores; j++) {
    if (!col[j].is<int>()) return false;
    c.colores[j] = col[j].as<int>();
    if (c.colores[j] < 0 || c.colores[j] >= CONFIG_COLORES) return false;
    if (!nom[j].is<const char *>()) return false;
    const char *t = nom[j].as<const char *>();
    if (t == nullptr || strlen(t) > (size_t)NOMBRE_LETRAS_MAX) return false;
    nombre_copiar(c.nombres[j], t);
    if (!nombre_valido(c.nombres[j]) || strcmp(c.nombres[j], t) != 0) return false;
  }
  // Paso 71: los marcadores, opcionales (un juego sin ellos no los lleva); si están, las tres
  // listas, del mismo largo.
  c.n_marcadores = 0;
  if (o["markers"].isNull()) return o["marker_types"].isNull() && o["marker_enabled"].isNull();
  const JsonArrayConst mar = o["markers"];
  const JsonArrayConst tip = o["marker_types"];
  const JsonArrayConst mact = o["marker_enabled"];
  if (mar.isNull() || tip.isNull() || mact.isNull()) return false;
  const int nm = (int)mar.size();
  if (nm < 1 || nm > MARCADORES_MAX || (int)tip.size() != nm || (int)mact.size() != nm) return false;
  c.n_marcadores = nm;
  for (int m = 0; m < nm; m++) {
    if (!mar[m].is<const char *>() || !tip[m].is<const char *>() || !mact[m].is<bool>()) return false;
    const char *id = mar[m].as<const char *>();
    if (id == nullptr || !juego_id_valido(id)) return false;
    s_copiar(c.marcadores[m], sizeof c.marcadores[m], id);
    int t = -1;
    for (int k = 0; k <= static_cast<int>(TipoMarcador::SiNo); k++) {
      if (strcmp(tip[m].as<const char *>(), S_TIPOS_MARCADOR[k]) == 0) t = k;
    }
    if (t < 0) return false;
    c.tipos_marcador[m] = static_cast<TipoMarcador>(t);
    c.marcadores_activos[m] = mact[m].as<bool>();
  }
  return true;
}

// Lee un evento o el cierre (cierre true) de o, con la cabecera c. ultimo_s: el tiempo del
// anterior (no baja, salvo en un Reanuda).
static bool s_leer_evento(JsonObjectConst o, const CabeceraHistorial &c, const DefinicionJuego *def,
                          uint32_t ultimo_s, Evento &e, bool &es_cierre, Cierre &cierre) {
  es_cierre = false;
  const JsonVariantConst tipo = o["e"];
  if (!tipo.is<const char *>()) return false;
  const char *nombre = tipo.as<const char *>();
  long long v;
  if (strcmp(nombre, "close") == 0) {
    es_cierre = true;
    cierre = Cierre{};
    cierre.jugadores = c.jugadores;
    const JsonVariantConst estado = o["status"];
    if (!estado.is<const char *>()) return false;
    if (strcmp(estado.as<const char *>(), "finished") == 0) cierre.estado = EstadoCierre::Acabada;
    else if (strcmp(estado.as<const char *>(), "unfinished") == 0) cierre.estado = EstadoCierre::SinAcabar;
    else return false;
    const JsonVariantConst res = o["result"];
    if (!res.is<const char *>()) return false;
    const char *r = res.as<const char *>();
    if (strcmp(r, "win") == 0) {
      cierre.resultado.estado = EstadoPartida::Gana;
      if (!s_entero(o, "p", 0, c.jugadores - 1, v)) return false;
      cierre.resultado.ganador = (int)v;
    } else if (strcmp(r, "loss") == 0) {
      // Paso 85.3: la partida de uno; "p" es siempre el 0 y no hay ganador.
      cierre.resultado.estado = EstadoPartida::Pierde;
      if (!s_entero(o, "p", 0, 0, v)) return false;
    } else if (strcmp(r, "draw") == 0) {
      cierre.resultado.estado = EstadoPartida::Empate;
    } else if (strcmp(r, "ongoing") != 0) {
      return false;
    }
    if (cierre.resultado.estado != EstadoPartida::EnCurso) {
      const JsonVariantConst causa = o["cause"];
      if (!causa.is<const char *>()) return false;
      if (strcmp(causa.as<const char *>(), "goal") == 0) cierre.resultado.causa = CausaFin::Meta;
      else if (strcmp(causa.as<const char *>(), "last_standing") != 0) return false;
    }
    const JsonArrayConst fuera = o["out"];
    if (fuera.isNull() || (int)fuera.size() > c.jugadores) return false;
    for (JsonVariantConst x : fuera) {
      if (!x.is<int>() || x.as<int>() < 0 || x.as<int>() >= c.jugadores) return false;
      cierre.fuera[cierre.n_fuera++] = x.as<int>();
    }
    if (!o["first"].isNull()) {
      if (!s_entero(o, "first", 0, c.jugadores - 1, v)) return false;
      cierre.empezo = (int)v;
    }
    if (!s_entero(o, "turns", 0, TURNOS_NUMERO_MAX, v)) return false;
    cierre.turnos = (int)v;
    if (!s_entero(o, "dur", 0, 0xFFFFFFFFLL, v)) return false;
    cierre.dur_s = (uint32_t)v;
    const JsonArrayConst fin = o["final"];
    if (fin.isNull() || (int)fin.size() != c.jugadores) return false;
    for (int j = 0; j < c.jugadores; j++) {
      if (!fin[j].is<int>()) return false;
      cierre.final_[j] = fin[j].as<int>();
      if (cierre.final_[j] < JUEGO_VALOR_MIN || cierre.final_[j] > JUEGO_VALOR_MAX) return false;
    }
    // Paso 71: "marks", uno por marcador de la cabecera (y solo si los hay). Uno que no se juega,
    // vacío.
    if (c.n_marcadores == 0) return o["marks"].isNull();
    const JsonArrayConst marcas = o["marks"];
    if (marcas.isNull() || (int)marcas.size() != c.n_marcadores) return false;
    cierre.n_marcadores = c.n_marcadores;
    for (int m = 0; m < c.n_marcadores; m++) {
      const TipoMarcador t = c.tipos_marcador[m];
      cierre.tipos_marcador[m] = t;
      const JsonVariantConst x = marcas[m];
      if (t == TipoMarcador::SiNo) {
        const JsonArrayConst quien = x.as<JsonArrayConst>();
        if (quien.isNull() || (int)quien.size() > c.jugadores) return false;
        int mascara = 0;
        for (JsonVariantConst q : quien) {
          if (!q.is<int>() || q.as<int>() < 0 || q.as<int>() >= c.jugadores) return false;
          if ((mascara >> q.as<int>()) & 1) return false;   // repetido
          mascara |= 1 << q.as<int>();
        }
        cierre.marcas[m] = (int8_t)mascara;
      } else if (x.isNull()) {
        cierre.marcas[m] = MARCADOR_NADIE;
      } else {
        const int max = t == TipoMarcador::Marca ? c.jugadores - 1 : MARCADOR_VALORES_MAX - 1;
        if (!x.is<int>() || x.as<int>() < 0 || x.as<int>() > max) return false;
        cierre.marcas[m] = (int8_t)x.as<int>();
      }
    }
    return true;
  }
  int t = -1;
  for (int i = 0; i < HISTORIAL_TIPOS; i++) {
    if (strcmp(nombre, S_TIPOS[i]) == 0) t = i;
  }
  if (t < 0) return false;
  e = Evento{};
  e.tipo = static_cast<TipoEvento>(t);
  if (!s_entero(o, "t", 0, 0xFFFFFFFFLL, v)) return false;
  e.t_s = (uint32_t)v;
  if (e.t_s < ultimo_s && e.tipo != TipoEvento::Reanuda) return false;
  // Sin "n", turno 0 (sin TURNOS, o antes del primero).
  if (!o["n"].isNull()) {
    if (!s_entero(o, "n", 1, TURNOS_NUMERO_MAX, v)) return false;
    e.turno = (uint16_t)v;
  }
  const bool con_def = def != nullptr && def->huella == c.huella && def->n_contadores == c.n_contadores;
  // El jugador, el contador, el rival y el valor de los que los llevan.
  const auto jugador = [&](bool obligado) {
    if (o["p"].isNull()) return !obligado;
    if (!s_entero(o, "p", 0, c.jugadores - 1, v)) return false;
    e.jugador = (int8_t)v;
    return true;
  };
  const auto contador = [&](bool obligado) {
    if (o["c"].isNull()) return !obligado;
    if (!s_entero(o, "c", 0, c.n_contadores - 1, v)) return false;
    e.contador = (int8_t)v;
    return true;
  };
  const auto valor = [&]() {
    long long min = JUEGO_VALOR_MIN, max = JUEGO_VALOR_MAX;
    if (con_def) {
      min = def->contadores[e.contador].minimo;
      max = def->contadores[e.contador].maximo;
    }
    if (!s_entero(o, "v", min, max, v)) return false;
    e.valor = (int16_t)v;
    return true;
  };
  const auto delta = [&]() {
    if (!s_entero(o, "d", -100000LL, 100000LL, v)) return false;
    e.delta = (int32_t)v;
    return true;
  };
  // Quien lo hace (paso 68): "o", otro jugador, y "by" ("turn"), solo con "o".
  const auto quien = [&]() {
    const JsonVariantConst by = o["by"];
    if (o["o"].isNull()) return by.isNull();
    if (!s_entero(o, "o", 0, c.jugadores - 1, v) || v == e.jugador) return false;
    e.rival = (int8_t)v;
    if (by.isNull()) return true;
    if (!by.is<const char *>() || strcmp(by.as<const char *>(), "turn") != 0) return false;
    e.por_turno = 1;
    return true;
  };
  switch (e.tipo) {
    case TipoEvento::Cambio:
    case TipoEvento::Valor:
      if (!jugador(true) || !contador(true) || !quien()) return false;
      // Uno por rival (lo dice la cabecera) lleva siempre el de su fila, y nunca deducido; en los
      // demás, quien lo hace, nunca en un Valor y, con la definición, solo si es atribuible.
      if (c.por_rival[e.contador]) {
        if (e.rival < 0 || e.por_turno) return false;
      } else if (e.rival >= 0 && (e.tipo == TipoEvento::Valor ||
                                  (con_def && !def->contadores[e.contador].atribuible))) {
        return false;
      }
      if (e.tipo == TipoEvento::Cambio && !delta()) return false;
      return valor();
    case TipoEvento::Efecto: return jugador(true) && contador(true) && quien() && delta() && valor();
    case TipoEvento::Empieza: return jugador(true);
    case TipoEvento::Pasar:
      if (!jugador(true) || !s_entero(o, "dur", 0, 0xFFFFFFFFLL, v)) return false;
      e.delta = v > 0x7FFFFFFFLL ? 0x7FFFFFFF : (int32_t)v;
      return true;
    case TipoEvento::Fuera: return jugador(true) && contador(false) && quien();
    case TipoEvento::Vuelve: return jugador(true) && contador(false);
    case TipoEvento::Fin: {
      const JsonVariantConst res = o["result"];
      if (!res.is<const char *>()) return false;
      const bool gana = strcmp(res.as<const char *>(), "win") == 0;
      const bool pierde = strcmp(res.as<const char *>(), "loss") == 0;   // paso 85.3
      if (!gana && !pierde && strcmp(res.as<const char *>(), "draw") != 0) return false;
      if (!jugador(gana || pierde)) return false;
      if (!gana && !pierde && e.jugador >= 0) return false;
      if (pierde) {
        if (e.jugador != 0) return false;
        e.valor = 1;
      }
      const JsonVariantConst causa = o["cause"];
      if (!causa.is<const char *>()) return false;
      if (strcmp(causa.as<const char *>(), "goal") == 0) e.delta = 1;
      else if (strcmp(causa.as<const char *>(), "last_standing") != 0) return false;
      return true;
    }
    case TipoEvento::Corregir:
    case TipoEvento::Reanuda: return true;
    case TipoEvento::Marcador: {
      // Paso 71: "m", un marcador de la cabecera; lo demás, según su tipo. Paso 72: puede ser uno
      // apagado al empezar y encendido en la pausa (marker_enabled es «al empezar»).
      if (!s_entero(o, "m", 0, c.n_marcadores - 1, v)) return false;
      e.contador = (int8_t)v;
      e.valor = -1;
      const bool de = !o["from"].isNull();
      switch (c.tipos_marcador[e.contador]) {
        case TipoMarcador::Marca:
          // El dueño nuevo ("p") y el de antes ("from"), cada uno opcional (nadie) y distintos.
          if (!jugador(false) || !o["v"].isNull()) return false;
          if (de) {
            if (!s_entero(o, "from", 0, c.jugadores - 1, v)) return false;
            e.rival = (int8_t)v;
          }
          return e.jugador != e.rival;
        case TipoMarcador::Estado: {
          // De la partida, sin jugador; "v", el valor nuevo (sin él, se ha quitado).
          if (!o["p"].isNull() || de) return false;
          if (o["v"].isNull()) return true;
          const bool con_marcadores = con_def && def->n_marcadores == c.n_marcadores;
          const int max = con_marcadores ? def->marcadores[e.contador].n_valores - 1
                                         : MARCADOR_VALORES_MAX - 1;
          if (!s_entero(o, "v", 0, max, v)) return false;
          e.valor = (int16_t)v;
          return true;
        }
        case TipoMarcador::SiNo:
          // El jugador que cambia y si ahora lo tiene (1) o no (0).
          if (!jugador(true) || de || !s_entero(o, "v", 0, 1, v)) return false;
          e.valor = (int16_t)v;
          return true;
      }
      return false;
    }
  }
  return false;
}

// El que llena h (amigo de Historial).
struct LectorHistorial {
  static LecturaHistorial leer(const char *datos, size_t n, const DefinicionJuego *def,
                               Historial &h) {
    LecturaHistorial r;
    h.olvidar();
    if (datos == nullptr) return r;
    size_t i = 0;
    bool primera = true;
    uint32_t ultimo_s = 0;
    while (i < n) {
      // Una línea entera (hasta su '\n'): la última sin él está cortada.
      size_t fin = i;
      while (fin < n && datos[fin] != '\n') fin++;
      if (fin >= n) break;
      const size_t largo = fin - i;
      const size_t tope = primera ? HISTORIAL_CABECERA_MAX : HISTORIAL_CIERRE_MAX;
      if (largo == 0 || largo + 2 > tope) break;
      JsonDocument doc;
      if (deserializeJson(doc, datos + i, largo) != DeserializationError::Ok) break;
      if (!doc.is<JsonObjectConst>()) break;
      const JsonObjectConst o = doc.as<JsonObjectConst>();
      if (primera) {
        CabeceraHistorial c;
        bool nuevo = false;
        if (!s_leer_cabecera(o, c, nuevo)) {
          r.formato_nuevo = nuevo;
          break;
        }
        h.cab_ = c;
        r.cabecera = true;
        primera = false;
      } else {
        if (r.cierre) break;   // nada detrás del cierre
        Evento e;
        bool es_cierre = false;
        Cierre cierre;
        if (!s_leer_evento(o, h.cab_, def, ultimo_s, e, es_cierre, cierre)) break;
        if (es_cierre) {
          h.cierre_ = cierre;
          r.cierre = true;
        } else {
          if (e.tipo == TipoEvento::Efecto &&
              (h.n_ == 0 || h.ev_ == nullptr || h.ev_[h.n_ - 1].tipo != TipoEvento::Cambio)) {
            // Un efecto va justo detrás de su cambio (con el búfer: sin él, no se sabe).
            if (h.ev_ != nullptr) break;
          }
          ultimo_s = e.t_s;
          r.ultimo_s = e.t_s;
          r.ultimo_turno = e.turno;
          if (h.ev_ != nullptr && h.n_ < h.max_) h.ev_[h.n_++] = e;
          r.eventos++;
        }
      }
      i = fin + 1;
      r.bytes = i;
    }
    r.resto = r.bytes < n;
    if (r.cabecera) {
      h.escritos_ = h.n_;
      h.cerrado_ = r.cierre;
      h.activo_ = !r.cierre && h.disponible();
      h.reescribir_ = r.resto || h.n_ < r.eventos;
    } else {
      h.cab_ = CabeceraHistorial{};
    }
    return r;
  }
};

LecturaHistorial historial_leer(const char *datos, size_t n, const DefinicionJuego *def,
                                Historial &h) {
  return LectorHistorial::leer(datos, n, def, h);
}

int historial_valor(const Historial &h, int j, int contador, int rival, int inicio) {
  for (int i = h.eventos() - 1; i >= 0; i--) {
    const Evento &e = h.evento(i);
    if (e.jugador != j || e.contador != contador) continue;
    if (e.tipo == TipoEvento::Efecto && rival < 0) return e.valor;
    // En uno por rival, la casilla de ese rival; en los demás (rival -1), el rival del evento
    // es quien lo hizo (paso 68), no una casilla.
    if ((e.tipo == TipoEvento::Cambio || e.tipo == TipoEvento::Valor) &&
        (rival < 0 || e.rival == rival)) {
      return e.valor;
    }
  }
  return inicio;
}

int historial_reanudar(Historial &h, const Partida &p, uint32_t t_s, int turno) {
  Evento r;
  r.tipo = TipoEvento::Reanuda;
  r.t_s = t_s;
  r.turno = static_cast<uint16_t>(turno);
  h.apuntar(r);
  const DefinicionJuego &def = p.definicion();
  int corregidos = 0;
  for (int j = 0; j < p.jugadores(); j++) {
    for (int k = 0; k < def.n_contadores && k < CONTADORES_MAX; k++) {
      if (!p.contador_activo(k)) continue;
      const int inicio = config_contador_inicio(def, p.config(), k);
      const bool por_rival = def.contadores[k].por_rival;
      for (int rv = por_rival ? 0 : -1; rv < (por_rival ? p.jugadores() : 0); rv++) {
        if (rv == j) continue;
        const int v = p.valor(j, {k, rv});
        if (v == historial_valor(h, j, k, rv, inicio)) continue;
        Evento e;
        e.tipo = TipoEvento::Valor;
        e.jugador = static_cast<int8_t>(j);
        e.contador = static_cast<int8_t>(k);
        e.rival = static_cast<int8_t>(rv);
        e.valor = static_cast<int16_t>(v);
        e.t_s = t_s;
        e.turno = static_cast<uint16_t>(turno);
        if (h.apuntar(e)) corregidos++;
      }
    }
  }
  return corregidos;
}

// Lo vacío de cada marcador (como marcadores_reiniciar, que aquí no se enlaza: así lo que lee el
// historial no arrastra app/marcadores).
static int8_t s_marcador_vacio(const DefinicionJuego &def, int m) {
  return m < def.n_marcadores && def.marcadores[m].tipo == TipoMarcador::SiNo ? 0 : MARCADOR_NADIE;
}

EstadoMarcadores historial_estado_marcadores(const Historial &h, const DefinicionJuego &def) {
  EstadoMarcadores s;
  for (int m = 0; m < MARCADORES_MAX; m++) s.v[m] = s_marcador_vacio(def, m);
  for (int i = 0; i < h.eventos(); i++) {
    const Evento &e = h.evento(i);
    if (e.tipo != TipoEvento::Marcador || e.contador < 0 || e.contador >= def.n_marcadores ||
        e.contador >= MARCADORES_MAX) {
      continue;
    }
    switch (def.marcadores[e.contador].tipo) {
      case TipoMarcador::Marca: s.v[e.contador] = e.jugador; break;
      case TipoMarcador::Estado: s.v[e.contador] = (int8_t)(e.valor >= 0 ? e.valor : MARCADOR_SIN_VALOR); break;
      case TipoMarcador::SiNo:
        if (e.jugador < 0 || e.jugador >= JUGADORES_MAX) break;
        if (e.valor) s.v[e.contador] = (int8_t)(s.v[e.contador] | (1 << e.jugador));
        else s.v[e.contador] = (int8_t)(s.v[e.contador] & ~(1 << e.jugador));
        break;
    }
  }
  return s;
}

int historial_marcadores(Historial &h, const DefinicionJuego &def, const EstadoMarcadores &e,
                         uint32_t t_s, int turno) {
  const EstadoMarcadores dice = historial_estado_marcadores(h, def);
  int apuntados = 0;
  const auto apuntar = [&](int m, int j, int de, int v) {
    Evento x;
    x.tipo = TipoEvento::Marcador;
    x.contador = static_cast<int8_t>(m);
    x.jugador = static_cast<int8_t>(j);
    x.rival = static_cast<int8_t>(de);
    x.valor = static_cast<int16_t>(v);
    x.t_s = t_s;
    x.turno = static_cast<uint16_t>(turno);
    if (h.apuntar(x)) apuntados++;
  };
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (e.v[m] == dice.v[m]) continue;
    switch (def.marcadores[m].tipo) {
      case TipoMarcador::Marca: apuntar(m, e.v[m], dice.v[m], -1); break;
      case TipoMarcador::Estado: apuntar(m, -1, -1, e.v[m]); break;
      case TipoMarcador::SiNo:
        for (int j = 0; j < JUGADORES_MAX; j++) {
          const int a = (e.v[m] >> j) & 1, b = (dice.v[m] >> j) & 1;
          if (a != b) apuntar(m, j, -1, a);
        }
        break;
    }
  }
  return apuntados;
}

// --- El Serial --------------------------------------------------------------------------

void historial_duracion(uint32_t s, char *buf, size_t tam) {
  const uint32_t h = s / 3600, m = (s / 60) % 60, ss = s % 60;
  if (h > 0) {
    snprintf(buf, tam, "%lu:%02lu:%02lu", (unsigned long)h, (unsigned long)m, (unsigned long)ss);
  } else {
    snprintf(buf, tam, "%lu:%02lu", (unsigned long)m, (unsigned long)ss);
  }
}

static const char *s_etiqueta(const DefinicionJuego &def, int k) {
  if (k < 0 || k >= def.n_contadores || k >= CONTADORES_MAX) return "?";
  return juego_texto(def.contadores[k].etiqueta_mesa);
}

// Paso 71: el nombre del marcador m ("MONARCA"), o "?".
static const char *s_marcador(const DefinicionJuego &def, int m) {
  if (m < 0 || m >= def.n_marcadores || m >= MARCADORES_MAX) return "?";
  return juego_texto(def.marcadores[m].nombre);
}

int historial_texto(const Historial &h, int i, const DefinicionJuego &def, char *buf, size_t tam) {
  if (buf == nullptr || tam == 0) return 0;
  buf[0] = '\0';
  if (i < 0 || i >= h.eventos()) return 0;
  const Evento &e = h.evento(i);
  char cuando[24];
  char d[16];
  historial_duracion(e.t_s, d, sizeof d);
  if (e.turno > 0) {
    snprintf(cuando, sizeof cuando, "T%u, %s", (unsigned)e.turno, d);
  } else {
    snprintf(cuando, sizeof cuando, "%s", d);
  }
  int usados = 1;
  switch (e.tipo) {
    case TipoEvento::Cambio: {
      const Evento &s = h.evento(i + 1);
      const bool con_efecto = i + 1 < h.eventos() && s.tipo == TipoEvento::Efecto && s.jugador == e.jugador;
      char efecto[32] = "";
      if (con_efecto) {
        snprintf(efecto, sizeof efecto, " (%s %d)", s_etiqueta(def, s.contador), s.valor);
        usados = 2;
      }
      if (e.rival >= 0) {
        snprintf(buf, tam, "J%d > J%d %s %+ld%s%s, %s", e.rival + 1, e.jugador + 1,
                 s_etiqueta(def, e.contador), (long)e.delta, efecto,
                 e.por_turno ? " (turno)" : "", cuando);
      } else {
        snprintf(buf, tam, "J%d %s %+ld = %d%s, %s", e.jugador + 1, s_etiqueta(def, e.contador),
                 (long)e.delta, e.valor, efecto, cuando);
      }
      break;
    }
    case TipoEvento::Efecto:
      snprintf(buf, tam, "J%d %s %+ld = %d, %s", e.jugador + 1, s_etiqueta(def, e.contador),
               (long)e.delta, e.valor, cuando);
      break;
    case TipoEvento::Empieza: snprintf(buf, tam, "empieza J%d, %s", e.jugador + 1, cuando); break;
    case TipoEvento::Pasar: {
      char turno[16];
      historial_duracion(e.delta > 0 ? (uint32_t)e.delta : 0, turno, sizeof turno);
      snprintf(buf, tam, "pasa a J%d (T%u), turno %s", e.jugador + 1, (unsigned)e.turno, turno);
      break;
    }
    case TipoEvento::Fuera:
      if (e.rival >= 0) {
        snprintf(buf, tam, "fuera J%d por J%d%s, %s", e.jugador + 1, e.rival + 1,
                 e.por_turno ? " (turno)" : "", cuando);
      } else {
        snprintf(buf, tam, "fuera J%d, %s", e.jugador + 1, cuando);
      }
      break;
    case TipoEvento::Vuelve: snprintf(buf, tam, "vuelve J%d, %s", e.jugador + 1, cuando); break;
    case TipoEvento::Fin:
      if (e.jugador >= 0 && e.valor == 1) {
        snprintf(buf, tam, "fin: pierde J%d, %s", e.jugador + 1, cuando);
      } else if (e.jugador >= 0) {
        snprintf(buf, tam, "fin: gana J%d%s, %s", e.jugador + 1, e.delta == 1 ? " (meta)" : "", cuando);
      } else {
        snprintf(buf, tam, "fin: empate%s, %s", e.delta == 1 ? " (meta)" : "", cuando);
      }
      break;
    case TipoEvento::Corregir: snprintf(buf, tam, "corregir, %s", cuando); break;
    case TipoEvento::Reanuda: snprintf(buf, tam, "se reanuda, %s", cuando); break;
    case TipoEvento::Valor:
      if (e.rival >= 0) {
        snprintf(buf, tam, "valor J%d %s J%d = %d", e.jugador + 1, s_etiqueta(def, e.contador),
                 e.rival + 1, e.valor);
      } else {
        snprintf(buf, tam, "valor J%d %s = %d", e.jugador + 1, s_etiqueta(def, e.contador), e.valor);
      }
      break;
    case TipoEvento::Marcador: {
      // Paso 71: "MONARCA a J2 (de J1)", "DIA Y NOCHE = NOCHE", "BENDICION J3 si".
      const char *nombre = s_marcador(def, e.contador);
      const TipoMarcador t = e.contador >= 0 && e.contador < def.n_marcadores && e.contador < MARCADORES_MAX
                                 ? def.marcadores[e.contador].tipo
                                 : TipoMarcador::Marca;
      switch (t) {
        case TipoMarcador::Marca: {
          char a[8] = "nadie", de[16] = "";   // "J4", " (de J4)"
          if (e.jugador >= 0) snprintf(a, sizeof a, "J%d", e.jugador + 1);
          if (e.rival >= 0) snprintf(de, sizeof de, " (de J%d)", e.rival + 1);
          snprintf(buf, tam, "%s a %s%s, %s", nombre, a, de, cuando);
          break;
        }
        case TipoMarcador::Estado: {
          const DefMarcador &dm = def.marcadores[e.contador];
          const char *v = e.valor >= 0 && e.valor < dm.n_valores ? juego_texto(dm.valores[e.valor].nombre) : "nada";
          snprintf(buf, tam, "%s = %s, %s", nombre, v, cuando);
          break;
        }
        case TipoMarcador::SiNo:
          snprintf(buf, tam, "%s J%d %s, %s", nombre, e.jugador + 1, e.valor ? "si" : "no", cuando);
          break;
      }
      break;
    }
  }
  return usados;
}
