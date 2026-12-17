// juego_validar.cpp — Las reglas de una definición de juego, sin Arduino.

#include "juego_validar.h"

#include <string.h>

#include "config_partida.h"

static bool s_vacio(const char *s) { return s == nullptr || s[0] == '\0'; }

// Un texto de contador: de 1 a JUEGO_TEXTO_MAX bytes, todos de 0x20 a 0x5F (los que tiene
// la Montserrat 14, la de la mesa y la lista: mayúsculas sin tildes, cifras y signos).
static bool s_texto_valido(const char *s) {
  if (s_vacio(s)) return false;
  int n = 0;
  for (const char *p = s; *p != '\0'; p++, n++) {
    const unsigned char c = static_cast<unsigned char>(*p);
    if (c < 0x20 || c > 0x5F || n >= JUEGO_TEXTO_MAX) return false;
  }
  return true;
}

// El nombre de un juego: de 1 a JUEGO_NOMBRE_MAX bytes de 0x20 a 0x5F (los mismos
// caracteres que un texto de contador, con el máximo que cabe en la Montserrat 24 del
// menú: app/juego.h).
static bool s_nombre_valido(const char *s) {
  if (s_vacio(s)) return false;
  int n = 0;
  for (const char *p = s; *p != '\0'; p++, n++) {
    const unsigned char c = static_cast<unsigned char>(*p);
    if (c < 0x20 || c > 0x5F || n >= JUEGO_NOMBRE_MAX) return false;
  }
  return true;
}

// Presente y válido; si opcional, también vale sin él (nullptr). Una cadena vacía no es
// "sin él": "name_one": "" no vale.
static bool s_texto_juego_valido(const TextoJuego &t, bool opcional) {
  if (opcional && t.t == nullptr) return true;
  return s_texto_valido(t.t);
}

static bool s_es_letal(const DefContador &c, int valor) {
  switch (c.letal) {
    case CuandoLetal::IgualOMenos: return valor <= c.umbral;
    case CuandoLetal::IgualOMas:   return valor >= c.umbral;
    case CuandoLetal::Nunca:       break;
  }
  return false;
}

// Si valor está en la meta del contador. Como s_es_letal, una copia de lo de app/partida
// (contador_en_meta): juego_validar no depende de la partida.
static bool s_en_meta(const DefContador &c, int valor) {
  switch (c.gana) {
    case CuandoLetal::IgualOMenos: return valor <= c.meta;
    case CuandoLetal::IgualOMas:   return valor >= c.meta;
    case CuandoLetal::Nunca:       break;
  }
  return false;
}

// Las reglas de un contador por sí solo (sin mirar a los demás, salvo el efecto).
static ReglaJuego s_validar_contador(const DefinicionJuego &def, int indice) {
  const DefContador &c = def.contadores[indice];
  if (c.principal &&
      (c.por_rival || c.ajuste.tipo == TipoAjuste::Activable ||
       c.efecto.tipo != TipoEfecto::Ninguno)) {
    return ReglaJuego::PrincipalRaro;
  }
  if (!s_texto_juego_valido(c.nombre, false) || !s_texto_juego_valido(c.nombre_uno, true) ||
      !s_texto_juego_valido(c.etiqueta_mesa, false)) {
    return ReglaJuego::Texto;
  }
  if (s_vacio(c.icono) || s_vacio(c.tono)) return ReglaJuego::IconoTono;
  if (c.minimo > c.maximo || c.inicio < c.minimo || c.inicio > c.maximo ||
      c.minimo < JUEGO_VALOR_MIN || c.maximo > JUEGO_VALOR_MAX) {
    return ReglaJuego::Rango;
  }
  if (c.paso_rueda < 1 || c.paso_rueda > c.maximo - c.minimo) return ReglaJuego::PasoRueda;
  if (c.letal != CuandoLetal::Nunca && (c.umbral < c.minimo || c.umbral > c.maximo)) {
    return ReglaJuego::Letal;
  }
  if (s_es_letal(c, c.inicio)) return ReglaJuego::InicioLetal;
  // La meta (paso 49), como el letal: dentro del rango y sin empezar en ella. Y nunca en
  // el mismo contador que el letal (¿qué sería llegar a los dos?) ni en uno por rival (la
  // meta es del jugador, no de cada rival).
  if (c.gana != CuandoLetal::Nunca && (c.meta < c.minimo || c.meta > c.maximo)) {
    return ReglaJuego::Meta;
  }
  if (s_en_meta(c, c.inicio)) return ReglaJuego::InicioMeta;
  if (c.gana != CuandoLetal::Nunca && (c.letal != CuandoLetal::Nunca || c.por_rival)) {
    return ReglaJuego::MetaRara;
  }

  const AjusteContador &a = c.ajuste;
  if (a.tipo == TipoAjuste::Inicio) {
    // Los extremos bastan para saber si algún valor es letal o está en la meta: los dos
    // van de un valor hacia un lado.
    if (a.minimo < c.minimo || a.maximo > c.maximo || a.minimo > a.maximo || a.paso < 1 ||
        a.de_serie < a.minimo || a.de_serie > a.maximo || a.de_serie != c.inicio ||
        s_es_letal(c, a.minimo) || s_es_letal(c, a.maximo) || s_en_meta(c, a.minimo) ||
        s_en_meta(c, a.maximo)) {
      return ReglaJuego::AjusteInicio;
    }
  } else if (a.tipo == TipoAjuste::Activable) {
    if (a.de_serie != 0 && a.de_serie != 1) return ReglaJuego::AjusteActivable;
  }

  if (c.efecto.tipo != TipoEfecto::Ninguno) {
    const int destino = juego_contador(def, c.efecto.contador);
    if (destino < 0 || destino == indice || def.contadores[destino].por_rival ||
        def.contadores[destino].efecto.tipo != TipoEfecto::Ninguno) {
      return ReglaJuego::Efecto;
    }
  }
  const bool con_fin = c.letal != CuandoLetal::Nunca || c.gana != CuandoLetal::Nunca;
  if (c.subir_es_malo && con_fin) return ReglaJuego::SubirMalo;
  if (c.atribuible && c.por_rival) return ReglaJuego::Atribuible;
  return ReglaJuego::Ninguna;
}

// El valor v para el ajuste del contador c en un preset.
static bool s_valor_preset_valido(const DefContador &c, int v) {
  switch (c.ajuste.tipo) {
    case TipoAjuste::Inicio:    return v >= c.ajuste.minimo && v <= c.ajuste.maximo;
    case TipoAjuste::Activable: return v == 0 || v == 1;
    case TipoAjuste::Ninguno:   break;
  }
  return false;
}

static ReglaJuego s_validar_preset(const DefinicionJuego &def, int indice) {
  const PresetJuego &p = def.presets[indice];
  if (s_vacio(p.id)) return ReglaJuego::IdPreset;
  for (int k = 0; k < indice; k++) {
    if (!s_vacio(def.presets[k].id) && strcmp(def.presets[k].id, p.id) == 0) {
      return ReglaJuego::IdPreset;
    }
  }
  // Su nombre (paso 65): como el del juego (cabe en la 24 de FORMATO › MODO), y sin repetir.
  if (!s_nombre_valido(p.nombre.t)) return ReglaJuego::NombrePreset;
  for (int k = 0; k < indice; k++) {
    if (!s_vacio(def.presets[k].nombre.t) && strcmp(def.presets[k].nombre.t, p.nombre.t) == 0) {
      return ReglaJuego::NombrePreset;
    }
  }
  if (p.jugadores < def.jugadores.minimo || p.jugadores > def.jugadores.maximo) {
    return ReglaJuego::PresetJugadores;
  }
  if (p.n_valores < 0 || p.n_valores > PRESET_VALORES_MAX) return ReglaJuego::PresetValor;
  bool visto[CONTADORES_MAX] = {};
  bool visto_marcador[MARCADORES_MAX] = {};
  for (int v = 0; v < p.n_valores; v++) {
    const int c = juego_contador(def, p.valores[v].contador);
    if (c >= 0) {
      if (visto[c] || !s_valor_preset_valido(def.contadores[c], p.valores[v].valor)) {
        return ReglaJuego::PresetValor;
      }
      visto[c] = true;
      continue;
    }
    // Paso 70.1: un marcador con ajuste (siempre SÍ/NO, 1 o 0). Es opcional: el modo que no lo
    // nombra no lo cambia, así que no cuenta para PresetIncompleto.
    const int m = juego_marcador(def, p.valores[v].contador);
    if (m < 0 || visto_marcador[m] || def.marcadores[m].ajuste.tipo != TipoAjuste::Activable ||
        (p.valores[v].valor != 0 && p.valores[v].valor != 1)) {
      return ReglaJuego::PresetValor;
    }
    visto_marcador[m] = true;
  }
  for (int c = 0; c < def.n_contadores; c++) {
    if (def.contadores[c].ajuste.tipo != TipoAjuste::Ninguno && !visto[c]) {
      return ReglaJuego::PresetIncompleto;
    }
  }
  return ReglaJuego::Ninguna;
}

// Las reglas de un marcador (paso 70), por sí solo salvo el id (frente a los otros y a los
// contadores) y lo que suma (frente a su contador y a las demás marcas que le suman).
static ReglaJuego s_validar_marcador(const DefinicionJuego &def, int indice) {
  const DefMarcador &m = def.marcadores[indice];
  bool mal = s_vacio(m.id) || juego_contador(def, m.id) >= 0;
  for (int k = 0; k < indice && !mal; k++) {
    mal = !s_vacio(def.marcadores[k].id) && strcmp(def.marcadores[k].id, m.id) == 0;
  }
  if (mal) return ReglaJuego::IdMarcador;
  const bool estado = m.tipo == TipoMarcador::Estado;
  if (!s_texto_valido(m.nombre.t)) return ReglaJuego::TextoMarcador;
  // Cuántos valores, antes que sus textos: sin saber cuántos hay, no se miran.
  if (estado ? (m.n_valores < 1 || m.n_valores > MARCADOR_VALORES_MAX) : m.n_valores != 0) {
    return ReglaJuego::ValoresEstado;
  }
  for (int v = 0; estado && v < m.n_valores; v++) {
    if (!s_texto_valido(m.valores[v].nombre.t)) return ReglaJuego::TextoMarcador;
  }
  if (estado) {
    for (int v = 0; v < m.n_valores; v++) {
      if (s_vacio(m.valores[v].icono) || s_vacio(m.valores[v].tono)) {
        return ReglaJuego::AspectoMarcador;
      }
    }
  } else if (s_vacio(m.icono) || s_vacio(m.tono)) {
    return ReglaJuego::AspectoMarcador;
  }
  if (m.suma.contador != nullptr) {
    const int c = juego_contador(def, m.suma.contador);
    if (m.tipo != TipoMarcador::Marca || c < 0 || def.contadores[c].por_rival ||
        m.suma.valor < 1) {
      return ReglaJuego::SumaMarcador;
    }
    // El contador guarda el total con lo que suman sus marcas (paso 70.6): con todas en el
    // mismo jugador y el inicio más alto que se pueda elegir en FORMATO, tiene que caber.
    const DefContador &dc = def.contadores[c];
    int alto = dc.inicio;
    if (dc.ajuste.tipo == TipoAjuste::Inicio && dc.ajuste.maximo > alto) alto = dc.ajuste.maximo;
    long total = alto;
    for (int k = 0; k < def.n_marcadores && k < MARCADORES_MAX; k++) {
      const DefMarcador &otra = def.marcadores[k];
      if (otra.tipo == TipoMarcador::Marca && otra.suma.contador != nullptr &&
          strcmp(otra.suma.contador, m.suma.contador) == 0 && otra.suma.valor > 0) {
        total += otra.suma.valor;
      }
    }
    if (total > dc.maximo) return ReglaJuego::SumaMarcador;
  }
  // Su ajuste (paso 70.1): sin él o SÍ/NO, como un contador activable (un marcador no tiene un
  // valor con que empezar).
  if (m.ajuste.tipo == TipoAjuste::Inicio ||
      (m.ajuste.tipo == TipoAjuste::Activable && m.ajuste.de_serie != 0 && m.ajuste.de_serie != 1)) {
    return ReglaJuego::AjusteActivable;
  }
  return ReglaJuego::Ninguna;
}

// El orden común (paso 70.1): sin "order", nada que mirar. Con él, cada contador y cada marcador
// exactamente una vez, y el primero el contador principal (el que va primero en el radial y en
// FORMATO › CONTADORES, como hasta ahora).
static bool s_orden_valido(const DefinicionJuego &def) {
  if (def.n_orden == 0) return true;
  if (def.n_orden != def.n_contadores + def.n_marcadores || def.n_orden > JUEGO_ORDEN_MAX) {
    return false;
  }
  bool contador[CONTADORES_MAX] = {};
  bool marcador[MARCADORES_MAX] = {};
  for (int k = 0; k < def.n_orden; k++) {
    const ElementoJuego &e = def.orden[k];
    const bool es_contador = e.tipo == TipoElemento::Contador;
    const int n = es_contador ? def.n_contadores : def.n_marcadores;
    if (e.indice < 0 || e.indice >= n) return false;
    bool &visto = es_contador ? contador[e.indice] : marcador[e.indice];
    if (visto) return false;
    visto = true;
  }
  const ElementoJuego &primero = def.orden[0];
  return primero.tipo == TipoElemento::Contador && primero.indice == juego_principal(def);
}

ErrorJuego juego_validar(const DefinicionJuego &def) {
  ErrorJuego e;
  if (def.formato > juego_formato_actual()) {   // paso 76: antes que nada
    e.regla = ReglaJuego::Formato;
    return e;
  }
  if (s_vacio(def.id)) {
    e.regla = ReglaJuego::IdVacio;
    return e;
  }
  if (!juego_id_valido(def.id)) {
    e.regla = ReglaJuego::IdForma;
    return e;
  }
  if (!s_nombre_valido(def.nombre.t)) {
    e.regla = ReglaJuego::NombreJuego;
    return e;
  }
  const JugadoresJuego &j = def.jugadores;
  if (j.minimo < JUGADORES_MIN || j.maximo > JUGADORES_MAX || j.minimo > j.maximo ||
      j.de_serie < j.minimo || j.de_serie > j.maximo) {
    e.regla = ReglaJuego::Jugadores;
    return e;
  }
  if (def.n_contadores < 1 || def.n_contadores > CONTADORES_MAX) {
    e.regla = ReglaJuego::NumContadores;
    return e;
  }

  // Los ids, antes que nada de cada contador: el efecto y los presets buscan por id.
  int principales = 0;
  for (int c = 0; c < def.n_contadores; c++) {
    const char *id = def.contadores[c].id;
    bool mal = s_vacio(id) || strcmp(id, "players") == 0 || strcmp(id, "name") == 0;
    for (int k = 0; k < c && !mal; k++) mal = strcmp(def.contadores[k].id, id) == 0;
    if (mal) {
      e.regla = ReglaJuego::IdContador;
      e.contador = c;
      return e;
    }
    if (def.contadores[c].principal) principales++;
  }
  if (principales != 1) {
    e.regla = ReglaJuego::Principal;
    return e;
  }
  for (int c = 0; c < def.n_contadores; c++) {
    e.regla = s_validar_contador(def, c);
    if (!e.vale()) {
      e.contador = c;
      return e;
    }
  }
  // Una meta solo sirve con "end.win", y "end.win" sin ninguna meta no gana nunca: las
  // dos cosas van juntas (paso 49).
  bool hay_meta = false;
  for (int c = 0; c < def.n_contadores; c++) {
    hay_meta = hay_meta || def.contadores[c].gana != CuandoLetal::Nunca;
  }
  if (hay_meta != (def.ganar != FinGanar::Nunca)) {
    e.regla = ReglaJuego::FinGanar;
    return e;
  }

  if (def.n_presets < 0 || def.n_presets > PRESETS_MAX) {
    e.regla = ReglaJuego::NumPresets;
    return e;
  }
  for (int p = 0; p < def.n_presets; p++) {
    e.regla = s_validar_preset(def, p);
    if (!e.vale()) {
      e.preset = p;
      return e;
    }
  }

  // Los marcadores (paso 70), los últimos: sus reglas miran a los contadores.
  if (def.n_marcadores < 0 || def.n_marcadores > MARCADORES_MAX) {
    e.regla = ReglaJuego::NumMarcadores;
    return e;
  }
  if (def.n_contadores + def.n_marcadores > JUEGO_RADIAL_HUECOS) {
    e.regla = ReglaJuego::HuecosRadial;
    return e;
  }
  for (int m = 0; m < def.n_marcadores; m++) {
    e.regla = s_validar_marcador(def, m);
    if (!e.vale()) {
      e.marcador = m;
      return e;
    }
  }
  if (!s_orden_valido(def)) e.regla = ReglaJuego::OrdenIds;
  return e;
}

const char *juego_regla_texto(ReglaJuego r) {
  switch (r) {
    case ReglaJuego::Ninguna:          return "vale";
    case ReglaJuego::IdVacio:          return "id del juego vacio";
    case ReglaJuego::IdForma:          return "id del juego no valido";
    case ReglaJuego::NombreJuego:      return "nombre del juego";
    case ReglaJuego::Jugadores:        return "jugadores";
    case ReglaJuego::NumContadores:    return "numero de contadores";
    case ReglaJuego::IdContador:       return "id de contador";
    case ReglaJuego::Principal:        return "contador principal";
    case ReglaJuego::PrincipalRaro:    return "principal por rival, activable o con efecto";
    case ReglaJuego::Texto:            return "texto de contador";
    case ReglaJuego::IconoTono:        return "icono o tono vacio";
    case ReglaJuego::Rango:            return "rango";
    case ReglaJuego::PasoRueda:        return "paso de la rueda";
    case ReglaJuego::Letal:            return "umbral letal";
    case ReglaJuego::InicioLetal:      return "empieza en letal";
    case ReglaJuego::Meta:             return "meta fuera del rango";
    case ReglaJuego::InicioMeta:       return "empieza en la meta";
    case ReglaJuego::MetaRara:         return "meta con letal o por rival";
    case ReglaJuego::AjusteInicio:     return "ajuste de inicio";
    case ReglaJuego::AjusteActivable:  return "ajuste activable";
    case ReglaJuego::Efecto:           return "efecto";
    case ReglaJuego::SubirMalo:        return "rising_is_bad con letal o meta";
    case ReglaJuego::Atribuible:       return "attributable en uno por rival";
    case ReglaJuego::FinGanar:         return "winning sin end.win o al reves";
    case ReglaJuego::NumPresets:       return "numero de presets";
    case ReglaJuego::IdPreset:         return "id de preset";
    case ReglaJuego::NombrePreset:     return "nombre de modo";
    case ReglaJuego::PresetJugadores:  return "jugadores del preset";
    case ReglaJuego::PresetValor:      return "valor del preset";
    case ReglaJuego::PresetIncompleto: return "preset incompleto";
    case ReglaJuego::NumMarcadores:    return "numero de marcadores";
    case ReglaJuego::HuecosRadial:     return "contadores y marcadores no caben en el radial";
    case ReglaJuego::IdMarcador:       return "id de marcador";
    case ReglaJuego::TextoMarcador:    return "texto de marcador";
    case ReglaJuego::AspectoMarcador:  return "icono o tono de marcador vacio";
    case ReglaJuego::ValoresEstado:    return "valores del estado";
    case ReglaJuego::SumaMarcador:     return "lo que suma la marca";
    case ReglaJuego::OrdenIds:         return "order: los ids o el principal";
    case ReglaJuego::Formato:          return "formato del juego mas nuevo que el de la placa";
  }
  return "?";
}

// El código de la regla, en inglés (paso 66): lo lee una máquina (la web, enviar_juego.py).
const char *juego_regla_nombre(ReglaJuego r) {
  switch (r) {
    case ReglaJuego::Ninguna:          return "None";
    case ReglaJuego::IdVacio:          return "IdEmpty";
    case ReglaJuego::IdForma:          return "IdInvalid";
    case ReglaJuego::NombreJuego:      return "GameName";
    case ReglaJuego::Jugadores:        return "Players";
    case ReglaJuego::NumContadores:    return "CounterCount";
    case ReglaJuego::IdContador:       return "CounterId";
    case ReglaJuego::Principal:        return "Primary";
    case ReglaJuego::PrincipalRaro:    return "PrimaryConflict";
    case ReglaJuego::Texto:            return "Text";
    case ReglaJuego::IconoTono:        return "IconTone";
    case ReglaJuego::Rango:            return "Range";
    case ReglaJuego::PasoRueda:        return "WheelStep";
    case ReglaJuego::Letal:            return "Lethal";
    case ReglaJuego::InicioLetal:      return "StartLethal";
    case ReglaJuego::Meta:             return "Winning";
    case ReglaJuego::InicioMeta:       return "StartWinning";
    case ReglaJuego::MetaRara:         return "WinningConflict";
    case ReglaJuego::AjusteInicio:     return "SettingRange";
    case ReglaJuego::AjusteActivable:  return "ToggleDefault";
    case ReglaJuego::Efecto:           return "Effect";
    case ReglaJuego::SubirMalo:        return "RisingIsBad";
    case ReglaJuego::Atribuible:       return "Attributable";
    case ReglaJuego::FinGanar:         return "EndWin";
    case ReglaJuego::NumPresets:       return "PresetCount";
    case ReglaJuego::IdPreset:         return "PresetId";
    case ReglaJuego::NombrePreset:     return "PresetName";
    case ReglaJuego::PresetJugadores:  return "PresetPlayers";
    case ReglaJuego::PresetValor:      return "PresetValue";
    case ReglaJuego::PresetIncompleto: return "PresetIncomplete";
    case ReglaJuego::NumMarcadores:    return "MarkerCount";
    case ReglaJuego::HuecosRadial:     return "RadialSlots";
    case ReglaJuego::IdMarcador:       return "MarkerId";
    case ReglaJuego::TextoMarcador:    return "MarkerText";
    case ReglaJuego::AspectoMarcador:  return "MarkerLook";
    case ReglaJuego::ValoresEstado:    return "StateValues";
    case ReglaJuego::SumaMarcador:     return "MarkerAdds";
    case ReglaJuego::OrdenIds:         return "OrderIds";
    case ReglaJuego::Formato:          return "Format";
  }
  return "?";
}
