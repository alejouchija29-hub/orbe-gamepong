#!/usr/bin/env python3
"""comprobar_esquema.py — Comprueba juegos/esquema.json contra sí mismo y contra los juegos
publicados (lo corre pruebas/ejecutar.sh, junto a enums_juego):

1. toda propiedad y todo $defs tiene `description`, propia o de su $ref;
2. cada `examples` cumple su nodo;
3. cada ejemplo es un trozo literal de algún pruebas/juegos/en/*.json (los juegos de prueba, fijos)
   y en pruebas/juegos/es/ hay un homólogo en la misma ruta (la Referencia de la web enseña el de
   su idioma);
4. todos los juegos publicados, en es/ y en en/, cumplen el esquema: los de orbe_games (ORBE_JUEGOS,
   que pone su comprobar.sh, o ../orbe_games/official); sin ellos, no se comprueban;
5. juegos/esquema_scrolls.json (Scrolls, 0.78.0): todo con description, sus ejemplos lo cumplen
   y no repiten id, y los paquetes que haya (<idioma>/<juego>/scrolls/scrolls.json, en la misma carpeta) lo
   cumplen, sin id repetidos y con su <id>.png al lado. Sus topes los compara con app/scrolls.h
   pruebas/prueba_scrolls.cpp.

Si el 4 falla, manda el lector (juego_leer_json): se corrige la forma del esquema.

Uso: python3 herramientas/juegos/comprobar_esquema.py   (desde la raíz de orbe_app)
Sale con 1 si hay fallos.
"""

import json
import os
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(RAIZ / "herramientas" / "protocolo"))
from comprobar_protocolo import Validador, con_descripcion, nodos  # noqa: E402

ESQUEMA = RAIZ / "juegos" / "esquema.json"
ESQUEMA_SCROLLS = RAIZ / "juegos" / "esquema_scrolls.json"
# Los juegos de prueba del firmware (pruebas/juegos/, fijos): ahí se buscan los ejemplos del esquema.
FIJOS = RAIZ / "pruebas" / "juegos"
# Los juegos publicados viven en su repositorio, orbe_games: la carpeta de ORBE_JUEGOS (la pone su
# comprobar.sh) o ../orbe_games/official si está al lado; sin ninguna, no se comprueban (4 y los paquetes de 5).
JUEGOS = Path(os.environ["ORBE_JUEGOS"]) if os.environ.get("ORBE_JUEGOS") else RAIZ.parent / "orbe_games" / "official"
if not JUEGOS.is_absolute():
    JUEGOS = RAIZ / JUEGOS
if not JUEGOS.is_dir():
    JUEGOS = None


def trozos(x, ruta=()):
    """Todos los subárboles de un JSON, con su ruta."""
    yield ruta, x
    if isinstance(x, dict):
        for k, v in x.items():
            yield from trozos(v, ruta + (k,))
    elif isinstance(x, list):
        for i, v in enumerate(x):
            yield from trozos(v, ruta + (i,))


def en_ruta(x, ruta):
    for k in ruta:
        try:
            x = x[k]
        except (KeyError, IndexError, TypeError):
            return None
    return x


def buscar_ejemplo(ejemplo, juegos):
    """(id, ruta) del primer juego en inglés que contiene el ejemplo tal cual; ruta es una
    tupla de claves. juegos: {idioma: {id: documento}}."""
    for id_, doc in sorted(juegos["en"].items()):
        for ruta, x in trozos(doc):
            if x == ejemplo:
                return id_, ruta
    return None


def cargar_juegos(carpeta):
    """{idioma: {id: documento}}: cada juego en su carpeta (<idioma>/<id>/<id>.json, la de orbe_games
    desde su v1.2.0) o suelto (<idioma>/<id>.json, la copia fija de pruebas/juegos/)."""
    if carpeta is None:
        return {"es": {}, "en": {}}
    def ficheros(idioma):
        sueltos = (carpeta / idioma).glob("*.json")
        en_carpeta = (r for r in (carpeta / idioma).glob("*/*.json") if r.stem == r.parent.name)
        return sorted([*sueltos, *en_carpeta], key=lambda r: r.stem)
    return {
        idioma: {r.stem: json.loads(r.read_text(encoding="utf-8")) for r in ficheros(idioma)}
        for idioma in ("es", "en")
    }


def ids_repetidos(paquete):
    """Los id que salen más de una vez en un paquete de scrolls (el esquema no lo puede decir)."""
    ids = [s.get("id") for s in paquete.get("scrolls", []) if isinstance(s, dict)]
    return sorted({i for i in ids if ids.count(i) > 1})


def comprobar_scrolls():
    """Fallos de juegos/esquema_scrolls.json y de los paquetes de scrolls que haya."""
    esquema = json.loads(ESQUEMA_SCROLLS.read_text(encoding="utf-8"))
    v = Validador(esquema)
    fallos = []
    if "description" not in esquema:
        fallos.append("esquema_scrolls.json: la raíz no tiene description")
    for ruta, n, pide in nodos(esquema):
        if pide and not con_descripcion(v, n):
            fallos.append(f"esquema_scrolls.json: {ruta}: sin description (ni propia ni de su $ref)")
    ejemplos = 0
    for ruta, n in [("", esquema), *((r, x) for r, x, _ in nodos(esquema))]:
        for ejemplo in n.get("examples", []):
            ejemplos += 1
            fallos += [f"esquema_scrolls.json: {ruta or '/'}: el ejemplo no cumple: {e}" for e in v.errores(ejemplo, n)]
            if ruta == "" and ids_repetidos(ejemplo):
                fallos.append(f"esquema_scrolls.json: el ejemplo repite id: {ids_repetidos(ejemplo)}")
    paquetes = sorted(JUEGOS.glob("*/*/scrolls/scrolls.json")) if JUEGOS else []
    for r in paquetes:
        nombre = r.relative_to(JUEGOS)
        doc = json.loads(r.read_text(encoding="utf-8"))
        fallos += [f"{nombre}: {e}" for e in v.errores(doc, esquema)]
        if ids_repetidos(doc):
            fallos.append(f"{nombre}: id repetidos: {ids_repetidos(doc)}")
        if isinstance(doc, dict) and doc.get("game") != r.parent.parent.name:
            fallos.append(f"{nombre}: game {doc.get('game')!r} no es el de su carpeta")
        for s in doc.get("scrolls", []) if isinstance(doc, dict) else []:
            if isinstance(s, dict) and not (r.parent / f"{s.get('id')}.png").exists():
                fallos.append(f"{nombre}: falta {s.get('id')}.png")
    return fallos, ejemplos, len(paquetes)


def main():
    esquema = json.loads(ESQUEMA.read_text(encoding="utf-8"))
    v = Validador(esquema)
    fijos = cargar_juegos(FIJOS)
    juegos = cargar_juegos(JUEGOS)
    fallos = []
    if "description" not in esquema:
        fallos.append("la raíz no tiene description")
    for ruta, n, pide in nodos(esquema):
        if pide and not con_descripcion(v, n):
            fallos.append(f"{ruta}: sin description (ni propia ni de su $ref)")
    ejemplos = 0
    for ruta, n in [("", esquema), *((r, x) for r, x, _ in nodos(esquema))]:
        for ejemplo in n.get("examples", []):
            ejemplos += 1
            fallos += [f"{ruta or '/'}: el ejemplo no cumple: {e}" for e in v.errores(ejemplo, n)]
            hallado = buscar_ejemplo(ejemplo, fijos)
            if hallado is None:
                fallos.append(f"{ruta or '/'}: el ejemplo no es un trozo literal de ningún pruebas/juegos/en/*.json")
                continue
            id_, rr = hallado
            if id_ not in fijos["es"] or en_ruta(fijos["es"][id_], rr) is None:
                fallos.append(f"{ruta or '/'}: sin homólogo en pruebas/juegos/es/{id_}.json, en {list(rr)}")
    publicados = 0
    for idioma, docs in juegos.items():
        for id_, doc in docs.items():
            publicados += 1
            fallos += [f"{idioma}/{id_}.json: {e}" for e in v.errores(doc, esquema)]
    fallos_scrolls, ejemplos_scrolls, paquetes = comprobar_scrolls()
    fallos += fallos_scrolls
    for f in fallos:
        print(f)
    if JUEGOS is None:
        print("comprobar_esquema: sin orbe_games (ni ORBE_JUEGOS ni ../orbe_games/official): los juegos publicados no se comprueban")
    print(f"comprobar_esquema: {ejemplos} ejemplos, {publicados} juegos; scrolls: {ejemplos_scrolls} "
          f"ejemplos, {paquetes} paquetes; {len(fallos)} fallos")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
