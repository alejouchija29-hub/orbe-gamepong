// escribir_nombre.cpp — La recreativa (paso 62), sin LVGL.

#include "escribir_nombre.h"

static_assert(ESCRIBIR_LETRAS == 26 + 10 + 1, "A-Z, 0-9 y el espacio");

char escribir_letra(int i) {
  i %= ESCRIBIR_LETRAS;
  if (i < 0) i += ESCRIBIR_LETRAS;
  if (i < 26) return static_cast<char>('A' + i);
  if (i < 36) return static_cast<char>('0' + (i - 26));
  return ' ';
}

int escribir_indice(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= '0' && c <= '9') return 26 + (c - '0');
  if (c == ' ') return 36;
  return -1;
}

void EscribirNombre::empezar(const char *nombre) {
  for (int i = 0; i < NOMBRE_LETRAS_MAX; i++) casillas_[i] = ' ';
  casillas_[NOMBRE_LETRAS_MAX] = '\0';
  for (int i = 0; nombre != nullptr && nombre[i] != '\0' && i < NOMBRE_LETRAS_MAX; i++) {
    casillas_[i] = escribir_indice(nombre[i]) >= 0 ? nombre[i] : ' ';
  }
  activa_ = 0;
}

bool EscribirNombre::cabe(const char *nombre, AnchoTexto ancho) {
  if (ancho == nullptr) return true;
  char recortado[NOMBRE_TAM];
  nombre_recortar(nombre, recortado);
  return ancho(recortado, 14) <= NOMBRE_ANCHO_MAX;
}

ResultadoAjuste EscribirNombre::girar(int pasos, AnchoTexto ancho) {
  if (pasos == 0 || en_ok()) return ResultadoAjuste::SinCambio;
  const char antes = casillas_[activa_];
  int i = escribir_indice(antes);
  if (i < 0) i = ESCRIBIR_LETRAS - 1;
  const int sentido = pasos > 0 ? 1 : -1;
  int quedan = pasos > 0 ? pasos : -pasos;
  // Más de una vuelta entera no cambia nada: se reduce (y así el bucle es corto).
  quedan %= ESCRIBIR_LETRAS;
  if (quedan == 0) quedan = ESCRIBIR_LETRAS;
  // Cada paso, a la siguiente letra que quepa; si ninguna cabe, se queda donde estaba.
  for (; quedan > 0; quedan--) {
    int k = i;
    bool hay = false;
    for (int n = 1; n < ESCRIBIR_LETRAS; n++) {
      k = (i + sentido * n) % ESCRIBIR_LETRAS;
      if (k < 0) k += ESCRIBIR_LETRAS;
      casillas_[activa_] = escribir_letra(k);
      if (cabe(casillas_, ancho)) {
        hay = true;
        break;
      }
    }
    casillas_[activa_] = escribir_letra(i);
    if (!hay) break;
    i = k;
    casillas_[activa_] = escribir_letra(i);
  }
  return casillas_[activa_] != antes ? ResultadoAjuste::Cambio : ResultadoAjuste::SinCambio;
}

bool EscribirNombre::avanzar() {
  if (en_ok()) return false;
  activa_++;
  return true;
}

bool EscribirNombre::retroceder() {
  if (activa_ == 0) return false;
  activa_--;
  return true;
}

void EscribirNombre::nombre(char (&salida)[NOMBRE_TAM]) const {
  nombre_recortar(casillas_, salida);
}
