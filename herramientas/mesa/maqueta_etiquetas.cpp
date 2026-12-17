// maqueta_etiquetas.cpp — Escribe en PGM las etiquetas de MESA tal como las compone y gira
// la placa (ui/texto_a8 y ui/giro_a8, paso 50.2), con las mismas fuentes: para mirarlas
// en el PC antes de grabar. Lo compila y ejecuta herramientas/mesa/maquetas.py, que las
// junta con las imágenes de antes del paso 48 (las del script, en git) en una hoja.
// Uso: maqueta_etiquetas CARPETA TEXTO…  → CARPETA/<n>_<giro>.pgm, n el orden del texto, con
// (dx, dy) en un comentario de la cabecera.

#include <cstdio>
#include <string>
#include <vector>

#include "medida_fuente.h"
#include "ui/giro_a8.h"
#include "ui/texto_a8.h"

int main(int argc, char **argv) {
  if (argc < 3) {
    std::fprintf(stderr, "uso: %s CARPETA TEXTO...\n", argv[0]);
    return 2;
  }
  const std::string carpeta = argv[1];
  for (int n = 2; n < argc; n++) {
    FuenteA8Pc f(montserrat_texto_14);
    const CajaTextoA8 c = texto_a8_caja(f, argv[n]);
    std::vector<uint8_t> img(static_cast<size_t>(c.ancho) * c.alto);
    if (!c.valida || !texto_a8_componer(f, argv[n], c, img.data(), img.size())) {
      std::fprintf(stderr, "no se puede componer \"%s\"\n", argv[n]);
      return 1;
    }
    const RectA8 ref = giro_a8_referencia(img.data(), c.ancho, c.alto);
    for (int giro : {0, 90, 120, 180, 240, 270}) {
      std::vector<uint8_t> t(giro_a8_trabajo(ref.ancho, ref.alto, giro));
      CajaGiroA8 caja;
      if (!giro_a8_girar(img.data(), c.ancho, c.alto, ref, giro, t.data(), t.size(), caja)) {
        std::fprintf(stderr, "no se puede girar \"%s\" %d\n", argv[n], giro);
        return 1;
      }
      const std::string ruta = carpeta + "/" + std::to_string(n - 2) + "_" +
                               std::to_string(giro) + ".pgm";
      FILE *s = std::fopen(ruta.c_str(), "wb");
      if (s == nullptr) return 1;
      std::fprintf(s, "P5\n# %d %d\n%d %d\n255\n", caja.dx, caja.dy, caja.ancho, caja.alto);
      std::fwrite(t.data(), 1, static_cast<size_t>(caja.ancho) * caja.alto, s);
      std::fclose(s);
    }
  }
  return 0;
}
