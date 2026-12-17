#!/usr/bin/env python3
"""Hoja para comparar las etiquetas de MESA de antes y de ahora (paso 50.2).

Antes del paso 48 las hacía herramientas/iconos/generar_iconos.py (Montserrat SemiBold 14
con Pillow a 4x; las de 120 y 240°, giradas con BICUBIC y reducidas con LANCZOS) y desde el
paso 50 las compone la placa (Montserrat Medium 14, la de FRENTE, giradas en coma fija:
exactas a 0, 90, 180 y 270°, bilineales a 120 y 240°). Este script compila
herramientas/mesa/maqueta_etiquetas.cpp con el mismo código de la placa (ui/texto_a8 y
ui/giro_a8) y las mismas fuentes, saca las antiguas de git (el commit de antes del paso
48.11, que las quitó) y deja en build/maquetas/ dos hojas, a tamaño real y ampliada 4 veces
sin suavizar: en cada fila un texto y, por cada giro, la antigua a la izquierda y la nueva
a la derecha, en blanco sobre el gris de un sector.

Uso (desde cualquier carpeta; necesita g++, gcc y Pillow):

    python3 herramientas/mesa/maquetas.py
"""

import re
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageDraw

RAIZ = Path(__file__).resolve().parents[2]
SALIDA = RAIZ / "build" / "maquetas"
COMMIT_ANTIGUAS = "8ee3565^"
DIR_ANTIGUAS = "firmware/orbe/src/recursos/mesa"
GIROS = (0, 90, 120, 240)
# El texto y el nombre de sus imágenes antiguas (None: no las había).
TEXTOS = (
    ("VIDAS", "mesa_vidas"),
    ("VENENO", "mesa_etiqueta_poison"),
    ("CMDR", "mesa_etiqueta_commander"),
    ("IMPUESTO", "mesa_etiqueta_tax"),
    ("LIFE", "mesa_vidas_en"),
    ("POISON", "mesa_etiqueta_poison_en"),
    ("TAX", "mesa_etiqueta_tax_en"),
    ("WWWWWWWWWWWW", None),
    ("Q,_[$@Q,_[$@", None),
)
FONDO = (40, 44, 52)
TINTA = (235, 235, 235)
HUECO = 6


def compilar():
    """El programa, con las fuentes compiladas aparte (como pruebas/ejecutar.sh)."""
    obj = SALIDA / "obj"
    obj.mkdir(parents=True, exist_ok=True)
    src = RAIZ / "firmware" / "orbe" / "src"
    objetos = []
    for c in sorted((src / "terceros" / "montserrat").glob("*.c")):
        o = obj / (c.stem + ".o")
        subprocess.run(["gcc", "-std=c11", "-I", str(RAIZ / "pruebas" / "fuentes"), "-c",
                        str(c), "-o", str(o)], check=True)
        objetos.append(str(o))
    programa = obj / "maqueta_etiquetas"
    subprocess.run(["g++", "-std=c++20", "-Wall", "-Wextra", "-I", str(src), "-I",
                    str(RAIZ / "pruebas"), str(RAIZ / "herramientas/mesa/maqueta_etiquetas.cpp"),
                    str(RAIZ / "pruebas/medida_fuente.cpp"), str(src / "ui/texto_a8.cpp"),
                    str(src / "ui/giro_a8.cpp"), *objetos, "-o", str(programa)], check=True)
    return programa


def leer_pgm(ruta):
    datos = ruta.read_bytes()
    partes = datos.split(b"\n", 4)
    ancho, alto = (int(v) for v in partes[2].split())
    return Image.frombytes("L", (ancho, alto), partes[4][: ancho * alto])


def leer_antigua(nombre, giro):
    """La imagen A8 de un .c de LVGLImage.py del commit de antes (None si no está)."""
    ruta = f"{COMMIT_ANTIGUAS}:{DIR_ANTIGUAS}/{nombre}_{giro}.c"
    r = subprocess.run(["git", "-C", str(RAIZ), "show", ruta], capture_output=True, text=True)
    if r.returncode != 0:
        return None
    ancho = int(re.search(r"\.w = (\d+)", r.stdout).group(1))
    alto = int(re.search(r"\.h = (\d+)", r.stdout).group(1))
    cuerpo = re.search(r"_map\[\] = \{(.*?)\};", r.stdout, re.S).group(1)
    valores = bytes(int(v, 16) for v in re.findall(r"0x([0-9a-fA-F]{2})", cuerpo))
    return Image.frombytes("L", (ancho, alto), valores[: ancho * alto])


def pintada(gris):
    """La máscara A8 en blanco sobre el fondo, como la pinta la placa con image_recolor."""
    lienzo = Image.new("RGB", gris.size, FONDO)
    lienzo.paste(Image.new("RGB", gris.size, TINTA), (0, 0), gris)
    return lienzo


def hoja(filas, escala, ruta):
    """filas: [(texto, [(antigua o None, nueva) por giro])]."""
    # Cada columna, lo que ocupe su celda más ancha (y al menos su título).
    anchos = [max([(a.width if a else 0) + n.width + HUECO for a, n in (f[1][k] for f in filas)]
                  + [120 // escala]) for k in range(len(GIROS))]
    altos = [max(max(a.height if a else 0, n.height) for a, n in f[1]) for f in filas]
    rotulo = 110
    ancho = rotulo + sum(anchos) * escala + HUECO * escala * (len(GIROS) + 1)
    alto = 24 + sum(altos) * escala + HUECO * escala * (len(filas) + 1)
    img = Image.new("RGB", (ancho, alto), FONDO)
    d = ImageDraw.Draw(img)
    x = rotulo + HUECO * escala
    for k, giro in enumerate(GIROS):
        d.text((x, 4), f"{giro}°: antes | ahora", fill=(160, 160, 160))
        x += (anchos[k] + HUECO) * escala
    y = 24 + HUECO * escala
    for (texto, celdas), h in zip(filas, altos):
        d.text((4, y), texto, fill=(160, 160, 160))
        x = rotulo + HUECO * escala
        for k, (a, n) in enumerate(celdas):
            xa = x
            if a is not None:
                img.paste(pintada(a).resize((a.width * escala, a.height * escala), Image.NEAREST),
                          (xa, y))
                xa += (a.width + HUECO) * escala
            else:
                xa += HUECO * escala
            img.paste(pintada(n).resize((n.width * escala, n.height * escala), Image.NEAREST),
                      (xa, y))
            x += (anchos[k] + HUECO) * escala
        y += (h + HUECO) * escala
    img.save(ruta)
    print(f"maquetas: {ruta.relative_to(RAIZ)} ({img.width}x{img.height})")


def main():
    programa = compilar()
    nuevas = SALIDA / "nuevas"
    nuevas.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(programa), str(nuevas), *[t for t, _ in TEXTOS]], check=True)
    filas = []
    for n, (texto, nombre) in enumerate(TEXTOS):
        celdas = []
        for giro in GIROS:
            antigua = leer_antigua(nombre, giro) if nombre else None
            celdas.append((antigua, leer_pgm(nuevas / f"{n}_{giro}.pgm")))
        filas.append((texto, celdas))
    hoja(filas, 1, SALIDA / "etiquetas_1x.png")
    hoja(filas, 4, SALIDA / "etiquetas_4x.png")
    return 0


if __name__ == "__main__":
    sys.exit(main())
