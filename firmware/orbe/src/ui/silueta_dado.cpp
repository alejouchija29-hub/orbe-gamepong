// silueta_dado.cpp — El contorno de los dados pequeños (ver silueta_dado.h).

#include "silueta_dado.h"

// sen(0°..90°) × 1024, redondeado.
static const int16_t s_seno[91] = {
    0, 18, 36, 54, 71, 89, 107, 125, 143, 160, 178, 195, 213,
    230, 248, 265, 282, 299, 316, 333, 350, 367, 384, 400, 416, 433,
    449, 465, 481, 496, 512, 527, 543, 558, 573, 587, 602, 616, 630,
    644, 658, 672, 685, 698, 711, 724, 737, 749, 761, 773, 784, 796,
    807, 818, 828, 839, 849, 859, 868, 878, 887, 896, 904, 912, 920,
    928, 935, 943, 949, 956, 962, 968, 974, 979, 984, 989, 994, 998,
    1002, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1022, 1023, 1023, 1024, 1024,
};

int silueta_seno_1024(int grados) {
  grados %= 360;
  if (grados < 0) grados += 360;
  if (grados <= 90) return s_seno[grados];
  if (grados <= 180) return s_seno[180 - grados];
  if (grados <= 270) return -s_seno[grados - 180];
  return -s_seno[360 - grados];
}

static int s_coseno_1024(int grados) { return silueta_seno_1024(grados + 90); }

// a * b / 1024, redondeado al más cercano (también con a negativo).
static int s_por_1024(int a, int b) {
  const int p = a * b;
  return p >= 0 ? (p + 512) / 1024 : -((-p + 512) / 1024);
}

// Los vértices de la cometa del D10 (la del script: T, RR, B y L) en milésimas del radio.
struct VerticeMilesimas {
  int x;
  int y;
};
static constexpr VerticeMilesimas s_cometa[4] = {{0, -1000}, {780, -80}, {0, 920}, {-780, -80}};

// El radio del D4: 1,075 × el de los demás (86 / 80).
static int s_radio_d4(int radio) { return (radio * 43 + 20) / 40; }

// Los n vértices de un polígono regular de ese radio, el primero arriba, girado giro grados.
static int s_poligono(int n, int radio, int giro, PuntoSilueta *out) {
  for (int k = 0; k < n; k++) {
    const int a = -90 + 360 * k / n + giro;
    out[k].x = static_cast<int16_t>(s_por_1024(radio, s_coseno_1024(a)));
    out[k].y = static_cast<int16_t>(s_por_1024(radio, silueta_seno_1024(a)));
  }
  return n;
}

int silueta_dado(TipoDado d, int radio, int muesca, PuntoSilueta *out) {
  if (radio < 1) radio = 1;
  const int i = dado_indice(d);
  const int giro = muesca * SILUETA_GRADOS_MUESCA[i];
  int n = 0;
  switch (d) {
    case TipoDado::D4:
      n = s_poligono(3, s_radio_d4(radio), giro, out);
      break;
    case TipoDado::D6:
    case TipoDado::D8:
    case TipoDado::D20:
      n = s_poligono(6, radio, giro, out);
      break;
    case TipoDado::D12:
      n = s_poligono(10, radio, giro, out);
      break;
    case TipoDado::D10: {
      const int c = s_coseno_1024(giro);
      const int s = silueta_seno_1024(giro);
      for (const VerticeMilesimas &v : s_cometa) {
        // Girar (x, y) giro grados (con y hacia abajo, el sentido de las agujas) y pasar a px.
        const int x = s_por_1024(v.x, c) - s_por_1024(v.y, s);
        const int y = s_por_1024(v.x, s) + s_por_1024(v.y, c);
        out[n].x = static_cast<int16_t>((x * radio + (x >= 0 ? 500 : -500)) / 1000);
        out[n].y = static_cast<int16_t>((y * radio + (y >= 0 ? 500 : -500)) / 1000);
        n++;
      }
      break;
    }
  }
  out[n] = out[0];
  return n + 1;
}

int silueta_radio_ocupado(TipoDado d, int radio) {
  if (radio < 1) radio = 1;
  // + 1: los vértices se redondean a px enteros (hasta 0,71 px más lejos).
  return (d == TipoDado::D4 ? s_radio_d4(radio) : radio) + 1;
}
