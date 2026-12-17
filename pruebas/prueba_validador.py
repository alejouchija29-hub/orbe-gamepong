#!/usr/bin/env python3
"""prueba_validador.py — Casos del Validador de herramientas/protocolo/comprobar_protocolo.py
(el subconjunto de JSON Schema que usan los esquemas): lo que tiene que aceptar y lo que tiene
que rechazar. Uso: python3 pruebas/prueba_validador.py (desde la raíz de orbe_app)."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "herramientas" / "protocolo"))
from comprobar_protocolo import Validador  # noqa: E402

fallos = []


def caso(nombre, esquema, x, valido):
    try:
        malos = Validador(esquema).errores(x, esquema)
    except ValueError as e:
        malos = [str(e)]
    if bool(malos) == valido:
        fallos.append(f"{nombre}: {'rechazado' if valido else 'aceptado'} ({malos})")


# Anotaciones: se ignoran.
anotado = {"type": "integer", "$comment": "nota", "examples": [1], "description": "d", "title": "t"}
caso("anotaciones", anotado, 3, True)
caso("anotaciones rechaza", anotado, "x", False)

# maxProperties
mp = {"type": "object", "maxProperties": 2}
caso("maxProperties dentro", mp, {"a": 1, "b": 2}, True)
caso("maxProperties fuera", mp, {"a": 1, "b": 2, "c": 3}, False)

# additionalProperties con un esquema dentro (los presets del juego)
ap = {
    "type": "object",
    "properties": {"name": {"type": "string"}},
    "additionalProperties": {"type": ["integer", "boolean"]},
}
caso("additionalProperties esquema: vale", ap, {"name": "A", "x": 1, "y": True}, True)
caso("additionalProperties esquema: no vale", ap, {"name": "A", "x": "s"}, False)
caso("additionalProperties esquema: propiedad conocida", ap, {"name": 3}, False)
caso("additionalProperties false", {"type": "object", "additionalProperties": False}, {"a": 1}, False)

# Una palabra que no conoce hace fallar
caso("palabra desconocida", {"type": "object", "patternProperties": {}}, {}, False)

if fallos:
    print("\n".join(fallos))
    print(f"prueba_validador: {len(fallos)} fallos")
    sys.exit(1)
print("prueba_validador: 0 fallos")
