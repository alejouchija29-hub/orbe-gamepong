#!/usr/bin/env python3
"""Manda un juego (../orbe_games/official/<idioma>/<id>/<id>.json, o cualquier otro fichero) a la placa por el
USB, lista los que tiene o borra uno (paso 48.4). Habla el protocolo 3 (JSON-RPC 2.0, paso
66; docs/protocol.md) con herramientas/protocolo/orbe_usb.py: games.send y games.chunk,
games.list, games.delete y games.read (--bajar, paso 76).

Manda el JSON canónico, el mismo con el que la placa calcula la huella (app/juego_json):
claves ordenadas, sin espacios, en UTF-8. Así el CRC32 que se anuncia en games.send es
también la huella que dirá la placa, y reformatear el fichero no cambia nada. Va en trozos
de hasta 256 bytes, cada uno esperando su respuesta; si no llega, repite el trozo (la placa
lo confirma sin añadirlo dos veces).

Uso (desde cualquier carpeta; Linux o macOS, solo la biblioteca estándar):

    python3 herramientas/juegos/enviar_juego.py ../orbe_games/official/es/magic/magic.json   # mandarlo
    python3 herramientas/juegos/enviar_juego.py --listar            # games.list
    python3 herramientas/juegos/enviar_juego.py --borrar magic      # games.delete
    python3 herramientas/juegos/enviar_juego.py --bajar magic > magic.json   # games.read
    python3 herramientas/juegos/enviar_juego.py --puerto /dev/ttyACM1 --listar

Sin --puerto, /dev/ttyACM0 (Linux) o el primer /dev/cu.usbmodem* (macOS). Sale con 0 si la
placa dice que sí y con 1 si no.
"""

import argparse
import json
import os
import sys
import time
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "protocolo"))
from orbe_usb import (ErrorRpc, ErrorUsb, Placa, bajar_juego, canonico,  # noqa: E402
                      enviar_juego, puerto_por_defecto)


def _sin_repetidas(pares):
    claves = [k for k, _ in pares]
    repetidas = sorted({k for k in claves if claves.count(k) > 1})
    if repetidas:
        # json.load se quedaría con la última sin decir nada; la placa la rechazaría.
        raise ErrorUsb(f"clave repetida en el JSON: {', '.join(repetidas)}")
    return dict(pares)


def leer_juego(ruta):
    """Lee un juego de un fichero y da su JSON canónico."""
    try:
        with open(ruta, encoding="utf-8") as f:
            datos = json.load(f, object_pairs_hook=_sin_repetidas)
    except (OSError, ValueError) as e:
        raise ErrorUsb(f"no se puede leer {ruta}: {e}") from e
    return canonico(datos)


def imprimir_lista(r):
    activo = r["active"] or "-"
    print(f"{len(r['games'])} de {r['max']} juegos; activo: {activo}; partida a medias: "
          f"{'sí' if r['game_on'] else 'no'}")
    for j in r["games"]:
        estado = "vale" if j["valid"] else f"no vale: {j.get('error', '?')}"
        print(f"  {j['id']:<16} {j['size']:>5} B  {j['hash']}  {estado:<24} {j['name'] or '?'}")


def main(argv=None):
    p = argparse.ArgumentParser(description="Manda, lista o borra juegos de la placa.")
    p.add_argument("fichero", nargs="?", help="el juego que mandar (../orbe_games/official/<idioma>/<id>/<id>.json)")
    p.add_argument("--puerto", default=None, help=f"el USB de la placa ({puerto_por_defecto()})")
    p.add_argument("--listar", action="store_true", help="los juegos de la placa")
    p.add_argument("--borrar", metavar="ID", help="borrar el juego ID")
    p.add_argument("--bajar", metavar="ID", help="escribir en la salida el JSON del juego ID de la placa")
    p.add_argument("--verboso", action="store_true", help="enseñar la depuración de la placa")
    args = p.parse_args(argv)
    if [args.fichero is not None, args.borrar is not None, args.bajar is not None,
            args.listar].count(True) != 1:
        p.error("una cosa cada vez: un fichero, --listar, --borrar ID o --bajar ID")

    try:
        datos = leer_juego(args.fichero) if args.fichero else None
        placa = Placa(args.puerto, args.verboso)
        try:
            if args.listar:
                imprimir_lista(placa.llamar("games.list"))
            elif args.borrar:
                placa.llamar("games.delete", {"id": args.borrar})
                print(f"{args.borrar}: borrado")
            elif args.bajar:
                sys.stdout.write(bajar_juego(placa, args.bajar).decode("utf-8"))
            else:
                crc = zlib.crc32(datos) & 0xFFFFFFFF
                print(f"Mandando {args.fichero}: {len(datos)} bytes canónicos, huella {crc:08x}")
                inicio = time.monotonic()
                r = enviar_juego(placa, datos)
                que = {"new": "nuevo", "replaced": "sustituye al que había",
                       "same": "ya lo tenía igual"}.get(r["result"], r["result"])
                print(f"  en {time.monotonic() - inicio:.1f} s: {r['id']} {r['hash']}, {que}")
        finally:
            placa.cerrar()
    except ErrorRpc as e:
        print(f"enviar_juego: la placa dice que no: {e}", file=sys.stderr)
        return 1
    except ErrorUsb as e:
        print(f"enviar_juego: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
