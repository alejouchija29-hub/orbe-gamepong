#!/usr/bin/env python3
"""Prueba las herramientas del USB (herramientas/protocolo/orbe_usb.py, enviar_juego.py,
leer_partidas.py y enviar_scroll.py) contra una placa falsa en el PC (pasos 48.4 y 66; 0.78.0).

La placa falsa es un hilo al otro lado de un pseudoterminal (pty) que habla el protocolo 3
(JSON-RPC 2.0, docs/protocol.md) como app/protocolo: games.send y games.chunk (confirma sin
añadir un trozo repetido), games.list, games.delete, history.list y history.read, y (0.78.0)
scrolls.send, scrolls.chunk (en base64), scrolls.list y scrolls.delete. Además mete
líneas de depuración y notificaciones del directo, y puede perder una respuesta, para ver que
el cliente repite y no se lía.

Comprueba también que el JSON canónico de pruebas/juegos/es/magic.json da la huella del firmware
(53768105): el CRC que se anuncia es la huella; y que los trozos no parten un carácter y caben
en una línea.

Se ejecuta con pruebas/ejecutar.sh (solo la biblioteca estándar).
"""

import base64
import json
import os
import pty
import sys
import threading
import tty
import zlib
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True   # sin __pycache__ en herramientas/
sys.path.insert(0, str(RAIZ / "herramientas" / "protocolo"))
sys.path.insert(0, str(RAIZ / "herramientas" / "juegos"))
import enviar_juego  # noqa: E402
import orbe_usb  # noqa: E402

orbe_usb.ESPERA = 0.3   # que las pruebas no tarden

fallos = 0
hechas = 0


def comprobar(cond, que):
    global fallos, hechas
    hechas += 1
    if not cond:
        fallos += 1
        print(f"FALLO prueba_herramientas_usb: {que}")


class PlacaFalsa(threading.Thread):
    def __init__(self, fd, perder=None, historial=None):
        super().__init__(daemon=True)
        self.fd = fd
        self.perder = set(perder or [])   # offsets de games.chunk cuya primera respuesta se pierde
        self.json = None
        self.esperado = 0
        self.crc = 0
        self.juegos = {}                  # id → (bytes, huella)
        self.cuerpos = {}                 # id → el JSON recibido
        self.trozos = []                  # los offsets de cada games.chunk, en orden
        self.lineas = []                  # lo que llega, tal cual
        self.historial = historial or {}  # n → bytes
        self.scroll = None                # el que llega: [juego, id, params, bytes]
        self.scrolls = {}                 # (juego, id) → (params de scrolls.send, bytes)

    def decir(self, o):
        texto = o if isinstance(o, str) else json.dumps(o, separators=(",", ":"))
        os.write(self.fd, texto.encode("utf-8") + b"\n")

    def run(self):
        resto = b""
        while True:
            try:
                datos = os.read(self.fd, 4096)
            except OSError:
                return
            if not datos:
                return
            resto += datos
            while b"\n" in resto:
                linea, resto = resto.split(b"\n", 1)
                self.atender(linea.rstrip(b"\r"))

    def resultado(self, pid, r):
        self.decir({"jsonrpc": "2.0", "id": pid, "result": r})

    def error(self, pid, code, message, data=None):
        e = {"code": code, "message": message}
        if data is not None:
            e["data"] = data
        self.decir({"jsonrpc": "2.0", "id": pid, "error": e})

    def atender(self, linea):
        self.lineas.append(linea)
        self.decir("Bateria: 87 %")   # ruido, como la placa
        self.decir({"jsonrpc": "2.0", "method": "live.event", "params": {"e": "screen", "screen": "menu"}})
        m = json.loads(linea)
        pid, metodo, ps = m["id"], m["method"], m.get("params", {})
        if metodo == "games.send":
            self.json, self.esperado, self.crc = bytearray(), ps["size"], int(ps["crc"], 16)
            self.resultado(pid, {"received": 0})
        elif metodo == "games.chunk":
            off, datos = ps["offset"], ps["data"].encode("utf-8")
            self.trozos.append(off)
            if self.json is None:
                self.error(pid, -32010, "Offset", {"received": 0})
                return
            if off < len(self.json):
                self.resultado(pid, {"received": len(self.json)})
                return
            self.json += datos
            perder = off in self.perder
            self.perder.discard(off)
            if len(self.json) < self.esperado:
                if not perder:
                    self.resultado(pid, {"received": len(self.json)})
                return
            todo = bytes(self.json)
            self.json = None
            if zlib.crc32(todo) != self.crc:
                self.error(pid, -32002, "Crc")
                return
            ident = json.loads(todo)["game"]
            nuevo = ident not in self.juegos
            self.juegos[ident] = (len(todo), self.crc)
            self.cuerpos[ident] = todo
            if not perder:
                self.resultado(pid, {"result": "new" if nuevo else "same", "id": ident,
                                     "hash": f"{self.crc:08x}"})
        elif metodo == "games.list":
            self.resultado(pid, {"max": 8, "active": None, "game_on": False, "games": [
                {"id": i, "size": n, "hash": f"{h:08x}", "valid": True, "name": "MI JUEGO"}
                for i, (n, h) in sorted(self.juegos.items())]})
        elif metodo == "games.delete":
            if self.juegos.pop(ps["id"], None) is None:
                self.error(pid, -32005, "NotFound")
            else:
                self.resultado(pid, {})
        elif metodo == "games.read":
            cuerpo = self.cuerpos.get(ps["id"])
            if cuerpo is None:
                self.error(pid, -32005, "NotFound")
                return
            trozo = cuerpo[ps.get("offset", 0):ps.get("offset", 0) + 256]
            while trozo and ps.get("offset", 0) + len(trozo) < len(cuerpo):   # sin partir un carácter
                try:
                    trozo.decode("utf-8")
                    break
                except UnicodeDecodeError:
                    trozo = trozo[:-1]
            self.resultado(pid, {"size": len(cuerpo), "data": trozo.decode("utf-8"),
                                 "end": ps.get("offset", 0) + len(trozo) >= len(cuerpo)})
        elif metodo == "history.read":
            datos = self.historial.get(ps["n"])
            if datos is None:
                self.error(pid, -32005, "NotFound")
                return
            trozo = datos[ps["offset"]:ps["offset"] + 256]
            self.resultado(pid, {"size": len(datos), "data": trozo.decode(),
                                 "end": ps["offset"] + len(trozo) >= len(datos)})
        elif metodo == "scrolls.send":
            self.scroll = [ps, bytearray()]
            self.resultado(pid, {"received": 0})
        elif metodo == "scrolls.chunk":
            off, datos = ps["offset"], base64.b64decode(ps["data"])
            self.trozos.append(off)
            if self.scroll is None:
                self.error(pid, -32010, "Offset", {"received": 0})
                return
            envio, recibido = self.scroll
            if off < len(recibido):
                self.resultado(pid, {"received": len(recibido)})
                return
            recibido += datos
            perder = off in self.perder
            self.perder.discard(off)
            if len(recibido) < envio["size"]:
                if not perder:
                    self.resultado(pid, {"received": len(recibido)})
                return
            self.scroll = None
            if zlib.crc32(bytes(recibido)) != int(envio["crc"], 16):
                self.error(pid, -32002, "Crc")
                return
            if len(orbe_usb.desempaquetar(bytes(recibido)) or b"") != envio["h"] * 48:
                self.error(pid, -32003, "Invalid")
                return
            clave = (envio["game"], envio["id"])
            antes = self.scrolls.get(clave)
            self.scrolls[clave] = (envio, bytes(recibido))
            que = "new" if antes is None else "same" if antes == self.scrolls[clave] else "replaced"
            if not perder:
                self.resultado(pid, {"result": que, "id": envio["id"]})
        elif metodo == "scrolls.list":
            self.resultado(pid, {"max": 16, "bytes_max": 98304, "used": 4096 * len(self.scrolls),
                                 "scrolls": [{"id": e["id"], "name": e["name"], "order": e["order"],
                                              "h": e["h"], "size": e["size"], "crc": e["crc"],
                                              "valid": True}
                                             for (j, _), (e, _) in sorted(self.scrolls.items())
                                             if j == ps["game"]]})
        elif metodo == "scrolls.delete":
            if self.scrolls.pop((ps["game"], ps["id"]), None) is None:
                self.error(pid, -32005, "NotFound")
            else:
                self.resultado(pid, {})
        else:
            self.error(pid, -32601, "Method not found")


def con_placa(**opciones):
    maestro, esclavo = pty.openpty()
    tty.setraw(maestro)
    placa = PlacaFalsa(maestro, **opciones)
    placa.start()
    cliente = orbe_usb.Placa(os.ttyname(esclavo))
    os.close(esclavo)   # el cliente ha abierto el suyo
    return placa, cliente


def main():
    magic = enviar_juego.leer_juego(RAIZ / "pruebas" / "juegos" / "es" / "magic.json")
    huella = zlib.crc32(magic) & 0xFFFFFFFF
    comprobar(huella == 0x53768105, f"huella del canónico {huella:08x} (y no 53768105)")
    t = orbe_usb.TROZO

    # Normal: todo de una vez, entre ruido y eventos.
    placa, c = con_placa()
    r = orbe_usb.enviar_juego(c, magic, avisar=lambda _: None)
    comprobar(r == {"result": "new", "id": "magic", "hash": "53768105"}, f"respuesta {r}")
    comprobar(placa.trozos == list(range(0, len(magic), t)), f"trozos {placa.trozos}")
    comprobar(len(c.eventos) > 0 and c.eventos[0]["e"] == "screen", "guarda los eventos")
    lista = c.llamar("games.list")
    comprobar([(j["id"], j["size"], j["hash"]) for j in lista["games"]] ==
              [("magic", len(magic), "53768105")], f"lista {lista}")
    comprobar(c.llamar("games.delete", {"id": "magic"}) == {}, "borrar")
    try:
        c.llamar("games.delete", {"id": "magic"})
        comprobar(False, "borrar otra vez tenía que fallar")
    except orbe_usb.ErrorRpc as e:
        comprobar(e.code == -32005 and e.message == "NotFound", f"borrar otra vez: {e}")
    c.cerrar()

    # Una respuesta perdida: se repite ese trozo (la placa lo confirma sin añadir) y sigue.
    placa, c = con_placa(perder=[2 * t])
    r = orbe_usb.enviar_juego(c, magic, avisar=lambda _: None)
    comprobar(r["result"] == "new", f"con una respuesta perdida: {r}")
    comprobar(placa.trozos[:4] == [0, t, 2 * t, 2 * t], f"repite: {placa.trozos[:4]}")
    c.cerrar()

    # La respuesta final perdida: la placa ya lo tiene; el cliente lo mira en games.list.
    ultimo = (len(magic) - 1) // t * t
    placa, c = con_placa(perder=[ultimo])
    r = orbe_usb.enviar_juego(c, magic, avisar=lambda _: None)
    comprobar(r.get("perdida") and r["hash"] == "53768105", f"final perdido: {r}")
    c.cerrar()

    # Los trozos: sin partir un carácter, cada uno en una línea aunque esté lleno de comillas.
    raro = ('{"game":"x","name":"' + "ñ" * 300 + '","q":"' + '\\"' * 300 + '"}').encode()
    partes = orbe_usb.trozos(raro)
    comprobar(b"".join(p.encode() for _, p in partes) == raro, "los trozos juntos son el JSON")
    comprobar(all(o == sum(len(p.encode()) for _, p in partes[:k]) for k, (o, _) in enumerate(partes)),
              "los offsets en bytes")
    for o, p in partes:
        linea = json.dumps({"jsonrpc": "2.0", "id": 2 ** 31 - 1, "method": "games.chunk",
                            "params": {"offset": o, "data": p}}, separators=(",", ":"),
                           ensure_ascii=False)
        comprobar(len(linea.encode()) <= orbe_usb.LINEA_MAX, f"trozo {o}: {len(linea.encode())} bytes")
        comprobar(len(p.encode()) <= t, f"trozo {o}: más de {t} bytes")

    # El historial: se baja entero y casa el CRC.
    datos = (RAIZ / "protocolo" / "datos" / "partida_1.jsonl").read_bytes()
    placa, c = con_placa(historial={1: datos})
    bajado = orbe_usb.bajar_partida(c, 1, f"{zlib.crc32(datos) & 0xFFFFFFFF:08x}")
    comprobar(bajado == datos, "history.read: el fichero entero")
    c.cerrar()

    # games.read (paso 76): lo que se manda se baja igual, también con acentos que caen en el
    # borde de un trozo; un id que no está, NotFound; y los log.event no se mezclan con los del
    # directo.
    juego = json.dumps({"game": "bajar", "name": "ñ" * 200, "format": 8}, ensure_ascii=False,
                       sort_keys=True, separators=(",", ":")).encode("utf-8")
    placa, c = con_placa()
    orbe_usb.enviar_juego(c, juego)
    comprobar(orbe_usb.bajar_juego(c, "bajar") == juego, "games.read: el juego entero, sin partir ñ")
    try:
        orbe_usb.bajar_juego(c, "nope")
        comprobar(False, "games.read: tenía que fallar")
    except orbe_usb.ErrorRpc as e:
        comprobar(e.code == -32005, "games.read: NotFound")
    placa.decir({"jsonrpc": "2.0", "method": "log.event",
                 "params": {"area": "juego", "level": "info", "text": "hola"}})
    c.llamar("games.list")
    comprobar(c.logs == [{"area": "juego", "level": "info", "text": "hola"}], "los log.event, aparte")
    c.cerrar()

    # Los scrolls (0.78.0): 3 trozos en base64 y la imagen igual; otra vez, same; una respuesta
    # perdida se repite; la final perdida se mira en scrolls.list; un CRC malo, Crc; borrar.
    # 20 filas (960 bytes): 15 de ruido y 5 en blanco (3 trozos).
    x, ruido = 7, bytearray()
    for _ in range(15 * 48):
        x = (x * 1103515245 + 12345) & 0xFFFFFFFF
        ruido.append((x >> 16) & 0xFF)
    img = bytes(ruido) + bytes(5 * 48)
    datos = orbe_usb.empaquetar(img)
    comprobar(orbe_usb.desempaquetar(datos) == img and len(datos) > 2 * t, f"20 filas en {len(datos)}")
    placa, c = con_placa()
    r = orbe_usb.enviar_scroll(c, "magic", "tesoro", "TESORO", 1, 20, datos, avisar=lambda _: None)
    comprobar(r == {"result": "new", "id": "tesoro"}, f"scroll: {r}")
    comprobar(placa.trozos == list(range(0, len(datos), t)), f"scroll, trozos {placa.trozos}")
    comprobar(placa.scrolls[("magic", "tesoro")][1] == datos, "scroll: los bytes")
    envio = json.loads(placa.lineas[0])["params"]
    comprobar(envio == {"game": "magic", "id": "tesoro", "name": "TESORO", "order": 1, "w": 384,
                        "h": 20, "size": len(datos), "crc": f"{zlib.crc32(datos):08x}"}, f"send {envio}")
    r = orbe_usb.enviar_scroll(c, "magic", "tesoro", "TESORO", 1, 20, datos)
    comprobar(r["result"] == "same", f"scroll otra vez: {r}")
    lista = orbe_usb.listar_scrolls(c, "magic")
    comprobar([s["id"] for s in lista["scrolls"]] == ["tesoro"], f"scrolls.list {lista}")
    try:
        orbe_usb.enviar_scroll(c, "magic", "malo", "MALO", 0, 20, datos, crc=0)
        comprobar(False, "scroll con el CRC malo: tenía que fallar")
    except orbe_usb.ErrorRpc as e:
        comprobar(e.code == -32002, f"scroll con el CRC malo: {e}")
    comprobar(orbe_usb.borrar_scroll(c, "magic", "tesoro") == {}, "scrolls.delete")
    try:
        orbe_usb.borrar_scroll(c, "magic", "tesoro")
        comprobar(False, "scrolls.delete otra vez: tenía que fallar")
    except orbe_usb.ErrorRpc as e:
        comprobar(e.code == -32005, f"scrolls.delete otra vez: {e}")
    c.cerrar()
    placa, c = con_placa(perder=[t])
    r = orbe_usb.enviar_scroll(c, "magic", "tesoro", "TESORO", 1, 20, datos, avisar=lambda _: None)
    comprobar(r["result"] == "new" and placa.trozos[:3] == [0, t, t], f"scroll, perdida: {placa.trozos}")
    c.cerrar()
    ultimo = (len(datos) - 1) // t * t
    placa, c = con_placa(perder=[ultimo])
    r = orbe_usb.enviar_scroll(c, "magic", "tesoro", "TESORO", 1, 20, datos, avisar=lambda _: None)
    comprobar(r.get("perdida") and r["result"] == "same", f"scroll, final perdido: {r}")
    c.cerrar()
    for malo in (b"", datos[:-1]):
        try:
            orbe_usb.enviar_scroll(None, "magic", "x", "X", 0, 20, malo)
            comprobar(False, "scroll que no es de 20 filas: tenía que fallar")
        except orbe_usb.ErrorRpc:
            comprobar(False, "scroll malo: sin placa")
        except orbe_usb.ErrorUsb:
            pass

    # Lo que se comprueba antes de mandar nada.
    try:
        orbe_usb.enviar_juego(None, b"x" * (orbe_usb.JSON_MAX + 1))
        comprobar(False, "tenía que fallar: grande")
    except orbe_usb.ErrorUsb:
        pass
    try:
        enviar_juego._sin_repetidas([("a", 1), ("a", 2)])
        comprobar(False, "clave repetida")
    except orbe_usb.ErrorUsb:
        pass

    print(f"prueba_herramientas_usb: {hechas} comprobaciones, {fallos} fallos")
    return 0 if fallos == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
