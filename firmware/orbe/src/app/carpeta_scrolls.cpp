#include "carpeta_scrolls.h"

#include <stdio.h>
#include <string.h>

static_assert(sizeof(CARPETA_SCROLLS) - 1 == 8, "/scrolls: 8 bytes en SCROLLS_RUTA_TAM");
static_assert(SCROLLS_RUTA_TAM == 45, "/scrolls/<15>/<15>.tmp y su cero");

bool scrolls_ruta_carpeta(const char *juego, char *buf, size_t tam) {
  // El id de un juego sigue la misma regla que el de un scroll (^[a-z0-9_]{1,15}$).
  if (!scroll_id_valido(juego)) return false;
  const int n = snprintf(buf, tam, "%s/%s", CARPETA_SCROLLS, juego);
  return n > 0 && (size_t)n < tam;
}

bool scrolls_ruta(const char *juego, const char *id, bool temporal, char *buf, size_t tam) {
  if (!scroll_id_valido(juego) || !scroll_id_valido(id)) return false;
  const int n = snprintf(buf, tam, "%s/%s/%s%s", CARPETA_SCROLLS, juego, id,
                         temporal ? ".tmp" : ".bin");
  return n > 0 && (size_t)n < tam;
}

static bool s_acaba(const char *s, size_t n, const char *fin) {
  const size_t k = strlen(fin);
  return n >= k && strcmp(s + n - k, fin) == 0;
}

FicheroScroll scrolls_fichero(const char *nombre, char (&id)[SCROLL_ID_MAX + 1]) {
  id[0] = '\0';
  if (nombre == nullptr) return FicheroScroll::Otro;
  const size_t n = strlen(nombre);
  if (s_acaba(nombre, n, ".tmp")) return FicheroScroll::Temporal;
  if (!s_acaba(nombre, n, ".bin")) return FicheroScroll::Otro;
  const size_t largo = n - 4;
  if (largo == 0 || largo > (size_t)SCROLL_ID_MAX) return FicheroScroll::Otro;
  memcpy(id, nombre, largo);
  id[largo] = '\0';
  if (!scroll_id_valido(id)) {
    id[0] = '\0';
    return FicheroScroll::Otro;
  }
  return FicheroScroll::Scroll;
}

void scrolls_ficha(const char *id, const uint8_t *cab, size_t n, uint32_t fichero, FichaScroll &f) {
  f = FichaScroll{};
  snprintf(f.id, sizeof f.id, "%s", id != nullptr ? id : "");
  f.fichero = fichero;
  if (cab != nullptr && fichero > (uint32_t)SCROLL_CABECERA_TAM &&
      scroll_cabecera_leer(cab, n, f.cab) == LecturaCabecera::Bien) {
    f.vale = true;
    f.bytes = fichero - SCROLL_CABECERA_TAM;
    // La versión 2: tras la cabecera, u16 M y el primer byte de la META, cuántos campos. Sin
    // ellos (corto) no vale.
    if (f.cab.version == SCROLL_VERSION_CAMPOS) {
      if (n < (size_t)SCROLL_FICHA_LEER || cab[SCROLL_CABECERA_TAM + 2] < 1 ||
          cab[SCROLL_CABECERA_TAM + 2] > SCROLL_CAMPOS_MAX) {
        f.vale = false;
        f.bytes = 0;
        f.cab = CabeceraScroll{};
        return;
      }
      f.campos = cab[SCROLL_CABECERA_TAM + 2];
    }
  } else {
    f.cab = CabeceraScroll{};
  }
}

bool scrolls_cabe_en_flash(size_t total, size_t usados, uint32_t fichero, size_t minimo) {
  if (usados > total) return false;
  return total - usados >= (size_t)scroll_ocupa(fichero) + minimo;
}

void scrolls_escritor(EscritorScroll &w, const CabeceraScroll &c, const uint8_t *datos, size_t n) {
  w = EscritorScroll{};
  scroll_cabecera_escribir(c, w.cab);
  w.datos = datos;
  w.n = n;
}

size_t scrolls_escritor_trozo(void *ctx, const char *&datos) {
  EscritorScroll &w = *static_cast<EscritorScroll *>(ctx);
  switch (w.paso) {
    case 0:
      w.paso = 1;
      datos = reinterpret_cast<const char *>(w.cab);
      return sizeof w.cab;
    case 1:
      w.paso = 2;
      if (w.n > 0 && w.datos != nullptr) {
        datos = reinterpret_cast<const char *>(w.datos);
        return w.n;
      }
      return 0;
    default:
      return 0;
  }
}
