// animacion_tirada.h — Cuándo toca cada fotograma de la animación del dado y la moneda,
// sin LVGL ni Arduino.
// Al tirar, el resultado ya está decidido (lo decide el gestor al tocar); la animación
// es solo presentación: durante ANIMACION_TIRADA_FOTOGRAMAS fotogramas salen valores
// falsos ("traqueteo", un clic por fotograma) y al final el resultado de verdad, con un
// doble toque. Qué valor falso sale en cada fotograma lo dice herramientas
// (tirada_fotograma); aquí solo se lleva el tiempo.
// Hay dos ritmos (RitmoTirada): Constante (8 de 60 ms, el del dado de los pasos 15 a
// 20) y Frenando: empieza rápida y cada fotograma dura algo más, como un dado o una
// moneda que pierden fuerza. Desde el paso 21 el dado y la moneda usan Frenando;
// Constante se queda (sus pruebas lo siguen midiendo). Tras el final queda un remate
// corto (ANIMACION_TIRADA_REMATE_MS) en el que la vista puede lucir el resultado (el
// destello del anillo, ver pose_tirada.h).
// Como GuardadoDiferido, no espera ni bloquea: el tiempo llega como un número (millis()
// en el .ino) y loop() pregunta en cada vuelta si toca algo. Así la rueda y el táctil se
// siguen atendiendo durante la animación, y se puede probar en el PC (pruebas/).
//
// Uso desde loop(), en cada vuelta:
//   if (animacion.termina(ahora))             -> pintar el resultado, doble toque
//   else if (animacion.fotograma_nuevo(ahora)) -> pintar fotograma(ahora), clic
//   else if (animacion.termina_remate(ahora))  -> pintar el reposo (fin del remate)
// Y empezar() al tirar (también a mitad: vuelve a empezar), cancelar() al salir.

#pragma once

#include <stdint.h>

// Cómo se reparten los fotogramas en el tiempo.
enum class RitmoTirada {
  Constante,   // todos de ANIMACION_TIRADA_PASO_MS
  Frenando,    // de ANIMACION_TIRADA_FRENANDO_MS, cada uno más largo (el dado y la moneda)
};

// Cuántos fotogramas falsos hay antes del resultado, en los dos ritmos.
constexpr int ANIMACION_TIRADA_FOTOGRAMAS = 8;
// Cuánto dura cada fotograma del ritmo Constante, en milisegundos. Tiene que ser más que
// la pausa entre clics de la háptica (HAPTICA_PAUSA_CLIC_MS, 40 ms): si no,
// haptica_clic() se salta los clics que lleguen antes y el traqueteo saldría a
// trompicones. 8 × 60 = 480 ms: el ~0,5 s que se quería, con 20 ms de margen por si una
// vuelta de loop() se retrasa (LVGL tarda en repintar).
constexpr uint32_t ANIMACION_TIRADA_PASO_MS = 60;
// Los fotogramas del ritmo Frenando: de 45 a 115 ms, 570 en total. El más corto deja 5 ms
// sobre la pausa entre clics: poco, así que no se baja de ahí (si el dibujo de un
// fotograma pasara de 5 ms, ese clic se perdería; ver el tutorial, paso 20).
constexpr uint32_t ANIMACION_TIRADA_FRENANDO_MS[ANIMACION_TIRADA_FOTOGRAMAS] = {
    45, 50, 55, 60, 70, 80, 95, 115};
// Lo que dura el remate tras el final: el resultado ya se ve y la vista puede lucirlo.
constexpr uint32_t ANIMACION_TIRADA_REMATE_MS = 100;

// Lo que dura el fotograma k (0..ANIMACION_TIRADA_FOTOGRAMAS-1) con el ritmo r; 0 fuera
// de ese rango.
constexpr uint32_t animacion_tirada_paso_ms(RitmoTirada r, int k) {
  if (k < 0 || k >= ANIMACION_TIRADA_FOTOGRAMAS) return 0;
  return r == RitmoTirada::Frenando ? ANIMACION_TIRADA_FRENANDO_MS[k] : ANIMACION_TIRADA_PASO_MS;
}

// Cuándo empieza el fotograma k, en ms desde empezar(): la suma de los anteriores. k se
// lleva a 0..ANIMACION_TIRADA_FOTOGRAMAS; con este último, el final (la duración).
constexpr uint32_t animacion_tirada_inicio_ms(RitmoTirada r, int k) {
  if (k > ANIMACION_TIRADA_FOTOGRAMAS) k = ANIMACION_TIRADA_FOTOGRAMAS;
  uint32_t t = 0;
  for (int j = 0; j < k; j++) t += animacion_tirada_paso_ms(r, j);
  return t;
}

// Lo que dura la animación entera con el ritmo r (480 ms Constante, 570 Frenando): al
// acabar sale el resultado.
constexpr uint32_t animacion_tirada_duracion_ms(RitmoTirada r) {
  return animacion_tirada_inicio_ms(r, ANIMACION_TIRADA_FOTOGRAMAS);
}

// El fotograma que toca t ms después de empezar() (0..ANIMACION_TIRADA_FOTOGRAMAS-1);
// pasado el final, el último.
constexpr int animacion_tirada_fotograma_en(RitmoTirada r, uint32_t t) {
  int k = 0;
  while (k < ANIMACION_TIRADA_FOTOGRAMAS - 1 && t >= animacion_tirada_inicio_ms(r, k + 1)) k++;
  return k;
}

class AnimacionTirada {
public:
  // Empieza (o vuelve a empezar desde el primer fotograma) en el instante ahora (ms),
  // con el ritmo r. Corta el remate de una tirada anterior.
  void empezar(uint32_t ahora, RitmoTirada r);

  // Para la animación sin terminarla: termina() ya no dará true ni habrá fotogramas
  // nuevos; tampoco remate. Para cuando se sale de la pantalla o se cambia de dado a
  // mitad.
  void cancelar();

  // true desde empezar() hasta que termina() da true o se cancela.
  bool activa() const { return activa_; }

  // true desde que termina() da true hasta que termina_remate() da true, o hasta que se
  // cancela o se vuelve a empezar.
  bool rematando() const { return rematando_; }

  // El ritmo del último empezar() (Constante si no se ha empezado nunca).
  RitmoTirada ritmo() const { return ritmo_; }

  // Lo que dura la animación con el ritmo actual (animacion_tirada_duracion_ms()).
  uint32_t duracion() const { return animacion_tirada_duracion_ms(ritmo_); }

  // ms desde el último empezar(). Resta sin signo, como en GuardadoDiferido: sigue dando
  // el tiempo pasado aunque millis() haya dado la vuelta entre empezar() y ahora.
  uint32_t transcurrido(uint32_t ahora) const { return ahora - desde_; }

  // Índice del fotograma que toca en ahora (0..ANIMACION_TIRADA_FOTOGRAMAS-1). Pasado
  // el final, el último hasta que se llame a termina(): así el resultado solo se ve
  // con el doble toque. -1 si no está activa (tirada_fotograma() lo entiende como "los
  // textos finales").
  int fotograma(uint32_t ahora) const;

  // true una sola vez por fotograma, en cuanto toca (también el 0, justo tras
  // empezar()): es cuando hay que pintarlo y dar el clic. Si loop() se retrasa y se
  // salta alguno, da true una vez para el que toque ahora. Pasado el final, false (eso
  // es cosa de termina()).
  bool fotograma_nuevo(uint32_t ahora);

  // true una sola vez, cuando han pasado duracion() ms desde empezar(): hay que pintar
  // el resultado y dar el doble toque. Después ya no está activa y empieza el remate.
  bool termina(uint32_t ahora);

  // true una sola vez, cuando acaba el remate: ANIMACION_TIRADA_REMATE_MS después del
  // final (duracion() + REMATE desde empezar()). Hay que pintar el reposo. Después ya no
  // está rematando.
  bool termina_remate(uint32_t ahora);

private:
  bool activa_ = false;
  bool rematando_ = false;
  RitmoTirada ritmo_ = RitmoTirada::Constante;
  uint32_t desde_ = 0;   // instante del último empezar()
  int ultimo_ = -1;      // último fotograma por el que fotograma_nuevo() ha dado true
};
