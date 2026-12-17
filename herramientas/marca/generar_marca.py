#!/usr/bin/env python3
"""Genera los recursos gráficos de Game Pong para Orbe (LVGL 9.6) y el Web Flasher.

Lee el logotipo original, elimina únicamente el fondo blanco exterior mediante
flood-fill desde los bordes (preservando todos los blancos interiores del escudo,
las letras, la pelota y los iconos), suaviza el contorno sin halo blanco sobre
fondos oscuros y genera:
  - web_flasher/logo-gamepong.png (360x360 RGBA transparente)
  - firmware/orbe/src/recursos/marca/imagen_marca_splash.c (216x216 RGB565A8)
  - firmware/orbe/src/recursos/marca/imagen_marca_icono.c  (96x96 RGB565A8)
  - firmware/orbe/src/recursos/marca/imagen_marca_menu.c   (32x32 RGB565A8)
  - firmware/orbe/src/recursos/marca/imagen_marca_agua.c   (168x168 A8)
  - firmware/orbe/src/recursos/marca/marca.h
"""

from collections import deque
from pathlib import Path
import argparse
from PIL import Image, ImageDraw, ImageFilter

RAIZ = Path(__file__).resolve().parents[2]
ORIGEN_DEFECTO = (
    "/home/antigravity/upload/f2ee3413-3428-4262-888e-fd56a1311d19/"
    "Imagen_de_ChatGPT_17_dic_2026,_01_47_55_a.m.jpg"
)
DIR_MARCA_C = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "marca"
PNG_WEB = RAIZ / "web_flasher" / "logo-gamepong.png"


def quitar_fondo_blanco(im: Image.Image) -> Image.Image:
    """Elimina solo el fondo blanco conectado con los 4 bordes de la imagen."""
    rgb = im.convert("RGB")
    w, h = rgb.size
    px = rgb.tobytes()

    def es_fondo(idx: int) -> bool:
        p = idx * 3
        r, g, b = px[p], px[p + 1], px[p + 2]
        mn = min(r, g, b)
        mx = max(r, g, b)
        return mn >= 236 and (mx - mn) <= 22

    bg = bytearray(w * h)
    q = deque()

    # Sembrar desde los 4 bordes
    for x in range(w):
        for y in (0, h - 1):
            idx = y * w + x
            if not bg[idx] and es_fondo(idx):
                bg[idx] = 1
                q.append((x, y))
    for y in range(1, h - 1):
        for x in (0, w - 1):
            idx = y * w + x
            if not bg[idx] and es_fondo(idx):
                bg[idx] = 1
                q.append((x, y))

    while q:
        x, y = q.popleft()
        if x > 0:
            ni = y * w + (x - 1)
            if not bg[ni] and es_fondo(ni):
                bg[ni] = 1
                q.append((x - 1, y))
        if x + 1 < w:
            ni = y * w + (x + 1)
            if not bg[ni] and es_fondo(ni):
                bg[ni] = 1
                q.append((x + 1, y))
        if y > 0:
            ni = (y - 1) * w + x
            if not bg[ni] and es_fondo(ni):
                bg[ni] = 1
                q.append((x, y - 1))
        if y + 1 < h:
            ni = (y + 1) * w + x
            if not bg[ni] and es_fondo(ni):
                bg[ni] = 1
                q.append((x, y + 1))

    # Máscara dura inicial: 255 = logo, 0 = fondo exterior
    # Descartar motas sueltas minúsculas (< 200 px) desconectadas del escudo principal
    fg_visitado = bytearray(w * h)
    componentes = []
    for start in range(w * h):
        if bg[start] or fg_visitado[start]:
            continue
        comp = []
        cq = deque([start])
        fg_visitado[start] = 1
        while cq:
            idx = cq.popleft()
            comp.append(idx)
            cx, cy = idx % w, idx // w
            for nx, ny in ((cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)):
                if 0 <= nx < w and 0 <= ny < h:
                    ni = ny * w + nx
                    if not bg[ni] and not fg_visitado[ni]:
                        fg_visitado[ni] = 1
                        cq.append(ni)
        componentes.append(comp)
    for comp in componentes:
        if len(comp) < 200:
            for idx in comp:
                bg[idx] = 1

    mascara_bytes = bytes(0 if bg[i] else 255 for i in range(w * h))
    mascara = Image.frombytes("L", (w, h), mascara_bytes)

    # Suavizar 1-2 px solo en el borde hacia el interior para evitar halo blanco
    # Erosión ligera (MinFilter(3)) + blur leve, conservando el interior 100% opaco.
    erosion = mascara.filter(ImageFilter.MinFilter(3))
    suave = erosion.filter(ImageFilter.GaussianBlur(radius=1.1))
    s_bytes = suave.tobytes()

    out = bytearray(w * h * 4)
    for i in range(w * h):
        p3 = i * 3
        p4 = i * 4
        r, g, b = px[p3], px[p3 + 1], px[p3 + 2]
        if bg[i]:
            out[p4] = 0
            out[p4 + 1] = 0
            out[p4 + 2] = 0
            out[p4 + 3] = 0
            continue
        a = s_bytes[i]
        # En píxeles semitransparentes del borde, descontaminar blanco de fondo
        if 0 < a < 245:
            # Descontaminar mezcla sobre blanco: C_orig = (C - (1 - a)*255) / a
            af = a / 255.0
            r = max(0, min(255, int((r - (1.0 - af) * 255.0) / max(af, 0.2))))
            g = max(0, min(255, int((g - (1.0 - af) * 255.0) / max(af, 0.2))))
            b = max(0, min(255, int((b - (1.0 - af) * 255.0) / max(af, 0.2))))
        out[p4] = r
        out[p4 + 1] = g
        out[p4 + 2] = b
        out[p4 + 3] = 255 if a >= 250 else (0 if a <= 4 else a)

    rgba = Image.frombytes("RGBA", (w, h), bytes(out))
    bbox = rgba.getbbox()
    if not bbox:
        raise RuntimeError("No quedó ningún píxel opaco tras quitar el fondo.")
    recortada = rgba.crop(bbox)
    cw, ch = recortada.size
    lado = max(cw, ch)
    margen = int(round(lado * 0.04))
    lienzo_lado = lado + 2 * margen
    lienzo = Image.new("RGBA", (lienzo_lado, lienzo_lado), (0, 0, 0, 0))
    lienzo.paste(recortada, ((lienzo_lado - cw) // 2, (lienzo_lado - ch) // 2), recortada)
    return lienzo


def redimensionar_rgba(im: Image.Image, lado: int) -> Image.Image:
    """Redimensiona usando alfa premultiplicado para evitar halos en los bordes."""
    w, h = im.size
    raw = im.tobytes()
    prem = bytearray(w * h * 4)
    for i in range(w * h):
        p = i * 4
        a = raw[p + 3]
        prem[p] = (raw[p] * a + 127) // 255
        prem[p + 1] = (raw[p + 1] * a + 127) // 255
        prem[p + 2] = (raw[p + 2] * a + 127) // 255
        prem[p + 3] = a
    im_prem = Image.frombytes("RGBA", (w, h), bytes(prem)).resize((lado, lado), Image.LANCZOS)
    p_res = im_prem.tobytes()
    out = bytearray(lado * lado * 4)
    for i in range(lado * lado):
        p = i * 4
        a = p_res[p + 3]
        if a <= 3:
            out[p] = out[p + 1] = out[p + 2] = out[p + 3] = 0
        else:
            out[p] = min(255, (p_res[p] * 255 + a // 2) // a)
            out[p + 1] = min(255, (p_res[p + 1] * 255 + a // 2) // a)
            out[p + 2] = min(255, (p_res[p + 2] * 255 + a // 2) // a)
            out[p + 3] = 255 if a >= 252 else a
    return Image.frombytes("RGBA", (lado, lado), bytes(out))


def _formatear_bytes_c(datos: bytes, bytes_por_fila: int) -> str:
    lineas = []
    for i in range(0, len(datos), bytes_por_fila):
        trozo = datos[i : i + bytes_por_fila]
        lineas.append("    " + ",".join(f"0x{b:02x}" for b in trozo) + ",")
    return "\n".join(lineas)


def escribir_c_rgb565a8(nombre: str, im: Image.Image, destino: Path) -> None:
    w, h = im.size
    raw = im.tobytes()
    rgb565 = bytearray(w * h * 2)
    alpha = bytearray(w * h)
    for i in range(w * h):
        p = i * 4
        r, g, b, a = raw[p], raw[p + 1], raw[p + 2], raw[p + 3]
        # LVGL 9.6 RGB565A8 usa RGB565 little-endian seguido del plano A8.
        val = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        rgb565[i * 2] = val & 0xFF
        rgb565[i * 2 + 1] = (val >> 8) & 0xFF
        alpha[i] = a

    attr = f"LV_ATTRIBUTE_{nombre.upper()}"
    cuerpo = _formatear_bytes_c(bytes(rgb565), w * 2) + "\n\n" + _formatear_bytes_c(bytes(alpha), w)
    texto = f"""// Generado por herramientas/marca/generar_marca.py (RGB565A8 para LVGL 9.6).
// No editar a mano: cambiar el script y volver a ejecutarlo.

#ifdef __has_include
    #if __has_include("lvgl.h")
        #if !defined(LV_LVGL_H_INCLUDE_SIMPLE) && !defined(LV_LVGL_H_INCLUDE_SYSTEM) && !defined(LV_BUILD_TEST)
            #define LV_LVGL_H_INCLUDE_SIMPLE
        #endif
    #endif
#endif

#if defined(LV_LVGL_H_INCLUDE_SIMPLE)
#include "lvgl.h"
#elif defined(LV_LVGL_H_INCLUDE_SYSTEM)
#include <lvgl.h>
#elif defined(LV_BUILD_TEST)
#include "../lvgl.h"
#else
#include "lvgl/lvgl.h"
#endif

#ifndef LV_ATTRIBUTE_MEM_ALIGN
#define LV_ATTRIBUTE_MEM_ALIGN
#endif

#ifndef {attr}
#define {attr}
#endif

static const
LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST {attr}
uint8_t {nombre}_map[] = {{

{cuerpo}

}};

const lv_image_dsc_t {nombre} = {{
  .header = {{
    .magic = LV_IMAGE_HEADER_MAGIC,
    .cf = LV_COLOR_FORMAT_RGB565A8,
    .flags = 0,
    .w = {w},
    .h = {h},
    .stride = {w * 2},
    .reserved_2 = 0,
  }},
  .data_size = sizeof({nombre}_map),
  .data = {nombre}_map,
  .reserved = NULL,
}};
"""
    destino.write_text(texto, encoding="utf-8")


def escribir_c_a8_marca_agua(nombre: str, im: Image.Image, destino: Path, max_opa: int = 30) -> None:
    """Genera una máscara A8 monocroma suave (luminancia * alfa <= max_opa)."""
    w, h = im.size
    raw = im.tobytes()
    alpha = bytearray(w * h)
    for i in range(w * h):
        p = i * 4
        r, g, b, a = raw[p], raw[p + 1], raw[p + 2], raw[p + 3]
        if a == 0:
            alpha[i] = 0
            continue
        lum = (299 * r + 587 * g + 114 * b) / 1000.0
        # Realzar contraste mínimo de la silueta para que se distinga con opacidad tenue
        peso = 0.25 + 0.75 * (lum / 255.0)
        val = int(round((a / 255.0) * peso * max_opa))
        alpha[i] = max(0, min(max_opa, val))

    attr = f"LV_ATTRIBUTE_{nombre.upper()}"
    cuerpo = _formatear_bytes_c(bytes(alpha), w)
    texto = f"""// Generado por herramientas/marca/generar_marca.py (A8 para LVGL 9.6).
// No editar a mano: cambiar el script y volver a ejecutarlo.

#ifdef __has_include
    #if __has_include("lvgl.h")
        #if !defined(LV_LVGL_H_INCLUDE_SIMPLE) && !defined(LV_LVGL_H_INCLUDE_SYSTEM) && !defined(LV_BUILD_TEST)
            #define LV_LVGL_H_INCLUDE_SIMPLE
        #endif
    #endif
#endif

#if defined(LV_LVGL_H_INCLUDE_SIMPLE)
#include "lvgl.h"
#elif defined(LV_LVGL_H_INCLUDE_SYSTEM)
#include <lvgl.h>
#elif defined(LV_BUILD_TEST)
#include "../lvgl.h"
#else
#include "lvgl/lvgl.h"
#endif

#ifndef LV_ATTRIBUTE_MEM_ALIGN
#define LV_ATTRIBUTE_MEM_ALIGN
#endif

#ifndef {attr}
#define {attr}
#endif

static const
LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST {attr}
uint8_t {nombre}_map[] = {{

{cuerpo}

}};

const lv_image_dsc_t {nombre} = {{
  .header = {{
    .magic = LV_IMAGE_HEADER_MAGIC,
    .cf = LV_COLOR_FORMAT_A8,
    .flags = 0,
    .w = {w},
    .h = {h},
    .stride = {w},
    .reserved_2 = 0,
  }},
  .data_size = sizeof({nombre}_map),
  .data = {nombre}_map,
  .reserved = NULL,
}};
"""
    destino.write_text(texto, encoding="utf-8")


def escribir_cabecera(destino: Path) -> None:
    destino.write_text(
        """// marca.h — Logotipo de Game Pong en las distintas vistas de Orbe.
// Generado por herramientas/marca/generar_marca.py. No editar a mano.

#pragma once

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MARCA_SPLASH_LADO 216
#define MARCA_ICONO_LADO  96
#define MARCA_MENU_LADO   32
#define MARCA_AGUA_LADO   168

LV_IMAGE_DECLARE(imagen_marca_splash);
LV_IMAGE_DECLARE(imagen_marca_icono);
LV_IMAGE_DECLARE(imagen_marca_menu);
LV_IMAGE_DECLARE(imagen_marca_agua);

#ifdef __cplusplus
}
#endif
""",
        encoding="utf-8",
    )


def generar_vista_previa(
    im_splash: Image.Image,
    im_icono: Image.Image,
    im_menu: Image.Image,
    im_agua_src: Image.Image,
    ruta_preview: Path,
) -> None:
    """Genera una maqueta 2x2 de las 4 ubicaciones en la pantalla circular de 360x360."""
    W = 360
    pad = 24
    lienzo = Image.new("RGB", (W * 2 + pad * 3, W * 2 + pad * 3), (18, 18, 22))

    def esfera(bg: tuple[int, int, int], ring: tuple[int, int, int], arco_abierto: bool = True) -> Image.Image:
        panel = Image.new("RGBA", (W, W), (0, 0, 0, 0))
        d = ImageDraw.Draw(panel)
        d.ellipse((0, 0, W - 1, W - 1), fill=bg + (255,))
        bbox = (6, 6, W - 7, W - 7)
        if arco_abierto:
            d.arc(bbox, start=120, end=60, fill=ring + (255,), width=6)
        else:
            d.ellipse(bbox, outline=ring + (255,), width=6)
        return panel

    # 1) Splash de arranque
    p1 = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    d1 = ImageDraw.Draw(p1)
    d1.ellipse((0, 0, W - 1, W - 1), fill=(0, 0, 0, 255))
    p1.paste(im_splash, ((W - 216) // 2, (W - 216) // 2 - 6), im_splash)
    d1.text((W // 2, 180 + 128), "ORBE", fill=(255, 255, 255, 184), anchor="mm")

    # 2) Menú principal con insignia arriba
    p2 = esfera((42, 32, 11), (245, 196, 81), arco_abierto=True)
    d2 = ImageDraw.Draw(p2)
    p2.paste(im_menu, ((W - 32) // 2, 16), im_menu)
    d2.ellipse((W // 2 - 36, 60, W // 2 + 36, 132), outline=(245, 196, 81, 255), width=5)
    d2.text((W // 2, 190), "NUEVA PARTIDA", fill=(255, 255, 255, 255), anchor="mm")
    d2.text((W // 2, 232), "MAGIC", fill=(255, 255, 255, 184), anchor="mm")
    d2.text((W // 2, 259), "COMMANDER", fill=(255, 255, 255, 184), anchor="mm")

    # 3) DISPOSITIVO > VERSIÓN ("Acerca de")
    p3 = esfera((30, 20, 48), (180, 140, 255), arco_abierto=True)
    d3 = ImageDraw.Draw(p3)
    p3.paste(im_icono, ((W - 96) // 2, 64 - 16), im_icono)
    d3.text((W // 2, 190), "VERSION", fill=(255, 255, 255, 255), anchor="mm")
    d3.text((W // 2, 228), "ORBE 0.85.0", fill=(255, 255, 255, 184), anchor="mm")
    d3.text((W // 2, 254), "MAGIC V7", fill=(255, 255, 255, 184), anchor="mm")

    # 4) HERRAMIENTAS > D20 con marca de agua tenue
    p4 = esfera((42, 15, 12), (255, 107, 87), arco_abierto=False)
    d4 = ImageDraw.Draw(p4)
    # Simular A8 tintada de blanco con opacidad max ~30/255
    wm_raw = im_agua_src.tobytes()
    wm_rgba = bytearray(168 * 168 * 4)
    for i in range(168 * 168):
        p = i * 4
        r, g, b, a = wm_raw[p], wm_raw[p + 1], wm_raw[p + 2], wm_raw[p + 3]
        if a > 0:
            lum = (299 * r + 587 * g + 114 * b) / 1000.0
            peso = 0.25 + 0.75 * (lum / 255.0)
            oa = min(30, int(round((a / 255.0) * peso * 30)))
            wm_rgba[p] = 255
            wm_rgba[p + 1] = 255
            wm_rgba[p + 2] = 255
            wm_rgba[p + 3] = oa
    im_wm = Image.frombytes("RGBA", (168, 168), bytes(wm_rgba))
    p4.paste(im_wm, ((W - 168) // 2, (W - 168) // 2 - 6), im_wm)
    d4.regular_polygon((W // 2, W // 2 - 6, 78), 6, outline=(255, 107, 87, 255), width=4)
    d4.text((W // 2, 64), "D20", fill=(255, 255, 255, 255), anchor="mm")
    d4.text((W // 2, W // 2 - 6), "20", fill=(255, 107, 87, 255), anchor="mm")
    d4.text((W // 2, W // 2 + 106), "TOCA PARA TIRAR", fill=(255, 255, 255, 184), anchor="mm")

    posiciones = [(pad, pad), (pad * 2 + W, pad), (pad, pad * 2 + W), (pad * 2 + W, pad * 2 + W)]
    for pos, panel in zip(posiciones, (p1, p2, p3, p4)):
        lienzo.paste(panel, pos, panel)
    ruta_preview.parent.mkdir(parents=True, exist_ok=True)
    lienzo.save(ruta_preview)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--origen", default=ORIGEN_DEFECTO)
    parser.add_argument("--preview", default="")
    args = parser.parse_args()

    origen = Image.open(args.origen)
    limpio = quitar_fondo_blanco(origen)

    PNG_WEB.parent.mkdir(parents=True, exist_ok=True)
    im_web = redimensionar_rgba(limpio, 360)
    im_web.save(PNG_WEB)

    DIR_MARCA_C.mkdir(parents=True, exist_ok=True)
    im_splash = redimensionar_rgba(limpio, 216)
    im_icono = redimensionar_rgba(limpio, 96)
    im_menu = redimensionar_rgba(limpio, 32)
    im_agua = redimensionar_rgba(limpio, 168)

    escribir_c_rgb565a8("imagen_marca_splash", im_splash, DIR_MARCA_C / "imagen_marca_splash.c")
    escribir_c_rgb565a8("imagen_marca_icono", im_icono, DIR_MARCA_C / "imagen_marca_icono.c")
    escribir_c_rgb565a8("imagen_marca_menu", im_menu, DIR_MARCA_C / "imagen_marca_menu.c")
    escribir_c_a8_marca_agua("imagen_marca_agua", im_agua, DIR_MARCA_C / "imagen_marca_agua.c")
    escribir_cabecera(DIR_MARCA_C / "marca.h")

    if args.preview:
        generar_vista_previa(im_splash, im_icono, im_menu, im_agua, Path(args.preview))
    print("OK:", PNG_WEB.relative_to(RAIZ), "y", DIR_MARCA_C.relative_to(RAIZ))


if __name__ == "__main__":
    main()
