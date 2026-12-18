#!/usr/bin/env python3
"""generar_sonidos.py — Sintetiza el paquete de sonidos de fábrica (16 kHz PCM mono)
para Orbe Game Pong Edition (Magic + Yu-Gi-Oh! + Clic de Dial).

Genera:
  1) firmware/orbe/src/recursos/sonidos/sonidos_base.h
  2) firmware/orbe/src/recursos/sonidos/sonidos_base.c
  3) web_flasher/sonidos/<slug>.wav
"""

import math
import random
import struct
import wave
from pathlib import Path

SAMPLE_RATE = 16000
RAIZ = Path(__file__).resolve().parents[2]
OUT_FW = RAIZ / "firmware" / "orbe" / "src" / "recursos" / "sonidos"
OUT_WEB = RAIZ / "web_flasher" / "sonidos"


def normalizar_y_suavizar(muestras, pico=0.85, fade_ms=5.0):
    if not muestras:
        return []
    n = len(muestras)
    fade_n = min(n // 4, int(SAMPLE_RATE * fade_ms / 1000.0))
    for i in range(fade_n):
        w = i / max(1, fade_n)
        muestras[i] *= w
        muestras[n - 1 - i] *= w
    mmax = max(abs(x) for x in muestras)
    escala = (pico * 32767.0) / mmax if mmax > 1e-9 else 0.0
    out = []
    for x in muestras:
        v = int(round(x * escala))
        if v > 32767:
            v = 32767
        elif v < -32767:
            v = -32767
        out.append(v)
    return out


def gen_dial_clic():
    # ~14 ms: clic mecánico limpio y seco (1850 Hz + 3400 Hz)
    n = int(SAMPLE_RATE * 0.014)
    rng = random.Random(101)
    tau = 0.0022
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        env = math.exp(-t / tau)
        tone = 0.72 * math.sin(2.0 * math.pi * 1850.0 * t) + 0.48 * math.sin(2.0 * math.pi * 3400.0 * t)
        tick_noise = 0.25 * (rng.random() * 2.0 - 1.0) * math.exp(-t / 0.0009)
        out.append(env * tone + tick_noise)
    return normalizar_y_suavizar(out, pico=0.85, fade_ms=1.5)


def gen_magic_dano():
    # ~260 ms: golpe seco estilo sandbox/bloques (punch inicial + formante descendente)
    n = int(SAMPLE_RATE * 0.260)
    rng = random.Random(202)
    out = []
    phase_thump = 0.0
    phase_f1 = 0.0
    phase_f2 = 0.0
    lp_noise = 0.0
    for i in range(n):
        t = i / SAMPLE_RATE
        # Cuerpo inicial 0..45 ms (240 Hz -> 95 Hz)
        f_thump = 95.0 + 145.0 * math.exp(-t / 0.014)
        phase_thump += 2.0 * math.pi * f_thump / SAMPLE_RATE
        thump = math.sin(phase_thump) * math.exp(-t / 0.032)

        # Crujido filtrado en los primeros 40 ms
        raw_n = rng.random() * 2.0 - 1.0
        lp_noise = 0.65 * lp_noise + 0.35 * raw_n
        crunch = lp_noise * math.exp(-t / 0.016) * 0.9

        # Formante descendente estilo retro (20..250 ms): 390+780 Hz -> 195+390 Hz
        u = max(0.0, t - 0.015)
        frac = min(1.0, u / 0.235)
        f1 = 390.0 - 195.0 * frac
        f2 = f1 * 2.0
        phase_f1 += 2.0 * math.pi * f1 / SAMPLE_RATE
        phase_f2 += 2.0 * math.pi * f2 / SAMPLE_RATE
        formant = (0.75 * math.sin(phase_f1) + 0.40 * math.sin(phase_f2))
        # Cuantización sutil de 6 bits para textura retro
        q_levels = 31.0
        formant = round(formant * q_levels) / q_levels
        env_form = (1.0 - math.exp(-u / 0.008)) * math.exp(-u / 0.075) if t >= 0.015 else 0.0

        out.append(0.80 * thump + 0.65 * crunch + 0.85 * formant * env_form)
    return normalizar_y_suavizar(out, pico=0.86, fade_ms=5.0)


def gen_magic_cura():
    # ~220 ms: acorde ascendente cálido de ganancia de vidas (D5 -> A5)
    n = int(SAMPLE_RATE * 0.220)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        v = 0.0
        if t < 0.115:
            env1 = math.sin(math.pi * min(1.0, t / 0.012)) * math.exp(-t / 0.055)
            v += env1 * (0.8 * math.sin(2.0 * math.pi * 587.33 * t) + 0.25 * math.sin(2.0 * math.pi * 1174.66 * t))
        if t >= 0.075:
            u = t - 0.075
            env2 = (1.0 - math.exp(-u / 0.008)) * math.exp(-u / 0.075)
            v += env2 * (0.85 * math.sin(2.0 * math.pi * 880.0 * u) + 0.30 * math.sin(2.0 * math.pi * 1760.0 * u))
        out.append(v)
    return normalizar_y_suavizar(out, pico=0.84, fade_ms=5.0)


def gen_yugioh_bajar():
    # ~820 ms: 14 pulsos digitales rápidos descendentes (estilo anime Duel Disk) + campana final A6+E7
    n = int(SAMPLE_RATE * 0.820)
    out = [0.0] * n
    n_chirps = 14
    chirp_ms = 0.038
    phase = 0.0
    for c in range(n_chirps):
        t0 = c * chirp_ms
        t1 = t0 + chirp_ms
        i0 = int(t0 * SAMPLE_RATE)
        i1 = min(n, int(t1 * SAMPLE_RATE))
        f_start = 1520.0 - c * 28.0
        f_end = f_start - 180.0
        for i in range(i0, i1):
            lt = (i - i0) / max(1, (i1 - i0))
            freq = f_start + (f_end - f_start) * lt
            phase += 2.0 * math.pi * freq / SAMPLE_RATE
            # Pulso digital rico en armónicos impares pero suave para altavoz pequeño
            sig = math.sin(phase) + 0.30 * math.sin(2.0 * phase) + 0.18 * math.sin(3.0 * phase)
            # Envolvente nítida de cada dígito
            gate = 1.0 if lt < 0.72 else max(0.0, 1.0 - (lt - 0.72) / 0.28)
            attack = min(1.0, lt / 0.12)
            out[i] += 0.65 * sig * gate * attack

    # Campana brillante de remate (~540..820 ms)
    t_bell = n_chirps * chirp_ms + 0.012
    i_bell0 = int(t_bell * SAMPLE_RATE)
    for i in range(i_bell0, n):
        u = (i - i_bell0) / SAMPLE_RATE
        env = (1.0 - math.exp(-u / 0.004)) * math.exp(-u / 0.115)
        bell = 0.80 * math.sin(2.0 * math.pi * 1760.0 * u) + 0.50 * math.sin(2.0 * math.pi * 2637.02 * u)
        out[i] += 0.90 * env * bell
    return normalizar_y_suavizar(out, pico=0.86, fade_ms=5.0)


def gen_yugioh_cero():
    # ~1120 ms: cascada dramática acelerada (18 pasos) + impacto 0 LP
    n = int(SAMPLE_RATE * 1.120)
    rng = random.Random(505)
    out = [0.0] * n
    t_cur = 0.0
    n_chirps = 18
    phase = 0.0
    for c in range(n_chirps):
        dur = 0.044 - c * 0.0009
        t1 = t_cur + dur
        i0 = int(t_cur * SAMPLE_RATE)
        i1 = min(n, int(t1 * SAMPLE_RATE))
        f_start = 1560.0 - c * 58.0
        f_end = f_start - 140.0
        for i in range(i0, i1):
            lt = (i - i0) / max(1, (i1 - i0))
            freq = max(320.0, f_start + (f_end - f_start) * lt)
            phase += 2.0 * math.pi * freq / SAMPLE_RATE
            sig = math.sin(phase) + 0.35 * math.sin(2.0 * phase) + 0.22 * math.sin(3.0 * phase)
            gate = 1.0 if lt < 0.78 else max(0.0, 1.0 - (lt - 0.78) / 0.22)
            out[i] += 0.65 * sig * gate
        t_cur = t1

    # Impacto y resonancia de derrota a 0 LP
    i_imp0 = int((t_cur + 0.008) * SAMPLE_RATE)
    lp_burst = 0.0
    for i in range(i_imp0, n):
        u = (i - i_imp0) / SAMPLE_RATE
        burst = rng.random() * 2.0 - 1.0
        lp_burst = 0.80 * lp_burst + 0.20 * burst
        env_hit = math.exp(-u / 0.045)
        env_ring = (1.0 - math.exp(-u / 0.006)) * math.exp(-u / 0.165)
        ring = (
            0.55 * math.sin(2.0 * math.pi * 440.0 * u)
            + 0.45 * math.sin(2.0 * math.pi * 220.0 * u)
            + 0.35 * math.sin(2.0 * math.pi * 110.0 * u)
        )
        out[i] += 0.75 * lp_burst * env_hit + 0.95 * ring * env_ring
    return normalizar_y_suavizar(out, pico=0.88, fade_ms=5.0)


def gen_moneda_dado():
    # ~240 ms: timbre metálico limpio para moneda, dado y aviso de reloj
    n = int(SAMPLE_RATE * 0.240)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        env = (1.0 - math.exp(-t / 0.004)) * math.exp(-t / 0.070)
        sig = (
            0.70 * math.sin(2.0 * math.pi * 2349.32 * t)
            + 0.45 * math.sin(2.0 * math.pi * 3520.0 * t)
            + 0.20 * math.sin(2.0 * math.pi * 1174.66 * t)
        )
        out.append(env * sig)
    return normalizar_y_suavizar(out, pico=0.84, fade_ms=4.0)


SONIDOS = [
    ("dial_clic", "SONIDO_DIAL_CLIC", gen_dial_clic),
    ("magic_dano", "SONIDO_MAGIC_DANO", gen_magic_dano),
    ("magic_cura", "SONIDO_MAGIC_CURA", gen_magic_cura),
    ("yugioh_bajar", "SONIDO_YUGIOH_BAJAR", gen_yugioh_bajar),
    ("yugioh_cero", "SONIDO_YUGIOH_CERO", gen_yugioh_cero),
    ("moneda_dado", "SONIDO_MONEDA_DADO", gen_moneda_dado),
]


def escribir_wav(ruta, muestras):
    ruta.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(ruta), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(struct.pack("<" + "h" * len(muestras), *muestras))


def main():
    OUT_FW.mkdir(parents=True, exist_ok=True)
    OUT_WEB.mkdir(parents=True, exist_ok=True)

    datos = []
    for slug, _macro, fn in SONIDOS:
        pcm = fn()
        datos.append((slug, pcm))
        escribir_wav(OUT_WEB / f"{slug}.wav", pcm)

    h_texto = """// sonidos_base.h — Efectos de fábrica (16 kHz PCM mono) embebidos para el DAC PCM5100A.
// Generado por herramientas/sonidos/generar_sonidos.py. No editar a mano.

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  const int16_t *muestras;
  uint32_t n_muestras;
  uint32_t sample_rate;
} MuestraSonidoBase;

const MuestraSonidoBase *sonido_base_obtener(int indice);

#ifdef __cplusplus
}
#endif
"""
    (OUT_FW / "sonidos_base.h").write_text(h_texto, encoding="utf-8")

    lineas_c = [
        "// sonidos_base.c — Muestras PCM 16 kHz mono generadas por herramientas/sonidos/generar_sonidos.py.",
        "// No editar a mano.",
        "",
        '#include "sonidos_base.h"',
        "#include <stddef.h>",
        "",
    ]
    for slug, pcm in datos:
        lineas_c.append(f"static const int16_t s_pcm_{slug}[] = {{")
        for off in range(0, len(pcm), 16):
            trozo = ", ".join(str(x) for x in pcm[off : off + 16])
            lineas_c.append(f"  {trozo},")
        lineas_c.append("};")
        lineas_c.append("")

    lineas_c.append("static const MuestraSonidoBase s_tabla[] = {")
    for slug, pcm in datos:
        lineas_c.append(f"  {{s_pcm_{slug}, {len(pcm)}u, {SAMPLE_RATE}u}},")
    lineas_c.append("};")
    lineas_c.append("")
    lineas_c.append("const MuestraSonidoBase *sonido_base_obtener(int indice) {")
    lineas_c.append("  if (indice < 0 || indice >= (int)(sizeof(s_tabla) / sizeof(s_tabla[0]))) return NULL;")
    lineas_c.append("  return &s_tabla[indice];")
    lineas_c.append("}")
    lineas_c.append("")

    (OUT_FW / "sonidos_base.c").write_text("\n".join(lineas_c), encoding="utf-8")

    total_kb = sum(len(p) * 2 for _, p in datos) / 1024.0
    print(f"Generados {len(datos)} sonidos ({total_kb:.1f} KB totales en flash):")
    for slug, pcm in datos:
        print(f"  {slug}: {len(pcm)} muestras ({len(pcm) * 1000 // SAMPLE_RATE} ms)")


if __name__ == "__main__":
    main()
