// prueba_animacion_ruleta.cpp — Pruebas de ui/animacion_ruleta (QUIÉN EMPIEZA, paso 56) en el
// PC: cuántos pasos, quién se ilumina en cada uno, cuándo tocan, el final, el remate, cancelar
// y la vuelta de millis(). Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "ui/animacion_ruleta.h"

#include "comprobar.h"

static void prueba_pasos() {
  for (int n = 2; n <= 4; n++) {
    for (int d = 0; d < n; d++) {
      for (int e = 0; e < n; e++) {
        const int p = animacion_ruleta_pasos(n, d, e);
        COMPROBAR(p >= RULETA_PASOS_MIN && p <= RULETA_PASOS_MAX);
        COMPROBAR((d + p) % n == e);   // el último paso es el elegido
        const uint32_t t = animacion_ruleta_duracion_ms(p);
        COMPROBAR(t >= RULETA_DURACION_MIN_MS && t <= RULETA_DURACION_MAX_MS);
      }
    }
  }
  COMPROBAR(animacion_ruleta_pasos(2, 0, 0) == 12 && animacion_ruleta_pasos(2, 0, 1) == 13);
  COMPROBAR(animacion_ruleta_pasos(3, 2, 1) == 14);
  COMPROBAR(animacion_ruleta_pasos(4, 3, 2) == 15);
  std::printf("prueba_animacion_ruleta: de %u ms (12 pasos) a %u ms (15)\n",
              static_cast<unsigned>(animacion_ruleta_duracion_ms(12)),
              static_cast<unsigned>(animacion_ruleta_duracion_ms(15)));
}

// Recorre un giro entero en pasos de 1 ms, como loop(), y comprueba lo que va saliendo.
static void recorrer(int n, int d, int e, uint32_t inicio) {
  AnimacionRuleta a;
  a.empezar(inicio, n, d, e);
  const int pasos = a.pasos();
  int nuevos = 0, terminas = 0, remates = 0, anterior = d;
  uint32_t antes_t = 0;
  bool ok_orden = true, ok_largo = true, ok_repite = true;
  for (uint32_t t = 0; t < a.duracion() + 400; t++) {
    const uint32_t ahora = inicio + t;
    if (a.termina(ahora)) {
      terminas++;
      COMPROBAR(t == a.duracion());
      COMPROBAR(a.indicado(ahora) == e);
    } else if (a.fotograma_nuevo(ahora)) {
      nuevos++;
      const int j = a.indicado(ahora);
      if (j != (anterior + 1) % n) ok_orden = false;   // de uno en uno, en orden
      if (j == anterior) ok_repite = false;
      if (nuevos > 1 && t - antes_t < 45) ok_largo = false;
      anterior = j;
      antes_t = t;
    } else if (a.termina_remate(ahora)) {
      remates++;
      COMPROBAR(t == a.duracion() + ANIMACION_TIRADA_REMATE_MS);
    }
  }
  COMPROBAR(nuevos == pasos - 1);   // un clic por paso falso
  COMPROBAR(terminas == 1 && remates == 1);
  COMPROBAR(ok_orden && ok_largo && ok_repite);
  COMPROBAR((anterior + 1) % n == e);   // tras el último falso, el elegido
  COMPROBAR(!a.activa() && !a.rematando());
}

static void prueba_recorrido() {
  for (int n = 2; n <= 4; n++) {
    for (int d = 0; d < n; d++) {
      for (int e = 0; e < n; e++) recorrer(n, d, e, 1000);
    }
  }
  // Con millis() a punto de dar la vuelta.
  recorrer(4, 3, 1, 0xFFFFFFFFu - 700);
}

static void prueba_frena() {
  // Cada paso falso dura al menos lo que el anterior, y el primero sale justo al empezar.
  AnimacionRuleta a;
  a.empezar(0, 4, 3, 2);
  COMPROBAR(a.fotograma_nuevo(0));
  COMPROBAR(a.paso(0) == 1 && a.indicado(0) == 0);
  COMPROBAR(!a.fotograma_nuevo(0));
  uint32_t ultimo_inicio = 0, ultimo_largo = 0;
  int k_antes = 1;
  bool frena = true;
  for (uint32_t t = 1; t < a.duracion(); t++) {
    const int k = a.paso(t);
    if (k != k_antes) {
      const uint32_t largo = t - ultimo_inicio;
      if (largo < ultimo_largo) frena = false;
      ultimo_largo = largo;
      ultimo_inicio = t;
      k_antes = k;
    }
  }
  COMPROBAR(frena);
  COMPROBAR(k_antes == a.pasos() - 1);
  COMPROBAR(a.duracion() - ultimo_inicio == RULETA_PASO_MS[0]);   // la espera final, la más larga
}

static void prueba_retraso_y_cancelar() {
  AnimacionRuleta a;
  a.empezar(0, 3, 0, 1);
  COMPROBAR(a.fotograma_nuevo(0));
  // loop() se retrasa 700 ms: un solo fotograma nuevo para el que toque.
  COMPROBAR(a.fotograma_nuevo(700));
  COMPROBAR(!a.fotograma_nuevo(701));
  // Muy tarde: termina directamente (sin fotogramas pasado el final).
  COMPROBAR(!a.fotograma_nuevo(a.duracion() + 50));
  COMPROBAR(a.termina(a.duracion() + 50));
  COMPROBAR(!a.termina(a.duracion() + 51));
  COMPROBAR(a.rematando());
  // Cancelar a mitad: nada más.
  a.empezar(5000, 4, 0, 3);
  COMPROBAR(a.fotograma_nuevo(5000));
  a.cancelar();
  COMPROBAR(!a.activa() && !a.rematando());
  COMPROBAR(!a.fotograma_nuevo(5100) && !a.termina(9000) && !a.termina_remate(9000));
  // Volver a empezar a mitad del remate lo corta.
  a.empezar(0, 2, 0, 1);
  COMPROBAR(a.termina(a.duracion()));
  a.empezar(a.duracion() + 10, 2, 1, 0);
  COMPROBAR(!a.rematando() && a.activa());
}

static void prueba_pose() {
  Sorteo s;
  s.empezar(4);
  AnimacionRuleta a;
  PoseRuleta p = pose_ruleta(a, 0, s);
  COMPROBAR(p.indicado == -1 && !p.girando && !p.destello);
  s.mover(1);   // J1 a mano
  p = pose_ruleta(a, 0, s);
  COMPROBAR(p.indicado == 0 && !p.girando);
  s.sortear(nullptr);   // J1 otra vez: desde 0
  a.empezar(100, s.jugadores(), s.desde(), s.elegido());
  p = pose_ruleta(a, 100, s);
  COMPROBAR(p.girando && p.indicado == 1 && !p.destello);
  COMPROBAR(a.termina(100 + a.duracion()));
  s.visto();
  p = pose_ruleta(a, 100 + a.duracion(), s);
  COMPROBAR(!p.girando && p.destello && p.indicado == 0);
  COMPROBAR(a.termina_remate(100 + a.duracion() + ANIMACION_TIRADA_REMATE_MS));
  p = pose_ruleta(a, 100 + a.duracion() + ANIMACION_TIRADA_REMATE_MS, s);
  COMPROBAR(!p.destello && p.indicado == 0);
}

// Paso 57.9: con la máscara, el giro solo pasa por los que juegan y para en el elegido.
static void prueba_mascara() {
  for (int d = 0; d < 4; d++) {
    for (int e : {0, 2, 3}) {
      if (d == 1) continue;
      AnimacionRuleta a;
      a.empezar(0, 4, d, e, 0b1101);
      COMPROBAR(a.pasos() >= RULETA_PASOS_MIN && a.pasos() <= RULETA_PASOS_MAX);
      COMPROBAR(a.pasos() == animacion_ruleta_pasos(4, d, e, 0b1101));
      for (uint32_t t = 0; t < a.duracion(); t += 5) COMPROBAR(a.indicado(t) != 1);
      COMPROBAR(a.termina(a.duracion()) && a.indicado(a.duracion()) == e);
    }
  }
  // Con todos, lo de siempre.
  for (int d = 0; d < 4; d++) {
    for (int e = 0; e < 4; e++) {
      COMPROBAR(animacion_ruleta_pasos(4, d, e, SORTEO_TODOS) == animacion_ruleta_pasos(4, d, e));
    }
  }
}

int main() {
  prueba_pasos();
  prueba_recorrido();
  prueba_frena();
  prueba_retraso_y_cancelar();
  prueba_pose();
  prueba_mascara();
    return comprobar_resumen("prueba_animacion_ruleta");
}
