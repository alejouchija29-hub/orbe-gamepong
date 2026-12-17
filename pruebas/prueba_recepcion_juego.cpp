// prueba_recepcion_juego.cpp — Pruebas de app/recepcion_juego en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.
//
// Manda pruebas/juegos/es/magic.json a trozos de PROTOCOLO_TROZO_MAX, como games.chunk (app/protocolo):
// la recepción completa, una respuesta perdida (el trozo repetido), trozos en desorden o de
// más, el CRC malo, el tiempo agotado, un juego demasiado grande, y lo que se decide al final
// (nuevo, igual, sustituido, lleno, forma y reglas), con el catálogo como lo usa el .ino. Las
// respuestas JSON las prueban las conversaciones de prueba_protocolo.

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "app/catalogo_juegos.h"
#include "app/crc32.h"
#include "app/protocolo.h"
#include "app/recepcion_juego.h"
#include "juego_magic.h"
#include "ui/aspecto_contador.h"

#include "comprobar.h"

static JuegoCargado s_trabajo;   // grande: estática
static std::string s_magic;
static char s_bufer[JUEGO_JSON_MAX];   // el de la PSRAM en la placa

static bool leer_fichero(const char *ruta, std::string &texto) {
  FILE *f = std::fopen(ruta, "rb");
  if (f == nullptr) return false;
  char buf[1024];
  size_t n;
  while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) texto.append(buf, n);
  std::fclose(f);
  return true;
}

static uint32_t crc(const std::string &t) { return crc32_sumar(0, t.data(), t.size()); }

constexpr size_t TROZO = PROTOCOLO_TROZO_MAX;

// El trozo de t que empieza en offset.
struct Trozo {
  size_t offset;
  std::string datos;
};
static Trozo linea_trozo(const std::string &t, size_t offset) {
  return {offset, t.substr(offset, TROZO)};
}

// Pasa el trozo a la recepción.
static AccionRecepcion mandar(RecepcionJuego &r, const Trozo &t, uint32_t ahora) {
  return r.trozo((uint32_t)t.offset, t.datos.data(), t.datos.size(), ahora);
}

// Manda todo t a trozos de TROZO, uno cada 100 ms desde ahora; devuelve la
// última acción.
static AccionRecepcion mandar_todo(RecepcionJuego &r, const std::string &t,
                                   uint32_t ahora) {
  AccionRecepcion a;
  for (size_t off = 0; off < t.size(); off += TROZO) {
    a = mandar(r, linea_trozo(t, off), ahora += 100);
    if (off + TROZO < t.size()) {
      COMPROBAR(a.paso == PasoRecepcion::Confirmar);
      COMPROBAR(a.recibidos == off + TROZO);
    }
  }
  return a;
}

static void prueba_admitir() {
  COMPROBAR(recepcion_admitir(0) == Admision::Orden);
  COMPROBAR(recepcion_admitir(1) == Admision::Vale);
  COMPROBAR(recepcion_admitir(JUEGO_JSON_MAX) == Admision::Vale);
  COMPROBAR(recepcion_admitir(JUEGO_JSON_MAX + 1) == Admision::Grande);
  COMPROBAR(recepcion_admitir(UINT32_MAX) == Admision::Grande);
  // Con otro tope (0.78.0: un scroll, hasta 38700 bytes).
  COMPROBAR(recepcion_admitir(JUEGO_JSON_MAX + 1, 38700) == Admision::Vale);
  COMPROBAR(recepcion_admitir(38700, 38700) == Admision::Vale);
  COMPROBAR(recepcion_admitir(38701, 38700) == Admision::Grande);
  COMPROBAR(recepcion_admitir(0, 38700) == Admision::Orden);
  RecepcionJuego r;
  COMPROBAR(!r.empezar(s_bufer, JUEGO_JSON_MAX + 1, 0, 0) && !r.activa());   // grande
  COMPROBAR(!r.empezar(s_bufer, 0, 0, 0) && !r.activa());
  COMPROBAR(!r.empezar(nullptr, 10, 0, 0) && !r.activa());                   // sin búfer
  COMPROBAR(r.empezar(s_bufer, 10, 0, 0) && r.activa());
  COMPROBAR(!r.empezar(s_bufer, 10, 0, 0));                                  // ya había
  COMPROBAR(r.terminar() == s_bufer && !r.activa() && r.terminar() == nullptr);
}

static void prueba_completa() {
  RecepcionJuego r;
  COMPROBAR(r.empezar(s_bufer, (uint32_t)s_magic.size(), crc(s_magic), 1000));
  const AccionRecepcion a = mandar_todo(r, s_magic, 1000);
  COMPROBAR(a.paso == PasoRecepcion::Completo && a.recibidos == s_magic.size());
  COMPROBAR(r.recibidos() == s_magic.size());
  COMPROBAR(std::memcmp(r.datos(), s_magic.data(), s_magic.size()) == 0);
  COMPROBAR(r.crc() == crc(s_magic));
  COMPROBAR(r.terminar() == s_bufer && !r.activa());
  // Justo un trozo, y uno de un byte.
  const std::string uno(TROZO, 'x');
  COMPROBAR(r.empezar(s_bufer, (uint32_t)uno.size(), crc(uno), 0));
  COMPROBAR(mandar(r, linea_trozo(uno, 0), 1).paso == PasoRecepcion::Completo);
  r.terminar();
  COMPROBAR(r.empezar(s_bufer, 1, crc(" "), 0));
  // Un espacio también es un trozo.
  COMPROBAR(mandar(r, Trozo{0, " "}, 1).paso == PasoRecepcion::Completo && s_bufer[0] == ' ');
  r.terminar();
}

static void prueba_ok_perdido() {
  RecepcionJuego r;
  COMPROBAR(r.empezar(s_bufer, (uint32_t)s_magic.size(), crc(s_magic), 0));
  AccionRecepcion a = mandar(r, linea_trozo(s_magic, 0), 10);
  COMPROBAR(a.paso == PasoRecepcion::Confirmar && a.recibidos == TROZO);
  // El OK se pierde: llega otra vez el mismo trozo. Se confirma sin añadir.
  a = mandar(r, linea_trozo(s_magic, 0), 20);
  COMPROBAR(a.paso == PasoRecepcion::Confirmar && a.recibidos == TROZO);
  COMPROBAR(r.recibidos() == TROZO);
  // Y se sigue como si nada: el CRC sale bien (no se ha sumado dos veces).
  AccionRecepcion fin;
  for (size_t off = TROZO; off < s_magic.size(); off += TROZO) {
    fin = mandar(r, linea_trozo(s_magic, off), 30);
  }
  COMPROBAR(fin.paso == PasoRecepcion::Completo);
  r.terminar();
}

static void prueba_desorden() {
  RecepcionJuego r;
  // Saltarse un trozo: Orden, y acaba.
  COMPROBAR(r.empezar(s_bufer, (uint32_t)s_magic.size(), crc(s_magic), 0));
  AccionRecepcion a = mandar(r, linea_trozo(s_magic, TROZO), 10);
  COMPROBAR(a.paso == PasoRecepcion::Orden && a.recibidos == 0);
  COMPROBAR(r.activa());   // hasta terminar(), que da el búfer para soltarlo
  COMPROBAR(r.atender(100000).paso == PasoRecepcion::Nada);   // ya acabada: sin Tiempo
  COMPROBAR(r.terminar() == s_bufer);
  // Más bytes de los anunciados.
  COMPROBAR(r.empezar(s_bufer, 5, crc("abcde"), 0));
  COMPROBAR(mandar(r, Trozo{0, "abcdef"}, 1).paso == PasoRecepcion::Orden);
  r.terminar();
  // Un trozo sin recepción.
  COMPROBAR(mandar(r, Trozo{0, "abc"}, 1).paso == PasoRecepcion::Orden);
  COMPROBAR(r.terminar() == nullptr);
}

static void prueba_crc_malo() {
  RecepcionJuego r;
  COMPROBAR(r.empezar(s_bufer, (uint32_t)s_magic.size(), crc(s_magic) ^ 1u, 0));
  COMPROBAR(mandar_todo(r, s_magic, 0).paso == PasoRecepcion::Crc);
  r.terminar();
  // Un byte cambiado en el camino.
  std::string otro = s_magic;
  otro[100] ^= 0x20;
  COMPROBAR(r.empezar(s_bufer, (uint32_t)s_magic.size(), crc(s_magic), 0));
  COMPROBAR(mandar_todo(r, otro, 0).paso == PasoRecepcion::Crc);
  r.terminar();
}

static void prueba_tiempo() {
  RecepcionJuego r;
  COMPROBAR(r.atender(0).paso == PasoRecepcion::Nada);   // sin recepción
  COMPROBAR(r.empezar(s_bufer, (uint32_t)s_magic.size(), crc(s_magic), 1000));
  COMPROBAR(r.atender(1000 + RECEPCION_ESPERA_MS - 1).paso == PasoRecepcion::Nada);
  // Cada trozo vuelve a contar desde cero.
  COMPROBAR(mandar(r, linea_trozo(s_magic, 0), 5000).paso == PasoRecepcion::Confirmar);
  COMPROBAR(r.atender(5000 + RECEPCION_ESPERA_MS - 1).paso == PasoRecepcion::Nada);
  AccionRecepcion a = r.atender(5000 + RECEPCION_ESPERA_MS);
  COMPROBAR(a.paso == PasoRecepcion::Tiempo && a.recibidos == TROZO);
  // Solo una vez.
  COMPROBAR(r.atender(5000 + RECEPCION_ESPERA_MS + 1).paso == PasoRecepcion::Nada);
  r.terminar();
  // Con la vuelta de millis().
  const uint32_t casi = UINT32_MAX - 1000;
  COMPROBAR(r.empezar(s_bufer, 10, 0, casi));
  COMPROBAR(r.atender(casi + 3000).paso == PasoRecepcion::Nada);
  COMPROBAR(r.atender(casi + RECEPCION_ESPERA_MS).paso == PasoRecepcion::Tiempo);
  r.terminar();
}

// Lo que hace el .ino al completar: evaluar, decidir, (guardar) y contestar.
static const char *validar_aspecto(const DefinicionJuego &def, int &contador,
                                   int &marcador) {
  const ErrorAspecto a = aspecto_validar(def);
  contador = a.contador;
  marcador = a.marcador;
  return a.vale() ? nullptr : aspecto_regla_nombre(a.regla);
}

static std::string recibir(CatalogoJuegos &c, const std::string &json) {
  RecepcionJuego r;
  COMPROBAR(r.empezar(s_bufer, (uint32_t)json.size(), crc(json), 0));
  COMPROBAR(mandar_todo(r, json, 0).paso == PasoRecepcion::Completo);
  EntradaCatalogo e;
  DetalleFallo d;
  catalogo_evaluar(r.datos(), r.recibidos(), nullptr, validar_aspecto, s_trabajo, e, d);
  r.terminar();
  Recepcion decision = Recepcion::Nuevo;
  if (e.vale()) {
    decision = catalogo_decidir(c, e.id, e.huella);
    if (decision == Recepcion::Nuevo || decision == Recepcion::Sustituye) {
      COMPROBAR(catalogo_poner(c, e));   // en la placa, tras guardarlo
    }
  }
  // Lo que se contesta, en corto: "VALE <id> <huella> NUEVO|SUSTITUIDO|IGUAL", "Lleno",
  // "NO Shape <ruta>" o "NO <regla> <contador> <preset>".
  char linea[112];
  if (e.vale() && decision == Recepcion::Lleno) {
    std::snprintf(linea, sizeof linea, "Lleno");
  } else if (e.vale()) {
    const char *que = decision == Recepcion::Nuevo       ? "NUEVO"
                      : decision == Recepcion::Sustituye ? "SUSTITUIDO"
                                                         : "IGUAL";
    std::snprintf(linea, sizeof linea, "VALE %s %08x %s", e.id, e.huella, que);
  } else if (!d.forma.vale()) {
    std::snprintf(linea, sizeof linea, "NO Shape %s", d.forma.ruta[0] ? d.forma.ruta : "-");
  } else {
    std::snprintf(linea, sizeof linea, "NO %s %d %d", e.fallo, d.contador, d.preset);
  }
  return linea;
}

// magic.json con el primer "de" cambiado por "a".
static std::string cambiar(const char *de, const char *a) {
  std::string t = s_magic;
  const size_t p = t.find(de);
  COMPROBAR(p != std::string::npos);
  if (p != std::string::npos) t.replace(p, std::strlen(de), a);
  return t;
}

static void prueba_respuestas() {
  CatalogoJuegos c;
  COMPROBAR(recibir(c, s_magic) == "VALE magic 53768105 NUEVO");
  COMPROBAR(recibir(c, s_magic) == "VALE magic 53768105 IGUAL");
  // Otra versión: otra huella, se sustituye.
  const std::string v8 = cambiar("\"version\": 7", "\"version\": 8");
  const std::string sustituido = recibir(c, v8);
  COMPROBAR(sustituido.rfind("VALE magic ", 0) == 0 &&
            sustituido.find(" SUSTITUIDO") != std::string::npos &&
            sustituido.find("53768105") == std::string::npos);
  COMPROBAR(c.n == 1);
  // Lleno: siete más y uno nuevo ya no cabe; uno que ya está, sí.
  for (const char *id : {"a", "b", "c", "d", "e", "f", "g"}) {
    const std::string nuevo = "\"game\": \"" + std::string(id) + "\"";
    const std::string otro = cambiar("\"game\": \"magic\"", nuevo.c_str());
    COMPROBAR(recibir(c, otro).find(" NUEVO") != std::string::npos);
  }
  COMPROBAR(c.n == JUEGOS_MAX);
  const std::string h = cambiar("\"game\": \"magic\"", "\"game\": \"h\"");
  COMPROBAR(recibir(c, h) == "Lleno");
  COMPROBAR(recibir(c, s_magic) == "VALE magic 53768105 SUSTITUIDO");

  // Los que no valen: la forma con su ruta, la regla con contador y preset, el aspecto.
  CatalogoJuegos v;
  COMPROBAR(recibir(v, cambiar("\"start\": 40", "\"start\": \"40\"")) ==
            "NO Shape counters[0].start");
  COMPROBAR(recibir(v, "[]") == "NO Shape -");
  COMPROBAR(recibir(v, cambiar("\"min\": 2", "\"min\": 0")) == "NO Players -1 -1");   // 1 vale (formato 9)
  COMPROBAR(recibir(v, cambiar("\"step\": 1 }", "\"step\": 0 }")) ==
            "NO WheelStep 0 -1");
  COMPROBAR(recibir(v, cambiar("\"game\": \"magic\"", "\"game\": \"mi juego\"")) ==
            "NO IdInvalid -1 -1");
  COMPROBAR(recibir(v, cambiar("\"icon\": \"drop\"", "\"icon\": \"unicorn\"")) ==
            "NO UnknownIcon 1 -1");
  COMPROBAR(v.n == 0);   // ninguno entra
}

int main() {
  if (!leer_fichero("pruebas/juegos/es/magic.json", s_magic)) {
    std::printf("prueba_recepcion_juego: no encuentro pruebas/juegos/es/magic.json\n");
    return 1;
  }
  prueba_admitir();
  prueba_completa();
  prueba_ok_perdido();
  prueba_desorden();
  prueba_crc_malo();
  prueba_tiempo();
  prueba_respuestas();
  return comprobar_resumen("prueba_recepcion_juego");
}
