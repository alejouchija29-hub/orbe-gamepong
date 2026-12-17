// almacen_juegos.cpp — LittleFS en la partición de los juegos.

#include "almacen_juegos.h"

#include <Arduino.h>
#include <LittleFS.h>

// Ficheros abiertos a la vez. LittleFS del core 3.3.12 no lo usa (LittleFSFS::begin()
// lo ignora), pero se pide poco por si una versión futura sí: los juegos se leen y se
// escriben de uno en uno.
static constexpr uint8_t S_FICHEROS_ABIERTOS = 2;

static bool s_montado = false;

static bool montar() {
  // false: sin formatear si falla; el formateo lo hace juegos_fs_iniciar(), para medirlo
  // aparte. Es lo mismo que hace LittleFS.begin(true, …) por dentro: montar, formatear
  // si no se ha podido y volver a montar.
  return LittleFS.begin(false, ALMACEN_JUEGOS_RAIZ, S_FICHEROS_ABIERTOS,
                        ALMACEN_JUEGOS_PARTICION);
}

InicioJuegosFs juegos_fs_iniciar() {
  InicioJuegosFs r;
  uint32_t t = millis();
  r.montado = montar();
  r.ms_montar = millis() - t;
  if (!r.montado) {
    // begin() ya ha apuntado la etiqueta de la partición: format() formatea esa.
    t = millis();
    r.formateado = LittleFS.format();
    r.ms_formatear = millis() - t;
    if (r.formateado) {
      t = millis();
      r.montado = montar();
      r.ms_montar += millis() - t;
    }
  }
  s_montado = r.montado;
  if (r.montado) {
    r.carpeta = LittleFS.exists(ALMACEN_JUEGOS_CARPETA) || LittleFS.mkdir(ALMACEN_JUEGOS_CARPETA);
    r.partidas =
        LittleFS.exists(ALMACEN_PARTIDAS_CARPETA) || LittleFS.mkdir(ALMACEN_PARTIDAS_CARPETA);
    r.scrolls = juegos_fs_crear_carpeta(ALMACEN_SCROLLS_CARPETA);
  }
  return r;
}

bool juegos_fs_info(InfoJuegosFs &info) {
  info = {};
  if (!s_montado) return false;
  info.total = LittleFS.totalBytes();
  info.usados = LittleFS.usedBytes();
  return true;
}

int juegos_fs_listar(char (*nombres)[ALMACEN_JUEGOS_NOMBRE_TAM], int max) {
  return juegos_fs_listar_en(ALMACEN_JUEGOS_CARPETA, nombres, max);
}

// Los nombres de lo que hay en ruta: los ficheros o (carpetas) las subcarpetas.
static int s_listar(const char *ruta, bool carpetas, char (*nombres)[ALMACEN_JUEGOS_NOMBRE_TAM],
                    int max) {
  if (!s_montado || ruta == nullptr) return -1;
  File carpeta = LittleFS.open(ruta);
  if (!carpeta || !carpeta.isDirectory()) return -1;
  int n = 0;
  for (File f = carpeta.openNextFile(); f && n < max; f = carpeta.openNextFile()) {
    // name(): el nombre sin la carpeta (path() es la ruta entera). Se copia antes de
    // cerrar: apunta dentro de f.
    const char *nombre = f.name();
    const size_t largo = nombre != nullptr ? strlen(nombre) : 0;
    if (f.isDirectory() == carpetas && largo > 0 && largo < ALMACEN_JUEGOS_NOMBRE_TAM) {
      memcpy(nombres[n], nombre, largo + 1);
      n++;
    }
    f.close();
  }
  carpeta.close();
  return n;
}

int juegos_fs_listar_en(const char *ruta, char (*nombres)[ALMACEN_JUEGOS_NOMBRE_TAM], int max) {
  return s_listar(ruta, false, nombres, max);
}

int juegos_fs_listar_carpetas_en(const char *ruta, char (*nombres)[ALMACEN_JUEGOS_NOMBRE_TAM],
                                 int max) {
  return s_listar(ruta, true, nombres, max);
}

bool juegos_fs_crear_carpeta(const char *ruta) {
  if (!s_montado || ruta == nullptr) return false;
  return LittleFS.exists(ruta) || LittleFS.mkdir(ruta);
}

bool juegos_fs_borrar_carpeta(const char *ruta) {
  if (!s_montado || ruta == nullptr) return false;
  if (!LittleFS.exists(ruta)) return true;
  // Primero se listan unos cuantos y luego se borran (nunca la carpeta abierta mientras se borra),
  // hasta que no quede ninguno. Con un tope de vueltas, por si uno no se deja borrar.
  constexpr int TANDA = 8;
  char nombres[TANDA][ALMACEN_JUEGOS_NOMBRE_TAM];
  for (int vuelta = 0; vuelta < 64; vuelta++) {
    const int n = juegos_fs_listar_en(ruta, nombres, TANDA);
    if (n <= 0) break;
    bool alguno = false;
    for (int i = 0; i < n; i++) {
      char fichero[96];
      if (snprintf(fichero, sizeof fichero, "%s/%s", ruta, nombres[i]) >= (int)sizeof fichero) continue;
      alguno = LittleFS.remove(fichero) || alguno;
    }
    if (!alguno) break;
  }
  LittleFS.rmdir(ruta);
  return !LittleFS.exists(ruta);
}

LecturaJuego juegos_fs_leer(const char *ruta, char *buf, size_t tam, size_t &bytes) {
  bytes = 0;
  if (!s_montado || buf == nullptr) return LecturaJuego::Fallo;
  File f = LittleFS.open(ruta, "r");
  if (!f || f.isDirectory()) return LecturaJuego::Fallo;
  bytes = f.size();
  if (bytes > tam) {
    f.close();
    return LecturaJuego::Grande;
  }
  const size_t leidos = f.read(reinterpret_cast<uint8_t *>(buf), bytes);
  f.close();
  return leidos == bytes ? LecturaJuego::Bien : LecturaJuego::Fallo;
}

bool juegos_fs_guardar(const char *ruta_tmp, const char *ruta, const void *datos,
                       size_t n) {
  if (!s_montado || datos == nullptr) return false;
  File f = LittleFS.open(ruta_tmp, "w");
  if (!f) return false;
  const size_t escritos = f.write(static_cast<const uint8_t *>(datos), n);
  // close() es lo que escribe de verdad lo que quede en la caché y los metadatos.
  f.close();
  if (escritos != n || !LittleFS.rename(ruta_tmp, ruta)) {
    LittleFS.remove(ruta_tmp);
    return false;
  }
  return true;
}

// Escribe en f los trozos de t; false si alguno no se escribe entero.
static bool s_escribir_trozos(File &f, TrozoFs t, void *ctx, size_t &bytes) {
  bytes = 0;
  for (;;) {
    const char *datos = nullptr;
    const size_t n = t(ctx, datos);
    if (n == 0) return true;
    if (datos == nullptr) return false;
    const size_t escritos = f.write(reinterpret_cast<const uint8_t *>(datos), n);
    bytes += escritos;
    if (escritos != n) return false;
  }
}

bool juegos_fs_guardar_por_partes(const char *ruta_tmp, const char *ruta, TrozoFs t, void *ctx,
                                  size_t &bytes) {
  bytes = 0;
  if (!s_montado || t == nullptr) return false;
  File f = LittleFS.open(ruta_tmp, "w");
  if (!f) return false;
  const bool ok = s_escribir_trozos(f, t, ctx, bytes);
  f.close();
  if (!ok || !LittleFS.rename(ruta_tmp, ruta)) {
    LittleFS.remove(ruta_tmp);
    return false;
  }
  return true;
}

bool juegos_fs_anadir_por_partes(const char *ruta, TrozoFs t, void *ctx, size_t &bytes) {
  bytes = 0;
  if (!s_montado || t == nullptr) return false;
  File f = LittleFS.open(ruta, "a");
  if (!f) return false;
  const bool ok = s_escribir_trozos(f, t, ctx, bytes);
  f.close();
  return ok;
}

LecturaJuego juegos_fs_leer_desde(const char *ruta, size_t offset, char *buf, size_t tam,
                                  size_t &leidos, size_t &total) {
  leidos = 0;
  total = 0;
  if (!s_montado || buf == nullptr) return LecturaJuego::Fallo;
  File f = LittleFS.open(ruta, "r");
  if (!f || f.isDirectory()) return LecturaJuego::Fallo;
  total = f.size();
  if (offset > total || !f.seek(offset)) {
    f.close();
    return offset == total ? LecturaJuego::Bien : LecturaJuego::Fallo;
  }
  const size_t quiero = total - offset < tam ? total - offset : tam;
  leidos = quiero > 0 ? f.read(reinterpret_cast<uint8_t *>(buf), quiero) : 0;
  f.close();
  return leidos == quiero ? LecturaJuego::Bien : LecturaJuego::Fallo;
}

bool juegos_fs_tam(const char *ruta, size_t &bytes) {
  bytes = 0;
  if (!s_montado || !LittleFS.exists(ruta)) return false;
  File f = LittleFS.open(ruta, "r");
  if (!f || f.isDirectory()) return false;
  bytes = f.size();
  f.close();
  return true;
}

bool juegos_fs_borrar(const char *ruta) {
  return s_montado && LittleFS.remove(ruta);
}

void juegos_fs_cerrar() {
  if (!s_montado) return;
  LittleFS.end();
  s_montado = false;
}
