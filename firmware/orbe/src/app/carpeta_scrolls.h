// carpeta_scrolls.h — Dónde y cómo guarda la placa los scrolls (Scrolls, fase 3; 0.78.0): las rutas
// /scrolls/<juego>/<id>.bin (y su temporal .tmp), qué fichero de la carpeta es un scroll, la ficha de
// scrolls.list a partir de los primeros bytes de un fichero, si queda sitio en la flash para
// escribir uno y lo que se escribe (la cabecera y los datos, a trozos). Lo que no es de la placa
// (los topes, PackBits, la cabecera, la decisión) está en app/scrolls, que también porta la web;
// esto solo lo usa el .ino (PlacaOrbe), que toca la flash con hw/almacen_juegos.
// Sin Arduino: se prueba en el PC (pruebas/prueba_carpeta_scrolls).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "scrolls.h"

// La carpeta de todos (ALMACEN_SCROLLS_CARPETA de hw/almacen_juegos, copiada: app/ no lo incluye;
// prueba_carpeta_scrolls compara las dos).
#define CARPETA_SCROLLS "/scrolls"

// Bytes de la ruta más larga, "/scrolls/<15>/<15>.tmp", con su '\0' (LittleFS le añade delante la
// raíz, /littlefs: 53 de 64).
constexpr size_t SCROLLS_RUTA_TAM = 8 + 1 + 15 + 1 + SCROLL_ID_MAX + 4 + 1;

// La carpeta de un juego: "/scrolls/<juego>". false si el id no es de un juego (vacío, largo o con
// algo fuera de [a-z0-9_]) o no cabe en tam.
bool scrolls_ruta_carpeta(const char *juego, char *buf, size_t tam);

// El fichero de un scroll: "/scrolls/<juego>/<id>.bin" (o ".tmp" si temporal). false si el juego o
// el id no valen o no cabe.
bool scrolls_ruta(const char *juego, const char *id, bool temporal, char *buf, size_t tam);

// Qué es un fichero de la carpeta de un juego, por su nombre.
enum class FicheroScroll : uint8_t {
  Scroll,     // "<id>.bin" con un id que vale: id lo lleva
  Temporal,   // "….tmp": lo que quedó de una escritura cortada (se borra al arrancar)
  Otro,       // nada que la placa haya escrito: se deja
};
FicheroScroll scrolls_fichero(const char *nombre, char (&id)[SCROLL_ID_MAX + 1]);

// La ficha de scrolls.list del scroll id con los n primeros bytes de su fichero (cab) y lo que mide
// el fichero entero. Vale si la cabecera es Bien y detrás hay al menos un byte de datos; si no,
// sale con vale a false (en scrolls.list, valid: false, y se puede borrar). En uno de la versión 2
// (0.83.0, con campos) hacen falta SCROLL_FICHA_LEER bytes: tras la cabecera, u16 M y el número de
// campos (campos, 1 o 2; si no, no vale).
void scrolls_ficha(const char *id, const uint8_t *cab, size_t n, uint32_t fichero, FichaScroll &f);

// Si caben en la flash (total y usados, los de juegos_fs_info) los bytes de un fichero nuevo y aún
// quedan minimo libres (REGISTRO_ESPACIO_MIN: lo que el historial necesita para no borrar
// partidas). Al sustituir uno, el temporal se escribe entero antes de soltar el viejo, así que
// cuenta igual que uno nuevo.
bool scrolls_cabe_en_flash(size_t total, size_t usados, uint32_t fichero, size_t minimo);

// Lo que escribe un scroll a trozos (TrozoFs de hw/almacen_juegos): primero la cabecera, luego los
// datos empaquetados, sin copiarlos.
struct EscritorScroll {
  uint8_t cab[SCROLL_CABECERA_TAM] = {};
  const uint8_t *datos = nullptr;
  size_t n = 0;
  int paso = 0;   // 0: la cabecera; 1: los datos; 2: ya está
};

// Prepara w para escribir la cabecera c (con su CRC ya puesto) y los n datos.
void scrolls_escritor(EscritorScroll &w, const CabeceraScroll &c, const uint8_t *datos, size_t n);

// El siguiente trozo de w: deja en datos dónde está y devuelve sus bytes (0: ya no hay más).
size_t scrolls_escritor_trozo(void *w, const char *&datos);
