// marcadores.h — Lo que tiene cada marcador del juego en la partida (paso 70): quién tiene
// cada marca, qué valor tiene cada estado y quién tiene cada sí/no. Lo que es cada marcador
// (su tipo, sus valores, lo que suma) lo dice la definición (DefMarcador, app/juego.h); aquí
// solo va lo que cambia al jugar, en un byte por marcador:
// - una marca (TipoMarcador::Marca): el dueño, 0..JUGADORES_MAX-1, o MARCADOR_NADIE;
// - un estado (Estado): el índice del valor, 0..n_valores-1, o MARCADOR_SIN_VALOR;
// - un sí/no (SiNo): una máscara de bits, el bit j para el jugador j (varios a la vez).
// Va aparte de Partida a propósito: partida.cpp no se toca (la web vigila su SHA), y así lo
// que se guarda de la partida no cambia de bytes (los marcadores van en su propia clave, app/
// guardado_marcadores). Lo que suma una marca (Catán, paso 70.6) lo aplica quien la pasa con
// Partida::sumar(); aquí solo se dice cuánto suma (marcadores_suma()).
// No depende de Arduino ni de ESP-IDF: se prueba en el PC (pruebas/prueba_marcadores.cpp).

#pragma once

#include <stdint.h>

#include "config_partida.h"
#include "juego.h"

constexpr int8_t MARCADOR_NADIE = -1;        // una marca sin dueño
constexpr int8_t MARCADOR_SIN_VALOR = -1;    // un estado sin valor (aún no ha empezado el día)

struct EstadoMarcadores {
  int8_t v[MARCADORES_MAX] = {MARCADOR_NADIE, MARCADOR_NADIE, MARCADOR_NADIE, MARCADOR_NADIE};

  bool operator==(const EstadoMarcadores &o) const {
    for (int m = 0; m < MARCADORES_MAX; m++) {
      if (v[m] != o.v[m]) return false;
    }
    return true;
  }
  bool operator!=(const EstadoMarcadores &o) const { return !(*this == o); }
};

// Todos vacíos, como al empezar una partida (NUEVA PARTIDA, REINICIAR): las marcas sin dueño,
// los estados sin valor y los sí/no a nadie. Los huecos de más (de n_marcadores a
// MARCADORES_MAX) también, para que dos estados del mismo juego se puedan comparar.
void marcadores_reiniciar(const DefinicionJuego &def, EstadoMarcadores &e);

// Si e vale para def con la config c: cada byte en su rango (lo leído de la flash puede no valer)
// y, desde el paso 70.1, vacío en los marcadores inactivos con c (config_marcador_activo): uno
// que no se juega no puede tener nada.
bool marcadores_validos(const DefinicionJuego &def, const ConfigPartida &c,
                        const EstadoMarcadores &e);

// La marca m pasa a j (MARCADOR_NADIE: a nadie). false, sin tocar nada, si m no es una marca,
// j no es un jugador ni NADIE, o ya la tenía j.
bool marcadores_pasar(const DefinicionJuego &def, EstadoMarcadores &e, int m, int j);

// El estado m pasa al valor v (0..n_valores-1; paso 72.4: lo elige su selector). false, sin tocar
// nada, si m no es un estado, v no es un valor suyo o ya lo tenía. Quitarlo (sin valor) es
// marcadores_quitar().
bool marcadores_poner_valor(const DefinicionJuego &def, EstadoMarcadores &e, int m, int v);

// Quita lo que tiene m: una marca, a nadie; un estado, sin valor; un sí/no, a nadie. false si
// ya estaba vacío (o m no existe).
bool marcadores_quitar(const DefinicionJuego &def, EstadoMarcadores &e, int m);

// El sí/no m de j cambia (sí <-> no). false si m no es un sí/no o j no es un jugador.
bool marcadores_alternar(const DefinicionJuego &def, EstadoMarcadores &e, int m, int j);

// Lo que suman al contador (índice en def) del jugador j las marcas que tiene (paso 70.6: el
// ejército y la ruta de Catán, 2 cada una). 0 si no tiene ninguna que le sume.
int marcadores_suma(const DefinicionJuego &def, const EstadoMarcadores &e, int j, int contador);

// Los marcadores que se ven en el jugador j: bit m si tiene la marca m o el sí/no m. Los
// estados no son de nadie (son de la partida): nunca salen.
uint8_t marcadores_de_jugador(const DefinicionJuego &def, const EstadoMarcadores &e, int j);

// El valor del estado m (0..n_valores-1), o MARCADOR_SIN_VALOR (también si m no es un estado).
int marcadores_valor(const DefinicionJuego &def, const EstadoMarcadores &e, int m);
// El dueño de la marca m, o MARCADOR_NADIE (también si m no es una marca).
int marcadores_dueno(const DefinicionJuego &def, const EstadoMarcadores &e, int m);
// Si j tiene el sí/no m.
bool marcadores_tiene(const DefinicionJuego &def, const EstadoMarcadores &e, int m, int j);
