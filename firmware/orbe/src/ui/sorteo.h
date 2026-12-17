// sorteo.h — Quién empieza (paso 56), sin LVGL: el estado del sorteo de un jugador y sus
// reglas, aparte del gestor para que lo reutilicen el 57 (AL AZAR desde el menú radial) y el 59
// (turnos). Qué se pinta lo decide ui/pagina_ruleta; cuándo se ve cada paso del giro,
// ui/animacion_ruleta.
// Estados:
// - Pregunta: al entrar, sin nadie elegido ("?" en el centro).
// - Girando: sortear() ya ha decidido quién (el azar se decide al tocar; la animación solo
//   lo presenta); nada responde hasta que el .ino llama a visto() al parar.
// - Propuesto: hay un elegido (sorteado, con la rueda o tocándolo), aún sin confirmar.
// - Confirmado: se ha tocado al propuesto. Mover o elegir a otro vuelve a Propuesto.
// Paso 74.6: se separan sortear y elegir a mano. Antes de sortear (Pregunta, o Propuesto a mano)
// se elige con la rueda o tocando una ficha (volver a tocarla confirma). Una vez sorteado, o
// confirmado a mano, el resultado ya no se cambia (resuelto()): mover() y elegir() no hacen
// nada; solo se puede volver a sortear o, con TURNOS, confirmar al sorteado y empezar.
// La rueda tiene tope en J1 y en Jn (como los carruseles desde el paso 53.4); desde Pregunta
// el primer paso hacia delante va a J1 y hacia atrás, a Jn.
// Paso 57.9 (AL AZAR desde la partida): los que han perdido no juegan al sorteo (en_juego, una
// máscara por jugador): ni salen, ni se eligen con la rueda o tocándolos (la rueda se los salta
// y los topes son el primero y el último que siguen). Con todos (SORTEO_TODOS, HERRAMIENTAS),
// lo de siempre, con el mismo azar.
// No depende de nada más que de app/tirada: se prueba en el PC (pruebas/prueba_sorteo.cpp).

#pragma once

#include <stdint.h>

#include "../app/tirada.h"
#include "navegacion.h"

enum class EstadoSorteo { Pregunta, Girando, Propuesto, Confirmado };

// Quién ha abierto la ruleta (paso 74.6; decide el rótulo del centro y el "T1"): HERRAMIENTAS
// (QUIÉN EMPIEZA), la partida (AL AZAR, sin los eliminados) o la partida que empieza con
// TURNOS (la ruleta de quién empieza).
enum class ModoSorteo { QuienEmpieza, AlAzar, Turnos };

// Todos en el sorteo (un bit por jugador, J1 el de menos peso).
constexpr uint8_t SORTEO_TODOS = 0xFF;

class Sorteo {
public:
  // Vuelve a Pregunta, sin elegido, con jugadores (acotados a [MESA_JUGADORES_MIN,
  // JUGADORES_MAX]) y los de en_juego (si no queda ninguno de los que juegan, todos). Sin
  // memoria entre visitas: cada vez que se entra, "?".
  void empezar(int jugadores, uint8_t en_juego = SORTEO_TODOS);

  int jugadores() const { return jugadores_; }
  // Si el jugador j entra en el sorteo; la máscara, para la animación (animacion_ruleta).
  bool en_juego(int j) const {
    return j >= 0 && j < jugadores_ && (en_juego_ & (1u << j)) != 0;
  }
  uint8_t mascara() const { return en_juego_; }
  EstadoSorteo estado() const { return estado_; }
  // true con el resultado ya dado: sorteado (Propuesto tras el giro) o confirmado a mano. Ya
  // no se cambia con la rueda ni tocando fichas.
  bool resuelto() const {
    return estado_ == EstadoSorteo::Confirmado ||
           (estado_ == EstadoSorteo::Propuesto && sorteado_);
  }
  // El elegido (0..jugadores-1); -1 en Pregunta. En Girando, el que saldrá.
  int elegido() const { return elegido_; }
  // Dónde estaba el indicador al sortear (de ahí empieza a girar): el elegido de antes o,
  // sin él, el último jugador (así el primer paso cae en J1). -1 antes del primer sorteo.
  int desde() const { return desde_; }

  // Sortea con la fuente f y pasa a Girando. false (y nada cambia) si ya estaba girando.
  bool sortear(FuenteAleatoria f);
  // Girando -> Propuesto: el giro ya ha enseñado al elegido. En otro estado, nada.
  void visto();

  // La rueda: mueve el elegido pasos jugadores, con tope (Tope si choca con J1 o Jn, aunque
  // se haya movido algo antes; Movido si no). SinCambio con pasos == 0, girando o resuelto.
  // Si cambia el elegido, a Propuesto.
  ResultadoMover mover(int pasos);
  // Tocar al jugador j: true si pasa a ser el propuesto (otro que el de ahora, o desde
  // Pregunta). false girando, resuelto, fuera de rango o si ya era el elegido (tocarlo
  // confirma: eso es confirmar()).
  bool elegir(int j);
  // Propuesto -> Confirmado (true); en otro estado, false.
  bool confirmar();

private:
  int jugadores_ = MESA_JUGADORES_MIN;
  EstadoSorteo estado_ = EstadoSorteo::Pregunta;
  int elegido_ = -1;
  int desde_ = -1;
  uint8_t en_juego_ = SORTEO_TODOS;
  bool sorteado_ = false;   // el elegido salió de sortear() (no de la rueda ni de un toque)
};
