// juego_magic.cpp — juego_magic() y juego_de_fichero() para las pruebas: leen el JSON de
// un juego con juego_leer_json (app/juego_json), igual que la placa lee sus juegos de
// LittleFS, a un JuegoCargado estático (ocupa más de 8 KB: nunca en la pila).

#include "juego_magic.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <utility>

void juego_de_fichero(const char *ruta, JuegoCargado &out) {
  static char json[JUEGO_JSON_MAX];
  FILE *f = std::fopen(ruta, "rb");
  if (f == nullptr) {
    std::printf("juego_de_fichero: no encuentro %s (ejecutar desde la raíz)\n", ruta);
    std::exit(1);
  }
  const size_t n = std::fread(json, 1, sizeof json, f);
  const bool entero = std::feof(f) != 0;
  std::fclose(f);
  if (!entero) {
    std::printf("juego_de_fichero: %s ocupa más de %d bytes\n", ruta, JUEGO_JSON_MAX);
    std::exit(1);
  }
  const ErrorForma e = juego_leer_json(json, n, out);
  if (!e.vale()) {
    std::printf("juego_de_fichero: %s no vale: %s (en \"%s\")\n", ruta,
                forma_motivo_texto(e.motivo), e.ruta);
    std::exit(1);
  }
}

const DefinicionJuego &juego_magic() {
  // Estática dentro de la función: se lee la primera vez que se pide, también si es desde
  // el inicializador de otra estática (static const DefinicionJuego &M = juego_magic()).
  static JuegoCargado s_magic;
  static bool s_leido = false;
  if (!s_leido) {
    juego_de_fichero("pruebas/juegos/es/magic.json", s_magic);
    s_leido = true;
  }
  return s_magic.def;
}

const DefinicionJuego &juego_magic_en() {
  static JuegoCargado s_magic;
  static bool s_leido = false;
  if (!s_leido) {
    juego_de_fichero("pruebas/juegos/en/magic.json", s_magic);
    s_leido = true;
  }
  return s_magic.def;
}

std::string carpeta_juegos() {
  const char *e = std::getenv("ORBE_JUEGOS");
  if (e != nullptr && *e != '\0') return e;
  if (std::filesystem::is_directory("../orbe_games/official")) return "../orbe_games/official";
  return "";
}

std::vector<std::string> juegos_publicados(const char *idioma) {
  std::vector<std::string> rutas;
  if (carpeta_juegos().empty()) return rutas;
  for (const char *i : JUEGOS_IDIOMAS) {
    if (idioma != nullptr && std::strcmp(i, idioma) != 0) continue;
    // Cada juego, en su carpeta (<id>/<id>.json, junto a sus scrolls: la forma de orbe_games desde su
    // v1.2.0) o suelto (<id>.json); por id.
    const std::string carpeta = carpeta_juegos() + "/" + i;
    std::vector<std::pair<std::string, std::string>> juegos;   // (id, ruta)
    for (const auto &e : std::filesystem::directory_iterator(carpeta)) {
      if (e.is_regular_file() && e.path().extension() == ".json") {
        juegos.emplace_back(e.path().stem().string(), carpeta + "/" + e.path().filename().string());
      } else if (e.is_directory()) {
        const std::string id = e.path().filename().string();
        if (std::filesystem::is_regular_file(e.path() / (id + ".json"))) {
          juegos.emplace_back(id, carpeta + "/" + id + "/" + id + ".json");
        }
      }
    }
    std::sort(juegos.begin(), juegos.end());
    for (const auto &j : juegos) rutas.push_back(j.second);
  }
  return rutas;
}
