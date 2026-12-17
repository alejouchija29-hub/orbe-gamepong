// prueba_ruleta.cpp — Pruebas de ui/ruleta (QUIÉN EMPIEZA, paso 56; fichas en el aro, 74.6) en el
// PC: dónde va cada ficha, sus ángulos, tramos, luz y rayas, y el toque. Se compila y ejecuta
// con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>

#include "ui/centro_mesa.h"
#include "ui/ruleta.h"

#include "comprobar.h"
#include "medida_fuente.h"

static constexpr double PI = 3.14159265358979;

static void prueba_tabla() {
  struct Fila {
    int n, j, angulo, continuo, ini, fin, luz_ini, luz_fin, x, y;
  };
  const Fila filas[] = {
      {2, 0, 180, 180, 156, 204, 156, 204, -118, 0},   {2, 1, 0, 360, 336, 384, 336, 384, 118, 0},
      {3, 0, 150, 150, 126, 174, 126, 174, -102, 59},  {3, 1, 270, 270, 246, 294, 246, 294, 0, -118},
      {3, 2, 30, 390, 366, 414, 366, 414, 102, 59},    {4, 0, 135, 135, 111, 159, 111, 159, -83, 83},
      {4, 1, 225, 225, 201, 249, 201, 249, -83, -83},  {4, 2, 315, 315, 291, 339, 291, 339, 83, -83},
      {4, 3, 45, 405, 381, 429, 381, 429, 83, 83},
  };
  for (const Fila &f : filas) {
    COMPROBAR(ruleta_angulo(f.n, f.j) == f.angulo);
    COMPROBAR(ruleta_angulo_continuo(f.n, f.j) == f.continuo);
    const TramoMesa t = ruleta_tramo(f.n, f.j);
    COMPROBAR(t.inicio == f.ini && t.fin == f.fin);
    const TramoMesa l = ruleta_luz(f.n, f.j);
    COMPROBAR(l.inicio == f.luz_ini && l.fin == f.luz_fin);
    const PuntoRuleta p = ruleta_ficha(f.n, f.j);
    COMPROBAR(p.x == f.x && p.y == f.y);
  }
  // Fuera de rango, y los jugadores acotados.
  COMPROBAR(ruleta_angulo(3, 3) == -1 && ruleta_angulo(3, -1) == -1);
  COMPROBAR(ruleta_angulo_continuo(3, 3) == -1);
  COMPROBAR(ruleta_tramo(4, 4).fin == 0 && ruleta_luz(4, 4).fin == 0);
  COMPROBAR(ruleta_ficha(4, 4).x == 0 && ruleta_ficha(4, 4).y == 0);
  COMPROBAR(ruleta_angulo(1, 1) == 0);    // 1 se trata como 2
  COMPROBAR(ruleta_angulo(9, 3) == 45);   // 9 como 4
}

// Las fichas, los tramos y la luz: en orden, sin solaparse, dentro del anillo y sin pisar la
// batería; la punta del centro (paso 55) no se usa ya, pero los ángulos siguen siendo los de las
// cuñas de antes (múltiplos de 15°).
static void prueba_geometria() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    int fin_antes = 0, angulo_antes = 0;
    for (int j = 0; j < n; j++) {
      const TramoMesa t = ruleta_tramo(n, j);
      // Centrado en la ficha y sin pisar la batería crítica (abajo, y >= 137 dentro de x ±50):
      // el trazo, de r 166 a 174, con su punta redonda de 4 px.
      for (int a = t.inicio; a <= t.fin; a++) {
        const double r = a * 3.14159265358979 / 180.0;
        const double x = 174 * std::cos(r), y = 166 * std::sin(r);
        COMPROBAR(!(std::fabs(x) < 50 + 4 && y > 137 - 4));
      }
      COMPROBAR(t.fin > t.inicio);
      COMPROBAR(t.inicio > fin_antes);   // en orden y sin solaparse
      fin_antes = t.fin;
      const int c = ruleta_angulo_continuo(n, j);
      COMPROBAR(c > angulo_antes && c % 15 == 0);
      angulo_antes = c;
      COMPROBAR(t.inicio == c - RULETA_TRAMO_SEMI && t.fin == c + RULETA_TRAMO_SEMI);
      // Las fichas no se tocan entre sí ni tocan el disco del centro.
      const PuntoRuleta p = ruleta_ficha(n, j);
      COMPROBAR(std::hypot(p.x, p.y) > RULETA_FICHA_R - 1 && std::hypot(p.x, p.y) < RULETA_FICHA_R + 1);
      for (int k = j + 1; k < n; k++) {
        const PuntoRuleta q = ruleta_ficha(n, k);
        COMPROBAR(std::hypot(p.x - q.x, p.y - q.y) > 2 * RULETA_FICHA_RADIO + 8);
      }
      // La ficha cabe en el círculo útil (r <= 164) y no baja de y 137 dentro de x ±50.
      COMPROBAR(RULETA_FICHA_R + RULETA_FICHA_RADIO <= 164);
      COMPROBAR(RULETA_FICHA_R - RULETA_FICHA_RADIO > RULETA_PREGUNTA_RADIO + 8);
      for (int g = 0; g < 360; g += 2) {
        const double x = p.x + RULETA_FICHA_RADIO * std::cos(g * PI / 180);
        const double y = p.y + RULETA_FICHA_RADIO * std::sin(g * PI / 180);
        COMPROBAR(!(std::fabs(x) < 50 && y > MESA_BATERIA_ARRIBA - 4));
      }
    }
  }
}

// La luz (la corona de la que gira) y el tramo, punto a punto: la luz no pisa la batería (y 137
// dentro de x ±50) y se queda a r <= 164; la corona rodea a su ficha.
static void prueba_luz() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    for (int j = 0; j < n; j++) {
      const TramoMesa l = ruleta_luz(n, j);
      const PuntoRuleta p = ruleta_ficha(n, j);
      COMPROBAR(l.fin - l.inicio == 2 * RULETA_LUZ_SEMI);
      COMPROBAR(RULETA_LUZ_R_EXT <= 164);
      for (double g = l.inicio; g <= l.fin; g += 0.5) {
        for (int r = RULETA_LUZ_R_INT; r <= RULETA_LUZ_R_EXT; r += 2) {
          const double x = r * std::cos(g * PI / 180), y = r * std::sin(g * PI / 180);
          COMPROBAR(!(std::fabs(x) < 50 && y > MESA_BATERIA_ARRIBA - 4));
        }
      }
      // Rodea a la ficha: el centro de la ficha cae en la mitad de la corona.
      const double rp = std::hypot(p.x, p.y);
      COMPROBAR(rp > RULETA_LUZ_R_INT && rp < RULETA_LUZ_R_EXT);
      COMPROBAR(rp - RULETA_FICHA_RADIO >= RULETA_LUZ_R_INT - 8);
      COMPROBAR(rp + RULETA_FICHA_RADIO <= RULETA_FICHA_R + RULETA_FICHA_RADIO);
    }
  }
}

// Las rayas del destello: 8, a 45°, alternando largas y cortas, fuera del disco del elegido y a
// r <= 164.
static void prueba_rayas() {
  for (int k = 0; k < RULETA_RAYAS; k++) {
    const RayaRuleta r = ruleta_raya(k);
    const double dentro = std::hypot(r.x0, r.y0), fuera = std::hypot(r.x1, r.y1);
    COMPROBAR(std::fabs(dentro - RULETA_RAYA_DESDE) < 1.0);
    COMPROBAR(std::fabs(fuera - (k % 2 == 0 ? RULETA_RAYA_LARGA : RULETA_RAYA_CORTA)) < 1.0);
    COMPROBAR(dentro > RULETA_DISCO_RADIO + 4 && fuera + RULETA_RAYA_ANCHO <= 164);
    // Ninguna baja de la batería (a x ±50, y 137).
    COMPROBAR(!(std::abs(r.x1) < 50 + RULETA_RAYA_ANCHO && r.y1 > MESA_BATERIA_ARRIBA - 4));
    const double a = std::atan2(r.y1, r.x1) * 180 / PI;
    const double esperado = 22.5 + 45.0 * k;
    double d = std::fmod(a - esperado + 720.0, 360.0);
    if (d > 180) d -= 360;
    COMPROBAR(std::fabs(d) < 1.0);
  }
  COMPROBAR(ruleta_raya(-1).x1 == 0 && ruleta_raya(RULETA_RAYAS).y1 == 0);
  // El disco del elegido y el de "?" caben en el círculo del cristal, sin tocar el anillo.
  COMPROBAR(RULETA_DISCO_RADIO + RULETA_DISCO_BORDE < RULETA_RAYA_DESDE);
  COMPROBAR(RULETA_PREGUNTA_RADIO < RULETA_CENTRO_TOQUE);
  COMPROBAR(RULETA_CENTRO_TOQUE < RULETA_FICHA_R - RULETA_FICHA_TOQUE);
}

static void prueba_toque() {
  for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
    // El botón del centro: r 59 sí; el hueco entre él y las fichas, de nadie.
    COMPROBAR(ruleta_toque(n, 0, 0) == RULETA_CENTRO);
    for (int j = 0; j < n; j++) {
      const PuntoRuleta c = ruleta_ficha(n, j);
      COMPROBAR(ruleta_toque(n, c.x, c.y) == j);
      const float a = static_cast<float>(ruleta_angulo(n, j)) * 3.14159265f / 180.0f;
      auto en = [&](float r) {
        return ruleta_toque(n, static_cast<int>(std::lround(r * std::cos(a))),
                            static_cast<int>(std::lround(r * std::sin(a))));
      };
      COMPROBAR(en(58.0f) == RULETA_CENTRO);
      COMPROBAR(en(66.0f) == -1);             // entre el botón y la ficha
      COMPROBAR(en(RULETA_FICHA_R - RULETA_FICHA_TOQUE + 2.0f) == j);   // su borde de dentro
      COMPROBAR(en(RULETA_FICHA_R + RULETA_FICHA_TOQUE - 2.0f) == j);   // y el de fuera
      COMPROBAR(en(177.0f) == -1 || RULETA_FICHA_R + RULETA_FICHA_TOQUE >= 177);
      COMPROBAR(en(179.5f) == -1);            // fuera del cristal
      // Al lado: a 50 px del centro de la ficha, de nadie.
      COMPROBAR(ruleta_toque(n, c.x + (c.x >= 0 ? -50 : 50), c.y + (c.y >= 0 ? 50 : -50)) != j);
    }
  }
  // r 59 y r 61 en un eje (sin redondeos): con 3, el 0 a la derecha no es de nadie.
  COMPROBAR(ruleta_toque(3, 59, 0) == RULETA_CENTRO);
  COMPROBAR(ruleta_toque(3, 61, 0) == -1);
  COMPROBAR(ruleta_toque(3, 179, 0) == -1);
  // Con 2: las fichas a izquierda y derecha; arriba y abajo, nada.
  COMPROBAR(ruleta_toque(2, -118, 0) == 0 && ruleta_toque(2, 118, 0) == 1);
  COMPROBAR(ruleta_toque(2, 0, -118) == -1 && ruleta_toque(2, 0, 118) == -1);
  // Un punto entre dos fichas (con 4, entre J1 y J2), a más de 44 de las dos: de nadie.
  COMPROBAR(ruleta_toque(4, -118 - 20, 0) == -1 || ruleta_toque(4, -138, 0) == 0 ||
            ruleta_toque(4, -138, 0) == 1);
  COMPROBAR(ruleta_toque(4, -140, 0) == -1);
}

// "Jn" (y "Pn") dentro de su ficha, en la Montserrat 24: dentro del círculo del borde (con 3 px
// de aire), y la batería queda libre.
static void prueba_rotulos() {
  const lv_font_t &f = montserrat_texto_24;
  double mayor = 0;
  for (char letra : {'J', 'P'}) {
    for (int j = 0; j < JUGADORES_MAX; j++) {
      char texto[4] = {letra, static_cast<char>('1' + j), 0, 0};
      const int ancho = fuente_ancho(f, texto);
      const TintaFuente c = fuente_caja(f, texto);
      COMPROBAR(ancho > 0 && c.hay);
      if (ancho <= 0 || !c.hay) continue;
      // La etiqueta centrada en el centro de la ficha: su esquina en (-ancho/2, -alto/2).
      const double x0 = -ancho / 2.0, y0 = -fuente_alto(f) / 2.0;
      const double izq = x0 + c.izquierda, der = x0 + c.derecha;
      const double arr = y0 + c.arriba, aba = y0 + c.abajo;
      const double lejos = std::hypot(std::fmax(std::fabs(izq), std::fabs(der)),
                                      std::fmax(std::fabs(arr), std::fabs(aba)));
      COMPROBAR(lejos <= RULETA_FICHA_RADIO - RULETA_FICHA_BORDE - 3);
      if (lejos > mayor) mayor = lejos;
    }
  }
  std::printf("prueba_ruleta: \"Jn\" en la 24, a r %.1f del centro de su ficha (cabe en %d)\n",
              mayor, RULETA_FICHA_RADIO - RULETA_FICHA_BORDE - 3);
}

int main() {
  prueba_tabla();
  prueba_geometria();
  prueba_luz();
  prueba_rayas();
  prueba_toque();
  prueba_rotulos();
  return comprobar_resumen("prueba_ruleta");
}
