// prueba_catalogo_juegos.cpp — Pruebas de app/catalogo_juegos en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.
//
// Las rutas y los nombres de fichero, el orden por id, lleno, quitar, cuál se juega
// (al arrancar y tras borrar), qué hacer con uno que llega, evaluar un JSON (juegos/
// magic.json y versiones rotas) y la línea de "JUEGOS?".

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

#include "app/catalogo_juegos.h"
#include "app/juego_validar.h"
#include "juego_magic.h"
#include "ui/aspecto_contador.h"

#include "comprobar.h"

// Grande (algo más de JUEGO_JSON_MAX): estática, como en la placa (allí, en la PSRAM).
static JuegoCargado s_trabajo;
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

// magic.json con el primer "de" cambiado por "a".
static std::string cambiar(const char *de, const char *a) {
  std::string t = s_magic;
  const size_t p = t.find(de);
  COMPROBAR(p != std::string::npos);
  if (p != std::string::npos) t.replace(p, std::strlen(de), a);
  return t;
}

// Lo mismo que hace el .ino con aspecto_validar.
static const char *validar_aspecto(const DefinicionJuego &def, int &contador,
                                   int &marcador) {
  const ErrorAspecto a = aspecto_validar(def);
  contador = a.contador;
  marcador = a.marcador;
  return a.vale() ? nullptr : aspecto_regla_nombre(a.regla);
}

// Una entrada que vale, con ese id y esa huella.
static EntradaCatalogo entrada(const char *id, uint32_t huella = 1,
                               const char *fallo = "") {
  EntradaCatalogo e;
  std::snprintf(e.id, sizeof e.id, "%s", id);
  std::snprintf(e.nombre, sizeof e.nombre, "%s", "JUEGO");
  e.huella = huella;
  e.bytes = 100;
  std::snprintf(e.fallo, sizeof e.fallo, "%s", fallo);
  return e;
}

// Los ids del catálogo, separados por espacios.
static std::string ids(const CatalogoJuegos &c) {
  std::string t;
  for (int i = 0; i < c.n; i++) {
    if (i > 0) t += ' ';
    t += c.entradas[i].id;
  }
  return t;
}

static void prueba_rutas() {
  char buf[CATALOGO_RUTA_TAM];
  COMPROBAR(catalogo_ruta("magic", false, buf, sizeof buf));
  COMPROBAR(igual(buf, "/juegos/magic.json"));
  COMPROBAR(catalogo_ruta("magic", true, buf, sizeof buf));
  COMPROBAR(igual(buf, "/juegos/magic.tmp"));
  // El id más largo cabe en CATALOGO_RUTA_TAM; uno que no vale, no da ruta.
  COMPROBAR(catalogo_ruta("abcdefghijklmno", false, buf, sizeof buf));
  COMPROBAR(igual(buf, "/juegos/abcdefghijklmno.json"));
  COMPROBAR(!catalogo_ruta("../magic", false, buf, sizeof buf) && igual(buf, ""));
  COMPROBAR(!catalogo_ruta("Magic", false, buf, sizeof buf));
  COMPROBAR(!catalogo_ruta("magic", false, buf, 10) && igual(buf, ""));

  char id[JUEGO_ID_MAX + 1] = "x";
  COMPROBAR(catalogo_id_de_fichero("magic.json", id) && igual(id, "magic"));
  COMPROBAR(catalogo_id_de_fichero("abcdefghijklmno.json", id));
  COMPROBAR(!catalogo_id_de_fichero("abcdefghijklmnop.json", id));
  COMPROBAR(!catalogo_id_de_fichero(".json", id));
  COMPROBAR(!catalogo_id_de_fichero("magic.tmp", id));
  COMPROBAR(!catalogo_id_de_fichero("magic.json.tmp", id));
  COMPROBAR(!catalogo_id_de_fichero("Magic.json", id));
  COMPROBAR(!catalogo_id_de_fichero("mi juego.json", id));
  COMPROBAR(!catalogo_id_de_fichero("magic.JSON", id));
  COMPROBAR(!catalogo_id_de_fichero(nullptr, id));
  COMPROBAR(igual(id, "abcdefghijklmno"));   // sin tocar desde el último que valía
  COMPROBAR(catalogo_es_temporal("magic.tmp") && catalogo_es_temporal(".tmp"));
  COMPROBAR(!catalogo_es_temporal("magic.json") && !catalogo_es_temporal(nullptr));
}

static void prueba_poner_quitar() {
  CatalogoJuegos c;
  // Por id, sea cual sea el orden en que llegan.
  for (const char *id : {"pokemon", "magic", "catan", "z_9", "dnd"}) {
    COMPROBAR(catalogo_poner(c, entrada(id)));
  }
  COMPROBAR(ids(c) == "catan dnd magic pokemon z_9");
  COMPROBAR(catalogo_buscar(c, "magic") == 2 && catalogo_buscar(c, "otro") == -1);
  COMPROBAR(catalogo_buscar(c, nullptr) == -1);
  // Sustituir no añade.
  COMPROBAR(catalogo_poner(c, entrada("magic", 7)));
  COMPROBAR(c.n == 5 && c.entradas[2].huella == 7);
  // Un id que no vale no entra.
  COMPROBAR(!catalogo_poner(c, entrada("Mal")) && c.n == 5);
  // Hasta JUEGOS_MAX.
  static_assert(JUEGOS_MAX == 8, "revisar los casos");
  for (const char *id : {"a", "b", "c"}) COMPROBAR(catalogo_poner(c, entrada(id)));
  COMPROBAR(c.n == JUEGOS_MAX);
  COMPROBAR(!catalogo_poner(c, entrada("zz")));
  COMPROBAR(catalogo_poner(c, entrada("a", 9)));   // sustituir sí, aun lleno
  COMPROBAR(ids(c) == "a b c catan dnd magic pokemon z_9");
  // Quitar el primero, uno de en medio y el último.
  COMPROBAR(catalogo_quitar(c, "a") && catalogo_quitar(c, "dnd"));
  COMPROBAR(catalogo_quitar(c, "z_9"));
  COMPROBAR(!catalogo_quitar(c, "dnd"));
  COMPROBAR(ids(c) == "b c catan magic pokemon" && c.n == 5);
  COMPROBAR(c.entradas[5].id[0] == '\0');   // lo de detrás queda limpio
  while (c.n > 0) COMPROBAR(catalogo_quitar(c, c.entradas[0].id));
  COMPROBAR(ids(c) == "");
}

static void prueba_activo() {
  // Reiniciar tras recibir: en SIN JUEGOS (paso 48.6) o si sustituye al activo (48.7),
  // y solo si se ha escrito.
  COMPROBAR(catalogo_reiniciar_al_recibir(true, nullptr, "magic", Recepcion::Nuevo));
  COMPROBAR(catalogo_reiniciar_al_recibir(true, nullptr, "magic", Recepcion::Sustituye));
  COMPROBAR(!catalogo_reiniciar_al_recibir(true, nullptr, "magic", Recepcion::Igual));
  COMPROBAR(!catalogo_reiniciar_al_recibir(true, nullptr, "magic", Recepcion::Lleno));
  for (Recepcion r : {Recepcion::Nuevo, Recepcion::Sustituye, Recepcion::Igual,
                      Recepcion::Lleno}) {
    // Otro que no es el activo: nunca (se elige en FORMATO).
    COMPROBAR(!catalogo_reiniciar_al_recibir(false, "magic", "catan", r));
    COMPROBAR(!catalogo_reiniciar_al_recibir(false, nullptr, "catan", r));
  }
  // El activo: solo si se sustituye (IGUAL no escribe; NUEVO con su id no puede ser).
  COMPROBAR(catalogo_reiniciar_al_recibir(false, "magic", "magic", Recepcion::Sustituye));
  COMPROBAR(!catalogo_reiniciar_al_recibir(false, "magic", "magic", Recepcion::Igual));
  COMPROBAR(!catalogo_reiniciar_al_recibir(false, "magic", "magic", Recepcion::Nuevo));
  COMPROBAR(!catalogo_reiniciar_al_recibir(false, "magic", "magic", Recepcion::Lleno));

  CatalogoJuegos c;
  COMPROBAR(catalogo_elegir_activo(c, "magic") == -1);   // vacío
  catalogo_poner(c, entrada("catan", 1, "Shape"));
  COMPROBAR(catalogo_elegir_activo(c, nullptr) == -1);   // ninguno vale
  catalogo_poner(c, entrada("magic"));
  catalogo_poner(c, entrada("pokemon"));
  catalogo_poner(c, entrada("dnd", 1, "Players"));
  // catan (no vale), dnd (no vale), magic, pokemon.
  COMPROBAR(catalogo_elegir_activo(c, "pokemon") == 3);
  COMPROBAR(catalogo_elegir_activo(c, "dnd") == 2);       // el guardado no vale: magic
  COMPROBAR(catalogo_elegir_activo(c, "otro") == 2);      // no está: el primero que vale
  COMPROBAR(catalogo_elegir_activo(c, nullptr) == 2);

  // Tras borrar: si no es el activo, el mismo; si lo es, el siguiente que vale (con la
  // vuelta); si no queda ninguno, -1.
  COMPROBAR(catalogo_siguiente_tras_borrar(c, "magic", "catan") == 2);
  COMPROBAR(catalogo_siguiente_tras_borrar(c, "magic", "otro") == 2);
  COMPROBAR(catalogo_siguiente_tras_borrar(c, "magic", "magic") == 3);
  // Da la vuelta.
  COMPROBAR(catalogo_siguiente_tras_borrar(c, "pokemon", "pokemon") == 2);
  catalogo_quitar(c, "pokemon");
  COMPROBAR(catalogo_siguiente_tras_borrar(c, "magic", "magic") == -1);   // el último
  COMPROBAR(catalogo_siguiente_tras_borrar(c, nullptr, "magic") == -1);   // sin activo
}

static void prueba_decidir() {
  CatalogoJuegos c;
  COMPROBAR(catalogo_decidir(c, "magic", 5) == Recepcion::Nuevo);
  catalogo_poner(c, entrada("magic", 5));
  catalogo_poner(c, entrada("catan", 6, "Shape"));
  COMPROBAR(catalogo_decidir(c, "magic", 5) == Recepcion::Igual);
  COMPROBAR(catalogo_decidir(c, "magic", 6) == Recepcion::Sustituye);
  // El que había no valía: aunque la huella sea la misma, se escribe encima.
  COMPROBAR(catalogo_decidir(c, "catan", 6) == Recepcion::Sustituye);
  for (const char *id : {"a", "b", "c", "d", "e", "f"}) catalogo_poner(c, entrada(id));
  COMPROBAR(c.n == JUEGOS_MAX);
  COMPROBAR(catalogo_decidir(c, "nuevo", 1) == Recepcion::Lleno);
  COMPROBAR(catalogo_decidir(c, "magic", 9) == Recepcion::Sustituye);   // ya está
  COMPROBAR(catalogo_decidir(c, "magic", 5) == Recepcion::Igual);
}

// Evalúa json como el .ino.
static EntradaCatalogo evaluar(const std::string &json, const char *id_fichero,
                               DetalleFallo &d) {
  EntradaCatalogo e;
  catalogo_evaluar(json.data(), json.size(), id_fichero, validar_aspecto, s_trabajo, e,
                   d);
  return e;
}

static void prueba_evaluar() {
  DetalleFallo d;
  // magic.json, del fichero y por el Serial: vale, con la huella del compilado.
  EntradaCatalogo e = evaluar(s_magic, "magic", d);
  COMPROBAR(e.vale() && igual(e.id, "magic") && e.huella == MAGIC_HUELLA);
  COMPROBAR(e.bytes == s_magic.size());
  COMPROBAR(igual(e.nombre, "MAGIC"));
  e = evaluar(s_magic, nullptr, d);
  COMPROBAR(e.vale() && igual(e.id, "magic"));

  // En un fichero con otro nombre: no vale (y el id es el del fichero, para borrarlo).
  e = evaluar(s_magic, "otro", d);
  COMPROBAR(igual(e.fallo, "FileId") && igual(e.id, "otro"));
  COMPROBAR(e.huella == MAGIC_HUELLA && igual(e.nombre, "MAGIC"));

  // La forma: sin huella ni nombres, con la ruta.
  e = evaluar(cambiar("\"start\": 40", "\"start\": \"40\""), "magic", d);
  COMPROBAR(igual(e.fallo, "Shape") && igual(e.id, "magic") && e.huella == 0);
  COMPROBAR(d.forma.motivo == MotivoForma::Entero);
  COMPROBAR(igual(d.forma.ruta, "counters[0].start"));
  COMPROBAR(e.nombre[0] == '\0');
  e = evaluar("{", nullptr, d);
  COMPROBAR(igual(e.fallo, "Shape") && igual(e.id, ""));
  COMPROBAR(d.forma.motivo == MotivoForma::Sintaxis);

  // Una regla del juego, con el contador o el preset.
  e = evaluar(cambiar("\"min\": 2", "\"min\": 0"), "magic", d);   // 1 vale desde el formato 9
  COMPROBAR(igual(e.fallo, "Players") && d.contador == -1 && d.preset == -1);
  e = evaluar(cambiar("\"step\": 1 }", "\"step\": 0 }"), nullptr, d);
  COMPROBAR(igual(e.fallo, "WheelStep") && d.contador == 0);
  // Un id que no vale (por el Serial): el id queda vacío.
  e = evaluar(cambiar("\"game\": \"magic\"", "\"game\": \"Magic\""), nullptr, d);
  COMPROBAR(igual(e.fallo, "IdInvalid") && igual(e.id, ""));
  // Un nombre largo: no vale y no se copia (sale "?").
  e = evaluar(cambiar("\"name\": \"MAGIC\"", "\"name\": \"MAGIC SUPREMO\""), "magic", d);
  COMPROBAR(igual(e.fallo, "GameName") && e.nombre[0] == '\0');
  // Un nombre por idioma, como hasta el paso 62 (FORMATO 2): ya no vale, es un objeto
  // donde va una cadena (paso 63).
  e = evaluar(cambiar("\"name\": \"MAGIC\"", "\"name\": { \"es\": \"MAGIC\", \"en\": \"MAGIC\" }"),
              "magic", d);
  COMPROBAR(igual(e.fallo, "Shape") && d.forma.motivo == MotivoForma::Cadena &&
            igual(d.forma.ruta, "name") && e.nombre[0] == '\0');
  // El aspecto, después: un icono que no existe.
  e = evaluar(cambiar("\"icon\": \"drop\"", "\"icon\": \"unicorn\""), "magic", d);
  COMPROBAR(igual(e.fallo, "UnknownIcon") && d.contador == 1);
  // Paso 76: sin "format" (un juego de la 0.75) es la forma; con uno mayor que el de la placa, la
  // regla Format con el número que pide, sea cual sea el resto (sin nombre: no se ha leído).
  e = evaluar(cambiar("\"format\": 8,", ""), "magic", d);
  COMPROBAR(igual(e.fallo, "Shape") && d.forma.motivo == MotivoForma::Falta &&
            igual(d.forma.ruta, "format"));
  e = evaluar(cambiar("\"format\": 8,", "\"format\": 10, \"novedad\": true,"), "magic", d);
  COMPROBAR(igual(e.fallo, "Format") && d.formato == 10 && e.nombre[0] == '\0' &&
            igual(e.id, "magic"));
  e = evaluar(cambiar("\"format\": 8,", "\"format\": 12,"), nullptr, d);
  COMPROBAR(igual(e.fallo, "Format") && d.formato == 12);
  e = evaluar(s_magic, "magic", d);
  COMPROBAR(e.vale() && d.formato == 0);
}

static void prueba_linea() {
  char buf[112];
  DetalleFallo d;
  EntradaCatalogo e = evaluar(s_magic, "magic", d);
  COMPROBAR(catalogo_linea(e, buf, sizeof buf));
  char esperada[112];
  std::snprintf(esperada, sizeof esperada,
                "magic %zu 53768105 VALE MAGIC", s_magic.size());
  COMPROBAR(igual(buf, esperada));
  e = evaluar("{", "roto", d);
  COMPROBAR(catalogo_linea(e, buf, sizeof buf));
  COMPROBAR(igual(buf, "roto 1 00000000 NO:Shape ?"));
  // Con un nombre con espacios, al final.
  EntradaCatalogo f = entrada("mi_juego", 0xABCDEFu);
  std::snprintf(f.nombre, sizeof f.nombre, "%s", "MI JUEGO");
  COMPROBAR(catalogo_linea(f, buf, sizeof buf));
  COMPROBAR(igual(buf, "mi_juego 100 00abcdef VALE MI JUEGO"));
  // La más larga posible cabe en los 112 del .ino.
  EntradaCatalogo g = entrada("abcdefghijklmno", 0xFFFFFFFFu, "PresetIncomplete");
  g.bytes = JUEGO_JSON_MAX;
  std::snprintf(g.nombre, sizeof g.nombre, "%s", "WWWWWWWWWW");
  COMPROBAR(catalogo_linea(g, buf, sizeof buf) && std::strlen(buf) < 100);
  // No cabe: vacío.
  COMPROBAR(!catalogo_linea(g, buf, 20) && igual(buf, ""));
}

int main() {
  if (!leer_fichero("pruebas/juegos/es/magic.json", s_magic)) {
    std::printf("prueba_catalogo_juegos: no encuentro pruebas/juegos/es/magic.json\n");
    return 1;
  }
  prueba_rutas();
  prueba_poner_quitar();
  prueba_activo();
  prueba_decidir();
  prueba_evaluar();
  prueba_linea();
  return comprobar_resumen("prueba_catalogo_juegos");
}
