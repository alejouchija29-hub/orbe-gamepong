// scrolls_campos.h — Los campos de un scroll en la placa (0.83.0): la META de un scroll de la
// versión 2 (app/scrolls), sus valores, cómo se escriben, el sorteo de cada copia y cómo se ven en
// la pantalla. La placa escribe ella misma los valores en el papel al imprimir: la web le manda la
// imagen base (el scroll sin las líneas que nombran un campo) y, de cada una de esas líneas, dónde
// va, en qué letra y su texto con {1} y {2}; ui/linea_impresa las pinta con las fuentes de imprimir.
//
// Los datos de un scroll con campos (lo que miden size y crc en scrolls.send):
//   u16 M | META (M bytes) | la imagen base, empaquetada como en la versión 1
// La META, little-endian:
//   u8 n_campos (1..SCROLL_CAMPOS_MAX)
//   por campo: u8 id (1 o 2, sin repetir), u8 tipo (0 número, 1 lista), u8 flags (bit 0 al azar,
//     bit 1 con signo; los demás, 0), u8 L + el nombre (UTF-8, 0..SCROLL_CAMPO_NOMBRE_MAX letras)
//     número: i32 mínimo, i32 máximo, i32 paso (1 o más), i32 empieza en (|v| ≤ SCROLL_NUMERO_MAX;
//       máximo ≥ mínimo; empieza en, uno de los valores)
//     lista: u8 n (1..SCROLL_OPCIONES_MAX), u8 empieza en (< n), por opción u8 L + UTF-8 (1..
//       SCROLL_OPCION_MAX letras)
//   u8 n_lineas (1..SCROLL_LINEAS_MAX)
//   por línea: u16 cx (el centro x de su caja, 0..384), u16 y_base (la fila de su línea base, dentro
//     de la imagen), u8 talla (20, 28, 40 o 60), u8 negrita (0 Medium, 1 SemiBold), u8 L + el texto
//     (UTF-8, 1..SCROLL_LINEA_MAX bytes, con {1}/{2}: al menos uno de un campo que existe; uno que
//     no existe sale tal cual, como en el editor)
// Las letras (nombres, opciones y líneas): las del recorte de la web (campo_letra_imprimible()),
// todas en las fuentes de imprimir (lo mide pruebas/prueba_fuentes_impresion).
//
// Un valor es un entero: en un número, el número; en una lista, el índice de la opción. Se escribe
// como formato() del editor: un número con «+» delante si lleva signo (+0, +2) y «−» (U+2212) si es
// negativo; una opción, tal cual.
// Sin Arduino: se prueba en el PC (pruebas/prueba_scrolls_campos). Lo porta la web
// (papel_campos.js del editor de scrolls y la placa simulada).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "aleatorio.h"
#include "scrolls.h"

// Bytes de los textos con su '\0' (una letra del recorte ocupa hasta 3 bytes en UTF-8).
constexpr size_t SCROLL_CAMPO_NOMBRE_TAM = SCROLL_CAMPO_NOMBRE_MAX * 3 + 1;
constexpr size_t SCROLL_OPCION_TAM = SCROLL_OPCION_MAX * 3 + 1;
constexpr size_t SCROLL_LINEA_TAM = SCROLL_LINEA_MAX + 1;
// Lo más que mide una línea con sus valores puestos (lo comprueba la META).
constexpr size_t SCROLL_LINEA_RESUELTA_TAM = 512;
// Un valor escrito: «−99999» (8 bytes) o una opción.
constexpr size_t SCROLL_VALOR_TAM = SCROLL_OPCION_TAM;
constexpr int SCROLL_TALLAS[] = {20, 28, 40, 60};

enum class TipoCampo : uint8_t { Numero = 0, Lista = 1 };

struct CampoScroll {
  uint8_t id = 0;   // 1 o 2: el {n} que lo nombra
  TipoCampo tipo = TipoCampo::Numero;
  bool azar = false;    // cada copia sortea el suyo (sin página en la placa)
  bool signo = false;   // número: «+» delante de los positivos y el 0
  char nombre[SCROLL_CAMPO_NOMBRE_TAM] = "";
  // En una lista: mínimo 0, máximo n − 1, paso 1 y empieza en, el índice.
  int32_t minimo = 0, maximo = 0, paso = 1, inicio = 0;
  uint8_t n_opciones = 0;
  char opciones[SCROLL_OPCIONES_MAX][SCROLL_OPCION_TAM] = {};
};

struct CamposScroll {
  uint8_t n = 0;
  CampoScroll c[SCROLL_CAMPOS_MAX];
};

struct LineaCampo {
  uint16_t cx = 0, y_base = 0;
  uint8_t talla = 20;
  bool negrita = false;
  char texto[SCROLL_LINEA_TAM] = "";
};

struct MetaScroll {
  CamposScroll campos;
  uint8_t n_lineas = 0;
  LineaCampo lineas[SCROLL_LINEAS_MAX];
};

// Si una letra (código Unicode) se puede imprimir: el recorte de la web (U+0020–007E,
// U+00A0–00FF salvo el guion suave U+00AD, que la SemiBold no trae y el navegador no pinta, y
// U+2013, 2014, 2018, 2019, 201C, 201D, 2026, 2192 y 2212).
bool campo_letra_imprimible(uint32_t letra);

// La siguiente letra de un UTF-8 (avanza p); 0 al final y false si no vale (cortado, largo de
// más, sobrante o fuera de Unicode).
bool campo_utf8_siguiente(const char *&p, uint32_t &letra);

// Lee y comprueba la META de m bytes para una imagen de alto filas; con out, la deja ahí (es grande:
// en la placa, en la PSRAM). Sin out solo comprueba (no usa la pila para nada grande).
bool campos_meta_leer(const uint8_t *meta, size_t m, int alto, MetaScroll *out);

// Si los datos de un scroll de la versión 2 valen: M, la META (con campos campos; 0: los que diga)
// y la imagen base de alto filas.
bool campos_datos_validos(const uint8_t *datos, size_t n, int alto, int campos);

// Cuántos valores puede tomar y el i-ésimo (de 0).
uint32_t campo_n_valores(const CampoScroll &c);
int32_t campo_valor(const CampoScroll &c, uint32_t i);
// El valor posible más cercano a v (dentro de [mínimo, máximo] y en un paso).
int32_t campo_acotar(const CampoScroll &c, int32_t v);
// v movido pasos valores (+ = más), con tope: tope es true si choca con un extremo.
int32_t campo_mover(const CampoScroll &c, int32_t v, int pasos, bool &tope);

// El valor v escrito como en el papel (UTF-8, con su '\0'); "" si no cabe.
void campo_formato(const CampoScroll &c, int32_t v, char (&out)[SCROLL_VALOR_TAM]);

// La línea con cada {n} de un campo de cs sustituido por su valor (valores[i] es el de cs.c[i]).
// false si no cabe en out.
bool campos_resolver(const char *linea, const CamposScroll &cs, const int32_t *valores, char *out,
                     size_t cap);

// Los valores de una copia: los de los campos al azar, sorteados con f (uniforme entre sus
// valores); los demás, los elegidos.
void campos_valores_copia(const CamposScroll &cs, const int32_t *elegidos, FuenteAleatoria f,
                          int32_t *out);

// Un texto (UTF-8 del recorte) para la pantalla en la fuente de la talla dada (20, 24, 32 o 40):
// en mayúsculas, con Á É Í Ó Ú Ü Ñ ¡ ¿; lo demás, a ASCII (À→A, Ç→C, ß→SS, las comillas y las
// rayas a las de ASCII, «…» a «...», «→» a «>»); «−» y «·» se quedan en la 20 y la 24 y pasan a
// «-» en la 32 y la 40. Lo que no cabe en cap se corta (sin partir una letra).
void campo_rotulo_pantalla(const char *utf8, int talla, char *out, size_t cap);
