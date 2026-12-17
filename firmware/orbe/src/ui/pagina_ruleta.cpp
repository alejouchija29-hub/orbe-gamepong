// pagina_ruleta.cpp — Qué pinta QUIÉN EMPIEZA (paso 56; fichas desde el 74.6) y de qué color.

#include "pagina_ruleta.h"

#include "formato_turno.h"
#include "nombre_jugador.h"

#include <stdio.h>
#include <string.h>
#include "pagina_mesa.h"   // MESA_TRAMO_ANCHO
#include "textos.h"

static_assert(RULETA_TRAMO_ANCHO == MESA_TRAMO_ANCHO, "el tramo de la ruleta es el de LISTA");

bool FichaRuleta::operator==(const FichaRuleta &o) const {
  return pos.x == o.pos.x && pos.y == o.pos.y && strcmp(rotulo, o.rotulo) == 0 &&
         color == o.color && encendida == o.encendida && visible == o.visible;
}

bool PaginaRuleta::operator==(const PaginaRuleta &o) const {
  for (int j = 0; j < JUGADORES_MAX; j++) {
    if (!(fichas[j] == o.fichas[j])) return false;
  }
  return jugadores == o.jugadores && indicado == o.indicado && con_tramo == o.con_tramo &&
         tramo.inicio == o.tramo.inicio && tramo.fin == o.tramo.fin && anillo == o.anillo &&
         con_luz == o.con_luz && luz.inicio == o.luz.inicio && luz.fin == o.luz.fin &&
         destello == o.destello && disco == o.disco && strcmp(pregunta, o.pregunta) == 0 &&
         strcmp(rotulo_disco, o.rotulo_disco) == 0 && strcmp(nombre, o.nombre) == 0 &&
         strcmp(turno, o.turno) == 0 && talla == o.talla && talla_disco == o.talla_disco;
}

bool ColoresRuleta::operator==(const ColoresRuleta &o) const {
  for (int j = 0; j < JUGADORES_MAX; j++) {
    if (fondo[j] != o.fondo[j] || borde[j] != o.borde[j] || rotulo[j] != o.rotulo[j]) {
      return false;
    }
  }
  return pantalla == o.pantalla && luz == o.luz && tramo == o.tramo &&
         raya_larga == o.raya_larga && raya_corta == o.raya_corta &&
         disco_fondo == o.disco_fondo && disco_borde == o.disco_borde &&
         pregunta == o.pregunta && disco_rotulo == o.disco_rotulo &&
         disco_nombre == o.disco_nombre && disco_turno == o.disco_turno;
}

PaginaRuleta pagina_ruleta(const Sorteo &s, const PoseRuleta &p, const ConfigPartida &c,
                           Idioma i, AnchoTexto ancho, ModoSorteo m) {
  PaginaRuleta r;
  const int n = s.jugadores();
  r.jugadores = n;
  r.indicado = p.indicado >= 0 && p.indicado < n ? p.indicado : -1;
  const char *prefijo = texto(Texto::PrefijoJugador, i);
  // Paso 62: los nombres, todos en la misma talla (o ninguno): en la ficha y, con ellos, en el
  // disco (si el del disco no cupiera en ninguna talla, el "Jn" de siempre).
  const NombresVista nombres = nombres_vista(c, SitioNombre::Ficha, ancho);
  if (nombres.talla != 0) r.talla = nombres.talla;
  const NombresVista en_disco = nombres.talla != 0
                                    ? nombres_vista(c, SitioNombre::CentroRuleta, ancho)
                                    : NombresVista{};
  if (en_disco.talla != 0) r.talla_disco = en_disco.talla;
  // Con el resultado dado (sorteado o a mano, ya sin girar), el elegido pasa al disco.
  const bool elegido = r.indicado >= 0 && !p.girando && s.resuelto();
  for (int j = 0; j < JUGADORES_MAX; j++) {
    FichaRuleta &x = r.fichas[j];
    if (j >= n) continue;   // no juega: vacío (la vista lo oculta)
    x.pos = ruleta_ficha(n, j);
    if (nombres.con_nombre(j)) {
      snprintf(x.rotulo, sizeof x.rotulo, "%s", nombres.nombre[j]);
    } else {
      snprintf(x.rotulo, sizeof x.rotulo, "%s%c", prefijo, static_cast<char>('1' + j));
    }
    x.color = c.colores[j];
    // Uno que no juega al sorteo (ha perdido, paso 57.9), siempre apagado.
    x.encendida = s.en_juego(j) && (r.indicado < 0 || j == r.indicado);
    x.visible = !(elegido && j == r.indicado);
  }
  snprintf(r.pregunta, sizeof r.pregunta, "%s", texto(Texto::SorteoPregunta, i));
  if (r.indicado < 0) return r;   // Pregunta: "?", sin tramo ni luz
  r.con_tramo = true;
  r.tramo = ruleta_tramo(n, r.indicado);
  if (p.girando) {
    r.con_luz = true;
    r.luz = ruleta_luz(n, r.indicado);
    r.disco = DiscoRuleta::Ninguno;
    return r;
  }
  if (!elegido) return r;   // propuesta a mano: "?" en el centro
  r.disco = DiscoRuleta::Elegido;
  r.anillo = true;
  r.tramo = {0, 359};
  r.destello = p.destello;
  const FichaRuleta &e = r.fichas[r.indicado];
  snprintf(r.nombre, sizeof r.nombre, "%s", e.rotulo);
  if (en_disco.talla == 0) {
    // Sin nombres (o sin talla en el disco): el "Jn" de la ficha.
    snprintf(r.nombre, sizeof r.nombre, "%s%c", prefijo, static_cast<char>('1' + r.indicado));
  }
  snprintf(r.rotulo_disco, sizeof r.rotulo_disco, "%s",
           texto(m == ModoSorteo::AlAzar ? Texto::SorteoLeToca : Texto::FilaEmpieza, i));
  if (m == ModoSorteo::Turnos) {
    char t[FORMATO_TURNO_NUMERO_TAM];
    formato_turno_numero(1, t);
    snprintf(r.turno, sizeof r.turno, "%s", t);
  }
  return r;
}

ColoresRuleta colores_ruleta(const PaginaRuleta &p, const Tema &t) {
  ColoresRuleta k{};
  k.pantalla = t.mesa_separador;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    const FichaRuleta &f = p.fichas[j];
    const ColoresJugador cj = tema_color(t, f.color);
    if (f.encendida) {
      k.fondo[j] = cj.fondo;
      k.borde[j] = cj.acento;
      k.rotulo[j] = cj.acento;
    } else {
      k.fondo[j] = tema_atenuado(t, cj.fondo);
      k.rotulo[j] = tema_mezcla(cj.acento, k.fondo[j], t.opa_atenuado);
      k.borde[j] = k.rotulo[j];
    }
  }
  k.disco_fondo = t.mesa_separador;
  k.disco_borde = t.mesa_centro_borde;
  k.pregunta = t.texto;
  if (p.indicado >= 0 && p.indicado < JUGADORES_MAX) {
    const ColoresJugador cj = tema_color(t, p.fichas[p.indicado].color);
    k.luz = tema_mezcla(cj.acento, t.mesa_separador, RULETA_LUZ_OPA);
    k.tramo = cj.acento;
    k.raya_larga = cj.acento;
    k.raya_corta = tema_mezcla(cj.acento, t.mesa_separador, RULETA_RAYA_CORTA_OPA);
    if (p.disco == DiscoRuleta::Elegido) {
      k.disco_fondo = cj.fondo;
      k.disco_borde = cj.acento;
      k.disco_nombre = cj.acento;
      k.disco_rotulo = tema_mezcla(t.texto, cj.fondo, t.opa_secundario);
      k.disco_turno = k.disco_rotulo;
    }
  }
  return k;
}
