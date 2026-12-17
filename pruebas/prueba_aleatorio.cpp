// prueba_aleatorio.cpp — Pruebas de app/aleatorio en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>

#include "app/aleatorio.h"

#include "comprobar.h"

// Fuente falsa: devuelve los valores de s_secuencia en orden (y repite el último si se
// acaban) y cuenta cuántas veces la han llamado. Una FuenteAleatoria es un puntero a
// función sin parámetros, así que su estado tiene que vivir en estáticos.
static const uint32_t *s_secuencia = nullptr;
static int s_largo = 0;
static int s_llamadas = 0;

static uint32_t fuente_falsa() {
  const int i = s_llamadas < s_largo ? s_llamadas : s_largo - 1;
  s_llamadas++;
  return s_secuencia[i];
}

template <int N>
static void usar_secuencia(const uint32_t (&valores)[N]) {
  s_secuencia = valores;
  s_largo = N;
  s_llamadas = 0;
}

static void prueba_rechazo_d6() {
  // d6: umbral = 2^32 mod 6 = 4. 0 y 3 se descartan; 4 vale y da 4 % 6 = 4.
  static const uint32_t v[] = {0, 3, 4};
  usar_secuencia(v);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 6) == 4);
  COMPROBAR(s_llamadas == 3);

  // El valor más alto no se descarta: 4294967295 % 6 = 3.
  static const uint32_t w[] = {0xFFFFFFFFu};
  usar_secuencia(w);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 6) == 3);
  COMPROBAR(s_llamadas == 1);
}

static void prueba_rechazo_d20() {
  // d20: umbral = 2^32 mod 20 = 16. Se descartan 0..15 y vale el 16 (16 % 20 = 16).
  static const uint32_t a[] = {15, 0, 16};
  usar_secuencia(a);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 20) == 16);
  COMPROBAR(s_llamadas == 3);
  // Cada uno de 0..15, uno a uno, se descarta: se acepta el 16 que va detrás.
  for (uint32_t i = 0; i < 16; i++) {
    const uint32_t par[] = {i, 16};
    usar_secuencia(par);
    COMPROBAR(aleatorio_menor_que(fuente_falsa, 20) == 16);
    COMPROBAR(s_llamadas == 2);
  }
  static const uint32_t b[] = {16};
  usar_secuencia(b);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 20) == 16);
  COMPROBAR(s_llamadas == 1);
}

static void prueba_potencias_de_dos() {
  // n = 4 y n = 2 dividen a 2^32: umbral 0, nunca se descarta nada.
  static const uint32_t v[] = {0};
  usar_secuencia(v);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 4) == 0);
  COMPROBAR(s_llamadas == 1);
  usar_secuencia(v);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 2) == 0);
  COMPROBAR(s_llamadas == 1);

  static const uint32_t w[] = {7};
  usar_secuencia(w);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 4) == 3);
  COMPROBAR(s_llamadas == 1);
  usar_secuencia(w);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 2) == 1);
  COMPROBAR(s_llamadas == 1);
}

static void prueba_fuente_rota() {
  // Una fuente que siempre da 0 con n = 6: todo se descarta. Se para tras
  // ALEATORIO_INTENTOS_MAX llamadas y acepta el último (0 % 6 = 0) en vez de colgarse.
  static const uint32_t v[] = {0};
  usar_secuencia(v);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 6) == 0);
  COMPROBAR(s_llamadas == ALEATORIO_INTENTOS_MAX);
}

static void prueba_casos_limite() {
  // Sin fuente: 0.
  COMPROBAR(aleatorio_menor_que(nullptr, 6) == 0);
  COMPROBAR(aleatorio_menor_que(nullptr, 0) == 0);

  // n = 0 y n = 1: 0 sin llamar a la fuente.
  static const uint32_t v[] = {12345};
  usar_secuencia(v);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 0) == 0);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 1) == 0);
  COMPROBAR(s_llamadas == 0);
}

static void prueba_umbral_grande() {
  // n = 2^31 + 1: umbral = 2^32 − n = 0x7FFFFFFF, casi la mitad de los valores.
  const uint32_t n = 0x80000001u;
  static const uint32_t v[] = {5, 0x7FFFFFFEu, 0x7FFFFFFFu};
  usar_secuencia(v);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, n) == 0x7FFFFFFFu);   // 0x7FFFFFFF < n
  COMPROBAR(s_llamadas == 3);

  static const uint32_t w[] = {0x80000001u};
  usar_secuencia(w);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, n) == 0);
  COMPROBAR(s_llamadas == 1);

  static const uint32_t x[] = {0xFFFFFFFFu};
  usar_secuencia(x);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, n) == 0x7FFFFFFEu);   // 0xFFFFFFFF − n
  COMPROBAR(s_llamadas == 1);

  // Y el n más grande posible: umbral = 1, solo se descarta el 0.
  static const uint32_t y[] = {0, 1};
  usar_secuencia(y);
  COMPROBAR(aleatorio_menor_que(fuente_falsa, 0xFFFFFFFFu) == 1);
  COMPROBAR(s_llamadas == 2);
}

int main() {
  prueba_rechazo_d6();
  prueba_rechazo_d20();
  prueba_potencias_de_dos();
  prueba_fuente_rota();
  prueba_casos_limite();
  prueba_umbral_grande();

  return comprobar_resumen("prueba_aleatorio");
}
