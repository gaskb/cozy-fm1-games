#!/usr/bin/env python3
"""Generate studio-quality 80s arcade (SegaPCM / LinnDrum / TR-808 inspired)
8-bit signed PCM drum one-shots at 22,050 Hz for firmware/src/arcade_drums_pcm.h.

Pure Python (math + random only, deterministic seed).
"""
import math
import random
import sys

SR = 22050


def biquad_bandpass(samples, fc, q):
    w0 = 2.0 * math.pi * fc / SR
    alpha = math.sin(w0) / (2.0 * q)
    b0 = alpha
    b1 = 0.0
    b2 = -alpha
    a0 = 1.0 + alpha
    a1 = -2.0 * math.cos(w0)
    a2 = 1.0 - alpha
    b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0
    x1 = x2 = y1 = y2 = 0.0
    out = []
    for x in samples:
        y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1 = x1, x
        y2, y1 = y1, y
        out.append(y)
    return out


def biquad_highpass(samples, fc, q=0.707):
    w0 = 2.0 * math.pi * fc / SR
    cw = math.cos(w0)
    alpha = math.sin(w0) / (2.0 * q)
    b0 = (1.0 + cw) * 0.5
    b1 = -(1.0 + cw)
    b2 = (1.0 + cw) * 0.5
    a0 = 1.0 + alpha
    a1 = -2.0 * cw
    a2 = 1.0 - alpha
    b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0
    x1 = x2 = y1 = y2 = 0.0
    out = []
    for x in samples:
        y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1 = x1, x
        y2, y1 = y1, y
        out.append(y)
    return out


def biquad_lowpass(samples, fc, q=0.707):
    w0 = 2.0 * math.pi * fc / SR
    cw = math.cos(w0)
    alpha = math.sin(w0) / (2.0 * q)
    b0 = (1.0 - cw) * 0.5
    b1 = 1.0 - cw
    b2 = (1.0 - cw) * 0.5
    a0 = 1.0 + alpha
    a1 = -2.0 * cw
    a2 = 1.0 - alpha
    b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0
    x1 = x2 = y1 = y2 = 0.0
    out = []
    for x in samples:
        y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1 = x1, x
        y2, y1 = y1, y
        out.append(y)
    return out


def normalize_i8(samples, fade_ms=6.0):
    n = len(samples)
    fade_n = min(n, int(SR * fade_ms / 1000.0))
    out = list(samples)
    for i in range(fade_n):
        out[n - 1 - i] *= i / float(fade_n)
    peak = max(abs(x) for x in out) or 1.0
    return [max(-126, min(126, int(round((x / peak) * 124.0)))) for x in out]


def gen_kick():
    """Punchy 80s LinnDrum/SegaPCM kick with sub body + woody beater click."""
    rng = random.Random(101)
    n = int(SR * 0.165)
    ph = 0.0
    raw = []
    click = []
    for i in range(n):
        t = i / float(SR)
        freq = 50.0 + 145.0 * math.exp(-t * 36.0)
        ph += 2.0 * math.pi * freq / SR
        body = math.sin(ph) * math.exp(-t * 17.0)
        # Subtle 2nd harmonic warmth so small FM-1 speaker feels the kick punch
        warm = 0.28 * math.sin(2.0 * ph + 0.4) * math.exp(-t * 28.0)
        raw.append(math.tanh((body + warm) * 1.45))
        click.append((rng.uniform(-1.0, 1.0)) * math.exp(-t * 280.0))
    click = biquad_bandpass(click, 2600.0, 1.4)
    mix = [r + 0.65 * c for r, c in zip(raw, click)]
    return normalize_i8(mix, fade_ms=8.0)


def gen_snare():
    """Iconic 1986 SegaPCM / OutRun 80s Gated-Reverb Snare."""
    rng = random.Random(202)
    n = int(SR * 0.255)
    ph1 = 0.0
    ph2 = 0.0
    body = []
    wires = []
    rev_src = []
    for i in range(n):
        t = i / float(SR)
        f1 = 175.0 + 95.0 * math.exp(-t * 55.0)
        f2 = 330.0 + 70.0 * math.exp(-t * 70.0)
        ph1 += 2.0 * math.pi * f1 / SR
        ph2 += 2.0 * math.pi * f2 / SR
        b = (math.sin(ph1) + 0.35 * math.sin(ph2)) * math.exp(-t * 22.0)
        nz = rng.uniform(-1.0, 1.0)
        # Snare wire snap
        w = nz * math.exp(-t * 18.0)
        # Gated reverb envelope: holds dense energy then gates sharply around 205ms
        if t < 0.195:
            gate = math.exp(-t * 4.2)
        else:
            gate = math.exp(-0.195 * 4.2) * max(0.0, 1.0 - (t - 0.195) / 0.055)
        body.append(b)
        wires.append(w)
        rev_src.append(nz * gate)
    wires = biquad_highpass(wires, 1400.0, 0.8)
    # Multi-tap dense room reverb simulation
    rev_bp = biquad_bandpass(rev_src, 1800.0, 0.75)
    taps = [131, 211, 317, 433, 577, 739, 919, 1103]
    rev = [0.0] * n
    for idx, d in enumerate(taps):
        g = (0.28 if idx % 2 == 0 else -0.25) * (0.90 ** idx)
        for i in range(d, n):
            rev[i] += rev_bp[i - d] * g
    mix = [math.tanh((0.85 * b + 0.75 * w + 0.72 * r) * 1.25) for b, w, r in zip(body, wires, rev)]
    return normalize_i8(mix, fade_ms=10.0)


def gen_clap():
    """Crisp 80s multi-burst arcade handclap / rim."""
    rng = random.Random(303)
    n = int(SR * 0.175)
    raw = [0.0] * n
    bursts = [0.0, 0.010, 0.021, 0.032]
    for i in range(n):
        t = i / float(SR)
        env = 0.0
        for b_idx, bt in enumerate(bursts):
            if t >= bt:
                dt = t - bt
                decay = 115.0 if b_idx < 3 else 22.0
                amp = 0.9 if b_idx < 3 else 0.75
                env += amp * math.exp(-dt * decay)
        raw[i] = rng.uniform(-1.0, 1.0) * env
    bp = biquad_bandpass(raw, 1350.0, 1.25)
    hp = biquad_highpass(raw, 2600.0, 0.8)
    mix = [math.tanh((1.15 * a + 0.45 * b) * 1.3) for a, b in zip(bp, hp)]
    return normalize_i8(mix, fade_ms=8.0)


def metallic_cymbal_base(n, seed, freqs, decay_rate, noise_mix=0.42):
    rng = random.Random(seed)
    phs = [rng.uniform(0.0, 2.0 * math.pi) for _ in freqs]
    incs = [2.0 * math.pi * f / SR for f in freqs]
    raw = []
    for i in range(n):
        t = i / float(SR)
        s = 0.0
        for k in range(len(freqs)):
            phs[k] += incs[k]
            s += 1.0 if math.sin(phs[k]) >= 0.0 else -1.0
        s /= float(len(freqs))
        nz = rng.uniform(-1.0, 1.0)
        env = math.exp(-t * decay_rate)
        raw.append(((1.0 - noise_mix) * s + noise_mix * nz) * env)
    return raw


def gen_chat():
    """Tight 808/Linn metallic closed hi-hat."""
    n = int(SR * 0.062)
    freqs = [320.0, 463.0, 517.0, 616.0, 801.0, 852.0]
    raw = metallic_cymbal_base(n, 404, freqs, decay_rate=58.0, noise_mix=0.45)
    hp = biquad_highpass(raw, 5200.0, 0.9)
    return normalize_i8(hp, fade_ms=4.0)


def gen_ohat():
    """Crisp shimmering 80s open hi-hat."""
    n = int(SR * 0.320)
    freqs = [320.0, 463.0, 517.0, 616.0, 801.0, 852.0]
    raw = metallic_cymbal_base(n, 505, freqs, decay_rate=8.8, noise_mix=0.48)
    hp = biquad_highpass(raw, 4800.0, 0.85)
    return normalize_i8(hp, fade_ms=15.0)


def gen_crash():
    """Wide shimmering 80s SegaPCM arcade crash cymbal."""
    n = int(SR * 0.680)
    freqs = [312.0, 451.0, 529.0, 637.0, 789.0, 913.0, 1147.0, 1483.0, 2111.0]
    raw = metallic_cymbal_base(n, 606, freqs, decay_rate=4.2, noise_mix=0.58)
    hp = biquad_highpass(raw, 3400.0, 0.75)
    bp = biquad_bandpass(raw, 6200.0, 1.1)
    mix = [0.75 * a + 0.45 * b for a, b in zip(hp, bp)]
    return normalize_i8(mix, fade_ms=40.0)


def gen_tom():
    """Resonant 80s arcade tom / conga (pitchable at runtime)."""
    rng = random.Random(707)
    n = int(SR * 0.225)
    ph = 0.0
    body = []
    slap = []
    for i in range(n):
        t = i / float(SR)
        freq = 128.0 + 110.0 * math.exp(-t * 28.0)
        ph += 2.0 * math.pi * freq / SR
        b = (math.sin(ph) + 0.25 * math.sin(2.0 * ph + 0.3)) * math.exp(-t * 11.5)
        body.append(b)
        slap.append(rng.uniform(-1.0, 1.0) * math.exp(-t * 150.0))
    slap = biquad_bandpass(slap, 1800.0, 1.5)
    mix = [math.tanh((b + 0.55 * s) * 1.25) for b, s in zip(body, slap)]
    return normalize_i8(mix, fade_ms=10.0)


def gen_cowbell():
    """Authentic bandpass-filtered TR-808 cowbell (540 Hz + 800 Hz)."""
    rng = random.Random(808)
    n = int(SR * 0.165)
    ph1 = 0.0
    ph2 = 0.0
    raw = []
    for i in range(n):
        t = i / float(SR)
        ph1 += 2.0 * math.pi * 540.0 / SR
        ph2 += 2.0 * math.pi * 800.0 / SR
        sq1 = 1.0 if math.sin(ph1) >= 0.0 else -1.0
        sq2 = 1.0 if math.sin(ph2) >= 0.0 else -1.0
        # Dual-stage 808 cowbell envelope: sharp punch + metallic ring
        env = 0.62 * math.exp(-t * 58.0) + 0.38 * math.exp(-t * 16.0)
        click = 0.35 * rng.uniform(-1.0, 1.0) * math.exp(-t * 320.0)
        raw.append((sq1 + sq2) * 0.5 * env + click)
    bp = biquad_bandpass(raw, 720.0, 2.4)
    lp = biquad_lowpass(bp, 3200.0, 0.8)
    return normalize_i8(lp, fade_ms=8.0)


def emit_array(name, data):
    lines = [f"static const int8_t {name}[{len(data)}] = {{"]
    for i in range(0, len(data), 16):
        chunk = ",".join(str(x) for x in data[i:i + 16])
        lines.append(f"    {chunk},")
    lines.append("};")
    lines.append(f"#define {name}_LEN {len(data)}u")
    lines.append("")
    return "\n".join(lines)


def main():
    kit = [
        ("PCM_KICK",    gen_kick()),
        ("PCM_SNARE",   gen_snare()),
        ("PCM_CLAP",    gen_clap()),
        ("PCM_CHAT",    gen_chat()),
        ("PCM_OHAT",    gen_ohat()),
        ("PCM_CRASH",   gen_crash()),
        ("PCM_TOM",     gen_tom()),
        ("PCM_COWBELL", gen_cowbell()),
    ]
    total = sum(len(d) for _, d in kit)
    for name, d in kit:
        print(f"{name:12s}: {len(d):5d} B ({len(d)/SR*1000:.0f} ms)", file=sys.stderr)
    print(f"Total Drum PCM ROM: {total} B ({total/1024:.1f} KB)", file=sys.stderr)

    out = [
        "/* Auto-generated 22.05 kHz 8-bit signed PCM 80s arcade drum kit (tools/gen_drums.py) */",
        "#pragma once",
        "#include <stdint.h>",
        "",
    ]
    for name, d in kit:
        out.append(emit_array(name, d))
    sys.stdout.write("\n".join(out))


if __name__ == "__main__":
    main()
