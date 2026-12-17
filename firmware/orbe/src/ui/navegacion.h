// navegacion.h — Por qué contador se mueve el usuario, sin LVGL.
// Rejilla: cada columna es un jugador y cada fila uno de sus contadores, según la
// definición del juego y la configuración (paso 37): el principal (VIDAS) siempre en la
// fila 0; luego, en el orden de la definición, cada contador activo
// (config_contador_activo): una fila si es de los normales (VENENO) y, si es por rival
// (COMANDANTE), una por cada rival en orden de índice, saltándose al propio jugador.
// Hasta el paso 72 el dedo la recorría en UNO (hacia arriba → Abajo, hacia la izquierda →
// Derecha); ahora mover() solo la recorren las pruebas, y la partida elige jugador, contador
// y rival por otros caminos (tocar, el menú radial, arrastrar).
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include "../app/partida.h"

enum class Direccion { Arriba, Abajo, Izquierda, Derecha };

// Quién hace lo que se apunte en un contador atribuible (paso 68, DefContador::atribuible): lo
// deducido del turno (el que juega, lo resuelve el gestor), nadie (el daño propio, un solo grupo
// de giros) o un jugador elegido (el arrastre, o un rival tocado en uno por rival).
enum class ModoAtacante : uint8_t { Deducido, Nadie, Elegido };

// Quién hace lo que se apunte ahora en la fila (paso 68; lo resuelve GestorPantallas::atacante()):
// o, el jugador (-1: nadie), y por_turno si se ha deducido del turno.
struct AtacanteFila {
  int o = -1;
  bool por_turno = false;
  bool operator==(const AtacanteFila &) const = default;
};

// Qué ha pasado al moverse. Lo usan Navegacion (por la rejilla) y Carrusel (por un menú).
enum class ResultadoMover {
  SinCambio,   // no se ha pedido moverse (Carrusel con pasos == 0) o ya se estaba ahí
               // (Navegacion::elegir_jugador() con el ya elegido); mover() nunca lo da
  Movido,      // la selección ha cambiado
  Tope,        // se ha chocado con un borde: Navegacion no se mueve; un Carrusel no
               // circular puede haberse movido algo antes de llegar a él (uno circular
               // solo lo da con una opción)
};

class Navegacion {
public:
  // Guarda la definición (tiene que vivir más que la Navegacion) y qué contadores están
  // activos con la configuración normalizada (ver config_normalizada). Empieza en el
  // jugador 0, fila 0 (VIDAS).
  Navegacion(const DefinicionJuego &def, const ConfigPartida &c);

  int jugador() const { return jugador_; }
  int fila() const { return fila_; }
  // Filas de cada jugador (las mismas para todos), de 1 en adelante: una por contador activo y,
  // en uno por rival, una por rival (desde el paso 73 no hay máximo: nada se dimensiona por filas).
  int filas() const;

  // Contador de la celda actual: siempre válido para Partida::sumar con esa config.
  Contador contador() const;

  // Si la celda actual es de un contador por rival (paso 41: el jugador es la víctima).
  bool en_por_rival() const { return def_->contadores[contador().indice].por_rival; }

  // Abajo = fila + 1, Arriba = fila - 1; Derecha/Izquierda = jugador ± 1, en la misma fila
  // (paso 38: en un contador por rival, el mismo rival; si el rival era justo el jugador al
  // que se pasa, se intercambian: de "J1 recibe de J2" a "J2 recibe de J1"). En los bordes
  // no se mueve y devuelve Tope.
  ResultadoMover mover(Direccion d);

  // Salta al jugador j, en la misma fila (paso 38), como al tocar su sector en la mesa
  // (ui/mesa): Movido si cambia, SinCambio si ya estaba en j o j no es un jugador de la
  // partida (entonces no se mueve).
  ResultadoMover elegir_jugador(int j);

  // En la fila de un contador por rival, pasa a la de ese rival del mismo contador, sin
  // cambiar de jugador (paso 38: tocar a un rival en COMANDANTE). SinCambio, sin moverse, si
  // la fila no es por rival, r no es un jugador de la partida, es el propio jugador o ya es
  // el rival.
  ResultadoMover elegir_rival(int r);

  // Va a la primera fila del contador indice (su índice en la definición), sin cambiar de
  // jugador (paso 57: una entrada de contador del menú radial). En uno por rival, a la del
  // primer rival (el primero en orden de jugador que no es él). SinCambio, sin moverse, si ya
  // se está en una fila de ese contador (en uno por rival, con cualquier rival) o si indice
  // no es un contador activo de la partida. Paso 68: en uno por rival, con preferido (un
  // jugador que no es él), a la fila de ese rival en vez de la del primero.
  ResultadoMover elegir_contador(int indice, int preferido = -1);

  // En la fila de un contador por rival, pasa a la de la pareja victima (el jugador) y rival
  // del mismo contador (paso 58: arrastrar del atacante a la víctima en la mesa). SinCambio,
  // sin moverse, si la fila no es por rival, si victima o rival no son jugadores de la
  // partida, si son el mismo o si ya se está en esa pareja.
  ResultadoMover elegir_pareja(int victima, int rival);

  // Paso 68, en un contador atribuible: pasa a la víctima victima (el jugador) con el atacante
  // elegido atacante, en la misma fila (arrastrar del atacante a la víctima). SinCambio, sin
  // moverse, si la fila no es atribuible, si no son jugadores de la partida, si son el mismo o
  // si ya estaba así.
  ResultadoMover elegir_victima(int victima, int atacante);

  // El atacante (paso 68). Vuelve a Deducido cada vez que cambia el jugador (la víctima), y al ir
  // al inicio; cambiar de contador lo conserva (decisión D1). elegir_rival() y elegir_pareja()
  // lo eligen (el rival de la fila es quien ataca), y elegir_victima() también.
  ModoAtacante modo_atacante() const { return modo_atacante_; }
  // El elegido (con Elegido), o -1.
  int atacante() const { return modo_atacante_ == ModoAtacante::Elegido ? atacante_ : -1; }
  // Paso 68.b (UNO, tocar la celda): elige al atacante j para el jugador de ahora, sin moverse.
  // SinCambio si la fila no es atribuible (o es por rival), si j no es de la partida, si es el
  // propio jugador o si ya era el elegido.
  ResultadoMover elegir_atacante(int j);
  // Nadie: lo siguiente es del propio jugador (pagar vidas en el turno de otro, D3).
  void quitar_atacante() { modo_atacante_ = ModoAtacante::Nadie; atacante_ = -1; }
  // Otra vez lo deducido del turno.
  void deducir_atacante() { modo_atacante_ = ModoAtacante::Deducido; atacante_ = -1; }

  // Vuelve al jugador 0, fila 0.
  void ir_al_inicio();

private:
  // Cuántas filas da el contador i (0 si no está activo).
  int filas_de(int i) const;
  // La primera fila del contador i (activo): el principal es la 0; los demás, tras el
  // principal y los de antes en el orden de la definición (como contador()).
  int primera_fila(int i) const;
  // Qué fila, entre las de un contador por rival, es la del rival r (saltándose al jugador).
  int hueco_rival(int r) const { return r < jugador_ ? r : r - 1; }

  const DefinicionJuego *def_;
  int jugadores_;
  int principal_ = 0;
  bool activo_[CONTADORES_MAX] = {};
  int jugador_ = 0;
  int fila_ = 0;
  ModoAtacante modo_atacante_ = ModoAtacante::Deducido;
  int atacante_ = -1;
};
