// aviso_marcador.cpp — El aviso de un marcador (ver aviso_marcador.h), sin LVGL.

#include "aviso_marcador.h"

#include <stdio.h>
#include <string.h>

#include "aspecto_contador.h"
#include "centro_mesa.h"
#include "mesa.h"

static_assert(2 * AVISO_RADIO == AVISO_ALTO, "los extremos, semicírculos");
static_assert(AVISO_RADIO > MESA_CENTRO_RADIO, "tapa el botón del centro entero");
static_assert(AVISO_ABAJO_DY - AVISO_ALTO / 2 < PARTIDA_BOTON_DY - PARTIDA_BOTON_RADIO,
              "tapa el botón de abajo por arriba");

bool AvisoMarcador::operator==(const AvisoMarcador &o) const {
  return visible == o.visible && x == o.x && y == o.y && icono == o.icono && tono == o.tono &&
         strcmp(nombre, o.nombre) == 0;
}

AvisoMarcador aviso_marcador(const DefinicionJuego &def, const EstadoMarcadores &e, int m,
                             Disposicion d) {
  AvisoMarcador a;
  const int v = marcadores_valor(def, e, m);
  if (v < 0) return a;
  const ValorMarcador &vm = def.marcadores[m].valores[v];
  a.visible = true;
  a.icono = centro_icono_indice(vm.icono);
  aspecto_tono(vm.tono, a.tono);
  snprintf(a.nombre, sizeof a.nombre, "%s", juego_texto(vm.nombre));
  // Las mesas, en el centro; UNO, LISTA y FOCO, sobre el botón de abajo.
  const bool mesa = d == Disposicion::Frente || d == Disposicion::Alrededor ||
                    d == Disposicion::DosYDos;
  a.y = mesa ? 0 : AVISO_ABAJO_DY;
  return a;
}

ColoresAviso colores_aviso(const AvisoMarcador &a, const Tema &t) {
  ColoresAviso k;
  const ColorTono tono = tema_tono(t, a.tono);
  k.fondo = t.mesa_separador;
  k.borde = tema_mezcla(tono.color, t.mesa_separador, tono.opa);
  k.icono = tono.color;
  k.icono_opa = tono.opa;
  k.nombre = t.texto;
  return k;
}
