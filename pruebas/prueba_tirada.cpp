// prueba_tirada.cpp — Pruebas de app/tirada (dado, moneda y sorteo de jugador) en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>

#include "app/tirada.h"

#include "comprobar.h"

// Generador xorshift32 (Marsaglia, 2003) con semilla fija: no es criptográfico, pero
// reparte bien los bits y siempre da la misma secuencia, así que la prueba de
// uniformidad da el mismo resultado en cada ejecución.
static uint32_t s_estado = 2463534242u;

static uint32_t fuente_xorshift() {
  s_estado ^= s_estado << 13;
  s_estado ^= s_estado >> 17;
  s_estado ^= s_estado << 5;
  return s_estado;
}

// Fuente fija: siempre el mismo valor (s_fijo), para saber qué tiene que salir.
static uint32_t s_fijo = 0;
static uint32_t fuente_fija() { return s_fijo; }

static void prueba_caras() {
  COMPROBAR(dado_caras(TipoDado::D4) == 4);
  COMPROBAR(dado_caras(TipoDado::D6) == 6);
  COMPROBAR(dado_caras(TipoDado::D8) == 8);
  COMPROBAR(dado_caras(TipoDado::D10) == 10);
  COMPROBAR(dado_caras(TipoDado::D12) == 12);
  COMPROBAR(dado_caras(TipoDado::D20) == 20);
  COMPROBAR(DADO_POR_DEFECTO == TipoDado::D20);
}

static void prueba_indices() {
  for (int i = 0; i < DADO_TIPOS; i++) COMPROBAR(dado_indice(dado_tipo(i)) == i);
  COMPROBAR(dado_tipo(0) == TipoDado::D4);
  COMPROBAR(dado_tipo(DADO_TIPOS - 1) == TipoDado::D20);
  COMPROBAR(dado_indice(TipoDado::D10) == 3);
  // Fuera de rango se acota al primero o al último.
  COMPROBAR(dado_tipo(-1) == TipoDado::D4);
  COMPROBAR(dado_tipo(DADO_TIPOS) == TipoDado::D20);
  COMPROBAR(dado_tipo(1000) == TipoDado::D20);
}

static void prueba_rango() {
  // Cada dado da siempre algo en [1, caras], y salen las dos puntas.
  for (int i = 0; i < DADO_TIPOS; i++) {
    const TipoDado t = dado_tipo(i);
    const int caras = dado_caras(t);
    bool fuera = false;
    bool sale_1 = false;
    bool sale_max = false;
    for (int k = 0; k < 10000; k++) {
      const int r = dado_tirar(t, fuente_xorshift);
      if (r < 1 || r > caras) fuera = true;
      if (r == 1) sale_1 = true;
      if (r == caras) sale_max = true;
    }
    COMPROBAR(!fuera);
    COMPROBAR(sale_1);
    COMPROBAR(sale_max);
  }
}

// Tira el dado t tantas veces como dice veces y comprueba que cada cara sale lo esperado ± 5 %.
static void comprobar_uniforme(TipoDado t, int veces) {
  const int caras = dado_caras(t);
  int cuenta[21] = {};   // índice 1..20
  for (int k = 0; k < veces; k++) cuenta[dado_tirar(t, fuente_xorshift)]++;
  const int esperado = veces / caras;
  const int margen = esperado / 20;   // 5 %
  for (int c = 1; c <= caras; c++) {
    COMPROBAR(cuenta[c] >= esperado - margen);
    COMPROBAR(cuenta[c] <= esperado + margen);
  }
}

static void prueba_uniformidad() {
  // 60 000 tiradas de d6: 10 000 por cara, se admiten 9 500..10 500. La desviación
  // típica de cada cuenta es sqrt(60000 · 1/6 · 5/6) ≈ 91, así que ±500 son más de 5.
  comprobar_uniforme(TipoDado::D6, 60000);
  // 60 000 tiradas de d20: 3 000 por cara, se admiten 2 850..3 150. Desviación típica
  // sqrt(60000 · 1/20 · 19/20) ≈ 53, así que ±150 son casi 3.
  comprobar_uniforme(TipoDado::D20, 60000);

  // 10 000 monedas: 5 000 caras, se admiten 4 850..5 150 (±3 %). Desviación típica
  // sqrt(10000 · 1/2 · 1/2) = 50, así que ±150 son 3.
  int caras = 0;
  for (int k = 0; k < 10000; k++) {
    if (moneda_lanzar(fuente_xorshift) == LadoMoneda::Cara) caras++;
  }
  COMPROBAR(caras >= 4850);
  COMPROBAR(caras <= 5150);
}

static void prueba_fuente_fija() {
  // Con una fuente conocida se sabe qué sale (para probar luego el gestor de pantallas).
  // 100 no se descarta en ninguno (el mayor umbral, el del d20, es 16).
  s_fijo = 100;
  COMPROBAR(dado_tirar(TipoDado::D4, fuente_fija) == 1);    // 100 % 4 = 0
  COMPROBAR(dado_tirar(TipoDado::D6, fuente_fija) == 5);    // 100 % 6 = 4
  COMPROBAR(dado_tirar(TipoDado::D8, fuente_fija) == 5);    // 100 % 8 = 4
  COMPROBAR(dado_tirar(TipoDado::D10, fuente_fija) == 1);   // 100 % 10 = 0
  COMPROBAR(dado_tirar(TipoDado::D12, fuente_fija) == 5);   // 100 % 12 = 4
  COMPROBAR(dado_tirar(TipoDado::D20, fuente_fija) == 1);   // 100 % 20 = 0
  COMPROBAR(moneda_lanzar(fuente_fija) == LadoMoneda::Cara);   // par
  s_fijo = 119;
  COMPROBAR(dado_tirar(TipoDado::D20, fuente_fija) == 20);  // 119 % 20 = 19
  COMPROBAR(moneda_lanzar(fuente_fija) == LadoMoneda::Cruz);   // impar

  // Sin fuente: la tirada más baja y Cara.
  COMPROBAR(dado_tirar(TipoDado::D20, nullptr) == 1);
  COMPROBAR(moneda_lanzar(nullptr) == LadoMoneda::Cara);
}

// Fuente que cuenta 0, 1, 2…: con ella cada jugador sale exactamente igual de veces.
static uint32_t s_cuenta = 0;
static uint32_t fuente_contadora() { return s_cuenta++; }

static void prueba_jugador_sortear() {
  // Con uno (o ninguno) solo puede salir el primero; sin fuente, también.
  COMPROBAR(jugador_sortear(1, fuente_xorshift) == 0);
  COMPROBAR(jugador_sortear(0, fuente_xorshift) == 0);
  COMPROBAR(jugador_sortear(-3, fuente_xorshift) == 0);
  COMPROBAR(jugador_sortear(4, nullptr) == 0);
  // Fuente conocida: 7 % 2 = 1, 7 % 3 = 1, 7 % 4 = 3.
  s_fijo = 7;
  COMPROBAR(jugador_sortear(2, fuente_fija) == 1);
  COMPROBAR(jugador_sortear(3, fuente_fija) == 1);
  COMPROBAR(jugador_sortear(4, fuente_fija) == 3);
  // La fuente contadora reparte por igual con 2, 3 y 4, sin salirse de [0, n).
  for (int n = 2; n <= 4; n++) {
    s_cuenta = 0;
    int cuenta[4] = {};
    bool fuera = false;
    for (int k = 0; k < 12 * 100; k++) {
      const int j = jugador_sortear(n, fuente_contadora);
      if (j < 0 || j >= n) { fuera = true; continue; }
      cuenta[j]++;
    }
    COMPROBAR(!fuera);
    for (int j = 0; j < n; j++) COMPROBAR(cuenta[j] == 1200 / n);
  }
  // Con xorshift salen todos.
  bool sale[4] = {};
  for (int k = 0; k < 1000; k++) sale[jugador_sortear(4, fuente_xorshift)] = true;
  for (bool b : sale) COMPROBAR(b);
}

// Varios dados a la vez (paso 74.2): uno tras otro con la misma fuente, el total y el tope.
static void prueba_dados_varios() {
  int out[DADOS_MAX];
  // Fuente fija: siempre el mismo valor para cada dado.
  s_fijo = 0;
  COMPROBAR(dados_tirar(TipoDado::D6, 3, fuente_fija, out) == 3);   // tres 1
  COMPROBAR(out[0] == 1 && out[1] == 1 && out[2] == 1);
  s_fijo = 0xFFFFFFFFu;
  COMPROBAR(dados_tirar(TipoDado::D20, 4, fuente_fija, out) > 0);
  // El total es la suma de lo que sale en cada uno.
  s_estado = 2463534242u;
  for (int d = 0; d < DADO_TIPOS; d++) {
    for (int n = 1; n <= DADOS_MAX; n++) {
      for (int k = 0; k < 200; k++) {
        const int total = dados_tirar(dado_tipo(d), n, fuente_xorshift, out);
        int suma = 0;
        for (int i = 0; i < n; i++) {
          COMPROBAR(out[i] >= 1 && out[i] <= dado_caras(dado_tipo(d)));
          suma += out[i];
        }
        COMPROBAR(total == suma);
      }
    }
  }
  // n se lleva a 1..DADOS_MAX (nunca escribe de más: el búfer centinela no cambia).
  int grande[DADOS_MAX + 2];
  for (int &g : grande) g = -7;
  dados_tirar(TipoDado::D6, 99, fuente_xorshift, grande);
  COMPROBAR(grande[DADOS_MAX] == -7 && grande[DADOS_MAX + 1] == -7);
  for (int i = 0; i < DADOS_MAX; i++) COMPROBAR(grande[i] >= 1 && grande[i] <= 6);
  for (int &g : grande) g = -7;
  const int t = dados_tirar(TipoDado::D6, 0, fuente_xorshift, grande);
  COMPROBAR(grande[0] == t && grande[1] == -7);
  // Con uno solo, lo mismo que dado_tirar con la misma fuente.
  s_estado = 99;
  const int a = dados_tirar(TipoDado::D20, 1, fuente_xorshift, out);
  s_estado = 99;
  COMPROBAR(a == dado_tirar(TipoDado::D20, fuente_xorshift) && out[0] == a);
  // Sin fuente, 1 en cada uno.
  COMPROBAR(dados_tirar(TipoDado::D12, 4, nullptr, out) == 4);
}

int main() {
  prueba_caras();
  prueba_dados_varios();
  prueba_indices();
  prueba_rango();
  prueba_uniformidad();
  prueba_fuente_fija();
  prueba_jugador_sortear();

  return comprobar_resumen("prueba_tirada");
}
