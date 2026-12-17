// prueba_pose_tirada.cpp — Pruebas de ui/pose_tirada (la moneda que gira y el dado que
// rueda) en el PC, sin framework. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "ui/animacion_tirada.h"
#include "ui/herramientas.h"
#include "ui/pose_tirada.h"

#include "comprobar.h"

static constexpr int N = ANIMACION_TIRADA_FOTOGRAMAS;
static constexpr RitmoTirada RITMOS[] = {RitmoTirada::Constante, RitmoTirada::Frenando};
static constexpr LadoMoneda LADOS[] = {LadoMoneda::Cara, LadoMoneda::Cruz};

static uint32_t duracion(RitmoTirada r) {
  return animacion_tirada_duracion_ms(r);
}

static void prueba_coseno() {
  COMPROBAR(pose_coseno_256(0) == 256);
  COMPROBAR(pose_coseno_256(512) == 0);
  COMPROBAR(pose_coseno_256(1024) == 256);
  // Fuera de rango, acotado.
  COMPROBAR(pose_coseno_256(-50) == 256);
  COMPROBAR(pose_coseno_256(5000) == 256);
  int previo = 257;
  bool no_crece = true;
  for (int f = 0; f <= 1024; f++) {
    const int c = pose_coseno_256(f);
    // Simétrico respecto a 512 (media vuelta: de normal a de canto y otra vez a normal).
    COMPROBAR(c == pose_coseno_256(1024 - f));
    // A 1 de 256 · |cos| de verdad, como mucho.
    const double real = 256.0 * std::fabs(std::cos(M_PI * f / 1024.0));
    COMPROBAR(std::fabs(c - real) <= 1.0);
    if (f <= 512) {
      if (c > previo) no_crece = false;
      previo = c;
    }
  }
  COMPROBAR(no_crece);
}

static void prueba_escala() {
  for (RitmoTirada r : RITMOS) {
    for (LadoMoneda lado : LADOS) {
      for (int k = 0; k < N; k++) {
        const uint32_t inicio = animacion_tirada_inicio_ms(r, k);
        const uint32_t paso = animacion_tirada_paso_ms(r, k);
        // Al empezar cada fotograma, a tamaño normal; a mitad, de canto.
        COMPROBAR(pose_moneda_girando(r, inicio, lado).moneda_escala == POSE_ESCALA_NORMAL);
        COMPROBAR(pose_moneda_girando(r, inicio + paso / 2, lado).moneda_escala <= 16);
      }
      bool en_rango = true;
      for (uint32_t t = 0; t <= duracion(r) + 20; t++) {
        const int e = pose_moneda_girando(r, t, lado).moneda_escala;
        if (e < POSE_ESCALA_MIN || e > POSE_ESCALA_NORMAL) en_rango = false;
      }
      COMPROBAR(en_rango);
      COMPROBAR(pose_moneda_girando(r, duracion(r), lado).moneda_escala == POSE_ESCALA_NORMAL);
    }
  }
}

static void prueba_cara() {
  for (RitmoTirada r : RITMOS) {
    for (LadoMoneda lado : LADOS) {
      const TextosTirada final = moneda_textos(true, lado, UltimasTiradas(), 0, Idioma::Es);
      // Al empezar cada fotograma, la cara de sus textos (la que da tirada_fotograma()).
      for (int k = 0; k < N; k++) {
        const uint32_t inicio = animacion_tirada_inicio_ms(r, k);
        COMPROBAR(pose_moneda_girando(r, inicio, lado).moneda_cara ==
                  tirada_fotograma(final, k).cara);
      }
      // Cambia de cara una vez por fotograma (de canto, a mitad): 8 veces en total.
      int cambios = 0;
      LadoMoneda antes = pose_moneda_girando(r, 0, lado).moneda_cara;
      for (uint32_t t = 1; t <= duracion(r); t++) {
        const LadoMoneda ahora = pose_moneda_girando(r, t, lado).moneda_cara;
        if (ahora != antes) cambios++;
        antes = ahora;
      }
      COMPROBAR(cambios == N);
      // Acaba enseñando lo que ha salido: ya en la segunda mitad del último fotograma.
      COMPROBAR(pose_moneda_girando(r, duracion(r) - 1, lado).moneda_cara == lado);
      COMPROBAR(pose_moneda_girando(r, duracion(r), lado).moneda_cara == lado);
    }
  }
}

static void prueba_salto() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    bool acotado = true;
    for (uint32_t t = 0; t <= d + 20; t++) {
      const int dy = pose_moneda_girando(r, t, LadoMoneda::Cara).moneda_dy;
      if (dy > 0 || dy < -POSE_SALTO_PX) acotado = false;
    }
    COMPROBAR(acotado);
    COMPROBAR(pose_moneda_girando(r, 0, LadoMoneda::Cara).moneda_dy == 0);
    COMPROBAR(pose_moneda_girando(r, d, LadoMoneda::Cara).moneda_dy == 0);
    COMPROBAR(pose_moneda_girando(r, d / 2, LadoMoneda::Cara).moneda_dy == -POSE_SALTO_PX);
  }
}

static void prueba_cometa() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    COMPROBAR(pose_avance_1024(r, 0) == 0);
    COMPROBAR(pose_avance_1024(r, d) == 1024);
    COMPROBAR(pose_avance_1024(r, d + 100) == 1024);
    // Cada fotograma cuenta lo mismo, dure lo que dure.
    COMPROBAR(pose_avance_1024(r, animacion_tirada_inicio_ms(r, 4)) == 512);

    const PoseTirada p0 = pose_moneda_girando(r, 0, LadoMoneda::Cara);
    COMPROBAR(p0.cometa_visible);
    COMPROBAR(p0.cometa_inicio == POSE_ANILLO_INICIO);
    COMPROBAR(pose_moneda_girando(r, d, LadoMoneda::Cara).cometa_fin == POSE_ANILLO_FIN);
    bool en_anillo = true;
    bool largo = true;
    bool no_decrece = true;
    bool sin_saltos = true;
    bool sin_destello = true;
    int previo = POSE_ANILLO_INICIO;
    for (uint32_t t = 0; t <= d + 20; t++) {
      const PoseTirada p = pose_moneda_girando(r, t, LadoMoneda::Cruz);
      if (p.cometa_inicio < POSE_ANILLO_INICIO || p.cometa_fin > POSE_ANILLO_FIN) {
        en_anillo = false;
      }
      if (p.cometa_fin - p.cometa_inicio != POSE_COMETA_GRADOS) largo = false;
      if (p.cometa_inicio < previo) no_decrece = false;
      if (!p.cometa_visible) en_anillo = false;
      if (p.destello) sin_destello = false;
      previo = p.cometa_inicio;
    }
    // Lo que avanza entre dos refrescos de LVGL (cada 33 ms): poco, para que no salte.
    for (uint32_t t = 0; t + 33 <= d; t++) {
      const int a = pose_moneda_girando(r, t, LadoMoneda::Cara).cometa_inicio;
      const int b = pose_moneda_girando(r, t + 33, LadoMoneda::Cara).cometa_inicio;
      if (b - a > 30) sin_saltos = false;
    }
    COMPROBAR(en_anillo);
    COMPROBAR(largo);
    COMPROBAR(no_decrece);
    COMPROBAR(sin_saltos);
    COMPROBAR(sin_destello);
  }
}

static void prueba_reposo() {
  for (LadoMoneda l : LADOS) {
    const PoseTirada esperada = {POSE_ESCALA_NORMAL, l, 0, false, POSE_ANILLO_INICIO,
                                 POSE_ANILLO_INICIO + POSE_COMETA_GRADOS, false, 0, 0};
    COMPROBAR(pose_reposo(l) == esperada);
  }
  COMPROBAR(!(pose_reposo(LadoMoneda::Cara) == pose_reposo(LadoMoneda::Cruz)));
}

static void prueba_con_animacion() {
  for (RitmoTirada r : RITMOS) {
    for (LadoMoneda lado : LADOS) {
      const uint32_t d = duracion(r);
      const uint32_t t0 = 1000;
      AnimacionTirada a;
      // Sin empezar, en reposo.
      COMPROBAR(pose_moneda(a, t0, lado) == pose_reposo(lado));

      a.empezar(t0, r);
      bool girando = true;
      for (uint32_t t = 0; t < d; t++) {
        const PoseTirada p = pose_moneda(a, t0 + t, lado);
        if (p.destello || !(p == pose_moneda_girando(r, t, lado))) girando = false;
      }
      COMPROBAR(girando);
      // Si loop() aún no ha llamado a termina(), la pose final (no se pasa de ella).
      COMPROBAR(pose_moneda(a, t0 + d + 40, lado) == pose_moneda_girando(r, d, lado));

      // Al terminar, el remate: en reposo con destello.
      COMPROBAR(a.termina(t0 + d));
      PoseTirada esperada = pose_reposo(lado);
      esperada.destello = true;
      COMPROBAR(pose_moneda(a, t0 + d, lado) == esperada);
      COMPROBAR(pose_moneda(a, t0 + d + ANIMACION_TIRADA_REMATE_MS - 1, lado) == esperada);
      // Al acabar el remate, en reposo sin destello.
      COMPROBAR(a.termina_remate(t0 + d + ANIMACION_TIRADA_REMATE_MS));
      COMPROBAR(pose_moneda(a, t0 + d + ANIMACION_TIRADA_REMATE_MS, lado) == pose_reposo(lado));

      // Cancelar a mitad (salir de la pantalla): en reposo.
      a.empezar(t0, r);
      a.cancelar();
      COMPROBAR(pose_moneda(a, t0 + d / 2, lado) == pose_reposo(lado));

      // Volver a tirar durante el remate quita el destello: gira otra vez.
      a.empezar(t0, r);
      COMPROBAR(a.termina(t0 + d));
      COMPROBAR(pose_moneda(a, t0 + d + 10, lado).destello);
      a.empezar(t0 + d + 20, r);
      const PoseTirada p = pose_moneda(a, t0 + d + 20, lado);
      COMPROBAR(!p.destello);
      COMPROBAR(p.cometa_visible);
    }
  }
}

static void prueba_nivel() {
  // Los extremos: entera y de canto.
  COMPROBAR(pose_moneda_nivel(POSE_ESCALA_NORMAL) == 0);
  COMPROBAR(pose_moneda_nivel(POSE_ESCALA_MIN) == POSE_MONEDA_NIVELES - 1);
  COMPROBAR(pose_moneda_nivel(0) == POSE_MONEDA_NIVELES - 1);
  // Cada ancho se pinta con el nivel cuyo ancho (256 · cos de su ángulo) se le parece
  // más (sin contar los empates, a medio camino, que pueden ir a cualquiera de los dos).
  double ancho[POSE_MONEDA_NIVELES];
  for (int n = 0; n < POSE_MONEDA_NIVELES; n++) {
    ancho[n] = 256.0 * std::cos(M_PI * POSE_MONEDA_NIVEL_GRADOS[n] / 180.0);
  }
  bool cercano = true;
  bool no_baja = true;
  int previo = POSE_MONEDA_NIVELES - 1;
  for (int e = 0; e <= POSE_ESCALA_NORMAL; e++) {
    const int n = pose_moneda_nivel(e);
    for (int m = 0; m < POSE_MONEDA_NIVELES; m++) {
      if (std::fabs(e - ancho[m]) + 1.0 < std::fabs(e - ancho[n])) cercano = false;
    }
    // Al ensanchar, el nivel no sube (hacia de canto).
    if (n > previo) no_baja = false;
    previo = n;
  }
  COMPROBAR(cercano);
  COMPROBAR(no_baja);
  // Mientras gira, el nivel es el de su ancho; en reposo, la entera.
  for (RitmoTirada r : RITMOS) {
    bool casa = true;
    for (uint32_t t = 0; t <= duracion(r); t++) {
      const PoseTirada p = pose_moneda_girando(r, t, LadoMoneda::Cara);
      if (p.moneda_nivel != pose_moneda_nivel(p.moneda_escala)) casa = false;
    }
    COMPROBAR(casa);
    // A mitad de cada fotograma pasa por el de canto.
    for (int k = 0; k < N; k++) {
      const uint32_t mitad = animacion_tirada_inicio_ms(r, k) + animacion_tirada_paso_ms(r, k) / 2;
      COMPROBAR(pose_moneda_girando(r, mitad, LadoMoneda::Cara).moneda_nivel ==
                POSE_MONEDA_NIVELES - 1);
    }
  }
  COMPROBAR(pose_reposo(LadoMoneda::Cruz).moneda_nivel == 0);
}

static constexpr TipoDado DADOS[] = {TipoDado::D4,  TipoDado::D6,  TipoDado::D8,
                                     TipoDado::D10, TipoDado::D12, TipoDado::D20};

static void prueba_dado() {
  static_assert(pose_dado_muescas_por_tirada() == 12, "12 muescas por tirada");
  for (TipoDado d : DADOS) {
    const int muescas = POSE_DADO_MUESCAS[dado_indice(d)];
    COMPROBAR(pose_dado_muescas_por_tirada() % muescas == 0);
    for (RitmoTirada r : RITMOS) {
      const uint32_t dur = duracion(r);
      // Muesca 0 al empezar, al acabar y después.
      COMPROBAR(pose_dado_girando(r, 0, d).dado_muesca == 0);
      COMPROBAR(pose_dado_girando(r, dur, d).dado_muesca == 0);
      COMPROBAR(pose_dado_girando(r, dur + 50, d).dado_muesca == 0);
      // Siempre en rango, nunca retrocede (contando las vueltas) y da 12 muescas: al
      // principio de cada fotograma, las de los anteriores.
      bool en_rango = true;
      bool avanza = true;
      int total = 0;
      int previa = 0;
      for (uint32_t t = 0; t < dur; t++) {
        const int m = pose_dado_girando(r, t, d).dado_muesca;
        if (m < 0 || m >= muescas) en_rango = false;
        const int salto = ((m - previa) % muescas + muescas) % muescas;
        if (salto > 1) avanza = false;   // de ms en ms, como mucho una muesca (sin saltos)
        total += salto;
        previa = m;
      }
      total += ((0 - previa) % muescas + muescas) % muescas;   // la última, al acabar
      COMPROBAR(en_rango);
      COMPROBAR(avanza);
      COMPROBAR(total == pose_dado_muescas_por_tirada());
      int antes = 0;
      for (int k = 0; k < N; k++) {
        COMPROBAR(pose_dado_girando(r, animacion_tirada_inicio_ms(r, k), d).dado_muesca ==
                  antes % muescas);
        antes += POSE_DADO_MUESCAS_POR_FOTOGRAMA[k];
      }
      // El cometa, como el de la moneda; sin salto ni destello mientras rueda; la moneda,
      // en reposo.
      bool como_moneda = true;
      for (uint32_t t = 0; t <= dur + 20; t++) {
        const PoseTirada p = pose_dado_girando(r, t, d);
        const PoseTirada m = pose_moneda_girando(r, t, LadoMoneda::Cara);
        if (p.cometa_visible != m.cometa_visible || p.cometa_inicio != m.cometa_inicio ||
            p.cometa_fin != m.cometa_fin || p.destello || p.moneda_dy != 0 ||
            p.moneda_escala != POSE_ESCALA_NORMAL || p.moneda_nivel != 0) {
          como_moneda = false;
        }
      }
      COMPROBAR(como_moneda);
    }
  }
  // Con la animación: rueda, remata con destello y vuelve al reposo.
  const uint32_t t0 = 500;
  const RitmoTirada r = RitmoTirada::Frenando;
  const uint32_t dur = duracion(r);
  AnimacionTirada a;
  COMPROBAR(pose_dado(a, t0, TipoDado::D20) == pose_reposo(LadoMoneda::Cara));
  a.empezar(t0, r);
  COMPROBAR(pose_dado(a, t0 + 60, TipoDado::D8) == pose_dado_girando(r, 60, TipoDado::D8));
  COMPROBAR(pose_dado(a, t0 + dur + 30, TipoDado::D8) == pose_dado_girando(r, dur, TipoDado::D8));
  COMPROBAR(a.termina(t0 + dur));
  PoseTirada esperada = pose_reposo(LadoMoneda::Cara);
  esperada.destello = true;
  COMPROBAR(pose_dado(a, t0 + dur + 10, TipoDado::D8) == esperada);
  COMPROBAR(a.termina_remate(t0 + dur + ANIMACION_TIRADA_REMATE_MS));
  COMPROBAR(pose_dado(a, t0 + dur + ANIMACION_TIRADA_REMATE_MS, TipoDado::D8) ==
            pose_reposo(LadoMoneda::Cara));
}

int main() {
  prueba_coseno();
  prueba_escala();
  prueba_cara();
  prueba_salto();
  prueba_cometa();
  prueba_reposo();
  prueba_con_animacion();
  prueba_nivel();
  prueba_dado();

  return comprobar_resumen("prueba_pose_tirada");
}
