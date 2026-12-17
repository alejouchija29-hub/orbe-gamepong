// aleatorio.cpp — Números al azar dentro de un rango, sin sesgo.

#include "aleatorio.h"

// Por qué no basta con "f() % n": f() da 2^32 valores distintos y, salvo que n sea una
// potencia de 2, 2^32 no se reparte en partes iguales entre los n restos. Para un d6,
// 2^32 = 6 · 715827882 + 4: los restos 0, 1, 2 y 3 salen 715827883 veces y el 4 y el 5
// una vez menos. La diferencia es diminuta, pero existe, y es fácil quitarla.
//
// Cómo se quita (muestreo por rechazo): umbral = 2^32 mod n son esos valores "de más".
// Si se descartan los r < umbral y se vuelve a pedir otro, quedan 2^32 − umbral valores,
// que es múltiplo de n (es 2^32 menos su propio resto): cada resto sale exactamente las
// mismas veces. En el d6, umbral = 4: se descartan 0, 1, 2 y 3.
//
// "(0u - n) % n" calcula 2^32 mod n sin salirse de 32 bits: 0u - n da la vuelta y vale
// 2^32 − n, y restar n no cambia el resto al dividir entre n.
//
// Como umbral < n, la probabilidad de descartar es menor que n / 2^32 (en un d20,
// 16 de 4294967296). Que se descarten ALEATORIO_INTENTOS_MAX seguidos con una fuente
// sana es prácticamente imposible; el tope solo está para que una fuente rota (p. ej.
// que siempre dé 0) no deje loop() colgado: entonces se acepta el último aunque tenga
// un sesgo minúsculo.
uint32_t aleatorio_menor_que(FuenteAleatoria f, uint32_t n) {
  if (n <= 1 || f == nullptr) return 0;
  const uint32_t umbral = (0u - n) % n;
  uint32_t r = 0;
  for (int i = 0; i < ALEATORIO_INTENTOS_MAX; i++) {
    r = f();
    if (r >= umbral) break;
  }
  return r % n;
}
