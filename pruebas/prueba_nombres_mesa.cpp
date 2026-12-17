// prueba_nombres_mesa.cpp — Pruebas de ui/nombres_mesa (paso 62) en el PC: los nombres de MESA
// y DOS Y DOS, compuestos y girados como en la placa (con las tablas reales de las fuentes):
// cuándo no hay ninguno, la talla que sale ("todos o ninguno"), el "Jn" de la 14 por idioma, que
// el peor caso cabe en los búferes fijos (NOMBRES_MESA_BUFER y _TRABAJO), que pose_mesa_en() los
// pone en el sitio de "Jn" y la línea "NOMBRES:" de la placa con un CRC fijo.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "medida_fuente.h"
#include "ui/formato_contador.h"
#include "ui/mesa.h"
#include "ui/nombre_jugador.h"
#include "ui/nombres_mesa.h"
#include "ui/pose_mesa.h"
#include "recursos/mesa/mesa_medidas.h"

#include "juego_magic.h"
#include "comprobar.h"

// El CRC de la línea "NOMBRES:" de la placa con el ejemplo de prueba_linea().
static constexpr uint32_t NOMBRES_MESA_CRC_EJEMPLO = 0x76e723b3u;

static int s_ancho(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : talla == 32 ? montserrat_texto_32
                      : talla == 40 ? montserrat_texto_40 : montserrat_texto_24, t);
}

static std::vector<uint8_t> s_trabajo(NOMBRES_MESA_TRABAJO), s_bufer(NOMBRES_MESA_BUFER);

static bool s_generar(const ConfigPartida &c, NombresMesa &n) {
  FuenteA8Pc f14(montserrat_texto_14), f24(montserrat_texto_24);
  return nombres_mesa_generar(c, f14, f24, s_ancho, s_trabajo.data(), s_trabajo.size(),
                              s_bufer.data(), s_bufer.size(), n);
}

static ConfigPartida s_config(Disposicion d, int n, std::initializer_list<const char *> nombres) {
  ConfigPartida c = magic_commander();
  c.disposicion = d;
  c.jugadores = n;
  int j = 0;
  for (const char *x : nombres) nombre_copiar(c.nombres[j++], x);
  return config_normalizada_comun(c);
}

static void prueba_sin_nombres() {
  NombresMesa n;
  // Sin nombres, en FRENTE o sin medir: ninguno (y true).
  COMPROBAR(s_generar(s_config(Disposicion::Alrededor, 4, {}), n) && n.talla == 0);
  COMPROBAR(n.imagenes == 0 && n.bytes == 0);
  COMPROBAR(s_generar(s_config(Disposicion::Frente, 4, {"ANA"}), n) && n.talla == 0);
  COMPROBAR(nombres_mesa_de(n, 0, Idioma::Es) == nullptr);
  FuenteA8Pc f14(montserrat_texto_14), f24(montserrat_texto_24);
  COMPROBAR(nombres_mesa_generar(s_config(Disposicion::Alrededor, 4, {"ANA"}), f14, f24, nullptr,
                                 s_trabajo.data(), s_trabajo.size(), s_bufer.data(),
                                 s_bufer.size(), n) &&
            n.talla == 0);
  // Sin búferes: false y ninguno.
  COMPROBAR(!nombres_mesa_generar(s_config(Disposicion::Alrededor, 4, {"ANA"}), f14, f24, s_ancho,
                                  nullptr, 0, nullptr, 0, n) &&
            n.talla == 0);
  // Uno que no cabe ni en la 14 (DOS Y DOS con 4: 66): "Jn".
  COMPROBAR(s_generar(s_config(Disposicion::DosYDos, 4, {"ROBERTO"}), n) && n.talla == 0);
}

static void prueba_tallas() {
  NombresMesa n;
  // MESA con 4: ANA en la 24; el que no tiene nombre, el "Jn" del script (nullptr).
  COMPROBAR(s_generar(s_config(Disposicion::Alrededor, 4, {"ANA", "", "LU"}), n));
  COMPROBAR(n.talla == 24 && n.imagenes == 2);
  COMPROBAR(nombres_mesa_de(n, 0, Idioma::Es) != nullptr &&
            nombres_mesa_de(n, 0, Idioma::En) == nombres_mesa_de(n, 0, Idioma::En));
  COMPROBAR(nombres_mesa_de(n, 1, Idioma::Es) == nullptr);
  // Con MARTA (89 en la 24, de 70): todos a la 14, y los sin nombre con su "Jn" de la 14 en cada
  // idioma (2 con nombre + 2 × 2 "Jn").
  COMPROBAR(s_generar(s_config(Disposicion::Alrededor, 4, {"ANA", "MARTA"}), n));
  COMPROBAR(n.talla == 14 && n.imagenes == 2 + 2 * IDIOMAS);
  const EtiquetaMesa *j3es = nombres_mesa_de(n, 2, Idioma::Es);
  const EtiquetaMesa *j3en = nombres_mesa_de(n, 2, Idioma::En);
  COMPROBAR(j3es != nullptr && j3en != nullptr && j3es != j3en);
  // Cada uno solo con la imagen de su giro.
  for (int j = 0; j < 4; j++) {
    const EtiquetaMesa *e = nombres_mesa_de(n, j, Idioma::Es);
    int imagenes = 0;
    for (int k = 0; k < ETIQUETAS_MESA_GIROS; k++) {
      if (e->giros[k].pixeles == nullptr) continue;
      imagenes++;
      COMPROBAR(mesa_capsula_giro[k] == mesa_glifos_giro[2][j]);
    }
    COMPROBAR(imagenes == 1);
  }
  // DOS Y DOS con 4, con sus giros (0, 0, 180, 180).
  COMPROBAR(s_generar(s_config(Disposicion::DosYDos, 4, {"ANA", "LUIS", "EVA", "PEP"}), n));
  COMPROBAR(n.talla != 0);
  for (int j = 0; j < 4; j++) {
    const EtiquetaMesa *e = nombres_mesa_de(n, j, Idioma::Es);
    COMPROBAR(e != nullptr && e->giros[j < 2 ? 0 : 3].pixeles != nullptr);
  }
}

// El más ancho en la talla de los de la lista que cabe en hueco (y en 106 en la 14), cambiando
// la última letra para que no se repitan (j).
static std::string s_ancho_hasta(int talla, int hueco, int j) {
  std::string mejor;
  const char ultimas[] = "GDOQ";
  for (int k = 1; k <= NOMBRE_LETRAS_MAX; k++) {
    for (const char *base : {"W", "M", "O", "0"}) {
      std::string t;
      for (int i = 0; i < k - 1; i++) t += base;
      t += ultimas[j];
      if (s_ancho(t.c_str(), 14) > NOMBRE_ANCHO_MAX || s_ancho(t.c_str(), talla) > hueco) continue;
      if (s_ancho(t.c_str(), talla) > s_ancho(mejor.c_str(), talla)) mejor = t;
    }
  }
  return mejor;
}

// El peor caso de cada mesa y talla cabe en los búferes fijos.
static void prueba_peor() {
  size_t mas = 0;
  for (Disposicion d : {Disposicion::Alrededor, Disposicion::DosYDos}) {
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      const SitioNombre s = d == Disposicion::DosYDos ? SitioNombre::DosYDos : SitioNombre::Mesa;
      for (int talla : {24, 14}) {
        ConfigPartida c = s_config(d, n, {});
        for (int j = 0; j < n; j++) {
          nombre_copiar(c.nombres[j], s_ancho_hasta(talla, nombre_hueco(s, talla, n), j).c_str());
        }
        // En la 14, uno sin nombre (su "Jn" en cada idioma) en lugar del último.
        if (talla == 14) nombre_vaciar(c.nombres[n - 1]);
        NombresMesa x;
        COMPROBAR(s_generar(c, x));
        COMPROBAR(x.talla == talla || (talla == 14 && x.talla == 24));
        if (x.bytes > mas) mas = x.bytes;
      }
    }
  }
  std::printf("prueba_nombres_mesa: el peor caso ocupa %zu bytes (de %zu)\n", mas,
              NOMBRES_MESA_BUFER);
  COMPROBAR(mas <= NOMBRES_MESA_BUFER && mas > 0);
}

// pose_mesa_en(): el nombre en el sitio de "Jn", con su imagen de giro.
static void prueba_pose() {
  NombresMesa n;
  COMPROBAR(s_generar(s_config(Disposicion::Alrededor, 3, {"ANA", "LUIS", "EVA"}), n));
  for (int j = 0; j < 3; j++) {
    const EtiquetaMesa *e = nombres_mesa_de(n, j, Idioma::Es);
    const PoseSectorMesa sin = pose_mesa_en(Disposicion::Alrededor, 3, j, "40", Idioma::Es);
    const PoseSectorMesa con = pose_mesa_en(Disposicion::Alrededor, 3, j, "40", Idioma::Es,
                                            nullptr, e);
    COMPROBAR(!sin.rotulo_nombre && con.rotulo_nombre && con.rotulo.visible);
    COMPROBAR(e->giros[con.rotulo.imagen].pixeles != nullptr);
    // Cerca del de "Jn" (el mismo sitio, con otra tinta).
    const int dx = con.rotulo.x - sin.rotulo.x, dy = con.rotulo.y - sin.rotulo.y;
    COMPROBAR(dx * dx + dy * dy < 12 * 12);
    // El número, igual.
    COMPROBAR(con.numero[0].x == sin.numero[0].x && con.numero[0].y == sin.numero[0].y);
  }
}

// La línea "NOMBRES:" de la placa con MESA de 4 y ANA, LUIS, MARTA y EVA (la 14): el CRC tiene
// que ser este.
static void prueba_linea() {
  NombresMesa n;
  COMPROBAR(s_generar(s_config(Disposicion::Alrededor, 4, {"ANA", "LUIS", "MARTA", "EVA"}), n));
  std::printf("prueba_nombres_mesa: NOMBRES: talla %d, %d imágenes, %zu bytes, crc %08lx\n",
              n.talla, n.imagenes, n.bytes, static_cast<unsigned long>(n.crc));
  COMPROBAR(n.talla == 14 && n.imagenes == 4);
  COMPROBAR(n.crc == NOMBRES_MESA_CRC_EJEMPLO);
}

int main() {
  prueba_sin_nombres();
  prueba_tallas();
  prueba_peor();
  prueba_pose();
  prueba_linea();
  return comprobar_resumen("prueba_nombres_mesa");
}
