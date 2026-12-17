// prueba_protocolo.cpp — Pruebas de app/protocolo en el PC: repite las conversaciones de
// referencia (protocolo/conversaciones/*.txt, docs/protocol.md) contra una placa falsa y
// compara lo que contesta con lo que dicen, y prueba las piezas sueltas (el lector de líneas,
// la cola de salida, el escritor).
// Se compila y ejecuta con pruebas/ejecutar.sh.
//
// La placa falsa usa lo mismo que la de verdad para lo que no es hardware: el catálogo
// (catalogo_evaluar, catalogo_decidir), la Partida, las fichas del historial y los nombres. Lo
// que hace el .ino con la rueda y PASAR lo imita aquí lo justo para el directo: un grupo de
// giros sale como un "change" con el segundo en que empezó, al pasar los segundos; y, desde el
// paso 71, un marcador cambia como en el gestor: su "marker" y detrás lo que suma, con el mismo t.
// Los scrolls (0.78.0) los guarda en memoria, decidiendo con scroll_decidir como la de verdad; al
// borrar un juego borra sus scrolls.
// Al comparar, como dice protocolo/README.md: el "message" de los errores no cuenta, y la
// "version" de orbe.version es la de este firmware.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "app/config_partida.h"
#include "app/crc32.h"
#include "app/json.h"
#include "app/juego_json.h"
#include "app/juego_validar.h"
#include "app/log.h"
#include "app/marcadores.h"
#include "app/partida.h"
#include "app/protocolo.h"
#include "app/scrolls.h"
#include "app/version.h"
#include "ui/aspecto_contador.h"

#include "comprobar.h"

static const char *validar_aspecto(const DefinicionJuego &def, int &contador,
                                   int &marcador) {
  const ErrorAspecto a = aspecto_validar(def);
  contador = a.contador;
  marcador = a.marcador;
  return a.vale() ? nullptr : aspecto_regla_nombre(a.regla);
}

static std::string leer_fichero(const std::string &ruta) {
  std::ifstream f(ruta, std::ios::binary);
  std::stringstream s;
  s << f.rdbuf();
  return s.str();
}

// El JSON sin espacios (como lo manda la web: el tamaño de las conversaciones es este).
static std::string compactar(const std::string &json) {
  JsonDocument doc;
  deserializeJson(doc, json.data(), json.size());
  char buf[JUEGO_JSON_MAX + 1];
  const size_t n = serializeJson(doc, buf, sizeof buf);
  return std::string(buf, n);
}

class PlacaFalsa : public PlacaProtocolo {
public:
  PlacaFalsa() {
    log_iniciar(bufer_log_, sizeof bufer_log_);   // paso 76: cada conversación empieza sin líneas
    trabajo_ = std::make_unique<JuegoCargado>();
    activo_cargado_ = std::make_unique<JuegoCargado>();
  }
  Protocolo *proto = nullptr;

  // --- Las acciones (@) ---
  bool accion(const std::string &linea) {
    std::istringstream s(linea);
    std::string que, arg;
    s >> que >> arg;
    if (que == "juego") {
      const std::string json = compactar(leer_fichero(arg));
      EntradaCatalogo e;
      DetalleFallo d;
      catalogo_evaluar(json.data(), json.size(), nullptr, validar_aspecto, *trabajo_, e, d);
      if (!e.vale()) return false;
      catalogo_poner(cat_, e);
      juegos_[e.id] = json;
      if (activo_.empty()) {
        activo_ = e.id;
        juego_leer_json(json.data(), json.size(), *activo_cargado_);
      }
      return true;
    }
    if (que == "log") {
      // Paso 76: «@ log <info|warn|error> <area> <texto…>»: la placa escribe esa línea en su log
      // (y, si hay log.start, sale como log.event: una vuelta de atender()).
      std::string nivel, area, texto;
      std::istringstream t(linea);
      t >> que >> nivel >> area;
      std::getline(t >> std::ws, texto);
      const NivelLog n = nivel == "error" ? NivelLog::Error
                         : nivel == "warn" ? NivelLog::Aviso
                                           : NivelLog::Info;
      log_escribir(n, area.c_str(), "%s", texto.c_str());
      proto->atender(0);
      return true;
    }
    if (que == "historial") {
      const std::string datos = leer_fichero(arg);
      JsonDocument doc;
      deserializeJson(doc, datos.data(), datos.find('\n'));
      partidas_[doc["n"].as<uint32_t>()] = datos;
      return true;
    }
    if (que == "partida") {
      if (activo_.empty()) return false;
      const DefinicionJuego &def = activo_cargado_->def;
      ConfigPartida c = config_de_serie(def);
      partida_ = std::make_unique<Partida>(def, c);
      turnos_ = EstadoTurnos{};
      if (c.turnos) {
        turnos_.empezo = 0;
        turnos_.juega = 0;
        turnos_.numero = 1;
      }
      sel_ = SelDirecto{0, partida_->principal().indice, -1};
      marcadores_reiniciar(def, marcas_);
      reloj_ = 0;
      inicio_turno_ = 0;
      grupo_ = false;
      return true;
    }
    if (que == "rueda") {
      if (!partida_) return false;
      const int n = std::stoi(arg);
      if (!grupo_) {
        grupo_ = true;
        grupo_t_ = reloj_;
        grupo_d_ = 0;
      }
      partida_->sumar(sel_.jugador, Contador{sel_.contador, sel_.rival}, n);
      grupo_d_ += n;
      return true;
    }
    if (que == "segundos") {
      cerrar_grupo();
      reloj_ += (uint32_t)std::stoi(arg);
      turnos_.partida_s = reloj_;
      return true;
    }
    if (que == "marcador") {
      // Paso 71: «@ marcador <id> [p]». Una marca pasa a p (sin p, a nadie); un estado, al valor
      // siguiente; un sí/no de p cambia. Si el marcador estaba en NO, lo pone en SÍ (como elegirlo
      // en FORMATO › CONTADORES antes de empezar): así vale con la config de serie.
      if (!partida_) return false;
      const DefinicionJuego &def = activo_cargado_->def;
      const int m = juego_marcador(def, arg.c_str());
      if (m < 0) return false;
      int j = -1;
      if (s >> j) {
        if (j < 0 || j >= partida_->jugadores()) return false;
      }
      cerrar_grupo();
      if (!config_marcador_activo(def, partida_->config(), m)) {
        ConfigPartida c = partida_->config();
        c.marcadores = (uint8_t)(c.marcadores | (1u << m));
        Partida nueva(def, c);
        for (int q = 0; q < partida_->jugadores(); q++) nueva.restaurar(q, partida_->jugador(q).estado());
        *partida_ = nueva;
      }
      Evento e;
      e.tipo = TipoEvento::Marcador;
      e.contador = (int8_t)m;
      e.valor = -1;
      e.t_s = reloj_;
      e.turno = (uint16_t)(turnos_.numero > 0 ? turnos_.numero : 0);
      const DefMarcador &dm = def.marcadores[m];
      switch (dm.tipo) {
        case TipoMarcador::Marca: {
          const int antes = marcadores_dueno(def, marcas_, m);
          if (!marcadores_pasar(def, marcas_, m, j)) return false;
          e.jugador = (int8_t)j;
          e.rival = (int8_t)antes;
          proto->evento(e);
          // Lo que suma (Catán): −valor al de antes y +valor al nuevo, dos "change" sin "o".
          const int k = juego_contador(def, dm.suma.contador);
          if (k >= 0 && dm.suma.valor > 0) {
            for (const auto &[q, d] : {std::pair<int, int>{antes, -dm.suma.valor}, {j, dm.suma.valor}}) {
              if (q < 0) continue;
              const int v0 = partida_->valor(q, Contador{k, -1});
              partida_->sumar(q, Contador{k, -1}, d);
              Evento c;
              c.tipo = TipoEvento::Cambio;
              c.jugador = (int8_t)q;
              c.contador = (int8_t)k;
              c.delta = partida_->valor(q, Contador{k, -1}) - v0;
              c.valor = (int16_t)partida_->valor(q, Contador{k, -1});
              c.t_s = e.t_s;
              c.turno = e.turno;
              if (c.delta != 0) proto->evento(c);
            }
          }
          return true;
        }
        case TipoMarcador::Estado:
          // El valor siguiente (el selector del gestor elige otro; aquí, la acción @ cicla).
          if (!marcadores_poner_valor(def, marcas_, m,
                                      (marcadores_valor(def, marcas_, m) + 1) %
                                          def.marcadores[m].n_valores)) {
            return false;
          }
          e.valor = (int16_t)marcadores_valor(def, marcas_, m);
          proto->evento(e);
          return true;
        case TipoMarcador::SiNo:
          if (j < 0 || !marcadores_alternar(def, marcas_, m, j)) return false;
          e.jugador = (int8_t)j;
          e.valor = marcadores_tiene(def, marcas_, m, j) ? 1 : 0;
          proto->evento(e);
          return true;
      }
      return false;
    }
    if (que == "dado") {
      // Paso 74.8: «@ dado <caras> <v1> [v2 …]»: una tirada de uno a cuatro dados, tal como sale
      // del .ino (directo_tirada).
      int valores[DADOS_MAX];
      int n = 0, v = 0;
      while (n < DADOS_MAX && s >> v) valores[n++] = v;
      if (n == 0) return false;
      proto->evento_dado(std::stoi(arg), n, valores);
      return true;
    }
    if (que == "pasar") {
      if (!partida_ || turnos_.juega == TURNOS_NINGUNO) return false;
      cerrar_grupo();
      turnos_.juega = (turnos_.juega + 1) % partida_->jugadores();
      turnos_.numero++;
      Evento e;
      e.tipo = TipoEvento::Pasar;
      e.jugador = (int8_t)turnos_.juega;
      e.delta = (int32_t)(reloj_ - inicio_turno_);
      e.t_s = reloj_;
      e.turno = (uint16_t)turnos_.numero;
      inicio_turno_ = reloj_;
      proto->evento(e);
      sel_ = SelDirecto{turnos_.juega, partida_->principal().indice, -1};
      proto->evento_sel(sel_);
      return true;
    }
    return false;
  }

  // --- PlacaProtocolo ---
  const CatalogoJuegos &catalogo() override { return cat_; }
  const char *juego_activo() override { return activo_.empty() ? nullptr : activo_.c_str(); }
  bool partida_en_curso() override { return false; }
  char *pedir_bufer(size_t bytes) override { return new char[bytes]; }
  void soltar_bufer(char *b) override { delete[] b; }
  FalloOrbe guardar_juego(const char *json, size_t n, EntradaCatalogo &e, DetalleFallo &d,
                          Recepcion &decision) override {
    catalogo_evaluar(json, n, nullptr, validar_aspecto, *trabajo_, e, d);
    if (!e.vale()) return FalloOrbe::Ninguno;
    decision = catalogo_decidir(cat_, e.id, e.huella);
    if (decision == Recepcion::Nuevo || decision == Recepcion::Sustituye) {
      catalogo_poner(cat_, e);
      juegos_[e.id] = std::string(json, n);
    }
    return FalloOrbe::Ninguno;
  }
  void juego_recibido(const EntradaCatalogo &, Recepcion) override { recibidos_++; }
  FalloOrbe borrar_juego(const char *id) override {
    if (catalogo_buscar(cat_, id) < 0) return FalloOrbe::NoExiste;
    catalogo_quitar(cat_, id);
    juegos_.erase(id);
    scrolls_.erase(id);   // borrar un juego borra sus scrolls
    return FalloOrbe::Ninguno;
  }
  FalloOrbe leer_juego(const char *id, uint32_t offset, char *datos, size_t max, size_t &leidos,
                       uint32_t &total) override {
    const auto it = juegos_.find(id);
    if (it == juegos_.end()) return FalloOrbe::NoExiste;
    total = (uint32_t)it->second.size();
    if (offset > total) return FalloOrbe::Offset;
    leidos = std::min(max, (size_t)(total - offset));
    memcpy(datos, it->second.data() + offset, leidos);
    return FalloOrbe::Ninguno;
  }
  void historial_al_dia() override {}
  int partidas(uint32_t *lista, int max) override {
    int k = 0;
    for (const auto &[n, d] : partidas_) {
      if (k < max) lista[k++] = n;
    }
    return k;
  }
  uint32_t partida_activa() override { return 0; }
  bool ficha_partida(uint32_t n, FichaPartida &f) override {
    const auto it = partidas_.find(n);
    if (it == partidas_.end()) return false;
    static Historial lector;
    return protocolo_ficha(n, it->second.data(), it->second.size(), lector, f);
  }
  FalloOrbe leer_partida(uint32_t n, uint32_t offset, char *datos, size_t max, size_t &leidos,
                         uint32_t &total) override {
    const auto it = partidas_.find(n);
    if (it == partidas_.end()) return FalloOrbe::NoExiste;
    total = (uint32_t)it->second.size();
    if (offset > total) return FalloOrbe::Offset;
    leidos = std::min(max, (size_t)(total - offset));
    memcpy(datos, it->second.data() + offset, leidos);
    return FalloOrbe::Ninguno;
  }
  FalloOrbe olvidar_partida(uint32_t n) override {
    if (partidas_.erase(n) == 0) return FalloOrbe::NoExiste;
    return FalloOrbe::Ninguno;
  }
  bool bateria(EstadoBateria &e, uint32_t &mv) override {
    e = EstadoBateria{};
    e.conocido = true;
    e.porcentaje = 93;
    mv = 4030;
    return true;
  }
  void nombres(char (&config)[NOMBRES_JUGADORES][NOMBRE_TAM], NombresRecientes &r) override {
    memcpy(config, nombres_, sizeof nombres_);
    r = recientes_;
  }
  bool nombre_cabe(const char *) override { return true; }
  void poner_nombre(int p, const char *nombre) override {
    nombre_copiar(nombres_[p], nombre);
    if (nombre[0] != '\0') nombres_recordar(recientes_, nombre);
  }
  void colores(uint8_t (&config)[NOMBRES_JUGADORES]) override {
    for (int j = 0; j < NOMBRES_JUGADORES; j++) config[j] = colores_[j];
  }
  void poner_color(int p, int color) override {
    for (int k = 0; k < NOMBRES_JUGADORES; k++) {
      if (k != p && colores_[k] == color) colores_[k] = colores_[p];
    }
    colores_[p] = (uint8_t)color;
  }
  bool tiene_ble() override { return true; }   // paso 77: la conversación enseña "ble"
  const char *modelo() override { return "s3-knob-lcd-1.8"; }   // y "board", el de la S3
  bool tiene_impresora() override { return true; }   // 0.78.0: y "print"
  FalloOrbe scrolls(const char *juego, ListaScrolls &l) override {
    l = ListaScrolls{};
    if (catalogo_buscar(cat_, juego) < 0) return FalloOrbe::NoExiste;
    for (const auto &[id, sc] : scrolls_[juego]) {
      if (l.n >= SCROLLS_MAX) break;
      FichaScroll &f = l.s[l.n++];
      std::snprintf(f.id, sizeof f.id, "%s", id.c_str());
      f.vale = true;
      f.cab = sc.cab;
      f.bytes = (uint32_t)sc.datos.size();
      f.fichero = SCROLL_CABECERA_TAM + f.bytes;
      // 0.83.0: con campos, cuántos (el primer byte de la META, tras u16 M), como scrolls_ficha.
      if (sc.cab.version == SCROLL_VERSION_CAMPOS && sc.datos.size() > 2) {
        f.campos = (uint8_t)sc.datos[2];
      }
    }
    return FalloOrbe::Ninguno;
  }
  FalloOrbe guardar_scroll(const char *juego, const char *id, const CabeceraScroll &c,
                           const uint8_t *datos, size_t n, DecisionScroll &decision) override {
    ListaScrolls l;
    const FalloOrbe f = scrolls(juego, l);
    if (f != FalloOrbe::Ninguno) return f;
    decision = scroll_decidir(l, id, c, (uint32_t)n);
    if (decision == DecisionScroll::Nuevo || decision == DecisionScroll::Sustituye) {
      scrolls_[juego][id] = ScrollFalso{c, std::string(reinterpret_cast<const char *>(datos), n)};
    }
    return FalloOrbe::Ninguno;
  }
  FalloOrbe borrar_scroll(const char *juego, const char *id) override {
    const auto it = scrolls_.find(juego);
    if (it == scrolls_.end() || it->second.erase(id) == 0) return FalloOrbe::NoExiste;
    return FalloOrbe::Ninguno;
  }
  bool foto(FotoDirecto &f) override {
    if (!partida_) return false;
    f.partida = partida_.get();
    f.turnos = turnos_;
    if (f.turnos.juega != TURNOS_NINGUNO) f.turnos.turno_s = reloj_ - inicio_turno_;
    f.partida_s = reloj_;
    f.pantalla = PantallaDirecto::Partida;
    f.sel = sel_;
    f.marcas = &marcas_;
    return true;
  }

  int recibidos_ = 0;

private:
  char bufer_log_[LOG_BUFER_TAM];
  void cerrar_grupo() {
    if (!grupo_) return;
    grupo_ = false;
    if (grupo_d_ == 0) return;
    Evento e;
    e.tipo = TipoEvento::Cambio;
    e.jugador = (int8_t)sel_.jugador;
    e.contador = (int8_t)sel_.contador;
    e.rival = (int8_t)sel_.rival;
    e.delta = grupo_d_;
    e.valor = (int16_t)partida_->valor(sel_.jugador, Contador{sel_.contador, sel_.rival});
    e.t_s = grupo_t_;
    e.turno = (uint16_t)(turnos_.numero > 0 ? turnos_.numero : 0);
    proto->evento(e);
  }

  std::unique_ptr<JuegoCargado> trabajo_;
  std::unique_ptr<JuegoCargado> activo_cargado_;
  CatalogoJuegos cat_;
  std::map<std::string, std::string> juegos_;
  struct ScrollFalso {
    CabeceraScroll cab;
    std::string datos;
  };
  std::map<std::string, std::map<std::string, ScrollFalso>> scrolls_;   // juego → id → scroll
  std::string activo_;
  std::map<uint32_t, std::string> partidas_;
  char nombres_[NOMBRES_JUGADORES][NOMBRE_TAM] = {};
  uint8_t colores_[NOMBRES_JUGADORES] = {0, 1, 2, 3};
  NombresRecientes recientes_;
  std::unique_ptr<Partida> partida_;
  EstadoMarcadores marcas_;
  EstadoTurnos turnos_;
  SelDirecto sel_;
  uint32_t reloj_ = 0;
  uint32_t inicio_turno_ = 0;
  bool grupo_ = false;
  uint32_t grupo_t_ = 0;
  int grupo_d_ = 0;
};

// --- Comparar JSON -----------------------------------------------------------------------

static bool igual_json(JsonVariantConst a, JsonVariantConst b) {
  if (a.is<JsonObjectConst>()) {
    if (!b.is<JsonObjectConst>()) return false;
    const JsonObjectConst oa = a.as<JsonObjectConst>(), ob = b.as<JsonObjectConst>();
    if (oa.size() != ob.size()) return false;
    for (JsonPairConst kv : oa) {
      bool esta = false;
      for (JsonPairConst kw : ob) esta = esta || kw.key() == kv.key();
      if (!esta || !igual_json(kv.value(), ob[kv.key()])) return false;
    }
    return true;
  }
  if (a.is<JsonArrayConst>()) {
    if (!b.is<JsonArrayConst>()) return false;
    const JsonArrayConst xa = a.as<JsonArrayConst>(), xb = b.as<JsonArrayConst>();
    if (xa.size() != xb.size()) return false;
    for (size_t i = 0; i < xa.size(); i++) {
      if (!igual_json(xa[i], xb[i])) return false;
    }
    return true;
  }
  if (a.isNull()) return b.isNull();
  if (a.is<bool>()) return b.is<bool>() && a.as<bool>() == b.as<bool>();
  if (a.is<long long>()) return b.is<long long>() && a.as<long long>() == b.as<long long>();
  if (a.is<JsonString>()) return b.is<JsonString>() && a.as<JsonString>() == b.as<JsonString>();
  return false;
}

// Lo que no se compara: el "message" de los errores y la "version" de orbe.version.
static void normalizar(JsonDocument &d) {
  if (d["error"].is<JsonObject>()) d["error"].remove("message");
  if (d["result"]["protocol"].is<int>() && d["result"]["version"].is<const char *>()) {
    d["result"]["version"] = ORBE_VERSION;
  }
}

static int s_fallos_conversacion = 0;

// Con REHACER_CONVERSACIONES=1 en el entorno (paso 68), cada conversación se reescribe con lo
// que dice la placa en lugar de lo esperado (las líneas «← »): para cuando cambia algo a
// propósito (una versión, el historial de ejemplo). Luego hay que mirar el diff a mano.
static bool s_rehacer = false;
static std::vector<std::string> s_dichas;   // lo que dijo la placa en el último paso

static void comparar(const std::string &ruta, int linea, const std::vector<std::string> &esperadas,
                     ColaSalida &cola) {
  std::vector<std::string> salidas;
  static char buf[PROTOCOLO_COLA_TAM];
  for (size_t n; (n = cola.siguiente(buf, sizeof buf)) > 0; cola.quitar()) {
    std::string s(buf, n);
    if (!s.empty() && s.back() == '\n') s.pop_back();
    else std::printf("  %s:%d: una línea de la placa sin '\\n'\n", ruta.c_str(), linea);
    salidas.push_back(s);
  }
  s_dichas = salidas;
  if (s_rehacer) return;
  bool bien = salidas.size() == esperadas.size();
  for (size_t i = 0; bien && i < salidas.size(); i++) {
    JsonDocument a, b;
    const bool ja = deserializeJson(a, salidas[i]) == DeserializationError::Ok;
    const bool jb = deserializeJson(b, esperadas[i]) == DeserializationError::Ok;
    if (!ja || !jb) {
      bien = false;
      break;
    }
    normalizar(a);
    normalizar(b);
    bien = igual_json(a.as<JsonVariantConst>(), b.as<JsonVariantConst>());
  }
  COMPROBAR(bien);
  if (!bien) {
    s_fallos_conversacion++;
    std::printf("  %s:%d: la placa no dice lo esperado\n", ruta.c_str(), linea);
    for (const auto &e : esperadas) std::printf("    espera: %.300s\n", e.c_str());
    for (const auto &s : salidas) std::printf("    dice:   %.300s\n", s.c_str());
  }
}

static void repetir(const std::string &ruta) {
  PlacaFalsa placa;
  static Protocolo *proto_mem = nullptr;
  delete proto_mem;   // Protocolo es grande: en el montón
  proto_mem = new Protocolo(placa);
  Protocolo &proto = *proto_mem;
  placa.proto = &proto;
  std::istringstream f(leer_fichero(ruta));
  std::string l;
  std::vector<std::string> esperadas;
  int n = 0, desde = 0;
  uint32_t ahora = 1000;
  // Al rehacer: el fichero nuevo, con lo dicho en lugar de lo esperado de cada paso.
  std::string nuevo;
  bool por_poner = false;   // lo dicho del paso anterior aún no está en nuevo
  std::string detras;       // los comentarios y líneas en blanco que van detrás de lo dicho
  const auto paso = [&](int k) {
    comparar(ruta, desde, esperadas, proto.salida());
    if (por_poner) {
      for (const auto &d : s_dichas) nuevo += "← " + d + "\n";
      por_poner = false;
    }
    nuevo += detras;
    detras.clear();
    esperadas.clear();
    desde = k;
  };
  while (std::getline(f, l)) {
    n++;
    if (l.empty() || l[0] == '#') {
      (por_poner ? detras : nuevo) += l + "\n";
      continue;
    }
    if (l.rfind("← ", 0) == 0) {
      esperadas.push_back(l.substr(strlen("← ")));
      continue;
    }
    paso(n);
    nuevo += l + "\n";
    por_poner = true;
    if (l.rfind("@ ", 0) == 0) {
      const bool ok = placa.accion(l.substr(2));
      COMPROBAR(ok);
      if (!ok) std::printf("  %s:%d: no sé hacer «%s»\n", ruta.c_str(), n, l.c_str());
    } else if (l.rfind("→ ", 0) == 0) {
      const std::string m = l.substr(strlen("→ ")) + "\n";
      for (char c : m) proto.recibir(c, ahora);
      for (int i = 0; i < 100; i++) proto.atender(ahora);   // history.list, ficha a ficha
      ahora += 10;
    } else {
      COMPROBAR(false);
      std::printf("  %s:%d: línea que no entiendo\n", ruta.c_str(), n);
    }
  }
  paso(n);
  if (s_rehacer) {
    FILE *w = std::fopen(ruta.c_str(), "wb");
    if (w != nullptr) {
      std::fwrite(nuevo.data(), 1, nuevo.size(), w);
      std::fclose(w);
    }
  }
}

static void prueba_conversaciones() {
  std::vector<std::string> rutas;
  for (const auto &e : std::filesystem::directory_iterator("protocolo/conversaciones")) {
    if (e.path().extension() == ".txt") rutas.push_back(e.path().string());
  }
  std::sort(rutas.begin(), rutas.end());
  COMPROBAR(rutas.size() >= 9);
  for (const auto &r : rutas) repetir(r);
  std::printf("  %zu conversaciones, %d con fallos\n", rutas.size(), s_fallos_conversacion);
}

// --- Las piezas sueltas ------------------------------------------------------------------

static std::string lineas(LectorLineas &l, const std::string &texto) {
  std::string r;
  for (char c : texto) {
    if (l.recibir(c)) {
      if (!r.empty()) r += '|';
      r += l.larga() ? std::string("<larga>") : std::string(l.linea(), l.largo());
    }
  }
  return r;
}

static void prueba_lector() {
  LectorLineas l;
  COMPROBAR(lineas(l, "{\"a\":1}\n") == "{\"a\":1}");
  COMPROBAR(lineas(l, "uno\r\ndos\n\n\ntres\n") == "uno|dos|tres");
  COMPROBAR(lineas(l, "sin fin") == "");
  COMPROBAR(lineas(l, "\n") == "sin fin");
  const std::string justa(PROTOCOLO_LINEA_MAX, 'x');
  COMPROBAR(lineas(l, justa + "\n") == justa);
  COMPROBAR(lineas(l, justa + "y\nbien\n") == "<larga>|bien");
}

// Paso 77: descartar_linea() tira lo que lleva la línea en curso (el transporte se fue a medias):
// la siguiente petición no se pega a ello. Y "ble" sale en orbe.version solo si la placa tiene BLE.
static void prueba_descartar_linea() {
  PlacaFalsa placa;
  static Protocolo *mem = nullptr;
  delete mem;
  mem = new Protocolo(placa);
  Protocolo &proto = *mem;
  placa.proto = &proto;
  static char buf[PROTOCOLO_COLA_TAM];
  const std::string peticion = "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"orbe.version\"}";
  // Media petición, descartada, y una entera: contesta una vez y bien.
  for (char c : peticion.substr(0, 20)) proto.recibir(c, 0);
  proto.descartar_linea();
  for (char c : peticion + "\n") proto.recibir(c, 0);
  proto.atender(0);
  size_t n = proto.salida().siguiente(buf, sizeof buf);
  COMPROBAR(n > 0);
  const std::string r(buf, n);
  COMPROBAR(r.find("\"id\":7") != std::string::npos && r.find("\"ble\":true") != std::string::npos);
  proto.salida().quitar();
  COMPROBAR(proto.salida().vacia());
  // Sin descartar, los restos se pegarían y no habría una respuesta buena (una de error: -32700).
  for (char c : peticion.substr(0, 20)) proto.recibir(c, 0);
  for (char c : peticion + "\n") proto.recibir(c, 0);
  proto.atender(0);
  n = proto.salida().siguiente(buf, sizeof buf);
  COMPROBAR(n > 0 && std::string(buf, n).find("\"error\"") != std::string::npos);
  proto.salida().quitar();
  // Descartar sin nada a medias no hace nada.
  proto.descartar_linea();
  for (char c : peticion + "\n") proto.recibir(c, 0);
  proto.atender(0);
  COMPROBAR(proto.salida().siguiente(buf, sizeof buf) > 0);
}

static void prueba_cola() {
  static ColaSalida c;
  char b[64];
  COMPROBAR(c.vacia() && c.siguiente(b, sizeof b) == 0);
  COMPROBAR(c.poner("uno\n", 4));
  COMPROBAR(c.poner("dos\n", 4));
  COMPROBAR(c.siguiente(b, sizeof b) == 4 && std::memcmp(b, "uno\n", 4) == 0);
  c.quitar();
  COMPROBAR(c.siguiente(b, sizeof b) == 4 && std::memcmp(b, "dos\n", 4) == 0);
  c.quitar();
  COMPROBAR(c.vacia());
  // Dando la vuelta al anillo, las líneas salen enteras y en orden.
  const std::string larga(3000, 'z');
  static char g[4000];
  for (int i = 0; i < 10; i++) {
    COMPROBAR(c.poner(larga.data(), larga.size()));
    COMPROBAR(c.siguiente(g, sizeof g) == larga.size() && std::string(g, larga.size()) == larga);
    c.quitar();
  }
  // La reserva: un evento no entra si deja menos libre.
  COMPROBAR(c.poner(larga.data(), larga.size()));
  COMPROBAR(!c.poner(larga.data(), larga.size(), PROTOCOLO_RESERVA));
  // Sin reserva, hasta llenarla (paso 71: 10240 bytes, tres de 3000).
  COMPROBAR(c.poner(larga.data(), larga.size()));
  COMPROBAR(c.poner(larga.data(), larga.size()));
  COMPROBAR(!c.poner(larga.data(), larga.size()));   // ya no cabe
}

static void prueba_escritor() {
  char b[64];
  EscritorJson w(b, sizeof b);
  w.cadena("a\"b\\c\n\x01");
  COMPROBAR(w.ok() && std::string(b) == "\"a\\\"b\\\\c\\n\\u0001\"");
  EscritorJson chico(b, 4);
  chico.texto("12345");
  COMPROBAR(!chico.ok());
}

// El "state" a mitad de un turno y en el fin (directo 2): el turno con el segundo en que empezó,
// el reloj de la partida y el resultado. Las conversaciones solo lo ven con la partida en marcha.
static void prueba_foto() {
  static JuegoCargado juego;
  const std::string json = compactar(leer_fichero("pruebas/juegos/es/magic.json"));
  COMPROBAR(juego_leer_json(json.data(), json.size(), juego).vale());
  Partida p(juego.def, config_de_serie(juego.def));
  FotoDirecto f;
  f.partida = &p;
  f.turnos.empezo = 0;
  f.turnos.juega = 1;
  f.turnos.numero = 3;
  f.turnos.partida_s = 100;
  f.turnos.turno_s = 30;
  f.partida_s = 100;
  static char b[PROTOCOLO_LINEA_MAX * 4];
  EscritorJson w(b, sizeof b);
  protocolo_escribir_foto(w, f);
  COMPROBAR(w.ok());
  std::string s(b);
  COMPROBAR(s.find("\"turn\":{\"p\":1,\"n\":3,\"t\":70},\"end\":null,\"t\":100,\"screen\":\"game\"") != std::string::npos);
  // El icono y el tono de cada contador (0.68.1), por su nombre, detrás de table_label.
  COMPROBAR(s.find("\"table_label\":\"VIDAS\",\"icon\":\"heart\",\"tone\":\"neutral\",\"enabled\":true") != std::string::npos);
  COMPROBAR(s.find("\"table_label\":\"CMDR\",\"icon\":\"crown\",\"tone\":\"commander\",") != std::string::npos);
  // En el fin: gana J3 por la meta; sin turnos, "turn": null y el reloj igual.
  f.turnos = EstadoTurnos{};
  f.pantalla = PantallaDirecto::Fin;
  f.fin = ResultadoPartida{EstadoPartida::Gana, 2, CausaFin::Meta};
  EscritorJson w2(b, sizeof b);
  protocolo_escribir_foto(w2, f);
  s = b;
  COMPROBAR(s.find("\"turn\":null,\"end\":{\"result\":\"win\",\"p\":2,\"cause\":\"goal\"},\"t\":100,\"screen\":\"end\"") != std::string::npos);
  f.fin = ResultadoPartida{EstadoPartida::Empate, -1, CausaFin::EnPie};
  EscritorJson w3(b, sizeof b);
  protocolo_escribir_foto(w3, f);
  s = b;
  COMPROBAR(s.find("\"end\":{\"result\":\"draw\",\"cause\":\"last_standing\"}") != std::string::npos);
}

// El nombre más largo de los iconos o de los tonos.
static std::string mas_largo(const char *(*nombre)(int), int n) {
  std::string r;
  for (int i = 0; i < n; i++) {
    if (std::strlen(nombre(i)) > r.size()) r = nombre(i);
  }
  return r;
}

// El "state" más grande que puede salir (0.68.1): tiene que caber como evento en la cola vacía
// dejando la reserva (PROTOCOLO_EVENTO_MAX), o el directo no podría ponerse al día tras perder un
// evento. Con un juego que solo tiene que leerse (no publicable): 6 contadores, el principal y
// 5 por rival (los que más escriben), textos y nombre al máximo y de comillas (escapadas, el
// doble), ids de 15, el icono y el tono más largos; 4 jugadores con nombres de 7, todos fuera,
// cada casilla por rival a −99, relojes al máximo, el fin y el "sel" con "by".
// Paso 71: y con marcadores, contadores + marcadores <= 8 (ReglaJuego::RadialSlots): 6 + 2 y 4 + 4.
// Los marcadores, estados de 4 valores (los que más escriben), con nombres de comillas, en NO
// ("false" y, en "marks", null) y con "order".
static void prueba_foto_mayor(int n_contadores, int n_marcadores);
static void prueba_foto_mayor() {
  prueba_foto_mayor(CONTADORES_MAX, 0);
  prueba_foto_mayor(CONTADORES_MAX, 2);
  prueba_foto_mayor(4, MARCADORES_MAX);
}

static void prueba_foto_mayor(int n_contadores, int n_marcadores) {
  JsonDocument doc;
  const std::string base = leer_fichero("pruebas/juegos/es/magic.json");
  COMPROBAR(deserializeJson(doc, base) == DeserializationError::Ok);
  doc.remove("presets");
  doc["name"] = std::string(JUEGO_NOMBRE_MAX, '"');
  const std::string icono = mas_largo(aspecto_icono_nombre, ASPECTO_ICONOS);
  const std::string tono = mas_largo(aspecto_tono_nombre, ASPECTO_TONOS);
  JsonArray cs = doc["counters"].as<JsonArray>();
  JsonDocument rival;
  rival.set(cs[3]);   // el comandante, sin su efecto
  rival.remove("effects");
  rival["range"]["min"] = -99;   // "-99" escribe más que "99"
  while (cs.size() > 1) cs.remove(cs.size() - 1);
  for (int k = 1; k < n_contadores; k++) cs.add(rival.as<JsonVariantConst>());
  for (int k = 0; k < n_contadores; k++) {
    JsonObject c = cs[k];
    std::string id(JUEGO_ID_MAX - 1, 'a');
    c["id"] = id + (char)('0' + k);
    c["name"] = std::string(JUEGO_TEXTO_MAX, '"');
    c["table_label"] = std::string(JUEGO_TEXTO_MAX, '"');
    c["icon"] = icono;
    c["tone"] = tono;
  }
  doc.remove("markers");
  JsonArray orden = doc["order"].to<JsonArray>();
  for (int k = 0; k < n_contadores; k++) orden.add(cs[k]["id"]);
  if (n_marcadores > 0) {
    JsonArray ms = doc["markers"].to<JsonArray>();
    for (int m = 0; m < n_marcadores; m++) {
      JsonObject x = ms.add<JsonObject>();
      x["id"] = std::string(JUEGO_ID_MAX - 1, 'b') + (char)('0' + m);
      x["type"] = "state";
      x["name"] = std::string(JUEGO_TEXTO_MAX, '"');
      JsonArray vs = x["values"].to<JsonArray>();
      for (int k = 0; k < MARCADOR_VALORES_MAX; k++) {
        JsonObject v = vs.add<JsonObject>();
        v["name"] = std::string(JUEGO_TEXTO_MAX, '"');
        v["icon"] = icono;
        v["tone"] = tono;
      }
      x["setting"]["type"] = "toggle";
      x["setting"]["default"] = false;
      orden.add(x["id"]);
    }
  }
  static char json[JUEGO_JSON_MAX + 1];
  const size_t n = serializeJson(doc, json, sizeof json);
  static JuegoCargado juego;
  COMPROBAR(juego_leer_json(json, n, juego).vale());
  COMPROBAR(juego.def.n_contadores == n_contadores && juego.def.n_marcadores == n_marcadores);
  ConfigPartida cfg = config_de_serie(juego.def);
  cfg.jugadores = JUGADORES_MAX;
  cfg.turnos = false;   // "false" escribe más que "true"
  for (int j = 0; j < JUGADORES_MAX; j++) {
    nombre_copiar(cfg.nombres[j], std::string(NOMBRE_LETRAS_MAX, 'W').c_str());
    cfg.colores[j] = 7;
  }
  Partida p(juego.def, cfg);
  for (int j = 0; j < JUGADORES_MAX; j++) {
    for (int k = 1; k < n_contadores; k++) {
      for (int r = 0; r < JUGADORES_MAX; r++) {
        if (r != j) p.sumar(j, Contador{k, r}, -9999);   // a −99
      }
    }
    p.sumar(j, Contador{0, -1}, -9999);   // a −99: fuera
  }
  for (int k = 0; k < n_contadores; k++) COMPROBAR(p.contador_activo(k));
  FotoDirecto f;
  f.partida = &p;
  f.turnos.empezo = 0;
  f.turnos.juega = JUGADORES_MAX - 1;
  f.turnos.numero = TURNOS_NUMERO_MAX;
  f.turnos.partida_s = UINT32_MAX;
  f.turnos.turno_s = 0;
  f.partida_s = UINT32_MAX;
  f.fin = ResultadoPartida{EstadoPartida::Gana, JUGADORES_MAX - 1, CausaFin::EnPie};
  f.pantalla = PantallaDirecto::Herramientas;
  f.sel = SelDirecto{JUGADORES_MAX - 1, n_contadores - 1, JUGADORES_MAX - 1, true};
  // Como lo escribe Protocolo::evento_foto(): la notificación entera, con su '\n'.
  static char b[PROTOCOLO_SALIDA_MAX];
  EscritorJson w(b, sizeof b);
  w.texto("{\"jsonrpc\":\"2.0\",\"method\":\"live.event\",\"params\":");
  protocolo_escribir_foto(w, f);
  w.texto("}\n");
  COMPROBAR(w.ok());
  const std::string s(b, w.largo());
  COMPROBAR(s.find("\"out\":[0,1,2,3]") != std::string::npos);
  COMPROBAR(s.find("[0,-99,-99,-99]") != std::string::npos);
  COMPROBAR(s.find("\"icon\":\"" + icono + "\",\"tone\":\"" + tono + "\"") != std::string::npos);
  COMPROBAR(w.largo() <= PROTOCOLO_EVENTO_MAX);
  if (n_marcadores > 0) {
    COMPROBAR(s.find("\"marks\":[null") != std::string::npos && s.find("\"order\":[") != std::string::npos);
  }
  static ColaSalida cola;
  while (!cola.vacia()) cola.quitar();
  COMPROBAR(cola.poner(b, w.largo(), PROTOCOLO_RESERVA));
  std::printf("  state mayor con %d contadores y %d marcadores: %zu bytes; caben %zu (margen %zd)\n",
              n_contadores, n_marcadores, w.largo(), PROTOCOLO_EVENTO_MAX,
              (ssize_t)PROTOCOLO_EVENTO_MAX - (ssize_t)w.largo());
}

// Paso 73.5: un juego de 10 filas (pruebas/juegos/diez_filas.json: 6 contadores, dos por rival, con
// 4 jugadores) ya vale, y su "state" lleva los dos por rival con todas sus casillas.
static void prueba_foto_diez_filas() {
  static JuegoCargado juego;
  const std::string json = compactar(leer_fichero("pruebas/juegos/diez_filas.json"));
  COMPROBAR(juego_leer_json(json.data(), json.size(), juego).vale());
  COMPROBAR(juego_validar(juego.def).regla == ReglaJuego::Ninguna);
  Partida p(juego.def, config_de_serie(juego.def));
  COMPROBAR(p.jugadores() == 4 && juego.def.n_contadores == 6);
  p.sumar(1, Contador{5, 3}, 7);    // PACTO: J4 a J2
  p.sumar(2, Contador{4, 0}, 5);    // COMANDANTE: J1 a J3
  FotoDirecto f;
  f.partida = &p;
  f.turnos.empezo = 0;
  f.turnos.juega = 0;
  f.turnos.numero = 1;
  f.turnos.partida_s = 10;
  f.turnos.turno_s = 10;
  f.partida_s = 10;
  static char b[PROTOCOLO_EVENTO_MAX + 1];
  EscritorJson w(b, sizeof b);
  protocolo_escribir_foto(w, f);
  COMPROBAR(w.ok() && w.largo() <= PROTOCOLO_EVENTO_MAX);
  const std::string s(b, w.largo());
  COMPROBAR(s.find("\"table_label\":\"CMDR\",\"icon\":\"crown\",\"tone\":\"commander\",") != std::string::npos);
  COMPROBAR(s.find("\"table_label\":\"PACTO\",\"icon\":\"key\",\"tone\":\"lilac\",") != std::string::npos);
}

// Un evento que no cabe (nadie lee): la placa calla los siguientes y, en cuanto la cola se vacía,
// manda un "state" entero (docs/protocol.md). Hasta la 0.68.0 ese "state" no salía nunca.
static void prueba_evento_perdido() {
  PlacaFalsa placa;
  static Protocolo *proto_mem = nullptr;
  delete proto_mem;
  proto_mem = new Protocolo(placa);
  Protocolo &proto = *proto_mem;
  placa.proto = &proto;
  COMPROBAR(placa.accion("juego pruebas/juegos/es/magic.json"));
  COMPROBAR(placa.accion("partida"));
  uint32_t ahora = 1000;
  const auto pedir = [&](const std::string &m) {
    for (char c : m + "\n") proto.recibir(c, ahora);
    proto.atender(ahora);
    ahora += 10;
  };
  static char buf[PROTOCOLO_COLA_TAM];
  const auto vaciar = [&]() {
    std::vector<std::string> r;
    for (size_t n; (n = proto.salida().siguiente(buf, sizeof buf)) > 0; proto.salida().quitar())
      r.emplace_back(buf, n);
    return r;
  };
  pedir("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"live.start\"}");
  COMPROBAR(vaciar().size() == 1);
  // Nadie lee: las respuestas llenan la cola hasta que un evento ya no cabe con la reserva (paso
  // 71: cuántas, según PROTOCOLO_COLA_TAM; hasta que quedan menos de 100 bytes sobre la reserva).
  int llenas = 0;
  const auto llenar = [&]() {
    llenas = 0;
    while (proto.salida().libre() >= PROTOCOLO_RESERVA + 100) {
      pedir("{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"orbe.version\"}");
      llenas++;
    }
  };
  llenar();
  COMPROBAR(placa.accion("rueda -1"));
  COMPROBAR(placa.accion("segundos 2"));   // el "change" no cabe: se pierde
  COMPROBAR(placa.accion("rueda -1"));
  COMPROBAR(placa.accion("segundos 2"));   // y este se calla
  proto.atender(ahora);                    // con la cola llena, aún nada
  std::vector<std::string> antes = vaciar();
  COMPROBAR((int)antes.size() == llenas);
  for (const auto &l : antes) COMPROBAR(l.find("live.event") == std::string::npos);
  // Con la cola vacía: el "state", con las vidas al día (38).
  proto.atender(ahora);
  std::vector<std::string> despues = vaciar();
  COMPROBAR(despues.size() == 1);
  COMPROBAR(!despues.empty() && despues[0].find("\"e\":\"state\"") != std::string::npos &&
            despues[0].find("\"values\":[[38,") != std::string::npos);
  // Paso 71: con los marcadores tal cual (de serie, en NO y vacíos).
  COMPROBAR(!despues.empty() && despues[0].find("\"marks\":[null,null,null,[]]") != std::string::npos);
  // Un marcador que se pierde también: el "state" que lo arregla lo lleva. El monarca a J2, con la
  // cola llena otra vez.
  llenar();
  COMPROBAR(placa.accion("marcador monarch 1"));
  proto.atender(ahora);
  COMPROBAR((int)vaciar().size() == llenas);
  proto.atender(ahora);
  despues = vaciar();
  COMPROBAR(despues.size() == 1 && despues[0].find("\"marks\":[1,null,null,[]]") != std::string::npos &&
            despues[0].find("\"id\":\"monarch\",\"type\":\"holder\",\"name\":\"MONARCA\",\"icon\":\"star\",\"tone\":\"gold\",\"enabled\":true") != std::string::npos);
  // Y el directo sigue: el siguiente cambio sale.
  COMPROBAR(placa.accion("rueda -1"));
  COMPROBAR(placa.accion("segundos 2"));
  proto.atender(ahora);
  despues = vaciar();
  COMPROBAR(despues.size() == 1);
  COMPROBAR(!despues.empty() && despues[0].find("\"e\":\"change\"") != std::string::npos &&
            despues[0].find("\"v\":37") != std::string::npos);
}

// Las versiones de orbe.version casan con las de cada pieza.
static void prueba_versiones() {
  COMPROBAR(std::stoi(ORBE_HISTORIAL) == HISTORIAL_FORMATO);
  COMPROBAR(std::stoi(ORBE_PROTOCOLO) == 3);
  // ORBE_VERSION: MAYOR.PASO.ARREGLO, solo cifras y dos puntos, ni al principio, ni al final,
  // ni dos seguidos (publicar_firmware.py de la web la lee así).
  const std::string v = ORBE_VERSION;
  int puntos = 0;
  bool bien = !v.empty() && v.front() != '.' && v.back() != '.';
  for (size_t i = 0; i < v.size(); i++) {
    if (v[i] == '.') {
      puntos++;
      if (i + 1 < v.size() && v[i + 1] == '.') bien = false;
    } else if (v[i] < '0' || v[i] > '9') {
      bien = false;
    }
  }
  COMPROBAR(bien && puntos == 2);
  // Los parámetros más largos caben en una línea: un trozo de 256 bytes de comillas (que
  // escapadas son el doble) no, así que la web manda los trozos según lo que ocupan escapados.
  COMPROBAR(PROTOCOLO_TROZO_MAX * 2 < PROTOCOLO_LINEA_MAX + 64);
}

// Lo que hay en la cola de salida, una línea por elemento (sin su '\n'), y la deja vacía.
static std::vector<std::string> vaciar_cola(ColaSalida &cola) {
  std::vector<std::string> r;
  static char buf[PROTOCOLO_COLA_TAM];
  for (size_t n; (n = cola.siguiente(buf, sizeof buf)) > 0; cola.quitar()) {
    r.push_back(std::string(buf, n - 1));
  }
  return r;
}

// Paso 76: las fichas de los ficheros de otro formato (history.list las enseña con su "format" y lo
// poco que no cambia entre formatos), y las que no.
static void prueba_fichas_ajenas() {
  static Historial lector;
  FichaPartida f;
  const std::string h3 =
      "{\"orbe\":\"history\",\"format\":3,\"n\":7,\"uid\":\"0badcafe\",\"game\":\"magic\","
      "\"hash\":\"11223344\",\"cosas\":{\"que\":[1,2,3]}}\n{\"e\":\"x\"}\n";
  COMPROBAR(protocolo_ficha(7, h3.data(), h3.size(), lector, f));
  COMPROBAR(f.n == 7 && f.formato == 3 && f.uid == 0x0badcafeu && f.huella == 0x11223344u);
  COMPROBAR(std::strcmp(f.juego, "magic") == 0 && f.bytes == h3.size());
  COMPROBAR(f.estado == EstadoFichero::SinAcabar && f.dur_s == 0 && f.turnos == 0);
  // Uno de un formato más nuevo, sin uid ni hash: sale igual, con 0.
  const std::string h9 = "{\"orbe\":\"history\",\"format\":9,\"n\":8,\"game\":\"catan\"}\nlo que sea\n";
  COMPROBAR(protocolo_ficha(8, h9.data(), h9.size(), lector, f));
  COMPROBAR(f.formato == 9 && f.uid == 0 && f.huella == 0 && std::strcmp(f.juego, "catan") == 0);
  // No salen: sin primera línea entera, sin juego que valga, de otra cosa, con "format" que no es un
  // entero, o del formato actual con la cabecera rota (esa no es ajena: está rota).
  const char *no[] = {
      "{\"orbe\":\"history\",\"format\":3,\"n\":7,\"game\":\"magic\"}",
      "{\"orbe\":\"history\",\"format\":3,\"n\":7,\"game\":\"Magic!\"}\n",
      "{\"orbe\":\"history\",\"format\":3,\"n\":7}\n",
      "{\"orbe\":\"otra\",\"format\":3,\"game\":\"magic\"}\n",
      "{\"orbe\":\"history\",\"format\":\"3\",\"game\":\"magic\"}\n",
      "{\"orbe\":\"history\",\"format\":0,\"game\":\"magic\"}\n",
      "{\"orbe\":\"history\",\"format\":4,\"n\":7,\"game\":\"magic\"}\n",
      "no es json\n",
      "\n",
  };
  for (const char *t : no) COMPROBAR(!protocolo_ficha(7, t, std::strlen(t), lector, f));
  // El del formato actual sigue igual, con su "format".
  const std::string ejemplo = leer_fichero("protocolo/datos/partida_1.jsonl");
  COMPROBAR(protocolo_ficha(1, ejemplo.data(), ejemplo.size(), lector, f));
  COMPROBAR(f.formato == HISTORIAL_FORMATO && f.uid == 0x1a2b3c4du);
}

// Paso 76: log.start / log.stop / log.event sueltos (la conversación 07 cuenta lo básico): el orden,
// el ritmo (PROTOCOLO_LOGS_VUELTA por vuelta), que una respuesta no se pierde por los logs, que sin
// sitio en la cola esperan en vez de perderse y que log.start otra vez vuelve a mandar lo guardado.
static void prueba_logs() {
  PlacaFalsa placa;   // deja el log vacío (log_iniciar)
  auto proto = std::make_unique<Protocolo>(placa);
  placa.proto = proto.get();
  const auto pedir = [&](const char *linea) {
    for (const char *c = linea; *c; c++) proto->recibir(*c, 1000);
    proto->recibir('\n', 1000);
  };
  for (int i = 0; i < 20; i++) log_info("area", "linea %d", i);
  proto->atender(1000);
  COMPROBAR(!proto->logs() && vaciar_cola(proto->salida()).empty());   // sin log.start, nada
  pedir("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"log.start\"}");
  COMPROBAR(proto->logs());
  auto v = vaciar_cola(proto->salida());
  COMPROBAR(v.size() == 1 && v[0] == "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{}}");   // solo la respuesta
  proto->atender(1000);
  v = vaciar_cola(proto->salida());
  COMPROBAR((int)v.size() == PROTOCOLO_LOGS_VUELTA);   // a PROTOCOLO_LOGS_VUELTA por vuelta
  COMPROBAR(v[0] ==
            "{\"jsonrpc\":\"2.0\",\"method\":\"log.event\",\"params\":{\"area\":\"area\",\"level\":\"info\","
            "\"text\":\"linea 0\"}}");
  proto->atender(1000);
  proto->atender(1000);
  proto->atender(1000);
  v = vaciar_cola(proto->salida());
  COMPROBAR(v.size() == 12 && v.back().find("linea 19") != std::string::npos);   // y ninguna repetida
  // Una línea nueva sale en la vuelta siguiente, con su nivel; las de dentro de un texto se escapan.
  log_error("luz", "falla \"%s\"\t\\", "x");
  proto->atender(1000);
  v = vaciar_cola(proto->salida());
  COMPROBAR(v.size() == 1 && v[0].find("\"level\":\"error\"") != std::string::npos);
  COMPROBAR(v[0].find("falla \\\"x\\\"\\t\\\\") != std::string::npos);
  // Con la cola casi llena (una respuesta grande esperando), un log no entra y espera, sin perderse.
  std::string grande(PROTOCOLO_COLA_TAM - PROTOCOLO_RESERVA - 40, 'g');
  grande.back() = '\n';
  COMPROBAR(proto->salida().poner(grande.data(), grande.size()));
  log_info("area", "espera");
  proto->atender(1000);
  COMPROBAR(proto->salida().libre() < PROTOCOLO_RESERVA + 200);
  v = vaciar_cola(proto->salida());
  COMPROBAR(v.size() == 1 && v[0].size() == grande.size() - 1);   // solo lo que ya había
  proto->atender(1000);
  v = vaciar_cola(proto->salida());
  COMPROBAR(v.size() == 1 && v[0].find("espera") != std::string::npos);   // y ahora sí
  // log.stop: ya no sale nada; log.start otra vez, lo guardado de nuevo (desde la más vieja).
  pedir("{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"log.stop\"}");
  COMPROBAR(!proto->logs());
  v = vaciar_cola(proto->salida());
  COMPROBAR(v.size() == 1);
  log_info("area", "callada");
  proto->atender(1000);
  COMPROBAR(vaciar_cola(proto->salida()).empty());
  pedir("{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"log.start\"}");
  vaciar_cola(proto->salida());
  proto->atender(1000);
  v = vaciar_cola(proto->salida());
  COMPROBAR((int)v.size() == PROTOCOLO_LOGS_VUELTA && v[0].find("linea 0") != std::string::npos);
  // La respuesta de una petición no la tapan los logs (van detrás, con la reserva).
  pedir("{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"orbe.version\"}");
  v = vaciar_cola(proto->salida());
  COMPROBAR(v.size() == 1 && v[0].find("\"id\":4") != std::string::npos);
}

// 0.78.0: lo que no cuenta la conversación 08: el 17.º scroll y los 96 KB de un juego dan Full al
// empezar (sin pedir búfer), y sustituir uno con el juego lleno sí vale; un scroll a medias lo
// abandona un games.chunk; y una placa sin scrolls (la de por defecto) no dice "print".
static void prueba_scrolls_llenos() {
  PlacaFalsa placa;
  auto proto = std::make_unique<Protocolo>(placa);
  placa.proto = proto.get();
  COMPROBAR(placa.accion("juego pruebas/juegos/es/magic.json"));
  int id = 0;
  const auto pedir = [&](const std::string &metodo, const std::string &params) {
    const std::string l = "{\"jsonrpc\":\"2.0\",\"id\":" + std::to_string(++id) +
                          ",\"method\":\"" + metodo + "\",\"params\":" + params + "}\n";
    for (char c : l) proto->recibir(c, 1000);
    const auto v = vaciar_cola(proto->salida());
    return v.size() == 1 ? v[0] : std::string("(") + std::to_string(v.size()) + " líneas)";
  };
  // Manda el scroll de la imagen img (sin empaquetar) entero; lo que contesta el último trozo.
  const auto mandar = [&](const std::string &sid, const std::vector<uint8_t> &img) {
    std::vector<uint8_t> datos(scroll_empaquetado_max(img.size()));
    datos.resize(scroll_empaquetar(img.data(), img.size(), datos.data(), datos.size()));
    char crc[9];
    std::snprintf(crc, sizeof crc, "%08lx", (unsigned long)crc32_sumar(0, datos.data(), datos.size()));
    const std::string r = pedir(
        "scrolls.send", "{\"game\":\"magic\",\"id\":\"" + sid + "\",\"name\":\"X\",\"order\":0,"
                        "\"w\":384,\"h\":" + std::to_string(img.size() / SCROLL_BYTES_FILA) +
                        ",\"size\":" + std::to_string(datos.size()) + ",\"crc\":\"" + crc + "\"}");
    if (r.find("\"received\":0") == std::string::npos) return r;
    std::string ultimo;
    for (size_t o = 0; o < datos.size(); o += PROTOCOLO_TROZO_MAX) {
      const size_t k = std::min(PROTOCOLO_TROZO_MAX, datos.size() - o);
      char b64[400];
      base64_codificar(datos.data() + o, k, b64, sizeof b64);
      ultimo = pedir("scrolls.chunk", "{\"offset\":" + std::to_string(o) + ",\"data\":\"" + b64 + "\"}");
    }
    return ultimo;
  };
  const std::vector<uint8_t> fila(SCROLL_BYTES_FILA, 0x0F);
  for (int i = 0; i < SCROLLS_MAX; i++) {
    COMPROBAR(mandar("s" + std::to_string(i), fila).find("\"new\"") != std::string::npos);
  }
  COMPROBAR(mandar("otro", fila).find("\"code\":-32004") != std::string::npos);   // el 17.º
  std::vector<uint8_t> otra_fila(SCROLL_BYTES_FILA, 0xF0);
  COMPROBAR(mandar("s3", otra_fila).find("\"replaced\"") != std::string::npos);
  COMPROBAR(mandar("s3", otra_fila).find("\"same\"") != std::string::npos);
  // Los bytes: borrar todos y mandar dos de los más grandes (ruido de 800 filas: 10 bloques cada
  // uno); el tercero ya no cabe.
  for (int i = 0; i < SCROLLS_MAX; i++) {
    const std::string r = pedir("scrolls.delete", "{\"game\":\"magic\",\"id\":\"s" + std::to_string(i) + "\"}");
    COMPROBAR(r == "{\"jsonrpc\":\"2.0\",\"id\":" + std::to_string(id) + ",\"result\":{}}");
  }
  uint32_t x = 99;
  std::vector<uint8_t> ruido;
  for (int i = 0; i < SCROLL_ALTO_MAX * SCROLL_BYTES_FILA; i++) {
    x = x * 1103515245u + 12345u;
    ruido.push_back((uint8_t)(x >> 16));
  }
  COMPROBAR(mandar("g1", ruido).find("\"new\"") != std::string::npos);
  COMPROBAR(mandar("g2", ruido).find("\"new\"") != std::string::npos);
  COMPROBAR(mandar("g3", ruido).find("\"code\":-32004") != std::string::npos);
  COMPROBAR(pedir("scrolls.list", "{\"game\":\"magic\"}").find("\"used\":81920") != std::string::npos);
  // Un scroll a medias lo abandona un games.chunk (que, sin juego a medias, da Offset), y luego
  // su trozo ya no vale.
  COMPROBAR(pedir("scrolls.send", "{\"game\":\"magic\",\"id\":\"m\",\"name\":\"M\",\"order\":0,"
                                  "\"w\":384,\"h\":2,\"size\":2,\"crc\":\"f6c59f57\"}")
                .find("\"received\":0") != std::string::npos);
  COMPROBAR(proto->recibiendo());
  COMPROBAR(pedir("games.chunk", "{\"offset\":0,\"data\":\"x\"}").find("-32010") != std::string::npos);
  COMPROBAR(!proto->recibiendo());
  COMPROBAR(pedir("scrolls.chunk", "{\"offset\":0,\"data\":\"oQA=\"}").find("-32010") != std::string::npos);
  // Más de 256 bytes en un trozo: no vale.
  std::vector<uint8_t> grande(257, 1);
  char b64[400];
  base64_codificar(grande.data(), grande.size(), b64, sizeof b64);
  COMPROBAR(pedir("scrolls.chunk", std::string("{\"offset\":0,\"data\":\"") + b64 + "\"}")
                .find("\"field\":\"data\"") != std::string::npos);
  // Una placa sin scrolls: ni "print" ni scrolls (NotFound aunque el juego esté).
  struct SinScrolls : PlacaFalsa {
    bool tiene_impresora() override { return false; }
    FalloOrbe scrolls(const char *juego, ListaScrolls &l) override {
      return PlacaProtocolo::scrolls(juego, l);
    }
  } sin;
  auto p2 = std::make_unique<Protocolo>(sin);
  sin.proto = p2.get();
  COMPROBAR(sin.accion("juego pruebas/juegos/es/magic.json"));
  const auto pedir2 = [&](const std::string &l) {
    for (char c : l + "\n") p2->recibir(c, 0);
    const auto v = vaciar_cola(p2->salida());
    return v.empty() ? std::string() : v[0];
  };
  const std::string v = pedir2("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"orbe.version\"}");
  COMPROBAR(v.find("\"print\"") == std::string::npos && v.find("\"ble\":true") != std::string::npos);
  COMPROBAR(pedir2("{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"scrolls.list\",\"params\":{\"game\":\"magic\"}}")
                .find("-32005") != std::string::npos);
}

int main() {
  s_rehacer = std::getenv("REHACER_CONVERSACIONES") != nullptr;
  prueba_lector();
  prueba_descartar_linea();
  prueba_cola();
  prueba_escritor();
  prueba_versiones();
  prueba_foto();
  prueba_foto_mayor();
  prueba_foto_diez_filas();
  prueba_evento_perdido();
  prueba_fichas_ajenas();
  prueba_logs();
  prueba_scrolls_llenos();
  prueba_conversaciones();
  return comprobar_resumen("prueba_protocolo");
}
