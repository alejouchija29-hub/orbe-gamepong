#!/usr/bin/env python3
"""Genera los iconos de los menús como imágenes A8 de 96x96 para LVGL 9, las
dos caras de la moneda de HERRAMIENTAS como imágenes A8 de 140x140 (con sus
niveles ya estrechados, para que gire) y los fotogramas del dado que rueda (la
silueta de cada dado, girada de antemano y recortada a su tinta) y los textos de
la vista MESA ya girados hacia cada jugador (glifos del número, "Jn" y la cápsula), y
las banderas de IDIOMA (RGB565A8: con sus colores y el borde redondo suavizado).

Cada icono se define en una rejilla de 24x24 unidades (como un SVG con
viewBox "0 0 24 24"), en estilo trazo: líneas de grosor fijo con los extremos
y las uniones redondos. Se dibuja a 4x (384 px) en escala de grises, se reduce
a 96 px con LANCZOS (eso suaviza los bordes) y se pasa a C con el conversor
oficial de LVGL (scripts/LVGLImage.py de la librería instalada).

Uso (desde la raíz del repositorio):

    python3 herramientas/iconos/generar_iconos.py

Salidas:
    build/iconos/<nombre>.png                       para revisar (no se versiona)
    build/iconos/hoja.png                           hoja de contacto con todos
    build/iconos/imagen_moneda_<lado>[_<n>].png     las caras de la moneda, para revisar
    build/iconos/dados/dado_<d>_<nn>.png            los fotogramas de los dados
    build/iconos/dados/hoja.png                     hoja de contacto de los dados
    build/iconos/mesa/mesa_*.png                    los textos de la mesa
    build/iconos/mesa/hoja.png y maqueta_<n>.png    hoja de contacto y maquetas de la mesa
    build/iconos/mesa/maqueta_dos_<n>.png           maquetas de DOS Y DOS (paso 51)
    build/iconos/mesa/capsula.png                   las cifras de la cápsula, por giro
    firmware/orbe/src/recursos/iconos/icono_<nombre>.c
    firmware/orbe/src/recursos/iconos/iconos.h
    firmware/orbe/src/recursos/moneda/imagen_moneda_<lado>.c      (la cara entera)
    firmware/orbe/src/recursos/moneda/imagen_moneda_<lado>_<n>.c  (n = 1..5, estrechada)
    firmware/orbe/src/recursos/moneda/moneda.c y moneda.h
    firmware/orbe/src/recursos/dados/dado_<d>_<nn>.c
    firmware/orbe/src/recursos/dados/dados.c y dados.h
    firmware/orbe/src/recursos/mesa/mesa_<talla>_<giro>_<menos|0..9>.c
    firmware/orbe/src/recursos/mesa/mesa_rotulo_[en_]<j|p><n>_<giro>.c
    firmware/orbe/src/recursos/mesa/mesa_capsula_<giro>_<mas|menos|0..9>.c
    firmware/orbe/src/recursos/mesa/mesa_glifos.c, mesa_glifos.h y mesa_medidas.h

Necesita Pillow (dibujo; con raqm para el kerning de la mesa) y, para LVGLImage.py,
pypng y lz4.
"""

import math
import re
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

# --- Medidas -----------------------------------------------------------------

REJILLA = 24          # unidades del diseño (viewBox 0 0 24 24)
TAMANO = 96           # píxeles de la imagen final
ESCALA_DIBUJO = 4     # se dibuja a 4x y se reduce: bordes suaves

# Las caras de la moneda: 140x140, del tamaño con el que se ven en la pantalla (la
# moneda de vista_tirada, que lo comprueba con MONEDA_LADO de moneda.h), en una rejilla
# de 140 unidades: una unidad, un píxel.
MONEDA_TAMANO = 140
MONEDA_REJILLA = 140

# Grosor del trazo en unidades de la rejilla. 1,5 da 6 px a 96 px, pero en la
# pantalla (a unos 30 cm, sobre un fondo de color) se queda fino al lado del
# rótulo en Montserrat 32, cuyo trazo mide unos 5-6 px. Con 1,75 (7 px) los
# iconos pesan algo más que el texto, como en los mockups, sin que el D20 (el
# más cargado de líneas) se empaste.
TRAZO = 1.75

# Margen mínimo, en píxeles de la imagen final, que debe quedar sin tinta.
MARGEN_MINIMO = 2

# Paso al muestrear curvas, en unidades: 0,1 son 1,6 px a 4x; de sobra.
PASO_CURVA = 0.1

# Los niveles de la moneda que gira: el ángulo (en grados) con el que se ve cada uno. La
# cara entera (0°) es el nivel 0, la de siempre; los demás se estrechan de antemano a
# 2 * round(MONEDA_TAMANO / 2 * cos(ángulo)) px de ancho (par: así el centro cae en un píxel entero y la
# vista los centra sin medio píxel de error). Con 5 niveles, a ~30 refrescos por segundo
# no se pierde nada visible: media vuelta de 45 a 115 ms se ve en 1,4-3,5 refrescos.
MONEDA_NIVELES = (18, 36, 54, 72, 84)

# Los dados que ruedan: su silueta, girada de antemano en DADO_LADO x DADO_LADO px con
# el eje en el centro, y recortada a la tinta. R = 80 px (el radio de los vértices) y
# trazo de 6 px: el trazo llega a r = 83 y su antialias, a ~85 (de centro de píxel a
# centro de píxel). vista_tirada cuenta con ese máximo (DADO_RADIO_MAX) para que el dado
# no toque el título ni el pie (con R = 94 se quedaba a 5 px de cada uno). El D4, a
# R + 6 (un triángulo se ve más pequeño que un hexágono del mismo radio), es el único
# que pasa de 86: su vértice de arriba llega a ~91, a unos 11 px del título.
DADO_LADO = 220
DADO_RADIO = 80
DADO_TRAZO = 6
DADO_RADIO_MAX = 91
# Las aristas de dentro de los dados, más finas que su contorno: en el D20 son 12 y, con
# 6 px, se empastaban donde se juntan (cada vértice del triángulo con tres del hexágono).
DADO_TRAZO_FINO = 4
# Lo que se considera tinta al recortar: por debajo, el antialias de LANCZOS deja
# valores de 1 a 3 (invisibles) que solo agrandarían la caja. Se ponen a 0.
DADO_TINTA_MIN = 3

RAIZ = Path(__file__).resolve().parents[2]
DIR_PNG = RAIZ / "build" / "iconos"
DIR_C = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "iconos"
DIR_C_MONEDA = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "moneda"
DIR_C_DADOS = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "dados"
DIR_PNG_DADOS = DIR_PNG / "dados"
DIR_C_MESA = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "mesa"
DIR_PNG_MESA = DIR_PNG / "mesa"
DIR_C_BANDERAS = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "banderas"
DIR_PNG_BANDERAS = DIR_PNG / "banderas"

# Las banderas de la página IDIOMA de DISPOSITIVO (paso 34): una chapa redonda en el
# sitio del icono (de 96x96: la chapa, más pequeña, va centrada en él), con la bandera
# del idioma elegido. Son imágenes en color (RGB565A8), una excepción aceptada a "los
# colores solo en ui/tema": van ya hechas, con sus colores oficiales, y la vista no
# escribe ningún color (las pinta sin recolor). Una por idioma, en el orden de Idioma
# (app/idioma.h): el nombre es el código del idioma.
BANDERA_LADO = 88           # px de la chapa
BANDERA_ARO = 2.5           # px del aro claro que hace de borde de la chapa
BANDERA_ARO_COLOR = (255, 255, 255)
BANDERAS = ("es", "en")
# España (Real Decreto 441/1981): rojo y gualda; Reino Unido: los de la Union Jack.
BANDERA_ROJO_ES = (170, 21, 27)      # #AA151B
BANDERA_GUALDA = (241, 191, 0)       # #F1BF00
BANDERA_AZUL_UK = (1, 33, 105)       # #012169
BANDERA_ROJO_UK = (200, 16, 46)      # #C8102E
BANDERA_BLANCO = (255, 255, 255)

# Los textos de MESA (Disposicion::Alrededor, paso 31): el número de cada jugador y "Jn",
# girados hacia su jugador, como imágenes A8 ya giradas (también los de 0°: así
# todos salen del mismo rasterizado). Montserrat SemiBold, la misma de la mesa.
MESA_FUENTE = RAIZ / "herramientas" / "fuentes" / "Montserrat-SemiBold.ttf"
# La talla del número (px por em, como --size de lv_font_conv) con 2, 3 y 4 jugadores. Desde
# el paso 55 (el centro de la mesa, un círculo de r 32 con 4 px de aire), 90 y 69 con 2 y 3
# (hasta el 54, 98 y 74); con 4, la misma.
MESA_TALLAS = {2: 90, 3: 69, 4: 55}
# Cuánto se giran los textos de cada jugador (J1, J2...), en grados, en el sentido de las
# agujas del reloj en la pantalla (y hacia abajo): los de ui/mesa (s_alrededor_n).
MESA_GIROS = {2: (0, 180), 3: (0, 120, 240), 4: (0, 90, 180, 270)}
# DOS Y DOS (Disposicion::DosYDos, paso 51), la mesa cuadrada: solo con 4 jugadores es otra
# mesa (con 2 y 3 es MESA tal cual). Sus asientos, los de ui/mesa (s_dos_4): (a1, a2, cx,
# cy, giro), con la mitad de abajo derecha y la de arriba girada 180°. Usa los números de
# MESA 4 (talla 55, a 0° y a 180°, que ya existen); de "Jn" faltan J2 a 0° y J4 a 180°.
MESA_DOS_ASIENTOS = {4: ((0, 90, 64, 60, 0), (90, 180, -64, 60, 0),
                         (180, 270, -64, -60, 180), (270, 360, 64, -60, 180))}
MESA_DOS_GIROS = {n: tuple(a[4] for a in asientos) for n, asientos in MESA_DOS_ASIENTOS.items()}
MESA_ROTULO_TALLA = 24   # "Jn", como la Montserrat 24 de FRENTE
# El prefijo de "Jn" en cada idioma (paso 34), en el orden de Idioma (app/idioma.h): el
# índice es el que lleva la dimensión de idioma de las tablas. Tiene que coincidir con
# texto(Texto::PrefijoJugador, i) de ui/textos (este script no puede leer C++): se escribe
# en mesa_medidas.h (mesa_idioma_prefijo) y prueba_pose_mesa comprueba que es el de la
# tabla.
MESA_IDIOMAS = (
    ("es", "J"),
    ("en", "P"),
)
# Las etiquetas de la mesa ("VIDAS" debajo del número, pasos 37 y 38) dependían del juego
# compilado; con los juegos en LittleFS (paso 48) no se sabe cuáles habrá, así que no se
# generan aquí (sub-paso 48.11): desde el paso 50 las genera la placa al arrancar
# (ui/etiquetas_mesa).
# Los glifos del número, en el orden de sus tablas: '-' es el 0 y '0'..'9', del 1 al 10.
MESA_GLIFOS = "-0123456789"
# Las cifras de la cápsula del cambio acumulado de MESA (paso 40), en la letra y la talla
# de la cápsula de las demás vistas (Medium 24, montserrat_texto_24), en los giros de las
# jugadores. '−' es U+2212 (FORMATO_MENOS, ui/formato_contador.h).
MESA_CAPSULA_FUENTE = RAIZ / "herramientas" / "fuentes" / "Montserrat-Medium.ttf"
MESA_CAPSULA_TALLA = 24
MESA_CAPSULA_GLIFOS = "+\u22120123456789"
# Las medidas se sacan con la fuente a esta talla: sus unidades por em (en Montserrat,
# 1000), así getlength() da unidades de la fuente, enteras, sin redondeos de la talla.
MESA_TALLA_MEDIDA = 1000
# Las medidas van en 1/16 px (como el kerning de las fuentes de LVGL).
MESA_SUBPIXEL = 16
CONVERSOR = Path.home() / "Arduino" / "libraries" / "lvgl" / "scripts" / "LVGLImage.py"

AVISO_GENERADO = (
    "// Generado por herramientas/iconos/generar_iconos.py con el conversor de LVGL\n"
    "// (scripts/LVGLImage.py, --cf A8). No editar a mano: cambiar el script y volver\n"
    "// a ejecutarlo.\n"
)


def _aviso(cf):
    """El aviso de fichero generado, con el formato de color con que se convirtió."""
    return AVISO_GENERADO.replace("--cf A8", f"--cf {cf}")

# --- Mini parser de trazados SVG -----------------------------------------------
# Admite los comandos que usan los diseños: M L H V C S A Z (y sus minúsculas,
# relativas). Devuelve una lista de subtrazados; cada uno es una lista de puntos
# (x, y) en unidades de la rejilla y si está cerrado (Z).

_TOKEN = re.compile(r"[MmLlHhVvCcSsAaZz]|[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?")
_NUM_ARGS = {"M": 2, "L": 2, "H": 1, "V": 1, "C": 6, "S": 4, "A": 7, "Z": 0}


def _bezier(p0, p1, p2, p3):
    """Puntos de una Bézier cúbica (sin p0), muestreada según su longitud."""
    largo = (math.dist(p0, p1) + math.dist(p1, p2) + math.dist(p2, p3))
    n = max(4, int(largo / PASO_CURVA))
    puntos = []
    for i in range(1, n + 1):
        t = i / n
        u = 1 - t
        x = u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0]
        y = u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]
        puntos.append((x, y))
    return puntos


def _arco(p0, rx, ry, giro_grados, arco_grande, sentido, p1):
    """Puntos de un arco elíptico SVG (sin p0). Pasa de la forma "por extremos"
    del SVG a centro y ángulos, según el apéndice F.6 de la especificación SVG."""
    if math.dist(p0, p1) < 1e-9:
        return []
    if rx == 0 or ry == 0:
        return [p1]
    rx, ry = abs(rx), abs(ry)
    fi = math.radians(giro_grados)
    cos_fi, sen_fi = math.cos(fi), math.sin(fi)
    dx, dy = (p0[0] - p1[0]) / 2, (p0[1] - p1[1]) / 2
    x1p = cos_fi * dx + sen_fi * dy
    y1p = -sen_fi * dx + cos_fi * dy
    # Si el radio no llega de un extremo a otro, se agranda lo justo.
    lam = (x1p / rx) ** 2 + (y1p / ry) ** 2
    if lam > 1:
        rx *= math.sqrt(lam)
        ry *= math.sqrt(lam)
    num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p
    den = rx * rx * y1p * y1p + ry * ry * x1p * x1p
    coef = math.sqrt(max(0.0, num / den))
    if arco_grande == sentido:
        coef = -coef
    cxp = coef * rx * y1p / ry
    cyp = -coef * ry * x1p / rx
    cx = cos_fi * cxp - sen_fi * cyp + (p0[0] + p1[0]) / 2
    cy = sen_fi * cxp + cos_fi * cyp + (p0[1] + p1[1]) / 2

    def angulo(ux, uy, vx, vy):
        a = math.atan2(ux * vy - uy * vx, ux * vx + uy * vy)
        return a

    t1 = angulo(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry)
    dt = angulo((x1p - cxp) / rx, (y1p - cyp) / ry, (-x1p - cxp) / rx, (-y1p - cyp) / ry)
    if not sentido and dt > 0:
        dt -= 2 * math.pi
    elif sentido and dt < 0:
        dt += 2 * math.pi
    n = max(4, int(abs(dt) * max(rx, ry) / PASO_CURVA))
    puntos = []
    for i in range(1, n + 1):
        t = t1 + dt * i / n
        x = cx + rx * math.cos(t) * cos_fi - ry * math.sin(t) * sen_fi
        y = cy + rx * math.cos(t) * sen_fi + ry * math.sin(t) * cos_fi
        puntos.append((x, y))
    puntos[-1] = p1  # exacto en el extremo
    return puntos


def leer_trazado(d):
    """Convierte un atributo "d" de SVG en [(puntos, cerrado), ...]."""
    tokens = _TOKEN.findall(d)
    subtrazados = []
    actual = None
    pos = (0.0, 0.0)
    inicio = (0.0, 0.0)
    ultimo_control = None   # segundo punto de control de la última C/S
    cmd = None
    i = 0
    while i < len(tokens):
        if tokens[i].isalpha():
            cmd = tokens[i]
            i += 1
        elif cmd is None:
            raise ValueError(f"trazado sin comando inicial: {d}")
        mayus = cmd.upper()
        relativo = cmd.islower()
        n = _NUM_ARGS[mayus]
        args = [float(t) for t in tokens[i:i + n]]
        if len(args) != n:
            raise ValueError(f"faltan números tras {cmd} en: {d}")
        i += n
        ox, oy = pos if relativo else (0.0, 0.0)
        control = None

        if mayus == "M":
            pos = (ox + args[0], oy + args[1])
            inicio = pos
            actual = [pos]
            subtrazados.append([actual, False])
            # Tras un M, los pares que siguen son L (l si era m).
            cmd = "l" if relativo else "L"
        elif mayus == "Z":
            subtrazados[-1][1] = True
            pos = inicio
        else:
            if mayus == "L":
                nuevos = [(ox + args[0], oy + args[1])]
            elif mayus == "H":
                nuevos = [((ox if relativo else 0) + args[0], pos[1])]
            elif mayus == "V":
                nuevos = [(pos[0], (oy if relativo else 0) + args[0])]
            elif mayus == "C":
                c1 = (ox + args[0], oy + args[1])
                c2 = (ox + args[2], oy + args[3])
                fin = (ox + args[4], oy + args[5])
                nuevos = _bezier(pos, c1, c2, fin)
                control = c2
            elif mayus == "S":
                # El primer control es el reflejo del último (o el punto actual).
                if ultimo_control is None:
                    c1 = pos
                else:
                    c1 = (2 * pos[0] - ultimo_control[0], 2 * pos[1] - ultimo_control[1])
                c2 = (ox + args[0], oy + args[1])
                fin = (ox + args[2], oy + args[3])
                nuevos = _bezier(pos, c1, c2, fin)
                control = c2
            elif mayus == "A":
                fin = (ox + args[5], oy + args[6])
                nuevos = _arco(pos, args[0], args[1], args[2], bool(args[3]), bool(args[4]), fin)
            actual.extend(nuevos)
            if nuevos:
                pos = nuevos[-1]
        ultimo_control = control
    return [(puntos, cerrado) for puntos, cerrado in subtrazados]


# --- Atajos para formas habituales (devuelven trazados SVG) --------------------

def linea(*puntos):
    """Polilínea por los puntos dados: linea((4, 6), (13, 6))."""
    return "M" + " L".join(f"{x} {y}" for x, y in puntos)


def poligono(*puntos):
    return linea(*puntos) + " Z"


def circulo(cx, cy, r):
    return f"M{cx - r} {cy} A{r} {r} 0 1 1 {cx + r} {cy} A{r} {r} 0 1 1 {cx - r} {cy} Z"


def rect_redondeado(x, y, ancho, alto, r):
    return (f"M{x + r} {y} H{x + ancho - r} A{r} {r} 0 0 1 {x + ancho} {y + r} "
            f"V{y + alto - r} A{r} {r} 0 0 1 {x + ancho - r} {y + alto} "
            f"H{x + r} A{r} {r} 0 0 1 {x} {y + alto - r} V{y + r} A{r} {r} 0 0 1 {x + r} {y} Z")


# Cada icono es una lista de (tipo, trazado) o (tipo, trazado, grosor):
#   "trazo"   se dibuja la línea con grosor TRAZO, extremos y uniones redondos;
#   "relleno" se rellena y además se traza el contorno (esquinas redondeadas);
#   "macizo"  solo se rellena (puntos del dado, carga de la batería).
# El grosor va en unidades de la rejilla; sin él, TRAZO (el de los iconos).

def trazo(*ds):
    return [("trazo", d) for d in ds]


def relleno(*ds):
    return [("relleno", d) for d in ds]


def macizo(*ds):
    return [("macizo", d) for d in ds]


# --- Diseños -------------------------------------------------------------------
# Coordenadas en la rejilla de 24 (como un SVG con viewBox "0 0 24 24").

# La corona: el icono de COMANDANTE y, más grande, la cara de la moneda.
CORONA = ((3.5, 8), (8, 12.5), (12, 5), (16, 12.5), (20.5, 8), (18.5, 19), (5.5, 19))

# Los iconos de los contadores (paso 44): el catálogo del editor de juegos de la web
# (webs/orbe, static/editor/datos/catalogo_aspecto.json), por su id del JSON ("icon"), como
# un trazado SVG en la misma rejilla de 24, todo en trazo. Es un diccionario literal, solo
# con cadenas, para que se pueda leer y comparar sin ejecutar el script. Los nuevos llevan
# el "d" de la web tal cual; heart, drop, crown y pip conservan el dibujo que ya tenía el
# firmware (con la misma tinta, sus .c no cambian; la web los dibuja casi igual), y sun,
# moon y coin son los iconos de DISPOSITIVO y de HERRAMIENTAS (sol, luna y moneda), que
# el firmware reutiliza: no llevan imagen propia. "die" es un dado de cinco puntos, otro
# que el d6 de HERRAMIENTAS. Qué nombre del JSON va con qué IconoMenu lo dice S_ICONOS de
# ui/aspecto_contador.cpp; el nombre de cada imagen, ICONOS_CONTADOR (abajo).
DIBUJOS_CONTADOR = {
    "heart": "M12 20s-7.5-4.6-7.5-10.2A4.2 4.2 0 0 1 12 7.2a4.2 4.2 0 0 1 7.5 2.6C19.5 15.4 12 20 12 20z",
    "drop": "M12 3s6 6.5 6 11a6 6 0 0 1-12 0c0-4.5 6-11 6-11z",
    # El polígono CORONA (la cara de la moneda lo usa también: se comprueba que coincide).
    "crown": "M3.5 8 L8 12.5 L12 5 L16 12.5 L20.5 8 L18.5 19 L5.5 19 Z",
    # Un círculo y el trazo del 2.
    "pip": "M3 12 A9 9 0 1 1 21 12 A9 9 0 1 1 3 12 Z M9 9.5a3 3 0 0 1 6 0c0 2-6 3.5-6 6h6",
    "star": "M12 3l2.7 5.7 6.3.8-4.6 4.3 1.2 6.2-5.6-3.1-5.6 3.1 1.2-6.2L3 9.5l6.3-.8z",
    "flag": "M5 21V3M5 4h12l-2 4 2 4H5",
    "shield": "M12 3l7.5 3v6c0 4.5-3.2 7.5-7.5 9-4.3-1.5-7.5-4.5-7.5-9V6z",
    "sword": "M20 4l-1 5L9 19l-4-4L15 5zM5 15l-2 2 4 4 2-2M8 14l2 2",
    "skull": "M12 3a7.5 7.5 0 0 0-5 13v3h10v-3a7.5 7.5 0 0 0-5-13zM9 11.5h.01M15 11.5h.01M10 19v2M14 19v2",
    "potion": "M10 3h4M11 3v6L5.5 18a2 2 0 0 0 1.7 3h9.6a2 2 0 0 0 1.7-3L13 9V3M8 15h8",
    "tower": "M6 21V8H4V3h3v2h3V3h4v2h3V3h3v5h-2v13zM10 21v-5h4v5",
    "key": "M8 4a4 4 0 1 0 0 8 4 4 0 0 0 0-8zM11 11l9 9M16 16l2-2M19 19l2-2",
    "flame": "M12 3c1 3.5 5.5 5.5 5.5 11a5.5 5.5 0 0 1-11 0c0-2 1-3.5 2-4.5.2 1.5 1 2.5 2 3 0-3.5-.5-6 1.5-9.5z",
    "bolt": "M13 2L5 14h6l-1 8 8-12h-6z",
    # Los de luna, sol y moneda (los de DISPOSITIVO y HERRAMIENTAS).
    "moon": "M20 14.5A8 8 0 1 1 9.5 4a6.5 6.5 0 0 0 10.5 10.5z",
    "sun": "M8 12 A4 4 0 1 1 16 12 A4 4 0 1 1 8 12 Z M12 2.5 L12 4.5 M12 19.5 L12 21.5 M2.5 12 L4.5 12 M19.5 12 L21.5 12 M5.3 5.3 L6.7 6.7 M17.3 17.3 L18.7 18.7 M5.3 18.7 L6.7 17.3 M17.3 6.7 L18.7 5.3",
    "leaf": "M5 19c0-9 6-14 15-15 0 9-5 15-13 15M5 19L14 10",
    "gem": "M7 4h10l4 5-9 11L3 9zM3 9h18M9 9l3 11 3-11M9 9l2-5M15 9l-2-5",
    "coin": "M3 12 A9 9 0 1 1 21 12 A9 9 0 1 1 3 12 Z M6.5 12 A5.5 5.5 0 1 1 17.5 12 A5.5 5.5 0 1 1 6.5 12 Z",
    "die": "M5 4h14a1 1 0 0 1 1 1v14a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1zM8.5 8.5h.01M15.5 8.5h.01M12 12h.01M8.5 15.5h.01M15.5 15.5h.01",
    "hourglass": "M6 3h12M6 21h12M7 3c0 5 5 6 5 9s-5 4-5 9M17 3c0 5-5 6-5 9s5 4 5 9",
    "book": "M4 5a2 2 0 0 1 2-2h14v16H6a2 2 0 0 0-2 2zM4 21a2 2 0 0 1 2-2",
    "target": "M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM12 7.5a4.5 4.5 0 1 0 0 9 4.5 4.5 0 0 0 0-9zM12 12h.01",
    "eye": "M2 12s4-7 10-7 10 7 10 7-4 7-10 7-10-7-10-7zM12 9a3 3 0 1 0 0 6 3 3 0 0 0 0-6z",
    # Paso 79: los números (el 2 es "pip": del 0 al 9 con el mismo círculo y la misma talla de cifra),
    # las energías y los recursos de otros juegos y unos generales. Al final, para no mover los de antes.
    "n0": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M12 6.5c-2 0-3 2-3 4.5s1 4.5 3 4.5 3-2 3-4.5-1-4.5-3-4.5z",
    "n1": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M10 8.5l2.5-2v9",
    "n3": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M9 6.5h6l-3.5 3.8a2.8 2.8 0 1 1-2.5 4.2",
    "n4": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M13.5 15.5v-9l-5 6.5h7",
    "n5": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M15 6.5h-5l-.6 4a3 3 0 1 1-.4 4",
    "n6": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M14.5 6.8c-3-1-5.5 1.2-5.5 5.2M9 12.5a3 3 0 1 0 6 0 3 3 0 1 0-6 0",
    "n7": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M9 6.5h6l-4 9",
    "n8": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M9.75 8.75a2.25 2.25 0 1 0 4.5 0 2.25 2.25 0 1 0-4.5 0M9.75 13.25a2.25 2.25 0 1 0 4.5 0 2.25 2.25 0 1 0-4.5 0",
    "n9": "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M9.5 15.2c3 1 5.5-1.2 5.5-5.2M15 9.5a3 3 0 1 0-6 0 3 3 0 1 0 6 0",
    "diamond": "M12 3l7 9-7 9-7-9z",
    "tree": "M12 21v-5M12 3l-6 8h3l-4 5h14l-4-5h3z",
    "fist": "M7 10V7.5a1.5 1.5 0 0 1 3 0V10M10 9V6.5a1.5 1.5 0 0 1 3 0V10M13 9.5V7a1.5 1.5 0 0 1 3 0v3M16 10a1.5 1.5 0 0 1 3 0v3c0 4-3 7-7 7h-1c-3 0-5-2-5-5v-3c0-1 1-2 2-2h3a1.5 1.5 0 0 1 0 3H9",
    "spiral": "M12 12a1 1 0 0 1 2 0 2 2 0 0 1-4 0 3.5 3.5 0 0 1 7 0 5 5 0 0 1-10 0 6.5 6.5 0 0 1 13 0",
    "gear": "M18.12 10.13 L20.49 10.65 L20.49 13.35 L18.12 13.87 L17.65 15 L18.96 17.05 L17.05 18.96 L15 17.65 L13.87 18.12 L13.35 20.49 L10.65 20.49 L10.13 18.12 L9 17.65 L6.95 18.96 L5.04 17.05 L6.35 15 L5.88 13.87 L3.51 13.35 L3.51 10.65 L5.88 10.13 L6.35 9 L5.04 6.95 L6.95 5.04 L9 6.35 L10.13 5.88 L10.65 3.51 L13.35 3.51 L13.87 5.88 L15 6.35 L17.05 5.04 L18.96 6.95 L17.65 9 Z M9.4 12 A2.6 2.6 0 1 1 14.6 12 A2.6 2.6 0 1 1 9.4 12 Z",
    "sparkle": "M11 4c.5 4.5 3.5 7.5 8 8-4.5.5-7.5 3.5-8 8-.5-4.5-3.5-7.5-8-8 4.5-.5 7.5-3.5 8-8zM19 2.5v4M17 4.5h4",
    "claw": "M5 4c4 4 6 9 6 16M10.5 3c3 4 5 9 5 15M16 3c2 3 3 7 3 11",
    "brick": "M3 6h18v12H3zM3 12h18M10 6v6M14 12v6",
    "sheep": "M8 17v3M14 17v3M5.5 9.5a3 3 0 0 1 5-2.5 3 3 0 0 1 5 0 3 3 0 0 1 1.5 5 3 3 0 0 1-3 5H8a3 3 0 0 1-2.5-4.5 2.5 2.5 0 0 1 0-3zM17.5 9h2.5a1.5 1.5 0 0 1 0 3h-2",
    "wheat": "M12 21V3M12 8C10 8 8.5 6.5 8.5 4.5 10.5 4.5 12 6 12 8zM12 8c2 0 3.5-1.5 3.5-3.5-2 0-3.5 1.5-3.5 3.5zM12 12.5c-2 0-3.5-1.5-3.5-3.5 2 0 3.5 1.5 3.5 3.5zM12 12.5c2 0 3.5-1.5 3.5-3.5-2 0-3.5 1.5-3.5 3.5zM12 17c-2 0-3.5-1.5-3.5-3.5 2 0 3.5 1.5 3.5 3.5zM12 17c2 0 3.5-1.5 3.5-3.5-2 0-3.5 1.5-3.5 3.5z",
    "mountain": "M3 19l6.5-11 4 6 2-3 5.5 8zM7.6 11.2L9.5 12.5l1.6-1.6",
    "card": "M7 3h10a1 1 0 0 1 1 1v16a1 1 0 0 1-1 1H7a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1zM12 9l2 3-2 3-2-3z",
    "hand": "M4.5 18.5l2-11 5.5 1-2 11zM9.5 18l1-11.5 5.5.5-1 11.5zM14.5 18.5l-1-11.5 5.5-.5 1 11.5z",
    "trophy": "M8 4h8v5a4 4 0 0 1-8 0zM8 6H5a3 3 0 0 0 3 4M16 6h3a3 3 0 0 1-3 4M12 13v5M8 21h8M10 18h4",
    "snowflake": "M12 2.5v19M3.77 7.25l16.46 9.5M3.77 16.75l16.46-9.5M14.50 3.50L12.00 6.00L9.50 3.50M20.61 9.92L17.20 9.00L18.11 5.58M18.11 18.42L17.20 15.00L20.61 14.08M9.50 20.50L12.00 18.00L14.50 20.50M3.39 14.08L6.80 15.00L5.89 18.42M5.89 5.58L6.80 9.00L3.39 9.92",
    "up": "M12 20V4M6 10l6-6 6 6",
    "down": "M12 4v16M6 14l6 6 6-6",
    "plus": "M12 5v14M5 12h14",
    "minus": "M5 12h14",
}

# El nombre de la imagen (icono_<nombre>) de cada icono de contador. Los de antes del
# paso 44 conservan el suyo; "leaf" es hoja_planta, porque build/iconos/hoja.png ya es
# la hoja de contacto.
ICONOS_CONTADOR = {
    "heart": "corazon", "drop": "gota", "crown": "corona", "pip": "impuesto",
    "sun": "sol", "moon": "luna", "coin": "moneda",
    "star": "estrella", "flag": "banderin", "shield": "escudo", "sword": "espada",
    "skull": "calavera", "potion": "pocion", "tower": "torre", "key": "llave",
    "flame": "llama", "bolt": "rayo", "leaf": "hoja_planta", "gem": "gema",
    "die": "dado", "hourglass": "reloj", "book": "libro", "target": "diana", "eye": "ojo",
    "n0": "numero_0", "n1": "numero_1", "n3": "numero_3", "n4": "numero_4", "n5": "numero_5",
    "n6": "numero_6", "n7": "numero_7", "n8": "numero_8", "n9": "numero_9", "diamond": "rombo",
    "tree": "arbol", "fist": "puno", "spiral": "espiral", "gear": "engranaje",
    "sparkle": "destello", "claw": "garra", "brick": "ladrillo", "sheep": "oveja",
    "wheat": "trigo", "mountain": "montana", "card": "carta", "hand": "mano", "trophy": "trofeo",
    "snowflake": "copo", "up": "sube", "down": "baja", "plus": "suma", "minus": "resta",
}
if set(ICONOS_CONTADOR) != set(DIBUJOS_CONTADOR):
    sys.exit("ICONOS_CONTADOR y DIBUJOS_CONTADOR no tienen los mismos ids")
if DIBUJOS_CONTADOR["crown"] != poligono(*CORONA):
    sys.exit("el dibujo de \"crown\" no es el polígono CORONA de la moneda")


def _icono_contador(id_web):
    return trazo(DIBUJOS_CONTADOR[id_web])


ICONOS = {
    "play": relleno(poligono((8, 5), (19, 12), (8, 19))),

    "mas": trazo(linea((12, 5), (12, 19)), linea((5, 12), (19, 12))),

    "d20": trazo(
        poligono((12, 2), (21, 7), (21, 17), (12, 22), (3, 17), (3, 7)),
        poligono((12, 7), (17, 15.5), (7, 15.5)),
        linea((12, 2), (12, 7)),
        linea((21, 7), (17, 15.5)),
        linea((3, 7), (7, 15.5)),
        linea((7, 15.5), (3, 17)),
        linea((17, 15.5), (21, 17)),
        linea((7, 15.5), (12, 22), (17, 15.5)),
    ),

    "deslizadores": trazo(
        linea((4, 6), (13, 6)), linea((17, 6), (20, 6)),
        linea((4, 12), (7, 12)), linea((11, 12), (20, 12)),
        linea((4, 18), (15, 18)), linea((19, 18), (20, 18)),
        circulo(15, 6, 2), circulo(9, 12, 2), circulo(17, 18, 2),
    ),

    # Puntos de r 1,5 (en el diseño, 1,3): con el trazo de 1,75 se perdían.
    "d6": trazo(rect_redondeado(3.5, 3.5, 17, 17, 3.5))
    + macizo(circulo(8.5, 8.5, 1.5), circulo(12, 12, 1.5), circulo(15.5, 15.5, 1.5)),

    "moneda": _icono_contador("coin"),

    "jugadores": trazo(
        circulo(9, 8, 3.2),
        "M3 20c0-3.3 2.7-6 6-6s6 2.7 6 6",
        circulo(17, 9, 2.5),
        "M16 14.1c2.9.4 5 2.8 5 5.9",
    ),

    "corazon": _icono_contador("heart"),

    "gota": _icono_contador("drop"),

    "corona": _icono_contador("crown"),

    "sol": _icono_contador("sun"),

    "luna": _icono_contador("moon"),

    "encendido": trazo(linea((12, 3), (12, 12)), "M6.3 6.8a8 8 0 1 0 11.4 0"),

    "bateria": trazo(rect_redondeado(2.5, 7, 17, 10, 2), linea((21.5, 10.5), (21.5, 13.5)))
    + macizo(rect_redondeado(5, 9.5, 9, 5, 0.75)),

    # El arco sigue en recta hasta la esquina de la punta (como el rotate-cw de
    # Lucide); sin ella, arco y punta quedaban sueltos.
    "reiniciar": trazo("M20 12a8 8 0 1 1-2.3-5.7L20 8.5", "M20 4v4.5h-4.5"),

    "casa": trazo(
        linea((3, 11), (12, 3.5), (21, 11)),
        linea((5.5, 9.5), (5.5, 20.5), (18.5, 20.5), (18.5, 9.5)),
        "M10 20.5v-6h4v6",
    ),

    "atras": trazo(linea((19, 12), (5, 12)), linea((11, 6), (5, 12), (11, 18))),

    "papelera": trazo(
        linea((4, 6.5), (20, 6.5)),
        "M9 6.5v-2.5h6v2.5",
        linea((6, 6.5), (7, 20.5), (17, 20.5), (18, 6.5)),
        linea((10, 10.5), (10, 17)), linea((14, 10.5), (14, 17)),
    ),

    # Dos cartas: la de delante entera, con un rombo en el centro (el símbolo de las
    # cartas, sin ser ningún palo), y la de detrás asomando a la izquierda y arriba.
    "cartas": trazo(
        rect_redondeado(9.5, 6.5, 10.5, 14.5, 2),
        "M9.5 17.5H6.5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h6.5a2 2 0 0 1 2 2v1.5",
        poligono((14.75, 10.5), (17, 13.75), (14.75, 17), (12.5, 13.75)),
    ),

    # Cuatro recuadros, como la mesa vista desde arriba: VISTA (cómo se ve la partida).
    "rejilla": trazo(
        rect_redondeado(3.5, 3.5, 7, 7, 1.5), rect_redondeado(13.5, 3.5, 7, 7, 1.5),
        rect_redondeado(3.5, 13.5, 7, 7, 1.5), rect_redondeado(13.5, 13.5, 7, 7, 1.5),
    ),

    # Una paleta de pintor: redonda, con una muesca abajo a la derecha (por donde asoma
    # la mano), el agujero del pulgar y tres manchas de pintura: COLORES y COLOR Jn.
    "paleta": trazo(
        "M12 3A9 9 0 1 0 12 21C13.2 21 14 20.2 14 19C14 17.8 14.8 17 16 17H17.5"
        "C19.5 17 21 15.5 21 13.5C21 7.7 17 3 12 3Z",
        circulo(9, 15, 2.2),
    ) + macizo(circulo(7.5, 9.5, 1.6), circulo(12, 6.5, 1.6), circulo(16.5, 9, 1.6)),

    # Un + y un − en un cuadrado: CONTADORES (sumar y restar, sin atarlo a ningún juego).
    "contadores": trazo(
        rect_redondeado(3.5, 3.5, 17, 17, 3),
        linea((7, 12), (11, 12)), linea((9, 10), (9, 14)), linea((13.5, 12), (17.5, 12)),
    ),

    # Un 2 en un círculo, como un coste genérico: IMPUESTO (2 más cada vez que se lanza).
    "impuesto": _icono_contador("pip"),
}

# Los nuevos del catálogo de la web (paso 44), al final: los de antes no cambian de sitio.
for _id_web, _nombre in ICONOS_CONTADOR.items():
    if _nombre not in ICONOS:
        ICONOS[_nombre] = _icono_contador(_id_web)

# VERSIÓN (paso 60.1), la última página de DISPOSITIVO: un círculo con una "i", como el
# "info" de Lucide (el mismo círculo que los demás de su estilo, en el sitio del icono que
# llevaba esa página del 53.6 al 60). El punto, un trazo de 0,01 unidades (como los ojos de la calavera): con los
# extremos redondos queda como un punto del grosor del trazo.
ICONOS["info"] = trazo(
    circulo(12, 12, 9),
    "M12 16v-4.5",
    "M12 8h.01",
)

# QUIÉN EMPIEZA (paso 56), la tercera de HERRAMIENTAS: una ruleta (un círculo con tres radios,
# las rayas de la de tres jugadores: abajo, arriba a la izquierda y arriba a la derecha), su eje
# en el centro y, arriba y suelta, la aguja: un triángulo que apunta a ella. Detrás de todos: los de antes no cambian de sitio.
ICONOS["ruleta"] = trazo(
    circulo(12, 14, 7.5),
    linea((12, 14), (12, 21.5)),
    linea((12, 14), (5.5, 10.25)),
    linea((12, 14), (18.5, 10.25)),
) + relleno(poligono((12, 4.6), (10, 2), (14, 2))) + macizo(circulo(12, 14, 1.6))

# TURNO ATRÁS (paso 59), la segunda de la pausa: una flecha curva de deshacer (como el "undo-2"
# de Lucide): la punta arriba a la izquierda y el trazo que da la vuelta por la derecha y vuelve
# abajo. Otra que la flecha recta de atras (NO y CORREGIR) y que la de reiniciar (un círculo
# casi cerrado). Detrás de todos: los de antes no cambian de sitio.
ICONOS["deshacer"] = trazo(
    linea((9, 14), (4, 9), (9, 4)),
    "M4 9h10.5a5.5 5.5 0 0 1 0 11H11",
)

# HISTORIAL (paso 60), en la pausa y en el fin: una lista (como el "list" de Lucide), tres
# renglones con su viñeta delante. Otra que el libro (un contador del catálogo) y que los
# deslizadores de DISPOSITIVO (renglones con un botón encima). Detrás de todos: los de antes no
# cambian de sitio.
ICONOS["lista"] = trazo(
    linea((8, 6), (21, 6)),
    linea((8, 12), (21, 12)),
    linea((8, 18), (21, 18)),
) + macizo(circulo(3.5, 6, 1.6), circulo(3.5, 12, 1.6), circulo(3.5, 18, 1.6))

# MODO (paso 65), en FORMATO: una varita (los ajustes de un modo, de golpe), en diagonal con
# la punta arriba a la derecha y tres destellos alrededor: uno grande y dos pequeños. Otra que
# los deslizadores de DISPOSITIVO (ajustes uno a uno) y que el rayo (un contador del
# catálogo). Detrás de todos: los de antes no cambian de sitio.
ICONOS["varita"] = trazo(
    linea((4, 20), (14.5, 9.5)),
    linea((12.5, 9.5), (14.5, 11.5)),
    linea((18, 2.5), (18, 7.5)), linea((15.5, 5), (20.5, 5)),
    linea((20.5, 11), (20.5, 14)), linea((19, 12.5), (22, 12.5)),
    linea((9.5, 3), (9.5, 6)), linea((8, 4.5), (11, 4.5)),
)

# NOMBRE (paso 64), dentro de cada jugador de FORMATO › JUGADORES: un lápiz (como el
# "pencil-line" de Lucide), en diagonal con la punta abajo a la izquierda, la raya de la
# virola y, a su derecha, la línea que escribe. Otro que la paleta (COLOR, su página hermana).
# Detrás de todos: los de antes no cambian de sitio.
ICONOS["lapiz"] = trazo(
    "M15.5 4.5a2.12 2.12 0 0 1 3 0l1 1a2.12 2.12 0 0 1 0 3L8.5 19.5L3.5 20.5L4.5 15.5Z",
    linea((13.5, 6.5), (17.5, 10.5)),
    linea((13, 20.5), (20.5, 20.5)),
)

# BLUETOOTH (paso 77), en DISPOSITIVO y en la pregunta «¿CONECTAR?»: la runa (como el "bluetooth"
# de Lucide: un trazo en zigzag con las dos puntas a la derecha). Con "bluetooth_conectada" (cuando
# hay un ordenador aceptado) la runa se corre a la izquierda y lleva dos ondas a la derecha. Detrás
# de todos: los de antes no cambian de sitio.
_RUNA = ((7, 7), (17, 17), (12, 22), (12, 2), (17, 7), (7, 17))
ICONOS["bluetooth"] = trazo(linea(*_RUNA))
_RUNA_CORRIDA = tuple((x - 2.5, y) for x, y in _RUNA)
ICONOS["bluetooth_conectada"] = trazo(
    linea(*_RUNA_CORRIDA),
    "M17.5 10 A3 3 0 0 1 17.5 14",
    "M20 8 A5.5 5.5 0 0 1 20 16",
)

# SCROLLS (Scrolls, fases 4 y 5), en HERRAMIENTAS y en sus páginas: un ticket de la impresora, con
# el borde de abajo cortado en dientes y dos renglones. Detrás de todos: los de antes no cambian de
# sitio.
ICONOS["scroll"] = trazo(
    "M6 3h12v15l-2-1.5-2 1.5-2-1.5-2 1.5-2-1.5L6 18z",
    linea((9, 8), (15, 8)),
    linea((9, 12), (15, 12)),
)

# IMPRESORA (Scrolls, fases 4 y 5), en DISPOSITIVO y mientras imprime: la impresora (como el
# "printer" de Lucide), con la bandeja arriba, el cuerpo y la hoja que sale abajo.
ICONOS["impresora"] = trazo(
    "M6 9V3h12v6",
    "M6 18H4v-7h16v7h-2",
    rect_redondeado(8, 14, 8, 7, 0.5),
)

# El fallo al imprimir (SIN PAPEL, NO LA ENCUENTRO…): un triángulo de aviso con su exclamación (como
# el "triangle-alert" de Lucide). El punto, como el de "info".
ICONOS["alerta"] = trazo(
    "M12 3.5L21.5 20.5H2.5Z",
    "M12 10v4.5",
    "M12 17.5h.01",
)

# VIBRACIÓN (paso 82.1), en DISPOSITIVO: un móvil con dos ondas en zigzag a cada lado (como el
# "vibrate" de Lucide). Detrás de todos: los de antes no cambian de sitio.
ICONOS["vibracion"] = trazo(
    "M2 8l2 2-2 2 2 2-2 2",
    "M22 8l-2 2 2 2-2 2 2 2",
    rect_redondeado(8, 5, 8, 14, 1),
)


# Las dos caras de la moneda, en la rejilla de 140, con el centro en el de la imagen
# (MONEDA_CENTRO, 70). Las dos llevan el mismo canto: un borde de 5 px (de r = 62 a 67;
# quedan 3 px de margen) y un aro fino por dentro (de r = 54,5 a 56,5). El dibujo va
# centrado y ocupa casi todo el aro: la moneda no lleva la palabra CARA o CRUZ (la cara
# ya lo dice: corona o escudo).
MONEDA_CENTRO = MONEDA_TAMANO / 2
MONEDA_R_BORDE = MONEDA_CENTRO - 3 - 5 / 2   # centro del trazo del borde: 64,5
CANTO_MONEDA = [
    ("trazo", circulo(MONEDA_CENTRO, MONEDA_CENTRO, MONEDA_R_BORDE), 5),
    ("trazo", circulo(MONEDA_CENTRO, MONEDA_CENTRO, MONEDA_R_BORDE - 9), 2),
]


def _en_moneda(x, y, escala, cx, cy, dy=0):
    """(x, y) de un dibujo con su centro en (cx, cy), escalado y llevado al centro de
    la moneda, dy px más abajo (con dy negativo, más arriba)."""
    return (MONEDA_CENTRO + (x - cx) * escala, MONEDA_CENTRO + dy + (y - cy) * escala)


def _escudo(escala, dy):
    """El escudo de la cruz, diseñado en una caja de x = 56 a 104 e y = 40 a 90 con
    centro (80, 65), escalado y centrado en la moneda (dy px más abajo): un trazado
    SVG."""
    def p(x, y):
        return "%.2f %.2f" % _en_moneda(x, y, escala, 80, 65, dy)
    return ("M" + p(56, 40) + " L" + p(104, 40) + " L" + p(104, 60)
            + " C" + p(104, 76) + " " + p(94, 85) + " " + p(80, 90)
            + " C" + p(66, 85) + " " + p(56, 76) + " " + p(56, 60) + " Z")


MONEDA_ESCALA_CORONA = 4.25   # la corona del icono (rejilla de 24, centro (12, 12))
MONEDA_ESCALA_ESCUDO = 1.25
# Centrado óptico: centrados por su caja, el escudo con la cruz pesa arriba (el centro de
# su tinta queda en y = 65,7: parece alto) y la corona, abajo (73,6); al girar, la moneda
# parecía saltar ~8 px de una cara a otra. Corriendo la corona 2 px hacia arriba y el
# escudo 2 hacia abajo, el centro óptico (a medio camino entre el de la caja y el de la
# tinta) de las dos queda en ~70 y el salto se queda en ~4 px. Enteros: así los dibujos
# siguen cayendo en los mismos medios píxeles.
MONEDA_DY_CORONA = -2
MONEDA_DY_ESCUDO = 2

MONEDAS = {
    # La corona del icono, 4,25 veces más grande y centrada (2 px más arriba): de x = 34
    # a 106 y de y = 38 a 98 (72x60, más el trazo).
    "cara": CANTO_MONEDA + [
        ("trazo", poligono(*[_en_moneda(x, y, MONEDA_ESCALA_CORONA, 12, 12, MONEDA_DY_CORONA)
                             for x, y in CORONA]), 5),
    ],
    # Un escudo con una cruz, centrado (2 px más abajo): de x = 40 a 100 y de y = 41 a
    # 103 (60x62,5, más el trazo), con la cruz en trazo de 4,5.
    "cruz": CANTO_MONEDA + [
        ("trazo", _escudo(MONEDA_ESCALA_ESCUDO, MONEDA_DY_ESCUDO), 5),
        ("trazo", linea(_en_moneda(80, 50, MONEDA_ESCALA_ESCUDO, 80, 65, MONEDA_DY_ESCUDO),
                        _en_moneda(80, 78, MONEDA_ESCALA_ESCUDO, 80, 65, MONEDA_DY_ESCUDO)), 4.5),
        ("trazo", linea(_en_moneda(67, 60, MONEDA_ESCALA_ESCUDO, 80, 65, MONEDA_DY_ESCUDO),
                        _en_moneda(93, 60, MONEDA_ESCALA_ESCUDO, 80, 65, MONEDA_DY_ESCUDO)), 4.5),
    ],
}



# Los dados que ruedan. Cada uno es su contorno (un polígono cerrado) y unas marcas
# interiores (líneas abiertas), en píxeles respecto al eje de giro (y hacia abajo), con
# el vértice de arriba en (0, -DADO_RADIO) (el D4, a R + 6). Las marcas son las aristas
# de dentro: las que van hacia el centro paran antes del número (D4 y D6) y las demás
# rodean la cara de delante (D8, D10, D12 y D20): el disco del centro queda libre para
# él (vista_tirada lo pone encima, sin girar). Se gira la geometría (no la imagen) de
# paso en paso grados hasta completar el periodo: lo que tarda la silueta en volver a
# verse igual.

def _poligono_regular(n, r, angulo0=-90.0):
    """Los n vértices de un polígono regular de radio r, el primero en angulo0 grados."""
    return [(r * math.cos(math.radians(angulo0 + 360 * i / n)),
             r * math.sin(math.radians(angulo0 + 360 * i / n))) for i in range(n)]


def _radios(vertices, r_dentro):
    """Una línea de cada vértice hacia el centro, hasta r_dentro."""
    lineas = []
    for x, y in vertices:
        d = math.hypot(x, y)
        lineas.append([(x, y), (x * r_dentro / d, y * r_dentro / d)])
    return lineas


def _icosaedro(r_hexagono, r_triangulo):
    """Las marcas del D20 visto como un icosaedro de frente a una cara: el triángulo de
    esa cara (con un vértice arriba, centrado en el eje) y, de cada uno de sus vértices,
    una arista al vértice del hexágono que tiene detrás y otra a cada uno de los dos
    vecinos de ese: 9 aristas, con la simetría de 120° del triángulo."""
    hexagono = _poligono_regular(6, r_hexagono)
    triangulo = _poligono_regular(3, r_triangulo)
    lineas = [triangulo + [triangulo[0]]]
    for i, detras in enumerate((0, 2, 4)):
        for k in (detras - 1, detras, detras + 1):
            lineas.append([triangulo[i], hexagono[k % 6]])
    return lineas


_R = DADO_RADIO
# Todos los dados se dibujan como el D20 (paso 24): el contorno con DADO_TRAZO y, dentro,
# las aristas de la cara de delante (o de la esquina de delante) en DADO_TRAZO_FINO, para
# que se vea el sólido y no un polígono plano. El número va encima, en la Montserrat 40.
# Las aristas que irían al centro paran en r = 34, antes del número ("4", "6": su tinta
# llega a ~17 px del eje en la de 40; con el trazo y el antialias, el disco libre sale de
# 31 px).
_CORTE_NUMERO = 34
_HEXAGONO = _poligono_regular(6, _R)
# El D4 (tetraedro visto desde arriba): un triángulo y las tres aristas que bajan de cada
# vértice al de arriba, en el centro. Va a R + 6: con R = 80 se veía más pequeño que los
# otros (un triángulo cubre mucho menos que un hexágono del mismo radio). Su vértice de
# arriba llega a r = 91 (DADO_RADIO_MAX).
_D4_RADIO = _R + 6
_TRIANGULO_D4 = _poligono_regular(3, _D4_RADIO)
# El D10 (trapezoedro pentagonal): la cometa de siempre con la cara de delante (otra
# cometa, de T a C pasando por PL y PR) y las aristas que salen de ella a los vértices
# de los lados (L y Rr) y al de abajo (B). PL y PR van a ±0,62 R (con 0,60 la cara se
# estrechaba alrededor de "10") y el número, 4 px más arriba (POSE_DADO_NUMERO_DY de
# pose_tirada.h), donde la cara es más ancha.
_D10_T, _D10_B = (0, -_R), (0, 0.92 * _R)
_D10_L, _D10_RR = (-0.78 * _R, -0.08 * _R), (0.78 * _R, -0.08 * _R)
_D10_PL, _D10_PR = (-0.62 * _R, 0.16 * _R), (0.62 * _R, 0.16 * _R)
_D10_C = (0, 0.60 * _R)
_COMETA = [_D10_T, _D10_RR, _D10_B, _D10_L]
# El D12 (dodecaedro visto de frente a una cara): un decágono, el pentágono de la cara de
# delante (vértices a r = 50) y una arista de cada vértice del pentágono al del decágono
# que tiene detrás.
_PENTAGONO_D12 = 50
_DECAGONO = _poligono_regular(10, _R)
_PENTAGONO = _poligono_regular(5, _PENTAGONO_D12)
# El D20 (icosaedro): el triángulo de la cara de delante, con sus vértices a r = 71. En
# un icosaedro de verdad irían a 0,618 R (~49 px), pero el número no cabría: el de la
# cara va en Montserrat 40 ("20", el más ancho, llega a ~27 px del centro) y necesita el
# círculo inscrito del triángulo (71 / 2 = 35,5, menos medio trazo y el antialias).
_TRIANGULO_D20 = 71


def _cerrada(puntos):
    """La línea que recorre puntos y vuelve al primero."""
    return list(puntos) + [puntos[0]]


# nombre: (contorno, marcas, periodo, paso), en el orden de TipoDado (D4..D20). El
# periodo es lo que tarda la silueta en volver a verse igual: 120° en los que tienen la
# simetría de un triángulo, 72° en el D12 y la vuelta entera en el D10.
DADOS = {
    # Tetraedro: un triángulo y sus tres aristas hacia el centro.
    "d4": (_TRIANGULO_D4, _radios(_TRIANGULO_D4, _CORTE_NUMERO), 120, 20),
    # Cubo en isométrica: un hexágono y las tres aristas que llegan a la esquina de
    # delante (de los vértices 1, 3 y 5 al centro).
    "d6": (_HEXAGONO, _radios([_HEXAGONO[k] for k in (1, 3, 5)], _CORTE_NUMERO), 120, 20),
    # Octaedro de frente a una cara: un hexágono y esa cara, un triángulo hacia abajo.
    "d8": (_HEXAGONO, [_cerrada([_HEXAGONO[1], _HEXAGONO[3], _HEXAGONO[5]])], 120, 20),
    # Trapezoedro pentagonal: la cometa, su cara de delante y 3 aristas.
    "d10": (_COMETA, [[_D10_PL, _D10_T, _D10_PR], [_D10_PL, _D10_C, _D10_PR],
                      [_D10_C, _D10_B], [_D10_PL, _D10_L], [_D10_PR, _D10_RR]], 360, 30),
    # Dodecaedro: un decágono, la cara de delante y sus cinco aristas hacia fuera.
    "d12": (_DECAGONO, [_cerrada(_PENTAGONO)] +
            [[_PENTAGONO[i], _DECAGONO[2 * i]] for i in range(5)], 72, 12),
    # Icosaedro: un hexágono, el triángulo de la cara de delante y sus 9 aristas.
    "d20": (_HEXAGONO, _icosaedro(_R, _TRIANGULO_D20), 120, 20),
}

# --- Dibujo ----------------------------------------------------------------------

def _trazar(dibujo, px, cerrado, ancho_px):
    """Línea gruesa con extremos y uniones redondos: segmentos + un círculo de
    diámetro ancho_px en cada vértice. Los puntos ya van en píxeles del dibujo."""
    radio = ancho_px / 2
    if cerrado and math.dist(px[0], px[-1]) > 1e-6:
        px = px + [px[0]]
    for a, b in zip(px, px[1:]):
        dibujo.line([a, b], fill=255, width=round(ancho_px))
    for x, y in px:
        dibujo.ellipse([x - radio, y - radio, x + radio, y + radio], fill=255)


def dibujar(nombre, partes, tamano=TAMANO, rejilla=REJILLA):
    """Devuelve la imagen tamano x tamano en escala de grises (255 = tinta). Se dibuja
    a ESCALA_DIBUJO veces ese tamaño: cada unidad de la rejilla, px_por_unidad px."""
    return dibujar_grande(partes, tamano, rejilla).resize((tamano, tamano), Image.LANCZOS)


def dibujar_grande(partes, tamano=TAMANO, rejilla=REJILLA):
    """El dibujo a ESCALA_DIBUJO veces, sin reducir (dibujar() lo reduce a tamano)."""
    lado = tamano * ESCALA_DIBUJO
    px_por_unidad = lado / rejilla   # 16 en los iconos (384 / 24) y 4 en la moneda

    def a_px(p):
        return (p[0] * px_por_unidad, p[1] * px_por_unidad)

    grande = Image.new("L", (lado, lado), 0)
    dibujo = ImageDraw.Draw(grande)
    for parte in partes:
        tipo, d = parte[0], parte[1]
        grosor = parte[2] if len(parte) > 2 else TRAZO
        for puntos, cerrado in leer_trazado(d):
            px = [a_px(p) for p in puntos]
            if tipo in ("relleno", "macizo"):
                dibujo.polygon(px, fill=255)
            if tipo in ("trazo", "relleno"):
                _trazar(dibujo, px, cerrado, grosor * px_por_unidad)
    return grande


def _limpiar(gris):
    """Pone a 0 lo que no llega a DADO_TINTA_MIN: el rastro del antialias."""
    return gris.point(lambda v: 0 if v <= DADO_TINTA_MIN else v)


def dibujar_moneda_nivel(partes, angulo):
    """La cara de la moneda girada angulo grados sobre su eje vertical: el dibujo a 4x
    reducido a 2 * round(MONEDA_TAMANO / 2 * cos(angulo)) x MONEDA_TAMANO y recortado a la tinta por igual a los
    dos lados (y arriba y abajo), para que el centro de la imagen siga siendo el de la
    moneda."""
    ancho = 2 * round(MONEDA_TAMANO / 2 * math.cos(math.radians(angulo)))
    grande = dibujar_grande(partes, MONEDA_TAMANO, MONEDA_REJILLA)
    gris = _limpiar(grande.resize((ancho, MONEDA_TAMANO), Image.LANCZOS))
    izq, arriba, der, abajo = gris.getbbox()
    mx = min(izq, ancho - der)
    my = min(arriba, MONEDA_TAMANO - abajo)
    return gris.crop((mx, my, ancho - mx, MONEDA_TAMANO - my))


def dibujar_dado(contorno, marcas, grados):
    """La silueta del dado girada grados (en el sentido de las agujas del reloj) en
    DADO_LADO x DADO_LADO, con el eje en el centro: el contorno con DADO_TRAZO y las
    marcas con DADO_TRAZO_FINO. Como los iconos: a 4x, con los extremos y las uniones
    redondos, y reducida con LANCZOS."""
    lado = DADO_LADO * ESCALA_DIBUJO
    grande = Image.new("L", (lado, lado), 0)
    dibujo = ImageDraw.Draw(grande)
    c, s = math.cos(math.radians(grados)), math.sin(math.radians(grados))

    def a_px(p):
        x, y = p[0] * c - p[1] * s, p[0] * s + p[1] * c
        return (lado / 2 + x * ESCALA_DIBUJO, lado / 2 + y * ESCALA_DIBUJO)

    _trazar(dibujo, [a_px(p) for p in contorno], True, DADO_TRAZO * ESCALA_DIBUJO)
    for puntos in marcas:
        _trazar(dibujo, [a_px(p) for p in puntos], False, DADO_TRAZO_FINO * ESCALA_DIBUJO)
    return _limpiar(grande.resize((DADO_LADO, DADO_LADO), Image.LANCZOS))


def recortar_a_tinta(nombre, gris):
    """Recorta una imagen cuadrada de lado par a su tinta, con ancho y alto pares (si
    sale impar, se alarga un píxel): así el centro de la caja cae en un píxel entero.
    Devuelve el recorte y (dx, dy), lo que se aparta ese centro del de la imagen (el eje
    de giro de un dado o la referencia de un texto de la mesa)."""
    lado = gris.size[0]
    if gris.size != (lado, lado) or lado % 2:
        sys.exit(f"{nombre}: la imagen no es cuadrada de lado par: {gris.size}")
    caja = gris.getbbox()
    if caja is None:
        sys.exit(f"{nombre}: está vacía")
    izq, arriba, der, abajo = caja
    if (der - izq) % 2:
        der, izq = (der + 1, izq) if der < lado else (der, izq - 1)
    if (abajo - arriba) % 2:
        abajo, arriba = (abajo + 1, arriba) if abajo < lado else (abajo, arriba - 1)
    dx2, dy2 = izq + der - lado, arriba + abajo - lado
    if dx2 % 2 or dy2 % 2:
        sys.exit(f"{nombre}: el centro de la caja no cae en un píxel entero")
    return gris.crop((izq, arriba, der, abajo)), (dx2 // 2, dy2 // 2)


def recortar_dado(nombre, gris):
    """Un fotograma de un dado (DADO_LADO x DADO_LADO) recortado a su tinta."""
    return recortar_a_tinta(nombre, gris)


def radios_tinta(gris):
    """El radio del disco del centro sin tinta (el sitio del número) y lo más lejos que
    llega la tinta, en px desde el eje (el centro de la imagen), de centro de píxel a
    centro de píxel."""
    ancho, alto = gris.size
    datos = gris.load()
    cerca, lejos = 1e9, 0.0
    for y in range(alto):
        for x in range(ancho):
            if datos[x, y] > DADO_TINTA_MIN:
                d = math.hypot(x + 0.5 - ancho / 2, y + 0.5 - alto / 2)
                cerca = min(cerca, d)
                lejos = max(lejos, d)
    return cerca, lejos


def comprobar(nombre, gris, tamano=TAMANO, minimo=MARGEN_MINIMO):
    """tamano x tamano, con tinta y sin tocar el margen (minimo px)."""
    if gris.size != (tamano, tamano):
        sys.exit(f"{nombre}: mide {gris.size}, no {tamano}x{tamano}")
    caja = gris.point(lambda v: 255 if v > 8 else 0).getbbox()
    if caja is None:
        sys.exit(f"{nombre}: está vacío")
    izq, arriba, der, abajo = caja
    margen = min(izq, arriba, tamano - der, tamano - abajo)
    if margen < minimo:
        sys.exit(f"{nombre}: la tinta llega a {margen} px del borde (mínimo {minimo})")
    return margen


def guardar_png(gris, ruta):
    """PNG blanco con la tinta en el canal alfa: LVGLImage.py saca el A8 del alfa."""
    blanco = Image.new("L", gris.size, 255)
    Image.merge("LA", (blanco, gris)).save(ruta)


def hoja_contacto(imagenes, ruta):
    """Todos los iconos, a su tamaño real, en blanco sobre gris oscuro y con su nombre."""
    columnas = 5
    celda_ancho, celda_alto = TAMANO + 32, TAMANO + 36
    filas = (len(imagenes) + columnas - 1) // columnas
    hoja = Image.new("RGB", (columnas * celda_ancho, filas * celda_alto), (40, 40, 48))
    dibujo = ImageDraw.Draw(hoja)
    try:
        fuente = ImageFont.truetype("DejaVuSans.ttf", 13)
    except OSError:
        fuente = ImageFont.load_default()
    for n, (nombre, gris) in enumerate(imagenes):
        x = (n % columnas) * celda_ancho + 16
        y = (n // columnas) * celda_alto + 8
        dibujo.rectangle([x - 1, y - 1, x + TAMANO, y + TAMANO], outline=(70, 70, 80))
        hoja.paste((255, 255, 255), (x, y), gris)
        dibujo.text((x + TAMANO / 2, y + TAMANO + 14), nombre, fill=(200, 200, 200),
                    font=fuente, anchor="mm")
    hoja.save(ruta)


# --- Conversión a C --------------------------------------------------------------

def convertir_a_c(variable, ruta_png, dir_c, cf="A8"):
    """Pasa el PNG a dir_c/<variable>.c (const lv_image_dsc_t <variable>, A8 o el formato
    cf)."""
    subprocess.run(
        [sys.executable, str(CONVERSOR), "--ofmt", "C", "--cf", cf,
         "--name", variable, "-o", str(dir_c), str(ruta_png)],
        check=True, stdout=subprocess.DEVNULL)
    ruta_c = dir_c / f"{variable}.c"
    texto = ruta_c.read_text()
    # El conversor elige el include con __has_include("lvgl.h"); en Arduino la
    # carpeta de la librería lvgl está en la ruta de búsqueda, así que acaba en
    # #include "lvgl.h", el mismo que la fuente de terceros/montserrat. No hace
    # falta tocarlo; solo se añade el aviso de fichero generado.
    aviso = _aviso(cf)
    if not texto.startswith(aviso):
        ruta_c.write_text(aviso + texto)
    return ruta_c


def escribir_cabecera(nombres):
    lineas = [
        "// iconos.h — Iconos de los menús: imágenes A8 de 96x96 (solo alfa) para LVGL.",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar",
        "// el script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "// Se pintan como máscara con el color de image_recolor (opacidad de recolor al",
        "// máximo), así que el mismo icono vale para cualquier color de sección.",
        "",
        "#pragma once",
        "",
        "#include <lvgl.h>",
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
    ]
    lineas += [f"LV_IMAGE_DECLARE(icono_{n});" for n in nombres]
    lineas += ["", "#ifdef __cplusplus", "}", "#endif", ""]
    (DIR_C / "iconos.h").write_text("\n".join(lineas))


def _cabecera_c(lineas_intro):
    """El principio común de los .h generados: comentario, #pragma once, lvgl.h y el
    extern "C" abierto."""
    return lineas_intro + [
        "",
        "#pragma once",
        "",
        "#include <lvgl.h>",
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
    ]


_CIERRE_C = ["", "#ifdef __cplusplus", "}", "#endif", ""]


def escribir_moneda(lados):
    """moneda.h (la declaración de las caras enteras y de las tablas de niveles) y
    moneda.c (las tablas: por cada cara, sus imágenes del nivel 0, la entera, al
    último, la de canto)."""
    niveles = len(MONEDA_NIVELES) + 1
    lineas = _cabecera_c([
        "// moneda.h — Las dos caras de la moneda de HERRAMIENTAS: imágenes A8 (solo alfa)",
        "// para LVGL. Generado por herramientas/iconos/generar_iconos.py. No editar a mano:",
        "// cambiar el script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "// Se pintan como máscara con el color de image_recolor (opacidad de recolor al",
        "// máximo), como los iconos. Cada cara tiene MONEDA_NIVELES imágenes: el nivel 0 es",
        f"// la cara entera ({MONEDA_TAMANO}x{MONEDA_TAMANO}) y los siguientes, la misma cara estrechada de antemano",
        "// (" + ", ".join(f"{a}°" for a in MONEDA_NIVELES) + " de giro sobre su eje vertical),",
        "// recortada a su tinta y centrada. Para que la moneda gire, vista_tirada cambia de",
        "// imagen (lv_image_set_src()); LVGL no tiene que escalar nada al dibujar.",
    ])
    lineas += [f"#define MONEDA_LADO {MONEDA_TAMANO}   // lado de la cara entera, en px",
               f"#define MONEDA_NIVELES {niveles}", ""]
    lineas += [f"LV_IMAGE_DECLARE(imagen_moneda_{lado});" for lado in lados]
    lineas += [""]
    lineas += [f"extern const lv_image_dsc_t *const imagen_moneda_{lado}_niveles[MONEDA_NIVELES];"
               for lado in lados]
    lineas += _CIERRE_C
    (DIR_C_MONEDA / "moneda.h").write_text("\n".join(lineas))

    lineas = [
        "// moneda.c — Las tablas de niveles de las caras de la moneda (ver moneda.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "moneda.h"',
        "",
    ]
    for lado in lados:
        lineas += [f"LV_IMAGE_DECLARE(imagen_moneda_{lado}_{n});"
                   for n in range(1, niveles)]
    for lado in lados:
        lineas += ["", f"const lv_image_dsc_t *const imagen_moneda_{lado}_niveles[MONEDA_NIVELES] = {{",
                   f"    &imagen_moneda_{lado},"]
        lineas += [f"    &imagen_moneda_{lado}_{n}," for n in range(1, niveles)]
        lineas += ["};"]
    lineas += [""]
    (DIR_C_MONEDA / "moneda.c").write_text("\n".join(lineas))


def escribir_dados(dados):
    """dados.h y dados.c: por cada dado, la tabla de sus fotogramas (imagen y dónde va
    su centro respecto al eje de giro) y el radio del disco libre para el número.
    dados es [(nombre, [(variable, dx, dy), ...], radio_libre), ...]."""
    lineas = _cabecera_c([
        "// dados.h — Los dados que ruedan, de HERRAMIENTAS: la silueta de cada dado girada",
        "// de antemano, un fotograma por paso de giro, como imágenes A8 (solo alfa) para",
        "// LVGL. Generado por herramientas/iconos/generar_iconos.py. No editar a mano:",
        "// cambiar el script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "// Cada fotograma va recortado a su tinta (ancho y alto pares): dx y dy dicen dónde",
        "// cae el centro de la imagen respecto al eje de giro, en px. El fotograma 0 es el",
        "// dado sin girar; el n, girado n pasos en el sentido de las agujas del reloj.",
        "// DADOS_RADIO_LIBRE_<d> es el radio (px, por abajo) del disco del centro sin tinta",
        "// en ningún fotograma: el sitio del número.",
        "// Se pintan como máscara con el color de image_recolor, como los iconos.",
    ])
    lineas += [
        "typedef struct {",
        "  const lv_image_dsc_t *imagen;",
        "  int16_t dx;   // centro de la imagen respecto al eje de giro, en px",
        "  int16_t dy;",
        "} dado_fotograma_t;",
        "",
        f"#define DADOS_TIPOS {len(dados)}",
        "",
    ]
    for nombre, fotos, libre in dados:
        lineas += [f"#define DADOS_FOTOGRAMAS_{nombre.upper()} {len(fotos)}"]
    lineas += [""]
    for nombre, fotos, libre in dados:
        lineas += [f"#define DADOS_RADIO_LIBRE_{nombre.upper()} {libre}"]
    lineas += [""]
    for nombre, fotos, libre in dados:
        lineas += [f"extern const dado_fotograma_t dados_{nombre}[DADOS_FOTOGRAMAS_{nombre.upper()}];"]
    lineas += _CIERRE_C
    (DIR_C_DADOS / "dados.h").write_text("\n".join(lineas))

    lineas = [
        "// dados.c — Las tablas de fotogramas de los dados que ruedan (ver dados.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "dados.h"',
        "",
    ]
    for nombre, fotos, libre in dados:
        lineas += [f"LV_IMAGE_DECLARE({v});" for v, dx, dy in fotos]
    for nombre, fotos, libre in dados:
        lineas += ["", f"const dado_fotograma_t dados_{nombre}[DADOS_FOTOGRAMAS_{nombre.upper()}] = {{"]
        lineas += [f"    {{&{v}, {dx}, {dy}}}," for v, dx, dy in fotos]
        lineas += ["};"]
    lineas += [""]
    (DIR_C_DADOS / "dados.c").write_text("\n".join(lineas))


def hoja_dados(filas, ruta):
    """Los fotogramas de cada dado en una fila, a su tamaño real y colocados respecto a
    su eje (una cruz gris lo marca), en blanco sobre gris oscuro."""
    columnas = max(len(f) for _, f in filas)
    celda = DADO_LADO + 8
    hoja = Image.new("RGB", (columnas * celda, len(filas) * celda), (40, 40, 48))
    dibujo = ImageDraw.Draw(hoja)
    for fila, (nombre, fotos) in enumerate(filas):
        for col, (gris, dx, dy) in enumerate(fotos):
            cx, cy = col * celda + celda // 2, fila * celda + celda // 2
            dibujo.line([cx - 6, cy, cx + 6, cy], fill=(90, 90, 100))
            dibujo.line([cx, cy - 6, cx, cy + 6], fill=(90, 90, 100))
            ancho, alto = gris.size
            hoja.paste((255, 255, 255), (cx + dx - ancho // 2, cy + dy - alto // 2), gris)
    hoja.save(ruta)


def _borrar_sobrantes(carpetas, patron, sobra):
    """Borra los ficheros que ya no se generan: en cada (carpeta, extensión) de carpetas,
    los que casan con patron + extensión y para los que sobra(ruta) es cierto. Si no, el
    IDE seguiría compilando los .c que quedaron de una versión anterior."""
    for carpeta, extension in carpetas:
        for ruta in sorted(carpeta.glob(f"{patron}{extension}")):
            if sobra(ruta):
                ruta.unlink()
                print(f"borrado {ruta.relative_to(RAIZ)}")


def _borrar_fotogramas_sobrantes(nombre, cuantos):
    """Los fotogramas de un dado de cuando tenía más (los .c y sus .png)."""
    def sobra(ruta):
        numero = ruta.stem.rsplit("_", 1)[1]
        return numero.isdigit() and int(numero) >= cuantos
    _borrar_sobrantes(((DIR_C_DADOS, ".c"), (DIR_PNG_DADOS, ".png")),
                      f"dado_{nombre}_*", sobra)


# --- Los textos de MESA ----------------------------------------------------------
# Cada glifo del número (y "Jn") se dibuja a 4x con la fuente, con su punto de
# referencia en el centro de un lienzo cuadrado de lado par, se gira con el giro de su
# jugador, se reduce y se recorta a la tinta. La referencia de un glifo es el centro de
# su avance en x y la línea media de la banda de tinta de los dígitos en y: así, para
# componer un número, la vista pone la referencia de cada glifo en la línea del texto
# (girada), avanzando con el avance y el kerning de mesa_medidas.h, y cada imagen con su
# centro en la referencia más (dx, dy). La de una palabra es el centro de su tinta.

def _mesa_fuente(talla, ruta=MESA_FUENTE):
    """La fuente de la mesa a talla px, con el motor RAQM (kerning de HarfBuzz)."""
    return ImageFont.truetype(str(ruta), talla, layout_engine=ImageFont.Layout.RAQM)


def _tinta_unidades(fuente, texto):
    """La caja de la tinta de texto (izq, arriba, dcha, abajo) en px de fuente, desde la
    pluma en la línea base (arriba es negativo), dibujándolo y mirando los píxeles (el
    getbbox() de Pillow empieza siempre en la pluma, no en la tinta)."""
    talla = fuente.size
    lado = talla * (len(texto) + 2)
    pluma = (talla, lado - talla)
    lienzo = Image.new("L", (lado, lado), 0)
    ImageDraw.Draw(lienzo).text(pluma, texto, fill=255, font=fuente, anchor="ls")
    izq, arriba, der, abajo = lienzo.getbbox()
    return izq - pluma[0], arriba - pluma[1], der - pluma[0], abajo - pluma[1]


def medir_mesa():
    """Las medidas de la fuente de la mesa en unidades de la fuente (MESA_TALLA_MEDIDA
    por em): avance, tinta y kerning de cada glifo, la banda de los dígitos y la tinta
    de "J1".."J4"."""
    fuente = _mesa_fuente(MESA_TALLA_MEDIDA)
    avance = [fuente.getlength(c) for c in MESA_GLIFOS]
    tinta = [_tinta_unidades(fuente, c) for c in MESA_GLIFOS]
    kern = [[fuente.getlength(a + b) - avance[i] - avance[k]
             for k, b in enumerate(MESA_GLIFOS)] for i, a in enumerate(MESA_GLIFOS)]
    digitos = [t for c, t in zip(MESA_GLIFOS, tinta) if c.isdigit()]
    banda = (min(t[1] for t in digitos), max(t[3] for t in digitos))
    textos = [f"{prefijo}{j}" for _, prefijo in MESA_IDIOMAS for j in range(1, 5)]
    palabras = {texto: _tinta_unidades(fuente, texto) for texto in textos}
    return {"avance": avance, "tinta": tinta, "kern": kern, "banda": banda,
            "palabras": palabras}


def medir_capsula():
    """Lo mismo para las cifras de la cápsula (paso 40), en su fuente."""
    fuente = _mesa_fuente(MESA_TALLA_MEDIDA, MESA_CAPSULA_FUENTE)
    glifos = MESA_CAPSULA_GLIFOS
    avance = [fuente.getlength(c) for c in glifos]
    tinta = [_tinta_unidades(fuente, c) for c in glifos]
    kern = [[fuente.getlength(a + b) - avance[i] - avance[k]
             for k, b in enumerate(glifos)] for i, a in enumerate(glifos)]
    digitos = [t for c, t in zip(glifos, tinta) if c.isdigit()]
    banda = (min(t[1] for t in digitos), max(t[3] for t in digitos))
    return {"avance": avance, "tinta": tinta, "kern": kern, "banda": banda}


def _a_subpixel(unidades, talla):
    """De unidades de la fuente a 1/16 px a talla px por em, redondeado."""
    return round(unidades * talla * MESA_SUBPIXEL / MESA_TALLA_MEDIDA)


def dibujar_texto_girado(texto, talla, giro, medidas, ruta=MESA_FUENTE, glifos=MESA_GLIFOS):
    """texto (un glifo de glifos o una palabra) a talla px, girado giro grados en
    el sentido de las agujas del reloj alrededor de su referencia (ver arriba). Devuelve
    el recorte a la tinta (ancho y alto pares) y (dx, dy): dónde cae su centro respecto
    a la referencia, en px."""
    escala = ESCALA_DIBUJO
    fuente = _mesa_fuente(talla * escala, ruta)
    # Un lienzo de sobra, con la referencia en su centro.
    medio = talla * (len(texto) + 1) * escala
    lienzo = Image.new("L", (2 * medio, 2 * medio), 0)
    dibujo = ImageDraw.Draw(lienzo)
    if len(texto) == 1 and texto in glifos:
        av = medidas["avance"][glifos.index(texto)] * talla * escala / MESA_TALLA_MEDIDA
        arriba, abajo = medidas["banda"]
        media = (arriba + abajo) / 2 * talla * escala / MESA_TALLA_MEDIDA
        dibujo.text((medio - av / 2, medio - media), texto, fill=255, font=fuente, anchor="ls")
    else:
        # Primero donde caiga, para medir el centro de su tinta; luego, con él en medio.
        dibujo.text((medio, medio), texto, fill=255, font=fuente, anchor="ls")
        izq, arr, der, aba = lienzo.getbbox()
        cx, cy = (izq + der) / 2, (arr + aba) / 2
        lienzo = Image.new("L", (2 * medio, 2 * medio), 0)
        ImageDraw.Draw(lienzo).text((2 * medio - cx, 2 * medio - cy), texto, fill=255,
                                    font=fuente, anchor="ls")
    # Se recorta un cuadrado alrededor de la referencia en el que la tinta quepa girada:
    # medio lado, la esquina de la tinta más lejana más 2 px (de la imagen final).
    izq, arr, der, aba = lienzo.getbbox()
    lejos = max(math.hypot(x - medio, y - medio) for x in (izq, der) for y in (arr, aba))
    mitad = (math.ceil(lejos / escala) + 2) * escala
    if mitad > medio:
        sys.exit(f"{texto!r} a {talla}: no cabe en el lienzo")
    grande = lienzo.crop((medio - mitad, medio - mitad, medio + mitad, medio + mitad))
    # Girar: los múltiplos de 90° se giran exactos (sin remuestrear); los demás, con
    # BICUBIC a 4x. rotate() gira en sentido contrario a las agujas del reloj (en la
    # imagen, con y hacia abajo): por eso -giro. Lo mismo que hace ROTATE_270 para 90.
    exactos = {0: None, 90: Image.Transpose.ROTATE_270, 180: Image.Transpose.ROTATE_180,
               270: Image.Transpose.ROTATE_90}
    if giro in exactos:
        if exactos[giro] is not None:
            grande = grande.transpose(exactos[giro])
    else:
        grande = grande.rotate(-giro, resample=Image.BICUBIC)
    lado = 2 * mitad // escala
    gris = _limpiar(grande.resize((lado, lado), Image.LANCZOS))
    return recortar_a_tinta(f"{texto!r} a {talla} y {giro}°", gris)


def _mesa_nombre_glifo(c):
    return "menos" if c == "-" else c


def _capsula_nombre_glifo(c):
    return {"+": "mas", "\u2212": "menos"}.get(c, c)


def _mesa_nombre_rotulo(i, j, giro):
    """La variable de "Jn" del idioma i: en español, como antes del paso 34 (así sus .c
    salen idénticos); en los demás, con el código del idioma delante."""
    codigo, prefijo = MESA_IDIOMAS[i]
    pre = "" if i == 0 else f"{codigo}_"
    return f"mesa_rotulo_{pre}{prefijo.lower()}{j}_{giro}"


def _rotulos_mesa():
    """Los "Jn" que hacen falta: (j, giro), cada uno con el giro de su asiento (J1 siempre
    a 0, compartido), en MESA y en DOS Y DOS (paso 51: solo añade J2 a 0 y J4 a 180)."""
    todos = list(MESA_GIROS.values()) + list(MESA_DOS_GIROS.values())
    return sorted({(j + 1, giros[j]) for giros in todos for j in range(len(giros))})


def _giros_capsula():
    """Los giros de los textos de todos los asientos: los de la cápsula, que se orienta
    hacia cualquier jugador."""
    return sorted({g for giros in MESA_GIROS.values() for g in giros})


def escribir_mesa(medidas, juegos, rotulos, medidas_capsula, capsula):
    """mesa_medidas.h (sin LVGL: medidas de la fuente y cajas de las imágenes) y
    mesa_glifos.h/.c (las tablas de imágenes). juegos es {(talla, giro): [(variable, caja)]
    por glifo}, rotulos {(idioma, j, giro): (variable, caja)} y capsula {giro: [(variable,
    caja)] por glifo}; una caja es (ancho, alto, dx, dy)."""
    idiomas = range(len(MESA_IDIOMAS))
    vistas = sorted(MESA_TALLAS)
    giros_capsula = _giros_capsula()
    n_glifos = len(MESA_GLIFOS)

    def fila(valores):
        return "{" + ", ".join(str(v) for v in valores) + "}"

    def caja(c):
        return fila(c)

    nada = (0, 0, 0, 0)
    lineas = [
        "// mesa_medidas.h — Medidas de los textos de MESA (Disposicion::Alrededor): el número",
        "// de cada jugador y \"Jn\", como imágenes ya giradas (ver mesa_glifos.h), y la",
        "// cápsula del cambio acumulado. Las etiquetas (\"VIDAS\") las genera la placa (paso 50).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el",
        "// script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "//",
        "// Sin LVGL (solo <stdint.h>): sirve en C y en C++ y se usa en ui/ sin LVGL y en las",
        "// pruebas del PC. Todo static const: cada fichero que lo incluye tiene su copia, y",
        "// el enlazador quita lo que no se usa.",
        "//",
        "// Índices: el idioma i (el de app/idioma.h: 0 español, 1 inglés), solo en \"Jn\";",
        "// la vista v = jugadores - 2 (0..2); el jugador j (0..3); el glifo g en el",
        f"// orden de \"{MESA_GLIFOS}\" ('-' es el 0 y '0'..'9', del 1 al 10).",
        "// Unidades: las medidas de la fuente, en 1/16 px a la talla de su vista, sin girar,",
        "// desde la pluma en la línea base; las cajas, en px, ya giradas.",
        "// Componer un número: la pluma avanza mesa_glifos_avance más mesa_glifos_kern[v][a][b]",
        "// entre cada par; la referencia de cada glifo es su pluma más la mitad de su avance,",
        "// sobre la línea media de la banda de los dígitos. Esa referencia, girada con el giro",
        "// del jugador alrededor del centro del texto, más (dx, dy) de su caja, es el centro",
        "// de su imagen. La de \"Jn\" es el centro de su tinta.",
        "",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        f"#define MESA_GLIFOS_N {n_glifos}       // glifos del número: \"{MESA_GLIFOS}\"",
        f"#define MESA_GLIFOS_VISTAS {len(vistas)}  // 2, 3 y 4 jugadores",
        f"#define MESA_GLIFOS_JUGADORES {max(vistas)}",
        f"#define MESA_GLIFOS_GIROS {len(giros_capsula)}   // los giros de la cápsula (mesa_capsula_giro)",
        f"#define MESA_GLIFOS_IDIOMAS {len(MESA_IDIOMAS)}  // los de app/idioma.h, en su orden",
        f"#define MESA_CAPSULA_N {len(MESA_CAPSULA_GLIFOS)}      // las cifras de la cápsula: 0 '+', 1 U+2212, 2..11 '0'..'9'",
        f"#define MESA_CAPSULA_TALLA {MESA_CAPSULA_TALLA}  // Montserrat Medium, la de la cápsula de las demás vistas",
        "",
        "// La talla (px por em) del número con 2, 3 y 4 jugadores.",
    ]
    lineas += [f"#define MESA_GLIFOS_TALLA_{n} {MESA_TALLAS[n]}" for n in vistas]
    lineas += ["", "// El alto de la banda de tinta de los dígitos, en 1/16 px (de lo más alto de"
               " su tinta a", "// lo más bajo, con lo que el 0 y el 8 bajan de la línea base)."]
    arriba, abajo = medidas["banda"]
    lineas += [f"#define MESA_GLIFOS_ALTO_{n} {_a_subpixel(abajo - arriba, MESA_TALLAS[n])}"
               for n in vistas]
    lineas += ["", f"#define MESA_ROTULO_TALLA {MESA_ROTULO_TALLA}   // \"Jn\"", ""]
    lineas += ["// El prefijo de \"Jn\" de las imágenes de cada idioma: tiene que ser el de",
               "// ui/textos (Texto::PrefijoJugador; prueba_pose_mesa).",
               "static const char *const mesa_idioma_prefijo[MESA_GLIFOS_IDIOMAS] = {"
               + ", ".join(f'"{p}"' for _, p in MESA_IDIOMAS) + "};", ""]
    lineas += ["// El giro de los textos de cada jugador (grados, en el sentido de las agujas del",
               "// reloj); -1 donde no hay jugador.",
               "static const int16_t mesa_glifos_giro[MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES] = {"]
    lineas += ["    " + fila(list(MESA_GIROS[n]) + [-1] * (max(vistas) - len(MESA_GIROS[n]))) + ","
               for n in vistas]
    lineas += ["};", "",
               "// Los giros de mesa_capsula_glifos y mesa_capsula_caja, en su orden.",
               f"static const int16_t mesa_capsula_giro[MESA_GLIFOS_GIROS] = {fila(giros_capsula)};",
               "",
               "// El avance de cada glifo (1/16 px).",
               "static const int16_t mesa_glifos_avance[MESA_GLIFOS_VISTAS][MESA_GLIFOS_N] = {"]
    lineas += ["    " + fila(_a_subpixel(a, MESA_TALLAS[n]) for a in medidas["avance"]) + ","
               for n in vistas]
    lineas += ["};", "",
               "// Dónde empieza y acaba la tinta de cada glifo, desde su pluma (1/16 px).",
               "static const int16_t mesa_glifos_tinta[MESA_GLIFOS_VISTAS][MESA_GLIFOS_N][2] = {"]
    for n in vistas:
        lineas += ["    {" + ", ".join(fila((_a_subpixel(t[0], MESA_TALLAS[n]),
                                             _a_subpixel(t[2], MESA_TALLAS[n])))
                                       for t in medidas["tinta"]) + "},"]
    lineas += ["};", "",
               "// El kerning entre cada par de glifos, [izquierdo][derecho] (1/16 px; negativo,",
               "// se juntan). Sacado de la fuente con HarfBuzz (Pillow con raqm).",
               "static const int16_t mesa_glifos_kern[MESA_GLIFOS_VISTAS][MESA_GLIFOS_N][MESA_GLIFOS_N] = {"]
    for n in vistas:
        lineas += ["    {"]
        lineas += ["        " + fila(_a_subpixel(k, MESA_TALLAS[n]) for k in fila_k) + ","
                   for fila_k in medidas["kern"]]
        lineas += ["    },"]
    lineas += ["};", "",
               "// La tinta sin girar de \"J1\"..\"J4\" (en la talla MESA_ROTULO_TALLA) de cada",
               "// idioma: {ancho, alto}, en 1/16 px.",
               "static const int16_t mesa_rotulos_tinta[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_JUGADORES][2] = {"]
    for _, prefijo in MESA_IDIOMAS:
        tintas = []
        for j in range(1, 5):
            t = medidas["palabras"][f"{prefijo}{j}"]
            tintas.append(fila((_a_subpixel(t[2] - t[0], MESA_ROTULO_TALLA),
                                _a_subpixel(t[3] - t[1], MESA_ROTULO_TALLA))))
        lineas += ["    {" + ", ".join(tintas) + "},"]
    lineas += ["};",
               "",
               "// Las cajas de las imágenes, ya giradas: {ancho, alto, dx, dy} en px (ancho y alto",
               "// pares; dx y dy, dónde cae su centro respecto a la referencia). Ceros donde no hay",
               "// jugador.",
               "static const int16_t mesa_glifos_caja[MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES][MESA_GLIFOS_N][4] = {"]
    for n in vistas:
        lineas += ["    {"]
        for j in range(max(vistas)):
            if j < n:
                cajas = [c for _, c in juegos[(MESA_TALLAS[n], MESA_GIROS[n][j])]]
            else:
                cajas = [nada] * n_glifos
            lineas += ["        {" + ", ".join(caja(c) for c in cajas) + "},"]
        lineas += ["    },"]
    lineas += ["};",
               "static const int16_t mesa_rotulos_caja[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES][4] = {"]
    for i in idiomas:
        lineas += ["    {"]
        for n in vistas:
            cajas = [rotulos[(i, j + 1, MESA_GIROS[n][j])][1] if j < n else nada
                     for j in range(max(vistas))]
            lineas += ["        {" + ", ".join(caja(c) for c in cajas) + "},"]
        lineas += ["    },"]
    # DOS Y DOS con 4 (paso 51): el giro de cada jugador y la caja de su "Jn" (los números
    # son los de MESA 4: el juego del jugador de MESA 4 con el mismo giro).
    dos = MESA_DOS_GIROS[max(vistas)]
    lineas += ["};", "",
               "// DOS Y DOS con 4 jugadores (paso 51; con 2 y 3 es MESA): el giro de los textos de",
               "// cada jugador (la mitad de abajo, derecha; la de arriba, girada 180) y la caja de",
               "// su \"Jn\" por idioma. El número usa los glifos de MESA 4 del mismo giro.",
               "static const int16_t mesa_glifos_giro_dos[MESA_GLIFOS_JUGADORES] = " + fila(dos) + ";",
               "static const int16_t mesa_rotulos_caja_dos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_JUGADORES][4] = {"]
    for i in idiomas:
        lineas += ["    {" + ", ".join(caja(rotulos[(i, j + 1, dos[j])][1]) for j in range(len(dos))) + "},"]
    lineas += ["};", "",
               "// La cápsula del cambio acumulado (paso 40; en 1/16 px a MESA_CAPSULA_TALLA): el alto",
               "// de la banda de sus dígitos, el avance y la tinta de cada cifra, su kerning y la caja",
               "// de cada imagen, por giro (en el orden de mesa_capsula_giro). Referencia, como en el",
               "// número: el centro del avance y la línea media de la banda.",
               f"#define MESA_CAPSULA_ALTO {_a_subpixel(medidas_capsula['banda'][1] - medidas_capsula['banda'][0], MESA_CAPSULA_TALLA)}",
               "static const int16_t mesa_capsula_avance[MESA_CAPSULA_N] = "
               + fila(_a_subpixel(a, MESA_CAPSULA_TALLA) for a in medidas_capsula["avance"]) + ";",
               "static const int16_t mesa_capsula_tinta[MESA_CAPSULA_N][2] = {"
               + ", ".join(fila((_a_subpixel(t[0], MESA_CAPSULA_TALLA), _a_subpixel(t[2], MESA_CAPSULA_TALLA)))
                           for t in medidas_capsula["tinta"]) + "};",
               "static const int16_t mesa_capsula_kern[MESA_CAPSULA_N][MESA_CAPSULA_N] = {"]
    lineas += ["    " + fila(_a_subpixel(k, MESA_CAPSULA_TALLA) for k in fila_k) + ","
               for fila_k in medidas_capsula["kern"]]
    lineas += ["};",
               "static const int16_t mesa_capsula_caja[MESA_GLIFOS_GIROS][MESA_CAPSULA_N][4] = {"]
    lineas += ["    {" + ", ".join(caja(c) for _, c in capsula[g]) + "}," for g in giros_capsula]
    lineas += ["};", ""]
    (DIR_C_MESA / "mesa_medidas.h").write_text("\n".join(lineas))

    lineas = _cabecera_c([
        "// mesa_glifos.h — Los textos de MESA (Disposicion::Alrededor) ya girados: cada glifo",
        f"// del número (\"{MESA_GLIFOS}\"), \"Jn\" y las cifras de la cápsula, como imágenes A8",
        "// (solo alfa) para LVGL.",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el",
        "// script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "// Mismos índices que mesa_medidas.h (las medidas y las cajas, sin LVGL). Se pintan",
        "// como máscara con el color de image_recolor, como los iconos. NULL donde no hay",
        "// jugador.",
    ])
    lineas.insert(lineas.index("#include <lvgl.h>") + 1, '#include "mesa_medidas.h"')
    lineas += [
        "extern const lv_image_dsc_t *const mesa_glifos_digitos[MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES][MESA_GLIFOS_N];",
        "extern const lv_image_dsc_t *const mesa_glifos_rotulos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES];",
        "extern const lv_image_dsc_t *const mesa_capsula_glifos[MESA_GLIFOS_GIROS][MESA_CAPSULA_N];   // por mesa_capsula_giro",
        "extern const lv_image_dsc_t *const mesa_glifos_rotulos_dos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_JUGADORES];   // DOS Y DOS con 4",
    ]
    lineas += _CIERRE_C
    (DIR_C_MESA / "mesa_glifos.h").write_text("\n".join(lineas))

    lineas = [
        "// mesa_glifos.c — Las tablas de imágenes de los textos de MESA (ver mesa_glifos.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "mesa_glifos.h"',
        "",
    ]
    for clave in sorted(juegos):
        lineas += [f"LV_IMAGE_DECLARE({v});" for v, _ in juegos[clave]]
    lineas += [f"LV_IMAGE_DECLARE({rotulos[k][0]});" for k in sorted(rotulos)]
    for g in giros_capsula:
        lineas += [f"LV_IMAGE_DECLARE({v});" for v, _ in capsula[g]]
    lineas += ["", "const lv_image_dsc_t *const mesa_glifos_digitos[MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES][MESA_GLIFOS_N] = {"]
    for n in vistas:
        lineas += [f"    {{  // {n} jugadores"]
        for j in range(max(vistas)):
            if j < n:
                lineas += ["        {" + ", ".join(f"&{v}" for v, _ in
                                                   juegos[(MESA_TALLAS[n], MESA_GIROS[n][j])]) + "},"]
            else:
                lineas += ["        {" + ", ".join(["NULL"] * n_glifos) + "},"]
        lineas += ["    },"]
    lineas += ["};", "",
               "const lv_image_dsc_t *const mesa_glifos_rotulos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_VISTAS][MESA_GLIFOS_JUGADORES] = {"]
    for i in idiomas:
        lineas += [f"    {{  // {MESA_IDIOMAS[i][0]}"]
        for n in vistas:
            lineas += ["        {" + ", ".join(f"&{rotulos[(i, j + 1, MESA_GIROS[n][j])][0]}"
                                               if j < n else "NULL"
                                               for j in range(max(vistas))) + "},"]
        lineas += ["    },"]
    lineas += ["};", "",
               "const lv_image_dsc_t *const mesa_capsula_glifos[MESA_GLIFOS_GIROS][MESA_CAPSULA_N] = {"]
    lineas += ["    {" + ", ".join(f"&{v}" for v, _ in capsula[g]) + "}," for g in giros_capsula]
    lineas += ["};", "",
               "const lv_image_dsc_t *const mesa_glifos_rotulos_dos[MESA_GLIFOS_IDIOMAS][MESA_GLIFOS_JUGADORES] = {"]
    lineas += [f"    {{" + ", ".join(f"&{rotulos[(i, j + 1, dos[j])][0]}" for j in range(len(dos)))
               + f"}},  // {MESA_IDIOMAS[i][0]}" for i in idiomas]
    lineas += ["};", ""]
    (DIR_C_MESA / "mesa_glifos.c").write_text("\n".join(lineas))


def _lround(x):
    """Redondea como lround() de C (las mitades, lejos del 0), no como round()."""
    return int(math.copysign(math.floor(abs(x) + 0.5), x))


def _pegar(hoja, gris, cx, cy, dx, dy, color=(255, 255, 255)):
    """Pega la imagen con su centro en (cx + dx, cy + dy) (ancho y alto pares)."""
    ancho, alto = gris.size
    hoja.paste(color, (cx + dx - ancho // 2, cy + dy - alto // 2), gris)


def _cruz(dibujo, cx, cy, color=(90, 90, 100)):
    dibujo.line([cx - 6, cy, cx + 6, cy], fill=color)
    dibujo.line([cx, cy - 6, cx, cy + 6], fill=color)


def hoja_mesa(filas, ruta):
    """Una fila por (vista, jugador): sus 11 glifos y "Jn", cada uno sobre una
    cruz en su referencia. filas es [(rótulo, [(gris, dx, dy), ...]), ...]."""
    radio = max(max(abs(dx) + g.size[0] // 2, abs(dy) + g.size[1] // 2)
                for _, imgs in filas for g, dx, dy in imgs)
    celda = 2 * radio + 8
    margen = 90
    columnas = max(len(imgs) for _, imgs in filas)
    hoja = Image.new("RGB", (margen + columnas * celda, len(filas) * celda), (40, 40, 48))
    dibujo = ImageDraw.Draw(hoja)
    try:
        letra = ImageFont.truetype("DejaVuSans.ttf", 13)
    except OSError:
        letra = ImageFont.load_default()
    for f, (rotulo, imgs) in enumerate(filas):
        cy = f * celda + celda // 2
        dibujo.text((8, cy), rotulo, fill=(200, 200, 200), font=letra, anchor="lm")
        for c, (gris, dx, dy) in enumerate(imgs):
            cx = margen + c * celda + celda // 2
            _pegar(hoja, gris, cx, cy, dx, dy)
            _cruz(dibujo, cx, cy, (230, 80, 80))
    hoja.save(ruta)


# Para las maquetas (solo para mirarlas; no van al firmware): el centro de los textos de
# cada asiento, a r del centro de la pantalla en el ángulo medio de su sector (los de
# ui/mesa: 97, 92 y 91 desde el paso 55, redondeados a px como en sus tablas), el hueco
# entre el número y "Jn" (POSE_MESA_HUECO, ui/pose_mesa.h) y unos grises. Las rayas (3 px),
# el círculo del centro (r 32, MESA_CENTRO_RADIO de ui/mesa.h) y su zona libre (r 36,
# MESA_CENTRO_LIBRE), como en la pantalla, para ver lo que sobra. Hasta el paso 55, en vez
# del círculo, la caja de la batería.
MESA_MAQUETA_RADIO = {2: 97, 3: 92, 4: 91}
MESA_MAQUETA_HUECO = 8
MESA_MAQUETA_CENTRO = 32
MESA_MAQUETA_LIBRE = 36
MESA_MAQUETA_VALORES = ("444", "-99", "40", "174", "-7")


def _componer(texto, v, medidas_px):
    """Las referencias de los glifos de texto (u en px a lo largo del texto, respecto al
    centro de su tinta) y el alto de la banda, con el avance y el kerning de la vista v
    en 1/16 px, como lo hará el firmware."""
    avance, tinta, kern = medidas_px["avance"][v], medidas_px["tinta"][v], medidas_px["kern"][v]
    idx = [MESA_GLIFOS.index(c) for c in texto]
    pluma, plumas = 0, []
    for n, g in enumerate(idx):
        if n:
            pluma += avance[idx[n - 1]] + kern[idx[n - 1]][g]
        plumas.append(pluma)
    izq = plumas[0] + tinta[idx[0]][0]
    der = plumas[-1] + tinta[idx[-1]][1]
    centro = (izq + der) / 2
    return [(g, (p + avance[g] / 2 - centro) / MESA_SUBPIXEL) for g, p in zip(idx, plumas)]


def maquetas_mesa(n, juegos, rotulos, medidas, ruta, idioma=0, asientos=None):
    """Paneles de 360x360 con la mesa de n jugadores: los sectores en grises y, en cada
    uno, un valor de MESA_MAQUETA_VALORES (en orden, los que hagan falta para enseñarlos
    todos) y "Jn" encima (el del idioma), compuestos con el kerning. asientos: los de otra
    mesa, (a1, a2, cx, cy, giro) por jugador (DOS Y DOS, MESA_DOS_ASIENTOS); sin ellos,
    los de MESA."""
    _, prefijo = MESA_IDIOMAS[idioma]
    talla = MESA_TALLAS[n]
    v = sorted(MESA_TALLAS).index(n)
    medidas_px = {
        "avance": [[_a_subpixel(a, MESA_TALLAS[m]) for a in medidas["avance"]] for m in sorted(MESA_TALLAS)],
        "tinta": [[(_a_subpixel(t[0], MESA_TALLAS[m]), _a_subpixel(t[2], MESA_TALLAS[m]))
                   for t in medidas["tinta"]] for m in sorted(MESA_TALLAS)],
        "kern": [[[_a_subpixel(k, MESA_TALLAS[m]) for k in f] for f in medidas["kern"]]
                 for m in sorted(MESA_TALLAS)],
    }
    arriba, abajo = medidas["banda"]
    alto_num = _a_subpixel(abajo - arriba, talla)   # en 1/16 px, como MESA_GLIFOS_ALTO_n
    paneles = math.ceil(len(MESA_MAQUETA_VALORES) / n)
    hoja = Image.new("RGB", (paneles * 368, 360), (20, 20, 24))
    grises = ((70, 70, 80), (95, 95, 105))
    for p in range(paneles):
        x0 = p * 368
        panel = Image.new("RGB", (360, 360), (20, 20, 24))
        dibujo = ImageDraw.Draw(panel)
        paso = 360 / n
        if asientos is None:
            # Los de MESA: J1 abajo (90°), los demás en el sentido del reloj, a su radio.
            r = MESA_MAQUETA_RADIO[n]
            sitios = []
            for j in range(n):
                medio_a = 90 + j * paso
                sitios.append((medio_a - paso / 2, medio_a + paso / 2,
                               _lround(r * math.cos(math.radians(medio_a))),
                               _lround(r * math.sin(math.radians(medio_a))), MESA_GIROS[n][j]))
        else:
            sitios = asientos
        for j, (a1, a2, _, _, _) in enumerate(sitios):
            dibujo.pieslice([0, 0, 359, 359], a1, a2, fill=grises[j % 2])
        for a1, _, _, _, _ in sitios:
            raya = math.radians(a1)
            dibujo.line([180, 180, 180 + 180 * math.cos(raya), 180 + 180 * math.sin(raya)],
                        fill=(20, 20, 24), width=3)
        r = MESA_MAQUETA_CENTRO
        dibujo.ellipse([180 - r, 180 - r, 180 + r, 180 + r], fill=(0, 0, 0),
                       outline=(92, 92, 96), width=2)
        r = MESA_MAQUETA_LIBRE
        dibujo.ellipse([180 - r, 180 - r, 180 + r, 180 + r], outline=(120, 160, 120))
        for j, (_, _, sx, sy, giro) in enumerate(sitios):
            cx = 180 + sx
            cy = 180 + sy
            c, s = math.cos(math.radians(giro)), math.sin(math.radians(giro))

            def en_pantalla(u, w):
                # (u, w) en el texto sin girar (w hacia abajo), girado y llevado al asiento.
                return _lround(cx + u * c - w * s), _lround(cy + u * s + w * c)

            texto = MESA_MAQUETA_VALORES[(p * n + j) % len(MESA_MAQUETA_VALORES)]
            for g, u in _componer(texto, v, medidas_px):
                variable, (ancho, alto_c, dx, dy) = juegos[(talla, giro)][g]
                x, y = en_pantalla(u, 0)
                _pegar(panel, _MESA_IMAGENES[variable], x, y, dx, dy)
            # Como ui/pose_mesa: en 1/16 px, la mitad de los dos altos redondeada hacia
            # arriba a px, más el hueco.
            rot_var, (_, _, dx, dy) = rotulos[(idioma, j + 1, giro)]
            t = medidas["palabras"][f"{prefijo}{j + 1}"]
            alto_rot = _a_subpixel(t[3] - t[1], MESA_ROTULO_TALLA)
            x, y = en_pantalla(0, -(math.ceil((alto_num + alto_rot) / (2 * MESA_SUBPIXEL))
                                    + MESA_MAQUETA_HUECO))
            _pegar(panel, _MESA_IMAGENES[rot_var], x, y, dx, dy, (255, 200, 120))
        mascara = Image.new("L", (360, 360), 0)
        ImageDraw.Draw(mascara).ellipse([0, 0, 359, 359], fill=255)
        hoja.paste(panel, (x0, 0), mascara)
    hoja.save(ruta)


# Las imágenes de la mesa ya recortadas, por variable (para la hoja y las maquetas).
_MESA_IMAGENES = {}


def _mesa_imagen(variable, texto, talla, giro, medidas, cuenta, ruta=MESA_FUENTE,
                 glifos=MESA_GLIFOS):
    """Dibuja, guarda (PNG y .c) y apunta una imagen de la mesa; devuelve su caja."""
    recorte, (dx, dy) = dibujar_texto_girado(texto, talla, giro, medidas, ruta, glifos)
    ruta_png = DIR_PNG_MESA / f"{variable}.png"
    guardar_png(recorte, ruta_png)
    convertir_a_c(variable, ruta_png, DIR_C_MESA)
    _MESA_IMAGENES[variable] = recorte
    cuenta.append(variable)
    ancho, alto = recorte.size
    return ancho, alto, dx, dy


def generar_mesa():
    """Los textos de MESA: imágenes, tablas, medidas, hoja de contacto y maquetas."""
    from PIL import features
    if not features.check("raqm"):
        sys.exit("Pillow no tiene raqm (libraqm): hace falta para el kerning de la mesa"
                 " (ver herramientas/iconos/README.md)")
    if not MESA_FUENTE.is_file():
        sys.exit(f"No se encuentra la fuente de la mesa: {MESA_FUENTE}")
    DIR_C_MESA.mkdir(parents=True, exist_ok=True)
    DIR_PNG_MESA.mkdir(parents=True, exist_ok=True)
    medidas = medir_mesa()
    generadas = []

    juegos = {}
    for n in sorted(MESA_TALLAS):
        for giro in MESA_GIROS[n]:
            clave = (MESA_TALLAS[n], giro)
            if clave in juegos:
                continue   # el mismo juego (talla y giro) para dos jugadores: se comparte
            juegos[clave] = []
            for c in MESA_GLIFOS:
                variable = f"mesa_{clave[0]}_{giro}_{_mesa_nombre_glifo(c)}"
                caja = _mesa_imagen(variable, c, clave[0], giro, medidas, generadas)
                juegos[clave].append((variable, caja))
    rotulos = {}
    for i, (_, prefijo) in enumerate(MESA_IDIOMAS):
        for j, giro in _rotulos_mesa():
            variable = _mesa_nombre_rotulo(i, j, giro)
            rotulos[(i, j, giro)] = (variable, _mesa_imagen(variable, f"{prefijo}{j}",
                                                            MESA_ROTULO_TALLA, giro, medidas,
                                                            generadas))
    # Las cifras de la cápsula, en cada giro (paso 40).
    medidas_capsula = medir_capsula()
    capsula = {}
    for giro in _giros_capsula():
        capsula[giro] = []
        for c in MESA_CAPSULA_GLIFOS:
            variable = f"mesa_capsula_{giro}_{_capsula_nombre_glifo(c)}"
            capsula[giro].append((variable, _mesa_imagen(variable, c, MESA_CAPSULA_TALLA, giro,
                                                         medidas_capsula, generadas,
                                                         MESA_CAPSULA_FUENTE, MESA_CAPSULA_GLIFOS)))
    hoja_mesa([(f"{giro}°", [(_MESA_IMAGENES[v], c[2], c[3]) for v, c in capsula[giro]])
               for giro in _giros_capsula()], DIR_PNG_MESA / "capsula.png")
    escribir_mesa(medidas, juegos, rotulos, medidas_capsula, capsula)

    nombres = set(generadas) | {"mesa_glifos"}
    _borrar_sobrantes(((DIR_C_MESA, ".c"),), "*", lambda r: r.stem not in nombres)
    _borrar_sobrantes(((DIR_PNG_MESA, ".png"),), "mesa_*", lambda r: r.stem not in nombres)

    def bytes_de(variables):
        return sum(_MESA_IMAGENES[v].size[0] * _MESA_IMAGENES[v].size[1] for v in variables)

    filas = []
    for n in sorted(MESA_TALLAS):
        for j, giro in enumerate(MESA_GIROS[n]):
            imgs = [(_MESA_IMAGENES[v], c[2], c[3]) for v, c in juegos[(MESA_TALLAS[n], giro)]]
            for i in range(len(MESA_IDIOMAS)):
                var, c = rotulos[(i, j + 1, giro)]
                imgs.append((_MESA_IMAGENES[var], c[2], c[3]))
            filas.append((f"{n} jug. J{j + 1}\n{giro}°", imgs))
    # Los "Jn" de DOS Y DOS que no tiene MESA (paso 51), con los glifos de su giro.
    for n, giros in sorted(MESA_DOS_GIROS.items()):
        for j, giro in enumerate(giros):
            if MESA_GIROS[n][j] == giro:
                continue
            imgs = [(_MESA_IMAGENES[v], c[2], c[3]) for v, c in juegos[(MESA_TALLAS[n], giro)]]
            for i in range(len(MESA_IDIOMAS)):
                var, c = rotulos[(i, j + 1, giro)]
                imgs.append((_MESA_IMAGENES[var], c[2], c[3]))
            filas.append((f"dos {n} J{j + 1}\n{giro}°", imgs))
    hoja_mesa(filas, DIR_PNG_MESA / "hoja.png")
    for n in sorted(MESA_TALLAS):
        for i, (codigo, _) in enumerate(MESA_IDIOMAS):
            sufijo = "" if i == 0 else f"_{codigo}"
            maquetas_mesa(n, juegos, rotulos, medidas,
                          DIR_PNG_MESA / f"maqueta_{n}{sufijo}.png", i)
    # DOS Y DOS (paso 51), con sus asientos.
    for n, asientos in sorted(MESA_DOS_ASIENTOS.items()):
        for i, (codigo, _) in enumerate(MESA_IDIOMAS):
            sufijo = "" if i == 0 else f"_{codigo}"
            maquetas_mesa(n, juegos, rotulos, medidas,
                          DIR_PNG_MESA / f"maqueta_dos_{n}{sufijo}.png", i, asientos)

    for (talla, giro), lista in sorted(juegos.items()):
        print(f"mesa {talla:3} px {giro:3}°  {len(lista)} glifos  {bytes_de(v for v, _ in lista):6} bytes")
    for i, (codigo, prefijo) in enumerate(MESA_IDIOMAS):
        rot = [v for k, (v, _) in rotulos.items() if k[0] == i]
        print(f"mesa {codigo} {prefijo}n    {len(rot)} imágenes  {bytes_de(rot):6} bytes")
    kern = medidas["kern"]
    for par in ("74", "7-", "47", "11", "-7", "-9"):
        a, b = (MESA_GLIFOS.index(c) for c in par)
        print(f"kerning \"{par}\": {kern[a][b]:+.0f}/1000 em = "
              + ", ".join(f"{_a_subpixel(kern[a][b], MESA_TALLAS[n]):+d}/16 px a {MESA_TALLAS[n]}"
                          for n in sorted(MESA_TALLAS)))
    print(f"{len(generadas)} imágenes de la mesa, {bytes_de(generadas)} bytes de imagen;"
          f" hoja y maquetas en {DIR_PNG_MESA.relative_to(RAIZ)}")


# --- Las banderas de IDIOMA ------------------------------------------------------
# Cada una se calcula píxel a píxel a 4x (el color de la bandera en el centro de cada
# píxel), se recorta en círculo con un aro claro y se reduce con LANCZOS: así el borde
# redondo sale suavizado en el alfa y los bordes entre colores, también.

def _color_es(u, v):
    """España, sin escudo: rojo, gualda (el doble de alto) y rojo. u, v en -1..1 (v hacia
    abajo) en el cuadrado de la chapa: la bandera entera es más ancha (2:3) y se ve su
    centro, de alto completo, que es donde están las tres franjas."""
    return BANDERA_GUALDA if abs(v) <= 0.5 else BANDERA_ROJO_ES


def _color_uk(u, v):
    """La Union Jack (1:2, en unidades de 60x30 con el centro en 0, 0), de alto completo:
    se ve su centro. Cruz de San Jorge roja de 6 con 2 de blanco a cada lado (10); aspa
    de San Andrés blanca de 6 sobre el azul y, encima, la de San Patricio roja de 2,
    desplazada (counterchanged): pegada a la línea del aspa, del lado que gira en el
    sentido contrario a las agujas del reloj en el cuartel de arriba a la izquierda (por
    debajo de la diagonal) y en simetría de 180° en los demás: en los dos de la izquierda
    (el asta), por debajo; en los de la derecha, por encima. Lo que queda de la franja
    blanca de 6 del aspa es 1 por el lado del rojo y 3 por el otro."""
    x, y = u * 15, v * 15   # alto completo: 30 unidades en el diámetro
    if abs(x) <= 3 or abs(y) <= 3:
        return BANDERA_ROJO_UK
    if abs(x) <= 5 or abs(y) <= 5:
        return BANDERA_BLANCO
    su = 1 if x > 0 else -1
    sv = 1 if y > 0 else -1
    linea = x * su * sv / 2          # la diagonal del cuartel: y = ±x/2
    d = (y - linea) * 2 / math.sqrt(5)   # distancia perpendicular, + por debajo
    if abs(d) <= 3:
        lado_rojo = d > 0 if su < 0 else d < 0
        if lado_rojo and abs(d) <= 2:
            return BANDERA_ROJO_UK
        return BANDERA_BLANCO
    return BANDERA_AZUL_UK


_BANDERAS_COLOR = {"es": _color_es, "en": _color_uk}


def dibujar_bandera(codigo):
    """La chapa del idioma codigo: RGBA de BANDERA_LADO x BANDERA_LADO."""
    escala = ESCALA_DIBUJO
    lado = BANDERA_LADO * escala
    radio = lado / 2
    aro = BANDERA_ARO * escala
    color = _BANDERAS_COLOR[codigo]
    grande = Image.new("RGBA", (lado, lado), BANDERA_ARO_COLOR + (0,))
    pix = grande.load()
    for py in range(lado):
        for px in range(lado):
            dx, dy = px + 0.5 - radio, py + 0.5 - radio
            r = math.hypot(dx, dy)
            if r > radio:
                continue
            if r > radio - aro:
                pix[px, py] = BANDERA_ARO_COLOR + (255,)
                continue
            # La bandera ocupa el círculo de dentro del aro: u, v en -1..1 en él.
            dentro = radio - aro
            pix[px, py] = color(dx / dentro, dy / dentro) + (255,)
    rgba = grande.resize((BANDERA_LADO, BANDERA_LADO), Image.LANCZOS)
    # El alfa, limpio como el de los iconos: fuera los restos de 1 a 3 del filtro.
    r, g, b, a = rgba.split()
    return Image.merge("RGBA", (r, g, b, _limpiar(a)))


def generar_banderas():
    """Las chapas de IDIOMA: PNG, .c (RGB565A8), banderas.h y una hoja sobre el fondo de
    DISPOSITIVO."""
    DIR_C_BANDERAS.mkdir(parents=True, exist_ok=True)
    DIR_PNG_BANDERAS.mkdir(parents=True, exist_ok=True)
    imagenes = []
    for codigo in BANDERAS:
        variable = f"imagen_bandera_{codigo}"
        rgba = dibujar_bandera(codigo)
        ruta_png = DIR_PNG_BANDERAS / f"{variable}.png"
        rgba.save(ruta_png)
        ruta_c = convertir_a_c(variable, ruta_png, DIR_C_BANDERAS, "RGB565A8")
        imagenes.append(rgba)
        print(f"{variable:20} {BANDERA_LADO}x{BANDERA_LADO} RGB565A8"
              f"  {BANDERA_LADO * BANDERA_LADO * 3} bytes  {ruta_c.relative_to(RAIZ)}")
    lineas = _cabecera_c([
        "// banderas.h — Las banderas de la página IDIOMA (DISPOSITIVO): una chapa redonda por",
        "// idioma, en color (RGB565A8: RGB565 y alfa, con el borde suavizado), en el orden de",
        "// Idioma (app/idioma.h). Generado por herramientas/iconos/generar_iconos.py. No editar",
        "// a mano: cambiar el script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "// Llevan sus colores dentro (excepción a los colores de ui/tema): se pintan sin",
        "// image_recolor.",
    ])
    lineas += [f"#define BANDERA_LADO {BANDERA_LADO}", ""]
    lineas += [f"LV_IMAGE_DECLARE(imagen_bandera_{codigo});" for codigo in BANDERAS]
    lineas += _CIERRE_C
    (DIR_C_BANDERAS / "banderas.h").write_text("\n".join(lineas))
    _borrar_sobrantes(((DIR_C_BANDERAS, ".c"),), "*",
                      lambda r: r.stem not in {f"imagen_bandera_{c}" for c in BANDERAS})
    # La hoja: cada chapa a su tamaño, sobre el fondo de DISPOSITIVO (un morado oscuro
    # aproximado: solo para mirarla) y sobre negro.
    fondos = ((40, 24, 64), (0, 0, 0))
    celda = BANDERA_LADO + 16
    hoja = Image.new("RGB", (len(imagenes) * celda, len(fondos) * celda))
    for f, fondo in enumerate(fondos):
        hoja.paste(fondo, (0, f * celda, hoja.width, (f + 1) * celda))
        for k, img in enumerate(imagenes):
            hoja.paste(img, (k * celda + 8, f * celda + 8), img)
    hoja.save(DIR_PNG_BANDERAS / "hoja.png")
    print(f"{len(BANDERAS)} banderas; hoja en {(DIR_PNG_BANDERAS / 'hoja.png').relative_to(RAIZ)}")


# --- El centro de la mesa (paso 55) ---------------------------------------------
# En FRENTE, MESA y DOS Y DOS, un círculo en el centro con el icono de la fila (ui/centro_mesa).
# El icono: los 52 de los contadores (DIBUJOS_CONTADOR, en su orden) a CENTRO_ICONO_LADO px,
# con el trazo de siempre, en un C sin LVGL (centro_iconos.c): la placa los gira al arrancar
# (ui/iconos_centro, con ui/giro_a8) a los giros de MESA, alrededor de su centro. Su tinta,
# a r <= CENTRO_ICONO_RADIO_MAX del centro (dentro del círculo de r 32, con sitio para la
# punta). Y la punta de la pareja de un contador por rival: un triángulo con el vértice a
# CENTRO_PUNTA_VERTICE px del centro de la pantalla y la base, de CENTRO_PUNTA_ANCHO px, a
# CENTRO_PUNTA_BASE, dibujado cada CENTRO_PUNTA_PASO grados como una imagen A8 recortada a su
# tinta (lados pares), con su caja: {ancho, alto, x, y}, (x, y) el centro de la imagen
# respecto al de la pantalla. Las medidas, copiadas en ui/centro_mesa.h (static_assert).
DIR_C_CENTRO = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "centro"
DIR_PNG_CENTRO = DIR_PNG / "centro"
CENTRO_ICONO_LADO = 26
CENTRO_ICONO_RADIO_MAX = 19
CENTRO_ICONO_MARGEN = 0   # px al borde de su imagen: a 26 px el ojo (de x = 2 a 22 en la rejilla)
# toca el borde con su antialias; lo que cuenta es que la tinta quede a r <= 19
CENTRO_PUNTA_VERTICE = 29
CENTRO_PUNTA_BASE = 21
CENTRO_PUNTA_ANCHO = 10
CENTRO_PUNTA_PASO = 15
CENTRO_LIENZO = 72   # px, de lado par: el lienzo de la punta, centrado en la pantalla


def _radio_tinta_icono(gris):
    """Lo más lejos que llega la tinta del icono (alfa > DADO_TINTA_MIN), desde su centro
    geométrico, contando la esquina más lejana de cada píxel."""
    lado = gris.size[0]
    datos = gris.load()
    lejos = 0.0
    for y in range(lado):
        for x in range(lado):
            if datos[x, y] > DADO_TINTA_MIN:
                dx = max(abs(x - lado / 2), abs(x + 1 - lado / 2))
                dy = max(abs(y - lado / 2), abs(y + 1 - lado / 2))
                lejos = max(lejos, math.hypot(dx, dy))
    return lejos


def _radios_tinta_punta(recorte, dx, dy):
    """Lo más cerca y lo más lejos del centro de la pantalla que llega la tinta de una punta
    (alfa > DADO_TINTA_MIN), con la esquina más cercana y la más lejana de cada píxel."""
    ancho, alto = recorte.size
    datos = recorte.load()
    cerca, lejos = 1e9, 0.0
    for y in range(alto):
        for x in range(ancho):
            if datos[x, y] <= DADO_TINTA_MIN:
                continue
            xs = (dx - ancho / 2 + x, dx - ancho / 2 + x + 1)
            ys = (dy - alto / 2 + y, dy - alto / 2 + y + 1)
            esquinas = [math.hypot(a, b) for a in xs for b in ys]
            cerca, lejos = min(cerca, min(esquinas)), max(lejos, max(esquinas))
    return cerca, lejos


def dibujar_punta(angulo):
    """La punta hacia angulo (grados, 0 a las 3 y en el sentido de las agujas, como ui/mesa):
    el triángulo a 4x en el lienzo, reducido con LANCZOS y recortado a su tinta."""
    lado = CENTRO_LIENZO * ESCALA_DIBUJO
    grande = Image.new("L", (lado, lado), 0)
    c, s = math.cos(math.radians(angulo)), math.sin(math.radians(angulo))

    def a_px(r, t):
        # r a lo largo del ángulo, t de lado (perpendicular), en px de la pantalla.
        return (lado / 2 + (r * c - t * s) * ESCALA_DIBUJO,
                lado / 2 + (r * s + t * c) * ESCALA_DIBUJO)

    medio = CENTRO_PUNTA_ANCHO / 2
    ImageDraw.Draw(grande).polygon([a_px(CENTRO_PUNTA_VERTICE, 0),
                                    a_px(CENTRO_PUNTA_BASE, medio),
                                    a_px(CENTRO_PUNTA_BASE, -medio)], fill=255)
    gris = _limpiar(grande.resize((CENTRO_LIENZO, CENTRO_LIENZO), Image.LANCZOS))
    return recortar_a_tinta(f"punta {angulo}", gris)


def generar_centro():
    """Los iconos de 26 px y las puntas del centro de la mesa, sus tablas y una hoja."""
    DIR_C_CENTRO.mkdir(parents=True, exist_ok=True)
    DIR_PNG_CENTRO.mkdir(parents=True, exist_ok=True)
    ids = list(DIBUJOS_CONTADOR)
    iconos = []
    for id_web in ids:
        gris = dibujar(id_web, _icono_contador(id_web), CENTRO_ICONO_LADO)
        comprobar(f"centro {id_web}", gris, CENTRO_ICONO_LADO, CENTRO_ICONO_MARGEN)
        lejos = _radio_tinta_icono(gris)
        if lejos > CENTRO_ICONO_RADIO_MAX:
            sys.exit(f"centro {id_web}: la tinta llega a r = {lejos:.1f} "
                     f"(máximo {CENTRO_ICONO_RADIO_MAX})")
        guardar_png(gris, DIR_PNG_CENTRO / f"icono_{id_web}.png")
        iconos.append((id_web, gris, lejos))
    angulos = list(range(0, 360, CENTRO_PUNTA_PASO))
    puntas = []
    for a in angulos:
        recorte, (dx, dy) = dibujar_punta(a)
        variable = f"centro_punta_{a}"
        ruta_png = DIR_PNG_CENTRO / f"{variable}.png"
        guardar_png(recorte, ruta_png)
        convertir_a_c(variable, ruta_png, DIR_C_CENTRO)
        puntas.append((variable, recorte, dx, dy))
    radios = [_radios_tinta_punta(r, dx, dy) for _, r, dx, dy in puntas]
    cerca = min(c for c, _ in radios)
    lejos = max(l for _, l in radios)
    icono_lejos = max(l for _, _, l in iconos)
    if cerca <= icono_lejos + 2 or lejos > 32:
        sys.exit(f"centro: la tinta de las puntas va de r = {cerca:.2f} a {lejos:.2f}"
                 f" (tiene que quedar a 2 px o más de la de los iconos, r {icono_lejos:.2f},"
                 f" y en el círculo, r <= 32)")
    nombres = {"centro_iconos", "centro_glifos"} | {v for v, _, _, _ in puntas}
    _borrar_sobrantes(((DIR_C_CENTRO, ".c"),), "*", lambda r: r.stem not in nombres)

    def fila(valores):
        return "{" + ", ".join(str(v) for v in valores) + "}"

    lado = CENTRO_ICONO_LADO
    medidas = [
        "// centro_medidas.h — Medidas del centro de la mesa (paso 55): los iconos de los",
        "// contadores a 26 px (centro_iconos.h, sin girar) y las puntas de la pareja, ya",
        "// dibujadas cada CENTRO_PUNTA_PASO grados (centro_glifos.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el",
        "// script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "//",
        "// Sin LVGL (solo <stdint.h>): se usa en ui/ sin LVGL y en las pruebas del PC. Todo",
        "// static const, como mesa_medidas.h. Las medidas de la punta y el lado del icono, en",
        "// px; ui/centro_mesa.h las copia y lo comprueba con static_assert.",
        "",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        f"#define CENTRO_ICONO_LADO_GEN {lado}",
        f"#define CENTRO_ICONO_RADIO_MAX_GEN {CENTRO_ICONO_RADIO_MAX}   // la tinta, a r <= esto",
        f"#define CENTRO_ICONOS_N {len(ids)}",
        f"#define CENTRO_PUNTAS_N {len(angulos)}",
        f"#define CENTRO_PUNTA_PASO_GEN {CENTRO_PUNTA_PASO}   // grados: la punta k mira a k * paso",
        f"#define CENTRO_PUNTA_VERTICE_GEN {CENTRO_PUNTA_VERTICE}",
        f"#define CENTRO_PUNTA_BASE_GEN {CENTRO_PUNTA_BASE}",
        f"#define CENTRO_PUNTA_ANCHO_GEN {CENTRO_PUNTA_ANCHO}",
        "// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px",
        "// desde el centro: la de los iconos, lo más lejos (redondeado hacia arriba); la de las",
        "// puntas, lo más cerca (hacia abajo) y lo más lejos (hacia arriba).",
        f"#define CENTRO_ICONO_TINTA_LEJOS_D {math.ceil(icono_lejos * 10)}",
        f"#define CENTRO_PUNTA_TINTA_CERCA_D {math.floor(cerca * 10)}",
        f"#define CENTRO_PUNTA_TINTA_LEJOS_D {math.ceil(lejos * 10)}",
        "",
        "// El id del JSON (DefContador::icono) de cada icono de centro_iconos_a8, en el orden",
        "// del catálogo (DIBUJOS_CONTADOR del script).",
        "static const char *const centro_icono_nombre[CENTRO_ICONOS_N] = {",
    ]
    medidas += [f'    "{i}",' for i in ids]
    medidas += ["};", "",
                "// La caja de cada punta: {ancho, alto, x, y}, (x, y) el centro de su imagen respecto",
                "// al centro de la pantalla, en px (ancho y alto pares).",
                "static const int16_t centro_punta_caja[CENTRO_PUNTAS_N][4] = {"]
    medidas += [f"    {fila((r.size[0], r.size[1], dx, dy))},   // {a}°"
                for a, (_, r, dx, dy) in zip(angulos, puntas)]
    medidas += ["};", ""]
    (DIR_C_CENTRO / "centro_medidas.h").write_text("\n".join(medidas))

    cabecera = [
        "// centro_iconos.h — Los iconos de los contadores a 26 px para el centro de la mesa",
        "// (paso 55): A8 sin girar, 26 x 26 bytes cada uno, fila a fila, en el orden de",
        "// centro_icono_nombre (centro_medidas.h). La placa los gira al arrancar",
        "// (ui/iconos_centro). Sin LVGL.",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        "#pragma once",
        "",
        "#include <stdint.h>",
        '#include "centro_medidas.h"',
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        "extern const uint8_t centro_iconos_a8[CENTRO_ICONOS_N][CENTRO_ICONO_LADO_GEN * CENTRO_ICONO_LADO_GEN];",
    ] + _CIERRE_C
    (DIR_C_CENTRO / "centro_iconos.h").write_text("\n".join(cabecera))
    datos = [
        "// centro_iconos.c — Los iconos del centro de la mesa (ver centro_iconos.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "centro_iconos.h"',
        "",
        "const uint8_t centro_iconos_a8[CENTRO_ICONOS_N][CENTRO_ICONO_LADO_GEN * CENTRO_ICONO_LADO_GEN] = {",
    ]
    for id_web, gris, _ in iconos:
        b = gris.tobytes()
        datos.append(f"    {{   // {id_web}")
        for y in range(lado):
            datos.append("        " + ", ".join(f"0x{v:02x}" for v in b[y * lado:(y + 1) * lado]) + ",")
        datos.append("    },")
    datos += ["};", ""]
    (DIR_C_CENTRO / "centro_iconos.c").write_text("\n".join(datos))

    glifos_h = _cabecera_c([
        "// centro_glifos.h — Las puntas del centro de la mesa (paso 55), imágenes A8 de LVGL",
        "// ya dibujadas hacia cada ángulo (la k, hacia k * CENTRO_PUNTA_PASO_GEN grados), con sus",
        "// cajas en centro_medidas.h. Solo para las vistas (incluye <lvgl.h>).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
    ])
    glifos_h.insert(glifos_h.index("#include <lvgl.h>") + 1, '#include "centro_medidas.h"')
    glifos_h += ["extern const lv_image_dsc_t *const centro_puntas[CENTRO_PUNTAS_N];"] + _CIERRE_C
    (DIR_C_CENTRO / "centro_glifos.h").write_text("\n".join(glifos_h))
    glifos_c = [
        "// centro_glifos.c — La tabla de las puntas del centro de la mesa (ver centro_glifos.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "centro_glifos.h"',
        "",
    ]
    glifos_c += [f"LV_IMAGE_DECLARE({v});" for v, _, _, _ in puntas]
    glifos_c += ["", "const lv_image_dsc_t *const centro_puntas[CENTRO_PUNTAS_N] = {"]
    glifos_c += [f"    &{v}," for v, _, _, _ in puntas]
    glifos_c += ["};", ""]
    (DIR_C_CENTRO / "centro_glifos.c").write_text("\n".join(glifos_c))

    # La hoja: cada icono en su círculo (a 3x, para verlo), con la punta de su ángulo.
    zoom, celda = 3, 72
    columnas = 6
    filas_h = (len(iconos) + columnas - 1) // columnas
    hoja = Image.new("RGB", (columnas * celda * zoom, filas_h * celda * zoom), (40, 40, 48))
    for k, (id_web, gris, _) in enumerate(iconos):
        panel = Image.new("RGB", (celda, celda), (40, 40, 48))
        d = ImageDraw.Draw(panel)
        c = celda // 2
        d.ellipse([c - 32, c - 32, c + 32, c + 32], fill=(0, 0, 0), outline=(92, 92, 96), width=2)
        panel.paste((255, 255, 255), (c - lado // 2, c - lado // 2), gris)
        _, recorte, dx, dy = puntas[k % len(puntas)]
        w, h = recorte.size
        panel.paste((255, 176, 0), (c + dx - w // 2, c + dy - h // 2), recorte)
        hoja.paste(panel.resize((celda * zoom, celda * zoom), Image.NEAREST),
                   ((k % columnas) * celda * zoom, (k // columnas) * celda * zoom))
    hoja.save(DIR_PNG_CENTRO / "hoja.png")
    peor = max(lejos for _, _, lejos in iconos)
    print(f"centro: {len(iconos)} iconos de {lado} px ({len(iconos) * lado * lado} bytes, tinta"
          f" hasta r = {peor:.1f}), {len(puntas)} puntas"
          f" ({sum(r.size[0] * r.size[1] for _, r, _, _ in puntas)} bytes, tinta de r ="
          f" {cerca:.1f} a {lejos:.1f});"
          f" hoja en {(DIR_PNG_CENTRO / 'hoja.png').relative_to(RAIZ)}")


# --- El menú radial (paso 57) ---
# Los iconos del anillo del menú radial, a RADIAL_ICONO_LADO px, A8 sin girar, en bruto (como
# los del centro, sin LVGL): los 52 de los contadores (DIBUJOS_CONTADOR, en su orden) y, detrás,
# los de los atajos: DADO (el d20 de HERRAMIENTAS), AL AZAR (la ruleta de QUIÉN EMPIEZA) y MENÚ
# (la pausa: dos barras) y, desde el paso 59, PASAR (dos triángulos y una barra: "siguiente"),
# detrás de los demás para no mover sus índices. El menú va siempre derecho (retoque del paso
# 59): la placa los usa tal cual. Cada uno cabe en el
# disco de la marca (r 26) con su tinta a r <= RADIAL_ICONO_RADIO_MAX.
# Y el aviso de la batería crítica en el círculo del centro de la mesa: una batería vacía a
# CENTRO_ICONO_LADO px, que se alterna con el icono de la fila (radial_alerta_a8; la placa la
# gira al arrancar, ui/iconos_radial, como los del centro). El del botón de abajo, a 32 px, lo
# escribe generar_boton() (paso 69).
DIR_C_RADIAL = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "radial"
DIR_PNG_RADIAL = DIR_PNG / "radial"
RADIAL_ICONO_LADO = 40
RADIAL_ICONO_RADIO_MAX = 24
PAUSA = trazo(linea((9, 6), (9, 18)), linea((15, 6), (15, 18)))
BATERIA_VACIA = trazo(rect_redondeado(2.5, 7, 17, 10, 2), linea((21.5, 10.5), (21.5, 13.5)))
PASAR = relleno(poligono((4, 6.5), (11, 12), (4, 17.5)), poligono((11, 6.5), (18, 12), (11, 17.5))) \
    + trazo(linea((20.5, 6.5), (20.5, 17.5)))
RADIAL_ATAJOS = (("dado", ICONOS["d20"]), ("azar", ICONOS["ruleta"]), ("menu", PAUSA),
                 ("pasar", PASAR), ("scrolls", ICONOS["scroll"]))   # scrolls: paso 80


def _bytes_c(gris, lado):
    b = gris.tobytes()
    return ["        " + ", ".join(f"0x{v:02x}" for v in b[y * lado:(y + 1) * lado]) + ","
            for y in range(lado)]


def generar_radial():
    """Los iconos de 40 px del menú radial, el aviso de la batería (26 px) y sus tablas."""
    DIR_C_RADIAL.mkdir(parents=True, exist_ok=True)
    DIR_PNG_RADIAL.mkdir(parents=True, exist_ok=True)
    lado = RADIAL_ICONO_LADO
    entradas = [(i, _icono_contador(i)) for i in DIBUJOS_CONTADOR] + list(RADIAL_ATAJOS)
    iconos = []
    for nombre, partes in entradas:
        gris = dibujar(nombre, partes, lado)
        comprobar(f"radial {nombre}", gris, lado, 0)
        lejos = _radio_tinta_icono(gris)
        if lejos > RADIAL_ICONO_RADIO_MAX:
            sys.exit(f"radial {nombre}: la tinta llega a r = {lejos:.1f} "
                     f"(máximo {RADIAL_ICONO_RADIO_MAX})")
        guardar_png(gris, DIR_PNG_RADIAL / f"radial_{nombre}.png")
        iconos.append((nombre, gris, lejos))
    alerta = dibujar("alerta", BATERIA_VACIA, CENTRO_ICONO_LADO)
    comprobar("radial alerta", alerta, CENTRO_ICONO_LADO, 0)
    alerta_lejos = _radio_tinta_icono(alerta)
    if alerta_lejos > CENTRO_ICONO_RADIO_MAX:
        sys.exit(f"radial alerta: la tinta llega a r = {alerta_lejos:.1f}")
    guardar_png(alerta, DIR_PNG_RADIAL / "radial_alerta.png")
    peor = max(l for _, _, l in iconos)
    n_contador = len(DIBUJOS_CONTADOR)

    medidas = [
        "// radial_medidas.h — Medidas de los iconos del menú radial (paso 57): los de los",
        "// contadores y los de los atajos a 40 px (radial_iconos.h, sin girar) y el aviso de la",
        "// batería crítica del botón de la partida, a 26 px.",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el",
        "// script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "//",
        "// Sin LVGL (solo <stdint.h>): se usa en ui/ sin LVGL y en las pruebas del PC.",
        "",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        f"#define RADIAL_ICONO_LADO_GEN {lado}",
        f"#define RADIAL_ICONO_RADIO_MAX_GEN {RADIAL_ICONO_RADIO_MAX}   // la tinta, a r <= esto",
        f"#define RADIAL_ICONOS_N {len(iconos)}",
        f"#define RADIAL_ICONOS_CONTADOR {n_contador}   // los primeros, en el orden de centro_icono_nombre",
        f"#define RADIAL_ICONO_DADO {n_contador}",
        f"#define RADIAL_ICONO_AZAR {n_contador + 1}",
        f"#define RADIAL_ICONO_MENU {n_contador + 2}",
        f"#define RADIAL_ICONO_PASAR {n_contador + 3}   // paso 59",
        f"#define RADIAL_ICONO_SCROLLS {n_contador + 4}   // paso 80",
        f"#define RADIAL_ALERTA_LADO_GEN {CENTRO_ICONO_LADO}",
        "// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px",
        "// desde el centro del icono, redondeado hacia arriba.",
        f"#define RADIAL_ICONO_TINTA_LEJOS_D {math.ceil(peor * 10)}",
        f"#define RADIAL_ALERTA_TINTA_LEJOS_D {math.ceil(alerta_lejos * 10)}",
        "",
        "// El nombre de cada icono de radial_iconos_a8: el id del JSON (DefContador::icono) de",
        "// los de los contadores y, detrás, los atajos.",
        "static const char *const radial_icono_nombre[RADIAL_ICONOS_N] = {",
    ]
    medidas += [f'    "{n}",' for n, _, _ in iconos]
    medidas += ["};", ""]
    (DIR_C_RADIAL / "radial_medidas.h").write_text("\n".join(medidas))

    cabecera = [
        "// radial_iconos.h — Los iconos del menú radial (paso 57): A8 sin girar, fila a fila, en el",
        "// orden de radial_icono_nombre (radial_medidas.h), de 40 x 40 bytes; y el aviso de la",
        "// batería crítica, de 26 x 26. Los del menú van derechos; el aviso lo gira la placa al",
        "// arrancar (ui/iconos_radial), como los del centro de la mesa. Sin LVGL.",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        "#pragma once",
        "",
        "#include <stdint.h>",
        '#include "radial_medidas.h"',
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        "extern const uint8_t radial_iconos_a8[RADIAL_ICONOS_N][RADIAL_ICONO_LADO_GEN * RADIAL_ICONO_LADO_GEN];",
        "extern const uint8_t radial_alerta_a8[RADIAL_ALERTA_LADO_GEN * RADIAL_ALERTA_LADO_GEN];",
    ] + _CIERRE_C
    (DIR_C_RADIAL / "radial_iconos.h").write_text("\n".join(cabecera))
    datos = [
        "// radial_iconos.c — Los iconos del menú radial (ver radial_iconos.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "radial_iconos.h"',
        "",
        "const uint8_t radial_iconos_a8[RADIAL_ICONOS_N][RADIAL_ICONO_LADO_GEN * RADIAL_ICONO_LADO_GEN] = {",
    ]
    for nombre, gris, _ in iconos:
        datos.append(f"    {{   // {nombre}")
        datos += _bytes_c(gris, lado)
        datos.append("    },")
    datos += ["};", "",
              "const uint8_t radial_alerta_a8[RADIAL_ALERTA_LADO_GEN * RADIAL_ALERTA_LADO_GEN] = {"]
    datos += [l[4:] for l in _bytes_c(alerta, CENTRO_ICONO_LADO)]
    datos += ["};", ""]
    (DIR_C_RADIAL / "radial_iconos.c").write_text("\n".join(datos))
    _borrar_sobrantes(((DIR_C_RADIAL, ".c"),), "*", lambda r: r.stem != "radial_iconos")

    # La hoja: cada icono en su disco de la marca (r 26), a 3x.
    zoom, celda, columnas = 3, 60, 7
    filas_h = (len(iconos) + 1 + columnas - 1) // columnas
    hoja = Image.new("RGB", (columnas * celda * zoom, filas_h * celda * zoom), (40, 40, 48))
    for k, (nombre, gris, _) in enumerate(iconos + [("alerta", alerta, 0)]):
        panel = Image.new("RGB", (celda, celda), (40, 40, 48))
        c = celda // 2
        ImageDraw.Draw(panel).ellipse([c - 26, c - 26, c + 26, c + 26], fill=(77, 163, 255))
        w = gris.size[0]
        panel.paste((0, 0, 0), (c - w // 2, c - w // 2), gris)
        hoja.paste(panel.resize((celda * zoom, celda * zoom), Image.NEAREST),
                   ((k % columnas) * celda * zoom, (k // columnas) * celda * zoom))
    hoja.save(DIR_PNG_RADIAL / "hoja.png")
    print(f"radial: {len(iconos)} iconos de {lado} px ({len(iconos) * lado * lado} bytes, tinta"
          f" hasta r = {peor:.1f}) y el aviso de {CENTRO_ICONO_LADO} px (r = {alerta_lejos:.1f});"
          f" hoja en {(DIR_PNG_RADIAL / 'hoja.png').relative_to(RAIZ)}")


# --- El botón de abajo de UNO, LISTA y FOCO (paso 69) ---
# El botón que abre el menú radial en UNO, LISTA y FOCO (ui/vista_boton) creció en el paso 69 a
# r 25: su icono va a BOTON_ICONO_LADO px, dibujado a ese tamaño (no escalado en la placa con
# lv_image_set_scale(), que pinta peor y cuesta en cada refresco). Los 24 de los contadores
# (DIBUJOS_CONTADOR, en su orden, el de centro_icono_nombre) y el aviso de la batería crítica
# (BATERIA_VACIA), A8 sin girar y en bruto (sin LVGL, como centro_iconos.c): el botón va siempre
# derecho. La tinta, a r <= BOTON_ICONO_RADIO_MAX: dentro del círculo (r 25) menos el aro del
# turno (3 px) y 1 px de aire. El centro de la mesa sigue con los de 26 (generar_centro).
DIR_C_BOTON = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "boton"
DIR_PNG_BOTON = DIR_PNG / "boton"
BOTON_ICONO_LADO = 32
BOTON_ICONO_RADIO_MAX = 21


def generar_boton():
    """Los iconos de 32 px del botón de abajo y su aviso de la batería, y una hoja."""
    DIR_C_BOTON.mkdir(parents=True, exist_ok=True)
    DIR_PNG_BOTON.mkdir(parents=True, exist_ok=True)
    lado = BOTON_ICONO_LADO
    iconos = []
    for nombre, partes in [(i, _icono_contador(i)) for i in DIBUJOS_CONTADOR] + \
            [("alerta", BATERIA_VACIA)]:
        gris = dibujar(nombre, partes, lado)
        comprobar(f"boton {nombre}", gris, lado, 0)
        lejos = _radio_tinta_icono(gris)
        if lejos > BOTON_ICONO_RADIO_MAX:
            sys.exit(f"boton {nombre}: la tinta llega a r = {lejos:.1f} "
                     f"(máximo {BOTON_ICONO_RADIO_MAX})")
        guardar_png(gris, DIR_PNG_BOTON / f"boton_{nombre}.png")
        iconos.append((nombre, gris, lejos))
    alerta = iconos.pop()
    peor = max(l for _, _, l in iconos)

    cabecera = [
        "// boton_iconos.h — Los iconos del botón de abajo de UNO, LISTA y FOCO (paso 69): los de",
        "// los contadores a 32 px, A8 sin girar, 32 x 32 bytes cada uno, fila a fila, en el orden de",
        "// centro_icono_nombre (recursos/centro/centro_medidas.h), y el aviso de la batería",
        "// crítica, del mismo lado. El botón va siempre derecho: la placa los usa tal cual. Sin LVGL.",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el",
        "// script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        f"#define BOTON_ICONO_LADO_GEN {lado}",
        f"#define BOTON_ICONO_RADIO_MAX_GEN {BOTON_ICONO_RADIO_MAX}   // la tinta, a r <= esto",
        f"#define BOTON_ICONOS_N {len(iconos)}",
        "// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px",
        "// desde el centro del icono, redondeado hacia arriba.",
        f"#define BOTON_ICONO_TINTA_LEJOS_D {math.ceil(peor * 10)}",
        f"#define BOTON_ALERTA_TINTA_LEJOS_D {math.ceil(alerta[2] * 10)}",
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        "extern const uint8_t boton_iconos_a8[BOTON_ICONOS_N][BOTON_ICONO_LADO_GEN * BOTON_ICONO_LADO_GEN];",
        "extern const uint8_t boton_alerta_a8[BOTON_ICONO_LADO_GEN * BOTON_ICONO_LADO_GEN];",
    ] + _CIERRE_C
    (DIR_C_BOTON / "boton_iconos.h").write_text("\n".join(cabecera))
    datos = [
        "// boton_iconos.c — Los iconos del botón de abajo de UNO, LISTA y FOCO (ver boton_iconos.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "boton_iconos.h"',
        "",
        "const uint8_t boton_iconos_a8[BOTON_ICONOS_N][BOTON_ICONO_LADO_GEN * BOTON_ICONO_LADO_GEN] = {",
    ]
    for nombre, gris, _ in iconos:
        datos.append(f"    {{   // {nombre}")
        datos += _bytes_c(gris, lado)
        datos.append("    },")
    datos += ["};", "",
              "const uint8_t boton_alerta_a8[BOTON_ICONO_LADO_GEN * BOTON_ICONO_LADO_GEN] = {"]
    datos += [l[4:] for l in _bytes_c(alerta[1], lado)]
    datos += ["};", ""]
    (DIR_C_BOTON / "boton_iconos.c").write_text("\n".join(datos))
    _borrar_sobrantes(((DIR_C_BOTON, ".c"),), "*", lambda r: r.stem != "boton_iconos")

    # La hoja: cada icono en el botón (r 25, con el aro del turno de 3 px), a 3x.
    zoom, celda, columnas = 3, 60, 7
    todos = iconos + [alerta]
    filas_h = (len(todos) + columnas - 1) // columnas
    hoja = Image.new("RGB", (columnas * celda * zoom, filas_h * celda * zoom), (40, 40, 48))
    for k, (nombre, gris, _) in enumerate(todos):
        panel = Image.new("RGB", (celda, celda), (40, 40, 48))
        c = celda // 2
        ImageDraw.Draw(panel).ellipse([c - 25, c - 25, c + 25, c + 25], fill=(0, 0, 0),
                                      outline=(255, 176, 0), width=3)
        panel.paste((255, 255, 255), (c - lado // 2, c - lado // 2), gris)
        hoja.paste(panel.resize((celda * zoom, celda * zoom), Image.NEAREST),
                   ((k % columnas) * celda * zoom, (k // columnas) * celda * zoom))
    hoja.save(DIR_PNG_BOTON / "hoja.png")
    print(f"boton: {len(iconos)} iconos y el aviso de {lado} px ({len(todos) * lado * lado}"
          f" bytes, tinta hasta r = {peor:.1f}, el aviso r = {alerta[2]:.1f});"
          f" hoja en {(DIR_PNG_BOTON / 'hoja.png').relative_to(RAIZ)}")


# --- Las marcas de los jugadores (paso 70.7) ---
# Quien tiene una marca o un sí/no del juego (el monarca, la bendición) lleva su icono junto a su
# sitio: en las mesas, en el borde de su sector (ui/marcas_mesa), a MARCAS_LADO_GRANDE px, girado
# en la placa al arrancar como los del centro (ui/iconos_marcas); en UNO y LISTA, a la misma talla y
# derechos; en las tarjetas de FOCO, a MARCAS_LADO_PEQUENO. Los 24 de los contadores
# (DIBUJOS_CONTADOR, en el orden de centro_icono_nombre), dibujados a cada talla (no escalados en la
# placa), A8 en bruto y sin LVGL, como los del botón. La tinta, a r <= MARCAS_RADIO_MAX (la proporción
# de los del botón, 21 de 32): las pruebas miden cada marca como un círculo del radio al que llega
# (MARCAS_GRANDE_TINTA_LEJOS_D), que no cambia al girarla.
DIR_C_MARCAS = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "marcas"
DIR_PNG_MARCAS = DIR_PNG / "marcas"
MARCAS_LADO_GRANDE = 20
MARCAS_LADO_PEQUENO = 14
MARCAS_RADIO_MAX = {MARCAS_LADO_GRANDE: 13, MARCAS_LADO_PEQUENO: 9.5}


def generar_marcas():
    """Los iconos de las marcas a 20 y a 14 px, y una hoja."""
    DIR_C_MARCAS.mkdir(parents=True, exist_ok=True)
    DIR_PNG_MARCAS.mkdir(parents=True, exist_ok=True)
    tallas = []
    for lado in (MARCAS_LADO_GRANDE, MARCAS_LADO_PEQUENO):
        iconos = []
        for nombre in DIBUJOS_CONTADOR:
            gris = dibujar(nombre, _icono_contador(nombre), lado)
            comprobar(f"marca {nombre} {lado}", gris, lado, 0)
            lejos = _radio_tinta_icono(gris)
            if lejos > MARCAS_RADIO_MAX[lado]:
                sys.exit(f"marca {nombre} a {lado}: la tinta llega a r = {lejos:.1f}"
                         f" (máximo {MARCAS_RADIO_MAX[lado]})")
            guardar_png(gris, DIR_PNG_MARCAS / f"marca_{lado}_{nombre}.png")
            iconos.append((nombre, gris, lejos))
        tallas.append((lado, iconos))
    (g, grandes), (p, pequenos) = tallas
    peor_g = max(l for _, _, l in grandes)
    peor_p = max(l for _, _, l in pequenos)
    cabecera = [
        "// marcas_iconos.h — Los iconos de las marcas de los jugadores (paso 70.7): los de los",
        "// contadores a 20 px (las mesas, UNO y LISTA) y a 14 px (las tarjetas de FOCO), A8 sin girar,",
        "// fila a fila, en el orden de centro_icono_nombre (recursos/centro/centro_medidas.h). Las mesas",
        "// los giran en la placa (ui/iconos_marcas). Sin LVGL.",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano: cambiar el",
        "// script y volver a ejecutarlo (ver herramientas/iconos/README.md).",
        "",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "",
        f"#define MARCAS_LADO_GRANDE_GEN {g}",
        f"#define MARCAS_LADO_PEQUENO_GEN {p}",
        f"#define MARCAS_ICONOS_N {len(grandes)}",
        "// Hasta dónde llega la tinta (alfa > 3, con la esquina de cada píxel), en décimas de px",
        "// desde el centro del icono, redondeado hacia arriba.",
        f"#define MARCAS_GRANDE_TINTA_LEJOS_D {math.ceil(peor_g * 10)}",
        f"#define MARCAS_PEQUENO_TINTA_LEJOS_D {math.ceil(peor_p * 10)}",
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        "extern const uint8_t marcas_grandes_a8[MARCAS_ICONOS_N][MARCAS_LADO_GRANDE_GEN * MARCAS_LADO_GRANDE_GEN];",
        "extern const uint8_t marcas_pequenas_a8[MARCAS_ICONOS_N][MARCAS_LADO_PEQUENO_GEN * MARCAS_LADO_PEQUENO_GEN];",
    ] + _CIERRE_C
    (DIR_C_MARCAS / "marcas_iconos.h").write_text("\n".join(cabecera))
    datos = [
        "// marcas_iconos.c — Los iconos de las marcas de los jugadores (ver marcas_iconos.h).",
        "// Generado por herramientas/iconos/generar_iconos.py. No editar a mano.",
        "",
        '#include "marcas_iconos.h"',
        "",
    ]
    for variable, lado_v, iconos, macro in (
            ("marcas_grandes_a8", g, grandes, "MARCAS_LADO_GRANDE_GEN"),
            ("marcas_pequenas_a8", p, pequenos, "MARCAS_LADO_PEQUENO_GEN")):
        datos.append(f"const uint8_t {variable}[MARCAS_ICONOS_N][{macro} * {macro}] = {{")
        for nombre, gris, _ in iconos:
            datos.append(f"    {{   // {nombre}")
            datos += _bytes_c(gris, lado_v)
            datos.append("    },")
        datos += ["};", ""]
    (DIR_C_MARCAS / "marcas_iconos.c").write_text("\n".join(datos))
    _borrar_sobrantes(((DIR_C_MARCAS, ".c"),), "*", lambda r: r.stem != "marcas_iconos")

    # La hoja: cada icono a 20 y a 14, a 4x, sobre el gris de la mesa.
    zoom, celda, columnas = 4, 26, 12
    hoja = Image.new("RGB", (columnas * celda * zoom, 2 * ((len(grandes) + columnas - 1) // columnas) * celda * zoom),
                     (40, 40, 48))
    for fila, iconos in enumerate((grandes, pequenos)):
        for k, (nombre, gris, _) in enumerate(iconos):
            panel = Image.new("RGB", (celda, celda), (40, 40, 48))
            lado_v = gris.size[0]
            panel.paste((255, 255, 255), ((celda - lado_v) // 2, (celda - lado_v) // 2), gris)
            y = (fila * ((len(iconos) + columnas - 1) // columnas) + k // columnas) * celda * zoom
            hoja.paste(panel.resize((celda * zoom, celda * zoom), Image.NEAREST),
                       ((k % columnas) * celda * zoom, y))
    hoja.save(DIR_PNG_MARCAS / "hoja.png")
    print(f"marcas: {len(grandes)} iconos a {g} px (tinta hasta r = {peor_g:.1f}) y a {p} px"
          f" (r = {peor_p:.1f}); hoja en {(DIR_PNG_MARCAS / 'hoja.png').relative_to(RAIZ)}")


def main():
    if not CONVERSOR.is_file():
        sys.exit(f"No se encuentra el conversor de LVGL: {CONVERSOR}")
    DIR_PNG.mkdir(parents=True, exist_ok=True)
    DIR_C.mkdir(parents=True, exist_ok=True)
    DIR_C_MONEDA.mkdir(parents=True, exist_ok=True)
    DIR_C_DADOS.mkdir(parents=True, exist_ok=True)
    DIR_PNG_DADOS.mkdir(parents=True, exist_ok=True)

    imagenes = []
    for nombre, partes in ICONOS.items():
        gris = dibujar(nombre, partes)
        margen = comprobar(nombre, gris)
        ruta_png = DIR_PNG / f"{nombre}.png"
        guardar_png(gris, ruta_png)
        ruta_c = convertir_a_c(f"icono_{nombre}", ruta_png, DIR_C)
        imagenes.append((nombre, gris))
        print(f"{nombre:13} margen {margen:2} px  {ruta_c.relative_to(RAIZ)}")

    escribir_cabecera(ICONOS.keys())
    # Los de un icono que ya no está (paso 60.1: el de la página que pasó a icono_info.c).
    _borrar_sobrantes(((DIR_C, ".c"),), "icono_*",
                      lambda r: r.stem.removeprefix("icono_") not in ICONOS)
    hoja_contacto(imagenes, DIR_PNG / "hoja.png")
    print(f"{len(ICONOS)} iconos; hoja de contacto en {(DIR_PNG / 'hoja.png').relative_to(RAIZ)}")

    for lado, partes in MONEDAS.items():
        variable = f"imagen_moneda_{lado}"
        gris = dibujar(variable, partes, MONEDA_TAMANO, MONEDA_REJILLA)
        margen = comprobar(variable, gris, MONEDA_TAMANO)
        ruta_png = DIR_PNG / f"{variable}.png"
        guardar_png(gris, ruta_png)
        ruta_c = convertir_a_c(variable, ruta_png, DIR_C_MONEDA)
        print(f"{variable:20} margen {margen:2} px  {ruta_c.relative_to(RAIZ)}")
        for n, angulo in enumerate(MONEDA_NIVELES, start=1):
            nivel = dibujar_moneda_nivel(partes, angulo)
            ruta_png = DIR_PNG / f"{variable}_{n}.png"
            guardar_png(nivel, ruta_png)
            ruta_c = convertir_a_c(f"{variable}_{n}", ruta_png, DIR_C_MONEDA)
            ancho, alto = nivel.size
            print(f"{variable}_{n:<18} {angulo:2}° {ancho:3}x{alto}  {ruta_c.relative_to(RAIZ)}")
    escribir_moneda(MONEDAS.keys())
    print(f"{len(MONEDAS)} caras de la moneda, con {len(MONEDA_NIVELES)} niveles cada una")

    tablas, filas, total = [], [], 0
    for nombre, (contorno, marcas, periodo, paso) in DADOS.items():
        fotos, pngs, libre, lejos = [], [], 1e9, 0.0
        for n in range(periodo // paso):
            variable = f"dado_{nombre}_{n:02}"
            gris = dibujar_dado(contorno, marcas, n * paso)
            cerca, lejos_n = radios_tinta(gris)
            libre, lejos = min(libre, cerca), max(lejos, lejos_n)
            recorte, (dx, dy) = recortar_dado(variable, gris)
            ruta_png = DIR_PNG_DADOS / f"{variable}.png"
            guardar_png(recorte, ruta_png)
            convertir_a_c(variable, ruta_png, DIR_C_DADOS)
            fotos.append((variable, dx, dy))
            pngs.append((recorte, dx, dy))
            total += recorte.size[0] * recorte.size[1]
        _borrar_fotogramas_sobrantes(nombre, len(fotos))
        if lejos > DADO_RADIO_MAX:
            sys.exit(f"{nombre}: la tinta llega a r = {lejos:.1f} (máximo {DADO_RADIO_MAX})")
        tablas.append((nombre, fotos, math.floor(libre)))
        filas.append((nombre, pngs))
        print(f"{nombre:4} {len(fotos):2} fotogramas de {paso}°  disco libre r = {libre:.1f}"
              f"  tinta hasta r = {lejos:.1f}")
    escribir_dados(tablas)
    hoja_dados(filas, DIR_PNG_DADOS / "hoja.png")
    print(f"{sum(len(f) for _, f, _ in tablas)} fotogramas de dados, {total} bytes de imagen;"
          f" hoja en {(DIR_PNG_DADOS / 'hoja.png').relative_to(RAIZ)}")

    generar_mesa()
    generar_centro()
    generar_radial()
    generar_boton()
    generar_marcas()   # paso 70.7
    generar_banderas()


if __name__ == "__main__":
    main()
