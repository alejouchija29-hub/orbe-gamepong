// nombres_mesa.cpp — Los nombres de MESA y DOS Y DOS (ver nombres_mesa.h), sin LVGL.

#include "nombres_mesa.h"

#include <string.h>

#include "../app/crc32.h"
#include "../recursos/mesa/mesa_medidas.h"
#include "formato_contador.h"
#include "giro_a8.h"
#include "mesa.h"
#include "nombre_jugador.h"

namespace {

constexpr size_t s_alinear = 4;   // LV_DRAW_BUF_ALIGN (lv_conf.h), como etiquetas_mesa

size_t s_alineado(size_t n) { return (n + s_alinear - 1) / s_alinear * s_alinear; }

// El índice de giro en mesa_capsula_giro (el de EtiquetaMesa::giros), o -1.
int s_indice_giro(int giro) {
  for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
    if (mesa_capsula_giro[k] == giro) return k;
  }
  return -1;
}

// Compone texto en f, lo gira giro grados (índice k) y lo deja en bufer desde usado (alineado).
// false si no cabe o no se puede.
bool s_imagen(FuenteA8 &f, const char *texto, int k, uint8_t *trabajo, size_t n_trabajo,
              uint8_t *bufer, size_t n_bufer, size_t &usado, EtiquetaMesa &et) {
  const CajaTextoA8 caja = texto_a8_caja(f, texto);
  if (!caja.valida) return false;
  const size_t n0 = static_cast<size_t>(caja.ancho) * static_cast<size_t>(caja.alto);
  if (n0 > n_trabajo) return false;
  if (!texto_a8_componer(f, texto, caja, trabajo, n_trabajo)) return false;
  const RectA8 ref = giro_a8_referencia(trabajo, caja.ancho, caja.alto);
  if (!ref.hay) return false;
  uint8_t *lienzo = trabajo + n0;
  CajaGiroA8 g;
  if (!giro_a8_girar(trabajo, caja.ancho, caja.alto, ref, mesa_capsula_giro[k], lienzo,
                     n_trabajo - n0, g)) {
    return false;
  }
  const size_t n = static_cast<size_t>(g.ancho) * static_cast<size_t>(g.alto);
  const size_t hasta = s_alineado(usado + n);
  if (hasta > n_bufer) return false;
  memcpy(bufer + usado, lienzo, n);
  memset(bufer + usado + n, 0, hasta - usado - n);
  et = EtiquetaMesa{};
  et.hay = true;
  et.tinta[0] = static_cast<int16_t>(ref.ancho * 16);
  et.tinta[1] = static_cast<int16_t>(ref.alto * 16);
  ImagenEtiquetaMesa &im = et.giros[k];
  im.pixeles = bufer + usado;
  im.caja[0] = static_cast<int16_t>(g.ancho);
  im.caja[1] = static_cast<int16_t>(g.alto);
  im.caja[2] = static_cast<int16_t>(g.dx);
  im.caja[3] = static_cast<int16_t>(g.dy);
  usado = hasta;
  return true;
}

}   // namespace

bool nombres_mesa_generar(const ConfigPartida &c, FuenteA8 &f14, FuenteA8 &f24,
                          AnchoTexto ancho, uint8_t *trabajo, size_t n_trabajo, uint8_t *bufer,
                          size_t n_bufer, NombresMesa &n) {
  n = NombresMesa{};
  const Disposicion d = c.disposicion;
  if (d != Disposicion::Alrededor && d != Disposicion::DosYDos) return true;
  const NombresVista v =
      nombres_vista(c, d == Disposicion::DosYDos ? SitioNombre::DosYDos : SitioNombre::Mesa,
                    ancho);
  if (v.talla == 0) return true;   // ninguno: "Jn" del script
  if (trabajo == nullptr || bufer == nullptr) return false;
  FuenteA8 &f = v.talla == 14 ? f14 : f24;
  const int jugadores = c.jugadores < MESA_JUGADORES_MIN ? MESA_JUGADORES_MIN
                        : (c.jugadores > JUGADORES_MAX ? JUGADORES_MAX : c.jugadores);
  const int vista = jugadores - MESA_JUGADORES_MIN;
  const bool dos = mesa_cuadrada(d, jugadores);
  size_t usado = 0;
  NombresMesa x;
  x.talla = v.talla;
  for (int j = 0; j < jugadores; j++) {
    const int giro = dos ? mesa_glifos_giro_dos[j] : mesa_glifos_giro[vista][j];
    const int k = s_indice_giro(giro);
    if (k < 0) return false;
    if (v.con_nombre(j)) {
      // El nombre: la misma imagen en los dos idiomas.
      if (!s_imagen(f, v.nombre[j], k, trabajo, n_trabajo, bufer, n_bufer, usado, x.e[j][0])) {
        return false;
      }
      x.imagenes++;
      for (int i = 1; i < IDIOMAS; i++) x.e[j][i] = x.e[j][0];
    } else if (v.talla != 24) {
      // Sin nombre, en otra talla que la de "Jn": su "Jn" en esa, en cada idioma.
      for (int i = 0; i < IDIOMAS; i++) {
        char jn[FORMATO_JN_TAM];
        formato_jn(j, static_cast<Idioma>(i), jn);
        if (!s_imagen(f, jn, k, trabajo, n_trabajo, bufer, n_bufer, usado, x.e[j][i])) {
          return false;
        }
        x.imagenes++;
      }
    }
  }
  x.bytes = usado;
  x.crc = crc32_sumar(0, bufer, usado);
  n = x;
  return true;
}

const EtiquetaMesa *nombres_mesa_de(const NombresMesa &n, int j, Idioma i) {
  const int k = static_cast<int>(i);
  if (n.talla == 0 || j < 0 || j >= JUGADORES_MAX || k < 0 || k >= IDIOMAS) return nullptr;
  const EtiquetaMesa &e = n.e[j][k];
  return e.hay ? &e : nullptr;
}
