#!/usr/bin/env python3
"""Manda un scroll (una imagen de 1 bit para la impresora térmica, 0.78.0) a la placa por el USB,
lista los de un juego o borra uno. Habla el protocolo 3 con herramientas/protocolo/orbe_usb.py:
scrolls.send y scrolls.chunk, scrolls.list y scrolls.delete (docs/protocol.md, «Scrolls on the
board»).

La imagen (PNG o cualquier otra que lea Pillow) se pasa a gris (lo transparente es papel), se
ajusta a 384 puntos de ancho guardando la proporción, se pasa a 1 bit con un umbral (o tramada con
Floyd–Steinberg, --tramar) y se empaqueta con PackBits (app/scrolls.h: 48 bytes por fila, el bit 0
es el punto de la izquierda, 1 = negro). Va en trozos de 256 bytes en base64, cada uno esperando su
respuesta; si no llega, se repite (la placa lo confirma sin añadirlo dos veces).

Uso (desde cualquier carpeta; Linux o macOS):

    python3 herramientas/scrolls/enviar_scroll.py magic imagen.png --id tesoro --nombre TESORO
    python3 herramientas/scrolls/enviar_scroll.py magic --prueba            # TESORO, generado aquí
    python3 herramientas/scrolls/enviar_scroll.py magic --campos-ejemplo    # CAMPOS, con dos campos
    python3 herramientas/scrolls/enviar_scroll.py --listar magic            # scrolls.list
    python3 herramientas/scrolls/enviar_scroll.py --borrar magic tesoro     # scrolls.delete
    python3 herramientas/scrolls/enviar_scroll.py imagen.png --solo-convertir salida.bin --vista v.png
    python3 herramientas/scrolls/enviar_scroll.py --comprobar               # los vectores, sin placa

--campos-ejemplo (0.83.0) manda protocolo/datos/scroll_campos_1.bin, un scroll de 80 filas con dos
campos (un número de −2 a 5 que se elige en la placa y una lista al azar), con fields 2.
--solo-convertir escribe los datos empaquetados (lo que se mandaría) sin hablar con la placa;
--vista, la imagen de 1 bit como saldría en el papel. --crc-malo anuncia un CRC que no es (para
ver que la placa contesta Crc). Convertir necesita Pillow; --listar, --borrar y --comprobar, solo
la biblioteca estándar. Sin --puerto, /dev/ttyACM0 (Linux) o el primer /dev/cu.usbmodem* (macOS).
Sale con 0 si la placa dice que sí y con 1 si no.
"""

import argparse
import base64
import os
import re
import sys
import time
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "protocolo"))
from orbe_usb import (SCROLL_ALTO_MAX, SCROLL_ANCHO, SCROLL_BYTES_FILA,  # noqa: E402
                      SCROLL_DATOS_MAX, ErrorRpc, ErrorUsb, Placa, borrar_scroll,
                      desempaquetar, empaquetar, enviar_scroll, listar_scrolls,
                      puerto_por_defecto)

EJEMPLO_CAMPOS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "protocolo",
                              "datos", "scroll_campos_1.bin")
EJEMPLO_CAMPOS_ALTO = 80   # EJEMPLO_ALTO de pruebas/meta_scroll.h

ID = re.compile(r"^[a-z0-9_]{1,15}$")
NOMBRE = re.compile(r"^[\x20-\x5f]{1,16}$")


# --- De una imagen a 1 bit ------------------------------------------------------------------

def _pillow():
    try:
        from PIL import Image  # noqa: F401
    except ImportError as e:
        raise ErrorUsb("convertir una imagen necesita Pillow (pip install Pillow)") from e
    import PIL.Image
    return PIL.Image


def a_gris(img):
    """A gris (L), con lo transparente como papel (blanco), como a_gris() de la web."""
    Image = _pillow()
    rgba = img.convert("RGBA")
    fondo = Image.new("RGBA", rgba.size, (255, 255, 255, 255))
    return Image.alpha_composite(fondo, rgba).convert("L")


def ajustar_ancho(gris, ancho=SCROLL_ANCHO):
    """Al ancho del papel, guardando la proporción (media de los puntos que cubre)."""
    Image = _pillow()
    if gris.width == ancho:
        return gris
    alto = max(1, round(gris.height * ancho / gris.width))
    return gris.resize((ancho, alto), Image.BOX if gris.width > ancho else Image.NEAREST)


def a_bits(gris, tramar=False, corte=128):
    """Los bits de la imagen gris (ya de SCROLL_ANCHO de ancho): 48 bytes por fila, el bit 0 es el
    punto de la izquierda y 1 = negro. Con umbral, negro lo que esté por debajo del corte; tramada,
    Floyd–Steinberg (los mismos repartos que tramar() de la web)."""
    ancho, alto = gris.size
    v = list(gris.getdata())
    if tramar:
        v = [float(x) for x in v]
    bits = bytearray(alto * SCROLL_BYTES_FILA)
    for y in range(alto):
        fila = y * ancho
        for x in range(ancho):
            i = fila + x
            negro = v[i] < corte
            if negro:
                bits[y * SCROLL_BYTES_FILA + (x >> 3)] |= 1 << (x & 7)
            if tramar:
                err = v[i] - (0 if negro else 255)
                if x + 1 < ancho:
                    v[i + 1] += err * 7 / 16
                if y + 1 < alto:
                    if x > 0:
                        v[i + ancho - 1] += err * 3 / 16
                    v[i + ancho] += err * 5 / 16
                    if x + 1 < ancho:
                        v[i + ancho + 1] += err * 1 / 16
    return bytes(bits)


def imagen_a_bits(img, tramar=False, corte=128):
    """(alto, bits) de una imagen de Pillow cualquiera."""
    gris = ajustar_ancho(a_gris(img))
    if gris.height > SCROLL_ALTO_MAX:
        raise ErrorUsb(f"ajustada a {SCROLL_ANCHO} de ancho mide {gris.height} filas "
                       f"(máximo {SCROLL_ALTO_MAX}): recórtala antes")
    return gris.height, a_bits(gris, tramar, corte)


def vista(bits, alto, ruta):
    """La imagen de 1 bit, como saldrá en el papel, a un PNG."""
    Image = _pillow()
    img = Image.new("1", (SCROLL_ANCHO, alto), 1)
    px = img.load()
    for y in range(alto):
        for x in range(SCROLL_ANCHO):
            if bits[y * SCROLL_BYTES_FILA + (x >> 3)] >> (x & 7) & 1:
                px[x, y] = 0
    img.save(ruta)


def imagen_prueba():
    """Un scroll de ejemplo sin ficheros de fuera: «TESORO» con marco doble y, debajo, un
    degradado (con umbral sale mitad y mitad; con --tramar, tramado)."""
    Image = _pillow()
    from PIL import ImageDraw, ImageFont
    ancho, alto = SCROLL_ANCHO, 200
    img = Image.new("L", (ancho, alto), 255)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, ancho - 1, alto - 1], outline=0, width=6)
    d.rectangle([12, 12, ancho - 13, alto - 13], outline=0, width=2)
    texto = "TESORO"
    try:
        fuente = ImageFont.load_default(size=72)
        caja = d.textbbox((0, 0), texto, font=fuente)
        tw, th = caja[2] - caja[0], caja[3] - caja[1]
        d.text(((ancho - tw) // 2 - caja[0], 40 - caja[1]), texto, font=fuente, fill=0)
    except (TypeError, OSError, AttributeError):
        # Pillow sin FreeType: la fuente pequeña de serie, agrandada.
        pequena = Image.new("L", (64, 14), 255)
        ImageDraw.Draw(pequena).text((2, 1), texto, fill=0)
        grande = pequena.resize((64 * 5, 14 * 5), Image.NEAREST)
        img.paste(grande, ((ancho - grande.width) // 2, 40))
    for x in range(30, ancho - 30):
        d.line([x, 140, x, 175], fill=round(255 * (x - 30) / (ancho - 61)))
    return img


# --- Los vectores (los mismos que pruebas/prueba_scrolls.cpp y la conversación 08) ----------

def comprobar():
    """Los vectores fijos de PackBits, base64 y CRC: sin placa ni Pillow. 0 si todo cuadra."""
    fallos = []

    def caso(cond, que):
        if not cond:
            fallos.append(que)

    h = bytes.fromhex
    vectores = [
        (h("aaaaaa80002aaaaaaaaa80002a22aaaaaaaaaaaaaaaaaaaa"), h("feaa0280002afdaa0380002a22f7aa")),
        (bytes(96), h("a100")),
        (h("010102"), h("02010102")),
        (bytes(range(130)), b"\x7f" + bytes(range(128)) + h("018081")),
        (bytes(240 * 48), h("8100") * 90),
    ]
    for entrada, salida in vectores:
        caso(empaquetar(entrada) == salida, f"empaquetar {entrada[:8].hex()}…")
        caso(desempaquetar(salida) == entrada, f"desempaquetar {salida[:8].hex()}…")
    for malo in ("05010203", "ff", "800000"):
        caso(desempaquetar(h(malo)) is None, f"desempaquetar {malo} no vale")
    caso(len(desempaquetar(h("d100"))) == 48, "d100 es una fila")
    for texto, hexa in (("", ""), ("Zg==", "66"), ("Zm8=", "666f"), ("Zm9v", "666f6f"),
                        ("Zm9vYmFy", "666f6f626172"), ("+//+", "fbfffe"),
                        ("/qoCgAAq/aoDgAAqIveq", "feaa0280002afdaa0380002a22f7aa")):
        caso(base64.b64encode(h(hexa)).decode() == texto, f"base64 {hexa}")
    # La conversación 08: TESORO, 8 filas de ruido (semilla 7); EN BLANCO, 240 filas.
    x, ruido = 7, bytearray()
    for _ in range(8 * 48):
        x = (x * 1103515245 + 12345) & 0xFFFFFFFF
        ruido.append((x >> 16) & 0xFF)
    p = empaquetar(bytes(ruido))
    caso(len(p) == 387 and zlib.crc32(p) == 0xdae01a35, "TESORO de la conversación 08")
    p = empaquetar(bytes(240 * 48))
    caso(len(p) == 180 and zlib.crc32(p) == 0xcdb184b7, "EN BLANCO de la conversación 08")
    caso(zlib.crc32(h("a100")) == 0xf6c59f57 and base64.b64encode(h("a100")) == b"oQA=", "a100")
    # El peor caso cabe en SCROLL_DATOS_MAX.
    x, ruido = 12345, bytearray()
    for _ in range(SCROLL_ALTO_MAX * 48):
        x = (x * 1103515245 + 12345) & 0xFFFFFFFF
        ruido.append((x >> 16) & 0xFF)
    p = empaquetar(bytes(ruido))
    caso(len(p) <= SCROLL_DATOS_MAX and desempaquetar(p) == bytes(ruido), "800 filas de ruido")
    # El ejemplo con campos (0.83.0): u16 M, la META con 2 campos y una imagen de 80 filas.
    with open(EJEMPLO_CAMPOS, "rb") as f:
        e = f.read()
    m = e[0] | e[1] << 8
    base = desempaquetar(e[2 + m:])
    caso(e[2] == 2 and base is not None and len(base) == EJEMPLO_CAMPOS_ALTO * SCROLL_BYTES_FILA,
         "scroll_campos_1.bin")
    for f in fallos:
        print(f"FALLO enviar_scroll: {f}")
    print(f"enviar_scroll: {len(fallos)} fallos")
    return 1 if fallos else 0


# --- La línea de órdenes --------------------------------------------------------------------

def imprimir_lista(juego, r):
    print(f"{juego}: {len(r['scrolls'])} de {r['max']} scrolls, {r['used']} de {r['bytes_max']} bytes")
    for s in r["scrolls"]:
        if s.get("valid"):
            print(f"  {s['id']:<16} orden {s['order']:>3}  {s['h']:>3} filas  {s['size']:>5} B  "
                  f"{s['crc']}  {s['name']}")
        else:
            print(f"  {s['id']:<16} no se entiende ({s['size']} B)")


def main(argv=None):
    p = argparse.ArgumentParser(description="Manda, lista o borra scrolls de la placa.")
    p.add_argument("posicionales", nargs="*", metavar="JUEGO IMAGEN",
                   help="el juego y la imagen (con --solo-convertir, solo la imagen; con --prueba, "
                        "sin imagen)")
    p.add_argument("--prueba", action="store_true", help="un scroll de ejemplo (TESORO) en vez de imagen")
    p.add_argument("--campos-ejemplo", action="store_true",
                   help="el scroll con campos de protocolo/datos/scroll_campos_1.bin (0.83.0)")
    p.add_argument("--id", help="el id del scroll ([a-z0-9_], hasta 15; por defecto, el del fichero)")
    p.add_argument("--nombre", help="el nombre (hasta 16 de ASCII 0x20–0x5F; por defecto, el id en mayúsculas)")
    p.add_argument("--orden", type=int, default=0, help="el orden en la lista (0–255; 0 por defecto)")
    p.add_argument("--tramar", action="store_true", help="tramar (Floyd–Steinberg) en vez de umbral")
    p.add_argument("--corte", type=int, default=128, help="el umbral: más oscuro, negro (128)")
    p.add_argument("--solo-convertir", metavar="SALIDA", help="escribir los datos empaquetados, sin placa")
    p.add_argument("--vista", metavar="PNG", help="escribir la imagen de 1 bit como saldrá")
    p.add_argument("--crc-malo", action="store_true", help="anunciar un CRC que no es (la placa: Crc)")
    p.add_argument("--listar", metavar="JUEGO", help="los scrolls del juego")
    p.add_argument("--borrar", nargs=2, metavar=("JUEGO", "ID"), help="borrar el scroll ID del juego")
    p.add_argument("--comprobar", action="store_true", help="los vectores de PackBits, sin placa")
    p.add_argument("--puerto", default=None, help=f"el USB de la placa ({puerto_por_defecto()})")
    p.add_argument("--verboso", action="store_true", help="enseñar la depuración de la placa")
    args = p.parse_args(argv)

    if args.comprobar:
        return comprobar()
    convertir = args.solo_convertir is not None or (not args.listar and not args.borrar)
    if args.listar and args.borrar:
        p.error("una cosa cada vez: mandar, --listar o --borrar")
    if args.campos_ejemplo:
        if len(args.posicionales) != 1 or args.listar or args.borrar or args.solo_convertir:
            p.error("--campos-ejemplo: solo JUEGO")
        try:
            with open(EJEMPLO_CAMPOS, "rb") as f:
                datos = f.read()
            placa = Placa(args.puerto, args.verboso)
            try:
                r = enviar_scroll(placa, args.posicionales[0], args.id or "campos",
                                  args.nombre or "CAMPOS", args.orden, EJEMPLO_CAMPOS_ALTO, datos,
                                  campos=datos[2])
                print(f"  {args.posicionales[0]}/{r['id']}: {r['result']}")
            finally:
                placa.cerrar()
        except (ErrorRpc, ErrorUsb, OSError) as e:
            print(f"enviar_scroll: {e}", file=sys.stderr)
            return 1
        return 0
    if convertir:
        quiere = (0 if args.prueba else 1) + (0 if args.solo_convertir else 1)
        if len(args.posicionales) != quiere:
            p.error("mandar: JUEGO IMAGEN (o JUEGO --prueba); --solo-convertir: IMAGEN (o --prueba)")
    elif args.posicionales:
        p.error("--listar y --borrar no llevan más argumentos")

    try:
        datos = alto = None
        if convertir:
            imagen = None if args.prueba else args.posicionales[-1]
            juego = None if args.solo_convertir else args.posicionales[0]
            if args.prueba:
                img = imagen_prueba()
                defecto = "tesoro"
            else:
                Image = _pillow()
                try:
                    img = Image.open(imagen)
                    img.load()
                except OSError as e:
                    raise ErrorUsb(f"no se puede leer {imagen}: {e}") from e
                defecto = re.sub(r"[^a-z0-9_]", "_", os.path.splitext(os.path.basename(imagen))[0].lower())[:15]
            ident = args.id or defecto
            nombre = args.nombre or ident.upper()
            if not ID.match(ident):
                raise ErrorUsb(f"id {ident!r}: solo [a-z0-9_], de 1 a 15 (--id)")
            if not NOMBRE.match(nombre):
                raise ErrorUsb(f"nombre {nombre!r}: de 1 a 16 de ASCII 0x20–0x5F, sin minúsculas (--nombre)")
            if not 0 <= args.orden <= 255:
                raise ErrorUsb("--orden: de 0 a 255")
            if juego is not None and not ID.match(juego):
                raise ErrorUsb(f"juego {juego!r}: no es un id de juego")
            alto, bits = imagen_a_bits(img, args.tramar, args.corte)
            datos = empaquetar(bits)
            crc = zlib.crc32(datos) & 0xFFFFFFFF
            print(f"{ident} ({nombre}): {alto} filas, {len(bits)} bytes, empaquetados {len(datos)} "
                  f"(máximo {SCROLL_DATOS_MAX}), crc {crc:08x}")
            if args.vista:
                vista(bits, alto, args.vista)
                print(f"  vista en {args.vista}")
            if args.solo_convertir:
                with open(args.solo_convertir, "wb") as f:
                    f.write(datos)
                print(f"  datos en {args.solo_convertir}")
                return 0

        placa = Placa(args.puerto, args.verboso)
        try:
            if args.listar:
                imprimir_lista(args.listar, listar_scrolls(placa, args.listar))
            elif args.borrar:
                borrar_scroll(placa, *args.borrar)
                print(f"{args.borrar[0]}/{args.borrar[1]}: borrado")
            else:
                inicio = time.monotonic()
                r = enviar_scroll(placa, juego, ident, nombre, args.orden, alto, datos,
                                  crc=(crc ^ 0xFFFFFFFF) if args.crc_malo else None)
                que = {"new": "nuevo", "replaced": "sustituye al que había",
                       "same": "ya lo tenía igual"}.get(r["result"], r["result"])
                print(f"  en {time.monotonic() - inicio:.1f} s: {juego}/{r['id']}, {que}")
        finally:
            placa.cerrar()
    except ErrorRpc as e:
        print(f"enviar_scroll: la placa dice que no: {e}", file=sys.stderr)
        return 1
    except ErrorUsb as e:
        print(f"enviar_scroll: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
