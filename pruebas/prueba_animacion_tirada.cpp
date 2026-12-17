// prueba_animacion_tirada.cpp — Pruebas de ui/animacion_tirada en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "ui/animacion_tirada.h"

#include "comprobar.h"

static constexpr int N = ANIMACION_TIRADA_FOTOGRAMAS;
static constexpr int ULTIMO = N - 1;
static constexpr uint32_t REMATE = ANIMACION_TIRADA_REMATE_MS;
static constexpr RitmoTirada RITMOS[] = {RitmoTirada::Constante, RitmoTirada::Frenando};

static uint32_t duracion(RitmoTirada r) {
  return animacion_tirada_duracion_ms(r);
}

static uint32_t inicio(RitmoTirada r, int k) {
  return animacion_tirada_inicio_ms(r, k);
}

static void prueba_constantes() {
  COMPROBAR(N == 8);
  // El dado, como desde el paso 15: 8 × 60 = 480 ms. La moneda frena: 570 ms.
  COMPROBAR(duracion(RitmoTirada::Constante) == 480);
  COMPROBAR(duracion(RitmoTirada::Frenando) == 570);
  for (int k = 0; k < N; k++) {
    COMPROBAR(animacion_tirada_paso_ms(RitmoTirada::Constante, k) == 60);
    // Más que la pausa entre clics de la háptica (40 ms), o se saltaría clics.
    COMPROBAR(animacion_tirada_paso_ms(RitmoTirada::Frenando, k) > 40);
    if (k > 0) {
      // Frena: cada fotograma al menos tan largo como el anterior.
      COMPROBAR(animacion_tirada_paso_ms(RitmoTirada::Frenando, k) >=
                animacion_tirada_paso_ms(RitmoTirada::Frenando, k - 1));
    }
  }
  for (RitmoTirada r : RITMOS) {
    // Fuera de rango, 0.
    COMPROBAR(animacion_tirada_paso_ms(r, -1) == 0);
    COMPROBAR(animacion_tirada_paso_ms(r, N) == 0);
    // inicio_ms: 0 al principio, la duración al final (y acotado).
    COMPROBAR(inicio(r, 0) == 0);
    COMPROBAR(inicio(r, N) == duracion(r));
    COMPROBAR(inicio(r, N + 5) == duracion(r));
    COMPROBAR(inicio(r, -3) == 0);
    for (int k = 0; k < N; k++) {
      COMPROBAR(inicio(r, k + 1) == inicio(r, k) + animacion_tirada_paso_ms(r, k));
    }
  }
  COMPROBAR(inicio(RitmoTirada::Frenando, 1) == 45);
  COMPROBAR(inicio(RitmoTirada::Frenando, 7) == 455);
}

static void prueba_fotograma_en() {
  for (RitmoTirada r : RITMOS) {
    COMPROBAR(animacion_tirada_fotograma_en(r, 0) == 0);
    for (int k = 0; k < N; k++) {
      // En los bordes de cada fotograma.
      COMPROBAR(animacion_tirada_fotograma_en(r, inicio(r, k)) == k);
      COMPROBAR(animacion_tirada_fotograma_en(r, inicio(r, k + 1) - 1) == k);
    }
    // Pasado el final, el último.
    COMPROBAR(animacion_tirada_fotograma_en(r, duracion(r)) == ULTIMO);
    COMPROBAR(animacion_tirada_fotograma_en(r, 10 * duracion(r)) == ULTIMO);
    COMPROBAR(animacion_tirada_fotograma_en(r, UINT32_MAX) == ULTIMO);
  }
  COMPROBAR(animacion_tirada_fotograma_en(RitmoTirada::Frenando, 44) == 0);
  COMPROBAR(animacion_tirada_fotograma_en(RitmoTirada::Frenando, 45) == 1);
  COMPROBAR(animacion_tirada_fotograma_en(RitmoTirada::Constante, 59) == 0);
  COMPROBAR(animacion_tirada_fotograma_en(RitmoTirada::Constante, 60) == 1);
}

static void prueba_sin_empezar() {
  AnimacionTirada a;
  COMPROBAR(!a.activa());
  COMPROBAR(!a.rematando());
  COMPROBAR(a.ritmo() == RitmoTirada::Constante);
  COMPROBAR(a.fotograma(0) == -1);
  COMPROBAR(!a.fotograma_nuevo(0));
  COMPROBAR(!a.termina(0));
  COMPROBAR(!a.termina(1000));
  COMPROBAR(!a.termina(UINT32_MAX));
  COMPROBAR(!a.termina_remate(1000));
  COMPROBAR(!a.termina_remate(UINT32_MAX));
}

static void prueba_fotogramas() {
  for (RitmoTirada r : RITMOS) {
    AnimacionTirada a;
    a.empezar(1000, r);
    COMPROBAR(a.activa());
    COMPROBAR(a.ritmo() == r);
    COMPROBAR(a.duracion() == duracion(r));
    COMPROBAR(a.transcurrido(1000 + 37) == 37);
    COMPROBAR(a.fotograma(1000) == 0);
    for (int k = 0; k < N; k++) {
      COMPROBAR(a.fotograma(1000 + inicio(r, k)) == k);
      COMPROBAR(a.fotograma(1000 + inicio(r, k + 1) - 1) == k);
    }
    // Pasado el final, el último hasta que se llame a termina().
    COMPROBAR(a.fotograma(1000 + duracion(r)) == ULTIMO);
    COMPROBAR(a.fotograma(1000 + 10 * duracion(r)) == ULTIMO);
    COMPROBAR(a.activa());
  }
}

static void prueba_fotograma_nuevo() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    // Cada fotograma da true una sola vez, aunque se pregunte en cada vuelta de loop(),
    // y en orden: muestreando cada 1 ms y cada 5 ms.
    for (uint32_t cada : {1u, 5u}) {
      AnimacionTirada a;
      a.empezar(0, r);
      int nuevos = 0;
      bool en_orden = true;
      for (uint32_t t = 0; t < d + 50; t += cada) {
        if (a.fotograma_nuevo(t)) {
          if (a.fotograma(t) != nuevos) en_orden = false;
          nuevos++;
        }
      }
      COMPROBAR(nuevos == N);
      COMPROBAR(en_orden);
    }

    // El 0 sale justo al empezar, y no otra vez.
    AnimacionTirada a;
    a.empezar(0, r);
    COMPROBAR(a.fotograma_nuevo(0));
    COMPROBAR(!a.fotograma_nuevo(1));
    COMPROBAR(!a.fotograma_nuevo(inicio(r, 1) - 1));
    COMPROBAR(a.fotograma_nuevo(inicio(r, 1)));
    COMPROBAR(!a.fotograma_nuevo(inicio(r, 1)));
    // Si loop() se retrasa y se salta fotogramas, una sola vez para el que toque.
    COMPROBAR(a.fotograma_nuevo(inicio(r, 4) + 10));
    COMPROBAR(a.fotograma(inicio(r, 4) + 10) == 4);
    COMPROBAR(!a.fotograma_nuevo(inicio(r, 5) - 1));
    // Pasado el final ya no hay fotogramas nuevos: es cosa de termina().
    COMPROBAR(!a.fotograma_nuevo(d));
  }
}

static void prueba_termina() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    AnimacionTirada a;
    a.empezar(500, r);
    COMPROBAR(!a.termina(500));
    COMPROBAR(!a.termina(500 + d - 1));
    COMPROBAR(a.activa());
    COMPROBAR(!a.rematando());
    // A su tiempo, y una sola vez.
    COMPROBAR(a.termina(500 + d));
    COMPROBAR(!a.activa());
    COMPROBAR(!a.termina(500 + d));
    COMPROBAR(!a.termina(500 + 2 * d));
    COMPROBAR(a.fotograma(500 + d) == -1);
    COMPROBAR(!a.fotograma_nuevo(500 + d));

    // Si loop() mira tarde, también termina (una vez).
    a.empezar(10000, r);
    COMPROBAR(a.termina(10000 + 5 * d));
    COMPROBAR(!a.termina(10000 + 5 * d + 1));
  }
}

static void prueba_remate() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    AnimacionTirada a;
    a.empezar(0, r);
    COMPROBAR(!a.termina_remate(d + REMATE));   // aún no ha terminado: no hay remate
    COMPROBAR(a.termina(d));
    COMPROBAR(a.rematando());
    COMPROBAR(!a.termina_remate(d));
    COMPROBAR(!a.termina_remate(d + REMATE - 1));
    COMPROBAR(a.rematando());
    // A su tiempo, y una sola vez.
    COMPROBAR(a.termina_remate(d + REMATE));
    COMPROBAR(!a.rematando());
    COMPROBAR(!a.termina_remate(d + REMATE));
    COMPROBAR(!a.termina_remate(d + 10 * REMATE));

    // Cancelar durante el remate lo corta.
    a.empezar(0, r);
    COMPROBAR(a.termina(d));
    a.cancelar();
    COMPROBAR(!a.rematando());
    COMPROBAR(!a.termina_remate(d + REMATE));

    // Volver a tirar durante el remate también: empieza otra animación.
    a.empezar(0, r);
    COMPROBAR(a.termina(d));
    a.empezar(d + 30, r);
    COMPROBAR(!a.rematando());
    COMPROBAR(a.activa());
    COMPROBAR(!a.termina_remate(d + REMATE));   // ni el remate viejo
    COMPROBAR(a.termina(d + 30 + d));
    COMPROBAR(a.termina_remate(d + 30 + d + REMATE));
  }
}

static void prueba_cancelar() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    AnimacionTirada a;
    a.empezar(0, r);
    COMPROBAR(a.fotograma_nuevo(0));
    a.cancelar();   // p. ej. pulsación larga a mitad: se sale de la pantalla
    COMPROBAR(!a.activa());
    COMPROBAR(!a.rematando());
    COMPROBAR(a.fotograma(inicio(r, 1)) == -1);
    COMPROBAR(!a.fotograma_nuevo(inicio(r, 1)));
    COMPROBAR(!a.termina(d));                  // ni doble toque tardío
    COMPROBAR(!a.termina_remate(d + REMATE));  // ni remate
    a.cancelar();                              // cancelar sin estar activa no hace nada
    COMPROBAR(!a.activa());
    // Tras cancelar, empezar funciona como siempre.
    a.empezar(5000, r);
    COMPROBAR(a.fotograma_nuevo(5000));
    COMPROBAR(a.termina(5000 + d));
  }
}

static void prueba_empezar_a_mitad() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    const uint32_t mitad = inicio(r, 3) + 7;
    // Tocar durante la animación: vuelve al fotograma 0 y el final se retrasa.
    AnimacionTirada a;
    a.empezar(0, r);
    COMPROBAR(a.fotograma_nuevo(0));
    COMPROBAR(a.fotograma_nuevo(inicio(r, 3)));
    a.empezar(mitad, r);
    COMPROBAR(a.fotograma(mitad) == 0);
    COMPROBAR(a.fotograma_nuevo(mitad));   // el 0 vuelve a salir (con su clic)
    COMPROBAR(!a.fotograma_nuevo(mitad + 1));
    COMPROBAR(!a.termina(d));              // ya no acaba cuando iba a acabar
    COMPROBAR(!a.termina(mitad + d - 1));
    COMPROBAR(a.termina(mitad + d));
    COMPROBAR(!a.activa());
  }
}

static void prueba_vuelta_de_millis() {
  for (RitmoTirada r : RITMOS) {
    const uint32_t d = duracion(r);
    // millis() da la vuelta a los ~49 días: se empieza justo antes y acaba después.
    AnimacionTirada a;
    const uint32_t antes = UINT32_MAX - 100;   // a 101 ms de la vuelta
    a.empezar(antes, r);
    COMPROBAR(a.fotograma_nuevo(antes));
    COMPROBAR(a.fotograma(UINT32_MAX) == animacion_tirada_fotograma_en(r, 100));
    COMPROBAR(a.fotograma(0) == animacion_tirada_fotograma_en(r, 101));   // ya ha dado la vuelta
    COMPROBAR(a.transcurrido(0) == 101);
    COMPROBAR(a.fotograma_nuevo(0));
    COMPROBAR(a.fotograma(d - 102) == ULTIMO);   // d - 1 ms
    COMPROBAR(!a.termina(d - 102));
    COMPROBAR(a.termina(d - 101));               // d justos
    COMPROBAR(!a.activa());
    COMPROBAR(!a.termina_remate(d - 101 + REMATE - 1));
    COMPROBAR(a.termina_remate(d - 101 + REMATE));
  }
}

int main() {
  prueba_constantes();
  prueba_fotograma_en();
  prueba_sin_empezar();
  prueba_fotogramas();
  prueba_fotograma_nuevo();
  prueba_termina();
  prueba_remate();
  prueba_cancelar();
  prueba_empezar_a_mitad();
  prueba_vuelta_de_millis();

  return comprobar_resumen("prueba_animacion_tirada");
}
