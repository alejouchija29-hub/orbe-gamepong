// pagina_foco.cpp — Lo que pinta FOCO (paso 69.6), sin LVGL. Ver pagina_foco.h.

#include "pagina_foco.h"

#include <math.h>

#include <stdio.h>
#include <string.h>

#include "nombre_jugador.h"

bool TarjetaFoco::operator==(const TarjetaFoco &o) const {
  return jugador == o.jugador && color == o.color && strcmp(nombre, o.nombre) == 0 &&
         strcmp(numero, o.numero) == 0 && elegida == o.elegida && letal == o.letal &&
         meta == o.meta && numero_tono == o.numero_tono && perdido == o.perdido &&
         caja.cx == o.caja.cx &&
         caja.cy == o.caja.cy && caja.ancho == o.caja.ancho && caja.alto == o.caja.alto &&
         caja.radio == o.caja.radio;
}

bool PaginaFoco::operator==(const PaginaFoco &o) const {
  if (jugadores != o.jugadores || solo != o.solo || arriba != o.arriba || color != o.color ||
      atenuada != o.atenuada || strcmp(nombre, o.nombre) != 0 || perdido != o.perdido ||
      strcmp(numero, o.numero) != 0 || tono != o.tono || strcmp(pie, o.pie) != 0 ||
      pie_tono != o.pie_tono || pie_oculto != o.pie_oculto || pareja != o.pareja ||
      aro.inicio != o.aro.inicio ||
      aro.fin != o.aro.fin || llenado != o.llenado || tarjetas != o.tarjetas ||
      !(flecha == o.flecha) || !(boton == o.boton) || !(marcas == o.marcas)) {
    return false;
  }
  for (int k = 0; k < tarjetas && k < JUGADORES_MAX - 1; k++) {
    if (!(tarjeta[k] == o.tarjeta[k]) || !(marcas_tarjeta[k] == o.marcas_tarjeta[k])) return false;
  }
  for (int k = 0; k < CAPSULAS_CAMBIO_MAX; k++) {
    if (!(capsulas[k] == o.capsulas[k])) return false;
  }
  return true;
}

// Pone en k la cápsula c (su texto y su color), centrada en (x, y).
static void s_capsula(CapsulaPartida &k, const CapsulaCambio &c, int x, int y) {
  k = CapsulaPartida{};
  snprintf(k.texto, sizeof k.texto, "%s", c.texto);
  k.malo = c.malo;
  k.x = x;
  k.y = y;
  k.ancla = AnclaCapsula::Centro;
}

// El pie de uno por rival (paso 69.7): el nombre del contador si cabe en PAGINA_FOCO_PIE_MAX (sin
// medir, se da por bueno, como el rótulo de la pareja de LISTA); si no, su etiqueta de la mesa.
static void s_pie_pareja(const DefContador &d, AnchoTexto ancho, char (&t)[FORMATO_ROTULO_TAM]) {
  const char *largo = juego_texto(d.nombre);
  bool cabe = largo[0] != '\0';
  if (cabe && ancho != nullptr) {
    const int px = ancho(largo, PAGINA_FOCO_TALLA_NOMBRE);
    cabe = px > 0 && px <= PAGINA_FOCO_PIE_MAX;
  }
  snprintf(t, sizeof t, "%s", cabe ? largo : juego_texto(d.etiqueta_mesa));
}

PaginaFoco pagina_foco(const Partida &p, const Navegacion &nav, int arriba, Idioma i,
                       const CapsulasCambio &capsulas, bool alerta, const IndicadorTurno &turno,
                       AnchoTexto ancho) {
  PaginaFoco x;
  x.boton = boton_partida(p, nav);
  x.boton.alerta = alerta && x.boton.visible;
  CentroMesa sin_centro;
  centro_poner_turno(sin_centro, x.boton, turno);   // como en UNO: solo el botón
  const int n = p.jugadores();
  x.jugadores = n;
  x.solo = n == 1;
  if (x.solo) x.aro = mesa_aro_solo();
  const Contador c = nav.contador();
  const DefinicionJuego &def = p.definicion();
  const DefContador &d = def.contadores[c.indice];
  // Quién va arriba y quién es la víctima (-1: ninguna).
  int victima = -1;
  if (d.por_rival) {
    arriba = c.rival;
    victima = nav.jugador();
  } else if (nav.jugador() != arriba) {
    victima = nav.jugador();
  }
  if (arriba < 0 || arriba >= n) arriba = 0;
  if (victima == arriba) victima = -1;
  x.arriba = arriba;
  x.color = p.config().colores[arriba];
  x.atenuada = victima >= 0;
  x.perdido = p.jugador(arriba).ha_perdido();

  // La franja: el nombre (o "JUGADOR n"), el número y el rótulo.
  formato_jugador_rotulo(arriba, i, x.nombre);
  {
    const NombresVista nombres = nombres_vista(p.config(), SitioNombre::Foco, ancho);
    if (nombres.con_nombre(arriba)) snprintf(x.nombre, sizeof x.nombre, "%s", nombres.nombre[arriba]);
  }
  // En uno por rival (paso 69.7), el número de arriba es su principal (contexto); el pie, solo el
  // contador ("COMANDANTE"), y el aro, el daño a la víctima.
  const Contador arriba_c = d.por_rival ? p.principal() : c;
  const int v = p.valor(arriba, arriba_c);
  formato_contador_texto(v, x.numero);
  x.tono = formato_contador_tono(def, arriba_c, v);
  // El rótulo y el aro, en el tono de lo que miden (como en UNO: rojo con letal, oro en la meta):
  // el contador del de arriba o, en uno por rival, el daño a la víctima.
  if (d.por_rival) {
    x.pareja = true;
    s_pie_pareja(d, ancho, x.pie);
    const int victima_valida = victima >= 0 ? victima : arriba;
    x.pie_tono = formato_contador_tono(def, {c.indice, arriba}, p.valor(victima_valida, c));
    x.llenado = formato_llenado(p, victima_valida, c);
  } else {
    formato_contador_rotulo(def, c, i, x.pie);
    x.pie_tono = x.tono;
    x.llenado = formato_llenado(p, arriba, c);
  }

  // Las tarjetas: los demás, el siguiente en jugar primero.
  const NombresVista nombres = nombres_vista(p.config(), SitioNombre::Tarjeta, ancho);
  x.tarjetas = n - 1;
  for (int k = 1; k < n && k < JUGADORES_MAX; k++) {
    TarjetaFoco &t = x.tarjeta[k - 1];
    t.jugador = mesa_tarjeta_jugador(n, arriba, k);
    t.color = p.config().colores[t.jugador];
    t.perdido = p.jugador(t.jugador).ha_perdido();
    t.elegida = t.jugador == victima;
    t.caja = mesa_tarjeta(n, k, t.elegida);
    if (nombres.con_nombre(t.jugador)) {
      snprintf(t.nombre, sizeof t.nombre, "%s", nombres.nombre[t.jugador]);
    } else {
      char jn[FORMATO_JN_TAM];
      formato_jn(t.jugador, i, jn);
      snprintf(t.nombre, sizeof t.nombre, "%s", jn);
    }
    if (d.por_rival) {
      // Lo que el de arriba le ha hecho, en el tono del contador (el ámbar); en rojo si es letal.
      const Contador cw{c.indice, arriba};
      const int w = p.valor(t.jugador, cw);
      formato_contador_texto(w, t.numero);
      t.letal = contador_es_letal(d, w);
      t.numero_tono = formato_contador_tono(def, cw, w);
    } else {
      const int w = p.valor(t.jugador, c);
      formato_contador_texto(w, t.numero);
      t.letal = t.perdido;
      t.meta = !t.letal && contador_en_meta(d, w);
    }
    if (t.elegida) {
      x.flecha.visible = true;
      x.flecha.x = t.caja.cx;
      x.flecha.color = x.color;
    }
  }

  // Las cápsulas: la del de arriba, en lugar del pie; la de una tarjeta, sobre su nombre.
  for (int k = 0; k < capsulas.n && k < CAPSULAS_CAMBIO_MAX; k++) {
    const CapsulaCambio &cc = capsulas.c[k];
    if (cc.jugador == arriba) {
      s_capsula(x.capsulas[k], cc, 0, x.solo ? MESA_SOLO_PIE_DY : MESA_FOCO_PIE_DY);
      x.pie_oculto = true;
      continue;
    }
    for (int h = 0; h < x.tarjetas; h++) {
      const TarjetaFoco &t = x.tarjeta[h];
      if (t.jugador != cc.jugador) continue;
      const int dy = t.elegida ? PAGINA_FOCO_ELEGIDA_NOMBRE_DY : PAGINA_FOCO_TARJETA_NOMBRE_DY;
      s_capsula(x.capsulas[k], cc, t.caja.cx, t.caja.cy + dy);
    }
  }
  return x;
}

ColoresFoco colores_foco(const PaginaFoco &p, const Tema &t) {
  const ColoresJugador j = tema_color(t, p.color);
  ColoresFoco x{};
  x.fondo = t.mesa_separador;
  x.franja = p.atenuada ? tema_atenuado(t, j.fondo) : j.fondo;
  x.nombre = p.perdido ? t.letal : j.acento;
  x.numero = p.tono == TonoContador::Letal ? t.letal
             : p.tono == TonoContador::Meta ? t.meta
                                            : t.texto;
  const ColorTono tono = tema_tono(t, p.pie_tono);
  x.pie = tono.color;
  x.textos_opa = p.atenuada ? t.opa_atenuado : static_cast<uint8_t>(255);
  // Con víctima, lo del de arriba se atenúa; en la pareja (paso 69.7), el pie y el aro son de la
  // víctima (lo que cambia la rueda) y van enteros, y el aro no se pone rojo porque el de arriba
  // haya perdido: mide el daño, no a él.
  const bool apagar = p.atenuada && !p.pareja;
  x.pie_opa = apagar ? static_cast<uint8_t>(tono.opa * t.opa_atenuado / 255) : tono.opa;
  x.aro = p.perdido && !p.pareja ? t.letal : tema_medidor(t, p.pie_tono, j.acento);
  x.aro_opa = apagar ? t.opa_atenuado : static_cast<uint8_t>(255);
  x.aro_vacio_opa = t.opa_punto_inactivo;
  x.flecha = j.acento;
  for (int k = 0; k < p.tarjetas && k < JUGADORES_MAX - 1; k++) {
    const TarjetaFoco &a = p.tarjeta[k];
    const ColoresJugador c = tema_color(t, a.color);
    ColoresTarjeta &y = x.tarjeta[k];
    y.fondo = c.fondo;
    y.nombre = a.perdido ? t.letal : c.acento;
    y.numero = a.letal ? t.letal : (a.meta ? t.meta : tema_medidor(t, a.numero_tono, t.texto));
    y.borde = t.texto;
  }
  return x;
}

void pagina_foco_poner_marcas(PaginaFoco &x, const Partida &p, const EstadoMarcadores &e,
                              AnchoTexto ancho) {
  const DefinicionJuego &def = p.definicion();
  x.marcas = {};
  if (ancho != nullptr) {
    const int w = ancho(x.nombre, 24);
    if (w > 0) {
      // Hasta dónde llega el cristal en la línea del nombre (con la tinta de la marca hacia arriba).
      const int dy = x.solo ? MESA_SOLO_NOMBRE_DY : MESA_FOCO_NOMBRE_DY;
      const double y = dy - FILA_MARCAS_GRANDE / 2.0;
      const int hasta = static_cast<int>(sqrt(static_cast<double>(PAGINA_FOCO_MARCAS_RADIO_MAX) *
                                                  PAGINA_FOCO_MARCAS_RADIO_MAX - y * y));
      x.marcas = fila_marcas(def, e, x.arriba, w / 2 + PAGINA_FOCO_MARCAS_AIRE + FILA_MARCAS_GRANDE / 2,
                             dy, PAGINA_FOCO_MARCAS_PASO, FILA_MARCAS_GRANDE, hasta);
    }
  }
  for (int k = 0; k < x.tarjetas && k < JUGADORES_MAX - 1; k++) {
    const TarjetaFoco &t = x.tarjeta[k];
    const int cx = t.caja.cx + t.caja.ancho / 2 - PAGINA_FOCO_MARCA_TARJETA_DENTRO;
    const int cy = t.caja.cy - t.caja.alto / 2 + PAGINA_FOCO_MARCA_TARJETA_DENTRO;
    x.marcas_tarjeta[k] = fila_marcas(def, e, t.jugador, cx, cy, 0, FILA_MARCAS_PEQUENA, 1000, 1);
  }
}
