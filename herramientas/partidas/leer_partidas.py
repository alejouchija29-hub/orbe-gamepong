#!/usr/bin/env python3
"""Lee el historial de las partidas de la placa por el USB (paso 60). Habla el protocolo 3
(JSON-RPC 2.0, paso 66; docs/protocol.md) con herramientas/protocolo/orbe_usb.py:
history.list (la lista), history.read (un fichero, trozo a trozo) y history.forget (borrarlo).
Cada fichero es JSON por líneas en el formato 4 del historial (protocolo/esquema.json,
historial): la cabecera de la partida, un evento por línea y, si se cerró, el cierre.

Uso (desde cualquier carpeta; Linux o macOS, solo la biblioteca estándar):

    python3 herramientas/partidas/leer_partidas.py --listar          # history.list
    python3 herramientas/partidas/leer_partidas.py --bajar 31        # a ./00000031.jsonl
    python3 herramientas/partidas/leer_partidas.py --bajar 31 --salida /tmp/partidas
    python3 herramientas/partidas/leer_partidas.py --olvidar 30      # history.forget
    python3 herramientas/partidas/leer_partidas.py --ver 00000031.jsonl   # sin placa

--bajar comprueba el CRC32 del fichero con el que dice la lista; si el fichero crece mientras
se baja (es la partida en curso), vuelve a empezar. --ver lo enseña en texto, una línea por
evento. Sale con 0 si todo va bien y con 1 si no.
"""

import argparse
import json
import os
import sys
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "protocolo"))
from orbe_usb import ErrorUsb, Placa, bajar_partida, puerto_por_defecto  # noqa: E402

FORMATO = 4   # HISTORIAL_FORMATO (app/historial.h)
ESTADOS = {"finished": "acabada", "unfinished": "sin acabar", "ongoing": "en curso"}


def imprimir_lista(r):
    activa = r["active"] if r["active"] is not None else "-"
    print(f"{len(r['games'])} de {r['max']} partidas; en curso: {activa}")
    for f in r["games"]:
        m, s = divmod(f["dur"], 60)
        if f.get("format", FORMATO) != FORMATO:
            # Paso 76: de otro formato, la placa solo da n, uid, game, hash, size y crc.
            print(f"  {f['n']:>8}  {f['game']:<16} formato {f['format']} (no es el {FORMATO}: "
                  f"sin estado ni duración)  {f['size']:>6} B  crc {f['crc']}  placa {f['uid']}")
            continue
        print(f"  {f['n']:>8}  {f['game']:<16} {ESTADOS.get(f['status'], f['status']):<10} "
              f"{f['turns']:>4} turnos  {m}:{s:02d}  {f['size']:>6} B  crc {f['crc']}  "
              f"placa {f['uid']}")


def ver(datos):
    """Enseña un fichero en texto: la cabecera y un evento por línea."""
    lineas = datos.decode("utf-8", "replace").split("\n")
    cab = json.loads(lineas[0])
    if cab.get("orbe") != "history" or cab.get("format") != FORMATO:
        raise ErrorUsb(f"no es un historial del formato {FORMATO}")
    print(f"Partida {cab['n']} de {cab['game']} ({cab['name']}), {cab['players']} jugadores, "
          f"turnos {'sí' if cab['turns'] else 'no'}, placa {cab['uid']}")
    contadores = cab["counters"]
    nombres = [n or f"J{j + 1}" for j, n in enumerate(cab["names"])]
    # Paso 71: los marcadores (opcionales: solo en un juego que los tiene) y su tipo.
    marcadores = cab.get("markers", [])
    tipos = cab.get("marker_types", [])
    if marcadores:
        activos = [m for m, a in zip(marcadores, cab["marker_enabled"]) if a]
        print(f"  marcadores: {', '.join(activos) if activos else 'ninguno activo'}")
    for linea in lineas[1:]:
        if not linea:
            continue
        try:
            e = json.loads(linea)
        except ValueError:
            print(f"  (línea cortada: {linea[:40]}…)")
            break
        tipo = e.get("e")
        momento = f"T{e['n']} " if e.get("n") else ""
        if "t" in e:
            m, s = divmod(e["t"], 60)
            momento += f"{m}:{s:02d}"
        if tipo in ("change", "effect", "fix"):
            c = contadores[e["c"]]
            o = f" de {nombres[e['o']]}" if "o" in e else ""
            if e.get("by") == "turn":
                o += " (turno)"
            d = f" {e['d']:+d}" if "d" in e else ""
            print(f"  {momento:>12}  {tipo:<8} {nombres[e['p']]} {c}{o}{d} = {e['v']}")
        elif tipo == "marker":
            # Paso 71: «monarch a ANA (de J2)», «daynight = 1», «blessing LUIS sí».
            m = e["m"]
            if tipos[m] == "holder":
                a = nombres[e["p"]] if "p" in e else "nadie"
                de = f" (de {nombres[e['from']]})" if "from" in e else ""
                texto = f"{marcadores[m]} a {a}{de}"
            elif tipos[m] == "state":
                texto = f"{marcadores[m]} = {e['v'] if 'v' in e else 'nada'}"
            else:
                texto = f"{marcadores[m]} {nombres[e['p']]} {'sí' if e['v'] else 'no'}"
            print(f"  {momento:>12}  marker   {texto}")
        elif tipo == "close":
            marcas = f", marcas {e['marks']}" if "marks" in e else ""
            print(f"  cierre: {e['status']}, {e['result']}, fuera {e['out']}, "
                  f"{e['turns']} turnos, {e['dur']} s, finales {e['final']}{marcas}")
        else:
            j = f" {nombres[e['p']]}" if "p" in e else ""
            if tipo == "out" and "o" in e:   # quién lo tumba (historial 4, paso 68)
                j += f" por {nombres[e['o']]}" + (" (turno)" if e.get("by") == "turn" else "")
            extra = f" ({e['dur']} s de turno)" if tipo == "turn" else ""
            if tipo == "end":
                extra = f" ({e['result']}, {e['cause']})"
            print(f"  {momento:>12}  {tipo}{j}{extra}")


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    g = p.add_mutually_exclusive_group(required=True)
    g.add_argument("--listar", action="store_true", help="la lista (history.list)")
    g.add_argument("--bajar", type=int, metavar="N", help="baja el fichero de la partida N")
    g.add_argument("--olvidar", type=int, metavar="N", help="borra el de la partida N")
    g.add_argument("--ver", metavar="FICHERO", help="enseña un fichero ya bajado (sin placa)")
    p.add_argument("--salida", default=".", help="carpeta donde dejar lo bajado (--bajar)")
    p.add_argument("--puerto", default=None, help=f"el USB de la placa ({puerto_por_defecto()})")
    p.add_argument("--verboso", action="store_true")
    a = p.parse_args()
    try:
        if a.ver:
            with open(a.ver, "rb") as f:
                ver(f.read())
            return 0
        placa = Placa(a.puerto, a.verboso)
        try:
            if a.listar:
                imprimir_lista(placa.llamar("history.list", espera=10.0))
            elif a.olvidar:
                placa.llamar("history.forget", {"n": a.olvidar})
                print(f"partida {a.olvidar}: olvidada")
            else:
                lista = placa.llamar("history.list", espera=10.0)["games"]
                crc = next((f["crc"] for f in lista if f["n"] == a.bajar), None)
                if crc is None:
                    raise ErrorUsb(f"la placa no tiene la partida {a.bajar}")
                datos = bajar_partida(placa, a.bajar, crc)
                os.makedirs(a.salida, exist_ok=True)
                ruta = os.path.join(a.salida, f"{a.bajar:08d}.jsonl")
                with open(ruta, "wb") as f:
                    f.write(datos)
                print(f"{ruta}: {len(datos)} bytes, crc {zlib.crc32(datos) & 0xFFFFFFFF:08x}")
        finally:
            placa.cerrar()
    except (ErrorUsb, OSError, ValueError, KeyError) as e:
        print(f"leer_partidas: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
