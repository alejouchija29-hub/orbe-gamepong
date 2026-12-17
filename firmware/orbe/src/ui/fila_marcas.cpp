// fila_marcas.cpp — Una fila de marcas de un jugador (ver fila_marcas.h), sin LVGL.

#include "fila_marcas.h"

#include "aspecto_contador.h"
#include "centro_mesa.h"

bool FilaMarcas::operator==(const FilaMarcas &o) const {
  if (n != o.n || talla != o.talla || y != o.y) return false;
  for (int k = 0; k < n && k < MARCADORES_MAX; k++) {
    if (icono[k] != o.icono[k] || tono[k] != o.tono[k] || x[k] != o.x[k]) return false;
  }
  return true;
}

FilaMarcas fila_marcas(const DefinicionJuego &def, const EstadoMarcadores &e, int j, int x0, int y,
                       int paso, int talla, int x_hasta, int max) {
  FilaMarcas f;
  f.talla = talla;
  f.y = y;
  const uint8_t bits = marcadores_de_jugador(def, e, j);
  int x = x0;
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX && f.n < max; m++) {
    if (!((bits >> m) & 1)) continue;
    const int borde = paso >= 0 ? x + talla / 2 : x - talla / 2;
    if (paso >= 0 ? borde > x_hasta : borde < x_hasta) break;
    const int icono = centro_icono_indice(def.marcadores[m].icono);
    if (icono < 0) continue;
    f.icono[f.n] = icono;
    aspecto_tono(def.marcadores[m].tono, f.tono[f.n]);
    f.x[f.n] = x;
    f.n++;
    x += paso;
  }
  return f;
}

bool fila_marcas_hay(const DefinicionJuego &def, const ConfigPartida &c) {
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (def.marcadores[m].tipo != TipoMarcador::Estado && config_marcador_activo(def, c, m)) {
      return true;
    }
  }
  return false;
}
