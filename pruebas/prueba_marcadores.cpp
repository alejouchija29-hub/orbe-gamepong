// prueba_marcadores.cpp — Los marcadores de la partida (paso 70, app/marcadores) en el PC: con
// los de Magic (dos marcas, un estado y un sí/no) y los de Catán (dos marcas que suman puntos).
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include "app/marcadores.h"

#include "comprobar.h"
#include "juego_magic.h"

// Los de Magic, en el orden del JSON.
static constexpr int MONARCA = 0, INICIATIVA = 1, DIA_NOCHE = 2, BENDICION = 3;

// Una config con todos los marcadores activos (paso 70.1): así marcadores_validos solo mira los
// rangos.
static ConfigPartida s_todos() {
  ConfigPartida c;
  c.marcadores = 0xFF;
  return c;
}

static void prueba_magic() {
  const DefinicionJuego &d = juego_magic();
  COMPROBAR(d.n_marcadores == 4);
  COMPROBAR(d.marcadores[MONARCA].tipo == TipoMarcador::Marca);
  COMPROBAR(d.marcadores[DIA_NOCHE].tipo == TipoMarcador::Estado);
  COMPROBAR(d.marcadores[BENDICION].tipo == TipoMarcador::SiNo);

  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  COMPROBAR(marcadores_validos(d, s_todos(), e));
  COMPROBAR(e.v[MONARCA] == MARCADOR_NADIE && e.v[DIA_NOCHE] == MARCADOR_SIN_VALOR);
  COMPROBAR(e.v[BENDICION] == 0);
  // Lo de serie (todo a -1) no vale: el sí/no es una máscara.
  COMPROBAR(!marcadores_validos(d, s_todos(), EstadoMarcadores{}));

  // La marca: pasa de mano, a nadie, y no a quien ya la tiene.
  COMPROBAR(marcadores_pasar(d, e, MONARCA, 2));
  COMPROBAR(marcadores_dueno(d, e, MONARCA) == 2);
  COMPROBAR(!marcadores_pasar(d, e, MONARCA, 2));
  COMPROBAR(marcadores_pasar(d, e, MONARCA, 0));
  COMPROBAR(!marcadores_pasar(d, e, MONARCA, 4) && !marcadores_pasar(d, e, MONARCA, -2));
  COMPROBAR(!marcadores_pasar(d, e, DIA_NOCHE, 1) && !marcadores_pasar(d, e, BENDICION, 1));
  COMPROBAR(marcadores_pasar(d, e, MONARCA, MARCADOR_NADIE) && e.v[MONARCA] == MARCADOR_NADIE);

  // El estado (paso 72.4, lo elige su selector): nada -> DIA -> NOCHE -> DIA; el mismo valor, false;
  // un valor que no existe o un marcador que no es un estado, false; quitar lo deja sin valor.
  COMPROBAR(marcadores_valor(d, e, DIA_NOCHE) == MARCADOR_SIN_VALOR);
  COMPROBAR(marcadores_poner_valor(d, e, DIA_NOCHE, 0) && marcadores_valor(d, e, DIA_NOCHE) == 0);
  COMPROBAR(!marcadores_poner_valor(d, e, DIA_NOCHE, 0) && marcadores_valor(d, e, DIA_NOCHE) == 0);
  COMPROBAR(marcadores_poner_valor(d, e, DIA_NOCHE, 1) && marcadores_valor(d, e, DIA_NOCHE) == 1);
  COMPROBAR(marcadores_poner_valor(d, e, DIA_NOCHE, 0) && marcadores_valor(d, e, DIA_NOCHE) == 0);
  COMPROBAR(!marcadores_poner_valor(d, e, DIA_NOCHE, 2) && !marcadores_poner_valor(d, e, DIA_NOCHE, -1));
  COMPROBAR(marcadores_valor(d, e, DIA_NOCHE) == 0);
  COMPROBAR(!marcadores_poner_valor(d, e, MONARCA, 0) && !marcadores_poner_valor(d, e, 7, 0));
  COMPROBAR(marcadores_quitar(d, e, DIA_NOCHE) && marcadores_valor(d, e, DIA_NOCHE) == -1);
  COMPROBAR(!marcadores_quitar(d, e, DIA_NOCHE));
  COMPROBAR(marcadores_valor(d, e, MONARCA) == MARCADOR_SIN_VALOR);   // no es un estado

  // El sí/no: varios a la vez.
  COMPROBAR(marcadores_alternar(d, e, BENDICION, 0) && marcadores_alternar(d, e, BENDICION, 2));
  COMPROBAR(marcadores_tiene(d, e, BENDICION, 0) && marcadores_tiene(d, e, BENDICION, 2));
  COMPROBAR(!marcadores_tiene(d, e, BENDICION, 1) && e.v[BENDICION] == 0b101);
  COMPROBAR(marcadores_alternar(d, e, BENDICION, 0) && e.v[BENDICION] == 0b100);
  COMPROBAR(!marcadores_alternar(d, e, BENDICION, 4) && !marcadores_alternar(d, e, MONARCA, 0));
  COMPROBAR(marcadores_validos(d, s_todos(), e));

  // De quién son: la marca y el sí/no, no el estado.
  marcadores_pasar(d, e, INICIATIVA, 2);
  marcadores_poner_valor(d, e, DIA_NOCHE, 0);
  COMPROBAR(marcadores_de_jugador(d, e, 2) == ((1 << INICIATIVA) | (1 << BENDICION)));
  COMPROBAR(marcadores_de_jugador(d, e, 0) == 0 && marcadores_de_jugador(d, e, 9) == 0);
  // Magic no suma nada.
  for (int c = 0; c < d.n_contadores; c++) COMPROBAR(marcadores_suma(d, e, 2, c) == 0);

  // Quitar una marca o un sí/no.
  COMPROBAR(marcadores_quitar(d, e, INICIATIVA) && e.v[INICIATIVA] == MARCADOR_NADIE);
  COMPROBAR(marcadores_quitar(d, e, BENDICION) && e.v[BENDICION] == 0);
  COMPROBAR(!marcadores_quitar(d, e, BENDICION) && !marcadores_quitar(d, e, -1));

  // Lo que no vale: un dueño de más, un valor fuera, un hueco sin usar con algo.
  EstadoMarcadores x;
  marcadores_reiniciar(d, x);
  x.v[MONARCA] = 4;
  COMPROBAR(!marcadores_validos(d, s_todos(), x));
  marcadores_reiniciar(d, x);
  x.v[DIA_NOCHE] = 2;
  COMPROBAR(!marcadores_validos(d, s_todos(), x));
  marcadores_reiniciar(d, x);
  x.v[BENDICION] = 16;
  COMPROBAR(!marcadores_validos(d, s_todos(), x));
  DefinicionJuego tres = d;
  tres.n_marcadores = 3;
  marcadores_reiniciar(tres, x);
  COMPROBAR(x.v[3] == MARCADOR_NADIE && marcadores_validos(tres, s_todos(), x));
  x.v[3] = 0;
  COMPROBAR(!marcadores_validos(tres, s_todos(), x));
}

// Paso 70.1: con la config, un marcador inactivo (en NO en FORMATO) tiene que estar vacío.
static void prueba_inactivos() {
  DefinicionJuego d = juego_magic();
  for (int m = 0; m < d.n_marcadores; m++) d.marcadores[m].ajuste = {TipoAjuste::Activable, 0, 0, 1, 0};
  ConfigPartida c = config_de_serie(d);
  c.marcadores = 1u << MONARCA;   // solo el monarca
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  COMPROBAR(marcadores_validos(d, c, e));
  COMPROBAR(marcadores_pasar(d, e, MONARCA, 1) && marcadores_validos(d, c, e));
  EstadoMarcadores x = e;
  marcadores_pasar(d, x, INICIATIVA, 0);   // la iniciativa, inactiva, con dueño
  COMPROBAR(!marcadores_validos(d, c, x) && marcadores_validos(d, s_todos(), x));
  x = e;
  marcadores_poner_valor(d, x, DIA_NOCHE, 0);
  COMPROBAR(!marcadores_validos(d, c, x));
  x = e;
  marcadores_alternar(d, x, BENDICION, 2);
  COMPROBAR(!marcadores_validos(d, c, x));
  // Sin ajuste, siempre activo, sea cual sea el bit.
  d.marcadores[INICIATIVA].ajuste = {};
  x = e;
  marcadores_pasar(d, x, INICIATIVA, 0);
  COMPROBAR(marcadores_validos(d, c, x));
}

static void prueba_catan() {
  static JuegoCargado s_catan;
  juego_de_fichero("pruebas/juegos/es/catan.json", s_catan);
  const DefinicionJuego &d = s_catan.def;
  COMPROBAR(d.n_marcadores == 2);
  const int puntos = juego_contador(d, "points");
  const int ejercito = juego_marcador(d, "army"), ruta = juego_marcador(d, "road");
  COMPROBAR(puntos == 0 && ejercito == 0 && ruta == 1);
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  COMPROBAR(marcadores_suma(d, e, 0, puntos) == 0);
  marcadores_pasar(d, e, ejercito, 1);
  COMPROBAR(marcadores_suma(d, e, 1, puntos) == 2 && marcadores_suma(d, e, 0, puntos) == 0);
  marcadores_pasar(d, e, ruta, 1);
  COMPROBAR(marcadores_suma(d, e, 1, puntos) == 4);
  marcadores_pasar(d, e, ruta, 3);
  COMPROBAR(marcadores_suma(d, e, 1, puntos) == 2 && marcadores_suma(d, e, 3, puntos) == 2);
  COMPROBAR(marcadores_suma(d, e, 1, -1) == 0 && marcadores_suma(d, e, -1, puntos) == 0);
  COMPROBAR(marcadores_de_jugador(d, e, 3) == (1 << ruta));
}

int main() {
  prueba_inactivos();
  prueba_magic();
  prueba_catan();
  return comprobar_resumen("prueba_marcadores");
}
