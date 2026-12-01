"""Pistas sintéticas con melodía conocida para medir la precisión del método.

Genera sint/<n>.wav (mezcla con batería, 808, pad, melodía y a veces una "voz" que distrae)
y sint/<n>_verdad.json con las notas reales de la melodía, tonalidad, BPM y acordes.
"""
import os, json
import numpy as np
import soundfile as sf

SR = 44100
rng = np.random.default_rng(7)
os.makedirs("sint", exist_ok=True)
NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
MIN = [0, 2, 3, 5, 7, 8, 10]
f = lambda m: 440 * 2 ** ((m - 69) / 12)

def env(n, a=0.005, d=0.3, s=0.0, r=0.05):
    t = np.arange(n) / SR
    e = np.minimum(1, t / max(a, 1e-4)) * (s + (1 - s) * np.exp(-t / d))
    rel = int(r * SR)
    if n > rel:
        e[-rel:] *= np.linspace(1, 0, rel)
    return e

def tone(m, dur, kind):
    n = int(dur * SR); t = np.arange(n) / SR
    if kind == "bell":
        x = sum(a * np.sin(2 * np.pi * f(m) * k * t) * np.exp(-t * dk) for k, a, dk in [(1, 1, 3), (2.76, .4, 6), (5.4, .2, 9), (2, .3, 4)])
        return x * env(n, .002, 10, 1, .03)
    if kind == "pluck":  # Karplus-Strong
        p = int(SR / f(m)); buf = rng.uniform(-1, 1, p); out = np.zeros(n)
        for i in range(n):
            out[i] = buf[i % p]; buf[i % p] = 0.5 * (buf[i % p] + buf[(i + 1) % p]) * 0.996
        return out * env(n, .001, 10, 1, .02)
    if kind == "flute":
        vib = 1 + 0.004 * np.sin(2 * np.pi * 5 * t) * np.minimum(1, t / 0.2)
        ph = 2 * np.pi * np.cumsum(f(m) * vib) / SR
        x = np.sin(ph) + .25 * np.sin(2 * ph) + .08 * np.sin(3 * ph) + 0.03 * rng.normal(size=n)
        return x * env(n, .04, 10, 1, .04)
    if kind == "keys":
        x = sum(np.sin(2 * np.pi * f(m) * k * t) / k ** 1.3 * np.exp(-t * (1.5 + k)) for k in range(1, 7))
        return x * env(n, .003, 10, 1, .04)
    raise ValueError(kind)

def add(buf, x, t0, g=1.0):
    i = int(t0 * SR); j = min(len(buf), i + len(x))
    if j > i:
        buf[i:j] += g * x[:j - i]

PROGS = [[0, 8, 7, 0], [0, 5, 10, 0], [0, 8, 3, 10], [0, 5, 8, 7], [0, 10, 8, 7], [0, 3, 8, 10]]
QUAL = {0: "min", 5: "min", 7: "min", 8: "maj", 3: "maj", 10: "maj"}

def melody(tonic, prog, bars, density, rng):
    """Melodía con motivo de 2 compases que se repite con variación; notas del acorde en pulsos fuertes."""
    base = 60 + tonic if tonic < 6 else 48 + tonic + 12
    scale = [base + s + o for o in (-12, 0, 12) for s in MIN]
    scale = [p for p in scale if base - 5 <= p <= base + 17]
    motif = []
    pos = 0
    while pos < 32:
        step = rng.choice([2, 2, 4, 1, 3, 6] if density > 0.5 else [4, 4, 6, 8, 2])
        if rng.random() < 0.8:
            motif.append((pos, int(min(step, 32 - pos))))
        pos += step
    notes = []
    for b2 in range(bars // 2):
        prev = None
        for k, (p0, l) in enumerate(motif):
            bar = b2 * 2 + p0 // 16
            root = (tonic + prog[bar % 4]) % 12
            ch = {root, (root + (3 if QUAL[prog[bar % 4]] == "min" else 4)) % 12, (root + 7) % 12}
            cands = [p for p in scale if (p % 12 in ch) or (p0 % 4 != 0 and rng.random() < 0.5)]
            if prev is None:
                p = rng.choice(cands)
            else:
                cands = sorted(cands, key=lambda q: abs(q - prev) + rng.random() * 4)
                p = cands[0] if rng.random() < 0.7 else cands[min(2, len(cands) - 1)]
            if b2 % 2 == 1 and k == len(motif) - 1:
                p = p + rng.choice([0, 2, -2])
            notes.append((b2 * 32 + p0, l, int(p))); prev = p
    return notes

def render(idx, kind, with_voice, bpm, tonic, prog, bars=24, density=0.6):
    beat = 60 / bpm; s16 = beat / 4
    dur = bars * 4 * beat + 2
    mix = np.zeros(int(dur * SR))
    notes = melody(tonic, prog, bars, density, rng)
    for s, l, p in notes:
        add(mix, tone(p, l * s16 * 0.95 + 0.05, kind), 0.5 + s * s16, 0.25)
    # pad (acordes) y 808
    for bar in range(bars):
        r = (tonic + prog[bar % 4]) % 12; q = QUAL[prog[bar % 4]]
        for iv in (0, 3 if q == "min" else 4, 7):
            m = 48 + (r + iv) % 12
            n = int(4 * beat * SR); t = np.arange(n) / SR
            x = np.sign(np.sin(2 * np.pi * f(m) * t)) * 0.3
            x = np.convolve(x, np.ones(20) / 20, mode="same") * env(n, .2, 10, 1, .2)
            add(mix, x, 0.5 + bar * 4 * beat, 0.05)
        n = int(2 * beat * SR); t = np.arange(n) / SR
        b808 = np.sin(2 * np.pi * f(24 + r + 12) * t * (1 + 0.5 * np.exp(-t * 40))) * np.exp(-t * 1.2)
        add(mix, b808, 0.5 + bar * 4 * beat, 0.5); add(mix, b808, 0.5 + bar * 4 * beat + 2.5 * beat, 0.4)
    # batería
    nk = int(0.3 * SR); t = np.arange(nk) / SR
    kick = np.sin(2 * np.pi * 50 * t * (1 + 3 * np.exp(-t * 30))) * np.exp(-t * 12)
    snare = rng.normal(size=int(.2 * SR)) * np.exp(-np.arange(int(.2 * SR)) / SR * 25)
    hat = rng.normal(size=int(.05 * SR)); hat = np.diff(hat, prepend=0) * np.exp(-np.arange(len(hat)) / SR * 80)
    for b in range(bars * 4):
        t0 = 0.5 + b * beat
        if b % 4 in (0,) or (b % 8 == 5):
            add(mix, kick, t0, 0.6)
        if b % 4 == 2:
            add(mix, snare, t0, 0.35)
        for k in range(2 if b % 2 else 4):
            add(mix, hat, t0 + k * beat / (2 if b % 2 else 4), 0.15)
    voice = []
    if with_voice:
        # "voz": dientes de sierra con vibrato y deslizamientos, ritmo de rap, en registro medio
        t0 = 0.5 + 8 * 4 * beat
        while t0 < dur - 2:
            l = rng.choice([1, 1, 2, 3]) * s16 * 2
            m = 52 + tonic % 12 + rng.choice([0, 3, 5, 7, 10])
            n = int(l * SR); t = np.arange(n) / SR
            ph = 2 * np.pi * np.cumsum(f(m) * (1 + 0.01 * np.sin(2 * np.pi * 6 * t))) / SR
            x = sum(np.sin(k * ph) / k for k in range(1, 12)) * env(n, .02, 10, 1, .03)
            add(mix, x, t0, 0.12); voice.append((round(t0, 3), round(l, 3), int(m)))
            t0 += l + rng.choice([0, s16, 2 * s16])
    mix /= np.max(np.abs(mix)) * 1.1
    name = f"SINT_{idx:02d}_{kind}{'_voz' if with_voice else ''}"
    sf.write(f"sint/{name}.wav", np.stack([mix, mix], 1), SR)
    truth = {"bpm": bpm, "tonica": NOTES[tonic], "modo": "minor", "progresion": prog, "timbre": kind,
             "notas": [[round(0.5 + s * s16, 4), round(l * s16, 4), p] for s, l, p in notes], "voz": voice}
    json.dump(truth, open(f"sint/{name}_verdad.json", "w"))
    print(name, bpm, NOTES[tonic], len(notes))

cfg = [("bell", False), ("pluck", False), ("flute", False), ("keys", False),
       ("bell", True), ("pluck", True), ("flute", True), ("keys", True)]
for i, (k, v) in enumerate(cfg):
    render(i, k, v, int(rng.integers(130, 161)), int(rng.integers(0, 12)), PROGS[i % len(PROGS)], density=0.4 + 0.1 * (i % 4))
