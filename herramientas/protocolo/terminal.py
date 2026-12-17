#!/usr/bin/env python3
"""terminal.py — Un terminal para hablar con la placa a mano por el USB (paso 66).

Lo que se escribe se manda tal cual, una línea con su "\\n" (el Intro de screen o del
monitor de Arduino manda "\\r", y la placa espera "\\n"). Lo que llega se enseña según llega:
las respuestas y los eventos del directo (JSON) y, con --logs, la depuración de la placa. Desde la
0.76 la placa no manda texto suelto: sus logs solo salen tras log.start (--logs lo manda al
conectar; antes de las líneas nuevas salen las últimas que guardó la placa, también las del
arranque) y llegan como log.event.

Atajos: una línea que es solo un método («orbe.version», «live.start», «games.list»…) se manda
como petición con el siguiente id; «live.start» seguido de nada se queda escuchando. Lo que
empieza por "{" va tal cual. Ctrl+C o Ctrl+D para salir.

Uso (Linux o macOS, solo la biblioteca estándar):

    python3 herramientas/protocolo/terminal.py                 # el puerto de siempre
    python3 herramientas/protocolo/terminal.py --puerto /dev/cu.usbmodem1101
    python3 herramientas/protocolo/terminal.py --logs          # y los logs de la placa
    python3 herramientas/protocolo/terminal.py --solo-json     # sin lo que no sea JSON (el ROM)
"""

import argparse
import json
import os
import select
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from orbe_usb import ErrorUsb, Placa, puerto_por_defecto  # noqa: E402


def linea_de_log(texto):
    """Un log.event como «[área] texto» (con el nivel delante si no es info), o None si la línea
    es otra cosa."""
    try:
        m = json.loads(texto)
    except ValueError:
        return None
    if not isinstance(m, dict) or m.get("method") != "log.event":
        return None
    p = m.get("params") or {}
    nivel = p.get("level", "info")
    marca = "" if nivel == "info" else f"{nivel.upper()} "
    return f"  [{p.get('area', '?')}] {marca}{p.get('text', '')}"


def main():
    p = argparse.ArgumentParser(description="Habla con la placa a mano por el USB.")
    p.add_argument("--puerto", default=None, help=f"el USB de la placa ({puerto_por_defecto()})")
    p.add_argument("--solo-json", action="store_true",
                   help="no enseñar lo que no sea JSON (lo que escribe el ROM al arrancar)")
    p.add_argument("--logs", action="store_true",
                   help="mandar log.start y enseñar los log.event como [área] texto")
    a = p.parse_args()
    try:
        placa = Placa(a.puerto)
    except ErrorUsb as e:
        print(f"terminal: {e}", file=sys.stderr)
        return 1
    print(f"Conectado a {placa.ruta}. Escribe un método (orbe.version, live.start…) o un JSON; "
          "Ctrl+C para salir.")
    siguiente_id = 1
    resto = b""
    try:
        if a.logs:
            os.write(placa.fd, b'{"jsonrpc":"2.0","id":0,"method":"log.start"}\n')
        while True:
            listos, _, _ = select.select([sys.stdin, placa.fd], [], [])
            if sys.stdin in listos:
                linea = sys.stdin.readline()
                if not linea:
                    break
                linea = linea.strip()
                if not linea:
                    continue
                if not linea.startswith("{"):
                    # Un método suelto, con params opcionales detrás: «history.read {"n":1,"offset":0}»
                    metodo, _, params = linea.partition(" ")
                    peticion = {"jsonrpc": "2.0", "id": siguiente_id, "method": metodo}
                    if params.strip():
                        peticion["params"] = json.loads(params)
                    siguiente_id += 1
                    linea = json.dumps(peticion, separators=(",", ":"), ensure_ascii=False)
                os.write(placa.fd, linea.encode("utf-8") + b"\n")
                print(f"→ {linea}")
            if placa.fd in listos:
                datos = os.read(placa.fd, 4096)
                if not datos:
                    print("terminal: se ha perdido la placa", file=sys.stderr)
                    return 1
                resto += datos
                while b"\n" in resto:
                    linea, resto = resto.split(b"\n", 1)
                    texto = linea.rstrip(b"\r").decode("utf-8", "replace")
                    if texto.startswith("{"):
                        print(linea_de_log(texto) or f"← {texto}")
                    elif texto and not a.solo_json:
                        print(f"  {texto}")
    except KeyboardInterrupt:
        pass
    except (OSError, ValueError) as e:
        print(f"terminal: {e}", file=sys.stderr)
        return 1
    finally:
        placa.cerrar()
    return 0


if __name__ == "__main__":
    sys.exit(main())
