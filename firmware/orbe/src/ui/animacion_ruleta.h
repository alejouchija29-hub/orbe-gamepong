// animacion_ruleta.h — Cuándo toca cada paso del giro de QUIÉN EMPIEZA (paso 56), sin LVGL
// ni Arduino.
// Al tocar el centro el elegido ya está decidido (Sorteo::sortear()); el giro solo lo
// presenta: el indicador salta de jugador en jugador, en el sentido de las agujas del reloj
// (el orden de las fichas, ui/ruleta), cada salto con su clic y cada vez más despacio, hasta
// parar en el elegido con un doble toque. Como AnimacionTirada (la clase hermana, con la
// misma forma de uso), no espera ni bloquea: el tiempo llega como un número (millis()) y
// loop() pregunta en cada vuelta si toca algo.
// Cuántos pasos: pasos = n·⌈12/n⌉ + ((elegido − desde) mod n), de 12 a 15; el paso k
// (1..pasos) ilumina (desde + k) mod n, así que el último es el elegido. Los pasos 1..pasos−1
// son los falsos (fotogramas, con clic; el 1, justo al empezar) y el último lo da termina().
// Lo que dura cada paso falso se cuenta desde el final (RULETA_PASO_MS[0] es el último, el
// más largo: la espera antes de parar): así frena igual con 12 pasos que con 15 y el total
// queda entre RULETA_DURACION_MIN_MS y RULETA_DURACION_MAX_MS (~2,5 s).
// Tras el final, un remate de ANIMACION_TIRADA_REMATE_MS (100 ms) con el destello de rayas
// alrededor del disco del elegido (PoseRuleta::destello; desde el paso 74.7, lo único que dura
// el remate: el elegido aparece de golpe y después queda el anillo entero).
//
// Uso desde loop(), en cada vuelta (como AnimacionTirada):
//   if (animacion.termina(ahora))             -> pintar el elegido, doble toque
//   else if (animacion.fotograma_nuevo(ahora)) -> pintar indicado(ahora), clic
//   else if (animacion.termina_remate(ahora))  -> pintar el reposo
// No depende de nada más que de ui/sorteo: se prueba en el PC.

#pragma once

#include <stdint.h>
#include "animacion_tirada.h"
#include "sorteo.h"

// Las vueltas que da como poco: n·⌈RULETA_PASOS_MIN/n⌉ pasos antes de lo que falte hasta el
// elegido.
constexpr int RULETA_PASOS_MIN = 12;
constexpr int RULETA_PASOS_MAX = 15;               // con 4: 12 + 3
constexpr int RULETA_FALSOS_MAX = RULETA_PASOS_MAX - 1;
// Lo que dura cada paso falso, contado desde el final, en ms. Ninguno baja de 45 ms (la
// pausa entre clics de la háptica es de 40: como el dado, paso 20) y ninguno es más corto
// que el que va después en el tiempo (frena). Con 11 falsos (12 pasos) 2 430 ms; con 14
// (15 pasos), 2 585.
constexpr uint32_t RULETA_PASO_MS[RULETA_FALSOS_MAX] = {
    480, 390, 320, 265, 220, 185, 155, 130, 110, 95, 80, 60, 50, 45};
constexpr uint32_t RULETA_DURACION_MIN_MS = 2400;
constexpr uint32_t RULETA_DURACION_MAX_MS = 2600;

// Cuántos pasos da el giro de desde a elegido con jugadores (acotados a [2, 4]; desde y
// elegido, a [0, n)). Con en_juego (paso 57.9: AL AZAR sin los que han perdido) solo pasa por
// los que siguen: con m de ellos, m·⌈12/m⌉ más lo que falte, de uno de ellos al siguiente.
int animacion_ruleta_pasos(int jugadores, int desde, int elegido,
                           uint8_t en_juego = SORTEO_TODOS);

// Lo que dura el giro con pasos pasos (la suma de sus pasos falsos), en ms.
uint32_t animacion_ruleta_duracion_ms(int pasos);

class AnimacionRuleta {
public:
  // Empieza (o vuelve a empezar) en ahora, de desde a elegido con jugadores. Corta el
  // remate de un giro anterior.
  void empezar(uint32_t ahora, int jugadores, int desde, int elegido,
               uint8_t en_juego = SORTEO_TODOS);
  // Para sin terminar: ni pasos nuevos, ni termina(), ni remate.
  void cancelar();

  bool activa() const { return activa_; }
  bool rematando() const { return rematando_; }
  int pasos() const { return pasos_; }
  uint32_t duracion() const { return animacion_ruleta_duracion_ms(pasos_); }
  // ms desde empezar(), con resta sin signo (aguanta la vuelta de millis()).
  uint32_t transcurrido(uint32_t ahora) const { return ahora - desde_t_; }

  // El paso falso que toca en ahora (1..pasos-1; pasado el final, el último hasta que se
  // llame a termina()); 0 si no está activa.
  int paso(uint32_t ahora) const;
  // El jugador iluminado en ahora: el del paso (activa), el elegido (rematando o tras
  // terminar); -1 si nunca ha empezado.
  int indicado(uint32_t ahora) const;
  int elegido() const { return elegido_; }

  // true una vez por paso falso, en cuanto toca (el 1, justo al empezar); si loop() se
  // retrasa y se salta alguno, una vez para el que toque. Pasado el final, false.
  bool fotograma_nuevo(uint32_t ahora);
  // true una vez, al acabar duracion(): pintar el elegido y el doble toque. Empieza el
  // remate.
  bool termina(uint32_t ahora);
  // true una vez, ANIMACION_TIRADA_REMATE_MS después del final.
  bool termina_remate(uint32_t ahora);

private:
  bool activa_ = false;
  bool rematando_ = false;
  int jugadores_ = 2;
  int validos_[JUGADORES_MAX] = {0, 1, 2, 3};   // los que juegan, en orden (paso 57.9)
  int m_ = 2;                                   // cuántos
  int desde_pos_ = 0;                           // la posición de desde entre ellos
  int desde_ = -1;
  int elegido_ = -1;
  int pasos_ = RULETA_PASOS_MIN;
  uint32_t desde_t_ = 0;   // instante del último empezar()
  int ultimo_ = 0;         // último paso por el que fotograma_nuevo() ha dado true
};

// Lo que enseña la ruleta en un instante: a quién apunta (ficha encendida y luz; -1 en
// Pregunta), si está girando y si es el destello del remate.
struct PoseRuleta {
  int indicado = -1;
  bool girando = false;
  bool destello = false;
  bool operator==(const PoseRuleta &o) const {
    return indicado == o.indicado && girando == o.girando && destello == o.destello;
  }
};
// La pose con la animación a y el sorteo s: girando, el paso de a; rematando, el elegido con
// destello; si no, el elegido del sorteo (-1 en Pregunta).
PoseRuleta pose_ruleta(const AnimacionRuleta &a, uint32_t ahora, const Sorteo &s);
