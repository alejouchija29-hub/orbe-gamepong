// escribir_nombre.h — La recreativa (paso 62): escribir el nombre de un jugador con la rueda,
// casilla a casilla, como en las máquinas de los salones. NOMBRE_LETRAS_MAX (7) casillas, cada
// una con una letra de "A-Z 0-9 espacio" (37, ESCRIBIR_LETRAS); detrás de la última, OK.
// Girar cambia la letra de la casilla activa (da la vuelta: la tercera vuelta de Orbe con la
// paleta de COLOR y la marca del menú radial) y se salta la que haría que el nombre no cupiese
// en NOMBRE_ANCHO_MAX px de la Montserrat 14 (decisión D2, como config_color_sumar se salta
// los colores ocupados). Tocar pasa a la siguiente (tras la 7.ª, a OK); mantener vuelve a la
// anterior sin borrar su letra. Qué hace el gestor con OK lo dice ui/gestor_pantallas.
// El ancho se mide con una función que se le pasa (AnchoTexto): en la placa, la Montserrat
// real (texto_a8_avance, como el centro del menú radial); en el PC, pruebas/medida_fuente.
// No depende de nada: se prueba en el PC (pruebas/prueba_escribir_nombre.cpp).

#pragma once

#include "../app/config_partida.h"
#include "../app/nombres.h"
#include "ancho_texto.h"   // AnchoTexto (sin él, nullptr: todo cabe)

// Las letras de la rueda, en su orden: A..Z, 0..9 y el espacio (37). Una casilla vacía es un
// espacio: desde ella, +1 va a la A y −1 al 9.
constexpr int ESCRIBIR_LETRAS = 37;
char escribir_letra(int i);       // i fuera de rango se acota a la vuelta
int escribir_indice(char c);      // el índice de c (-1 si no está)

// La casilla que es OK (la que va detrás de la última letra).
constexpr int ESCRIBIR_OK = NOMBRE_LETRAS_MAX;

class EscribirNombre {
public:
  // Empieza con las casillas de nombre (o vacías: espacios), en la primera.
  void empezar(const char *nombre = nullptr);

  // Cambia la letra de la casilla activa con pasos de la rueda (+ = siguiente), dando la
  // vuelta y saltándose las que no caben (el nombre recortado, en NOMBRE_ANCHO_MAX px de la
  // 14 con ancho). Cambio si cambia; SinCambio con 0 pasos, en OK o si no cabe ninguna otra.
  ResultadoAjuste girar(int pasos, AnchoTexto ancho);
  // Tocar: a la siguiente casilla (tras la última, a OK). false si ya estaba en OK.
  bool avanzar();
  // Mantener: a la anterior, sin borrar su letra. false si ya estaba en la primera.
  bool retroceder();

  int activa() const { return activa_; }   // 0..NOMBRE_LETRAS_MAX - 1, o ESCRIBIR_OK
  bool en_ok() const { return activa_ == ESCRIBIR_OK; }
  // Las casillas tal cual (con espacios donde no hay letra), NOMBRE_LETRAS_MAX caracteres.
  const char *casillas() const { return casillas_; }
  // El nombre que dicen: recortado (nombre_recortar). "" si no hay ninguna letra.
  void nombre(char (&salida)[NOMBRE_TAM]) const;

  // true si nombre (recortado) cabe en NOMBRE_ANCHO_MAX px de la 14 con ancho (sin ancho, sí).
  static bool cabe(const char *nombre, AnchoTexto ancho);

private:
  char casillas_[NOMBRE_TAM] = "       ";
  int activa_ = 0;
};
