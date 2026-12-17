// almacen_juegos.h — El sistema de ficheros de los juegos (paso 48): LittleFS en la
// partición "spiffs" de partitions.csv (3,375 MB), con los juegos en la carpeta /juegos.
// En C++ (almacen_juegos.cpp) porque usa LittleFS, la librería del core de Arduino. Es
// el único sitio que usa LittleFS: el resto del firmware solo verá bytes y nombres.
// La NVS (hw/almacen) es otra partición: montar, o formatear, aquí no la toca.
//
// LittleFS reparte el desgaste por toda la partición y aguanta un corte de luz a mitad
// de una escritura (el fichero queda como antes o como después, nunca a medias). La
// primera vez que arranca un firmware que la monta, la partición está sin formatear (o
// con lo que dejara otro programa): se formatea entera, una sola vez. Por eso se miden
// los milisegundos de montar y de formatear (paso 48.1), para saber cuánto tarda
// antes de depender de ello.
// Desde el paso 48.3 lista, lee, guarda y borra ficheros de la carpeta. Qué ficheros son
// juegos y cómo se llaman lo decide app/catalogo_juegos; aquí solo hay rutas y bytes.
// Guardar es atómico: se escribe en un temporal y se renombra encima del bueno (ver
// juegos_fs_guardar). Un corte a mitad deja el temporal, que se borra al arrancar.
// Desde la 0.78.0 (Scrolls), también carpetas: /scrolls con una por juego, que se crean, se
// listan y se borran enteras aquí (qué hay dentro lo dicen app/scrolls y el .ino).

#pragma once

#include <stddef.h>
#include <stdint.h>

// La etiqueta de la partición en partitions.csv y dónde se monta en el VFS de ESP-IDF.
#define ALMACEN_JUEGOS_PARTICION "spiffs"
#define ALMACEN_JUEGOS_RAIZ "/littlefs"
// La carpeta de los juegos, dentro del sistema de ficheros (las rutas de LittleFS van
// sin ALMACEN_JUEGOS_RAIZ).
#define ALMACEN_JUEGOS_CARPETA "/juegos"
// La de los historiales de las partidas (paso 60): un fichero por partida, de JSON por líneas
// (app/historial; los nombres, app/registro_partidas). Aquí solo se escriben, se añaden, se
// leen y se borran bytes.
#define ALMACEN_PARTIDAS_CARPETA "/partidas"
// La de los scrolls (Scrolls, fase 3; 0.78.0): una subcarpeta por juego, /scrolls/<juego>/, con un
// <id>.bin por scroll (la cabecera y la imagen, app/scrolls). La peor ruta, en el VFS
// "/littlefs/scrolls/<15>/<15>.tmp", mide 53 bytes (CONFIG_LITTLEFS_OBJ_NAME_LEN = 64).
#define ALMACEN_SCROLLS_CARPETA "/scrolls"

// Lo que ha pasado al montar.
struct InicioJuegosFs {
  bool montado = false;      // se puede leer y escribir
  bool formateado = false;   // no se podía montar y se ha formateado (la primera vez)
  bool carpeta = false;      // existe ALMACEN_JUEGOS_CARPETA (o se acaba de crear)
  bool partidas = false;     // y ALMACEN_PARTIDAS_CARPETA (paso 60)
  bool scrolls = false;      // y ALMACEN_SCROLLS_CARPETA (0.78.0)
  uint32_t ms_montar = 0;    // lo que han tardado los intentos de montar
  uint32_t ms_formatear = 0; // lo que ha tardado el formateo (0 si no lo ha habido)
};

// Monta LittleFS; si no se puede (partición sin formatear o dañada), la formatea y lo
// vuelve a intentar. Después crea la carpeta de los juegos si falta. Una vez, en
// setup(): bloquea mientras formatea.
InicioJuegosFs juegos_fs_iniciar();

// Bytes de la partición: los que tiene LittleFS en total y los que están usados.
struct InfoJuegosFs {
  size_t total = 0;
  size_t usados = 0;
};

// false si no está montado (entonces info se queda a 0).
bool juegos_fs_info(InfoJuegosFs &info);

// Bytes del nombre de un fichero de la carpeta (sin la carpeta), con su '\0'. Uno más
// largo no es de ningún juego (app/catalogo_juegos): juegos_fs_listar() no lo da.
#define ALMACEN_JUEGOS_NOMBRE_TAM 32

// Los nombres de los ficheros de la carpeta (no las subcarpetas), en el orden en que los
// da LittleFS, hasta max. Devuelve cuántos ha escrito, o -1 si no está montado o no hay
// carpeta. Primero se listan y luego se abren: así nunca hay una carpeta y un fichero
// abiertos a la vez.
int juegos_fs_listar(char (*nombres)[ALMACEN_JUEGOS_NOMBRE_TAM], int max);
// Lo mismo en otra carpeta (paso 60: ALMACEN_PARTIDAS_CARPETA).
int juegos_fs_listar_en(const char *carpeta, char (*nombres)[ALMACEN_JUEGOS_NOMBRE_TAM], int max);
// Lo mismo, pero solo las subcarpetas (0.78.0: las de ALMACEN_SCROLLS_CARPETA, una por juego).
int juegos_fs_listar_carpetas_en(const char *carpeta, char (*nombres)[ALMACEN_JUEGOS_NOMBRE_TAM],
                                 int max);

// Crea la carpeta ruta si no existe (su madre tiene que existir). true si existe al acabar.
bool juegos_fs_crear_carpeta(const char *ruta);

// Borra la carpeta ruta con los ficheros que tenga (no entra en subcarpetas: si las hay, la
// carpeta se queda). true si al acabar no existe (también si no existía).
bool juegos_fs_borrar_carpeta(const char *ruta);

// Cómo ha ido leer un fichero.
enum class LecturaJuego : unsigned char {
  Bien,     // está entero en el búfer
  Fallo,    // no existe, no se puede abrir o se ha leído menos
  Grande,   // tiene más bytes que el búfer: no se lee
};

// Lee el fichero entero (ruta dentro del sistema de ficheros, "/juegos/…") en buf, de tam
// bytes, y deja en bytes lo que ocupa (también con Grande).
LecturaJuego juegos_fs_leer(const char *ruta, char *buf, size_t tam, size_t &bytes);

// Escribe los n bytes en ruta sin dejarla nunca a medias: primero en ruta_tmp (en la
// misma carpeta), la cierra y la renombra a ruta. rename() de LittleFS sustituye un
// fichero que ya exista en una sola escritura de los metadatos (lfs_rename): tras un
// corte se ve el viejo o el nuevo, nunca ninguno. Comprobado en el core 3.3.12:
// vfs_littlefs_rename() de esp_littlefs 1.22.3 solo mira que ninguno de los dos esté
// abierto y llama a lfs_rename(), sin borrar antes el destino (por eso se cierra el
// temporal antes de renombrar). false si algo falla (y el temporal se borra).
bool juegos_fs_guardar(const char *ruta_tmp, const char *ruta, const void *datos,
                       size_t n);

// Escribir por partes (paso 60): quien escribe da cada trozo con una función que deja en datos
// dónde está y devuelve cuántos bytes tiene (0: ya no hay más). Así un fichero de 90 KB se
// escribe sin tenerlo entero en la memoria.
using TrozoFs = size_t (*)(void *ctx, const char *&datos);

// Como juegos_fs_guardar(), con los trozos de f: el temporal entero y luego renombrar (nunca a
// medias). bytes: lo escrito. false si algo falla (y el temporal se borra).
bool juegos_fs_guardar_por_partes(const char *ruta_tmp, const char *ruta, TrozoFs f, void *ctx,
                                  size_t &bytes);

// Añade al final de ruta los trozos de f (lo crea si no existe). Un corte a mitad deja el
// fichero con lo de antes y parte de lo nuevo: quien lo lee se para en la primera línea
// cortada (app/historial). bytes: lo añadido. false si algo falla.
bool juegos_fs_anadir_por_partes(const char *ruta, TrozoFs f, void *ctx, size_t &bytes);

// Lee de ruta hasta tam bytes desde offset en buf: leidos, los leídos, y total, lo que mide el
// fichero. Bien también si offset es el final (0 leídos); Fallo si no existe o offset pasa del
// final.
LecturaJuego juegos_fs_leer_desde(const char *ruta, size_t offset, char *buf, size_t tam,
                                  size_t &leidos, size_t &total);

// Lo que mide ruta; false si no existe.
bool juegos_fs_tam(const char *ruta, size_t &bytes);

// Borra el fichero. false si no está montado o no se ha podido (p. ej. no existe).
bool juegos_fs_borrar(const char *ruta);

// Desmonta LittleFS (paso 48.6), justo antes de reiniciar la placa: así no queda nada a
// medias en la caché del sistema de ficheros. Lo guardado ya está en la flash (cada
// juegos_fs_guardar() cierra su fichero), pero desmontar no cuesta nada. Después, todo lo
// demás devuelve false hasta volver a llamar a juegos_fs_iniciar().
void juegos_fs_cerrar();
