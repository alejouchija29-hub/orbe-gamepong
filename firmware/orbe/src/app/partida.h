// partida.h — Estado de la partida: los contadores de cada jugador (en Magic, vidas,
// veneno y daño de comandante). Qué contadores hay, sus rangos, cuándo son letales, sus
// efectos y cuándo acaba la partida lo dice la definición del juego (app/juego.h, paso
// 37), que se pasa explícita al construir la Partida: aquí no se nombra ningún contador.
// No depende de Arduino ni de ESP-IDF: así se puede probar en el PC (pruebas/).

#pragma once

#include "config_partida.h"
#include "juego.h"

// Qué ha pasado al sumar a un contador. Partida no sabe de pantallas ni de motores:
// solo lo cuenta, y el .ino decide si repinta o vibra.
enum class ResultadoSuma {
  SinCambio,   // delta == 0, o contador no válido o desactivado: no ha pasado nada
  Cambio,      // el contador ha cambiado (caso normal)
  Letal,       // el contador ha cruzado su umbral letal (aunque se lo salte de golpe)
  Meta,        // el contador ha llegado a su meta (paso 49; también saltándosela). Si la
               // meta es el extremo del rango, llegar da Tope: ver contador_en_meta
  Tope,        // se ha llegado a un límite, o se sigue empujando contra él
};

// Qué contador de un jugador se toca: indice es su posición en la definición
// (DefinicionJuego::contadores) y rival solo cuenta en los contadores por rival
// (DefContador::por_rival, el daño de comandante): el índice del jugador cuyo comandante
// hace el daño.
struct Contador {
  int indice = 0;
  int rival = -1;
};

// true si con ese valor el contador hace perder (DefContador::letal y umbral): en Magic,
// vidas <= 0, veneno >= 10, comandante >= 21.
bool contador_es_letal(const DefContador &c, int valor);

// true si con ese valor el contador está en su meta (DefContador::gana y meta, paso 49):
// lore >= 20, premios <= 0, PV >= 10. false si no tiene meta.
bool contador_en_meta(const DefContador &c, int valor);

// Foto de los contadores de un jugador: lo que hace falta para guardarlo (app/guardado)
// y dejarlo luego igual. Una casilla por contador (la 0) o, en los por rival, una por
// rival (la propia no se usa). Es un struct simple a propósito: Jugador sigue con sus
// miembros privados y solo se deja leer y restaurar entero a través de él.
struct EstadoJugador {
  int valores[CONTADORES_MAX][JUGADORES_MAX] = {};
};

class Jugador {
public:
  // La casilla del contador indice: la de rival en los por rival, la única en los demás
  // (rival no cuenta). 0 si indice o rival no son válidos o no hay definición.
  int valor(int indice, int rival = -1) const;

  // Según DefinicionJuego::perder (CualquierLetal): true si alguna casilla de algún
  // contador es letal (también las que la configuración no usa: valen su inicio, que nunca
  // es letal).
  bool ha_perdido() const;

  // Según DefinicionJuego::ganar (CualquierMeta, paso 49): true si no ha perdido y algún
  // contador está en su meta. Una casilla sin usar (un contador desactivado) vale su
  // inicio, que nunca está en la meta (juego_validar), así que no gana. Con Nunca, false.
  bool ha_ganado() const;

  // Deja cada casilla en el inicio de su contador (inicios, uno por contador, en el orden
  // de la definición) y apunta la definición (la de la Partida).
  void reiniciar(const DefinicionJuego &def, const int (&inicios)[CONTADORES_MAX]);

  // Suma delta (puede ser negativo) al contador, saturando en sus límites.
  // Prioridad del resultado: Tope > Letal > Meta > Cambio. Con Tope el valor puede no
  // haber cambiado (ya estaba en el tope); para saber si repintar, compara el valor.
  // Devuelve SinCambio si el contador no existe o, en uno por rival, el rival está fuera
  // de [0, JUGADORES_MAX).
  // Con un efecto RestarDe (el daño de comandante también resta vidas): lo que de verdad
  // cambia este, en contra en el otro (ver sumar_con_efecto); es Letal si cruza el umbral
  // este o el otro, Meta si llega a la meta este o el otro, y Tope solo si este llega a
  // su límite.
  ResultadoSuma sumar(Contador c, int delta);

  // Foto de todas sus casillas.
  EstadoJugador estado() const;

  // Pone las casillas de e, acotando cada una al rango de su contador, igual que sumar()
  // satura: así un Jugador nunca queda con un valor que la rueda no podría haber dado.
  // Acota en vez de rechazar porque aquí no hay a quién devolver el error; quien lee
  // datos de fuera (app/guardado) ya los valida antes.
  void restaurar(const EstadoJugador &e);

private:
  // Cuántas casillas usa el contador i: JUGADORES_MAX los por rival, 1 los demás.
  int casillas(int i) const;
  ResultadoSuma sumar_con_efecto(int indice, int casilla, int destino, int delta);

  const DefinicionJuego *def_ = nullptr;
  int valores_[CONTADORES_MAX][JUGADORES_MAX] = {};
};

class Partida {
public:
  // Guarda la definición (tiene que vivir más que la Partida: la de juegos/ es estática)
  // y la configuración normalizada (ver config_normalizada), y reinicia.
  Partida(const DefinicionJuego &def, ConfigPartida c);
  // Con la configuración de serie del juego (config_de_serie).
  explicit Partida(const DefinicionJuego &def);

  const DefinicionJuego &definicion() const { return *def_; }
  const ConfigPartida &config() const { return config_; }
  // Paso 72.3: cambia la vista de la partida (cargar_guardado() pasa UNO a FOCO). En línea:
  // partida.cpp lo vigila la web. No toca los bytes ni valida: solo el campo.
  void poner_disposicion(Disposicion d) { config_.disposicion = d; }
  // Paso 72.6: cambia a mitad de partida lo que se enciende y apaga (los contadores Activable y
  // los marcadores con ajuste) con los de c; lo demás de la config, igual. Después cada jugador
  // pasa por restaurar(): lo que se enciende ya estaba en su inicio (el invariante: lo inactivo
  // vale su inicio) y lo que se apaga vuelve a él. Quien llama apunta antes lo que se pierda
  // (gestor_pantallas, aplicar_activables). En línea: partida.cpp lo vigila la web.
  void poner_activables(const ConfigPartida &c) {
    for (int k = 0; k < def_->n_contadores && k < CONTADORES_MAX; k++) {
      if (def_->contadores[k].ajuste.tipo == TipoAjuste::Activable) config_.ajustes[k] = c.ajustes[k] != 0 ? 1 : 0;
    }
    for (int m = 0; m < def_->n_marcadores && m < MARCADORES_MAX; m++) {
      if (def_->marcadores[m].ajuste.tipo != TipoAjuste::Activable) continue;
      const uint8_t bit = static_cast<uint8_t>(1u << m);
      config_.marcadores = static_cast<uint8_t>((c.marcadores & bit) != 0 ? (config_.marcadores | bit)
                                                                          : (config_.marcadores & ~bit));
    }
    for (int j = 0; j < config_.jugadores && j < JUGADORES_MAX; j++) restaurar(j, jugadores_[j].estado());
  }
  int jugadores() const { return config_.jugadores; }
  // Los nombres de la partida (paso 62): una partida leída de la flash llega sin ellos (no van
  // en sus bytes, app/guardado) y el .ino se los pone con los de la clave "nombres". Limpios
  // como en config_normalizada_comun. En línea a propósito: partida.cpp no cambia (la web
  // vigila su SHA).
  void poner_nombres(const char (&nombres)[JUGADORES_MAX][NOMBRE_TAM]) {
    for (int j = 0; j < JUGADORES_MAX; j++) nombre_copiar(config_.nombres[j], nombres[j]);
    nombres_normalizar(config_.nombres, config_.jugadores);
  }

  // El contador principal (las vidas): el de la mesa, la lista y FOCO.
  Contador principal() const { return {principal_}; }

  // true si el contador indice está activo con esta configuración (el principal siempre;
  // ver config_contador_activo).
  bool contador_activo(int indice) const;

  // Jugador j, de 0 a jugadores() - 1 (fuera de rango se acota a ese intervalo).
  const Jugador &jugador(int j) const;

  // Valor del contador c del jugador (0 si el jugador, el contador o el rival no son
  // válidos o el contador está desactivado en la configuración).
  int valor(int jugador, Contador c) const;

  // Suma delta al contador c del jugador (ver Jugador::sumar). Devuelve SinCambio,
  // sin tocar nada, si el jugador o el contador no son válidos, si el rival de un
  // contador por rival no es válido (fuera de rango o el propio jugador) o si el
  // contador está desactivado en la configuración.
  ResultadoSuma sumar(int jugador, Contador c, int delta);

  // Todos los jugadores vuelven al inicio de cada contador (config_contador_inicio: el
  // de su ajuste en la configuración, o el de la definición).
  void reiniciar();

  // Pone al jugador los contadores de e, acotados como en Jugador::restaurar. Lo que
  // la configuración no usa se queda en su inicio (0 en Magic) aunque e traiga otra cosa:
  // un contador desactivado entero, y en los por rival la casilla propia y las de rivales
  // que no juegan. Así se cumple lo mismo que tras reiniciar() y sumar(): un valor oculto
  // no puede hacer perder (ha_perdido() mira todas las casillas).
  // Devuelve false, sin tocar nada, si el jugador no es válido.
  bool restaurar(int jugador, const EstadoJugador &e);

private:
  // true si jugador, el contador y, en uno por rival, rival son válidos y el contador está
  // activo.
  bool contador_valido(int jugador, Contador c) const;
  // El inicio de cada contador con esta configuración.
  void inicios(int (&salida)[CONTADORES_MAX]) const;

  const DefinicionJuego *def_;
  ConfigPartida config_;
  int principal_ = 0;
  Jugador jugadores_[JUGADORES_MAX];
};

// --- Fin de la partida ---
// Primero, según DefinicionJuego::ganar (CualquierMeta, paso 49): si alguno de los que
// siguen en pie está en la meta, acaba al instante (uno gana; dos o más, empate). Si no,
// según DefinicionJuego::acabar (UnoEnPie): una partida acaba cuando queda uno en pie
// (gana) o ninguno (empate: p. ej. dos que pierden a la vez por un mismo efecto, CR
// 104.4a). Partida no lo impide: los contadores se pueden seguir cambiando (CORREGIR un
// error y seguir jugando); solo se cuenta aquí, y el gestor decide cuándo avisar.
// Paso 85.3, la partida de uno (un solo jugador): nunca se gana por quedar uno en pie (la
// partida acabaría al empezar); la meta gana como siempre y llegar al letal acaba con Pierde.
enum class EstadoPartida { EnCurso, Gana, Empate, Pierde };

// Por qué ha acabado (con Gana o Empate).
enum class CausaFin {
  EnPie,   // queda uno en pie, o ninguno (con Pierde, el único jugador ha caído)
  Meta,    // uno o más han llegado a la meta (Jugador::ha_ganado)
};

struct ResultadoPartida {
  EstadoPartida estado = EstadoPartida::EnCurso;
  int ganador = -1;   // solo con Gana: el índice del que gana (0 = J1); con Pierde, -1 (el que pierde
                      // es el único, el 0)
  CausaFin causa = CausaFin::EnPie;   // EnPie también mientras sigue EnCurso

  bool operator==(const ResultadoPartida &) const = default;
};

// Cuántos jugadores de la partida (de 0 a jugadores() - 1) no han perdido
// (Jugador::ha_perdido()). Los que no juegan no cuentan.
int partida_en_pie(const Partida &p);

// Primero la meta: con uno de los que siguen en pie en ella, Gana (con su índice) por
// Meta; con dos o más, Empate por Meta. Si no hay ninguno, con UnoEnPie: EnCurso con 2 o
// más en pie; Gana (con su índice) con 1; Empate con 0, todo por EnPie. Con un solo jugador (paso
// 85.3), sin meta: EnCurso mientras siga en pie y Pierde (por EnPie, sin ganador) cuando cae.
ResultadoPartida partida_resultado(const Partida &p);
