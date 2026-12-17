// prueba_pose_dados.cpp — Pruebas de los dados pequeños (ui/silueta_dado), de dónde va cada
// cosa de la pantalla con varios dados y con la moneda (pose_tirada: el total, el pie, las
// fichas) y de que todo cabe, medido con las fuentes reales (pruebas/medida_fuente), en el PC,
// sin framework. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "ui/mesa.h"
#include "ui/pose_tirada.h"
#include "ui/silueta_dado.h"
#include "ui/ultimas_tiradas.h"

#include "comprobar.h"
#include "medida_fuente.h"

static constexpr TipoDado TIPOS[DADO_TIPOS] = {TipoDado::D4,  TipoDado::D6,  TipoDado::D8,
                                               TipoDado::D10, TipoDado::D12, TipoDado::D20};
// El trazo de los dados pequeños (la vista, VISTA_TIRADA_DADOS_TRAZO): medio a cada lado.
static constexpr double TRAZO = 3.0;
// Lo que ha de sobrar entre dos dados, entre un número y el borde de su dado y de una cosa
// a otra, en px.
static constexpr double HUECO_DADOS = 4.0;
static constexpr double MARGEN_NUMERO = 3.0;

static const lv_font_t &fuente_talla(int talla) {
  switch (talla) {
    case 20: return montserrat_texto_20;
    case 24: return montserrat_texto_24;
    case 32: return montserrat_texto_32;
    default: return montserrat_texto_40;
  }
}

// La caja de la tinta de un texto en una etiqueta de una línea centrada en (cx, cy): como la
// pone LVGL (lv_obj_align CENTER: arriba = cy - alto / 2, y el texto centrado).
struct Caja {
  double x0, x1, y0, y1;
};
static Caja caja_tinta(const lv_font_t &f, const char *texto, int cx, int cy) {
  const TintaFuente t = fuente_tinta(f, texto);
  const int ancho = fuente_ancho(f, texto);
  const int arriba = cy - fuente_alto(f) / 2;
  return {cx - ancho / 2.0 + t.izquierda, cx - ancho / 2.0 + t.derecha,
          static_cast<double>(arriba + t.arriba), static_cast<double>(arriba + t.abajo)};
}
// La esquina de la caja más lejos del centro de la pantalla.
static double radio_caja(const Caja &c) {
  const double x = std::max(std::fabs(c.x0), std::fabs(c.x1));
  const double y = std::max(std::fabs(c.y0), std::fabs(c.y1));
  return std::hypot(x, y);
}

static double distancia_segmento(double px, double py, double ax, double ay, double bx, double by) {
  const double dx = bx - ax, dy = by - ay;
  double t = ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy);
  t = std::max(0.0, std::min(1.0, t));
  return std::hypot(px - (ax + t * dx), py - (ay + t * dy));
}

static void prueba_seno() {
  for (int g = -720; g <= 720; g++) {
    const double real = 1024.0 * std::sin(g * M_PI / 180.0);
    COMPROBAR(std::fabs(silueta_seno_1024(g) - real) <= 1.0);
  }
}

static void prueba_siluetas() {
  const int vertices[DADO_TIPOS] = {3, 6, 6, 4, 10, 6};
  for (int d = 0; d < DADO_TIPOS; d++) {
    const TipoDado t = TIPOS[d];
    for (int r : {10, 26, 36}) {
      PuntoSilueta p[SILUETA_PUNTOS_MAX];
      const int n = silueta_dado(t, r, 0, p);
      COMPROBAR(n == vertices[d] + 1 && n <= SILUETA_PUNTOS_MAX);
      COMPROBAR(p[0] == p[n - 1]);   // cerrada
      // En la muesca 0, el vértice de arriba en (0, -radio) (el D4, a 1,075 × el radio).
      COMPROBAR(p[0].x == 0 && p[0].y == -(t == TipoDado::D4 ? (r * 43 + 20) / 40 : r));
      // Los vértices distintos entre sí, y ninguno más lejos de lo que dice el ocupado.
      for (int i = 0; i + 1 < n; i++) {
        for (int j = i + 1; j + 1 < n; j++) COMPROBAR(!(p[i] == p[j]));
      }
      const int giros = POSE_DADO_MUESCAS[d];
      for (int m = -giros; m < 3 * giros; m++) {
        PuntoSilueta q[SILUETA_PUNTOS_MAX];
        COMPROBAR(silueta_dado(t, r, m, q) == n);
        COMPROBAR(q[0] == q[n - 1]);
        for (int i = 0; i < n; i++) {
          COMPROBAR(std::hypot(q[i].x, q[i].y) <= silueta_radio_ocupado(t, r) - 1 + 0.75);
        }
        // Una vuelta entera (las muescas del dado) vuelve a la misma silueta.
        PuntoSilueta v[SILUETA_PUNTOS_MAX];
        silueta_dado(t, r, m + giros, v);
        // Los mismos vértices (con otro orden: el primero es otro) y a 1 px (redondeos de
        // otro ángulo equivalente).
        for (int i = 0; i + 1 < n; i++) {
          bool esta = false;
          for (int j = 0; j + 1 < n; j++) {
            esta = esta || (std::abs(v[i].x - q[j].x) <= 1 && std::abs(v[i].y - q[j].y) <= 1);
          }
          COMPROBAR(esta);
        }
      }
    }
    // Con muescas seguidas, la silueta cambia (gira): la 1 no es la 0 (salvo que r sea tan
    // pequeño que redondee igual, que con 36 no pasa).
    PuntoSilueta a[SILUETA_PUNTOS_MAX], b[SILUETA_PUNTOS_MAX];
    const int n = silueta_dado(t, 36, 0, a);
    silueta_dado(t, 36, 1, b);
    bool distinta = false;
    for (int i = 0; i < n; i++) distinta = distinta || !(a[i] == b[i]);
    COMPROBAR(distinta);
  }
  // Un radio absurdo se acota.
  PuntoSilueta p[SILUETA_PUNTOS_MAX];
  COMPROBAR(silueta_dado(TipoDado::D6, 0, 0, p) == 7);
  COMPROBAR(silueta_dado(TipoDado::D6, -5, 0, p) == 7);
  // Los grados por muesca del script (herramientas/iconos/generar_iconos.py: periodo y paso).
  COMPROBAR(SILUETA_GRADOS_MUESCA[3] == 30 && SILUETA_PERIODO[3] == 360);
  COMPROBAR(SILUETA_GRADOS_MUESCA[4] == 12 && SILUETA_PERIODO[4] == 72);
}

// Lo que mide el círculo inscrito de la silueta: la menor distancia del centro a un lado, con
// cualquier giro (con los puntos ya redondeados: lo que se ve).
static double inscrito(TipoDado t, int r) {
  double m = 1e9;
  const int giros = POSE_DADO_MUESCAS[dado_indice(t)];
  for (int g = 0; g < giros; g++) {
    PuntoSilueta p[SILUETA_PUNTOS_MAX];
    const int n = silueta_dado(t, r, g, p);
    for (int i = 0; i + 1 < n; i++) {
      m = std::min(m, distancia_segmento(0, 0, p[i].x, p[i].y, p[i + 1].x, p[i + 1].y));
    }
  }
  return m;
}

static void prueba_puestos() {
  double peor_numero = 1e9;
  for (int d = 0; d < DADO_TIPOS; d++) {
    const TipoDado t = TIPOS[d];
    for (int n = 2; n <= DADOS_MAX; n++) {
      for (int i = 0; i < n; i++) {
        const PuestoDado p = pose_dado_puesto(t, n, i);
        const double ocupa = silueta_radio_ocupado(t, p.radio) + TRAZO / 2;
        // Los dados no se tocan: con el trazo, quedan al menos HUECO_DADOS px entre dos.
        if (i + 1 < n) {
          const PuestoDado q = pose_dado_puesto(t, n, i + 1);
          COMPROBAR(q.x > p.x);   // de izquierda a derecha, centrados
          COMPROBAR(q.x - p.x - 2 * ocupa >= HUECO_DADOS);
        }
        // Dentro de r <= 164 (con el contorno, al rodar) y centrados en la pantalla.
        COMPROBAR(std::hypot(std::fabs(p.x) + ocupa, std::fabs(POSE_DADOS_Y) + ocupa) <= POSE_LIMITE_R);
        COMPROBAR(pose_dado_puesto(t, n, n - 1 - i).x == -p.x);
        // El título (la 24 en -116: tinta de -124 a -107) queda a 8 px o más del dado.
        COMPROBAR(POSE_DADOS_Y - ocupa >= -107 + 8);
        // Los dados no llegan a la columna de puntos (x = 144 a 152): 8 px de aire como poco.
        COMPROBAR(std::fabs(p.x) + ocupa + 8 <= 144);
        // Los dados, por encima del total (a 8 px del primer píxel de su tinta).
        const Caja total = caja_tinta(montserrat_mesa_58, "80", 0, POSE_TOTAL_Y);
        COMPROBAR(POSE_DADOS_Y + ocupa + 8 <= total.y0);
        // El número, el más ancho de cada dado, dentro del círculo inscrito con 3 px de margen.
        const lv_font_t &f = fuente_talla(p.talla);
        const double ins = inscrito(t, p.radio);
        double tinta = 0;
        for (int v = 1; v <= dado_caras(t); v++) {
          char s[16];
          std::snprintf(s, sizeof s, "%d", v);
          // El centro del dado queda pose_numero_dy() px por debajo del de la etiqueta (la
          // vista la sube ese tanto).
          const double rt = fuente_radio_tinta(f, s, 60, fuente_alto(f) / 2 - pose_numero_dy(p.talla));
          COMPROBAR(rt > 0);
          tinta = std::max(tinta, rt);
        }
        COMPROBAR(tinta + MARGEN_NUMERO <= ins);
        peor_numero = std::min(peor_numero, ins - MARGEN_NUMERO - tinta);
        // Y la talla es la mayor que cabe de 20, 24 y 32 (si no, se ha dejado un número chico).
        if (p.talla < 32) {
          const lv_font_t &g = fuente_talla(p.talla == 20 ? 24 : 32);
          double mas = 0;
          for (int v = 1; v <= dado_caras(t); v++) {
            char s[16];
            std::snprintf(s, sizeof s, "%d", v);
            mas = std::max(mas, fuente_radio_tinta(g, s, 60, fuente_alto(g) / 2 -
                                                       pose_numero_dy(p.talla == 20 ? 24 : 32)));
          }
          COMPROBAR(mas + MARGEN_NUMERO > ins);
        }
      }
    }
  }
  std::printf("prueba_pose_dados: el número que menos holgura deja en su dado: %.1f px de 3\n",
              peor_numero + MARGEN_NUMERO);
}

// La tinta de los dígitos queda centrada en el dado (a 1 px) con la subida de cada talla.
static void prueba_numero_centrado() {
  for (int talla : {20, 24, 32}) {
    const lv_font_t &f = fuente_talla(talla);
    const TintaFuente t = fuente_tinta(f, "8");
    const double centro_tinta = (t.arriba + t.abajo) / 2.0;       // desde lo alto de la línea
    const double centro_dado = fuente_alto(f) / 2 - pose_numero_dy(talla);
    COMPROBAR(std::fabs(centro_tinta - centro_dado) <= 1.0);
  }
}

// El total, "TOTAL", el pie y todo lo de abajo caben, a r <= 164 y sin bajar de 137.
static void prueba_total_y_pie() {
  COMPROBAR(POSE_LIMITE_Y == MESA_BATERIA_ARRIBA - 4);
  double peor_r = 0;
  // El total, hasta 4 D20 = 80, con cada ancho posible (2 cifras como mucho; con 1 cifra,
  // más estrecho).
  for (int v = 2; v <= 80; v++) {
    char s[16];
    std::snprintf(s, sizeof s, "%d", v);
    const Caja c = caja_tinta(montserrat_mesa_58, s, 0, POSE_TOTAL_Y);
    COMPROBAR(fuente_ancho(montserrat_mesa_58, s) > 0);
    COMPROBAR(radio_caja(c) <= POSE_LIMITE_R);
    COMPROBAR(c.y1 < POSE_LIMITE_Y);
    peor_r = std::max(peor_r, radio_caja(c));
  }
  const Caja total = caja_tinta(montserrat_mesa_58, "80", 0, POSE_TOTAL_Y);
  const Caja rotulo = caja_tinta(montserrat_texto_14, "TOTAL", 0, POSE_TOTAL_ROTULO_Y);
  COMPROBAR(rotulo.y0 >= total.y1 + 8);    // "TOTAL" bajo el total, con aire
  COMPROBAR(radio_caja(rotulo) <= POSE_LIMITE_R);
  // El pie: la última tirada más ancha ("80") en cada sitio de 1 a 5 cajas, sin pasar de los
  // límites ni tocarse (a 6 px).
  const Caja pie_alto = caja_tinta(montserrat_texto_24, "80", 0, POSE_PIE_Y);
  COMPROBAR(pie_alto.y0 >= rotulo.y1 + 20);   // lejos de "TOTAL"
  COMPROBAR(pie_alto.y1 <= POSE_LIMITE_Y);
  for (int n = 1; n <= ULTIMAS_DADO; n++) {
    for (int i = 0; i < n; i++) {
      const Caja c = caja_tinta(montserrat_texto_24, "80", pose_pie_x(n, i), POSE_PIE_Y);
      COMPROBAR(radio_caja(c) <= POSE_LIMITE_R);
      COMPROBAR(c.y1 <= POSE_LIMITE_Y);
      peor_r = std::max(peor_r, radio_caja(c));
      if (i + 1 < n) {
        const Caja d = caja_tinta(montserrat_texto_24, "80", pose_pie_x(n, i + 1), POSE_PIE_Y);
        COMPROBAR(d.x0 - c.x1 >= 6);
      }
    }
    COMPROBAR(pose_pie_x(n, 0) == -pose_pie_x(n, n - 1));   // centrada
  }
  // Las opacidades del pie y de las fichas: la última, opaca, y cada vez más apagadas hacia
  // la más vieja (iguales las dos últimas de la moneda), nunca por debajo de 75.
  for (int n = 1; n <= ULTIMAS_MAX; n++) {
    COMPROBAR(pose_ultima_opa(n, n - 1) == 255);
    COMPROBAR(pose_ultima_opa(n, n) == 0 && pose_ultima_opa(n, -1) == 0);
    for (int i = 0; i + 1 < n; i++) {
      COMPROBAR(pose_ultima_opa(n, i) <= pose_ultima_opa(n, i + 1));
      COMPROBAR(pose_ultima_opa(n, i) >= 75);
      if (n - 1 - i <= 4) COMPROBAR(pose_ultima_opa(n, i) < pose_ultima_opa(n, i + 1));
    }
  }
  // Una fila de 5 cabe en la cuerda del anillo (r <= 164) con sus cajas de 40.
  COMPROBAR(pose_pie_x(5, 0) == -80 && pose_pie_x(5, 4) == 80 && pose_pie_x(4, 0) == -60);
  // Con un solo dado, el aviso ("TOCA PARA TIRAR", 223 px de ancho) va en el mismo sitio.
  const Caja aviso = caja_tinta(montserrat_texto_24, "TOCA PARA TIRAR", 0, POSE_PIE_Y);
  COMPROBAR(radio_caja(aviso) <= POSE_LIMITE_R && aviso.y1 <= POSE_LIMITE_Y);
  std::printf("prueba_pose_dados: lo más lejos del centro (total y pie): r %.1f (de %d)\n", peor_r,
              POSE_LIMITE_R);
  // Los números de los dados pequeños, hasta 20: cabe el mayor en su caja de 60 de la vista.
  for (int talla : {20, 24, 32}) {
    COMPROBAR(fuente_ancho(fuente_talla(talla), "20") <= 60);
  }
}

// La moneda (paso 74.5): el lado a +80, las fichas en y 126.
static void prueba_moneda() {
  // Una ficha son 22 px (con el borde): de +115 a +137, sin pasar de la batería crítica.
  COMPROBAR(POSE_FICHAS_Y + POSE_FICHA_R <= POSE_LIMITE_Y);
  double peor_r = 0;
  for (int n = 1; n <= ULTIMAS_MAX; n++) {
    COMPROBAR(pose_ficha_x(n, 0) == -pose_ficha_x(n, n - 1));
    for (int i = 0; i < n; i++) {
      const double x = std::fabs(pose_ficha_x(n, i)) + POSE_FICHA_R;
      const double r = std::hypot(x, POSE_FICHAS_Y + POSE_FICHA_R);
      COMPROBAR(r <= POSE_LIMITE_R);
      peor_r = std::max(peor_r, r);
      // Sin tocarse (a 6 px).
      if (i + 1 < n) COMPROBAR(pose_ficha_x(n, i + 1) - pose_ficha_x(n, i) - 2 * POSE_FICHA_R >= 6);
    }
  }
  COMPROBAR(pose_ficha_x(6, 0) == -75 && pose_ficha_x(6, 5) == 75 && pose_ficha_x(1, 0) == 0);
  // Dentro de x ±50 no baja de 137.
  COMPROBAR(POSE_FICHAS_Y + POSE_FICHA_R <= POSE_LIMITE_Y);
  // El lado, bajo la moneda (su tinta llega a +57) y sobre las fichas, con aire.
  for (const char *s : {"CARA", "CRUZ", "HEADS", "TAILS"}) {
    const Caja c = caja_tinta(montserrat_texto_24, s, 0, POSE_MONEDA_LADO_Y);
    COMPROBAR(fuente_ancho(montserrat_texto_24, s) > 0);
    COMPROBAR(c.y0 >= 57 + 12);
    COMPROBAR(c.y1 + 12 <= POSE_FICHAS_Y - POSE_FICHA_R);
    COMPROBAR(radio_caja(c) <= POSE_LIMITE_R);
  }
  // El aviso de sin lanzar, en el mismo sitio.
  const Caja aviso = caja_tinta(montserrat_texto_24, "TOCA PARA TIRAR", 0, POSE_MONEDA_LADO_Y);
  COMPROBAR(radio_caja(aviso) <= POSE_LIMITE_R && aviso.y1 + 12 <= POSE_FICHAS_Y - POSE_FICHA_R);
  std::printf("prueba_pose_dados: las fichas de la moneda llegan a r %.1f (de %d)\n", peor_r,
              POSE_LIMITE_R);
}

int main() {
  prueba_seno();
  prueba_siluetas();
  prueba_puestos();
  prueba_numero_centrado();
  prueba_total_y_pie();
  prueba_moneda();
  return comprobar_resumen("prueba_pose_dados");
}
