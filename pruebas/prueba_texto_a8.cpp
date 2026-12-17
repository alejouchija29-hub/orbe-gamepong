// prueba_texto_a8.cpp — Pruebas de ui/texto_a8 en el PC (paso 50.1): un texto compuesto
// glifo a glifo sale igual, píxel a píxel, que lo que pinta LVGL en una etiqueta (lo que
// recorre fuente_pixeles() de medida_fuente, con el alfa de 4 bpp × 17), con los .c reales
// de las fuentes. Se compila y ejecuta con pruebas/ejecutar.sh.
// Imprime el tamaño y el CRC32 de "VIDAS" compuesto: la placa, al arrancar, escribe los
// mismos en el Serial (las etiquetas de MESA, paso 50.3) si su FuenteA8 (la de LVGL) da lo
// mismo que la del PC.

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "app/crc32.h"
#include "comprobar.h"
#include "medida_fuente.h"
#include "ui/texto_a8.h"

// Lo que pinta LVGL: cada píxel de cada glifo, uno encima de otro como en texto_a8.
static std::vector<uint8_t> s_lvgl(const lv_font_t &f, const char *texto, const CajaTextoA8 &c) {
  std::vector<uint8_t> v(static_cast<size_t>(c.ancho) * c.alto, 0);
  bool fuera = false;
  fuente_pixeles(f, texto, [&](int x, int y, int alfa) {
    const int dx = x - c.x, dy = y - c.y;
    if (dx < 0 || dy < 0 || dx >= c.ancho || dy >= c.alto) {
      fuera = true;
      return;
    }
    const int a = alfa * 17;
    uint8_t &d = v[static_cast<size_t>(dy) * c.ancho + dx];
    d = static_cast<uint8_t>(a + d - (a * d + 127) / 255);
  });
  COMPROBAR(!fuera);
  return v;
}

// Compone texto y lo compara con lo de LVGL; devuelve la imagen.
static std::vector<uint8_t> s_comprobar(const lv_font_t &f, const char *texto,
                                        CajaTextoA8 *caja = nullptr) {
  FuenteA8Pc fuente(f);
  const CajaTextoA8 c = texto_a8_caja(fuente, texto);
  if (caja != nullptr) *caja = c;
  COMPROBAR(c.valida);
  if (!c.valida) return {};
  // La caja es la de las cajas de los glifos (fuente_caja).
  const TintaFuente cf = fuente_caja(f, texto);
  COMPROBAR(cf.hay && cf.izquierda == c.x && cf.arriba == c.y &&
            cf.derecha - cf.izquierda == c.ancho && cf.abajo - cf.arriba == c.alto);
  std::vector<uint8_t> v(static_cast<size_t>(c.ancho) * c.alto, 0xAA);
  // Sin sitio, no toca nada.
  COMPROBAR(!texto_a8_componer(fuente, texto, c, v.data(), v.size() - 1));
  COMPROBAR(v[0] == 0xAA);
  COMPROBAR(texto_a8_componer(fuente, texto, c, v.data(), v.size()));
  const std::vector<uint8_t> l = s_lvgl(f, texto, c);
  const bool iguales = v == l;
  COMPROBAR(iguales);
  if (!iguales) std::printf("  \"%s\" no sale como en LVGL\n", texto);
  return v;
}

int main() {
  const lv_font_t &f14 = montserrat_texto_14;

  // El avance (paso 57, el nombre del centro del menú radial): el mismo que fuente_ancho().
  for (const char *t : {"VIDAS", "COMANDANTE", "AL AZAR", "MENÚ", "CMDR", "W A V"}) {
    FuenteA8Pc f24(montserrat_texto_24);
    COMPROBAR(texto_a8_avance(f24, t) == fuente_ancho(montserrat_texto_24, t));
  }
  {
    FuenteA8Pc f(f14);
    COMPROBAR(texto_a8_avance(f, "\xff") == -1);
  }

  // Cada carácter de los textos de los contadores (0x20..0x5F, juego_validar), solo y en
  // pareja con cada otro (el kerning, y si se pisan).
  int pisan = 0;
  for (int a = 0x21; a <= 0x5F; a++) {
    const char solo[2] = {static_cast<char>(a), '\0'};
    s_comprobar(f14, solo);
    for (int b = 0x21; b <= 0x5F; b++) {
      const char par[3] = {static_cast<char>(a), static_cast<char>(b), '\0'};
      FuenteA8Pc fuente(f14);
      const CajaTextoA8 c = texto_a8_caja(fuente, par);
      std::vector<uint8_t> v(static_cast<size_t>(c.ancho) * c.alto);
      COMPROBAR(texto_a8_componer(fuente, par, c, v.data(), v.size()));
      COMPROBAR(v == s_lvgl(f14, par, c));
      // ¿Algún píxel lo pintan los dos glifos?
      int n = 0;
      fuente_pixeles(f14, par, [&](int, int, int) { n++; });
      int con_tinta = 0;
      for (uint8_t p : v) con_tinta += p > 0;
      if (con_tinta < n) pisan++;
    }
  }
  std::printf("prueba_texto_a8: %d parejas de 0x21..0x5F con glifos que se pisan\n", pisan);

  // Los de Magic, el más ancho posible (12 'W', 192 px de avance) y uno con espacios.
  for (const char *t : {"VIDAS", "LIFE", "VENENO", "POISON", "CMDR", "IMPUESTO", "TAX",
                        "WWWWWWWWWWWW", "MMMMMMMMMMMM", "Q,_[$@Q,_[$@", "A B"}) {
    s_comprobar(f14, t);
  }
  COMPROBAR(fuente_ancho(f14, "WWWWWWWWWWWW") == 192);

  // "VIDAS": su tinta mide 44 px de ancho (la de FRENTE).
  CajaTextoA8 c;
  const std::vector<uint8_t> vidas = s_comprobar(f14, "VIDAS", &c);
  const TintaFuente t = fuente_tinta(f14, "VIDAS");
  COMPROBAR(t.derecha - t.izquierda == 44);
  const uint32_t crc = crc32_sumar(0, vidas.data(), vidas.size());
  std::printf("prueba_texto_a8: \"VIDAS\" %dx%d en (%d, %d), crc %08lx\n", c.ancho, c.alto,
              c.x, c.y, static_cast<unsigned long>(crc));

  // Lo que no se puede componer: vacío, solo espacios, una letra que no está, UTF-8 roto.
  FuenteA8Pc fuente(f14);
  COMPROBAR(!texto_a8_caja(fuente, "").valida);
  COMPROBAR(!texto_a8_caja(fuente, "   ").valida);
  COMPROBAR(!texto_a8_caja(fuente, nullptr).valida);
  COMPROBAR(!texto_a8_caja(fuente, "VIDA\xC3").valida);
  COMPROBAR(!texto_a8_caja(fuente, "abc").valida);   // la 14 solo tiene 0x20..0x5F
  uint8_t b[4] = {1, 2, 3, 4};
  COMPROBAR(!texto_a8_componer(fuente, "", CajaTextoA8{}, b, sizeof b) && b[0] == 1);

  // Con la 24, que tiene tildes: una letra de dos bytes en UTF-8.
  s_comprobar(montserrat_texto_24, "\xC3\x81RBOL");

  return comprobar_resumen("prueba_texto_a8");
}
