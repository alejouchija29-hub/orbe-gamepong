// aspecto_contador.cpp — Iconos y tonos de los contadores por su nombre, sin LVGL.

#include "aspecto_contador.h"

#include <string.h>

namespace {

struct NombreIcono {
  const char *nombre;
  IconoMenu icono;
};

struct NombreTono {
  const char *nombre;
  TonoContador tono;
};

// Los nombres son los del JSON (en inglés, como sus claves). Uno nuevo: su fila aquí y
// en el esquema (juegos/esquema.json).
// Desde el paso 44 son los del catálogo del editor de juegos de la web (webs/orbe,
// static/editor/datos/catalogo_aspecto.json), en su orden: un sincronizador de la web lee
// estas dos tablas con una expresión regular, así que se deja el formato de una fila por
// nombre, con el nombre entre comillas justo tras la llave. "sun", "moon" y "coin" usan los iconos de DISPOSITIVO y
// HERRAMIENTAS; "die" es un dado de cinco puntos, otro que el D6 de HERRAMIENTAS.
constexpr NombreIcono S_ICONOS[] = {
    {"heart", IconoMenu::Corazon},
    {"drop", IconoMenu::Gota},
    {"crown", IconoMenu::Corona},
    {"pip", IconoMenu::Impuesto},
    {"star", IconoMenu::Estrella},
    {"flag", IconoMenu::Banderin},
    {"shield", IconoMenu::Escudo},
    {"sword", IconoMenu::Espada},
    {"skull", IconoMenu::Calavera},
    {"potion", IconoMenu::Pocion},
    {"tower", IconoMenu::Torre},
    {"key", IconoMenu::Llave},
    {"flame", IconoMenu::Llama},
    {"bolt", IconoMenu::Rayo},
    {"moon", IconoMenu::Luna},
    {"sun", IconoMenu::Sol},
    {"leaf", IconoMenu::HojaPlanta},
    {"gem", IconoMenu::Gema},
    {"coin", IconoMenu::Moneda},
    {"die", IconoMenu::Dado},
    {"hourglass", IconoMenu::Reloj},
    {"book", IconoMenu::Libro},
    {"target", IconoMenu::Diana},
    {"eye", IconoMenu::Ojo},
    // Paso 79, al final: los de antes no cambian de sitio.
    {"n0", IconoMenu::Numero0},
    {"n1", IconoMenu::Numero1},
    {"n3", IconoMenu::Numero3},
    {"n4", IconoMenu::Numero4},
    {"n5", IconoMenu::Numero5},
    {"n6", IconoMenu::Numero6},
    {"n7", IconoMenu::Numero7},
    {"n8", IconoMenu::Numero8},
    {"n9", IconoMenu::Numero9},
    {"diamond", IconoMenu::Rombo},
    {"tree", IconoMenu::Arbol},
    {"fist", IconoMenu::Puno},
    {"spiral", IconoMenu::Espiral},
    {"gear", IconoMenu::Engranaje},
    {"sparkle", IconoMenu::Destello},
    {"claw", IconoMenu::Garra},
    {"brick", IconoMenu::Ladrillo},
    {"sheep", IconoMenu::Oveja},
    {"wheat", IconoMenu::Trigo},
    {"mountain", IconoMenu::Montana},
    {"card", IconoMenu::Carta},
    {"hand", IconoMenu::Mano},
    {"trophy", IconoMenu::Trofeo},
    {"snowflake", IconoMenu::Copo},
    {"up", IconoMenu::Sube},
    {"down", IconoMenu::Baja},
    {"plus", IconoMenu::Suma},
    {"minus", IconoMenu::Resta},
};

constexpr NombreTono S_TONOS[] = {
    {"neutral", TonoContador::Vidas},
    {"poison", TonoContador::Veneno},
    {"commander", TonoContador::Comandante},
    {"tax", TonoContador::Impuesto},
    {"gold", TonoContador::Oro},
    {"lime", TonoContador::Lima},
    {"mint", TonoContador::Menta},
    {"sky", TonoContador::Cielo},
    {"lilac", TonoContador::Lila},
    {"magenta", TonoContador::Magenta},
    {"pink", TonoContador::Rosa},
    {"sand", TonoContador::Arena},
};

static_assert(sizeof S_ICONOS / sizeof S_ICONOS[0] == ASPECTO_ICONOS, "ASPECTO_ICONOS");
static_assert(sizeof S_TONOS / sizeof S_TONOS[0] == ASPECTO_TONOS, "ASPECTO_TONOS");
// Todos los tonos con nombre: todos menos Letal y Meta, los últimos (salen del valor).
static_assert(ASPECTO_TONOS == static_cast<int>(TonoContador::Letal), "un nombre por tono");

}  // namespace

const char *aspecto_icono_nombre(int i) {
  if (i < 0 || i >= ASPECTO_ICONOS) return nullptr;
  return S_ICONOS[i].nombre;
}

const char *aspecto_tono_nombre(int i) {
  if (i < 0 || i >= ASPECTO_TONOS) return nullptr;
  return S_TONOS[i].nombre;
}

bool aspecto_icono(const char *nombre, IconoMenu &icono) {
  if (nombre == nullptr) return false;
  for (const NombreIcono &n : S_ICONOS) {
    if (strcmp(n.nombre, nombre) == 0) {
      icono = n.icono;
      return true;
    }
  }
  return false;
}

bool aspecto_tono(const char *nombre, TonoContador &tono) {
  if (nombre == nullptr) return false;
  for (const NombreTono &n : S_TONOS) {
    if (strcmp(n.nombre, nombre) == 0) {
      tono = n.tono;
      return true;
    }
  }
  return false;
}

ErrorAspecto aspecto_validar(const DefinicionJuego &def) {
  ErrorAspecto e;
  for (int c = 0; c < def.n_contadores && c < CONTADORES_MAX; c++) {
    IconoMenu icono;
    TonoContador tono;
    if (!aspecto_icono(def.contadores[c].icono, icono)) {
      e.regla = ReglaAspecto::IconoDesconocido;
    } else if (!aspecto_tono(def.contadores[c].tono, tono)) {
      e.regla = ReglaAspecto::TonoDesconocido;
    }
    if (!e.vale()) {
      e.contador = c;
      return e;
    }
  }
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    const DefMarcador &dm = def.marcadores[m];
    const bool estado = dm.tipo == TipoMarcador::Estado;
    const int n = estado ? dm.n_valores : 1;
    for (int v = 0; v < n && v < MARCADOR_VALORES_MAX && e.vale(); v++) {
      IconoMenu icono;
      TonoContador tono;
      if (!aspecto_icono(estado ? dm.valores[v].icono : dm.icono, icono)) {
        e.regla = ReglaAspecto::IconoDesconocido;
      } else if (!aspecto_tono(estado ? dm.valores[v].tono : dm.tono, tono)) {
        e.regla = ReglaAspecto::TonoDesconocido;
      }
    }
    if (!e.vale()) {
      e.marcador = m;
      return e;
    }
  }
  return e;
}

const char *aspecto_regla_texto(ReglaAspecto r) {
  switch (r) {
    case ReglaAspecto::Ninguna:          return "vale";
    case ReglaAspecto::IconoDesconocido: return "icono desconocido";
    case ReglaAspecto::TonoDesconocido:  return "tono desconocido";
  }
  return "?";
}

const char *aspecto_regla_nombre(ReglaAspecto r) {
  switch (r) {
    case ReglaAspecto::Ninguna:          return "None";
    case ReglaAspecto::IconoDesconocido: return "UnknownIcon";
    case ReglaAspecto::TonoDesconocido:  return "UnknownTone";
  }
  return "?";
}
