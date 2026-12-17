// config_partida.cpp — Configuraciones predefinidas, normalización y ajustes, sin Arduino.

#include "config_partida.h"

#include <algorithm>


static bool s_contador_existe(const DefinicionJuego &def, int indice) {
  return indice >= 0 && indice < def.n_contadores && indice < CONTADORES_MAX;
}

// Cuántos jugadores puede haber con def: los del firmware y, dentro, los del juego (validado:
// JUGADORES_MIN <= minimo <= maximo <= JUGADORES_MAX). El máximo nunca queda por debajo del
// mínimo: con la definición vacía (DefinicionJuego{}, la del gestor antes de setup() y la de
// SIN JUEGOS) minimo y maximo valen 0, y std::clamp con hi < lo es comportamiento indefinido
// (en la placa daba 0 jugadores; con GCC 15 o posterior a -O0, las pruebas abortaban).
// Así, con la vacía, siempre MESA_JUGADORES_MIN (2: desde el paso 85.2 JUGADORES_MIN es 1, y la
// partida de uno es cosa de los juegos que lo piden).
static int s_jugadores_min(const DefinicionJuego &def) {
  return def.jugadores.minimo < JUGADORES_MIN ? MESA_JUGADORES_MIN
                                              : std::max(JUGADORES_MIN, def.jugadores.minimo);
}

static int s_jugadores_max(const DefinicionJuego &def) {
  return std::max(s_jugadores_min(def), std::min(JUGADORES_MAX, def.jugadores.maximo));
}

bool config_elige_jugadores(const DefinicionJuego &def) {
  return s_jugadores_min(def) < s_jugadores_max(def);
}

ConfigPartida config_de_serie(const DefinicionJuego &def) {
  ConfigPartida c;
  c.jugadores = def.jugadores.de_serie;
  // Paso 65: TURNOS de serie según el juego ("turns"): SÍ sin decir nada (hasta entonces, NO).
  c.turnos = def.turnos == TurnosJuego::Activados;
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    const AjusteContador &a = def.contadores[i].ajuste;
    c.ajustes[i] = a.tipo == TipoAjuste::Ninguno ? 0 : a.de_serie;
  }
  // Los marcadores activables (paso 70.1), con su de serie.
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    const AjusteContador &a = def.marcadores[m].ajuste;
    if (a.tipo == TipoAjuste::Activable && a.de_serie != 0) {
      c.marcadores = static_cast<uint8_t>(c.marcadores | (1u << m));
    }
  }
  return config_normalizada(def, c);
}

ConfigPartida config_preset(const DefinicionJuego &def, const char *id) {
  ConfigPartida c = config_de_serie(def);
  config_poner_modo(def, c, juego_preset(def, id));
  return c;
}

ConfigPartida config_commander(const DefinicionJuego &def) {
  return config_preset(def, "commander");
}

ConfigPartida config_estandar(const DefinicionJuego &def) {
  return config_preset(def, "standard");
}

bool vista_vale(Disposicion d, int jugadores) {
  switch (d) {
    case Disposicion::Frente: return jugadores >= VISTA_FRENTE_MIN && jugadores <= VISTA_FRENTE_MAX;
    case Disposicion::Lista: return jugadores >= VISTA_LISTA_MIN && jugadores <= VISTA_LISTA_MAX;
    case Disposicion::Foco: return jugadores >= VISTA_FOCO_MIN && jugadores <= VISTA_FOCO_MAX;
    case Disposicion::Alrededor: return jugadores >= VISTA_MESA_MIN && jugadores <= VISTA_MESA_MAX;
    case Disposicion::DosYDos: return jugadores >= VISTA_DOSYDOS_MIN && jugadores <= VISTA_DOSYDOS_MAX;
    case Disposicion::Solo: return jugadores >= VISTA_SOLO_MIN && jugadores <= VISTA_SOLO_MAX;
    case Disposicion::Uno: break;   // reservada
  }
  return false;
}

// Si la vista de c no vale con sus jugadores, pasa a MESA (que vale con 2 o más) y, con 1, a SOLO
// (la única que vale). UNO se queda
// como está: la pasa a FOCO config_sin_uno, que es quien sabe que viene de una versión vieja.
// Va en las normalizaciones (paso 85.1), así que la config de serie, un modo, lo guardado y lo
// que llega por el protocolo nunca dejan una vista que no cabe con sus jugadores.
static void s_corregir_vista(ConfigPartida &c) {
  if (c.disposicion == Disposicion::Uno || vista_vale(c.disposicion, c.jugadores)) return;
  c.disposicion = c.jugadores < MESA_JUGADORES_MIN ? Disposicion::Solo : Disposicion::Alrededor;
}

ConfigPartida config_normalizada_comun(ConfigPartida c) {
  c.jugadores = std::clamp(c.jugadores, JUGADORES_MIN, JUGADORES_MAX);
  c.disposicion = static_cast<Disposicion>(
      std::clamp(static_cast<int>(c.disposicion), 0, DISPOSICIONES - 1));
  // Los colores, de J1 a J4: uno fuera de rango o igual al de un jugador anterior pasa
  // al primer índice libre, el que no lleve ni uno anterior (ya arreglado) ni uno
  // posterior (tal como viene): así se respetan los que ya estaban bien. Siempre hay
  // alguno, porque los otros 3 ocupan como mucho 3 de los CONFIG_COLORES.
  for (int j = 0; j < JUGADORES_MAX; j++) {
    bool valido = c.colores[j] < CONFIG_COLORES;
    for (int k = 0; k < j && valido; k++) valido = c.colores[k] != c.colores[j];
    if (valido) continue;
    for (int color = 0; color < CONFIG_COLORES; color++) {
      bool libre = true;
      for (int k = 0; k < JUGADORES_MAX && libre; k++) {
        if (k != j) libre = c.colores[k] != color;
      }
      if (libre) {
        c.colores[j] = static_cast<uint8_t>(color);
        break;
      }
    }
  }
  // Los nombres (paso 62): en línea en app/nombres.h (el oráculo de la web no enlaza
  // nombres.cpp).
  nombres_normalizar(c.nombres, c.jugadores);
  s_corregir_vista(c);
  return c;
}

ConfigPartida config_normalizada(const DefinicionJuego &def, ConfigPartida c) {
  c = config_normalizada_comun(c);
  // Los jugadores, también en los del juego (validado: dentro de los del firmware).
  c.jugadores = std::clamp(c.jugadores, s_jugadores_min(def), s_jugadores_max(def));
  for (int i = 0; i < CONTADORES_MAX; i++) {
    if (!s_contador_existe(def, i)) {
      c.ajustes[i] = 0;
      continue;
    }
    const AjusteContador &a = def.contadores[i].ajuste;
    switch (a.tipo) {
      case TipoAjuste::Inicio: c.ajustes[i] = std::clamp(c.ajustes[i], a.minimo, a.maximo); break;
      case TipoAjuste::Activable: c.ajustes[i] = c.ajustes[i] != 0 ? 1 : 0; break;
      case TipoAjuste::Ninguno: c.ajustes[i] = 0; break;
    }
  }
  // Paso 70.1: solo los bits de los marcadores con ajuste; los demás, a 0.
  uint8_t bits = 0;
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (def.marcadores[m].ajuste.tipo == TipoAjuste::Activable) bits = static_cast<uint8_t>(bits | (1u << m));
  }
  c.marcadores = static_cast<uint8_t>(c.marcadores & bits);
  // Un juego sin turnos (paso 65, "turns": "none") nunca los lleva.
  if (def.turnos == TurnosJuego::Ninguno) c.turnos = false;
  // Los jugadores del juego pueden haber dejado la vista sin sitio (DOS Y DOS con un máximo de 2).
  s_corregir_vista(c);
  return c;
}

bool config_marcador_activo(const DefinicionJuego &def, const ConfigPartida &c, int m) {
  if (m < 0 || m >= def.n_marcadores || m >= MARCADORES_MAX) return false;
  if (def.marcadores[m].ajuste.tipo != TipoAjuste::Activable) return true;
  return (c.marcadores >> m) & 1u;
}

bool config_contador_activo(const DefinicionJuego &def, const ConfigPartida &c, int indice) {
  if (!s_contador_existe(def, indice)) return false;
  const DefContador &d = def.contadores[indice];
  // Con 1 jugador no hay rivales (paso 85.3): los contadores por rival (COMANDANTE) no se juegan,
  // aunque el ajuste esté en SÍ. Es el único sitio que lo dice: Partida::contador_activo, el radial
  // y FORMATO preguntan aquí.
  if (d.por_rival && c.jugadores < 2) return false;
  if (d.principal || d.ajuste.tipo != TipoAjuste::Activable) return true;
  return c.ajustes[indice] != 0;
}

int config_contador_inicio(const DefinicionJuego &def, const ConfigPartida &c, int indice) {
  if (!s_contador_existe(def, indice)) return 0;
  const DefContador &d = def.contadores[indice];
  return d.ajuste.tipo == TipoAjuste::Inicio ? c.ajustes[indice] : d.inicio;
}

// Suma pasos a valor sin salirse de [minimo, maximo].
static ResultadoAjuste s_sumar_numero(int &valor, int minimo, int maximo, int pasos) {
  if (pasos == 0) return ResultadoAjuste::SinCambio;
  // En long long para que valor + pasos no desborde con pasos enormes (como Carrusel).
  const long long destino = static_cast<long long>(valor) + pasos;
  if (destino < minimo || destino > maximo) {
    valor = destino < minimo ? minimo : maximo;
    return ResultadoAjuste::Tope;
  }
  valor = static_cast<int>(destino);
  return ResultadoAjuste::Cambio;
}

// Un sí/no: pasos > 0 lo enciende y pasos < 0 lo apaga.
static ResultadoAjuste s_sumar_si_no(bool &valor, int pasos) {
  if (pasos == 0) return ResultadoAjuste::SinCambio;
  const bool nuevo = pasos > 0;
  if (valor == nuevo) return ResultadoAjuste::Tope;
  valor = nuevo;
  return ResultadoAjuste::Cambio;
}

ResultadoAjuste config_sumar_contador(const DefinicionJuego &def, ConfigPartida &c,
                                      int indice, int pasos) {
  c = config_normalizada(def, c);
  if (!s_contador_existe(def, indice)) return ResultadoAjuste::SinCambio;
  const AjusteContador &a = def.contadores[indice].ajuste;
  switch (a.tipo) {
    case TipoAjuste::Inicio: {
      // En long long: pasos × paso no desborda con pasos enormes.
      const long long p = static_cast<long long>(pasos) * a.paso;
      const int acotado = static_cast<int>(std::clamp<long long>(p, -2000000000LL, 2000000000LL));
      return s_sumar_numero(c.ajustes[indice], a.minimo, a.maximo, acotado);
    }
    case TipoAjuste::Activable: {
      bool activo = c.ajustes[indice] != 0;
      const ResultadoAjuste r = s_sumar_si_no(activo, pasos);
      c.ajustes[indice] = activo ? 1 : 0;
      return r;
    }
    case TipoAjuste::Ninguno: break;
  }
  return ResultadoAjuste::SinCambio;
}

ResultadoAjuste config_sumar_marcador(const DefinicionJuego &def, ConfigPartida &c, int m,
                                      int pasos) {
  c = config_normalizada(def, c);
  if (m < 0 || m >= def.n_marcadores || m >= MARCADORES_MAX) return ResultadoAjuste::SinCambio;
  if (def.marcadores[m].ajuste.tipo != TipoAjuste::Activable) return ResultadoAjuste::SinCambio;
  const uint8_t bit = static_cast<uint8_t>(1u << m);
  bool activo = (c.marcadores & bit) != 0;
  const ResultadoAjuste r = s_sumar_si_no(activo, pasos);
  c.marcadores = static_cast<uint8_t>(activo ? (c.marcadores | bit) : (c.marcadores & ~bit));
  return r;
}

// Si el elemento e (de juego_orden) tiene ajuste: es una página de CONTADORES (paso 70.1).
static bool s_con_ajuste(const DefinicionJuego &def, const ElementoJuego &e) {
  if (e.tipo == TipoElemento::Contador) {
    return s_contador_existe(def, e.indice) &&
           def.contadores[e.indice].ajuste.tipo != TipoAjuste::Ninguno;
  }
  return e.indice >= 0 && e.indice < def.n_marcadores && e.indice < MARCADORES_MAX &&
         def.marcadores[e.indice].ajuste.tipo != TipoAjuste::Ninguno;
}

int config_contadores(const DefinicionJuego &def) {
  ElementoJuego orden[JUEGO_ORDEN_MAX];
  const int n_orden = juego_orden(def, orden);
  int n = 0;
  for (int k = 0; k < n_orden; k++) {
    if (s_con_ajuste(def, orden[k])) n++;
  }
  return n;
}

FilaFormato config_contador_fila(const DefinicionJuego &def, int i) {
  if (i < 0) return {TipoFilaFormato::Contador, -1};
  ElementoJuego orden[JUEGO_ORDEN_MAX];
  const int n_orden = juego_orden(def, orden);
  int k = i;
  for (int o = 0; o < n_orden; o++) {
    if (!s_con_ajuste(def, orden[o]) || k-- != 0) continue;
    if (orden[o].tipo == TipoElemento::Contador) return {TipoFilaFormato::Contador, orden[o].indice};
    return {TipoFilaFormato::Marcador, -1, orden[o].indice};
  }
  return {TipoFilaFormato::Contador, -1};
}

// Si el elemento e (de juego_orden) es activable (paso 72.6): un contador Activable o un marcador
// con ajuste (los marcadores con ajuste son siempre Activable: juego_validar).
static bool s_activable(const DefinicionJuego &def, const ElementoJuego &e) {
  if (!s_con_ajuste(def, e)) return false;
  if (e.tipo == TipoElemento::Marcador) return def.marcadores[e.indice].ajuste.tipo == TipoAjuste::Activable;
  return def.contadores[e.indice].ajuste.tipo == TipoAjuste::Activable;
}

int config_activables(const DefinicionJuego &def) {
  ElementoJuego orden[JUEGO_ORDEN_MAX];
  const int n_orden = juego_orden(def, orden);
  int n = 0;
  for (int k = 0; k < n_orden; k++) {
    if (s_activable(def, orden[k])) n++;
  }
  return n;
}

FilaFormato config_activable_fila(const DefinicionJuego &def, int i) {
  if (i < 0) return {TipoFilaFormato::Contador, -1};
  ElementoJuego orden[JUEGO_ORDEN_MAX];
  const int n_orden = juego_orden(def, orden);
  int k = i;
  for (int o = 0; o < n_orden; o++) {
    if (!s_activable(def, orden[o]) || k-- != 0) continue;
    if (orden[o].tipo == TipoElemento::Contador) return {TipoFilaFormato::Contador, orden[o].indice};
    return {TipoFilaFormato::Marcador, -1, orden[o].indice};
  }
  return {TipoFilaFormato::Contador, -1};
}

// Si FORMATO lleva MODO (paso 65): con algún modo en el juego.
static bool s_con_modo(const DefinicionJuego &def) { return def.n_presets > 0; }
// Si FORMATO lleva TURNOS (paso 65): salvo en un juego sin turnos ("turns": "none").
static bool s_con_turnos(const DefinicionJuego &def) { return def.turnos != TurnosJuego::Ninguno; }

int config_filas(const DefinicionJuego &def) {
  // (MODO,) JUGADORES, (contadores,) VISTA y (TURNOS).
  return (s_con_modo(def) ? 1 : 0) + (config_contadores(def) > 0 ? 3 : 2) + (s_con_turnos(def) ? 1 : 0);
}

FilaFormato config_fila(const DefinicionJuego &def, int i) {
  const int filas = config_filas(def);
  if (i < 0 || i >= filas) return {TipoFilaFormato::Contador, -1};
  if (s_con_modo(def)) {
    if (i == 0) return {TipoFilaFormato::Modo};
    i--;
  }
  if (i == 0) return {TipoFilaFormato::GrupoJugadores};
  const int sin_modo = filas - (s_con_modo(def) ? 1 : 0);
  if (s_con_turnos(def)) {
    if (i == sin_modo - 2) return {TipoFilaFormato::Vista};
    if (i == sin_modo - 1) return {TipoFilaFormato::Turnos};
  } else if (i == sin_modo - 1) {
    return {TipoFilaFormato::Vista};
  }
  // La de en medio, que solo existe con algún contador con ajuste.
  if (config_contadores(def) == 1) return config_contador_fila(def, 0);
  return {TipoFilaFormato::Contadores};
}

// Las vistas que ofrece la rueda de VISTA, en su orden: las que valen con los jugadores de c
// (vista_vale), sin UNO (reservada desde el paso 72.3). Devuelve cuántas.
static int s_vistas(const ConfigPartida &c, Disposicion (&salida)[DISPOSICIONES]) {
  int n = 0;
  for (int d = 0; d < DISPOSICIONES; d++) {
    const Disposicion v = static_cast<Disposicion>(d);
    if (vista_vale(v, c.jugadores)) salida[n++] = v;
  }
  return n;
}

static ResultadoAjuste s_sumar_fila(const DefinicionJuego &def, ConfigPartida &c, FilaFormato f,
                                    int pasos) {
  switch (f.tipo) {
    case TipoFilaFormato::Jugadores:
      return s_sumar_numero(c.jugadores, s_jugadores_min(def), s_jugadores_max(def), pasos);
    case TipoFilaFormato::Contador: return config_sumar_contador(def, c, f.contador, pasos);
    case TipoFilaFormato::Marcador: return config_sumar_marcador(def, c, f.marcador, pasos);
    case TipoFilaFormato::Vista: {
      Disposicion vistas[DISPOSICIONES];
      const int n = s_vistas(c, vistas);
      // c ya viene corregido (config_sumar lo normaliza): su vista está en la rueda, salvo UNO
      // (reservada), que parte de FOCO, a donde la lleva config_sin_uno.
      int k = 0;
      const Disposicion parte_de = c.disposicion == Disposicion::Uno ? Disposicion::Foco : c.disposicion;
      for (int i = 0; i < n; i++) {
        if (vistas[i] == parte_de) k = i;
      }
      const ResultadoAjuste r = s_sumar_numero(k, 0, n - 1, pasos);
      c.disposicion = vistas[k];
      return r;
    }
    case TipoFilaFormato::GrupoJugadores: return ResultadoAjuste::SinCambio;   // su submenú
    case TipoFilaFormato::Contadores: return ResultadoAjuste::SinCambio;   // su submenú
    // El juego no es de la config: lo elige el gestor.
    case TipoFilaFormato::Juego: return ResultadoAjuste::SinCambio;
    case TipoFilaFormato::Turnos: return s_sumar_si_no(c.turnos, pasos);
    case TipoFilaFormato::Modo: {
      // Por los modos, con tope. Desde PERSONALIZADO (ninguno), hacia delante el primero y
      // hacia atrás el último (y más pasos, más allá, con tope).
      const int n = def.n_presets;
      if (pasos == 0 || n <= 0) return ResultadoAjuste::SinCambio;
      const int actual = config_modo(def, c);
      if (actual < 0) {
        config_poner_modo(def, c, pasos > 0 ? std::min(pasos - 1, n - 1) : std::max(n + pasos, 0));
        return ResultadoAjuste::Cambio;
      }
      // Como los demás valores: pasada la punta, se queda en ella y es un tope.
      int destino = actual;
      const ResultadoAjuste r = s_sumar_numero(destino, 0, n - 1, pasos);
      if (destino != actual) config_poner_modo(def, c, destino);
      return r;
    }
  }
  return ResultadoAjuste::SinCambio;
}

bool config_sin_uno(ConfigPartida &c) {
  if (c.disposicion != Disposicion::Uno) return false;
  c.disposicion = Disposicion::Foco;
  s_corregir_vista(c);   // con 1 jugador, FOCO no vale
  return true;
}

ResultadoAjuste config_sumar(const DefinicionJuego &def, ConfigPartida &c, FilaFormato f,
                             int pasos) {
  c = config_normalizada(def, c);
  const ResultadoAjuste r = s_sumar_fila(def, c, f, pasos);
  // Jugadores, Modo y Vista pueden dejar DOS Y DOS con menos de 4 jugadores.
  s_corregir_vista(c);
  return r;
}

int config_modo(const DefinicionJuego &def, const ConfigPartida &config) {
  const ConfigPartida c = config_normalizada(def, config);
  for (int p = 0; p < def.n_presets && p < PRESETS_MAX; p++) {
    ConfigPartida suya = c;
    config_poner_modo(def, suya, p);
    // Solo cuenta lo que pone un modo: los jugadores y los ajustes.
    // Desde el paso 70.1, también los marcadores que nombra: poner el modo deja los demás como
    // están, así que la máscara entera solo cambia en los suyos (activar MONARCA a mano en
    // COMMANDER, que no lo nombra, no lo pasa a PERSONALIZADO).
    bool igual = suya.jugadores == c.jugadores && suya.marcadores == c.marcadores;
    for (int i = 0; i < CONTADORES_MAX && igual; i++) igual = suya.ajustes[i] == c.ajustes[i];
    if (igual) return p;
  }
  return -1;
}

void config_poner_modo(const DefinicionJuego &def, ConfigPartida &c, int p) {
  if (p < 0 || p >= def.n_presets || p >= PRESETS_MAX) return;
  const PresetJuego &preset = def.presets[p];
  c.jugadores = preset.jugadores;
  for (int v = 0; v < preset.n_valores && v < PRESET_VALORES_MAX; v++) {
    const int i = juego_contador(def, preset.valores[v].contador);
    if (i >= 0) {
      c.ajustes[i] = preset.valores[v].valor;
      continue;
    }
    // Paso 70.1: un marcador con ajuste (config_normalizada quita el bit si no lo tiene).
    const int m = juego_marcador(def, preset.valores[v].contador);
    if (m < 0) continue;
    const uint8_t bit = static_cast<uint8_t>(1u << m);
    c.marcadores = static_cast<uint8_t>(preset.valores[v].valor != 0 ? (c.marcadores | bit)
                                                                     : (c.marcadores & ~bit));
  }
  c = config_normalizada(def, c);
  s_corregir_vista(c);
}

// Si algún jugador activo (de los c.jugadores primeros) que no es jugador lleva color.
static bool s_color_de_otro_activo(const ConfigPartida &c, int jugador, int color) {
  for (int k = 0; k < c.jugadores; k++) {
    if (k != jugador && c.colores[k] == color) return true;
  }
  return false;
}

ResultadoAjuste config_color_sumar(ConfigPartida &c, int jugador, int pasos) {
  c = config_normalizada_comun(c);
  if (pasos == 0 || jugador < 0 || jugador >= c.jugadores) return ResultadoAjuste::SinCambio;
  // Por cada vuelta entera a los colores que se pueden elegir (los que no llevan los
  // otros activos: CONFIG_COLORES - (c.jugadores - 1)) se vuelve al mismo: solo cuenta el
  // resto. Así un pasos enorme no da millones de vueltas.
  const int elegibles = CONFIG_COLORES - (c.jugadores - 1);
  int resto = pasos % elegibles;
  if (resto < 0) resto += elegibles;   // hacia atrás = hacia delante lo que falta
  if (resto == 0) return ResultadoAjuste::Cambio;   // una vuelta entera: el mismo color
  int color = c.colores[jugador];
  while (resto > 0) {
    color = (color + 1) % CONFIG_COLORES;
    if (!s_color_de_otro_activo(c, jugador, color)) resto--;
  }
  // Si lo llevaba uno que no juega, se queda el que deja este: siguen siendo distintos.
  for (int k = c.jugadores; k < JUGADORES_MAX; k++) {
    if (c.colores[k] == color) c.colores[k] = c.colores[jugador];
  }
  c.colores[jugador] = static_cast<uint8_t>(color);
  return ResultadoAjuste::Cambio;
}

bool config_color_poner(ConfigPartida &c, int jugador, int color) {
  if (jugador < 0 || jugador >= JUGADORES_MAX || color < 0 || color >= CONFIG_COLORES) return false;
  c = config_normalizada_comun(c);
  for (int k = 0; k < JUGADORES_MAX; k++) {
    if (k != jugador && c.colores[k] == color) c.colores[k] = c.colores[jugador];
  }
  c.colores[jugador] = static_cast<uint8_t>(color);
  return true;
}
