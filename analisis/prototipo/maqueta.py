#!/usr/bin/env python3
"""Maqueta de la lógica de P.Midi (v3). No es el motor: sirve para escuchar la idea antes de la fase 1.

Genera, para un estilo, 3 opciones de 8 compases. Cada opción es un MIDI con varias capas, cada una en su
canal para poder separarlas más adelante:
  canal 1 acordes (bloque o voces) · canal 2 encima · canal 3 media · canal 4 arpegio/ostinato · canal 5 adorno

v3 (tras la escucha de P.P., 21 dic. 2026: «a veces pierden el sentido, los arpegios son demasiado repetitivos
y simples; progresiones más complejas, más técnicas»):
- Progresiones: ciclo base con las transiciones de P.P. y, encima, recursos armónicos: acordes de paso,
  suspensiones que resuelven, cambio de color sobre el mismo acorde, giro final distinto (compases 7–8),
  bajo por grados con inversiones, nota pedal, anticipaciones y V7 de la menor armónica en el giro.
- Líneas: frases de 4 compases (pregunta, respuesta, variación, cierre) con notas guía en cada cambio de
  acorde y notas de aproximación, en lugar de repetir la misma figura.
- Arpegios: patrones que cambian cada 2 compases (arriba, abajo, quebrado, saltado, 3+3+2), desplazamientos de
  octava y acentos por grupo.

Las probabilidades medidas salen de docs/analisis/midis_pp/. Lo que no está medido va marcado [REVISAR].

Uso: python3 -I analisis/prototipo/maqueta.py <estilo> <tónica 0-11> <bpm> <semilla> <carpeta_salida> [acordes]
     (con «acordes», solo la capa de acordes: versión actual pedida por P.P.)
"""
import json
import os
import random
import sys

import mido

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATOS = os.path.join(RAIZ, "docs", "analisis", "midis_pp")
GRADOS = {"I": 0, "bII": 1, "II": 2, "bIII": 3, "III": 4, "IV": 5, "#IV": 6, "V": 7, "bVI": 8, "VI": 9, "bVII": 10, "VII": 11}
TIPOS = {
    "quinta": (0, 7), "mayor": (0, 4, 7), "menor": (0, 3, 7), "sus2": (0, 2, 7), "sus4": (0, 5, 7),
    "6": (0, 4, 7, 9), "m6": (0, 3, 7, 9), "add9": (0, 4, 7, 14), "madd9": (0, 3, 7, 14),
    "maj7": (0, 4, 7, 11), "m7": (0, 3, 7, 10), "7": (0, 4, 7, 10), "m7b5": (0, 3, 6, 10), "7sus4": (0, 5, 7, 10),
    "maj9": (0, 4, 7, 11, 14), "m9": (0, 3, 7, 10, 14), "9": (0, 4, 7, 10, 14), "9sus4": (0, 5, 7, 10, 14),
    "m11": (0, 3, 7, 10, 14, 17), "13": (0, 4, 7, 10, 14, 21), "maj7#11": (0, 4, 7, 11, 18), "7b9": (0, 4, 7, 10, 13),
}
SIMPLES = {"quinta", "mayor", "menor", "sus2", "sus4"}
MAS_COLOR = {"menor": "m7", "m7": "m9", "m9": "m11", "madd9": "m9", "mayor": "maj7", "maj7": "maj9", "6": "maj7",
             "add9": "maj9", "7sus4": "9sus4", "sus4": "7sus4", "sus2": "madd9", "quinta": "madd9"}
ESC = {"menor": [0, 2, 3, 5, 7, 8, 10], "mayor": [0, 2, 4, 5, 7, 9, 11]}
# Grados de la escala menor en orden, para los acordes de paso.
ESCALONES_MENOR = ["I", "II", "bIII", "IV", "V", "bVI", "bVII"]
PPQ = 480

# Probabilidad de cada recurso por estilo. No están medidas: son la respuesta a «más técnicas». [REVISAR]
# v4 (escucha de la v3: trap «demasiado movimiento» y «acordes que no pegan»): el trap vuelve a acordes largos
# y naturales; rage queda a medio camino; piano / emocional no cambia (le funcionó la v3).
TECNICAS = {
    "trap":            {"paso": 0.0, "suspension": 0.15, "color": 0.25, "color_min": 8, "giro": 0.50, "bajo": 0.20, "pedal": 0.15, "anticipa": 0.20, "armonica": 0.0,
                        "excluir": {"m7b5", "7", "7b9", "dim"}, "giros": "natural", "L2": 0.6, "L4": 1.0, "dur2": 0.3},
    "rage_synth":      {"paso": 0.20, "suspension": 0.30, "color": 0.35, "color_min": 4, "giro": 0.60, "bajo": 0.35, "pedal": 0.20, "anticipa": 0.40, "armonica": 0.10,
                        "excluir": {"7b9"}, "giros": "todos", "L2": 0.45, "L4": 1.2, "dur2": 0.7},
    "piano_emocional": {"paso": 0.55, "suspension": 0.50, "color": 0.50, "color_min": 4, "giro": 0.80, "bajo": 0.70, "pedal": 0.15, "anticipa": 0.30, "armonica": 0.35,
                        "excluir": set(), "giros": "todos", "L2": 0.3, "L4": 1.4, "dur2": 1.0},
}
# Patrones de arpegio: índices sobre las notas del acorde (de grave a agudo). [REVISAR: no medidos]
PATRONES = {
    "arriba": [0, 1, 2, 3], "abajo": [3, 2, 1, 0], "arriba-abajo": [0, 1, 2, 3, 2, 1], "quebrado": [0, 2, 1, 3],
    "saltado": [0, 2, 1, 3, 2, 4], "3+3+2": [0, 1, 2, 0, 1, 2, 0, 3], "pedal-arriba": [3, 0, 2, 0, 1, 0, 2, 0],
}


def elegir(r, pesos):
    items = [(k, v) for k, v in pesos.items() if v > 0]
    t = sum(v for _, v in items)
    x = r.random() * t
    for k, v in items:
        if x < v:
            return k
        x -= v
    return items[-1][0]


class Maqueta:
    def __init__(self, estilo, tonica, bpm, semilla):
        self.P = json.load(open(os.path.join(DATOS, "perfiles_estilo.json"), encoding="utf-8"))[estilo]
        self.R = json.load(open(os.path.join(DATOS, "ritmo_acordes.json"), encoding="utf-8"))[estilo]
        self.T = TECNICAS[estilo]
        self.estilo, self.tonica, self.bpm = estilo, tonica, bpm
        self.r = random.Random(semilla)
        self.modo = "menor"  # selector de escala y modo: pendiente para futuras versiones
        self.solo_acordes = False
        self.esc = [(tonica + i) % 12 for i in ESC[self.modo]]
        self.ciclos_pp = set()  # ciclos (grado, tipo) de P.P.: no se puede repetir uno entero
        for p in json.load(open(os.path.join(DATOS, "proyectos.json"), encoding="utf-8")):
            seq = []
            for a in p["acordes"]:
                if not seq or seq[-1] != (a["grado"], a["tipo"]):
                    seq.append((a["grado"], a["tipo"]))
            for L in range(1, 9):
                self.ciclos_pp.add(tuple(seq[:L]))

    # ------------------------------------------------------------------ acordes
    def en_escala(self, grado, tipo, permitir_armonica=False):
        raiz = (self.tonica + GRADOS[grado]) % 12
        esc = set(self.esc) | ({(self.tonica + 11) % 12} if permitir_armonica else set())
        return all((raiz + x) % 12 in esc for x in TIPOS[tipo])

    def tipo(self, grado):
        pesos = dict(self.P[f"{self.modo}_tipo_por_grado"].get(grado, {"menor": 1, "mayor": 1}))
        pesos = {k: v * (0.5 if k in SIMPLES else 1.0) for k, v in pesos.items()
                 if k in TIPOS and k not in self.T["excluir"] and self.en_escala(grado, k)}
        if not pesos:
            pesos = {k: 1.0 for k in ("m7", "maj7", "m7b5", "m9", "maj9") if k not in self.T["excluir"] and self.en_escala(grado, k)}
        if not pesos:  # grado sin ningún acorde válido para el estilo: tríada o quinta de la escala
            pesos = {k: 1.0 for k in ("menor", "mayor", "sus2", "quinta") if self.en_escala(grado, k)}
        return elegir(self.r, pesos) if pesos else None

    def valido(self, grado):
        """Un grado se usa solo si tiene algún acorde válido para el estilo (en escala y no excluido)."""
        if grado not in GRADOS:
            return False
        candidatos = set(TIPOS) - self.T["excluir"]
        return any(self.en_escala(grado, k) for k in candidatos)

    def clases(self, a):
        raiz = (self.tonica + GRADOS[a["grado"]]) % 12
        return [(raiz + x) % 12 for x in TIPOS[a["tipo"]]]

    # ------------------------------------------------------------------ progresión
    def ciclo_base(self):
        P, r = self.P, self.r
        tr = P[f"{self.modo}_transiciones"]
        pesos_L = {k: v * (self.T["L2"] if int(k) == 2 else self.T["L4"] if int(k) >= 4 else 1.0)
                   for k, v in P[f"{self.modo}_acordes_por_ciclo"].items() if 2 <= int(k) <= 6}
        for _ in range(500):
            L = int(elegir(r, pesos_L))
            ini = {k: v for k, v in P[f"{self.modo}_inicio"].items() if self.valido(k)}
            seq = [elegir(r, ini)]
            while len(seq) < L:
                sig = {k: v for k, v in tr.get(seq[-1], {}).items() if k != seq[-1] and self.valido(k)}
                if not sig:
                    break
                seq.append(elegir(r, sig))
            if len(seq) < L or seq[-1] == seq[0] or tr.get(seq[-1], {}).get(seq[0], 0) == 0:
                continue
            total = 16 if L <= 4 else 32
            durs = self.duraciones(L, total)
            if not durs:
                continue
            tipos = [self.tipo(g) for g in seq]
            if tuple(zip(seq, tipos)) in self.ciclos_pp:
                continue
            return [{"grado": g, "tipo": t, "dur": d} for g, t, d in zip(seq, tipos, durs)]
        raise RuntimeError("no sale progresión")

    def duraciones(self, L, total):
        pesos = {int(k): v * (self.T["dur2"] if int(k) == 2 else 1.0) for k, v in self.P["duracion_acorde_tiempos"].items() if int(k) in (2, 4, 6, 8)}
        for _ in range(300):
            d = [int(elegir(self.r, pesos)) for _ in range(L)]
            if sum(d) == total:
                return d
        return [total // L] * L if total % L == 0 else None

    def progresion(self):
        r, T = self.r, self.T
        base = self.ciclo_base()
        prog, t = [], 0
        while t < 32:
            for a in base:
                if t >= 32:
                    break
                prog.append({**a, "inicio": t, "dur": min(a["dur"], 32 - t), "recurso": ""})
                t += a["dur"]
        recursos = []

        # Giro final: los compases 7–8 cierran distinto (forma A A′ a nivel de armonía).
        if r.random() < T["giro"]:
            giros = [[("bVI", 4), ("V", 4)], [("IV", 4), ("V", 4)], [("II", 4), ("V", 4)],
                     [("bVI", 2), ("bVII", 2), ("I", 4)], [("IV", 2), ("bVI", 2), ("V", 4)], [("bIII", 4), ("bVII", 4)]]
            if T["giros"] == "natural":  # trap: giros con acordes de la menor natural, sin ii° ni V mayor
                giros = [[("bVI", 4), ("bVII", 4)], [("IV", 4), ("V", 4)], [("bVI", 4), ("V", 4)], [("bIII", 4), ("bVII", 4)]]
            giros = [gi for gi in giros if all(self.valido(x) for x, _ in gi)] or [[("bVI", 4), ("bVII", 4)]]
            g = r.choice(giros)
            prog = [a for a in prog if a["inicio"] + a["dur"] <= 24] + [
                {"grado": x, "tipo": "", "dur": d, "inicio": 0, "recurso": "giro"} for x, d in g]
            t = 0
            for a in prog:
                if a["recurso"] == "giro":
                    a["inicio"] = 24 + t
                    t += a["dur"]
                    armonica = a["grado"] == "V" and r.random() < self.T["armonica"]
                    a["tipo"] = r.choice(["7", "7b9"]) if armonica and self.en_escala("V", "7", True) else self.tipo(a["grado"])
                    if armonica:
                        a["recurso"] = "giro (V7 de la menor armónica)"
            # Si el corte deja hueco antes del giro, se rellena con el primer acorde del ciclo (no se estira el anterior).
            ult = [a for a in prog if a["recurso"] == ""]
            fin = ult[-1]["inicio"] + ult[-1]["dur"] if ult else 0
            if fin < 24:
                prog.append({"grado": base[0]["grado"], "tipo": base[0]["tipo"], "inicio": fin, "dur": 24 - fin, "recurso": ""})
            prog.sort(key=lambda x: x["inicio"])
            recursos.append("giro final")

        nueva = []
        for i, a in enumerate(prog):
            sig = prog[(i + 1) % len(prog)]
            # Acorde de paso entre dos acordes a una 3.ª (sube o baja por el grado del medio).
            if a["dur"] >= 4 and r.random() < T["paso"] and a["grado"] in ESCALONES_MENOR and sig["grado"] in ESCALONES_MENOR:
                ia, ib = ESCALONES_MENOR.index(a["grado"]), ESCALONES_MENOR.index(sig["grado"])
                if (ib - ia) % 7 in (2, 5) and self.valido(ESCALONES_MENOR[(ia + (1 if (ib - ia) % 7 == 2 else -1)) % 7]):
                    medio = ESCALONES_MENOR[(ia + (1 if (ib - ia) % 7 == 2 else -1)) % 7]
                    nueva.append({**a, "dur": a["dur"] - 2})
                    nueva.append({"grado": medio, "tipo": self.tipo(medio), "inicio": a["inicio"] + a["dur"] - 2, "dur": 2, "recurso": "paso"})
                    recursos.append("acorde de paso")
                    continue
            # Suspensión que resuelve: sus4 (o 9sus4) y luego el acorde con su 3.ª.
            tiene3 = any(x in (3, 4) for x in TIPOS[a["tipo"]])
            if a["dur"] >= 4 and tiene3 and r.random() < T["suspension"]:
                sus = "9sus4" if 14 in TIPOS[a["tipo"]] and self.en_escala(a["grado"], "9sus4") else "7sus4" if self.en_escala(a["grado"], "7sus4") else "sus4"
                if self.en_escala(a["grado"], sus):
                    h = 4 if a["dur"] == 6 else a["dur"] // 2  # partes pares: 4+2, 2+2, 4+4
                    nueva.append({**a, "tipo": sus, "dur": h, "recurso": "suspensión"})
                    nueva.append({**a, "inicio": a["inicio"] + h, "dur": a["dur"] - h, "recurso": "resolución"})
                    recursos.append("suspensión")
                    continue
            # Cambio de color sobre el mismo acorde (m7 -> m9, m9 -> m11...).
            mas = MAS_COLOR.get(a["tipo"])
            if a["dur"] >= T["color_min"] and mas and mas not in T["excluir"] and self.en_escala(a["grado"], mas) and r.random() < T["color"]:
                h = 4 if a["dur"] == 6 else a["dur"] // 2
                nueva.append({**a, "dur": h})
                nueva.append({**a, "tipo": mas, "inicio": a["inicio"] + h, "dur": a["dur"] - h, "recurso": "color"})
                recursos.append("cambio de color")
                continue
            nueva.append(a)
        nueva.sort(key=lambda x: x["inicio"])
        self.bajo_grados = r.random() < T["bajo"]
        self.pedal = (not self.bajo_grados) and r.random() < T["pedal"]
        self.anticipa = r.random() < T["anticipa"]
        if self.bajo_grados:
            recursos.append("bajo por grados")
        if self.pedal:
            recursos.append("pedal de tónica")
        if self.anticipa:
            recursos.append("anticipaciones")
        return nueva, sorted(set(recursos))

    # ------------------------------------------------------------------ voicing
    def voicing(self, a, previo, bajo_previo):
        P, r = self.P, self.r
        raiz = (self.tonica + GRADOS[a["grado"]]) % 12
        iv = TIPOS[a["tipo"]]
        orden = [0] + [x for x in iv if x in (2, 3, 4, 5)] + [x for x in iv if x in (9, 10, 11)] + [x for x in iv if x >= 13] + [x for x in iv if x in (6, 7, 8)]
        n = int(elegir(r, {k: v for k, v in P["voicing_notas_distintas"].items() if int(k) >= 3}))
        n = max(n, min(len(orden), len(orden) - (1 if 7 in orden and len(orden) > 3 else 0)))
        pcs = [(raiz + x) % 12 for x in orden[:n]]
        grave_obj = max(P["voicing_grave"]["mediana"], 50)  # nunca tan grave como para embarrar [REVISAR]
        span_obj = P["voicing_abertura"]["mediana"]
        # Nota grave: pedal, bajo por grados o fundamental (con inversiones a veces).
        candidatos_bajo = []
        if self.pedal:
            candidatos_bajo = [self.tonica]
        elif self.bajo_grados and bajo_previo is not None:
            opciones = sorted({p for p in pcs[:4]}, key=lambda p: min(abs(p + 12 * k - bajo_previo) for k in range(2, 7)))
            candidatos_bajo = opciones[:2]
        mejor, mejor_pena = None, 1e9
        for _ in range(80):
            if candidatos_bajo:
                bajo_pc = candidatos_bajo[0] if r.random() < 0.75 else candidatos_bajo[-1]
            else:
                bajo_pc = pcs[1] if (r.random() < 0.23 and len(pcs) > 1) else pcs[0]
            ref = bajo_previo if (bajo_previo is not None and (self.bajo_grados or self.pedal)) else grave_obj
            bajo = bajo_pc + 12 * round((ref - bajo_pc) / 12)
            resto = [p for p in pcs if p != bajo_pc]
            r.shuffle(resto)
            voz = [bajo]
            suelo = bajo + r.choice([7, 9, 12])
            for p in resto:
                nota = p + 12 * ((suelo - p) // 12)
                while nota < suelo:
                    nota += 12
                voz.append(nota)
                suelo = nota + 1
            voz.sort()
            if r.random() < P["voicing_doblaje"]:
                voz.append(voz[-1] + 12 if r.random() < 0.4 else voz[0] + 12)
                voz = sorted(set(voz))
            span = voz[-1] - voz[0]
            pena = abs(span - span_obj) * 0.5 + abs(voz[0] - grave_obj) * 0.3
            if any(b - x < 5 for x, b in zip(voz, voz[1:]) if x < 53):
                pena += 10
            if previo:
                pena -= 2.5 * len(set(voz) & set(previo))
                pena += 0.8 * abs(voz[-1] - previo[-1])
                # Voces internas: que se muevan poco (enlace de voces).
                pena += 0.15 * sum(min(abs(x - y) for y in previo) for x in voz[1:-1])
            if bajo_previo is not None and self.bajo_grados:
                pena += 1.5 * max(0, abs(voz[0] - bajo_previo) - 2)
            if voz[-1] > 86:
                pena += 10
            if pena < mejor_pena:
                mejor, mejor_pena = voz, pena
        return mejor

    # ------------------------------------------------------------------ capas
    def receta(self, usadas):
        for _ in range(300):
            rec = set(elegir(self.r, self.P["recetas"]).split(" + "))
            if not ({"bloque", "voces"} & rec) or not ({"encima", "media", "arpegio / ostinato"} & rec):
                continue
            if frozenset(rec) in usadas:
                continue
            return rec
        return {"bloque", "encima"}

    def capa_acordes(self, prog, voces, receta):
        r, R = self.r, self.R
        notas = []
        sostenido = "voces" in receta and ("bloque" not in receta or r.random() < 0.5)
        for i, (a, v) in enumerate(zip(prog, voces)):
            ini = a["inicio"]
            antic = self.anticipa and i > 0 and a["inicio"] % 4 == 0 and r.random() < 0.6
            if antic:
                ini -= 0.5  # entra una corchea antes
            if sostenido:
                golpes = [(0.0, a["dur"] + (0.5 if antic else 0))]
            else:
                golpes = []
                pos = {i2: p for i2, p in enumerate(R["ataque_pos16"])}
                for c0 in range(0, a["dur"], 4):
                    n = max(1, round(r.gauss(R["golpes_por_compas"]["mediana"], 0.7)))
                    ps = {0} if c0 == 0 else set()
                    intentos = 0
                    while len(ps) < n and intentos < 30:
                        p = elegir(r, pos)
                        if c0 + p / 4 < a["dur"]:
                            ps.add(p)
                        intentos += 1
                    golpes += [(c0 + p / 4 + (0.5 if antic and c0 + p > 0 else 0), None) for p in sorted(ps)]
                golpes = sorted(set(golpes))
                largo = a["dur"] + (0.5 if antic else 0)
                durs = {float(k): w for k, w in R["duracion_negras"].items()}
                golpes = [(t, min((golpes[k + 1][0] if k + 1 < len(golpes) else largo) - t, float(elegir(r, durs))))
                          for k, (t, _) in enumerate(golpes)]
            for t, d in golpes:
                vel = 76 + 6 * (t == 0) + 2 * ((a["inicio"] // 4) % 4) + r.randint(-5, 5)
                for k, n in enumerate(v):
                    notas.append((max(0, ini + t), max(0.2, d), n, max(40, vel - 2 * k), 0))
        return notas

    def acorde_en(self, prog, voces, t):
        for a, v in zip(prog, voces):
            if a["inicio"] <= t < a["inicio"] + a["dur"]:
                return a, v
        return prog[-1], voces[-1]

    def figura(self, n_min=3, n_max=5):
        """Ritmo de una figura de 1 compás: posiciones (semicorcheas) con las del estilo; a veces un tresillo."""
        r = self.r
        pos = {i: p for i, p in enumerate(self.P["encima_ataque_pos16"])}
        n = r.randint(n_min, n_max)
        ps = {0} if r.random() < 0.5 else set()
        while len(ps) < n:
            ps.add(elegir(r, pos))
        ps = sorted(p / 4 for p in ps)
        if r.random() < 0.3:  # tresillo de semicorcheas como adorno rítmico [REVISAR]
            k = r.randrange(len(ps))
            ps = sorted(set(ps + [ps[k] + 1 / 6, ps[k] + 2 / 6]))
        return [p for p in ps if p < 4]

    def capa_linea(self, prog, voces, canal, zona):
        """Frases de 4 compases: A (pregunta) · B (respuesta) · A' (variación) · C (cierre). Notas guía en cada
        cambio de acorde y notas de aproximación de la escala."""
        r = self.r
        A, B = self.figura(), self.figura()
        contA = [r.choice([1, 2, -1, 3, -2]) for _ in range(8)]
        contB = [-x for x in contA]  # la respuesta va al revés
        plan = [("A", A, contA), ("B", B, contB), ("A'", [p + 0.25 if 0 < p < 3.5 and r.random() < 0.4 else p for p in A], contA),
                ("C", sorted(set(A[:2] + [2.0, 3.0])), [-1, -1, -2, -1])]
        notas, ultima = [], None
        for c in range(8):
            nombre, fig, cont = plan[c % 4]
            if c >= 4 and nombre != "C" and r.random() < 0.5:  # segunda vuelta: más variación
                fig = sorted(set(fig + [r.choice([0.5, 1.5, 2.5, 3.5])]))
            for k, p in enumerate(fig):
                t = c * 4 + p
                a, v = self.acorde_en(prog, voces, t)
                cl = set(self.clases(a))
                if zona == "arriba":
                    lo, hi = v[-1] + 2, v[-1] + 17
                else:
                    lo, hi = v[0] + 7, max(v[0] + 14, v[-1] + 2)
                escala = [m for m in range(lo, hi + 1) if m % 12 in self.esc]
                del_acorde = [m for m in escala if m % 12 in cl] or escala
                raiz = (self.tonica + GRADOS[a["grado"]]) % 12
                guia = [m for m in del_acorde if (m - raiz) % 12 in (3, 4, 10, 11, 2)] or del_acorde
                if k == 0 or abs(t - a["inicio"]) < 0.01:
                    # Nota guía (3.ª, 7.ª o 9.ª) lo más cerca posible de la anterior.
                    ref = ultima if ultima is not None else (lo + hi) // 2
                    nota = min(guia, key=lambda m: abs(m - ref) + r.random())
                else:
                    i = min(range(len(del_acorde)), key=lambda j: abs(del_acorde[j] - ultima))
                    i = max(0, min(len(del_acorde) - 1, i + cont[k % len(cont)]))
                    nota = del_acorde[i]
                    if r.random() < 0.22:  # aproximación por la escala a la nota del acorde
                        vecinas = [m for m in escala if 0 < abs(m - nota) <= 2]
                        if vecinas:
                            nota = r.choice(vecinas)
                sig = fig[k + 1] if k + 1 < len(fig) else 4
                d = sig - p
                if nombre == "C" and k == len(fig) - 1:
                    d = 4 - p  # el cierre se alarga hasta el final del compás
                d = min(d, r.choice([0.25, 0.5, 0.5, 1.0, 1.5]) if nombre != "C" else d)
                acento = 8 if abs(p - round(p)) < 0.01 else 0
                vel = 84 + acento + 3 * (c % 4) + r.randint(-6, 6) - (6 if nombre == "B" else 0)
                notas.append((t, max(0.15, d * 0.95), nota, min(120, vel), canal))
                ultima = nota
        return notas

    def capa_arpegio(self, prog, voces):
        """Arpegio por encima del acorde: el patrón cambia cada 2 compases; desplazamiento de octava y acentos."""
        r = self.r
        paso = elegir(r, {0.25: 0.6, 0.5: 0.25, 1 / 6: 0.15 if self.estilo == "rage_synth" else 0.0})
        nombres = r.sample(list(PATRONES), 3)
        plan = [nombres[0], nombres[0], nombres[1], nombres[2]]  # A A B C por bloques de 2 compases
        notas = []
        for bloque in range(4):
            patron = PATRONES[plan[bloque]]
            arriba_oct = bloque == 3 and r.random() < 0.5
            t = bloque * 8.0
            k = 0
            while t < bloque * 8 + 8 - 1e-6:
                a, v = self.acorde_en(prog, voces, t)
                cl = self.clases(a)
                base = v[-1] - 5
                tonos = sorted({m for m in range(base, base + 20) if m % 12 in cl})[:5] or [v[-1]]
                nota = tonos[patron[k % len(patron)] % len(tonos)] + (12 if arriba_oct else 0)
                grupo = 3 if plan[bloque] == "3+3+2" else len(patron)
                acento = 10 if k % grupo == 0 else 0
                vel = 66 + acento + 2 * (bloque % 2) + r.randint(-4, 4)
                notas.append((t, paso * 0.9, nota, vel, 3))
                t += paso
                k += 1
        return notas

    def capa_adorno(self, prog, voces):
        """Carrerilla de la escala que llega a una nota del acorde al final de los compases 4 y 8."""
        r = self.r
        notas = []
        for c in (3, 7):
            a, v = self.acorde_en(prog, voces, c * 4 + 3)
            cl = set(self.clases(a))
            objetivo = min((m for m in range(v[-1] + 5, v[-1] + 20) if m % 12 in cl), default=v[-1] + 12)
            escala = [m for m in range(objetivo - 12, objetivo) if m % 12 in self.esc][-r.randint(3, 5):]
            dur = 1 / 4 if r.random() < 0.6 else 1 / 6
            t0 = c * 4 + 4 - dur * (len(escala) + 1)
            for k, n in enumerate(escala + [objetivo]):
                notas.append((t0 + k * dur, dur * (3 if n == objetivo else 0.9), n, 64 + 4 * k, 4))
        return notas

    # ------------------------------------------------------------------ opción
    def opcion(self, usadas, indice=0):
        prog, recursos = self.progresion()
        voces, previo, bajo_previo = [], None, None
        for a in prog:
            previo = self.voicing(a, previo, bajo_previo)
            bajo_previo = previo[0]
            voces.append(previo)
        if self.solo_acordes:
            # «Vamos a hacerlo más sencillo, solo acordes» (P.P., 21 dic. 2026): sin capas por encima.
            # Opción 1: acordes sostenidos; opciones 2 y 3: con el ritmo de acordes del estilo.
            rec = {"voces"} if indice == 0 else {"bloque"}
            notas = self.sin_solapes(sorted(self.capa_acordes(prog, voces, rec)))
            return {"progresion": prog, "voces": voces, "receta": sorted(rec), "recursos": recursos, "notas": notas}
        rec = self.receta(usadas)
        notas = self.capa_acordes(prog, voces, rec)
        if "encima" in rec:
            notas += self.capa_linea(prog, voces, 1, "arriba")
        if "media" in rec:
            notas += self.capa_linea(prog, voces, 2, "medio")
        if "arpegio / ostinato" in rec:
            notas += self.capa_arpegio(prog, voces)
        if "adorno" in rec:
            notas += self.capa_adorno(prog, voces)
        notas = self.sin_solapes(sorted(notas))
        return {"progresion": prog, "voces": voces, "receta": sorted(rec), "recursos": recursos, "notas": notas}

    @staticmethod
    def sin_solapes(notas):
        """Dentro de cada canal, una nota no se solapa con su propia repetición."""
        out, fin = [], {}
        for t, d, n, v, c in sorted(notas, reverse=True):  # de atrás hacia delante
            k = (c, n)
            if k in fin and t + d > fin[k] - 0.02:
                d = max(0.05, fin[k] - t - 0.02)
            fin[k] = t
            out.append((t, d, n, v, c))
        return sorted(out)

    def escribir(self, op, ruta, nombre):
        m = mido.MidiFile(ticks_per_beat=PPQ)
        tr = mido.MidiTrack()
        m.tracks.append(tr)
        tr.append(mido.MetaMessage("set_tempo", tempo=mido.bpm2tempo(self.bpm), time=0))
        tr.append(mido.MetaMessage("track_name", name=nombre, time=0))
        ev = []
        for t, d, n, v, c in op["notas"]:
            a = int(round(t * PPQ))
            b = int(round((t + d) * PPQ)) - 2
            ev.append((a, 1, mido.Message("note_on", note=n, velocity=v, channel=c)))
            ev.append((max(a + 1, b), 0, mido.Message("note_off", note=n, velocity=0, channel=c)))
        ev.sort(key=lambda x: (x[0], x[1]))
        ultimo = 0
        for t, _, msg in ev:
            msg.time = t - ultimo
            ultimo = t
            tr.append(msg)
        m.save(ruta)


NOMBRES = ["Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"]


def simbolo(a):
    t = a["tipo"]
    return a["grado"] + ("" if t == "mayor" else "m" if t == "menor" else "5" if t == "quinta" else t)


def main(estilo, tonica, bpm, semilla, salida, modo="completo"):
    mq = Maqueta(estilo, int(tonica), float(bpm), int(semilla))
    mq.solo_acordes = modo == "acordes"
    os.makedirs(salida, exist_ok=True)
    usadas, resumen = set(), []
    for i in range(3):
        op = mq.opcion(usadas, i)
        usadas.add(frozenset(op["receta"]))
        archivo = f"opcion{i + 1}.mid"
        mq.escribir(op, os.path.join(salida, archivo), f"P.Midi {estilo} opción {i + 1}")
        resumen.append({"archivo": archivo, "receta": op["receta"], "recursos": op["recursos"],
                        "acordes": [f'{simbolo(a)} ({a["dur"]}t)' for a in op["progresion"]],
                        "notas": [[round(t, 4), round(d, 4), n, v, c] for t, d, n, v, c in op["notas"]]})
    json.dump({"estilo": estilo, "tonalidad": f"{NOMBRES[int(tonica)]} menor", "bpm": float(bpm), "opciones": resumen},
              open(os.path.join(salida, "caso.json"), "w", encoding="utf-8"), ensure_ascii=False)
    for o in resumen:
        print(o["archivo"], "|", " + ".join(o["receta"]), "|", ", ".join(o["recursos"]))
        print("    ", " – ".join(o["acordes"]))


if __name__ == "__main__":
    main(*sys.argv[1:7])
