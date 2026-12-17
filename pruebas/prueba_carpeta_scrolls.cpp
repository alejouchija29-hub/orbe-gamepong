// prueba_carpeta_scrolls.cpp — Pruebas de app/carpeta_scrolls en el PC: las rutas de
// /scrolls/<juego>/<id>.bin (y la más larga), qué fichero es un scroll, un temporal u otra cosa, la
// ficha de scrolls.list con una cabecera buena, rota, desconocida o sin datos, si cabe en la flash
// y el escritor a trozos (cabecera y datos, como los vuelve a leer la ficha).
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstring>
#include <string>
#include <vector>

#include "app/carpeta_scrolls.h"
#include "app/scrolls.h"
#include "hw/almacen_juegos.h"

#include "comprobar.h"

static void prueba_rutas() {
  COMPROBAR(igual(CARPETA_SCROLLS, ALMACEN_SCROLLS_CARPETA));
  char r[SCROLLS_RUTA_TAM];
  COMPROBAR(scrolls_ruta_carpeta("magic", r, sizeof r) && igual(r, "/scrolls/magic"));
  COMPROBAR(scrolls_ruta("magic", "tesoro", false, r, sizeof r) &&
            igual(r, "/scrolls/magic/tesoro.bin"));
  COMPROBAR(scrolls_ruta("magic", "tesoro", true, r, sizeof r) &&
            igual(r, "/scrolls/magic/tesoro.tmp"));
  // La más larga cabe justa (con el cero) y la raíz del VFS deja 53 de 64.
  COMPROBAR(scrolls_ruta("abcdefghijklmno", "pqrstuvwxyz0123", true, r, sizeof r));
  COMPROBAR(std::strlen(r) + 1 == SCROLLS_RUTA_TAM);
  COMPROBAR(std::strlen(ALMACEN_JUEGOS_RAIZ) + std::strlen(r) == 53);
  // Lo que no vale.
  COMPROBAR(!scrolls_ruta_carpeta("", r, sizeof r));
  COMPROBAR(!scrolls_ruta_carpeta("../x", r, sizeof r));
  COMPROBAR(!scrolls_ruta_carpeta("abcdefghijklmnop", r, sizeof r));   // 16
  COMPROBAR(!scrolls_ruta("magic", "Tesoro", false, r, sizeof r));
  COMPROBAR(!scrolls_ruta("magic", "a/b", false, r, sizeof r));
  COMPROBAR(!scrolls_ruta("magic", nullptr, false, r, sizeof r));
  char corto[10];
  COMPROBAR(!scrolls_ruta("magic", "tesoro", false, corto, sizeof corto));
}

static void prueba_ficheros() {
  char id[SCROLL_ID_MAX + 1];
  COMPROBAR(scrolls_fichero("tesoro.bin", id) == FicheroScroll::Scroll && igual(id, "tesoro"));
  COMPROBAR(scrolls_fichero("pqrstuvwxyz0123.bin", id) == FicheroScroll::Scroll);
  COMPROBAR(scrolls_fichero("tesoro.tmp", id) == FicheroScroll::Temporal && igual(id, ""));
  COMPROBAR(scrolls_fichero(".tmp", id) == FicheroScroll::Temporal);
  COMPROBAR(scrolls_fichero(".bin", id) == FicheroScroll::Otro);
  COMPROBAR(scrolls_fichero("Tesoro.bin", id) == FicheroScroll::Otro && igual(id, ""));
  COMPROBAR(scrolls_fichero("pqrstuvwxyz01234.bin", id) == FicheroScroll::Otro);   // 16
  COMPROBAR(scrolls_fichero("tesoro.png", id) == FicheroScroll::Otro);
  COMPROBAR(scrolls_fichero("tesoro", id) == FicheroScroll::Otro);
  COMPROBAR(scrolls_fichero(nullptr, id) == FicheroScroll::Otro);
}

static CabeceraScroll cabecera(int alto, const char *nombre, uint32_t crc) {
  CabeceraScroll c;
  c.alto = (uint16_t)alto;
  c.orden = 3;
  std::snprintf(c.nombre, sizeof c.nombre, "%s", nombre);
  c.crc = crc;
  return c;
}

static void prueba_ficha() {
  uint8_t cab[SCROLL_CABECERA_TAM];
  scroll_cabecera_escribir(cabecera(240, "TESORO", 0x12345678), cab);
  FichaScroll f;
  scrolls_ficha("tesoro", cab, sizeof cab, 32 + 180, f);
  COMPROBAR(f.vale && igual(f.id, "tesoro") && f.bytes == 180 && f.fichero == 212);
  COMPROBAR(f.cab.alto == 240 && f.cab.orden == 3 && igual(f.cab.nombre, "TESORO"));
  COMPROBAR(f.cab.crc == 0x12345678);
  // Sin datos detrás: no vale.
  scrolls_ficha("tesoro", cab, sizeof cab, 32, f);
  COMPROBAR(!f.vale && f.bytes == 0 && f.fichero == 32);
  // Cortada (el fichero mide 20).
  scrolls_ficha("tesoro", cab, 20, 20, f);
  COMPROBAR(!f.vale && f.fichero == 20);
  COMPROBAR(f.campos == 0);
  // La versión 2 (0.83.0): cuántos campos, del primer byte de la META (tras u16 M).
  uint8_t dos[SCROLL_FICHA_LEER];
  std::memcpy(dos, cab, SCROLL_CABECERA_TAM);
  dos[4] = 2;
  dos[32] = 40;
  dos[33] = 0;
  dos[34] = 2;
  scrolls_ficha("campos", dos, sizeof dos, 32 + 500, f);
  COMPROBAR(f.vale && f.campos == 2 && f.bytes == 500 && f.cab.version == 2);
  // Sin esos bytes, o con 0 o 3 campos: no vale.
  scrolls_ficha("campos", dos, SCROLL_CABECERA_TAM, 32 + 500, f);
  COMPROBAR(!f.vale && f.campos == 0);
  dos[34] = 3;
  scrolls_ficha("campos", dos, sizeof dos, 32 + 500, f);
  COMPROBAR(!f.vale);
  dos[34] = 0;
  scrolls_ficha("campos", dos, sizeof dos, 32 + 500, f);
  COMPROBAR(!f.vale);
  // De otra versión: no vale (y no se borra: lo decide quien la lista).
  uint8_t otra[SCROLL_CABECERA_TAM];
  std::memcpy(otra, cab, sizeof otra);
  otra[4] = 3;
  scrolls_ficha("nuevo", otra, sizeof otra, 4096, f);
  COMPROBAR(!f.vale && igual(f.id, "nuevo") && f.fichero == 4096 && f.cab.alto == 0);
  // Sin ORSC.
  otra[0] = 'X';
  scrolls_ficha("roto", otra, sizeof otra, 100, f);
  COMPROBAR(!f.vale && f.fichero == 100);
  scrolls_ficha("roto", nullptr, 0, 0, f);
  COMPROBAR(!f.vale);
}

static void prueba_espacio() {
  const size_t total = 3538944, minimo = 2u * 99168u;
  // Un scroll de 1 byte ocupa un bloque.
  COMPROBAR(scrolls_cabe_en_flash(total, total - minimo - 4096, 33, minimo));
  COMPROBAR(!scrolls_cabe_en_flash(total, total - minimo - 4095, 33, minimo));
  // Uno de 4097 bytes, dos bloques.
  COMPROBAR(scrolls_cabe_en_flash(total, total - minimo - 8192, 4097, minimo));
  COMPROBAR(!scrolls_cabe_en_flash(total, total - minimo - 8191, 4097, minimo));
  COMPROBAR(!scrolls_cabe_en_flash(total, total + 1, 33, minimo));
  COMPROBAR(scrolls_cabe_en_flash(total, 0, SCROLL_CABECERA_TAM + SCROLL_DATOS_MAX, minimo));
}

static size_t s_leer_todo(EscritorScroll &w, std::vector<uint8_t> &out) {
  size_t trozos = 0;
  for (;;) {
    const char *d = nullptr;
    const size_t n = scrolls_escritor_trozo(&w, d);
    if (n == 0) break;
    out.insert(out.end(), d, d + n);
    trozos++;
    if (trozos > 4) break;
  }
  return trozos;
}

static void prueba_escritor() {
  // 240 filas en blanco: 180 bytes empaquetados.
  std::vector<uint8_t> img(240 * SCROLL_BYTES_FILA, 0);
  std::vector<uint8_t> datos(scroll_empaquetado_max(img.size()));
  datos.resize(scroll_empaquetar(img.data(), img.size(), datos.data(), datos.size()));
  COMPROBAR(datos.size() == 180);
  EscritorScroll w;
  scrolls_escritor(w, cabecera(240, "EN BLANCO", 0xcdb184b7), datos.data(), datos.size());
  std::vector<uint8_t> fichero;
  COMPROBAR(s_leer_todo(w, fichero) == 2);
  COMPROBAR(fichero.size() == SCROLL_CABECERA_TAM + 180);
  const char *d = nullptr;
  COMPROBAR(scrolls_escritor_trozo(&w, d) == 0);   // y sigue acabado
  FichaScroll f;
  scrolls_ficha("blanco", fichero.data(), fichero.size(), (uint32_t)fichero.size(), f);
  COMPROBAR(f.vale && f.bytes == 180 && f.cab.alto == 240 && igual(f.cab.nombre, "EN BLANCO"));
  COMPROBAR(f.cab.crc == 0xcdb184b7);
  COMPROBAR(scroll_datos_validos(fichero.data() + SCROLL_CABECERA_TAM, f.bytes, f.cab.alto));
  // Sin datos: solo la cabecera.
  scrolls_escritor(w, cabecera(1, "X", 0), nullptr, 0);
  fichero.clear();
  COMPROBAR(s_leer_todo(w, fichero) == 1 && fichero.size() == SCROLL_CABECERA_TAM);
}

int main() {
  prueba_rutas();
  prueba_ficheros();
  prueba_ficha();
  prueba_espacio();
  prueba_escritor();
  return comprobar_resumen("prueba_carpeta_scrolls");
}
