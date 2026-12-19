#!/usr/bin/env python3
"""generar_estuche_stl.py — Genera STLs cerrados (2-manifold) de la cápsula a rosca
para transportar el dial Guition JC3636K718C-I-Y1(RD) / Waveshare Knob 1.8".

Calibrado para Bambu Lab A1 con PLA (boquilla 0.4 mm, sin soportes):
  - web_flasher/stl/orbe_capsula_base.stl
  - web_flasher/stl/orbe_capsula_tapa_lisa.stl
  - web_flasher/stl/orbe_capsula_tapa_magic.stl
  - web_flasher/stl/orbe-capsula-3d-bambulab-a1.zip
"""

import argparse
import math
import os
import struct
import sys
import zipfile
from collections import Counter

# ---------------- Parámetros geométricos (mm) ----------------
GRID_N = 126                    # 126×126 en disco → 504 divisiones angulares (exacto: 7/costilla)
N_THETA = 4 * GRID_N

R_OUT = 39.80                   # Ø exterior 79.6 mm
R_IN_BASE = 33.70               # Ø interior 67.4 mm (holgura radial +0.7 mm sobre dial Ø66 mm)
R_SWITCH_POCKET = 26.50         # Rebaje circular central para proteger el switch trasero
Z_FLOOR_POCKET = 1.20
Z_FLOOR_SHELF = 2.40
Z_BASE_PLINTH_TOP = 4.50        # Hombro donde asienta el borde de la tapa
Z_BASE_RIM = 22.40              # Altura máxima del borde (con rebajes para los dedos)

# Rosca trapezoidal 45° (0 soportes)
PITCH = 3.50
R_THR_MALE_ROOT = 36.10
R_THR_MALE_CREST = 37.35        # Altura radial 1.25 mm → flancos 45° exactos
RADIAL_CLEARANCE = 0.30         # Holgura radial Bambu Lab A1 PLA
AXIAL_CLEARANCE = 0.35          # Holgura axial total entre flancos
Z_MALE_PHASE0 = 8.00
Z_MALE_START = 7.20             # Deja cuello liso de 2.7 mm sobre el hombro (evita choque al cerrar)
Z_MALE_END = 20.80

# Tapa (pre-orientada boca abajo: Z=0 es la cara superior en contacto con la placa PEI)
Z_LID_TOP = 26.50               # Cerrada sobre Z_BASE_PLINTH_TOP=4.50 → alto total 31.00 mm
R_THR_FEM_MINOR = R_THR_MALE_ROOT + RADIAL_CLEARANCE   # 36.40 mm
R_THR_FEM_MAJOR = R_THR_MALE_CREST + RADIAL_CLEARANCE  # 37.65 mm
Z_FEM_START = 4.50
Z_FEM_END = 25.10               # Chaflán guía de entrada 25.1..26.5 mm
Z_LID_CEILING_CENTER = 2.60     # Cavidad central (cristal + fieltro/EVA Ø60×2 mm opcional)
Z_LID_CEILING_RING = 4.40       # Anillo de apoyo solo sobre el bisel metálico exterior
KNURL_COUNT = 72
KNURL_AMP = 0.35

# Medallón Magic (cara inferior Z=0 sobre placa PEI; relieve hundido hacia +Z)
DISK_R = 29.20
MEDALLION_RING_IN = 23.50
MEDALLION_RING_OUT = 25.10
MEDALLION_GROOVE_OUT = 26.50
EMBOSS_DEPTH = 0.80             # 4 capas a 0.20 mm o 5 capas a 0.16 mm
EMBOSS_BEVEL = 0.65             # Chaflán suave ~51° para despegue limpio del PEI y transiciones finas

# Polígono simétrico del emblema Planeswalker (5 puntas ascendentes + alas inferiores).
# Nota: la tapa se imprime boca abajo (Z=0 en PEI) y luego se voltea 180° en X (y → -y),
# por eso las 5 puntas apuntan a -Y en coords de impresión para quedar hacia +Y al ver la tapa.
PW_HALF_POINTS = [
    (0.00, 18.20),    # Punta inferior aguda (abajo al voltear la tapa)
    (1.20, 13.80),
    (3.10, 9.20),
    (5.80, 5.40),
    (9.50, 2.70),
    (14.40, 0.90),    # Extremo lateral del ala (cóncavo hacia la punta inferior)
    (12.80, -3.30),
    (12.30, -8.20),
    (12.90, -12.60),  # Punta exterior (más baja)
    (10.60, -7.20),
    (9.40, -1.90),    # Valle exterior
    (7.90, -5.80),
    (7.20, -11.80),
    (7.10, -16.60),   # Punta intermedia
    (5.00, -10.80),
    (3.80, -3.80),    # Valle central
    (2.50, -9.60),
    (1.40, -15.40),
    (0.00, -19.20),   # Aguja central (la más alta)
]

PW_POLYGON = PW_HALF_POINTS + [(-x, y) for (x, y) in reversed(PW_HALF_POINTS[1:-1])]
PW_EDGES = [(PW_POLYGON[i], PW_POLYGON[(i + 1) % len(PW_POLYGON)]) for i in range(len(PW_POLYGON))]


def clamp01(t):
    return 0.0 if t <= 0.0 else (1.0 if t >= 1.0 else t)


def smoothstep(edge0, edge1, x):
    t = clamp01((x - edge0) / (edge1 - edge0))
    return t * t * (3.0 - 2.0 * t)


def point_in_poly(px, py, edges):
    inside = False
    for (x1, y1), (x2, y2) in edges:
        if (y1 > py) != (y2 > py):
            x_int = x1 + (py - y1) * (x2 - x1) / (y2 - y1)
            if px < x_int:
                inside = not inside
    return inside


def dist_to_poly_edges(px, py, edges):
    best_sq = 1e18
    for (x1, y1), (x2, y2) in edges:
        dx = x2 - x1
        dy = y2 - y1
        seg_sq = dx * dx + dy * dy
        if seg_sq < 1e-12:
            t = 0.0
        else:
            t = ((px - x1) * dx + (py - y1) * dy) / seg_sq
            if t < 0.0:
                t = 0.0
            elif t > 1.0:
                t = 1.0
        cx = x1 + t * dx - px
        cy = y1 + t * dy - py
        d_sq = cx * cx + cy * cy
        if d_sq < best_sq:
            best_sq = d_sq
    return math.sqrt(best_sq)


def magic_lid_z(x, y):
    """Profundidad z >= 0 en la cara superior de la tapa Magic (Z=0 toca el plato PEI)."""
    r = math.hypot(x, y)
    if r >= MEDALLION_GROOVE_OUT + EMBOSS_BEVEL:
        return 0.0

    # Distancia al surco fino entre borde exterior y anillo del medallón (25.10 .. 26.50 mm)
    if MEDALLION_RING_OUT <= r <= MEDALLION_GROOVE_OUT:
        d_edge = min(r - MEDALLION_RING_OUT, MEDALLION_GROOVE_OUT - r)
        return EMBOSS_DEPTH * clamp01(d_edge / EMBOSS_BEVEL)

    if r >= MEDALLION_RING_IN:
        return 0.0

    # Interior del medallón (r < 23.50 mm): fondo hundido salvo el emblema Planeswalker a ras de Z=0
    d_circle = MEDALLION_RING_IN - r
    if -15.6 <= x <= 15.6 and -20.2 <= y <= 19.2:
        if point_in_poly(x, y, PW_EDGES):
            return 0.0
        d_pw = dist_to_poly_edges(x, y, PW_EDGES)
    else:
        d_pw = 10.0

    d_solid = min(d_circle, d_pw)
    return EMBOSS_DEPTH * clamp01(d_solid / EMBOSS_BEVEL)


# ---------------- Mapeo disco Fernández-Guasti y constructor de mallas ----------------

def fg_disk(u, v, radius):
    return (
        radius * u * math.sqrt(max(0.0, 1.0 - 0.5 * v * v)),
        radius * v * math.sqrt(max(0.0, 1.0 - 0.5 * u * u)),
    )


def disk_boundary_indices(n):
    """Devuelve 4*n índices de borde en sentido antihorario (CCW visto desde +Z)."""
    def gid(i, j):
        return j * (n + 1) + i

    ring = []
    for i in range(n):
        ring.append(gid(i, 0))
    for j in range(n):
        ring.append(gid(n, j))
    for i in range(n, 0, -1):
        ring.append(gid(i, n))
    for j in range(n, 0, -1):
        ring.append(gid(0, j))
    return ring


def build_closed_revolved(n, disk_r, top_z_fn, bot_z_fn, profile_rings):
    """Construye una malla cerrada orientable uniendo disco superior, anillos de perfil y disco inferior.

    profile_rings: lista de anillos, cada uno con 4*n vértices (x, y, z) en orden CCW visto desde +Z.
      - ring[0] conecta con el disco interior superior (normal +Z).
      - ring[-1] conecta con el disco inferior (normal -Z).
    """
    verts = []
    tris = []

    # 1) Disco superior (normal +Z): índice base 0
    top_base = 0
    for j in range(n + 1):
        v = -1.0 + 2.0 * j / n
        for i in range(n + 1):
            u = -1.0 + 2.0 * i / n
            x, y = fg_disk(u, v, disk_r)
            verts.append((x, y, top_z_fn(x, y)))

    for j in range(n):
        for i in range(n):
            a = top_base + j * (n + 1) + i
            b = a + 1
            c = a + (n + 1) + 1
            d = a + (n + 1)
            tris.append((a, b, c))
            tris.append((a, c, d))

    # 2) Disco inferior (normal -Z)
    bot_base = len(verts)
    for j in range(n + 1):
        v = -1.0 + 2.0 * j / n
        for i in range(n + 1):
            u = -1.0 + 2.0 * i / n
            x, y = fg_disk(u, v, disk_r)
            verts.append((x, y, bot_z_fn(x, y)))

    for j in range(n):
        for i in range(n):
            a = bot_base + j * (n + 1) + i
            b = a + 1
            c = a + (n + 1) + 1
            d = a + (n + 1)
            tris.append((a, c, b))
            tris.append((a, d, c))

    # 3) Anillos del perfil: empalmar borde top_disk -> ring[0] -> ... -> ring[-1] -> borde bot_disk
    top_b = [top_base + idx for idx in disk_boundary_indices(n)]
    bot_b = [bot_base + idx for idx in disk_boundary_indices(n)]

    ring_ids = [top_b]
    for ring in profile_rings:
        start = len(verts)
        verts.extend(ring)
        ring_ids.append(list(range(start, start + len(ring))))
    ring_ids.append(bot_b)

    p = 4 * n
    for k in range(len(ring_ids) - 1):
        r0 = ring_ids[k]
        r1 = ring_ids[k + 1]
        for m in range(p):
            mn = (m + 1) % p
            tris.append((r0[mn], r0[m], r1[m]))
            tris.append((r0[mn], r1[m], r1[mn]))

    return verts, tris


def disk_thetas(n, disk_r):
    """Ángulos CCW exactos de los 4*n puntos frontera del disco Fernández-Guasti."""
    thetas = []
    b = disk_boundary_indices(n)
    for idx in b:
        j, i = divmod(idx, n + 1)
        u = -1.0 + 2.0 * i / n
        v = -1.0 + 2.0 * j / n
        x, y = fg_disk(u, v, disk_r)
        thetas.append(math.atan2(y, x))
    return thetas


def ang_dist(a, b):
    d = abs(a - b) % (2.0 * math.pi)
    return min(d, 2.0 * math.pi - d)


def base_rim_z(theta):
    """Altura superior de la pared de la base con 2 muescas suaves en θ=90° y θ=270°."""
    notch_half = math.radians(22.0)
    dip = 11.00
    d = min(ang_dist(theta, math.pi * 0.5), ang_dist(theta, math.pi * 1.5))
    if d >= notch_half:
        return Z_BASE_RIM
    return Z_BASE_RIM - dip * 0.5 * (1.0 + math.cos(math.pi * d / notch_half))


def male_thread_r(theta, z, z_rim):
    """Radio exterior de la rosca trapezoidal 45° de la base (0 soportes)."""
    if z <= Z_MALE_START or z >= Z_MALE_END:
        return R_THR_MALE_ROOT
    # Desvanecido suave cerca de inicio/fin de rosca y lejos de las muescas de los dedos
    fade_bot = smoothstep(Z_MALE_START, Z_MALE_START + 0.90, z)
    fade_top = smoothstep(Z_MALE_END, Z_MALE_END - 1.10, z)
    fade_rim = smoothstep(z_rim - 0.50, z_rim - 1.90, z)
    d_notch = min(ang_dist(theta, math.pi * 0.5), ang_dist(theta, math.pi * 1.5))
    fade_ang = smoothstep(math.radians(21.0), math.radians(27.0), d_notch)
    env = fade_bot * fade_top * fade_rim * fade_ang
    if env <= 0.0:
        return R_THR_MALE_ROOT

    phase = ((z - Z_MALE_PHASE0 - (PITCH / (2.0 * math.pi)) * theta) / PITCH) % 1.0
    u = abs(phase - 0.5)   # 0 en el centro del diente, 0.5 en el fondo del valle
    # Semiancho cresta = 0.25 mm; flanco 45° = 1.25 mm → fin flanco en 1.50 mm
    u_crest = 0.25 / PITCH
    u_root = 1.50 / PITCH
    if u <= u_crest:
        h = 1.0
    elif u >= u_root:
        h = 0.0
    else:
        h = (u_root - u) / (u_root - u_crest)
    return R_THR_MALE_ROOT + (R_THR_MALE_CREST - R_THR_MALE_ROOT) * h * env


def female_thread_r(theta, z):
    """Radio interior de la rosca hembra de la tapa (pre-orientada boca abajo en Z=0..26.5)."""
    if z <= Z_FEM_START:
        return R_THR_FEM_MINOR
    if z >= Z_FEM_END:
        return R_THR_FEM_MAJOR
    fade_bot = smoothstep(Z_FEM_START, Z_FEM_START + 0.90, z)

    # Tras voltear la tapa 180° alrededor de X: z_world = (Z_BASE_PLINTH_TOP + Z_LID_TOP) - z, θ_world = -θ
    z_phase_lid = (Z_BASE_PLINTH_TOP + Z_LID_TOP) - Z_MALE_PHASE0
    phase = ((z - z_phase_lid - (PITCH / (2.0 * math.pi)) * theta) / PITCH) % 1.0
    u = abs(phase - 0.5)
    # Holgura axial 0.35 mm (±0.175 mm extra por flanco respecto a la rosca macho)
    u_major = (0.25 + 0.5 * AXIAL_CLEARANCE) / PITCH
    u_minor = (1.50 + 0.5 * AXIAL_CLEARANCE) / PITCH
    if u <= u_major:
        h = 1.0
    elif u >= u_minor:
        h = 0.0
    else:
        h = (u_minor - u) / (u_minor - u_major)
    r_thr = R_THR_FEM_MINOR + (R_THR_FEM_MAJOR - R_THR_FEM_MINOR) * h * fade_bot

    # Embudo de entrada en la boca (45° sin soportes al imprimir boca abajo): abre a R_THR_FEM_MAJOR
    # para que la cresta macho nunca choque contra el labio de la tapa al enroscar o desenroscar.
    if z > Z_FEM_END - 1.25:
        flare = smoothstep(Z_FEM_END - 1.25, Z_FEM_END, z)
        return r_thr + (R_THR_FEM_MAJOR - r_thr) * flare
    return r_thr


def lid_outer_r(theta, z):
    """Radio exterior de la tapa con moleteado de 72 costillas y chaflanes superior/inferior."""
    if z < 0.80:
        return (R_OUT - 0.80) + z
    if z > Z_LID_TOP - 0.80:
        return (R_OUT - 0.80) + (Z_LID_TOP - z)
    fade = smoothstep(0.80, 2.00, z) * smoothstep(Z_LID_TOP - 0.80, Z_LID_TOP - 2.00, z)
    return R_OUT + KNURL_AMP * fade * math.cos(KNURL_COUNT * theta)


def ring_from_rs(thetas, fn):
    return [(r * math.cos(th), r * math.sin(th), z) for th in thetas for (r, z) in [fn(th)]]


def build_base_mesh():
    thetas = disk_thetas(GRID_N, 25.0)
    rings = []

    # 1) Suelo interior: transición 45° del rebaje central (1.2 mm) al apoyo exterior (2.4 mm)
    for r, z in [(25.8, Z_FLOOR_POCKET), (27.0, Z_FLOOR_SHELF), (33.1, Z_FLOOR_SHELF)]:
        rings.append(ring_from_rs(thetas, lambda _th, rr=r, zz=z: (rr, zz)))

    # 2) Pared interior vertical + bisel superior siguiendo las muescas de los dedos
    s_inner = [0.0, 0.14, 0.30, 0.46, 0.62, 0.78, 0.90, 1.0]
    for s in s_inner:
        def f_in(th, ss=s):
            zr = base_rim_z(th)
            return (R_IN_BASE, Z_FLOOR_SHELF + 0.4 + ss * (zr - 0.4 - (Z_FLOOR_SHELF + 0.4)))
        rings.append(ring_from_rs(thetas, f_in))

    # Chaflán interior en boca y borde plano superior
    rings.append(ring_from_rs(thetas, lambda th: (R_IN_BASE + 0.45, base_rim_z(th))))
    rings.append(ring_from_rs(thetas, lambda th: (R_THR_MALE_ROOT - 0.45, base_rim_z(th))))
    rings.append(ring_from_rs(thetas, lambda th: (R_THR_MALE_ROOT, base_rim_z(th) - 0.45)))

    # 3) Pared exterior roscada (baja desde el borde hasta Z_BASE_PLINTH_TOP)
    n_z = 96
    for k in range(n_z + 1):
        frac = k / n_z
        def f_thr(th, ff=frac):
            zr = base_rim_z(th)
            z_top = zr - 0.65
            z = z_top - ff * (z_top - Z_BASE_PLINTH_TOP)
            return (male_thread_r(th, z, zr), z)
        rings.append(ring_from_rs(thetas, f_thr))

    # 4) Hombro de apoyo y zócalo inferior con chaflán antielectrodo/pie de elefante
    for r, z in [
        (R_OUT - 0.30, Z_BASE_PLINTH_TOP),
        (R_OUT, Z_BASE_PLINTH_TOP - 0.30),
        (R_OUT, 2.20),
        (R_OUT, 0.80),
        (R_OUT - 0.80, 0.0),
    ]:
        rings.append(ring_from_rs(thetas, lambda _th, rr=r, zz=z: (rr, zz)))

    return build_closed_revolved(
        GRID_N,
        25.0,
        lambda _x, _y: Z_FLOOR_POCKET,
        lambda _x, _y: 0.0,
        rings,
    )


def build_lid_mesh(with_magic_logo):
    thetas = disk_thetas(GRID_N, DISK_R)
    rings = []

    # 1) Techo interior (normal +Z): hueco de cristal/fieltro -> rampa 45° -> apoyo bisel metálico
    for r, z in [
        (30.40, Z_LID_CEILING_CENTER),
        (32.20, Z_LID_CEILING_RING),
        (35.80, Z_LID_CEILING_RING),
        (R_THR_FEM_MINOR, Z_LID_CEILING_RING),
    ]:
        rings.append(ring_from_rs(thetas, lambda _th, rr=r, zz=z: (rr, zz)))

    # 2) Rosca interior hembra (sube desde Z_FEM_START hasta Z_FEM_END)
    n_z = 96
    for k in range(n_z + 1):
        z = Z_FEM_START + (Z_FEM_END - Z_FEM_START) * (k / n_z)
        rings.append(ring_from_rs(thetas, lambda th, zz=z: (female_thread_r(th, zz), zz)))

    # 3) Cuello liso de entrada (R_THR_FEM_MAJOR) + chaflán guía de boca en Z_LID_TOP
    for r, z in [
        (R_THR_FEM_MAJOR, Z_LID_TOP - 0.50),
        (R_THR_FEM_MAJOR + 0.50, Z_LID_TOP),
        (R_OUT - 0.80, Z_LID_TOP),
    ]:
        rings.append(ring_from_rs(thetas, lambda _th, rr=r, zz=z: (rr, zz)))

    # 4) Pared exterior moleteada (baja desde Z_LID_TOP hasta Z=0)
    z_samples = [Z_LID_TOP - 0.80, Z_LID_TOP - 1.50, Z_LID_TOP - 2.20]
    for k in range(1, 16):
        z_samples.append((Z_LID_TOP - 2.20) - k * ((Z_LID_TOP - 4.40) / 16.0))
    z_samples.extend([2.20, 1.50, 0.80, 0.0])
    for z in z_samples:
        rings.append(ring_from_rs(thetas, lambda th, zz=z: (lid_outer_r(th, zz), zz)))

    bot_fn = magic_lid_z if with_magic_logo else (lambda _x, _y: 0.0)
    return build_closed_revolved(
        GRID_N,
        DISK_R,
        lambda _x, _y: Z_LID_CEILING_CENTER,
        bot_fn,
        rings,
    )


# ---------------- Verificación topológica 2-manifold y guardado STL ----------------

def verify_manifold(name, verts, tris):
    edges = Counter()
    degen = 0
    vol6 = 0.0
    for a, b, c in tris:
        if a == b or b == c or c == a:
            degen += 1
            continue
        va, vb, vc = verts[a], verts[b], verts[c]
        ux, uy, uz = vb[0] - va[0], vb[1] - va[1], vb[2] - va[2]
        vx, vy, vz = vc[0] - va[0], vc[1] - va[1], vc[2] - va[2]
        nx = uy * vz - uz * vy
        ny = uz * vx - ux * vz
        nz = ux * vy - uy * vx
        if nx * nx + ny * ny + nz * nz < 1e-16:
            degen += 1
            continue
        vol6 += va[0] * (vb[1] * vc[2] - vb[2] * vc[1]) \
              + va[1] * (vb[2] * vc[0] - vb[0] * vc[2]) \
              + va[2] * (vb[0] * vc[1] - vb[1] * vc[0])
        edges[(a, b)] += 1
        edges[(b, c)] += 1
        edges[(c, a)] += 1

    bad_dir = sum(1 for k, cnt in edges.items() if cnt != 1 or edges.get((k[1], k[0]), 0) != 1)
    vol_cm3 = vol6 / 6000.0
    if degen != 0 or bad_dir != 0 or vol_cm3 <= 0.0:
        raise RuntimeError(
            f"{name}: malla inválida (degen={degen}, bad_edges={bad_dir}, vol={vol_cm3:.3f} cm3)"
        )
    print(f"OK {name}: {len(verts)} vértices, {len(tris)} triángulos, "
          f"{vol_cm3:.2f} cm³, 0 aristas abiertas/no-manifold")


def write_binary_stl(path, header_text, verts, tris):
    header = header_text.encode("ascii", "ignore")[:80].ljust(80, b"\x00")
    with open(path, "wb") as f:
        f.write(header)
        f.write(struct.pack("<I", len(tris)))
        pack = struct.Struct("<12fH").pack
        chunks = []
        for a, b, c in tris:
            va, vb, vc = verts[a], verts[b], verts[c]
            ux, uy, uz = vb[0] - va[0], vb[1] - va[1], vb[2] - va[2]
            vx, vy, vz = vc[0] - va[0], vc[1] - va[1], vc[2] - va[2]
            nx = uy * vz - uz * vy
            ny = uz * vx - ux * vz
            nz = ux * vy - uy * vx
            inv = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
            chunks.append(pack(
                nx * inv, ny * inv, nz * inv,
                va[0], va[1], va[2],
                vb[0], vb[1], vb[2],
                vc[0], vc[1], vc[2],
                0,
            ))
        f.write(b"".join(chunks))


# ---------------- Renderizado de verificación 3D (opcional, requiere Pillow) ----------------

def render_preview(path, base_mesh, lisa_mesh, magic_mesh):
    from PIL import Image, ImageDraw, ImageFont

    W, H = 1600, 920
    img = Image.new("RGB", (W, H), (14, 18, 28))
    draw = ImageDraw.Draw(img)

    def draw_mesh_view(verts, tris, cx, cy, scale, rx_deg, rz_deg, base_rgb, z_flip=False):
        rx = math.radians(rx_deg)
        rz = math.radians(rz_deg)
        crx, srx = math.cos(rx), math.sin(rx)
        crz, srz = math.cos(rz), math.sin(rz)
        lx, ly, lz = -0.35, -0.45, 0.82
        l_inv = 1.0 / math.sqrt(lx * lx + ly * ly + lz * lz)
        lx, ly, lz = lx * l_inv, ly * l_inv, lz * l_inv

        xf = []
        for vx, vy, vz in verts:
            if z_flip:
                vy = -vy
                vz = Z_LID_TOP - vz
            x1 = vx * crz - vy * srz
            y1 = vx * srz + vy * crz
            y2 = y1 * crx - vz * srx
            z2 = y1 * srx + vz * crx
            xf.append((x1, y2, z2))

        faces = []
        for a, b, c in tris:
            pa, pb, pc = xf[a], xf[b], xf[c]
            ux, uy, uz = pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]
            vx, vy, vz = pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2]
            nx = uy * vz - uz * vy
            ny = uz * vx - ux * vz
            nz = ux * vy - uy * vx
            # Culling de caras traseras (pantalla +Z hacia el observador)
            if nz <= 0.0:
                continue
            nlen = math.sqrt(nx * nx + ny * ny + nz * nz)
            if nlen < 1e-12:
                continue
            nx, ny, nz = nx / nlen, ny / nlen, nz / nlen
            diff = max(0.0, nx * lx + ny * ly + nz * lz)
            spec = max(0.0, nz * 0.85 + nx * lx * 0.35) ** 14 * 0.22
            shade = min(1.15, 0.20 + 0.78 * diff + spec)
            depth = (pa[2] + pb[2] + pc[2]) * 0.333333
            faces.append((
                depth,
                (
                    (cx + pa[0] * scale, cy - pa[1] * scale),
                    (cx + pb[0] * scale, cy - pb[1] * scale),
                    (cx + pc[0] * scale, cy - pc[1] * scale),
                ),
                (
                    min(255, int(base_rgb[0] * shade)),
                    min(255, int(base_rgb[1] * shade)),
                    min(255, int(base_rgb[2] * shade)),
                ),
            ))
        faces.sort(key=lambda t: t[0])
        for _d, pts, col in faces:
            draw.polygon(pts, fill=col)

    # 3 vistas isométricas + 1 vista cenital detallada del medallón Magic
    draw_mesh_view(*base_mesh, 265, 365, 4.4, -52, 24, (105, 118, 138), z_flip=False)
    draw_mesh_view(*lisa_mesh, 760, 365, 4.4, -52, 18, (112, 122, 140), z_flip=True)
    draw_mesh_view(*magic_mesh, 1280, 365, 4.4, -52, 12, (118, 132, 158), z_flip=True)
    # Vista superior cenital de la tapa Magic (resalta el emblema Planeswalker real de la malla)
    draw_mesh_view(*magic_mesh, 480, 725, 4.6, 0, 0, (124, 144, 178), z_flip=True)
    # Vista cenital de la base (muescas, rosca y rebaje del switch)
    draw_mesh_view(*base_mesh, 1110, 725, 4.6, 0, 0, (108, 126, 150), z_flip=False)

    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 22)
        sub = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16)
    except Exception:
        font = ImageFont.load_default()
        sub = font

    draw.text((135, 140), "1. Base (rosca 45° + muescas)", fill=(235, 240, 248), font=font)
    draw.text((625, 140), "2. Tapa Lisa (sin logo)", fill=(235, 240, 248), font=font)
    draw.text((1115, 140), "3. Tapa Magic (Planeswalker)", fill=(235, 240, 248), font=font)
    draw.text((315, 535), "Vista cenital · Emblema Magic (malla real)", fill=(200, 218, 245), font=sub)
    draw.text((945, 535), "Vista cenital · Base y rebaje switch", fill=(200, 218, 245), font=sub)
    draw.text((40, 32), "Vista previa real de los STL — Cápsula Orbe Ø79.6 × 31.0 mm (Bambu Lab A1 · PLA · sin soportes)",
              fill=(56, 189, 248), font=font)

    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    img.save(path)
    print(f"Vista previa guardada en: {path}")


def write_readme_txt(path):
    text = """CÁPSULA DE TRANSPORTE 3D PARA ORBE / JC3636K718C-I-Y1(RD)
===========================================================
Archivos incluidos (ya orientados para imprimir sin soportes):
  - orbe_capsula_base.stl        : Base con rosca 45°, rebaje para switch trasero y muescas para dedos.
  - orbe_capsula_tapa_lisa.stl   : Tapa moleteada limpia (sin logotipo).
  - orbe_capsula_tapa_magic.stl  : Tapa moleteada con emblema Planeswalker en relieve hundido.

Ajustes recomendados en Bambu Studio (Bambu Lab A1 · PLA · boquilla 0.4 mm):
  - Altura de capa: 0.16 mm (óptimo para el emblema Magic) o 0.20 mm.
  - Generador de paredes: Arachne (necesario para puntas nítidas del emblema).
  - Paredes: 3 bucles | Capas sup./inf.: 5 / 4 | Relleno: 15-20% Gyroid.
  - Soportes: NO necesarios (todas las roscas y chaflanes están a 45°).
  - Placa: Textured PEI (las tapas ya vienen boca abajo en Z=0 para acabado limpio).

Dimensiones (con holgura para PLA):
  - Dial objetivo: Ø 66.0 mm × 22.0-23.0 mm.
  - Interior base: Ø 67.4 mm + rebaje central de 1.2 mm para interruptor trasero.
  - Altura útil interior cerrada: 24.2 mm sobre apoyo de bisel (26.0 mm bajo hueco central / 27.2 mm sobre rebaje).
  - Rosca: paso 3.5 mm, holgura radial 0.30 mm y axial 0.35 mm.
  - Tapa cerrada: Ø 79.6 mm × 31.0 mm alto total; admite disco de fieltro/EVA Ø60 × 2 mm bajo la tapa.
"""
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out-dir", default="web_flasher/stl")
    parser.add_argument("--preview", default="")
    args = parser.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    print("Generando mallas 2-manifold...")
    base_mesh = build_base_mesh()
    verify_manifold("orbe_capsula_base.stl", *base_mesh)
    lisa_mesh = build_lid_mesh(with_magic_logo=False)
    verify_manifold("orbe_capsula_tapa_lisa.stl", *lisa_mesh)
    magic_mesh = build_lid_mesh(with_magic_logo=True)
    verify_manifold("orbe_capsula_tapa_magic.stl", *magic_mesh)

    base_path = os.path.join(args.out_dir, "orbe_capsula_base.stl")
    lisa_path = os.path.join(args.out_dir, "orbe_capsula_tapa_lisa.stl")
    magic_path = os.path.join(args.out_dir, "orbe_capsula_tapa_magic.stl")
    readme_path = os.path.join(args.out_dir, "LEEME_BAMBULAB_A1.txt")
    zip_path = os.path.join(args.out_dir, "orbe-capsula-3d-bambulab-a1.zip")

    write_binary_stl(base_path, "Orbe JC3636K718 Base (Bambu A1 PLA)", *base_mesh)
    write_binary_stl(lisa_path, "Orbe JC3636K718 Tapa Lisa (Bambu A1 PLA)", *lisa_mesh)
    write_binary_stl(magic_path, "Orbe JC3636K718 Tapa Magic (Bambu A1 PLA)", *magic_mesh)
    write_readme_txt(readme_path)

    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for p in (base_path, lisa_path, magic_path, readme_path):
            zf.write(p, arcname=os.path.basename(p))

    for p in (base_path, lisa_path, magic_path, zip_path):
        print(f"Escrito {p}: {os.path.getsize(p) / (1024 * 1024):.2f} MB")

    if args.preview:
        render_preview(args.preview, base_mesh, lisa_mesh, magic_mesh)


if __name__ == "__main__":
    sys.exit(main())
