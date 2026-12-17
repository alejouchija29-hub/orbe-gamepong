// prueba_etiquetas_mesa.cpp — Pruebas de ui/etiquetas_mesa en el PC (paso 50.3): las
// etiquetas de MESA de Magic (cuántas, cuántos bytes, su CRC32 y los textos que comparten:
// desde el paso 63, una por contador, en el idioma del juego),
// que cada imagen es la de ui/giro_a8 con su caja, y los casos raros (sin sitio, un texto
// sin tinta, el juego de las etiquetas largas). Se compila y ejecuta con pruebas/ejecutar.sh.
// Imprime la línea "MESA:" que la placa escribe al arrancar con Magic: tienen que coincidir
// (menos el tiempo).

#include <cstdio>
#include <cstring>
#include <vector>

#include "app/crc32.h"
#include "comprobar.h"
#include "juego_magic.h"
#include "medida_fuente.h"
#include "recursos/mesa/mesa_medidas.h"
#include "ui/etiquetas_mesa.h"
#include "ui/giro_a8.h"
#include "ui/texto_a8.h"

// Genera las de def como la placa (las dos pasadas); false si no se pudo.
static bool s_generar(const DefinicionJuego &def, EtiquetasMesa &e, std::vector<uint8_t> &bufer) {
  FuenteA8Pc f(montserrat_texto_14);
  std::vector<uint8_t> trabajo(etiquetas_mesa_trabajo(def, f));
  const size_t n = etiquetas_mesa_bytes(def, f, trabajo.data(), trabajo.size());
  bufer.assign(n, 0xAA);
  return n > 0 && etiquetas_mesa_generar(def, f, trabajo.data(), trabajo.size(), bufer.data(),
                                         bufer.size(), e);
}

// Cada imagen de la etiqueta es la del texto girado con giro_a8, y su tinta la de su
// referencia.
static void s_comprobar_imagenes(const EtiquetaMesa &et, const char *texto,
                                 const std::vector<uint8_t> &bufer) {
  FuenteA8Pc f(montserrat_texto_14);
  const CajaTextoA8 c = texto_a8_caja(f, texto);
  std::vector<uint8_t> img(static_cast<size_t>(c.ancho) * c.alto);
  COMPROBAR(texto_a8_componer(f, texto, c, img.data(), img.size()));
  const RectA8 ref = giro_a8_referencia(img.data(), c.ancho, c.alto);
  COMPROBAR(et.hay && et.tinta[0] == ref.ancho * 16 && et.tinta[1] == ref.alto * 16);
  for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
    std::vector<uint8_t> t(giro_a8_trabajo(ref.ancho, ref.alto, mesa_capsula_giro[k]));
    CajaGiroA8 g;
    COMPROBAR(giro_a8_girar(img.data(), c.ancho, c.alto, ref, mesa_capsula_giro[k], t.data(),
                            t.size(), g));
    const ImagenEtiquetaMesa &im = et.giros[k];
    COMPROBAR(im.caja[0] == g.ancho && im.caja[1] == g.alto && im.caja[2] == g.dx &&
              im.caja[3] == g.dy);
    // Dentro del búfer, alineada a 4 y con los mismos píxeles.
    const uint8_t *p = im.pixeles;
    COMPROBAR(p >= bufer.data() && p + g.ancho * g.alto <= bufer.data() + bufer.size());
    COMPROBAR((p - bufer.data()) % 4 == 0);
    COMPROBAR(std::memcmp(p, t.data(), static_cast<size_t>(g.ancho) * g.alto) == 0);
  }
}

static void prueba_magic() {
  const DefinicionJuego &def = juego_magic();
  EtiquetasMesa e;
  std::vector<uint8_t> bufer;
  COMPROBAR(s_generar(def, e, bufer));
  // 4 textos (VIDAS, VENENO, IMPUESTO y CMDR: hasta el paso 62, 7, con los ingleses) y 6
  // giros de cada uno.
  COMPROBAR(e.textos == 4 && e.imagenes == 24 && e.bytes == bufer.size());
  COMPROBAR(e.crc == crc32_sumar(0, bufer.data(), bufer.size()));
  // La línea que escribe la placa al arrancar (orbe.ino), sin el tiempo.
  std::printf("prueba_etiquetas_mesa: MESA: %d etiquetas, %d imágenes, %u bytes, crc %08lx\n",
              e.textos, e.imagenes, static_cast<unsigned>(e.bytes),
              static_cast<unsigned long>(e.crc));
  for (int c = 0; c < def.n_contadores; c++) {
    const EtiquetaMesa *et = etiquetas_mesa_de(e, c);
    COMPROBAR(et != nullptr);
    if (et != nullptr) s_comprobar_imagenes(*et, juego_texto(def.contadores[c].etiqueta_mesa), bufer);
  }
  // Cada una, las suyas.
  COMPROBAR(etiquetas_mesa_de(e, MAGIC_VIDAS)->giros[0].pixeles !=
            etiquetas_mesa_de(e, MAGIC_COMANDANTE)->giros[0].pixeles);
  // "VIDAS" sin girar: la referencia de 44 px (la tinta, ya par) por 10.
  const EtiquetaMesa *vidas = etiquetas_mesa_de(e, MAGIC_VIDAS);
  COMPROBAR(vidas->tinta[0] == 44 * 16 && vidas->tinta[1] == 10 * 16);
  COMPROBAR(vidas->giros[0].caja[0] == 44 && vidas->giros[0].caja[2] == 0);
  // Fuera de rango, nada.
  COMPROBAR(etiquetas_mesa_de(e, -1) == nullptr);
  COMPROBAR(etiquetas_mesa_de(e, def.n_contadores) == nullptr);
  COMPROBAR(etiquetas_mesa_de(e, CONTADORES_MAX) == nullptr);

  // El Magic en inglés: también 4 (LIFE, POISON, TAX y CMDR).
  EtiquetasMesa en;
  std::vector<uint8_t> b_en;
  COMPROBAR(s_generar(juego_magic_en(), en, b_en));
  COMPROBAR(en.textos == 4 && en.imagenes == 24 && en.crc != e.crc);
  std::printf("prueba_etiquetas_mesa: en/magic.json: MESA: %d etiquetas, %d imágenes, %u bytes, "
              "crc %08lx\n", en.textos, en.imagenes, static_cast<unsigned>(en.bytes),
              static_cast<unsigned long>(en.crc));

  // Dos contadores con el mismo texto comparten las imágenes (y cuentan como un texto).
  DefinicionJuego igual_dos = def;
  igual_dos.contadores[MAGIC_IMPUESTO].etiqueta_mesa.t = "VENENO";
  EtiquetasMesa e_igual;
  std::vector<uint8_t> b_igual;
  COMPROBAR(s_generar(igual_dos, e_igual, b_igual));
  COMPROBAR(e_igual.textos == 3 && e_igual.imagenes == 18);
  COMPROBAR(etiquetas_mesa_de(e_igual, MAGIC_VENENO)->giros[0].pixeles ==
            etiquetas_mesa_de(e_igual, MAGIC_IMPUESTO)->giros[0].pixeles);

  // Lo mismo dos veces (nada depende de lo que hubiera en los búferes).
  EtiquetasMesa e2;
  std::vector<uint8_t> b2;
  COMPROBAR(s_generar(def, e2, b2) && b2 == bufer && e2.crc == e.crc);

  // Sin sitio: falla y no deja ninguna.
  FuenteA8Pc f(montserrat_texto_14);
  std::vector<uint8_t> trabajo(etiquetas_mesa_trabajo(def, f));
  COMPROBAR(!etiquetas_mesa_generar(def, f, trabajo.data(), trabajo.size(), bufer.data(),
                                    bufer.size() - 1, e2));
  COMPROBAR(e2.textos == 0 && etiquetas_mesa_de(e2, 0) == nullptr);
  COMPROBAR(!etiquetas_mesa_generar(def, f, trabajo.data(), trabajo.size() / 2, bufer.data(),
                                    bufer.size(), e2));
  COMPROBAR(etiquetas_mesa_bytes(def, f, nullptr, 0) == 0);
}

static void prueba_raras() {
  // Un texto sin tinta (solo espacios) no tiene etiqueta; los demás sí.
  DefinicionJuego d = juego_magic();
  d.contadores[MAGIC_VENENO].etiqueta_mesa.t = "   ";
  EtiquetasMesa e;
  std::vector<uint8_t> bufer;
  COMPROBAR(s_generar(d, e, bufer));
  COMPROBAR(etiquetas_mesa_de(e, MAGIC_VENENO) == nullptr);
  COMPROBAR(etiquetas_mesa_de(e, MAGIC_IMPUESTO) != nullptr);
  COMPROBAR(e.textos == 3);

  // Las etiquetas largas (pruebas/juegos/etiquetas_largas.json): 12 'W', 12 'M' y las
  // que bajan y suben más (hasta el paso 62, en los dos idiomas de dos contadores; desde
  // el 63, en cuatro contadores).
  static JuegoCargado largas;
  juego_de_fichero("pruebas/juegos/etiquetas_largas.json", largas);
  COMPROBAR(s_generar(largas.def, e, bufer));
  COMPROBAR(e.textos == 4 && e.imagenes == 24);
  FuenteA8Pc f(montserrat_texto_14);
  std::printf("prueba_etiquetas_mesa: etiquetas_largas: %u bytes (trabajo %u), crc %08lx\n",
              static_cast<unsigned>(e.bytes),
              static_cast<unsigned>(etiquetas_mesa_trabajo(largas.def, f)),
              static_cast<unsigned long>(e.crc));
  for (int c = 0; c < largas.def.n_contadores; c++) {
    s_comprobar_imagenes(*etiquetas_mesa_de(e, c),
                         juego_texto(largas.def.contadores[c].etiqueta_mesa), bufer);
  }
}

int main() {
  prueba_magic();
  prueba_raras();
  return comprobar_resumen("prueba_etiquetas_mesa");
}
