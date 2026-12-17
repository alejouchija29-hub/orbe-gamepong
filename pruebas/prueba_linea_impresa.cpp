// prueba_linea_impresa.cpp — Escribir una línea en la imagen de un scroll (0.83.0, ui/linea_impresa)
// con las fuentes de imprimir reales: centrada por su avance (la pluma en cx − ⌊avance / 2⌋), con su
// línea base en y_base, a 1 bit con el umbral de 128, recortada al papel y sin tocar nada si falta
// una letra; y el CRC de la imagen de ejemplo (meta_ejemplo(): «{1}/{1}» y «y {2} monedas» con
// varios valores), un vector fijo: si cambia, se cambia aquí a sabiendas. Con ESCRIBIR_MUESTRA=1
// escribe build/pruebas/muestra_campos_<n>.pbm para compararla a ojo con «Imprimir aquí» del editor.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "app/crc32.h"
#include "app/scrolls_campos.h"
#include "comprobar.h"
#include "medida_fuente.h"
#include "meta_scroll.h"
#include "ui/linea_impresa.h"

static std::vector<uint8_t> s_trabajo(384 * 3 * 96);

static int s_punto(const std::vector<uint8_t> &b, int x, int y) {
  return (b[static_cast<size_t>(y) * SCROLL_BYTES_FILA + (x >> 3)] >> (x & 7)) & 1;
}

// La caja de la tinta de una imagen (x0, y0, x1, y1 incluidos); x0 = -1 si no hay.
struct Caja {
  int x0 = -1, y0 = 0, x1 = 0, y1 = 0;
};
static Caja s_tinta(const std::vector<uint8_t> &b, int alto) {
  Caja c;
  for (int y = 0; y < alto; y++) {
    for (int x = 0; x < SCROLL_ANCHO; x++) {
      if (!s_punto(b, x, y)) continue;
      if (c.x0 < 0) {
        c = {x, y, x, y};
      } else {
        c.x0 = std::min(c.x0, x);
        c.x1 = std::max(c.x1, x);
        c.y0 = std::min(c.y0, y);
        c.y1 = std::max(c.y1, y);
      }
    }
  }
  return c;
}

static void s_escribir_pbm(const std::vector<uint8_t> &b, int alto, const std::string &ruta) {
  FILE *f = std::fopen(ruta.c_str(), "wb");
  if (f == nullptr) return;
  std::fprintf(f, "P4\n%d %d\n", SCROLL_ANCHO, alto);
  // PBM: el bit más alto, a la izquierda.
  for (size_t i = 0; i < b.size(); i++) {
    uint8_t r = 0;
    for (int k = 0; k < 8; k++) r |= static_cast<uint8_t>(((b[i] >> k) & 1) << (7 - k));
    std::fputc(r, f);
  }
  std::fclose(f);
}

int main() {
  const int alto = 100;
  // Centrada: «MMM» en cx 192 queda igual de lejos de los dos lados de su avance.
  {
    FuenteA8Pc f(*fuente_impresion_pc(40, false));
    std::vector<uint8_t> b(alto * SCROLL_BYTES_FILA, 0);
    COMPROBAR(linea_imprimir(f, "MMM", 192, 60, b.data(), alto, s_trabajo.data(), s_trabajo.size()));
    const Caja c = s_tinta(b, alto);
    const int av = fuente_ancho(*fuente_impresion_pc(40, false), "MMM");
    const int pluma = 192 - av / 2;
    COMPROBAR(c.x0 >= pluma && c.x1 < pluma + av);
    COMPROBAR(std::abs((c.x0 + c.x1) - 2 * 192) <= 4);
    // La línea base: la M se apoya en la fila 59 (la de encima de la base, ±1).
    COMPROBAR(c.y1 >= 58 && c.y1 <= 60);
    COMPROBAR(c.y0 >= 60 - 40 && c.y0 < 60 - 20);
    // Moverla 7 px la mueve 7 px.
    std::vector<uint8_t> b2(alto * SCROLL_BYTES_FILA, 0);
    COMPROBAR(linea_imprimir(f, "MMM", 199, 63, b2.data(), alto, s_trabajo.data(), s_trabajo.size()));
    const Caja c2 = s_tinta(b2, alto);
    COMPROBAR(c2.x0 == c.x0 + 7 && c2.x1 == c.x1 + 7 && c2.y0 == c.y0 + 3 && c2.y1 == c.y1 + 3);
    // Pinta encima (OR): la raya sigue.
    std::vector<uint8_t> b3(alto * SCROLL_BYTES_FILA, 0);
    for (int x = 0; x < SCROLL_BYTES_FILA; x++) b3[50 * SCROLL_BYTES_FILA + x] = 0xFF;
    COMPROBAR(linea_imprimir(f, "MMM", 192, 60, b3.data(), alto, s_trabajo.data(), s_trabajo.size()));
    COMPROBAR(s_punto(b3, 0, 50) && s_punto(b3, 383, 50));
    // Recorte: en el borde no se escribe fuera (SANEAR=1 lo vería) y queda la mitad de dentro.
    std::vector<uint8_t> b4(alto * SCROLL_BYTES_FILA, 0);
    COMPROBAR(linea_imprimir(f, "MMM", 0, 30, b4.data(), alto, s_trabajo.data(), s_trabajo.size()));
    const Caja c4 = s_tinta(b4, alto);
    COMPROBAR(c4.x0 == 0 && c4.x1 < av / 2 + 2);
    COMPROBAR(linea_imprimir(f, "MMM", 384, 10, b4.data(), alto, s_trabajo.data(), s_trabajo.size()));
    COMPROBAR(linea_imprimir(f, "MMM", 192, 140, b4.data(), alto, s_trabajo.data(), s_trabajo.size()));
    // Sin una letra, false y nada pintado.
    std::vector<uint8_t> b5(alto * SCROLL_BYTES_FILA, 0);
    COMPROBAR(!linea_imprimir(f, "M\xC4\x80M", 192, 60, b5.data(), alto, s_trabajo.data(),
                              s_trabajo.size()));
    COMPROBAR(s_tinta(b5, alto).x0 < 0);
    // Vacía o de espacios: nada, y vale.
    COMPROBAR(linea_imprimir(f, "   ", 192, 60, b5.data(), alto, s_trabajo.data(), s_trabajo.size()));
    COMPROBAR(s_tinta(b5, alto).x0 < 0);
    // Sin sitio en el trabajo: false y sin tocar.
    COMPROBAR(!linea_imprimir(f, "MMM", 192, 60, b5.data(), alto, s_trabajo.data(), 100));
    COMPROBAR(s_tinta(b5, alto).x0 < 0);
  }
  // El umbral: un píxel de cobertura 120 no pinta y uno de 136 sí (en la tinta, las dos).
  {
    FuenteA8Pc f(*fuente_impresion_pc(20, false));
    std::vector<uint8_t> b(alto * SCROLL_BYTES_FILA, 0);
    COMPROBAR(linea_imprimir(f, "o", 192, 50, b.data(), alto, s_trabajo.data(), s_trabajo.size()));
    const CajaTextoA8 caja = texto_a8_caja(f, "o");
    std::vector<uint8_t> a8(static_cast<size_t>(caja.ancho) * caja.alto);
    COMPROBAR(texto_a8_componer(f, "o", caja, a8.data(), a8.size()));
    const int x0 = 192 - fuente_ancho(*fuente_impresion_pc(20, false), "o") / 2 + caja.x;
    const int y0 = 50 - (f.alto_linea() - f.base()) + caja.y;
    int mal = 0, tinta = 0;
    for (int y = 0; y < caja.alto; y++) {
      for (int x = 0; x < caja.ancho; x++) {
        const int quiero = a8[y * caja.ancho + x] >= 128;
        tinta += quiero;
        if (s_punto(b, x0 + x, y0 + y) != quiero) mal++;
      }
    }
    COMPROBAR(mal == 0 && tinta > 10);
  }
  // Los glifos más grandes caben (la 60 SemiBold, «@W Ñ»).
  {
    FuenteA8Pc f(*fuente_impresion_pc(60, true));
    std::vector<uint8_t> b(alto * SCROLL_BYTES_FILA, 0);
    COMPROBAR(linea_imprimir(f, "@W Ñ", 192, 80, b.data(), alto, s_trabajo.data(), s_trabajo.size()));
    COMPROBAR(s_tinta(b, alto).x0 > 0);
  }
  // El ejemplo: la base con sus líneas, con varios valores.
  {
    const std::vector<uint8_t> e = meta_ejemplo();
    static MetaScroll m;
    COMPROBAR(campos_meta_leer(e.data(), e.size(), EJEMPLO_ALTO, &m));
    const int32_t valores[][2] = {{1, 0}, {-2, 2}, {5, 1}};
    const uint32_t esperado[] = {0x19ee764d, 0x728d3030, 0xf061fa24};
    for (int k = 0; k < 3; k++) {
      std::vector<uint8_t> b = bits_ejemplo();
      for (int i = 0; i < m.n_lineas; i++) {
        const LineaCampo &l = m.lineas[i];
        char r[SCROLL_LINEA_RESUELTA_TAM];
        COMPROBAR(campos_resolver(l.texto, m.campos, valores[k], r, sizeof r));
        FuenteA8Pc f(*fuente_impresion_pc(l.talla, l.negrita));
        COMPROBAR(linea_imprimir(f, r, l.cx, l.y_base, b.data(), EJEMPLO_ALTO, s_trabajo.data(),
                                 s_trabajo.size()));
      }
      const uint32_t crc = crc32_sumar(0, b.data(), b.size());
      std::printf("muestra %d (%d, %d): crc %08x\n", k, (int)valores[k][0], (int)valores[k][1],
                  (unsigned)crc);
      if (esperado[k] != 0) COMPROBAR(crc == esperado[k]);
      if (std::getenv("ESCRIBIR_MUESTRA") != nullptr) {
        s_escribir_pbm(b, EJEMPLO_ALTO, "build/pruebas/muestra_campos_" + std::to_string(k) + ".pbm");
      }
    }
  }
  return comprobar_resumen("prueba_linea_impresa");
}
