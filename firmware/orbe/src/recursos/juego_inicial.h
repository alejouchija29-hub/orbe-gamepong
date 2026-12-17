// juego_inicial.h — Definición oficial de Magic: The Gathering en español para sembrar en LittleFS
// en el primer arranque si la carpeta /juegos está vacía.

#pragma once

static const char JUEGO_INICIAL_MAGIC[] = R"JSON({
  "format": 8,
  "game": "magic",
  "version": 7,
  "name": "MAGIC",
  "players": { "min": 2, "max": 4, "default": 4 },
  "end": { "lose": "any_counter_lethal", "finish": "one_left_standing" },
  "counters": [
    {
      "id": "life",
      "primary": true,
      "name": "VIDAS",
      "name_one": "VIDA",
      "table_label": "VIDAS",
      "icon": "heart",
      "tone": "neutral",
      "attributable": true,
      "range": { "min": -99, "max": 999 },
      "start": 40,
      "wheel": { "step": 1 },
      "lethal": { "when": "at_or_below", "value": 0 },
      "gauge": "drains",
      "setting": { "type": "start", "min": 1, "max": 999, "step": 1, "default": 40 }
    },
    {
      "id": "poison",
      "name": "VENENO",
      "table_label": "VENENO",
      "icon": "drop",
      "tone": "poison",
      "attributable": true,
      "range": { "min": 0, "max": 99 },
      "start": 0,
      "wheel": { "step": 1 },
      "lethal": { "when": "at_or_above", "value": 10 },
      "gauge": "fills",
      "setting": { "type": "toggle", "default": true }
    },
    {
      "id": "tax",
      "name": "IMPUESTO",
      "table_label": "IMPUESTO",
      "icon": "pip",
      "tone": "tax",
      "range": { "min": 0, "max": 20 },
      "start": 0,
      "wheel": { "step": 2 },
      "gauge": "fills",
      "rising_is_bad": true,
      "setting": { "type": "toggle", "default": true }
    },
    {
      "id": "commander",
      "name": "COMANDANTE",
      "table_label": "CMDR",
      "icon": "crown",
      "tone": "commander",
      "per_opponent": true,
      "range": { "min": 0, "max": 99 },
      "start": 0,
      "wheel": { "step": 1 },
      "lethal": { "when": "at_or_above", "value": 21 },
      "gauge": "fills",
      "effects": [ { "on_add": "subtract_from", "counter": "life" } ],
      "setting": { "type": "toggle", "default": true }
    }
  ],
  "markers": [
    {
      "id": "monarch",
      "type": "holder",
      "name": "MONARCA",
      "icon": "star",
      "tone": "gold",
      "setting": { "type": "toggle", "default": false }
    },
    {
      "id": "initiative",
      "type": "holder",
      "name": "INICIATIVA",
      "icon": "tower",
      "tone": "sand",
      "setting": { "type": "toggle", "default": false }
    },
    {
      "id": "daynight",
      "type": "state",
      "name": "DIA Y NOCHE",
      "values": [ { "name": "DIA", "icon": "sun", "tone": "gold" }, { "name": "NOCHE", "icon": "moon", "tone": "lilac" } ],
      "setting": { "type": "toggle", "default": false }
    },
    {
      "id": "blessing",
      "type": "flag",
      "name": "BENDICION",
      "icon": "gem",
      "tone": "mint",
      "setting": { "type": "toggle", "default": false }
    }
  ],
  "presets": {
    "commander": { "name": "COMMANDER", "players": 4, "life": 40, "poison": true, "tax": true, "commander": true },
    "standard": { "name": "ESTANDAR", "players": 2, "life": 20, "poison": true, "tax": false, "commander": false }
  }
}
)JSON";
