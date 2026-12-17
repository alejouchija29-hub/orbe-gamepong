// prueba_fuentes_impresion.cpp — Las fuentes de imprimir (0.83.0, montserrat_imp_*): cada letra que
// la placa admite en un campo (campo_letra_imprimible de app/scrolls_campos, el recorte del editor
// de scrolls) está en las ocho; sus líneas crecen con la talla; la SemiBold no avanza menos que la
// Medium; el kerning de la Medium está (AV, To) y el de la SemiBold no; y el glifo más grande cabe en
// FUENTE_IMPRESION_LADO (el búfer de FuenteA8Grande en la placa). Imprime el alto de línea, la base
// y el glifo más grande de cada una. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>

#include "app/scrolls_campos.h"
#include "comprobar.h"
#include "medida_fuente.h"

// Copia de FUENTE_IMPRESION_LADO (ui/vista_fuentes_impresion.h, que incluye lvgl.h).
constexpr int LADO = 96;

int main() {
  int linea_antes[2] = {0, 0};
  for (int talla : SCROLL_TALLAS) {
    for (int negrita = 0; negrita < 2; negrita++) {
      const lv_font_t *f = fuente_impresion_pc(talla, negrita != 0);
      COMPROBAR(f != nullptr);
      if (f == nullptr) continue;
      int faltan = 0, lado = 0;
      for (uint32_t c = 0x20; c <= 0x2212; c++) {
        if (!campo_letra_imprimible(c)) continue;
        if (fuente_glifo(*f, c) == 0) {
          faltan++;
          std::printf("  falta U+%04X en la %d%s\n", (unsigned)c, talla, negrita ? " SemiBold" : "");
          continue;
        }
        GlifoA8 g;
        static uint8_t px[128 * 128];
        COMPROBAR(fuente_glifo_a8(*f, c, 0, px, sizeof px, g));
        if (g.ancho > lado) lado = g.ancho;
        if (g.alto > lado) lado = g.alto;
      }
      COMPROBAR(faltan == 0);
      COMPROBAR(lado <= LADO);
      COMPROBAR(f->line_height > linea_antes[negrita]);
      COMPROBAR(f->line_height >= talla && f->line_height <= talla * 5 / 4 + 2);
      linea_antes[negrita] = f->line_height;
      // El kerning: «AV» y «To» avanzan menos que sus letras sueltas en la Medium. La SemiBold
      // (v9.0, de GitHub) lo trae en una forma de GPOS que lv_font_conv 1.5.3 no lee: sin él (el
      // navegador sí lo aplica: en la placa sale 1–5 px más ancha; la caja del editor reserva lo
      // más ancho de los dos, medidas_impresion.json).
      const bool kern_av = fuente_ancho(*f, "AV") < fuente_ancho(*f, "A") + fuente_ancho(*f, "V");
      const bool kern_to = fuente_ancho(*f, "To") < fuente_ancho(*f, "T") + fuente_ancho(*f, "o");
      COMPROBAR(negrita ? !kern_av && !kern_to : kern_av && kern_to);
      std::printf("imprimir %d %s: línea %d, base %d, glifo mayor %d px\n", talla,
                  negrita ? "SemiBold" : "Medium", f->line_height, f->base_line, lado);
    }
    COMPROBAR(fuente_ancho(*fuente_impresion_pc(talla, true), "Monedas 700") >=
              fuente_ancho(*fuente_impresion_pc(talla, false), "Monedas 700"));
  }
  COMPROBAR(fuente_impresion_pc(24, false) == nullptr);
  return comprobar_resumen("prueba_fuentes_impresion");
}
