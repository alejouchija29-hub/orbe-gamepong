#!/usr/bin/env python3
"""comprobar_protocolo.py — Comprueba que las conversaciones de referencia del protocolo
(protocolo/conversaciones/*.txt) cumplen protocolo/esquema.json y las reglas de JSON-RPC de
docs/protocol.md, y que las líneas del historial de protocolo/datos/*.jsonl son del formato 4.

No habla con la placa: comprueba que el documento, el esquema y las conversaciones dicen lo
mismo. Que la placa las cumpla lo prueban el firmware en el PC y la placa simulada de la web.

Valida con un subconjunto de JSON Schema 2020-12, el que usa el esquema (sin dependencias):
$ref local, type, const, enum, properties, required, additionalProperties (false o un esquema),
maxProperties, items, minItems, maxItems, minimum, maximum, minLength, maxLength, pattern, oneOf,
anyOf, allOf, not e if/then/else. Anotaciones que no valida: title, description, $comment y
examples. Una palabra que no conoce hace fallar (para no dar por bueno lo que no mira).

También comprueba que protocolo/openrpc.json (los métodos del USB para quien use herramientas
de OpenRPC) dice lo mismo que el esquema, version.h y las conversaciones, y que el esquema lleva
description en todo y ejemplos válidos y literales (comprobar_esquema y comprobar_openrpc).

Uso: python3 herramientas/protocolo/comprobar_protocolo.py   (desde la raíz de orbe_app)
Sale con 1 si hay fallos.
"""

import json
import re
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
ESQUEMA = RAIZ / "protocolo" / "esquema.json"
OPENRPC = RAIZ / "protocolo" / "openrpc.json"
VERSION_H = RAIZ / "firmware" / "orbe" / "src" / "app" / "version.h"
CONVERSACIONES = RAIZ / "protocolo" / "conversaciones"
DATOS = RAIZ / "protocolo" / "datos"
LINEA_MAX = 512  # PROTOCOLO_LINEA_MAX: lo que la placa lee
ACCIONES = {"juego", "historial", "partida", "rueda", "segundos", "pasar", "marcador", "dado", "log"}  # marcador: paso 71; dado: paso 74.8; log: paso 76

ANOTACIONES = {"$schema", "$id", "title", "description", "$comment", "examples", "$defs"}
CONOCIDAS = ANOTACIONES | {
    "$ref", "type", "const", "enum", "properties", "required", "additionalProperties",
    "maxProperties", "items",
    "minItems", "maxItems", "minimum", "maximum", "minLength", "maxLength", "pattern", "oneOf",
    "anyOf", "allOf", "not", "if", "then", "else",
}


class Validador:
    def __init__(self, esquema):
        self.raiz = esquema

    def resolver(self, ref):
        if not ref.startswith("#/"):
            raise ValueError(f"$ref no local: {ref}")
        nodo = self.raiz
        for parte in ref[2:].split("/"):
            nodo = nodo[parte.replace("~1", "/").replace("~0", "~")]
        return nodo

    def errores(self, x, s, ruta="$"):
        """Lista de fallos (vacía si x cumple s)."""
        if s is True or s == {}:
            return []
        if s is False:
            return [f"{ruta}: no se admite nada"]
        desconocidas = set(s) - CONOCIDAS
        if desconocidas:
            raise ValueError(f"palabras de esquema sin soporte: {sorted(desconocidas)}")
        f = []
        if "$ref" in s:
            f += self.errores(x, self.resolver(s["$ref"]), ruta)
        if "type" in s and not tipo_vale(x, s["type"]):
            return f + [f"{ruta}: no es {s['type']} ({json.dumps(x)[:40]})"]
        if "const" in s and not igual(x, s["const"]):
            f.append(f"{ruta}: tiene que ser {json.dumps(s['const'])}, es {json.dumps(x)[:40]}")
        if "enum" in s and not any(igual(x, e) for e in s["enum"]):
            f.append(f"{ruta}: {json.dumps(x)[:40]} no es uno de {s['enum']}")
        if isinstance(x, dict):
            props = s.get("properties", {})
            for k in s.get("required", []):
                if k not in x:
                    f.append(f"{ruta}: falta {k}")
            for k, v in x.items():
                if k in props:
                    f += self.errores(v, props[k], f"{ruta}.{k}")
                elif s.get("additionalProperties") is False:
                    f.append(f"{ruta}: sobra {k}")
                elif isinstance(s.get("additionalProperties"), dict):
                    f += self.errores(v, s["additionalProperties"], f"{ruta}.{k}")
            if "maxProperties" in s and len(x) > s["maxProperties"]:
                f.append(f"{ruta}: más de {s['maxProperties']} propiedades")
        if isinstance(x, list):
            if "items" in s:
                for i, v in enumerate(x):
                    f += self.errores(v, s["items"], f"{ruta}[{i}]")
            if len(x) < s.get("minItems", 0):
                f.append(f"{ruta}: menos de {s['minItems']} elementos")
            if "maxItems" in s and len(x) > s["maxItems"]:
                f.append(f"{ruta}: más de {s['maxItems']} elementos")
        if es_numero(x):
            if "minimum" in s and x < s["minimum"]:
                f.append(f"{ruta}: {x} < {s['minimum']}")
            if "maximum" in s and x > s["maximum"]:
                f.append(f"{ruta}: {x} > {s['maximum']}")
        if isinstance(x, str):
            if len(x) < s.get("minLength", 0):
                f.append(f"{ruta}: más corta que {s['minLength']}")
            if "maxLength" in s and len(x) > s["maxLength"]:
                f.append(f"{ruta}: más larga que {s['maxLength']}")
            if "pattern" in s and not re.search(s["pattern"], x):
                f.append(f"{ruta}: {x!r} no casa con {s['pattern']}")
        for sub in s.get("allOf", []):
            f += self.errores(x, sub, ruta)
        if "anyOf" in s and not any(not self.errores(x, sub, ruta) for sub in s["anyOf"]):
            f.append(f"{ruta}: no cumple ninguno de anyOf")
        if "oneOf" in s:
            buenos = sum(1 for sub in s["oneOf"] if not self.errores(x, sub, ruta))
            if buenos != 1:
                f.append(f"{ruta}: cumple {buenos} de oneOf (tiene que ser 1)")
        if "not" in s and not self.errores(x, s["not"], ruta):
            f.append(f"{ruta}: cumple lo que prohíbe not")
        if "if" in s:
            rama = "then" if not self.errores(x, s["if"], ruta) else "else"
            if rama in s:
                f += self.errores(x, s[rama], ruta)
        return f


def es_numero(x):
    return isinstance(x, (int, float)) and not isinstance(x, bool)


def tipo_vale(x, t):
    if isinstance(t, list):
        return any(tipo_vale(x, u) for u in t)
    return {
        "object": isinstance(x, dict),
        "array": isinstance(x, list),
        "string": isinstance(x, str),
        "integer": isinstance(x, int) and not isinstance(x, bool),
        "number": es_numero(x),
        "boolean": isinstance(x, bool),
        "null": x is None,
    }[t]


def igual(a, b):
    return type(a) is type(b) and a == b


def comprobar_conversacion(v, ruta):
    """Fallos de una conversación: la forma de cada línea y que cada petición con id tenga
    justo una respuesta suya, antes de la siguiente petición."""
    fallos = []
    pendiente = None  # (id, método, params) de la última petición con id sin contestar
    metodos = v.raiz["$defs"]["methods"]

    def cerrar(n):
        if pendiente is not None:
            fallos.append(f"{ruta}:{n}: la petición {pendiente[0]!r} se queda sin respuesta")

    lineas = ruta.read_text(encoding="utf-8").split("\n")
    for n, linea in enumerate(lineas, 1):
        if not linea.strip() or linea.startswith("#"):
            continue
        if linea.startswith("@ "):
            accion = linea[2:].split()[0]
            if accion not in ACCIONES:
                fallos.append(f"{ruta}:{n}: acción desconocida «{accion}»")
            continue
        if linea.startswith("→ "):
            texto = linea[2:]
            if len(texto.encode("utf-8")) + 1 > LINEA_MAX:
                fallos.append(f"{ruta}:{n}: la línea pasa de {LINEA_MAX} bytes")
            cerrar(n)
            pendiente = None
            if not texto.startswith("{"):
                continue  # no es del protocolo (también un lote): no se contesta
            try:
                o = json.loads(texto)
            except json.JSONDecodeError:
                pendiente = ("(no es JSON)", None, None)
                continue
            if isinstance(o, dict) and "id" in o:
                pendiente = (o.get("id"), o.get("method"), o.get("params"))
            continue
        if linea.startswith("← "):
            try:
                o = json.loads(linea[2:])
            except json.JSONDecodeError as e:
                fallos.append(f"{ruta}:{n}: la placa manda algo que no es JSON: {e}")
                continue
            fallos += [f"{ruta}:{n}: {e}" for e in v.errores(o, v.raiz["$defs"]["message"])]
            if "method" in o:
                continue  # una notificación: puede llegar en cualquier momento
            if pendiente is None:
                fallos.append(f"{ruta}:{n}: una respuesta sin petición")
                continue
            pid, metodo, params = pendiente
            esperado = pid if pid != "(no es JSON)" else None
            if o.get("id") != esperado:
                fallos.append(f"{ruta}:{n}: id {o.get('id')!r}, y la petición era {pid!r}")
            if "result" in o:
                if metodo not in metodos:
                    fallos.append(f"{ruta}:{n}: resultado de un método que no está en el esquema: {metodo}")
                else:
                    m = metodos[metodo]
                    fallos += [f"{ruta}:{n}: result{e[1:]}" for e in v.errores(o["result"], m.get("result", {}))]
                    if "params" in m:
                        fallos += [f"{ruta}:{n}: params{e[1:]}" for e in v.errores(params or {}, m["params"])]
            pendiente = None
            continue
        fallos.append(f"{ruta}:{n}: línea que no empieza por #, @, → ni ←")
    cerrar(len(lineas))
    return fallos


def nodos(n, ruta=""):
    """Recorre todos los nodos de un esquema con su ruta y si tienen que llevar description:
    cada propiedad, cada $defs y el params y el result de cada método (los items y las ramas
    de un oneOf, no). Lo usan también juegos/comprobar_esquema.py."""
    if not isinstance(n, dict):
        return
    for clave in ("properties", "$defs"):
        for k, x in n.get(clave, {}).items():
            if not isinstance(x, dict):
                continue
            if k == "methods" and clave == "$defs":
                for m, mm in x.items():
                    if isinstance(mm, dict):
                        for pr in ("params", "result"):
                            if pr in mm:
                                yield f"{ruta}/{clave}/{k}/{m}/{pr}", mm[pr], True
                                yield from nodos(mm[pr], f"{ruta}/{clave}/{k}/{m}/{pr}")
                continue
            yield f"{ruta}/{clave}/{k}", x, True
            yield from nodos(x, f"{ruta}/{clave}/{k}")
    for clave in ("items", "additionalProperties"):
        if isinstance(n.get(clave), dict):
            yield f"{ruta}/{clave}", n[clave], False
            yield from nodos(n[clave], f"{ruta}/{clave}")
    for clave in ("oneOf", "allOf"):
        for i, x in enumerate(n.get(clave, [])):
            yield f"{ruta}/{clave}/{i}", x, False
            yield from nodos(x, f"{ruta}/{clave}/{i}")


def con_descripcion(v, n, vistos=()):
    """Si un nodo tiene description, propia o de su $ref."""
    if "description" in n:
        return True
    if "$ref" in n and n["$ref"] not in vistos:
        return con_descripcion(v, v.resolver(n["$ref"]), vistos + (n["$ref"],))
    return False


def objetos_de_las_fuentes():
    """Los objetos que dan las conversaciones (los params de live.event y los result) y el
    historial de ejemplo: de ahí salen, literales, los ejemplos del esquema."""
    out = [json.loads(l) for l in (DATOS / "partida_1.jsonl").read_text(encoding="ascii").splitlines()]
    for ruta in sorted(CONVERSACIONES.glob("*.txt")):
        for linea in ruta.read_text(encoding="utf-8").split("\n"):
            if linea.startswith("← "):
                o = json.loads(linea[2:])
                if o.get("method") in ("live.event", "log.event"):
                    out.append(o["params"])
                elif isinstance(o.get("result"), dict):
                    out.append(o["result"])
    return out


# Eventos que no salen en ninguna conversación ni en el historial de ejemplo: su ejemplo está
# escrito a mano en el esquema (se valida igual, pero no tiene por qué ser literal).
SIN_FUENTE = {"ev_back", "ev_end", "ev_reopen", "ev_restore", "ev_fix", "ev_screen", "ev_coin", "ev_pick"}


def comprobar_esquema(v):
    """description en todo, y cada ejemplo del esquema cumple su nodo y, salvo los de SIN_FUENTE,
    es literal de las conversaciones o del historial de ejemplo."""
    fallos = []
    if "description" not in v.raiz:
        fallos.append("esquema.json: la raíz no tiene description")
    for ruta, n, pide in nodos(v.raiz):
        if pide and not con_descripcion(v, n):
            fallos.append(f"esquema.json: {ruta}: sin description (ni propia ni de su $ref)")
    fuentes = objetos_de_las_fuentes()
    for clave, n in v.raiz["$defs"].items():
        if not isinstance(n, dict):
            continue
        for e in n.get("examples", []):
            fallos += [f"esquema.json: $defs/{clave}: el ejemplo no cumple: {x}" for x in v.errores(e, n)]
            if clave not in SIN_FUENTE and e not in fuentes:
                fallos.append(f"esquema.json: $defs/{clave}: el ejemplo no es literal de las conversaciones ni del historial (ver SIN_FUENTE)")
            if clave in SIN_FUENTE and e in fuentes:
                fallos.append(f"esquema.json: $defs/{clave}: el ejemplo sale ya de una fuente: quitarlo de SIN_FUENTE")
    for clave in SIN_FUENTE:
        if not v.raiz["$defs"].get(clave, {}).get("examples"):
            fallos.append(f"esquema.json: $defs/{clave}: falta su ejemplo escrito a mano")
    return fallos


def pares_de_las_conversaciones():
    """(método, params, result) de cada petición con id y su respuesta buena, y los params de
    cada live.event y cada log.event (paso 76), de todas las conversaciones."""
    pares, vivos, logs = [], [], []
    for ruta in sorted(CONVERSACIONES.glob("*.txt")):
        pend = None
        for linea in ruta.read_text(encoding="utf-8").split("\n"):
            if linea.startswith("→ "):
                try:
                    o = json.loads(linea[2:])
                except json.JSONDecodeError:
                    o = None
                pend = o if isinstance(o, dict) and "id" in o else None
            elif linea.startswith("← "):
                o = json.loads(linea[2:])
                if o.get("method") == "live.event":
                    vivos.append(o["params"])
                elif o.get("method") == "log.event":
                    logs.append(o["params"])
                elif pend is not None and o.get("id") == pend["id"]:
                    if "result" in o:
                        pares.append((pend.get("method"), pend.get("params", {}), o["result"]))
                    pend = None
    return pares, vivos, logs


def normalizada(metodo, resultado):
    """orbe.version: la versión del firmware se compara por su forma, no por su valor."""
    if metodo == "orbe.version" and isinstance(resultado, dict):
        return {**resultado, "version": "X.Y.Z"}
    return resultado


def version_de(nombre):
    m = re.search(rf'#define {nombre} "([^"]+)"', VERSION_H.read_text(encoding="utf-8"))
    return m.group(1) if m else None


def comprobar_openrpc(v):
    """protocolo/openrpc.json dice lo mismo que esquema.json, version.h y las conversaciones."""
    ruta = "openrpc.json"
    if not OPENRPC.exists():
        return [f"{ruta}: no existe"]
    doc = json.loads(OPENRPC.read_text(encoding="utf-8"))
    fallos = []
    for clave in ("openrpc", "info", "methods"):
        if clave not in doc:
            fallos.append(f"{ruta}: falta {clave}")
    if fallos:
        return fallos
    if doc["info"].get("version") != version_de("ORBE_PROTOCOLO"):
        fallos.append(f"{ruta}: info.version {doc['info'].get('version')!r}, y ORBE_PROTOCOLO = {version_de('ORBE_PROTOCOLO')!r}")
    esquemas = {k: x for k, x in v.raiz["$defs"]["methods"].items() if k != "description"}
    nombres = [m.get("name") for m in doc["methods"]]
    if sorted(nombres) != sorted([*esquemas, "live.event", "log.event"]):
        fallos.append(f"{ruta}: los métodos son {nombres}, y los del esquema, {[*esquemas, 'live.event', 'log.event']}")
    pares, vivos, logs = pares_de_las_conversaciones()
    version = tuple(int(x) for x in version_de("ORBE_VERSION").split("."))

    def resolver(ref, donde):
        if not ref.startswith("esquema.json#/"):
            fallos.append(f"{ruta}: {donde}: $ref {ref} no es de esquema.json")
            return None
        try:
            return v.resolver(ref[len("esquema.json"):])
        except KeyError:
            fallos.append(f"{ruta}: {donde}: $ref {ref} no existe")
            return None

    codigos = v.raiz["$defs"]["error"]["properties"]["code"]["enum"]
    errores = doc.get("components", {}).get("errors", {})
    if sorted(e.get("code") for e in errores.values()) != sorted(codigos):
        fallos.append(f"{ruta}: components.errors no tiene los códigos del enum de error")
    for n, e in errores.items():
        for k in ("code", "message", "x-description"):
            if k not in e:
                fallos.append(f"{ruta}: components.errors.{n}: falta {k}")
    for m in doc["methods"]:
        nombre = m.get("name")
        for k in ("name", "params"):
            if k not in m:
                fallos.append(f"{ruta}: {nombre}: falta {k}")
        if not re.fullmatch(r"\d+\.\d+\.\d+", m.get("x-since", "")):
            fallos.append(f"{ruta}: {nombre}: x-since {m.get('x-since')!r} no es N.N.N")
        else:
            desde = tuple(int(x) for x in m["x-since"].split("."))
            if not (0, 66, 0) <= desde <= version:
                fallos.append(f"{ruta}: {nombre}: x-since {m['x-since']} fuera de 0.66.0 a {'.'.join(map(str, version))}")
        for r in m.get("errors", []):
            n = r.get("$ref", "").rsplit("/", 1)[-1]
            if n not in errores:
                fallos.append(f"{ruta}: {nombre}: el error {r} no está en components.errors")
        if nombre in ("live.event", "log.event"):
            if "result" in m:
                fallos.append(f"{ruta}: {nombre} es una notificación: sin result")
            resolver(m.get("x-params", {}).get("$ref", ""), f"{nombre} x-params")
            for e in m.get("examples", []):
                valor = e["params"][0]["value"]
                if valor not in (vivos if nombre == "live.event" else logs):
                    fallos.append(f"{ruta}: {nombre} {e.get('name')}: el ejemplo no es un ← literal de las conversaciones")
            continue
        if nombre not in esquemas:
            continue
        if "result" not in m:
            fallos.append(f"{ruta}: {nombre}: falta result")
            continue
        sp = esquemas[nombre].get("params", {"properties": {}, "required": []})
        props, req = sp.get("properties", {}), set(sp.get("required", []))
        if [p.get("name") for p in m["params"]] != list(props):
            fallos.append(f"{ruta}: {nombre}: params {[p.get('name') for p in m['params']]}, y el esquema, {list(props)}")
        if {p["name"] for p in m["params"] if p.get("required")} != req:
            fallos.append(f"{ruta}: {nombre}: los params obligatorios no son los de required del esquema")
        for p in m["params"]:
            esperado = f"esquema.json#/$defs/methods/{nombre}/params/properties/{p.get('name')}"
            if p.get("schema", {}).get("$ref") != esperado:
                fallos.append(f"{ruta}: {nombre}.{p.get('name')}: schema.$ref tiene que ser {esperado}")
            else:
                resolver(esperado, f"{nombre}.{p['name']}")
        esperado = f"esquema.json#/$defs/methods/{nombre}/result"
        if m["result"].get("schema", {}).get("$ref") != esperado:
            fallos.append(f"{ruta}: {nombre}: result.schema.$ref tiene que ser {esperado}")
        else:
            resolver(esperado, f"{nombre} result")
        for e in m.get("examples", []):
            params = {p["name"]: p["value"] for p in e.get("params", [])}
            resultado = e.get("result", {}).get("value")
            if "params" in esquemas[nombre]:
                fallos += [f"{ruta}: {nombre} {e.get('name')}: params{x[1:]}" for x in v.errores(params, esquemas[nombre]["params"])]
            fallos += [f"{ruta}: {nombre} {e.get('name')}: result{x[1:]}" for x in v.errores(resultado, esquemas[nombre]["result"])]
            if not any(mm == nombre and pp == params and normalizada(nombre, rr) == normalizada(nombre, resultado)
                       for mm, pp, rr in pares):
                fallos.append(f"{ruta}: {nombre} {e.get('name')}: la pareja no sale en ninguna conversación")
    return fallos


def comprobar_historial(v, ruta):
    fallos = []
    lineas = ruta.read_text(encoding="ascii").splitlines()
    defs = v.raiz["$defs"]
    for n, linea in enumerate(lineas, 1):
        o = json.loads(linea)
        if n == 1:
            esquema = defs["history_header"]
        elif n == len(lineas) and o.get("e") == "close":
            esquema = defs["history_close"]
        else:
            esquema = defs["game_event"]
        fallos += [f"{ruta}:{n}: {e}" for e in v.errores(o, esquema)]
        if n > 1 and len(linea) + 1 > 96 and o.get("e") != "close":
            fallos.append(f"{ruta}:{n}: un evento de más de 95 bytes")
    return fallos


def main():
    v = Validador(json.loads(ESQUEMA.read_text(encoding="utf-8")))
    fallos = comprobar_esquema(v) + comprobar_openrpc(v)
    conversaciones = sorted(CONVERSACIONES.glob("*.txt"))
    for ruta in conversaciones:
        fallos += comprobar_conversacion(v, ruta)
    # Los de otro formato (partida_N_formatoM.jsonl, paso 76) son de mentira y no siguen el
    # esquema del formato actual: la placa los lista sin entenderlos.
    historiales = sorted(r for r in DATOS.glob("*.jsonl") if "_formato" not in r.name)
    for ruta in historiales:
        fallos += comprobar_historial(v, ruta)
    for f in fallos:
        print(str(f).replace(str(RAIZ) + "/", ""))
    print(f"protocolo: {len(conversaciones)} conversaciones, {len(historiales)} historiales, "
          f"openrpc.json, {len(fallos)} fallos")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
