// turnos.h — De quién es el turno y cuánto dura (paso 59), sin Arduino ni LVGL.
// Con TURNOS en SÍ (FORMATO, ConfigPartida::turnos), la partida lleva un turno: quién empezó
// (lo elige la ruleta de QUIÉN EMPIEZA al empezar), quién juega ahora y el número del turno
// (T1, T2…: cada PASAR es un turno, no una ronda; decisión 1a). PASAR lo da al siguiente que
// sigue en pie, en el orden J1 -> Jn (el horario de la mesa, ui/mesa), y TURNO ANTERIOR (en la
// pausa) deshace el último PASAR, un solo nivel (decisión 8a).
// Y dos relojes: el de la partida (siempre, también sin TURNOS: el fin dice cuánto ha durado,
// decisión 10) y el del turno que se juega. Los dos corren a la vez, cuando el gestor dice que
// la partida está abierta (correr(): en la partida, el menú radial, la pausa y las
// herramientas abiertas desde él; no en el menú, el fin ni la ruleta del principio, decisión
// 9) y se descuenta lo que pase la pantalla apagada de más de TURNOS_APAGADA_MAX_MS (9c).
// Cada uno es lo acumulado más el tramo en marcha, con la resta de uint32_t: la vuelta de
// millis() (49 días) no lo rompe.
// El tiempo llega como un número (millis() en el .ino, por GestorPantallas::tic()): así se
// prueba en el PC (pruebas/prueba_turnos.cpp). Se guarda con la partida (app/guardado:
// EstadoTurnos, en segundos); lo de deshacer, no (decisión 8b).

#pragma once

#include <stdint.h>

constexpr int TURNOS_NINGUNO = -1;   // sin turno: TURNOS en NO o la ruleta aún sin confirmar
// El turno más alto (luego se queda ahí). 999, no 9999: "T999" es lo más largo que cabe en el
// círculo del centro (en la 14) y "999" en el botón de abajo (paso 59.7, prueba_turnos). Una
// partida de 999 turnos son 250 rondas de 4.
constexpr int TURNOS_NUMERO_MAX = 999;
// Lo más que cuenta la pantalla apagada seguida (decisión 9c): 10 min. Lo de más, no (se ha
// dejado la partida sobre la mesa).
constexpr uint32_t TURNOS_APAGADA_MAX_MS = 10u * 60u * 1000u;

// Lo que se guarda con la partida (app/guardado). Los relojes en segundos enteros (lo que se
// pierde al reiniciar es menos de un segundo, y lo que no se haya guardado: decisión 17a).
struct EstadoTurnos {
  int empezo = TURNOS_NINGUNO;   // quién empezó (0 = J1)
  int juega = TURNOS_NINGUNO;    // quién juega ahora
  int numero = 0;                // 1..TURNOS_NUMERO_MAX; 0 sin turno
  uint32_t partida_s = 0;        // lo que lleva la partida
  uint32_t turno_s = 0;          // lo que lleva el turno; 0 sin turno
  bool operator==(const EstadoTurnos &) const = default;
};

class Turnos {
public:
  // Sin turno, con los relojes a 0 y parados (NUEVA PARTIDA y REINICIAR).
  void reiniciar();

  // Pone en marcha (si) o para los dos relojes en el instante ahora. Ponerlo en marcha ya en
  // marcha (o pararlo ya parado) no hace nada.
  void correr(bool si, uint32_t ahora);
  bool corriendo() const { return corriendo_; }

  // Quita ms del tramo en marcha (a los dos relojes), como mucho lo que lleva: la pantalla
  // apagada de más (decisión 9c). Parado, nada.
  void descontar(uint32_t ms, uint32_t ahora);

  // Empieza el turno de j (T1) en ahora (la ruleta del principio, confirmada). El reloj del
  // turno, a 0; el de la partida, sigue. Sin deshacer.
  void empezar(int j, uint32_t ahora);
  bool empezado() const { return juega_ != TURNOS_NINGUNO; }

  // PASAR: el turno, al siguiente de los jugadores (0..jugadores - 1) que sigue en pie (bit j
  // de en_juego), en orden J1 -> Jn y dando la vuelta; el número sube (hasta
  // TURNOS_NUMERO_MAX) y el reloj del turno vuelve a 0. Devuelve a quién (−1 sin turno o si no
  // hay nadie más en pie: entonces no cambia nada). El que juega no hace falta que siga en pie
  // (decisión 2a: un eliminado en su turno lo conserva hasta PASAR). Con 1 jugador (paso 85.3),
  // PASAR vuelve al mismo (0) y el número que sube es la ronda; si ha caído, -1.
  int pasar(int jugadores, uint8_t en_juego, uint32_t ahora);

  // TURNO ANTERIOR: si hay un PASAR que deshacer (uno solo: no en T1 ni tras deshacer).
  bool puede_deshacer() const { return hay_anterior_; }
  // Paso 72.6: olvida lo que deshace (TURNO ATRÁS desaparece hasta el próximo PASAR): al cambiar
  // los activables de la partida, la foto de antes ya no vale.
  void olvidar_anterior() { hay_anterior_ = false; }
  // Lo deshace: vuelve el que jugaba, con su número, y su reloj sigue con lo que llevaba más
  // lo del turno deshecho (decisión 8a). false si no había nada que deshacer.
  bool deshacer(uint32_t ahora);

  // Lo que duró el turno que se acaba de pasar (para el Serial); 0 si no hay.
  uint32_t anterior_ms() const { return hay_anterior_ ? anterior_turno_ : 0; }
  // A quién y a qué turno vuelve TURNO ANTERIOR (sin nada que deshacer, el de ahora).
  int anterior_juega() const { return hay_anterior_ ? anterior_juega_ : juega_; }
  int anterior_numero() const { return hay_anterior_ ? anterior_numero_ : numero_; }
  int juega() const { return juega_; }
  int empezo() const { return empezo_; }
  int numero() const { return numero_; }

  // Lo que llevan, en ms, en el instante ahora (sin turno, el del turno da 0).
  uint32_t partida_ms(uint32_t ahora) const;
  uint32_t turno_ms(uint32_t ahora) const;

  // Para guardar (en ahora) y, al arrancar, para volver a él: parado y sin deshacer.
  EstadoTurnos estado(uint32_t ahora) const;
  void restaurar(const EstadoTurnos &e);

private:
  // Pasa el tramo en marcha a lo acumulado (y lo empieza otra vez en ahora).
  void plegar(uint32_t ahora);

  int empezo_ = TURNOS_NINGUNO;
  int juega_ = TURNOS_NINGUNO;
  int numero_ = 0;
  uint32_t partida_acum_ = 0;   // ms, sin el tramo en marcha
  uint32_t turno_acum_ = 0;
  bool corriendo_ = false;
  uint32_t desde_ = 0;          // dónde empezó el tramo en marcha
  // Lo que deshace TURNO ANTERIOR (un nivel).
  bool hay_anterior_ = false;
  int anterior_juega_ = TURNOS_NINGUNO;
  int anterior_numero_ = 0;
  uint32_t anterior_turno_ = 0;   // ms que llevaba su turno al pasar
};

// Si e tiene una forma que vale para una partida de jugadores (2..4) con TURNOS (con_turnos) o
// sin él: sin TURNOS, o con TURNOS sin empezar, la única forma es sin turno (empezo y juega
// TURNOS_NINGUNO, numero 0 y turno_s 0); con turno, empezo y juega en 0..jugadores - 1 y numero
// en 1..TURNOS_NUMERO_MAX. partida_s vale cualquiera.
bool turnos_valido(const EstadoTurnos &e, int jugadores, bool con_turnos);
