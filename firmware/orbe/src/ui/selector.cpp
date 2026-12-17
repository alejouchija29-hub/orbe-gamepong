// selector.cpp — El selector a pantalla completa (paso 69.3), sin LVGL.

#include "selector.h"

#include <stdio.h>
#include <string.h>

#include "aspecto_contador.h"
#include "centro_mesa.h"
#include "formato_contador.h"
#include "nombre_jugador.h"
#include "textos.h"

bool OpcionPaginaSelector::operator==(const OpcionPaginaSelector &o) const {
  return pos == o.pos && strcmp(texto, o.texto) == 0 && talla == o.talla &&
         texto_dy == o.texto_dy && color == o.color && nadie == o.nadie &&
         elegida == o.elegida && deducida == o.deducida && marcada == o.marcada &&
         icono == o.icono && tono == o.tono;
}

bool PaginaSelector::operator==(const PaginaSelector &o) const {
  if (strcmp(titulo, o.titulo) != 0 || titulo_dy != o.titulo_dy || n != o.n ||
      titulo_talla != o.titulo_talla) {
    return false;
  }
  for (int k = 0; k < n; k++) {
    if (!(op[k] == o.op[k])) return false;
  }
  return true;
}

ListaSelector selector_atacante(const Partida &p, int victima, AtacanteFila quien,
                                bool con_nadie) {
  ListaSelector l;
  // La de ahora: elegida si no sale del turno (también NADIE, sin nadie); deducida si sí.
  const auto marcar = [&](OpcionSelector &o) {
    o.elegida = o.jugador == quien.o && !quien.por_turno;
    o.deducida = o.jugador == quien.o && quien.por_turno && quien.o >= 0;
  };
  if (con_nadie) {
    OpcionSelector &o = l.op[l.n++];
    o.jugador = -1;
    marcar(o);
  }
  for (int j = 0; j < p.jugadores() && l.n < SELECTOR_OPCIONES_MAX; j++) {
    if (j == victima || p.jugador(j).ha_perdido()) continue;
    OpcionSelector &o = l.op[l.n++];
    o.jugador = j;
    marcar(o);
  }
  return l;
}

ListaSelector selector_marcador(const Partida &p, const EstadoMarcadores &e, int m) {
  ListaSelector l;
  const DefinicionJuego &def = p.definicion();
  if (m < 0 || m >= def.n_marcadores) return l;
  const bool marca = def.marcadores[m].tipo == TipoMarcador::Marca;
  if (!marca && def.marcadores[m].tipo != TipoMarcador::SiNo) return l;
  const int dueno = marcadores_dueno(def, e, m);
  for (int j = 0; j < p.jugadores() && l.n < SELECTOR_OPCIONES_MAX; j++) {
    OpcionSelector &o = l.op[l.n++];
    o.jugador = j;
    o.elegida = marca && dueno == j;
    o.marcada = !marca && marcadores_tiene(def, e, m, j);
    o.deducida = p.jugador(j).ha_perdido();
  }
  if (marca && l.n < SELECTOR_OPCIONES_MAX) {
    OpcionSelector &o = l.op[l.n++];
    o.jugador = -1;
    o.elegida = dueno < 0;
  }
  return l;
}

ListaSelector selector_estado(const DefinicionJuego &def, const EstadoMarcadores &e, int m) {
  ListaSelector l;
  if (m < 0 || m >= def.n_marcadores || m >= MARCADORES_MAX) return l;
  const DefMarcador &d = def.marcadores[m];
  if (d.tipo != TipoMarcador::Estado) return l;
  const int actual = marcadores_valor(def, e, m);
  for (int v = 0; v < d.n_valores && v < MARCADOR_VALORES_MAX && l.n < SELECTOR_OPCIONES_MAX - 1;
       v++) {
    OpcionSelector &o = l.op[l.n++];
    o.valor = v;
    o.elegida = actual == v;
    o.icono = centro_icono_indice(d.valores[v].icono);
    aspecto_tono(d.valores[v].tono, o.tono);
    snprintf(o.nombre, sizeof o.nombre, "%s", juego_texto(d.valores[v].nombre));
  }
  OpcionSelector &nada = l.op[l.n++];   // valor -1
  nada.elegida = actual < 0;
  return l;
}

PuntoSelector selector_centro(int n, int k) {
  static constexpr PuntoSelector S_5[] = {{-52, -40}, {52, -40}, {-96, 56}, {0, 56}, {96, 56}};
  static constexpr PuntoSelector S_4[] = {{-58, -30}, {58, -30}, {-58, 72}, {58, 72}};
  static constexpr PuntoSelector S_3[] = {{-96, 0}, {0, 0}, {96, 0}};
  static constexpr PuntoSelector S_2[] = {{-52, 0}, {52, 0}};
  if (k < 0 || k >= n) return {};
  switch (n) {
    case 5: return S_5[k];
    case 4: return S_4[k];
    case 3: return S_3[k];
    case 2: return S_2[k];
    default: return {};
  }
}

int selector_opcion_en(int n, int x, int y) {
  int mejor = -1;
  long mejor_d2 = static_cast<long>(SELECTOR_TOQUE_R) * SELECTOR_TOQUE_R;
  for (int k = 0; k < n && k < SELECTOR_OPCIONES_MAX; k++) {
    const PuntoSelector c = selector_centro(n, k);
    const long dx = x - c.x, dy = y - c.y;
    const long d2 = dx * dx + dy * dy;
    if (d2 <= mejor_d2) {
      mejor_d2 = d2;
      mejor = k;
    }
  }
  return mejor;
}

static int s_texto_dy(int talla) {
  return talla == SELECTOR_TALLA_PEQUENA ? SELECTOR_TEXTO_DY_14 : SELECTOR_TEXTO_DY_20;
}

PaginaSelector pagina_selector(const ListaSelector &l, PropositoSelector p, const ConfigPartida &c,
                               Idioma i, AnchoTexto ancho, const char *titulo) {
  PaginaSelector x;
  switch (p) {
    case PropositoSelector::Atacante:
    case PropositoSelector::AtacanteRival:
      snprintf(x.titulo, sizeof x.titulo, "%s", texto(Texto::QuienAtaca, i));
      break;
    case PropositoSelector::Marca:
    case PropositoSelector::SiNo:
    case PropositoSelector::Estado:
      // Paso 70.5: el nombre del marcador, en la 24 o, si no cabe, en la 20 o la 14.
      snprintf(x.titulo, sizeof x.titulo, "%s", titulo != nullptr ? titulo : "");
      if (ancho != nullptr) {
        static constexpr int S_TALLAS[] = {24, 20, 14};
        for (const int t : S_TALLAS) {
          x.titulo_talla = t;
          if (ancho(x.titulo, t) <= SELECTOR_TITULO_ANCHO) break;
        }
      }
      break;
  }
  const NombresVista nombres = nombres_vista(c, SitioNombre::Selector, ancho);
  const int talla = nombres.talla != 0 ? nombres.talla : SELECTOR_TALLA;
  // NADIE (o NADA) en la talla de los nombres si cabe; si no, en la 14.
  const bool estado = p == PropositoSelector::Estado;
  const Texto sin = estado ? Texto::Nada : Texto::Nadie;
  int talla_nadie = talla;
  if (ancho != nullptr) {
    const int hueco = nombre_hueco(SitioNombre::Selector, talla, c.jugadores);
    if (ancho(texto(sin, i), talla) > hueco) talla_nadie = SELECTOR_TALLA_PEQUENA;
  }
  x.n = l.n < SELECTOR_OPCIONES_MAX ? l.n : SELECTOR_OPCIONES_MAX;
  for (int k = 0; k < x.n; k++) {
    const OpcionSelector &o = l.op[k];
    OpcionPaginaSelector &v = x.op[k];
    v.pos = selector_centro(x.n, k);
    v.elegida = o.elegida;
    v.deducida = o.deducida;
    v.marcada = o.marcada;
    if (estado && o.valor >= 0) {
      // Un valor: el icono arriba, en su tono, y el nombre en la 14 debajo.
      v.icono = o.icono;
      v.tono = o.tono;
      v.talla = SELECTOR_TALLA_PEQUENA;
      v.texto_dy = SELECTOR_ESTADO_NOMBRE_DY;
      snprintf(v.texto, sizeof v.texto, "%s", o.nombre);
      continue;
    }
    if (estado) {
      // NADA, como NADIE.
      v.nadie = true;
      v.talla = talla_nadie;
      snprintf(v.texto, sizeof v.texto, "%s", texto(sin, i));
      v.texto_dy = s_texto_dy(v.talla);
      continue;
    }
    v.nadie = o.jugador < 0 || o.jugador >= JUGADORES_MAX;
    if (v.nadie) {
      v.talla = talla_nadie;
      snprintf(v.texto, sizeof v.texto, "%s", texto(Texto::Nadie, i));
    } else {
      v.talla = talla;
      v.color = c.colores[o.jugador];
      if (nombres.con_nombre(o.jugador)) {
        snprintf(v.texto, sizeof v.texto, "%s", nombres.nombre[o.jugador]);
      } else {
        char jn[FORMATO_JN_TAM];
        formato_jn(o.jugador, i, jn);
        snprintf(v.texto, sizeof v.texto, "%s", jn);
      }
    }
    v.texto_dy = s_texto_dy(v.talla);
  }
  return x;
}

ColoresSelector colores_selector(const PaginaSelector &p, const Tema &t) {
  ColoresSelector k;
  k.velo = t.mesa_separador;
  k.velo_opa = t.selector_velo_opa;
  k.titulo = t.texto;
  k.marca_fondo = t.texto;
  k.marca_trazo = t.mesa_separador;
  for (int i = 0; i < p.n && i < SELECTOR_OPCIONES_MAX; i++) {
    const OpcionPaginaSelector &o = p.op[i];
    // La elegida, entera (sin apagar) y con el borde blanco.
    const ColoresPildora c = tema_pildora(t, o.color, o.deducida && !o.elegida, o.nadie);
    ColoresOpcionSelector &v = k.op[i];
    v.fondo = c.fondo;
    v.borde = o.elegida ? t.texto : c.borde;
    v.texto = o.nadie && o.elegida ? t.texto : c.texto;
    v.borde_ancho = o.elegida ? SELECTOR_BORDE_ELEGIDA : SELECTOR_BORDE;
    if (o.icono >= 0) {
      // Un valor de un estado (paso 72.4): en el negro, con el borde y el icono en su tono (la
      // mezcla del aviso, tema_mezcla con su opacidad) y el nombre en el texto.
      const ColorTono tono = tema_tono(t, o.tono);
      v.fondo = t.mesa_separador;
      v.borde = o.elegida ? t.texto : tema_mezcla(tono.color, t.mesa_separador, tono.opa);
      v.texto = t.texto;
      v.icono = tono.color;
      v.icono_opa = tono.opa;
    }
  }
  return k;
}
