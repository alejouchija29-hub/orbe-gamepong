# Icon and image generator

`generar_iconos.py` draws everything the firmware shows as an image and converts it to LVGL
format: menu and counter icons, the two faces of the coin (with pre-narrowed frames), the dice
frames, the pre-rotated texts of the table view (MESA) in every language, the table center, the
radial menu and bottom button icons, and the language flags. The icons, coin, dice and flag
drawings are original designs.

## Regenerate

From the repository root. You need Python 3 with Pillow, pypng and lz4; Pillow must have **raqm**
(`python3 -c "from PIL import features; print(features.check('raqm'))"` must print `True`; the script
stops otherwise: the table text needs kerning). It also needs LVGL 9.6.0 in
`~/Arduino/libraries/lvgl` (the one in arduino-cli's profile lives in an internal folder and does not
work). Tested with Python 3.12, Pillow 10.2, libraqm 0.10.1 and LVGL 9.6.0.

```bash
arduino-cli lib install "lvgl@9.6.0"          # once, to have ~/Arduino/libraries/lvgl
python3 herramientas/iconos/generar_iconos.py
```

Never edit the generated `.c` and `.h` by hand: change the script and run it again. With the same
designs the output is byte-identical, so `git status --porcelain firmware/orbe/src/recursos` must be
empty. Use Pillow 10.2 (Linux): with other versions a few pixels in `src/recursos/centro` change and
should not be committed. The script deletes generated files it no longer produces.

## What it writes

In `firmware/orbe/src/recursos/`:

| Folder | Content |
|---|---|
| `iconos/` | `icono_<name>.c`, every menu and counter icon (A8, 96x96) and `iconos.h` |
| `moneda/` | the coin faces (A8, 140x140), their 5 narrowed levels, `moneda.c`, `moneda.h` (`MONEDA_LADO`) |
| `dados/` | every frame of every die (`d4` to `d20`), cropped to its ink, with `dados.c` and `dados.h` (frame count and free disk) |
| `mesa/` | digits and "Jn" for the table view, already rotated, and the capsule digits; `mesa_glifos.*` (with LVGL) and `mesa_medidas.h` (measures, without LVGL). Counter labels are not generated: the board builds them at boot |
| `centro/` | the 52 counter icons at 26 px (no LVGL) and the pointers, one every 15 degrees |
| `radial/` | the counter icons and the shortcut icons at 40 px, no LVGL |
| `boton/` | the counter icons and the critical battery warning at 32 px, no LVGL |
| `banderas/` | the language flags (RGB565A8, 88x88, round badge) and `banderas.h` |

For review it also writes PNGs and contact sheets to `build/iconos/` (not versioned).

## How it works

1. Each icon is defined on a 24x24 grid like an SVG `viewBox`, with SVG paths (M, L, H, V, C, S, A, Z)
   and shortcuts for lines, polygons, circles and rounded rectangles. A small parser turns curves
   into polylines.
2. It is drawn at 4x in grayscale and reduced to 96 px with LANCZOS (smooth edges); it checks the
   size, that there is ink and at least 2 px of margin.
3. It is saved as a white PNG with the ink in the alpha channel and converted with LVGL's own
   `scripts/LVGLImage.py` (`--cf A8`; flags use `RGB565A8`). A generated-file notice is added on top.

Images are A8 (alpha only) so one icon serves any color, and `const` so they stay in flash.

## Where to change things

- Counter icons (the catalog the web editor shares): `DIBUJOS_CONTADOR` (id to SVG path, only strings)
  and `ICONOS_CONTADOR`. Then the `IconoMenu` and the case in `s_dibujo()` of `src/ui/vista_pagina.cpp`,
  and the row in `S_ICONOS` of `src/ui/aspecto_contador.cpp`.
- Table text: `MESA_TALLAS` (sizes), `MESA_GIROS` (rotations), `MESA_IDIOMAS` (the "Jn" prefix per
  language, copied from `ui/textos` and checked by `prueba_pose_mesa`), `MESA_DOS_*` (square table).
- Coin: `MONEDAS`, `MONEDA_NIVELES`. Dice: `DADOS`. Radial shortcuts: `RADIAL_ATAJOS` (ink within
  radius 24). Flags: `BANDERAS`.
- After changing a die, copy the free disk the script prints to `POSE_DADO_RADIO_LIBRE`.
- Color images (flags) are the only exception to "colors only in `ui/tema`".
