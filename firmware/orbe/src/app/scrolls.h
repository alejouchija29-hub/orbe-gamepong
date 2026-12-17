// scrolls.h — Los scrolls (Scrolls, fase 3; 0.78.0): imágenes de 1 bit de un juego que la placa
// guarda para imprimirlas en la impresora térmica (app/impresora). Aquí, lo que no toca la flash:
// los topes, qué id y qué nombre valen, la compresión de la imagen (PackBits), el base64 en que
// llega por el protocolo (scrolls.chunk), la cabecera de 32 bytes del fichero que guarda la placa,
// qué hacer con uno que llega (nuevo, sustituye, igual o lleno), lo que ocupa en bloques y el orden
// de la lista. Guardar, leer y borrar los ficheros es de hw/almacen_juegos y del .ino.
//
// La imagen: 384 puntos de ancho (48 bytes por fila, como la manda app/impresora: el bit 0 de cada
// byte es el punto de la izquierda y 1 = negro), de 1 a SCROLL_ALTO_MAX filas, todas seguidas y
// comprimidas con PackBits (el RLE de bytes de TIFF): un byte de control c; 0..127, copiar los c + 1
// bytes que siguen; 0x81..0xFF (−127..−1), repetir el byte que sigue 1 − c veces (2 a 128); 0x80 no
// vale. En el peor caso ocupa 1 byte más por cada 128 (SCROLL_DATOS_MAX). Una imagen vale si se
// descomprime en exactamente alto × 48 bytes usando toda la entrada.
//
// El fichero (/scrolls/<juego>/<id>.bin): la cabecera de 32 bytes, little-endian, y detrás los
// datos comprimidos. `ORSC` (4), versión (1), compresión (1 = PackBits), ancho (2), alto (2), orden
// (1), bytes del nombre (1), el nombre con ceros detrás (16) y el CRC32 de los datos (4). Una
// versión desconocida no se borra nunca: sale en scrolls.list con valid: false.
//
// La versión 2 (0.83.0, un scroll con campos): la misma cabecera y, de datos, u16 M, la META (M
// bytes: los campos y las líneas que los nombran) y la imagen base empaquetada, sin esas líneas.
// La META, cómo se lee y cómo se pinta al imprimir, en app/scrolls_campos.
//
// La web lee los topes de aquí (firmware.json, regex `constexpr … NOMBRE = N;`): no cambiar su
// forma. Los vectores de pruebas/prueba_scrolls.cpp son los mismos que los de la web.
// Sin Arduino: se prueba en el PC (pruebas/prueba_scrolls).

#pragma once

#include <stddef.h>
#include <stdint.h>

// --- Los topes ---------------------------------------------------------------------------

constexpr int SCROLL_ANCHO = 384;               // puntos por fila (IMPRESORA_ANCHO)
constexpr int SCROLL_BYTES_FILA = 48;           // SCROLL_ANCHO / 8
constexpr int SCROLL_ALTO_MAX = 800;            // filas: 100 mm a 8 puntos por mm
constexpr int SCROLL_DATOS_MAX = 38700;         // comprimidos, el peor caso de 800 filas: 38400 + 300
constexpr int SCROLLS_MAX = 16;                 // por juego
constexpr int SCROLLS_JUEGO_BYTES_MAX = 98304;  // por juego, en bloques de la flash (24 de 4 KB)
constexpr int SCROLL_ID_MAX = 15;               // [a-z0-9_], como el id de un juego
constexpr int SCROLL_NOMBRE_MAX = 16;           // bytes de ASCII 0x20–0x5F
constexpr int SCROLL_CABECERA_TAM = 32;
constexpr int SCROLL_BLOQUE = 4096;             // el bloque de LittleFS
constexpr int SCROLL_VERSION = 1;               // de la cabecera
constexpr int SCROLL_VERSION_CAMPOS = 2;        // la de un scroll con campos (0.83.0)
constexpr int SCROLL_CAMPOS_MAX = 2;            // campos por scroll ({1} y {2})
constexpr int SCROLL_OPCIONES_MAX = 20;         // opciones de un campo de lista
constexpr int SCROLL_OPCION_MAX = 24;           // letras de una opción
constexpr int SCROLL_CAMPO_NOMBRE_MAX = 16;     // letras del nombre de un campo
constexpr int SCROLL_NUMERO_MAX = 99999;        // |mínimo|, |máximo|, paso y |empieza en|
constexpr int SCROLL_LINEAS_MAX = 16;           // líneas con campo de un scroll
constexpr int SCROLL_LINEA_MAX = 255;           // bytes del texto de una línea (con sus {n})
constexpr int SCROLL_META_MAX = 8192;           // bytes de la META
constexpr int SCROLL_V2_DATOS_MAX = 2 + SCROLL_META_MAX + SCROLL_DATOS_MAX;
// Los bytes del principio de un fichero que lee la ficha de scrolls.list: la cabecera y, en la
// versión 2, M y cuántos campos.
constexpr int SCROLL_FICHA_LEER = SCROLL_CABECERA_TAM + 3;
constexpr int SCROLL_COMPRESION_PACKBITS = 1;

// Lo que da scroll_desempaquetar() y scroll_medir() si los datos no valen.
constexpr size_t SCROLL_NO_VALE = (size_t)-1;

// --- Id y nombre -------------------------------------------------------------------------

// 1 a SCROLL_ID_MAX caracteres de a-z, 0-9 y _.
bool scroll_id_valido(const char *id);
// 1 a SCROLL_NOMBRE_MAX bytes de 0x20 a 0x5F (mayúsculas sin tildes, como el nombre de un juego).
bool scroll_nombre_valido(const char *nombre);

// --- PackBits ----------------------------------------------------------------------------

// Lo que mide en el peor caso lo empaquetado de n bytes: n + ⌈n / 128⌉.
size_t scroll_empaquetado_max(size_t n);

// Empaqueta n bytes en out (de cap bytes): cuántos escribe, o 0 si no caben (o n es 0). Siempre
// igual que la web: una racha de 3 o más bytes iguales (hasta 128) es una repetición; lo demás va
// en literales de hasta 128.
size_t scroll_empaquetar(const uint8_t *in, size_t n, uint8_t *out, size_t cap);

// Desempaqueta n bytes en out (de cap bytes): cuántos escribe, o SCROLL_NO_VALE si los datos
// están cortados, llevan un 0x80 o no caben en cap. out puede ser nullptr para solo medir.
size_t scroll_desempaquetar(const uint8_t *in, size_t n, uint8_t *out, size_t cap);

// Cuántos bytes da al desempaquetar (sin escribirlos), o SCROLL_NO_VALE.
inline size_t scroll_medir(const uint8_t *in, size_t n) {
  return scroll_desempaquetar(in, n, nullptr, (size_t)-1);
}

// Si n bytes empaquetados son una imagen de alto filas (exactamente alto × 48 bytes).
bool scroll_datos_validos(const uint8_t *in, size_t n, int alto);

// Los datos de un scroll de la versión dada partidos en META e imagen: en la 1, sin META (m = 0) y
// la imagen, todo; en la 2, lo que dice su u16 M. false si no caben (M de más o sin imagen).
bool scroll_partes(const uint8_t *datos, size_t n, int version, const uint8_t *&meta, size_t &m,
                   const uint8_t *&imagen, size_t &ni);

// --- Base64 (el "data" de scrolls.chunk) -------------------------------------------------

// El alfabeto estándar, con '=' de relleno: lo que mide el texto de n bytes.
inline size_t base64_largo(size_t n) { return (n + 2) / 3 * 4; }

// Escribe el base64 de n bytes en out (con su '\0'; cap ≥ base64_largo(n) + 1): cuántos
// caracteres escribe, o 0 si no cabe.
size_t base64_codificar(const uint8_t *in, size_t n, char *out, size_t cap);

// Lee n caracteres de base64 en out (de cap bytes): cuántos bytes escribe, o SCROLL_NO_VALE si
// el largo no es múltiplo de 4, hay un carácter que no es del alfabeto, el '=' no está solo al
// final (uno o dos) o no cabe. out puede ser el mismo búfer que in (escribe por detrás de lo que
// lee).
size_t base64_decodificar(const char *in, size_t n, uint8_t *out, size_t cap);

// --- La cabecera -------------------------------------------------------------------------

struct CabeceraScroll {
  uint8_t version = SCROLL_VERSION;   // 1, o 2 con campos
  uint8_t compresion = SCROLL_COMPRESION_PACKBITS;
  uint16_t ancho = SCROLL_ANCHO;
  uint16_t alto = 0;
  uint8_t orden = 0;
  char nombre[SCROLL_NOMBRE_MAX + 1] = {};
  uint32_t crc = 0;   // CRC32 (app/crc32) de los datos empaquetados
};

// Los 32 bytes de c en out.
void scroll_cabecera_escribir(const CabeceraScroll &c, uint8_t (&out)[SCROLL_CABECERA_TAM]);

enum class LecturaCabecera : uint8_t {
  Bien,         // versión 1 o 2 y todo en su sitio
  Desconocida,  // empieza por ORSC, pero con otra versión: no se entiende ni se borra
  Rota,         // corta, sin ORSC o con algo fuera de sitio (compresión, ancho, alto, nombre)
};

// Lee la cabecera de los n primeros bytes de un fichero.
LecturaCabecera scroll_cabecera_leer(const uint8_t *d, size_t n, CabeceraScroll &c);

// --- Lo que tiene un juego ---------------------------------------------------------------

// Un scroll guardado, como lo lista scrolls.list.
struct FichaScroll {
  char id[SCROLL_ID_MAX + 1] = {};
  bool vale = false;      // la cabecera se ha leído (Bien); si no, solo valen id y fichero
  CabeceraScroll cab;
  uint32_t bytes = 0;     // los datos empaquetados (el "size": fichero − 32)
  uint8_t campos = 0;     // versión 2: cuántos campos (el "fields" de scrolls.list); 1, 0
  uint32_t fichero = 0;   // lo que mide el fichero entero
};

struct ListaScrolls {
  FichaScroll s[SCROLLS_MAX];
  int n = 0;
};

// Lo que ocupa en la flash un fichero de esos bytes: en bloques enteros de SCROLL_BLOQUE (uno, al
// menos).
uint32_t scroll_ocupa(uint32_t fichero);

// Lo que ocupan todos los de la lista.
uint32_t scrolls_ocupan(const ListaScrolls &l);

// El índice del id en la lista, o -1.
int scrolls_buscar(const ListaScrolls &l, const char *id);

// Ordena la lista: por orden, y si empatan, por id. Los que no valen, al final (por id).
void scrolls_ordenar(ListaScrolls &l);

enum class DecisionScroll : uint8_t {
  Nuevo,      // no hay uno con ese id y cabe
  Sustituye,  // hay uno con ese id y el nuevo cabe en su lugar
  Igual,      // hay uno con ese id, la misma cabecera y los mismos bytes: no se escribe
  Lleno,      // no cabe: el 17.º, o pasaría de SCROLLS_JUEGO_BYTES_MAX
};

// Qué hacer con el scroll id de cabecera c y bytes datos empaquetados que llega al juego de l.
DecisionScroll scroll_decidir(const ListaScrolls &l, const char *id, const CabeceraScroll &c,
                              uint32_t bytes);
