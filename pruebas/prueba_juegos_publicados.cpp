// prueba_juegos_publicados.cpp — Los juegos que se publican (paso 52): cada
// <idioma>/*.json de juegos_publicados() (orbe_games con ORBE_JUEGOS; si no, la copia fija de
// pruebas/juegos/) vale para la placa y sus textos caben donde se pintan, con la
// placa en los dos idiomas. Se compila y ejecuta con pruebas/ejecutar.sh.
//
// Es lo que prueba_juego hace con Magic, para todos: el instalador de la web copia a la
// placa los juegos de orbe_games tal cual (publicar_firmware.py solo mira que sean JSON,
// su "game" y su tamaño), así que esta prueba es la que dice que valen. Desde el paso 63
// un juego está en un idioma, con una carpeta por idioma (es, en):
// - Cada juego está en todas las carpetas, con el mismo "game", y quitando sus textos
//   ("name" del juego y "name", "name_one" y "table_label" de cada contador) es el mismo
//   JSON: traducir un juego no cambia cómo se juega.
// Y por cada juego:
// - "game" es el nombre del fichero (la placa lo guarda como /juegos/<game>.json).
// - juego_validar (las reglas) y aspecto_validar (icono y tono) lo dan por bueno.
// - Los nombres de los contadores caben en la página de FORMATO y en el rótulo de la
//   partida, y el resumen de NUEVA PARTIDA cabe con todos los jugadores e inicios posibles.
// - Su nombre y su versión ("MAGIC V2") caben en la página VERSIÓN de DISPOSITIVO (paso 60.1).
// - Su etiqueta de la mesa (table_label) cabe en FRENTE (con 2, 3 y 4, en el sector de
//   cada jugador) y como título de LISTA: medida en el hueco REAL de cada vista, no con
//   un tope copiado. Imprime ese hueco (el ancho máximo que cabe) para que se vea de dónde
//   sale ETIQUETA_MESA_MAX.
// - En MESA (con 2, 3 y 4) y en DOS Y DOS (con 4) se ve en todos los asientos: la placa
//   oculta la que no cabe (desde el paso 55, la que pasa de r 164; en DOS Y DOS, además, la de
//   más de 116 px de ancho), y un juego publicado no debería perder ninguna.
// - Los textos de sus marcadores (paso 70): el nombre cabe en el centro del radial (en la 24
//   o, si no, en la 14, como un contador sin etiqueta corta), y el de cada valor de un estado
//   también.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "app/config_partida.h"
#include "app/json.h"
#include "app/juego.h"
#include "app/juego_validar.h"
#include "ui/aspecto_contador.h"
#include "ui/etiquetas_mesa.h"
#include "ui/formato_contador.h"
#include "ui/carrusel.h"
#include "ui/menu.h"
#include "ui/mesa.h"
#include "ui/pagina_menu.h"
#include "ui/pagina_mesa.h"
#include "ui/pose_mesa.h"
#include "ui/radial.h"
#include "ui/textos.h"

#include "comprobar.h"
#include "juego_magic.h"
#include "medida_fuente.h"

// El tope de la etiqueta de la mesa (table_label) en la Montserrat 14, en px de avance (lo
// que mide fuente_ancho, como lv_txt_get_width): lo más ancho que cabe a la vez en FRENTE
// (con 2, 3 y 4 jugadores, en el sector de cualquiera) y en el título de LISTA. Sale de
// medir esos huecos (prueba_huecos, abajo, lo imprime y comprueba que no ha encogido).
// Medidos en el paso 52: FRENTE 139 px con 2, 127 con 3 y 106 con 4; LISTA, 209 con
// todos. En el paso 55 (FRENTE aparta sus asientos del centro y la etiqueta no entra en él):
// ~122 con 2, ~111 con 3 y 106 con 4 (lo limita la raya vertical); el tope no cambia. MESA no pone tope al ancho (girada, caben hasta 12 'W', 192 px: prueba_pose_mesa)
// y DOS Y DOS deja unos 116. El más estrecho, FRENTE con 4: el tope es 106. Hasta el paso 52
// el tope era lo que mide "VIDAS" (44 px), la de Magic, que cabe seguro pero deja fuera
// "LEYENDA" (69) o "PREMIOS" (68). El editor de la web copia este número
// (webs/orbe/herramientas/medidas_fuente.cpp) para avisar al que escribe un juego. Si un
// cambio de FRENTE lo encoge, esta prueba falla: se baja el tope aquí y en la web.
static constexpr int ETIQUETA_MESA_MAX = 106;

// --- El hueco de FRENTE: la misma cuenta que prueba_pagina_mesa (s_cabe_caja) ---

// Hasta dónde puede llegar un texto desde el centro: el borde de dentro del arco del
// elegido (r = 174 menos sus MESA_ARCO_ELEGIDO px) con 3 px de margen.
static constexpr double TEXTO_RADIO_MAX = 174 - MESA_ARCO_ELEGIDO - 3;
// Lo que se deja entre un texto y el borde de la raya (de MESA_SEPARADOR_ANCHO px).
static constexpr double SEPARADOR_MARGEN = 4;

// La caja x0..x1 × y0..y1 (px respecto al centro de la pantalla) cabe en el sector a1..a2:
// sus cuatro esquinas, del lado de dentro de las dos rayas (a su margen) y dentro del radio.
static bool s_cabe_caja(int a1, int a2, double x0, double x1, double y0, double y1) {
  const double pi = 3.14159265358979;
  const double r1 = a1 * pi / 180, r2 = a2 * pi / 180;
  const double ux = std::cos(r1), uy = std::sin(r1), vx = std::cos(r2), vy = std::sin(r2);
  const double raya = MESA_SEPARADOR_ANCHO / 2.0 + SEPARADOR_MARGEN;
  for (int i = 0; i < 4; i++) {
    const double x = i & 1 ? x1 : x0;
    const double y = i & 2 ? y1 : y0;
    if (ux * y - uy * x < raya) return false;
    if (x * vy - y * vx < raya) return false;
    if (std::sqrt(x * x + y * y) > TEXTO_RADIO_MAX) return false;
  }
  return true;
}

// La etiqueta de ancho w y con la tinta t (de su línea de la 14) cabe en FRENTE con n
// jugadores, en el sector de todos ellos (va debajo del número del elegido, que puede ser
// cualquiera). Su línea va centrada en etiqueta_dy (como "VIDAS", prueba_pagina_mesa), y no
// entra en el centro de la mesa (paso 55: a r >= MESA_CENTRO_LIBRE; hasta el 54, por debajo
// no pasaba de la batería).
static bool s_cabe_frente(int n, double w, const TintaFuente &t) {
  const TextosMesa tx = mesa_textos(n);
  const double linea = fuente_alto(montserrat_texto_14);
  for (int j = 0; j < n; j++) {
    const AsientoMesa a = mesa_asiento(Disposicion::Frente, n, j);
    const double y = a.cy + tx.etiqueta_dy - linea / 2.0;
    const double y0 = y + t.arriba, y1 = y + t.abajo;
    const double x0 = a.cx - w / 2, x1 = a.cx + w / 2;
    if (!s_cabe_caja(a.a1, a.a2, x0, x1, y0, y1)) return false;
    const double dx = x0 > 0 ? x0 : (x1 < 0 ? -x1 : 0);
    const double dy = y0 > 0 ? y0 : (y1 < 0 ? -y1 : 0);
    if (std::sqrt(dx * dx + dy * dy) < MESA_CENTRO_LIBRE) return false;
    // La tinta no puede subir hasta el número.
    if (y0 < a.cy + tx.numero_dy + tx.numero_alto / 2.0) return false;
  }
  return true;
}

// El título de LISTA, centrado en titulo_dy, dentro del círculo de r = 163 (el borde
// interior del tramo menos 3: LISTA_RADIO_MAX de prueba_pagina_mesa), con n jugadores.
static constexpr double LISTA_RADIO_MAX = 163;
static bool s_cabe_lista(int n, double w, const TintaFuente &t) {
  const TextosLista tx = lista_textos(n);
  const double linea = fuente_alto(montserrat_texto_14);
  const double y0 = tx.titulo_dy - linea / 2.0 + t.arriba;
  const double y1 = tx.titulo_dy - linea / 2.0 + t.abajo;
  const double y = std::max(std::fabs(y0), std::fabs(y1));
  return std::sqrt((w / 2) * (w / 2) + y * y) <= LISTA_RADIO_MAX;
}

// El ancho más grande (en px enteros) que cabe con la tinta de las mayúsculas ("VIDAS").
static int s_hueco(bool (*cabe)(int, double, const TintaFuente &), int n) {
  const TintaFuente t = fuente_caja(montserrat_texto_14, "VIDAS");
  int w = 0;
  while (w < 400 && cabe(n, w + 1, t)) w++;
  return w;
}

// Los huecos de verdad (paso 52, decisión D2), impresos, y el tope por debajo de todos.
static void prueba_huecos() {
  int minimo = 1000;
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    const int frente = s_hueco(s_cabe_frente, n);
    const int lista = s_hueco(s_cabe_lista, n);
    std::printf("prueba_juegos_publicados: hueco de la etiqueta con %d: FRENTE %d px, "
                "LISTA %d px\n", n, frente, lista);
    minimo = std::min({minimo, frente, lista});
  }
  std::printf("prueba_juegos_publicados: tope de la etiqueta: %d px (cabe hasta %d)\n",
              ETIQUETA_MESA_MAX, minimo);
  COMPROBAR(ETIQUETA_MESA_MAX <= minimo);
  // "VIDAS", el tope de antes, sigue cabiendo de sobra.
  COMPROBAR(fuente_ancho(montserrat_texto_14, "VIDAS") <= ETIQUETA_MESA_MAX);
}

// --- Cada juego ---

// Las etiquetas de MESA de def generadas como en la placa (las dos pasadas).
static bool s_etiquetas(const DefinicionJuego &def, EtiquetasMesa &e,
                        std::vector<uint8_t> &bufer) {
  FuenteA8Pc f(montserrat_texto_14);
  std::vector<uint8_t> trabajo(etiquetas_mesa_trabajo(def, f));
  bufer.assign(etiquetas_mesa_bytes(def, f, trabajo.data(), trabajo.size()), 0);
  return !bufer.empty() && etiquetas_mesa_generar(def, f, trabajo.data(), trabajo.size(),
                                                  bufer.data(), bufer.size(), e);
}

// Un fallo con el juego y el texto, para saber qué acortar.
static void s_fallo(const char *id, const char *que, const std::string &texto, int ancho) {
  std::printf("  %s: no cabe %s \"%s\" (%d px)\n", id, que, texto.c_str(), ancho);
}

static void s_probar(const std::string &ruta, const DefinicionJuego &def) {
  const char *id = def.id;
  // "game" igual que el nombre del fichero.
  COMPROBAR(ruta.substr(ruta.rfind('/') + 1) == std::string(id) + ".json");

  // Las reglas y el aspecto.
  const ErrorJuego ej = juego_validar(def);
  COMPROBAR(ej.vale());
  if (!ej.vale()) {
    std::printf("  %s: no vale: %s (contador %d, preset %d)\n", id,
                juego_regla_texto(ej.regla), ej.contador, ej.preset);
  }
  const ErrorAspecto ea = aspecto_validar(def);
  COMPROBAR(ea.vale());
  if (!ea.vale()) {
    std::printf("  %s: aspecto: %s (contador %d, marcador %d)\n", id,
                aspecto_regla_texto(ea.regla), ea.contador, ea.marcador);
  }

  // Los marcadores (paso 70): sus textos, en el centro del radial.
  for (int m = 0; m < def.n_marcadores; m++) {
    const DefMarcador &dm = def.marcadores[m];
    const char *t = juego_texto(dm.nombre);
    const int a24 = fuente_ancho(montserrat_texto_24, t);
    const int a14 = fuente_ancho(montserrat_texto_14, t);
    const bool cabe = (a24 > 0 && a24 <= RADIAL_NOMBRE_MAX) || (a14 > 0 && a14 <= RADIAL_NOMBRE_MAX);
    COMPROBAR(cabe);
    if (!cabe) s_fallo(id, "el nombre de un marcador", t, a14);
    for (int v = 0; v < dm.n_valores; v++) {
      const char *tv = juego_texto(dm.valores[v].nombre);
      const int av = fuente_ancho(montserrat_texto_24, tv);
      COMPROBAR(av > 0 && av <= RADIAL_NOMBRE_MAX);
      if (!(av > 0 && av <= RADIAL_NOMBRE_MAX)) s_fallo(id, "el valor de un estado", tv, av);
    }
  }

  // El nombre del juego, en la Montserrat 24 del menú (FORMATO › JUEGO, GUARDADO y la
  // pregunta), sin cortar: ≤ PAGINA_NOMBRE_ANCHO (paso 53.2; uno más ancho, la placa lo
  // corta con "...").
  const char *nombre_juego = juego_texto(def.nombre);
  const int an = fuente_ancho(montserrat_texto_24, nombre_juego);
  COMPROBAR(an > 0 && an <= PAGINA_NOMBRE_ANCHO);
  if (!(an > 0 && an <= PAGINA_NOMBRE_ANCHO)) s_fallo(id, "el nombre", nombre_juego, an);
  for (Idioma i : IDIOMAS_TODOS) {
    // La línea del juego de VERSIÓN (paso 60.1, texto2 de pagina_version(): "MAGIC V2"), en
    // la 24, en los 280 px de la etiqueta y con su tinta por dentro del anillo (como en
    // prueba_pagina_version: la segunda línea, con la página subida).
    const PaginaMenu v = pagina_version(nombre_juego, def.version, Carrusel(AJUSTES_FILAS, 0), i);
    const int av = fuente_ancho(montserrat_texto_24, v.texto2);
    const double rv = fuente_radio_tinta(montserrat_texto_24, v.texto2, 280,
                                         180.0 - (232 + PAGINA_DETALLE_LINEA -
                                                  PAGINA_DOS_LINEAS_SUBIR));
    const bool cabe_v = av > 0 && av <= 280 && rv >= 0 && rv <= 168 - 7;
    COMPROBAR(cabe_v);
    if (!cabe_v) s_fallo(id, "en VERSIÓN", v.texto2, av);
  }

  // Los contadores (como prueba_juego con Magic).
  // Con "J4" o "P4": desde el paso 63 el nombre del juego va con el prefijo de cualquier
  // idioma ("COMANDANTE P4", 225 px; el hueco que tenía UNO era de 274).
  const int rotulo_max = std::max(fuente_ancho(montserrat_texto_24, "COMANDANTE J4"),
                                  fuente_ancho(montserrat_texto_24, "COMANDANTE P4"));
  for (int c = 0; c < def.n_contadores; c++) {
    const DefContador &d = def.contadores[c];
    const std::string nombre = juego_texto(d.nombre);
    // El singular, si lo hay, en la página como el plural.
    if (d.nombre_uno.t != nullptr) {
      const int u = fuente_ancho(montserrat_texto_32, d.nombre_uno.t);
      COMPROBAR(u > 0 && u <= 280);
    }
    // La etiqueta de la mesa: en FRENTE y LISTA, con su ancho y su tinta de verdad.
    const char *etiqueta = juego_texto(d.etiqueta_mesa);
    const int e = fuente_ancho(montserrat_texto_14, etiqueta);
    const TintaFuente t = fuente_caja(montserrat_texto_14, etiqueta);
    COMPROBAR(e > 0 && t.hay);
    COMPROBAR(e <= ETIQUETA_MESA_MAX);
    if (e > ETIQUETA_MESA_MAX) s_fallo(id, "la etiqueta (tope)", etiqueta, e);
    // Solo con los jugadores con que vale cada vista (0.85: con 1, ninguna de las dos).
    for (int n = def.jugadores.minimo; n <= def.jugadores.maximo; n++) {
      const bool frente = !vista_vale(Disposicion::Frente, n) || s_cabe_frente(n, e, t);
      const bool lista = !vista_vale(Disposicion::Lista, n) || s_cabe_lista(n, e, t);
      COMPROBAR(frente && lista);
      if (!frente) s_fallo(id, "en FRENTE", etiqueta, e);
      if (!lista) s_fallo(id, "en LISTA", etiqueta, e);
    }
    // Con la placa en cada idioma: lo que lleva un texto de la interfaz ("J4", "SÍ").
    for (Idioma i : IDIOMAS_TODOS) {
      // Página de FORMATO: Montserrat 32, ≤ 280 px, en MENU_ROTULO_TAM.
      const int pagina = fuente_ancho(montserrat_texto_32, nombre.c_str());
      COMPROBAR(pagina > 0 && pagina <= 280);
      if (!(pagina > 0 && pagina <= 280)) s_fallo(id, "en FORMATO", nombre, pagina);
      COMPROBAR(nombre.size() < MENU_ROTULO_TAM);
      // Rótulo de la partida: nombre + " J4" en la 24, como mucho "COMANDANTE J4".
      const std::string rotulo = nombre + " " + texto(Texto::PrefijoJugador, i) + "4";
      const int ancho = fuente_ancho(montserrat_texto_24, rotulo.c_str());
      COMPROBAR(ancho > 0 && ancho <= rotulo_max);
      if (!(ancho > 0 && ancho <= rotulo_max)) s_fallo(id, "el rotulo", rotulo, ancho);
      COMPROBAR(rotulo.size() < FORMATO_ROTULO_TAM);
      // La línea del Serial de FORMATO ("VENENO: SÍ").
      const std::string linea = nombre + ": " + texto(Texto::Si, i);
      COMPROBAR(linea.size() < MENU_LINEA_TAM);
    }
  }

  // Paso 70.1: el nombre de cada marcador con ajuste, en su página de FORMATO › CONTADORES
  // (Montserrat 32, ≤ 280 px) y en la línea del Serial, en los dos idiomas de la placa.
  for (int m = 0; m < def.n_marcadores; m++) {
    if (def.marcadores[m].ajuste.tipo == TipoAjuste::Ninguno) continue;
    const std::string nombre = juego_texto(def.marcadores[m].nombre);
    const int pagina = fuente_ancho(montserrat_texto_32, nombre.c_str());
    COMPROBAR(pagina > 0 && pagina <= 280);
    if (!(pagina > 0 && pagina <= 280)) s_fallo(id, "el marcador en FORMATO", nombre, pagina);
    COMPROBAR(nombre.size() < MENU_ROTULO_TAM);
    for (Idioma i : IDIOMAS_TODOS) {
      const std::string linea = nombre + ": " + texto(Texto::No, i);
      COMPROBAR(linea.size() < MENU_LINEA_TAM);
    }
  }

  // MESA (2, 3 y 4) y DOS Y DOS (4): la etiqueta de cada contador se ve en cada asiento,
  // con las imágenes que genera la placa y la pose que las coloca (la que oculta la que no
  // cabe).
  EtiquetasMesa em;
  std::vector<uint8_t> bufer;
  COMPROBAR(s_etiquetas(def, em, bufer));
  for (int c = 0; c < def.n_contadores; c++) {
    const EtiquetaMesa *et = etiquetas_mesa_de(em, c);
    COMPROBAR(et != nullptr);
    if (et == nullptr) continue;
    // Con "J1" o "P1" (la imagen de "Jn" es la del idioma de la placa).
    for (Idioma i : IDIOMAS_TODOS) {
      for (int n = def.jugadores.minimo; n <= def.jugadores.maximo; n++) {
        for (Disposicion disp : {Disposicion::Alrededor, Disposicion::DosYDos}) {
          if (disp == Disposicion::DosYDos && n != 4) continue;   // con 2 y 3, la de MESA
          for (int j = 0; j < n; j++) {
            const PoseSectorMesa p = pose_mesa_en(disp, n, j, "40", i, et);
            COMPROBAR(p.etiqueta.visible);
            if (!p.etiqueta.visible) {
              std::printf("  %s: no se ve \"%s\" (%d px de tinta) en %s con %d, J%d\n", id,
                          juego_texto(def.contadores[c].etiqueta_mesa), et->tinta[0] / 16,
                          disp == Disposicion::DosYDos ? "DOS Y DOS" : "MESA", n, j + 1);
            }
          }
        }
      }
    }
  }

  std::printf("prueba_juegos_publicados: %s v%d (%08lx) vale; nombre \"%s\" (%d px)\n",
              ruta.c_str(), def.version, static_cast<unsigned long>(def.huella), nombre_juego, an);
}

// Lee un fichero entero; "" si no se puede.
static std::string s_leer(const std::string &ruta) {
  std::string t;
  if (FILE *f = std::fopen(ruta.c_str(), "rb")) {
    char b[4096];
    size_t n;
    while ((n = std::fread(b, 1, sizeof b, f)) > 0) t.append(b, n);
    std::fclose(f);
  }
  return t;
}

// El JSON de un juego sin sus textos (paso 63): sin "name" y, en cada contador, sin "name",
// "name_one" ni "table_label". Escrito con ArduinoJson en el orden del fichero, así que
// dos traducciones del mismo juego dan lo mismo si solo cambian sus textos.
static std::string s_sin_textos(const std::string &ruta) {
  const std::string json = s_leer(ruta);
  JsonDocument doc;
  if (json.empty() || deserializeJson(doc, json.data(), json.size())) return "";
  doc.remove("name");
  for (JsonObject c : doc["counters"].as<JsonArray>()) {
    for (const char *k : {"name", "name_one", "table_label"}) c.remove(k);
  }
  // Y el nombre de cada modo (paso 65).
  for (JsonPair p : doc["presets"].as<JsonObject>()) p.value().as<JsonObject>().remove("name");
  // Y los de cada marcador y cada valor de un estado (paso 70).
  for (JsonObject m : doc["markers"].as<JsonArray>()) {
    m.remove("name");
    // El JsonArray en una variable: en el for, GCC 16 da -Wdangling-reference.
    JsonArray valores = m["values"];
    for (JsonObject v : valores) v.remove("name");
  }
  static char salida[JUEGO_JSON_MAX];
  const size_t n = serializeJson(doc, salida, sizeof salida);
  return std::string(salida, n);
}

static void prueba_juegos() {
  // Los mismos juegos en cada idioma, iguales salvo sus textos.
  const std::vector<std::string> es = juegos_publicados("es");
  if (carpeta_juegos().empty()) {
    std::printf("prueba_juegos_publicados: sin juegos publicados (ni ORBE_JUEGOS ni ../orbe_games/official): no se prueban\n");
    return;
  }
  COMPROBAR(!es.empty());
  for (const char *idioma : JUEGOS_IDIOMAS) {
    const std::vector<std::string> otros = juegos_publicados(idioma);
    COMPROBAR(otros.size() == es.size());
    for (size_t k = 0; k < es.size() && k < otros.size(); k++) {
      const std::string a = es[k].substr(es[k].rfind('/'));
      const std::string b = otros[k].substr(otros[k].rfind('/'));
      COMPROBAR(a == b);
      const std::string sa = s_sin_textos(es[k]), sb = s_sin_textos(otros[k]);
      COMPROBAR(!sa.empty() && sa == sb);
      if (a != b || sa.empty() || sa != sb) {
        std::printf("  %s y %s no son el mismo juego\n", es[k].c_str(), otros[k].c_str());
      }
    }
  }

  // Uno a uno en la misma estática: JuegoCargado ocupa más de 8 KB y sus cadenas viven dentro.
  static JuegoCargado s_juego;
  for (const std::string &ruta : juegos_publicados()) {
    juego_de_fichero(ruta.c_str(), s_juego);
    s_probar(ruta, s_juego.def);
  }
}

int main() {
  prueba_huecos();
  prueba_juegos();
  return comprobar_resumen("prueba_juegos_publicados");
}
