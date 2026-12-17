// guardado.cpp — Configuración, partida y ajustes de la pantalla a bytes y de vuelta
// (formato en guardado.h).

#include "guardado.h"

#include <string.h>

// --- Bytes sueltos ---

// Escribe v en p[0] (byte bajo) y p[1] (byte alto): little-endian.
static void s_escribir_u16(uint8_t *p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFF);
  p[1] = static_cast<uint8_t>(v >> 8);
}

static uint16_t s_leer_u16(const uint8_t *p) {
  return static_cast<uint16_t>(p[0] | (p[1] << 8));
}

// Un int16 se guarda como su complemento a 2: convertir un int negativo a uint16_t
// está definido (se queda con el resto módulo 65536), p. ej. -1 → 0xFFFF.
static void s_escribir_i16(uint8_t *p, int v) {
  s_escribir_u16(p, static_cast<uint16_t>(v));
}

// Y al revés: de 0x8000 en adelante son los negativos. Se hace a mano en vez de con
// static_cast<int16_t> para no depender de cómo trate el compilador ese caso.
static int s_leer_i16(const uint8_t *p) {
  const int u = s_leer_u16(p);
  return u >= 0x8000 ? u - 0x10000 : u;
}

static void s_escribir_u32(uint8_t *p, uint32_t v) {
  for (int k = 0; k < 4; k++) p[k] = static_cast<uint8_t>(v >> (8 * k));
}

static uint32_t s_leer_u32(const uint8_t *p) {
  uint32_t v = 0;
  for (int k = 0; k < 4; k++) v |= static_cast<uint32_t>(p[k]) << (8 * k);
  return v;
}

static bool s_en_rango(int v, int min, int max) {
  return v >= min && v <= max;
}

static constexpr uint8_t S_SI = 0x01;
static constexpr uint8_t S_NO = 0x00;

// --- Configuración (sin la versión) ---
// El formato sale de la definición (ver guardado.h).

// Cuántos contadores tienen cada tipo de ajuste.
static int s_cuantos(const DefinicionJuego &def, TipoAjuste tipo) {
  int n = 0;
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    if (def.contadores[i].ajuste.tipo == tipo) n++;
  }
  return n;
}

// Cuántos marcadores son activables (paso 70.1): sus bits van detrás de los de los contadores,
// en el mismo byte (contadores + marcadores <= 8, ReglaJuego::HuecosRadial, y el principal nunca
// es activable: caben siempre).
static int s_marcadores_activables(const DefinicionJuego &def) {
  int n = 0;
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (def.marcadores[m].ajuste.tipo == TipoAjuste::Activable) n++;
  }
  return n;
}

// Bytes de la configuración sin la versión (la v5; la v4, sin el byte de TURNOS).
static size_t s_config_sin_version_tam(const DefinicionJuego &def) {
  const int inicios = s_cuantos(def, TipoAjuste::Inicio);
  const int activables = s_cuantos(def, TipoAjuste::Activable) + s_marcadores_activables(def);
  return 1 + 2 * static_cast<size_t>(inicios) + (activables > 0 ? 1 : 0) + 1 + JUGADORES_MAX +
         1;
}

size_t guardado_config_tam(const DefinicionJuego &def) {
  return 1 + s_config_sin_version_tam(def);
}

size_t guardado_config_v4_tam(const DefinicionJuego &def) {
  return guardado_config_tam(def) - 1;
}

// c tiene que estar normalizada (si no, no cabría en los bytes). Siempre en la v5.
static void s_escribir_config(const DefinicionJuego &def, uint8_t *p, const ConfigPartida &c) {
  *p++ = static_cast<uint8_t>(c.jugadores);
  uint8_t bits = 0;
  int bit = 0;
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    switch (def.contadores[i].ajuste.tipo) {
      case TipoAjuste::Inicio:
        s_escribir_u16(p, static_cast<uint16_t>(c.ajustes[i]));
        p += 2;
        break;
      case TipoAjuste::Activable:
        if (c.ajustes[i] != 0) bits = static_cast<uint8_t>(bits | (1u << bit));
        bit++;
        break;
      case TipoAjuste::Ninguno: break;
    }
  }
  // Paso 70.1: los marcadores activables, detrás, en el orden de la definición.
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (def.marcadores[m].ajuste.tipo != TipoAjuste::Activable) continue;
    if ((c.marcadores >> m) & 1u) bits = static_cast<uint8_t>(bits | (1u << bit));
    bit++;
  }
  if (bit > 0) *p++ = bits;
  *p++ = static_cast<uint8_t>(c.disposicion);
  for (int j = 0; j < JUGADORES_MAX; j++) *p++ = c.colores[j];
  *p++ = c.turnos ? S_SI : S_NO;
}

// Lee y valida (la v5 o, sin v5, la v4: sin el byte de TURNOS, que queda en NO); si algo no
// cuadra devuelve false sin tocar salida.
static bool s_leer_config(const DefinicionJuego &def, const uint8_t *p, bool v5,
                          ConfigPartida &salida) {
  ConfigPartida c;
  c.jugadores = *p++;
  if (!s_en_rango(c.jugadores, JUGADORES_MIN, JUGADORES_MAX)) return false;
  if (!s_en_rango(c.jugadores, def.jugadores.minimo, def.jugadores.maximo)) return false;
  int activables = 0;
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    const AjusteContador &a = def.contadores[i].ajuste;
    if (a.tipo == TipoAjuste::Inicio) {
      c.ajustes[i] = s_leer_u16(p);
      p += 2;
      if (!s_en_rango(c.ajustes[i], a.minimo, a.maximo)) return false;   // como config_normalizada
    } else if (a.tipo == TipoAjuste::Activable) {
      activables++;
    }
  }
  activables += s_marcadores_activables(def);   // paso 70.1
  if (activables > 0) {
    const uint8_t bits = *p++;
    if ((bits >> activables) != 0) return false;   // un bit desconocido: no es nuestro
    int bit = 0;
    for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
      if (def.contadores[i].ajuste.tipo != TipoAjuste::Activable) continue;
      c.ajustes[i] = (bits >> bit) & 1;
      bit++;
    }
    for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
      if (def.marcadores[m].ajuste.tipo != TipoAjuste::Activable) continue;
      if ((bits >> bit) & 1) c.marcadores = static_cast<uint8_t>(c.marcadores | (1u << m));
      bit++;
    }
  }
  const int disposicion = *p++;
  // Una disposición que este firmware no tiene (p. ej. de uno más nuevo): no se adivina.
  if (!s_en_rango(disposicion, 0, DISPOSICIONES - 1)) return false;
  c.disposicion = static_cast<Disposicion>(disposicion);
  // Los colores: cada uno en la paleta y ninguno repetido. Un color que este firmware no
  // tiene, o dos iguales, no se arreglan: lo guardado no es nuestro (lo que se escribe
  // ya va normalizado).
  for (int j = 0; j < JUGADORES_MAX; j++) {
    if (p[j] >= CONFIG_COLORES) return false;
    for (int k = 0; k < j; k++) {
      if (p[k] == p[j]) return false;
    }
    c.colores[j] = p[j];
  }
  p += JUGADORES_MAX;
  if (v5) {
    if (*p != S_SI && *p != S_NO) return false;   // ni SÍ ni NO: no es nuestro
    c.turnos = *p == S_SI;
  }
  salida = c;
  return true;
}

size_t guardado_codificar_config(const DefinicionJuego &def, const ConfigPartida &c,
                                 uint8_t *bytes, size_t capacidad) {
  const size_t tam = guardado_config_tam(def);
  if (bytes == nullptr || capacidad < tam) return 0;
  bytes[0] = GUARDADO_VERSION;
  s_escribir_config(def, bytes + 1, config_normalizada(def, c));
  return tam;
}

// Paso 76: las versiones de la configuración que se leen, de la más nueva a la más vieja. Una
// fila por versión: los bytes que mide con la definición def (0 si no puede ser de este juego) y
// cómo se lee y se lleva a la actual. Al subir GUARDADO_VERSION, la que era la actual pasa a ser
// una fila más (su lector, con lo que deja de ser la actual) y se añade su caso en
// prueba_guardado; GUARDADO_CONFIG_DESDE es la más vieja de la tabla (docs/development.md,
// «What is saved»).
struct VersionConfig {
  uint8_t version;
  size_t (*tam)(const DefinicionJuego &);
  bool (*leer)(const DefinicionJuego &, const uint8_t *, ConfigPartida &);
};

static size_t s_tam_v5(const DefinicionJuego &def) { return guardado_config_tam(def); }
static size_t s_tam_v4(const DefinicionJuego &def) { return guardado_config_v4_tam(def); }
// La v3, solo de Magic: mide lo que su v4.
static size_t s_tam_v3(const DefinicionJuego &def) {
  return def.id != nullptr && strcmp(def.id, "magic") == 0 ? GUARDADO_CONFIG_V3_TAM : 0;
}

static bool s_leer_v5(const DefinicionJuego &def, const uint8_t *bytes, ConfigPartida &salida) {
  return s_leer_config(def, bytes + 1, true, salida);
}

// La v4 (paso 59): sin el byte de TURNOS, que queda en NO.
static bool s_leer_v4(const DefinicionJuego &def, const uint8_t *bytes, ConfigPartida &salida) {
  return s_leer_config(def, bytes + 1, false, salida);
}

// La v3 de Magic: bit 0 veneno y bit 1 comandante, sin impuesto (ver guardado.h). Mide lo que la
// v4: se lee como ella, sin TURNOS.
static bool s_leer_v3(const DefinicionJuego &def, const uint8_t *bytes, ConfigPartida &salida) {
  const uint8_t bits = bytes[GUARDADO_CONFIG_V3_BITS];
  if ((bits >> 2) != 0) return false;
  uint8_t nueva[GUARDADO_CONFIG_V3_TAM];
  memcpy(nueva, bytes, sizeof nueva);
  nueva[GUARDADO_CONFIG_V3_BITS] = static_cast<uint8_t>((bits & 1) | ((bits & 2) << 1));
  return s_leer_config(def, nueva + 1, false, salida);
}

static constexpr VersionConfig S_VERSIONES_CONFIG[] = {
    {GUARDADO_VERSION, s_tam_v5, s_leer_v5},
    {GUARDADO_VERSION - 1, s_tam_v4, s_leer_v4},
    {GUARDADO_CONFIG_V3, s_tam_v3, s_leer_v3},
};
static_assert(S_VERSIONES_CONFIG[sizeof S_VERSIONES_CONFIG / sizeof S_VERSIONES_CONFIG[0] - 1].version ==
                  GUARDADO_CONFIG_DESDE,
              "la última fila de S_VERSIONES_CONFIG es GUARDADO_CONFIG_DESDE");

size_t guardado_config_tam_version(const DefinicionJuego &def, uint8_t version) {
  for (const VersionConfig &v : S_VERSIONES_CONFIG) {
    if (v.version == version) return v.tam(def);
  }
  return 0;
}

bool guardado_decodificar_config(const DefinicionJuego &def, const uint8_t *bytes,
                                 size_t tam, ConfigPartida &salida) {
  if (bytes == nullptr || tam == 0) return false;
  for (const VersionConfig &v : S_VERSIONES_CONFIG) {
    if (bytes[0] != v.version) continue;
    const size_t esperado = v.tam(def);
    return esperado != 0 && tam == esperado && v.leer(def, bytes, salida);
  }
  return false;   // una versión que no se lee (más nueva o más vieja): no se adivina
}

// --- Partida ---

// true si el contador se guarda en 1 byte: su rango cabe en 0..255.
static bool s_en_un_byte(const DefContador &d) {
  return d.minimo >= 0 && d.maximo <= 255;
}

// Bytes del bloque de un jugador.
static size_t s_jugador_tam(const DefinicionJuego &def) {
  size_t n = 0;
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    const DefContador &d = def.contadores[i];
    n += (s_en_un_byte(d) ? 1u : 2u) * (d.por_rival ? JUGADORES_MAX : 1u);
  }
  return n;
}

size_t guardado_partida_tam(const DefinicionJuego &def) {
  return guardado_config_tam(def) + JUGADORES_MAX * s_jugador_tam(def) + GUARDADO_TURNO_TAM;
}

size_t guardado_partida_v4_tam(const DefinicionJuego &def) {
  return guardado_config_v4_tam(def) + JUGADORES_MAX * s_jugador_tam(def);
}

// Un jugador del turno: 0..n - 1, o 0xFF sin turno.
static uint8_t s_jugador_turno(int j) {
  return j == TURNOS_NINGUNO ? 0xFF : static_cast<uint8_t>(j);
}
static int s_leer_jugador_turno(uint8_t b) {
  return b == 0xFF ? TURNOS_NINGUNO : b;
}

size_t guardado_codificar_partida(const Partida &p, uint8_t *bytes, size_t capacidad) {
  return guardado_codificar_partida(p, EstadoTurnos{}, bytes, capacidad);
}

size_t guardado_codificar_partida(const Partida &p, const EstadoTurnos &t, uint8_t *bytes,
                                  size_t capacidad) {
  const DefinicionJuego &def = p.definicion();
  const size_t tam = guardado_partida_tam(def);
  if (bytes == nullptr || capacidad < tam) return 0;
  if (!turnos_valido(t, p.jugadores(), p.config().turnos)) return 0;
  bytes[0] = GUARDADO_VERSION;
  s_escribir_config(def, bytes + 1, p.config());   // Partida ya la guarda normalizada

  uint8_t *b = bytes + guardado_config_tam(def);
  for (int j = 0; j < JUGADORES_MAX; j++) {
    for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
      const DefContador &d = def.contadores[i];
      const int casillas = d.por_rival ? JUGADORES_MAX : 1;
      for (int r = 0; r < casillas; r++) {
        // Un jugador que no juega va entero a 0 (p.valor() también da 0 fuera de rango);
        // valor() ya da 0 en lo desactivado y en la casilla propia.
        const int v = j < p.jugadores() ? p.valor(j, Contador{i, r}) : 0;
        if (s_en_un_byte(d)) {
          *b++ = static_cast<uint8_t>(v);
        } else {
          s_escribir_i16(b, v);
          b += 2;
        }
      }
    }
  }
  // El turno (paso 59).
  b[0] = s_jugador_turno(t.empezo);
  b[1] = s_jugador_turno(t.juega);
  s_escribir_u16(b + 2, static_cast<uint16_t>(t.numero));
  s_escribir_u32(b + 4, t.partida_s);
  s_escribir_u32(b + 8, t.turno_s);
  return tam;
}

// Lee y valida el bloque del jugador j de una partida con config c (avanza b). Si j no
// juega, todo tiene que estar a 0; si juega, cada valor en su rango y lo que no se usa a 0.
static bool s_leer_jugador(const DefinicionJuego &def, const uint8_t *&b, int j,
                           const ConfigPartida &c, EstadoJugador &e) {
  for (int i = 0; i < def.n_contadores && i < CONTADORES_MAX; i++) {
    const DefContador &d = def.contadores[i];
    const bool activo = config_contador_activo(def, c, i);
    const int casillas = d.por_rival ? JUGADORES_MAX : 1;
    for (int r = 0; r < casillas; r++) {
      int v;
      if (s_en_un_byte(d)) {
        v = *b++;
      } else {
        v = s_leer_i16(b);
        b += 2;
      }
      if (j >= c.jugadores) {
        if (v != 0) return false;
        continue;
      }
      const bool usada = activo && (!d.por_rival || (r != j && r < c.jugadores));
      if (!s_en_rango(v, d.minimo, d.maximo)) return false;
      if (!usada && v != 0) return false;
      e.valores[i][r] = v;
    }
  }
  return true;
}

bool guardado_decodificar_partida(const uint8_t *bytes, size_t tam, Partida &salida) {
  EstadoTurnos t;
  return guardado_decodificar_partida(bytes, tam, salida, t);
}

bool guardado_decodificar_partida(const uint8_t *bytes, size_t tam, Partida &salida,
                                  EstadoTurnos &turno) {
  // Se lee con la definición de salida (la del juego que se está jugando).
  const DefinicionJuego &def = salida.definicion();
  if (bytes == nullptr) return false;
  // La v5 o la v4 (sin el byte de TURNOS ni el bloque del turno).
  bool v5;
  if (tam == guardado_partida_tam(def) && bytes[0] == GUARDADO_VERSION) {
    v5 = true;
  } else if (tam == guardado_partida_v4_tam(def) && bytes[0] == GUARDADO_VERSION - 1) {
    v5 = false;
  } else {
    return false;
  }

  ConfigPartida c;
  if (!s_leer_config(def, bytes + 1, v5, c)) return false;

  // Primero se valida todo y después se construye: si falla a medias, salida sigue igual.
  EstadoJugador estados[JUGADORES_MAX];
  const uint8_t *b = bytes + (v5 ? guardado_config_tam(def) : guardado_config_v4_tam(def));
  for (int j = 0; j < JUGADORES_MAX; j++) {
    if (!s_leer_jugador(def, b, j, c, estados[j])) return false;
  }
  EstadoTurnos t;
  if (v5) {
    t.empezo = s_leer_jugador_turno(b[0]);
    t.juega = s_leer_jugador_turno(b[1]);
    t.numero = s_leer_u16(b + 2);
    t.partida_s = s_leer_u32(b + 4);
    t.turno_s = s_leer_u32(b + 8);
    // Una sola forma de escribir cada turno: 0xFF los dos o ninguno (turnos_valido mira el
    // resto).
    if ((b[0] == 0xFF) != (b[1] == 0xFF)) return false;
    if (!turnos_valido(t, c.jugadores, c.turnos)) return false;
  }

  // Partida(def, c) deja a todos con su inicio; luego se pone a cada uno lo guardado.
  Partida p(def, c);
  for (int j = 0; j < c.jugadores; j++) p.restaurar(j, estados[j]);
  salida = p;
  turno = t;
  return true;
}

// --- Ajustes de la pantalla ---

static constexpr uint8_t S_AJUSTES_SI = S_SI;
static constexpr uint8_t S_AJUSTES_NO = S_NO;
static_assert(GUARDADO_AJUSTES_TAM == 8, "si cambia el tamaño, sube GUARDADO_AJUSTES_VERSION");

void guardado_codificar_ajustes(const AjustesPantalla &a,
                                uint8_t (&bytes)[GUARDADO_AJUSTES_TAM]) {
  const AjustesPantalla n = ajustes_normalizados(a);   // así cada campo cabe en un byte
  bytes[0] = GUARDADO_AJUSTES_VERSION;
  bytes[1] = static_cast<uint8_t>(n.brillo);
  bytes[2] = static_cast<uint8_t>(n.atenuar);
  bytes[3] = static_cast<uint8_t>(n.apagar);
  bytes[4] = n.bateria_porcentaje ? S_AJUSTES_SI : S_AJUSTES_NO;
  bytes[5] = static_cast<uint8_t>(n.idioma);
  bytes[6] = n.bluetooth ? S_AJUSTES_SI : S_AJUSTES_NO;   // paso 77 (en la v4 era la AYUDA)
  bytes[7] = n.vibracion ? S_AJUSTES_SI : S_AJUSTES_NO;   // paso 82.1 (desde la v6)
}

// Lee y valida los bytes 1-3 (brillo, atenuar y apagar), iguales en todas las versiones.
// Si algo no cuadra devuelve false sin tocar a.
static bool s_leer_ajustes_comunes(const uint8_t *bytes, AjustesPantalla &a) {
  const int brillo = bytes[1];
  const int atenuar = bytes[2];
  const int apagar = bytes[3];
  if (!s_en_rango(brillo, AJUSTES_BRILLO_MIN, AJUSTES_BRILLO_MAX)) return false;
  if (!s_en_rango(atenuar, 0, AJUSTES_ATENUAR_OPCIONES - 1)) return false;
  if (!s_en_rango(apagar, 0, AJUSTES_APAGAR_OPCIONES - 1)) return false;

  a.brillo = brillo;
  a.atenuar = atenuar;
  a.apagar = apagar;
  return true;
}

// Lee un SÍ o un NO (el byte 4, bateria_porcentaje, desde la v2; el 6, sin uso desde el
// paso 60.1, en la v4). Si no es ni SÍ ni NO devuelve false sin tocar valor.
static bool s_leer_si_no(uint8_t byte, bool &valor) {
  if (byte == S_AJUSTES_SI) {
    valor = true;
  } else if (byte == S_AJUSTES_NO) {
    valor = false;
  } else {
    return false;   // ni SÍ ni NO: no es nuestro
  }
  return true;
}

// Lee y valida el byte 5 (idioma), igual en la v3 y en la v4.
static bool s_leer_ajustes_idioma(const uint8_t *bytes, AjustesPantalla &a) {
  const int idioma = bytes[5];
  if (!s_en_rango(idioma, 0, IDIOMAS - 1)) return false;
  a.idioma = static_cast<Idioma>(idioma);
  return true;
}

bool guardado_decodificar_ajustes(const uint8_t *bytes, size_t tam, AjustesPantalla &salida) {
  if (bytes == nullptr) return false;

  // Se rellena una copia local y solo al final se pasa a salida: si algo falla a
  // medias, salida sigue igual.
  AjustesPantalla a;   // de serie: lo que no venga en los bytes se queda así

  if (tam == GUARDADO_AJUSTES_V1_TAM && bytes[0] == GUARDADO_AJUSTES_V1) {
    // v1: no tenía bateria_porcentaje ni idioma, así que se quedan los de serie.
    if (!s_leer_ajustes_comunes(bytes, a)) return false;
  } else if (tam == GUARDADO_AJUSTES_V2_TAM && bytes[0] == GUARDADO_AJUSTES_V2) {
    // v2: no tenía idioma, así que se queda el de serie.
    if (!s_leer_ajustes_comunes(bytes, a)) return false;
    if (!s_leer_si_no(bytes[4], a.bateria_porcentaje)) return false;
  } else if (tam == GUARDADO_AJUSTES_V3_TAM && bytes[0] == GUARDADO_AJUSTES_V3) {
    // v3: no tenía el byte 6 (BLUETOOTH se queda en NO).
    if (!s_leer_ajustes_comunes(bytes, a)) return false;
    if (!s_leer_si_no(bytes[4], a.bateria_porcentaje)) return false;
    if (!s_leer_ajustes_idioma(bytes, a)) return false;
  } else if (tam == GUARDADO_AJUSTES_V4_TAM && bytes[0] == GUARDADO_AJUSTES_V4) {
    // v4: el byte 6 (fue la AYUDA, pasos 53.6 a 60) solo se valida y se descarta; BLUETOOTH se
    // queda en el de serie (NO).
    if (!s_leer_ajustes_comunes(bytes, a)) return false;
    if (!s_leer_si_no(bytes[4], a.bateria_porcentaje)) return false;
    if (!s_leer_ajustes_idioma(bytes, a)) return false;
    bool byte6 = false;
    if (!s_leer_si_no(bytes[6], byte6)) return false;
  } else if (tam == GUARDADO_AJUSTES_V5_TAM && bytes[0] == GUARDADO_AJUSTES_V5) {
    // v5: no tenía el byte 7 (VIBRACIÓN se queda en el de serie, SÍ: hasta la v6 siempre vibraba).
    if (!s_leer_ajustes_comunes(bytes, a)) return false;
    if (!s_leer_si_no(bytes[4], a.bateria_porcentaje)) return false;
    if (!s_leer_ajustes_idioma(bytes, a)) return false;
    if (!s_leer_si_no(bytes[6], a.bluetooth)) return false;
  } else if (tam == GUARDADO_AJUSTES_TAM && bytes[0] == GUARDADO_AJUSTES_VERSION) {
    if (!s_leer_ajustes_comunes(bytes, a)) return false;
    if (!s_leer_si_no(bytes[4], a.bateria_porcentaje)) return false;
    if (!s_leer_ajustes_idioma(bytes, a)) return false;
    if (!s_leer_si_no(bytes[6], a.bluetooth)) return false;
    if (!s_leer_si_no(bytes[7], a.vibracion)) return false;
  } else {
    return false;   // otro tamaño, otra versión o una pareja que no casa
  }

  salida = a;
  return true;
}

// --- El juego activo y la huella ---

bool guardado_codificar_juego(const char *id, uint8_t (&bytes)[GUARDADO_JUEGO_TAM]) {
  if (!juego_id_valido(id)) return false;
  memset(bytes, 0, sizeof bytes);
  memcpy(bytes, id, strlen(id));   // cabe: juego_id_valido() pide como mucho JUEGO_ID_MAX
  return true;
}

bool guardado_decodificar_juego(const uint8_t *bytes, size_t tam,
                                char (&id)[GUARDADO_JUEGO_TAM]) {
  id[0] = '\0';
  if (bytes == nullptr || tam != GUARDADO_JUEGO_TAM) return false;
  // El id va hasta el primer 0; detrás, solo ceros (así cada id tiene una sola forma de
  // escribirse, como la config y la partida).
  size_t n = 0;
  while (n < tam && bytes[n] != 0) n++;
  if (n == tam) return false;   // sin '\0'
  for (size_t k = n; k < tam; k++) {
    if (bytes[k] != 0) return false;
  }
  char leido[GUARDADO_JUEGO_TAM];
  memcpy(leido, bytes, n + 1);
  if (!juego_id_valido(leido)) return false;
  memcpy(id, leido, n + 1);
  return true;
}

void guardado_codificar_huella(uint32_t huella, uint8_t (&bytes)[GUARDADO_HUELLA_TAM]) {
  for (size_t k = 0; k < GUARDADO_HUELLA_TAM; k++) {
    bytes[k] = static_cast<uint8_t>(huella >> (8 * k));
  }
}

uint32_t guardado_decodificar_huella(const uint8_t (&bytes)[GUARDADO_HUELLA_TAM]) {
  uint32_t h = 0;
  for (size_t k = 0; k < GUARDADO_HUELLA_TAM; k++) {
    h |= static_cast<uint32_t>(bytes[k]) << (8 * k);
  }
  return h;
}

bool guardado_es_del_juego(bool hay_huella, uint32_t guardada, uint32_t activa) {
  return (hay_huella ? guardada : GUARDADO_HUELLA_ANTERIOR) == activa;
}
