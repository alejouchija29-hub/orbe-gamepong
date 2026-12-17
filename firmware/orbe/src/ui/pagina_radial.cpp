// pagina_radial.cpp — Qué pinta el menú radial (ver pagina_radial.h), sin LVGL.

#include "pagina_radial.h"

#include <string.h>

#include "../recursos/radial/radial_medidas.h"
#include "textos.h"

static_assert(RADIAL_ICONO_RADIO_MAX_GEN <= RADIAL_MARCA_R - 2,
              "el icono del anillo cabe en el disco de la marca");
static_assert(RADIAL_ICONO_TINTA_LEJOS_D <= RADIAL_ICONO_RADIO_MAX_GEN * 10,
              "la tinta de los iconos, dentro de su radio");

bool PaginaRadial::operator==(const PaginaRadial &o) const {
  if (n != o.n || marca != o.marca || color_marca != o.color_marca ||
      centro_icono != o.centro_icono || icono_pos.x != o.icono_pos.x ||
      icono_pos.y != o.icono_pos.y || strcmp(nombre, o.nombre) != 0 ||
      nombre_talla != o.nombre_talla || nombre_pos.x != o.nombre_pos.x ||
      nombre_pos.y != o.nombre_pos.y || !(bateria == o.bateria) ||
      bateria_pos.x != o.bateria_pos.x || bateria_pos.y != o.bateria_pos.y ||
      bluetooth != o.bluetooth ||
      strcmp(turno, o.turno) != 0 || turno_pos.x != o.turno_pos.x ||
      turno_pos.y != o.turno_pos.y || turno_color != o.turno_color) {
    return false;
  }
  for (int k = 0; k < n && k < RADIAL_OPCIONES_MAX; k++) {
    if (!(op[k] == o.op[k])) return false;
  }
  return true;
}

bool ColoresRadial::operator==(const ColoresRadial &o) const {
  return velo == o.velo && velo_opa == o.velo_opa && icono == o.icono &&
         icono_opa == o.icono_opa && marca == o.marca && icono_marcado == o.icono_marcado &&
         centro_fondo == o.centro_fondo && centro_borde == o.centro_borde &&
         centro_icono == o.centro_icono && nombre == o.nombre && bateria == o.bateria &&
         bluetooth == o.bluetooth && turno == o.turno;
}

int radial_icono_por_nombre(const char *nombre) {
  if (nombre == nullptr) return -1;
  for (int k = 0; k < RADIAL_ICONOS_CONTADOR; k++) {
    if (strcmp(radial_icono_nombre[k], nombre) == 0) return k;
  }
  return -1;
}

int radial_icono(const DefinicionJuego &def, const OpcionRadial &o, const EstadoMarcadores *marcas) {
  switch (o.tipo) {
    case TipoOpcionRadial::Dado: return RADIAL_ICONO_DADO;
    case TipoOpcionRadial::AlAzar: return RADIAL_ICONO_AZAR;
    case TipoOpcionRadial::Menu: return RADIAL_ICONO_MENU;
    case TipoOpcionRadial::Pasar: return RADIAL_ICONO_PASAR;
    case TipoOpcionRadial::Scrolls: return RADIAL_ICONO_SCROLLS;   // paso 80
    case TipoOpcionRadial::Marcador: {
      // Paso 70: los mismos iconos que los contadores (no hay iconos nuevos).
      if (o.marcador < 0 || o.marcador >= def.n_marcadores) return -1;
      const DefMarcador &dm = def.marcadores[o.marcador];
      if (dm.tipo != TipoMarcador::Estado) return radial_icono_por_nombre(dm.icono);
      if (dm.n_valores < 1) return -1;
      const int v = marcas != nullptr ? marcadores_valor(def, *marcas, o.marcador) : -1;
      return radial_icono_por_nombre(dm.valores[v >= 0 && v < dm.n_valores ? v : 0].icono);
    }
    case TipoOpcionRadial::Contador: break;
  }
  if (o.contador < 0 || o.contador >= def.n_contadores) return -1;
  return radial_icono_por_nombre(def.contadores[o.contador].icono);
}

static void s_copiar(char *dst, const char *s) {
  size_t i = 0;
  for (; s != nullptr && s[i] != '\0' && i + 1 < PAGINA_RADIAL_NOMBRE_TAM; i++) dst[i] = s[i];
  dst[i] = '\0';
}

static bool s_cabe(AnchoRadial ancho, const char *t, int talla) {
  if (ancho == nullptr) return true;
  const int px = ancho(t, talla);
  return px > 0 && px <= RADIAL_NOMBRE_MAX;
}

int radial_nombre(const DefinicionJuego &def, const OpcionRadial &o, Idioma i, AnchoRadial ancho,
                  char *nombre) {
  switch (o.tipo) {
    case TipoOpcionRadial::Dado: s_copiar(nombre, texto(Texto::Dado, i)); return 24;
    case TipoOpcionRadial::AlAzar: s_copiar(nombre, texto(Texto::RadialAzar, i)); return 24;
    case TipoOpcionRadial::Menu: s_copiar(nombre, texto(Texto::RadialMenu, i)); return 24;
    case TipoOpcionRadial::Pasar: s_copiar(nombre, texto(Texto::RadialPasar, i)); return 24;
    case TipoOpcionRadial::Scrolls: s_copiar(nombre, texto(Texto::Scrolls, i)); return 24;
    case TipoOpcionRadial::Marcador: {
      // Paso 70: el nombre del marcador; en la 24 o, si no cabe, en la 14.
      if (o.marcador < 0 || o.marcador >= def.n_marcadores) {
        nombre[0] = '\0';
        return 24;
      }
      const char *t = juego_texto(def.marcadores[o.marcador].nombre);
      s_copiar(nombre, t);
      return s_cabe(ancho, t, 24) ? 24 : 14;
    }
    case TipoOpcionRadial::Contador: break;
  }
  if (o.contador < 0 || o.contador >= def.n_contadores) {
    nombre[0] = '\0';
    return 24;
  }
  const DefContador &dc = def.contadores[o.contador];
  const char *largo = juego_texto(dc.nombre);
  if (s_cabe(ancho, largo, 24)) {
    s_copiar(nombre, largo);
    return 24;
  }
  const char *corto = juego_texto(dc.etiqueta_mesa);
  s_copiar(nombre, corto);
  return s_cabe(ancho, corto, 24) ? 24 : 14;
}

PaginaRadial pagina_radial(const ListaRadial &l, int marca, const Partida &p,
                           const Navegacion &nav, Idioma i, const EstadoBateria &e,
                           AnchoRadial ancho, const Turnos *turnos, uint32_t ahora,
                           const EstadoMarcadores *marcas, bool bluetooth) {
  PaginaRadial x;
  const DefinicionJuego &def = p.definicion();
  const ConfigPartida &c = p.config();
  const int j = nav.jugador();
  x.color_marca = c.colores[j >= 0 && j < JUGADORES_MAX ? j : 0];
  x.n = l.n < RADIAL_OPCIONES_MAX ? l.n : RADIAL_OPCIONES_MAX;
  for (int k = 0; k < x.n; k++) {
    x.op[k].pos = radial_posicion(l, k);
    x.op[k].icono = radial_icono(def, l.op[k], marcas);
  }
  x.marca = marca < 0 ? 0 : (marca >= x.n ? x.n - 1 : marca);
  if (x.n > 0) {
    x.centro_icono = x.op[x.marca].icono;
    x.nombre_talla = radial_nombre(def, l.op[x.marca], i, ancho, x.nombre);
  }
  // La línea del turno (paso 59.8): si no cabe, solo lo que lleva el turno.
  if (turnos != nullptr && c.turnos && turnos->empezado()) {
    formato_turno_radial(*turnos, ahora, x.turno);
    if (ancho != nullptr && ancho(x.turno, 14) > PAGINA_RADIAL_TURNO_MAX) {
      char d[FORMATO_DURACION_TAM];
      formato_duracion(turnos->turno_ms(ahora), d);
      s_copiar(x.turno, d);
    }
    x.turno_color = c.colores[turnos->juega()];
  }
  const bool con_turno = x.turno[0] != '\0';
  x.icono_pos = {0, con_turno ? PAGINA_RADIAL_TURNO_ICONO_DY : PAGINA_RADIAL_ICONO_DY};
  x.nombre_pos = {0, con_turno ? PAGINA_RADIAL_TURNO_NOMBRE_DY : PAGINA_RADIAL_NOMBRE_DY};
  x.turno_pos = {0, PAGINA_RADIAL_TURNO_DY};
  x.bateria_pos = {0, PAGINA_RADIAL_BATERIA_DY};
  x.bateria = formato_bateria(e, false, true);
  x.bluetooth = bluetooth;
  return x;
}

uint32_t tema_bateria(const Tema &t, ColorBateria c) {
  switch (c) {
    case ColorBateria::Normal: return t.bateria_normal;
    case ColorBateria::Baja: return t.bateria_baja;
    case ColorBateria::Critica: return t.bateria_critica;
  }
  return t.bateria_normal;
}

ColoresRadial colores_radial(const PaginaRadial &p, const Tema &t) {
  ColoresRadial k;
  k.velo = t.mesa_separador;
  k.velo_opa = t.radial_velo_opa;
  k.icono = t.texto;
  k.icono_opa = t.opa_secundario;
  k.marca = tema_color(t, p.color_marca).acento;
  k.icono_marcado = t.mesa_separador;
  k.centro_fondo = t.mesa_separador;
  k.centro_borde = t.mesa_centro_borde;
  k.centro_icono = t.texto;
  k.nombre = t.texto;
  k.bateria = tema_bateria(t, p.bateria.color);
  k.bluetooth = tema_seccion(t, SeccionMenu::Dispositivo).acento;
  k.turno = tema_color(t, p.turno_color).acento;
  return k;
}
