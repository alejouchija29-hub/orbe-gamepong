#!/usr/bin/env python3
"""orbe_usb.py — Un cliente del protocolo 3 de la placa (JSON-RPC 2.0 por el USB, paso 66;
docs/protocol.md) para las herramientas del PC: enviar_juego.py, leer_partidas.py y (0.78.0)
enviar_scroll.py.

Solo la biblioteca estándar. Abre el USB en crudo (Linux: /dev/ttyACM0; macOS:
/dev/cu.usbmodem…, el primero que haya si no se dice otro), manda una petición cada vez y
espera su respuesta por el id. Las líneas que no empiezan por "{" son la depuración de la
placa: se tiran (o se enseñan con verboso). Desde la 0.76 la placa ya no manda texto suelto (los
logs, solo tras log.start, van como notificaciones log.event), pero se siguen ignorando las líneas
que no empiezan por "{": el arranque del ROM del ESP32 escribe antes de que corra el firmware.
Las notificaciones del directo se guardan en Placa.eventos y las de log.event, en Placa.logs.
"""

import base64
import glob
import json
import os
import select
import termios
import time
import zlib

PUERTO_LINUX = "/dev/ttyACM0"
ESPERA = 3.0          # s que se espera una respuesta
LINEA_MAX = 512       # PROTOCOLO_LINEA_MAX (app/protocolo.h): lo más que lee la placa
TROZO = 256           # PROTOCOLO_TROZO_MAX: los bytes de un trozo de juego o de historial
JSON_MAX = 8192       # JUEGO_JSON_MAX (app/juego.h)
REINTENTOS = 3        # veces que se repite un trozo cuya respuesta no llega
# Los scrolls (0.78.0, app/scrolls.h).
SCROLL_ANCHO = 384        # puntos por fila
SCROLL_BYTES_FILA = 48
SCROLL_ALTO_MAX = 800     # filas
SCROLL_DATOS_MAX = 38700  # bytes empaquetados
# Con campos (0.83.0, app/scrolls_campos.h): u16 M, la META (M bytes) y la imagen base.
SCROLL_META_MAX = 8192
SCROLL_V2_DATOS_MAX = 2 + SCROLL_META_MAX + SCROLL_DATOS_MAX


class ErrorUsb(Exception):
    """Algo que impide seguir: se dice y se sale con 1."""


class ErrorRpc(ErrorUsb):
    """La placa contesta un error: code, message y data (protocolo/openrpc.json, errores)."""

    def __init__(self, code, message, data=None):
        self.code, self.message, self.data = code, message, data
        detalle = f" {json.dumps(data, ensure_ascii=False)}" if data is not None else ""
        super().__init__(f"{message} ({code}){detalle}")


def puerto_por_defecto():
    """/dev/ttyACM0 si está; si no, el primer /dev/cu.usbmodem* (macOS)."""
    if os.path.exists(PUERTO_LINUX):
        return PUERTO_LINUX
    mac = sorted(glob.glob("/dev/cu.usbmodem*"))
    return mac[0] if mac else PUERTO_LINUX


class Placa:
    """La placa al otro lado del USB."""

    def __init__(self, ruta=None, verboso=False):
        self.ruta = ruta or puerto_por_defecto()
        self.verboso = verboso
        self.eventos = []
        self.logs = []   # los params de cada log.event (paso 76)
        self._resto = b""
        self._id = 0
        try:
            self.fd = os.open(self.ruta, os.O_RDWR | os.O_NOCTTY)
        except OSError as e:
            raise ErrorUsb(f"no se puede abrir {self.ruta}: {e.strerror}") from e
        if os.isatty(self.fd):
            a = termios.tcgetattr(self.fd)
            # Crudo: sin eco, sin convertir saltos de línea, 8 bits. La velocidad no cuenta
            # en un USB CDC.
            a[0] = 0
            a[1] = 0
            a[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
            a[3] = 0
            a[4] = a[5] = termios.B115200
            a[6][termios.VMIN] = 0
            a[6][termios.VTIME] = 0
            termios.tcsetattr(self.fd, termios.TCSANOW, a)
            termios.tcflush(self.fd, termios.TCIFLUSH)   # lo que hubiera de antes, fuera

    def cerrar(self):
        os.close(self.fd)

    def _escribir(self, linea):
        datos = linea.encode("utf-8") + b"\n"
        if len(datos) - 1 > LINEA_MAX:
            raise ErrorUsb(f"una petición de {len(datos) - 1} bytes (la placa lee hasta {LINEA_MAX})")
        while datos:
            datos = datos[os.write(self.fd, datos):]

    def _linea(self, limite):
        """La siguiente línea (sin el salto), o None si se acaba el tiempo."""
        while True:
            if b"\n" in self._resto:
                linea, self._resto = self._resto.split(b"\n", 1)
                return linea.rstrip(b"\r").decode("utf-8", "replace")
            queda = limite - time.monotonic()
            if queda <= 0:
                return None
            listo, _, _ = select.select([self.fd], [], [], queda)
            if listo:
                try:
                    trozo = os.read(self.fd, 4096)
                except OSError as e:
                    raise ErrorUsb(f"se ha perdido la placa: {e.strerror}") from e
                if not trozo:
                    raise ErrorUsb("se ha perdido la placa (¿desenchufada?)")
                self._resto += trozo

    def llamar(self, metodo, params=None, espera=ESPERA):
        """Manda la petición y devuelve su result; ErrorRpc si contesta un error, ErrorUsb si
        no contesta en espera segundos."""
        self._id += 1
        pid = self._id
        peticion = {"jsonrpc": "2.0", "id": pid, "method": metodo}
        if params is not None:
            peticion["params"] = params
        self._escribir(json.dumps(peticion, separators=(",", ":"), ensure_ascii=False))
        limite = time.monotonic() + espera
        while True:
            linea = self._linea(limite)
            if linea is None:
                raise ErrorUsb(f"{metodo}: sin respuesta en {espera:g} s")
            if not linea.startswith("{"):
                if self.verboso and linea:
                    print(f"  placa: {linea}")
                continue
            try:
                m = json.loads(linea)
            except ValueError:
                continue
            if "method" in m:
                (self.logs if m["method"] == "log.event" else self.eventos).append(m.get("params"))
                continue
            if m.get("id") != pid:
                continue   # la respuesta tardía de una petición anterior
            if "error" in m:
                e = m["error"]
                raise ErrorRpc(e.get("code"), e.get("message"), e.get("data"))
            return m.get("result")


# --- Los juegos (games.*) ------------------------------------------------------------------

def canonico(datos):
    """El JSON canónico en bytes: claves ordenadas, sin espacios, en UTF-8. Es el de la huella
    del firmware (app/juego_json): así el CRC32 que se anuncia es también la huella."""
    return json.dumps(datos, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode()


def trozos(datos):
    """Parte los bytes en trozos de hasta TROZO bytes sin partir un carácter de UTF-8, y que
    escapados quepan en una línea: [(offset, texto)]."""
    salida = []
    i = 0
    while i < len(datos):
        n = min(TROZO, len(datos) - i)
        while True:
            fin = i + n
            # Sin partir un carácter: el corte no cae en un byte de continuación.
            while fin < len(datos) and fin > i + 1 and (datos[fin] & 0xC0) == 0x80:
                fin -= 1
            texto = datos[i:fin].decode("utf-8")
            linea = json.dumps({"jsonrpc": "2.0", "id": 2 ** 31 - 1, "method": "games.chunk",
                                "params": {"offset": i, "data": texto}},
                               separators=(",", ":"), ensure_ascii=False)
            if len(linea.encode()) <= LINEA_MAX or n <= 16:
                break
            n //= 2
        salida.append((i, texto))
        i = fin
    return salida


def enviar_juego(placa, datos, avisar=print, espera_final=5.0):
    """Manda el JSON del juego (bytes, el canónico) y devuelve el result del último trozo:
    {"result": "new"|"replaced"|"same", "id", "hash"}. ErrorRpc si no vale."""
    if len(datos) > JSON_MAX:
        raise ErrorUsb(f"el JSON ocupa {len(datos)} bytes (máximo {JSON_MAX})")
    crc = zlib.crc32(datos) & 0xFFFFFFFF
    placa.llamar("games.send", {"size": len(datos), "crc": f"{crc:08x}"})
    partes = trozos(datos)
    for k, (offset, texto) in enumerate(partes):
        ultimo = k == len(partes) - 1
        for intento in range(REINTENTOS + 1):
            try:
                r = placa.llamar("games.chunk", {"offset": offset, "data": texto},
                                 espera_final if ultimo else ESPERA)
                break
            except ErrorRpc as e:
                # El último llegó (la placa ya acabó) pero se perdió su respuesta: se mira en
                # la lista, por la huella (que es este CRC).
                if ultimo and intento > 0 and e.code == -32010:
                    return comprobar_en_lista(placa, datos, crc)
                raise
            except ErrorUsb:
                if intento == REINTENTOS:
                    raise
                avisar(f"  sin respuesta al trozo {offset}: se repite")
        if not ultimo and r.get("received") != offset + len(texto.encode()):
            raise ErrorUsb(f"la placa dice {r.get('received')} bytes y van {offset + len(texto.encode())}")
    return r


def comprobar_en_lista(placa, datos, crc):
    ident = json.loads(datos).get("game")
    for j in placa.llamar("games.list")["games"]:
        if j["id"] == ident and j["hash"] == f"{crc:08x}" and j["valid"]:
            return {"result": "same", "id": ident, "hash": j["hash"], "perdida": True}
    raise ErrorUsb("se perdió la respuesta del último trozo y el juego no está en la placa")


def bajar_juego(placa, ident):
    """Los bytes del JSON del juego ident de la placa (games.read, paso 76), de TROZO en TROZO;
    vuelve a empezar si el fichero cambia mientras tanto. Sirve también con un juego que no vale."""
    for _ in range(3):
        datos = b""
        total = None
        while True:
            r = placa.llamar("games.read", {"id": ident, "offset": len(datos)})
            if total is None:
                total = r["size"]
            if r["size"] != total:
                break   # ha cambiado: otra vez
            datos += r["data"].encode("utf-8")
            if r["end"]:
                return datos
            if not r["data"]:
                raise ErrorUsb(f"games.read {ident}: un trozo vacío sin llegar al final")
    raise ErrorUsb(f"el juego {ident} no se ha podido bajar entero")


# --- El historial (history.*) --------------------------------------------------------------

def bajar_partida(placa, n, crc_esperado=None):
    """Los bytes del fichero de la partida n, de TROZO en TROZO; vuelve a empezar si crece
    (la partida en curso) o si el CRC no es el de la lista."""
    for _ in range(5):
        datos = b""
        total = None
        while True:
            r = placa.llamar("history.read", {"n": n, "offset": len(datos)})
            if total is None:
                total = r["size"]
            if r["size"] != total:
                break   # ha crecido: otra vez
            datos += r["data"].encode("utf-8")
            if r["end"]:
                if crc_esperado is None or f"{zlib.crc32(datos) & 0xFFFFFFFF:08x}" == crc_esperado:
                    return datos
                break
    raise ErrorUsb(f"el fichero {n} no se ha podido bajar entero")


# --- Los scrolls (scrolls.*, 0.78.0) -------------------------------------------------------

def empaquetar(datos):
    """PackBits, igual byte a byte que scroll_empaquetar() de app/scrolls: una racha de 3 o más
    bytes iguales (hasta 128) es una repetición; lo demás, literales de hasta 128."""
    salida = bytearray()
    literal = bytearray()

    def soltar():
        if literal:
            salida.append(len(literal) - 1)
            salida.extend(literal)
            literal.clear()

    i, n = 0, len(datos)
    while i < n:
        r = 1
        while i + r < n and r < 128 and datos[i + r] == datos[i]:
            r += 1
        if r >= 3:
            soltar()
            salida.append(257 - r)
            salida.append(datos[i])
            i += r
            continue
        literal.append(datos[i])
        i += 1
        if len(literal) == 128:
            soltar()
    soltar()
    return bytes(salida)


def desempaquetar(datos):
    """Lo contrario de empaquetar(); None si los datos no valen (cortados o con un 0x80)."""
    salida = bytearray()
    i, n = 0, len(datos)
    while i < n:
        c = datos[i]
        i += 1
        if c == 0x80:
            return None
        if c < 0x80:
            k = c + 1
            if k > n - i:
                return None
            salida.extend(datos[i:i + k])
            i += k
        else:
            if i >= n:
                return None
            salida.extend(bytes([datos[i]]) * (257 - c))
            i += 1
    return bytes(salida)


def enviar_scroll(placa, juego, ident, nombre, orden, alto, datos, avisar=print, espera_final=5.0,
                  crc=None, campos=None):
    """Manda un scroll (datos: la imagen ya empaquetada, de alto filas) y devuelve el result del
    último trozo: {"result": "new"|"replaced"|"same", "id"}. ErrorRpc si la placa dice que no.
    crc: el que se anuncia (por defecto, el de los datos; otro, para probar el error Crc).
    campos (0.83.0): con campos, los datos son u16 M, la META y la imagen base empaquetada; la META
    la comprueba la placa (Invalid si no vale o si no trae esos campos)."""
    imagen = datos
    if campos is not None:
        if not 1 <= campos <= 2:
            raise ErrorUsb(f"campos: 1 o 2, no {campos}")
        if not 3 <= len(datos) <= SCROLL_V2_DATOS_MAX:
            raise ErrorUsb(f"los datos ocupan {len(datos)} bytes (máximo {SCROLL_V2_DATOS_MAX})")
        m = datos[0] | datos[1] << 8
        if not 0 < m <= SCROLL_META_MAX or 2 + m >= len(datos) or datos[2] != campos:
            raise ErrorUsb("los datos no empiezan por una META con esos campos")
        imagen = datos[2 + m:]
    elif not 1 <= len(datos) <= SCROLL_DATOS_MAX:
        raise ErrorUsb(f"la imagen empaquetada ocupa {len(datos)} bytes (máximo {SCROLL_DATOS_MAX})")
    bits = desempaquetar(imagen)
    if bits is None or len(bits) != alto * SCROLL_BYTES_FILA:
        raise ErrorUsb(f"los datos no son una imagen de {alto} filas")
    if crc is None:
        crc = zlib.crc32(datos) & 0xFFFFFFFF
    params = {"game": juego, "id": ident, "name": nombre, "order": orden, "w": SCROLL_ANCHO,
              "h": alto, "size": len(datos), "crc": f"{crc:08x}"}
    if campos is not None:
        params["fields"] = campos
    placa.llamar("scrolls.send", params)
    offsets = list(range(0, len(datos), TROZO))
    for k, offset in enumerate(offsets):
        trozo = datos[offset:offset + TROZO]
        ultimo = k == len(offsets) - 1
        for intento in range(REINTENTOS + 1):
            try:
                r = placa.llamar("scrolls.chunk",
                                 {"offset": offset, "data": base64.b64encode(trozo).decode("ascii")},
                                 espera_final if ultimo else ESPERA)
                break
            except ErrorRpc as e:
                # El último llegó (la placa ya acabó) pero se perdió su respuesta: se mira en la
                # lista, por el CRC.
                if ultimo and intento > 0 and e.code == -32010:
                    return scroll_en_lista(placa, juego, ident, crc, alto)
                raise
            except ErrorUsb:
                if intento == REINTENTOS:
                    raise
                avisar(f"  sin respuesta al trozo {offset}: se repite")
        if not ultimo and r.get("received") != offset + len(trozo):
            raise ErrorUsb(f"la placa dice {r.get('received')} bytes y van {offset + len(trozo)}")
    return r


def scroll_en_lista(placa, juego, ident, crc, alto):
    for s in listar_scrolls(placa, juego)["scrolls"]:
        if s["id"] == ident and s.get("valid") and s.get("crc") == f"{crc:08x}" and s.get("h") == alto:
            return {"result": "same", "id": ident, "perdida": True}
    raise ErrorUsb("se perdió la respuesta del último trozo y el scroll no está en la placa")


def listar_scrolls(placa, juego):
    """scrolls.list: {max, bytes_max, used, scrolls: [{id, name, order, h, size, crc, valid}]}."""
    return placa.llamar("scrolls.list", {"game": juego})


def borrar_scroll(placa, juego, ident):
    """scrolls.delete; ErrorRpc (NotFound) si no está."""
    return placa.llamar("scrolls.delete", {"game": juego, "id": ident})
