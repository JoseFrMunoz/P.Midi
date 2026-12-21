#!/usr/bin/env python3
"""Maqueta de la lógica de P.Midi v2 (no es el motor: sirve para escuchar la idea antes de la fase 1).

Genera, para un estilo, 3 opciones de 8 compases. Cada opción es un MIDI con varias capas
(cada capa en su canal, para poder separarlas más adelante):
  canal 1 acordes (bloque o voces) · canal 2 encima · canal 3 media · canal 4 arpegio/ostinato · canal 5 adorno

Todas las probabilidades salen de los proyectos de P.P. (docs/analisis/midis_pp/perfiles_estilo.json y
ritmo_acordes.json). Lo que no está medido va marcado [REVISAR].

Uso: python3 -I analisis/prototipo/maqueta.py <estilo> <tónica 0-11> <bpm> <semilla> <carpeta_salida>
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
    "m11": (0, 3, 7, 10, 14, 17), "13": (0, 4, 7, 10, 14, 21), "maj7#11": (0, 4, 7, 11, 18),
}
FAM = {"quinta": "simple", "mayor": "simple", "menor": "simple", "sus2": "simple", "sus4": "simple"}
ESC = {"menor": [0, 2, 3, 5, 7, 8, 10], "mayor": [0, 2, 4, 5, 7, 9, 11]}
PPQ = 480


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
        self.estilo, self.tonica, self.bpm = estilo, tonica, bpm
        self.r = random.Random(semilla)
        self.modo = "menor"  # el 79–88 % de los proyectos de cada estilo; la maqueta prueba solo menor [REVISAR]
        self.esc = [(tonica + i) % 12 for i in ESC[self.modo]]
        ciclos = json.load(open(os.path.join(DATOS, "proyectos.json"), encoding="utf-8"))
        self.ciclos_pp = set()  # (grado, tipo) de los ciclos de P.P.: la maqueta no puede repetir uno entero
        for p in ciclos:
            seq = []
            for a in p["acordes"]:
                if not seq or seq[-1] != (a["grado"], a["tipo"]):
                    seq.append((a["grado"], a["tipo"]))
            for L in range(1, 9):
                self.ciclos_pp.add(tuple(seq[:L]))

    # ------------------------------------------------------------------ progresión
    def progresion(self):
        P, r = self.P, self.r
        tr = P[f"{self.modo}_transiciones"]
        for _ in range(500):
            # Opciones complejas: ciclos de 2 a 6 acordes (los de 1 acorde quedan fuera). [REVISAR]
            # Los ciclos de 2 acordes pesan la mitad: P.P. pide opciones complejas. [REVISAR]
            L = int(elegir(r, {k: v * (0.5 if int(k) == 2 else 1.0) for k, v in P[f"{self.modo}_acordes_por_ciclo"].items() if 2 <= int(k) <= 6}))
            seq = [elegir(r, P[f"{self.modo}_inicio"])]
            while len(seq) < L:
                sig = {k: v for k, v in tr.get(seq[-1], {}).items() if k != seq[-1]}
                if not sig:
                    break
                seq.append(elegir(r, sig))
            if len(seq) < L or tr.get(seq[-1], {}).get(seq[0], 0) == 0 or seq[-1] == seq[0]:
                continue  # el ciclo tiene que volver al principio de forma natural
            tiempos_ciclo = 16 if L <= 4 else 32
            if L == 2 and r.random() < 0.3:
                tiempos_ciclo = 8
            durs = self.duraciones(L, tiempos_ciclo)
            if not durs:
                continue
            tipos = [self.tipo(g) for g in seq]
            if tuple(zip(seq, tipos)) in self.ciclos_pp:
                continue  # no copiar un ciclo entero de P.P.
            ciclo = list(zip(seq, tipos, durs))
            # Repetir el ciclo hasta llenar 32 tiempos (8 compases).
            out, t = [], 0
            while t < 32:
                for g, tp, d in ciclo:
                    if t >= 32:
                        break
                    out.append({"grado": g, "tipo": tp, "inicio": t, "dur": min(d, 32 - t)})
                    t += d
            return out
        raise RuntimeError("no sale progresión")

    def duraciones(self, L, total):
        pesos = {int(k): v for k, v in self.P["duracion_acorde_tiempos"].items() if int(k) in (2, 4, 6, 8)}
        for _ in range(300):
            d = [int(elegir(self.r, pesos)) for _ in range(L)]
            if sum(d) == total:
                return d
        if total % L == 0:
            return [total // L] * L
        return None

    def tipo(self, grado):
        pesos = dict(self.P[f"{self.modo}_tipo_por_grado"].get(grado, {"menor": 1}))
        # Solo acordes con todas sus notas en la escala (en los proyectos de P.P. nada sale de la escala).
        raiz = (self.tonica + GRADOS[grado]) % 12
        pesos = {k: v for k, v in pesos.items() if k in TIPOS and all((raiz + x) % 12 in self.esc for x in TIPOS[k])}
        # «Opciones complejas, con buenos acordes» (P.P.): las simples pesan la mitad. [REVISAR]
        pesos = {k: v * (0.5 if FAM.get(k) == "simple" else 1.0) for k, v in pesos.items()}
        return elegir(self.r, pesos) if pesos else "menor"

    # ------------------------------------------------------------------ voicing
    def voicing(self, acorde, previo):
        P, r = self.P, self.r
        raiz = (self.tonica + GRADOS[acorde["grado"]]) % 12
        iv = TIPOS[acorde["tipo"]]
        tercera = [x for x in iv if x in (2, 3, 4, 5)]
        septima = [x for x in iv if x in (9, 10, 11)]
        ext = [x for x in iv if x >= 13]
        quinta = [x for x in iv if x in (6, 7, 8)]
        orden = [0] + tercera + septima + ext + quinta  # prioridad: lo que define el acorde
        n = int(elegir(r, {k: v for k, v in P["voicing_notas_distintas"].items() if int(k) >= 3}))
        n = max(n, min(len(orden), 1 + len(tercera) + len(septima) + len(ext)))
        pcs = [(raiz + x) % 12 for x in orden[:n]]
        grave_obj = P["voicing_grave"]["mediana"]
        span_obj = P["voicing_abertura"]["mediana"]
        mejor, mejor_pena = None, 1e9
        for _ in range(60):
            inv = r.random() < 0.23  # inversiones: 23 % en los proyectos de P.P.
            bajo_pc = pcs[1] if inv and len(pcs) > 1 else pcs[0]
            bajo = bajo_pc + 12 * round((grave_obj - bajo_pc) / 12) + r.choice([-12, 0, 0, 12]) * (r.random() < 0.3)
            resto = [p for p in pcs if p != bajo_pc]
            r.shuffle(resto)
            voz = [bajo]
            suelo = bajo + r.choice([7, 9, 12])  # voicing abierto: hueco sobre la nota grave
            for p in resto:
                nota = p + 12 * ((suelo - p) // 12)
                while nota < suelo:
                    nota += 12
                voz.append(nota)
                suelo = nota + 1
            voz.sort()
            if r.random() < P["voicing_doblaje"]:  # doblar a la octava la nota de arriba o la fundamental
                voz.append(voz[-1] + 12 if r.random() < 0.5 else voz[0] + 12)
                voz = sorted(set(voz))
            span = voz[-1] - voz[0]
            pena = abs(span - span_obj) * 0.6 + abs(voz[0] - grave_obj) * 0.4
            if any(b - a < 5 for a, b in zip(voz, voz[1:]) if a < 52):
                pena += 8  # graves sin barro
            if previo:
                comunes = len(set(voz) & set(previo))
                pena -= 2.5 * comunes  # notas comunes (75 % en P.P.)
                pena += 0.8 * abs(voz[-1] - previo[-1])  # voz de arriba quieta o con poco movimiento
            if voz[-1] > 86:
                pena += 10
            if pena < mejor_pena:
                mejor, mejor_pena = voz, pena
        return mejor

    # ------------------------------------------------------------------ capas
    def receta(self, usadas):
        """Receta de capas de las de P.P., distinta de las ya usadas, con acordes y algo encima."""
        for _ in range(200):
            rec = set(elegir(self.r, self.P["recetas"]).split(" + "))
            if not ({"bloque", "voces"} & rec):
                continue
            if not ({"encima", "media", "arpegio / ostinato"} & rec):
                continue
            if frozenset(rec) in usadas:
                continue
            return rec
        return {"bloque", "encima"}

    def capa_acordes(self, prog, voces, receta):
        r, R = self.r, self.R
        notas = []
        for a, v in zip(prog, voces):
            if "voces" in receta and ("bloque" not in receta or r.random() < 0.5):
                golpes = [(0, a["dur"])]  # voces largas: el acorde entero sostenido
            else:
                golpes = []
                for c0 in range(0, a["dur"], 4):  # por compás dentro del acorde
                    pos = {int(i): p for i, p in enumerate(R["ataque_pos16"])}
                    n = max(1, round(r.gauss(R["golpes_por_compas"]["mediana"], 0.6)))
                    ps = {0} if c0 == 0 else set()
                    while len(ps) < n:
                        ps.add(elegir(r, pos))
                    for p in sorted(ps):
                        t = c0 + p / 4
                        if t < a["dur"]:
                            golpes.append((t, None))
                golpes = sorted(set(golpes))
                golpes = [(t, golpes[i + 1][0] - t if i + 1 < len(golpes) else a["dur"] - t) for i, (t, _) in enumerate(golpes)]
                durs = {float(k): w for k, w in R["duracion_negras"].items()}
                golpes = [(t, min(hueco, float(elegir(r, durs)))) for t, hueco in golpes]
            for t, d in golpes:
                vel = 78 + 6 * (t == 0) + r.randint(-5, 5)
                for k, n in enumerate(v):
                    notas.append((a["inicio"] + t, d, n, max(40, vel - 2 * k), 0))
        return notas

    def figura(self, P_pos, rango_ataques=(2, 4)):
        """Figura de 2–4 notas: posiciones en el compás (en semicorcheas) y contorno."""
        r = self.r
        n = r.randint(*rango_ataques)
        pos = {i: p for i, p in enumerate(P_pos)}
        ps = set()
        while len(ps) < n:
            ps.add(elegir(r, pos))
        contorno = [r.choice([-2, -1, 1, 2, 3]) for _ in range(n)]
        return sorted(ps), contorno

    def capa_linea(self, prog, voces, canal, zona):
        """Capa de encima (zona=arriba) o media (zona=medio). Notas del acorde (85 %) y de la escala."""
        r, P = self.r, self.P
        pos_fig, cont = self.figura(P["encima_ataque_pos16"])
        durs = {float(k): w for k, w in P["encima_duracion_negras"].items()}
        notas = []
        for c in range(8):
            a, v = next((a, v) for a, v in zip(prog, voces) if a["inicio"] <= c * 4 < a["inicio"] + a["dur"])
            raiz = (self.tonica + GRADOS[a["grado"]]) % 12
            clases = {(raiz + x) % 12 for x in TIPOS[a["tipo"]]}
            if zona == "arriba":
                lo, hi = v[-1] + 1, v[-1] + 16
            else:
                lo, hi = v[0] + 5, v[-1] - 1
                if hi - lo < 7:
                    lo, hi = v[-1] - 7, v[-1] + 5
            esc = [m for m in range(lo, hi + 1) if m % 12 in self.esc]
            del_acorde = [m for m in esc if m % 12 in clases] or esc
            cierre = c in (3, 7)
            fig = pos_fig if not cierre else sorted(set(pos_fig[:2] + [12]))
            i = len(del_acorde) // 2
            for k, p in enumerate(fig):
                paso = cont[k % len(cont)] * (-1 if (cierre and k > 0) else 1)
                i = max(0, min(len(del_acorde) - 1, i + paso)) if k else i
                nota = del_acorde[i]
                if 0 < k < len(fig) - 1 and r.random() < 0.12:  # nota de paso de la escala (12 % en P.P.)
                    vecinas = [m for m in esc if 0 < abs(m - nota) <= 2]
                    if vecinas:
                        nota = r.choice(vecinas)
                t = c * 4 + p / 4
                sig = c * 4 + (fig[k + 1] / 4 if k + 1 < len(fig) else 4)
                d = min(sig - t, float(elegir(r, durs)))
                if cierre and k == len(fig) - 1:
                    d = max(d, 1.0)
                vel = 88 + (6 if p % 4 == 0 else 0) + 2 * (c % 4) + r.randint(-6, 6)
                notas.append((t, max(0.2, d), nota, min(120, vel), canal))
        return notas

    def capa_ostinato(self, prog, voces):
        """Ostinato o arpegio: notas del acorde repetidas en corcheas o semicorcheas por encima. [REVISAR: patrón]"""
        r = self.r
        paso = r.choice([0.25, 0.5])
        tipo = r.choice(["octavas", "arpegio"])
        notas = []
        for a, v in zip(prog, voces):
            raiz = (self.tonica + GRADOS[a["grado"]]) % 12
            base = raiz + 12 * ((v[-1] - raiz) // 12) + 12
            tonos = [base, base + 12] if tipo == "octavas" else sorted({base + ((x % 12) if x < 12 else x - 12) for x in TIPOS[a["tipo"]]})[:4]
            orden = [0, 1] if tipo == "octavas" else list(range(len(tonos))) + list(range(len(tonos) - 2, 0, -1))
            t, k = 0.0, 0
            while t < a["dur"]:
                notas.append((a["inicio"] + t, paso * 0.9, tonos[orden[k % len(orden)]], 70 + (8 if t % 1 == 0 else 0) + r.randint(-4, 4), 3))
                t += paso
                k += 1
        return notas

    def capa_adorno(self, prog, voces):
        notas = []
        for c in (3, 7):
            a, v = next((a, v) for a, v in zip(prog, voces) if a["inicio"] <= c * 4 + 2 < a["inicio"] + a["dur"])
            raiz = (self.tonica + GRADOS[a["grado"]]) % 12
            tonos = sorted({m for m in range(v[-1] + 3, v[-1] + 20) if (m - raiz) % 12 in {x % 12 for x in TIPOS[a["tipo"]]}})[:3]
            for k, n in enumerate(reversed(tonos)):
                notas.append((c * 4 + 3 + k / 3, 1 / 3, n, 72 - 6 * k, 4))
        return notas

    # ------------------------------------------------------------------ opción
    def opcion(self, usadas):
        prog = self.progresion()
        voces, previo = [], None
        for a in prog:
            previo = self.voicing(a, previo)
            voces.append(previo)
        rec = self.receta(usadas)
        notas = self.capa_acordes(prog, voces, rec)
        if "encima" in rec:
            notas += self.capa_linea(prog, voces, 1, "arriba")
        if "media" in rec:
            notas += self.capa_linea(prog, voces, 2, "medio")
        if "arpegio / ostinato" in rec:
            notas += self.capa_ostinato(prog, voces)
        if "adorno" in rec:
            notas += self.capa_adorno(prog, voces)
        return {"progresion": prog, "voces": voces, "receta": sorted(rec), "notas": sorted(notas)}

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


def main(estilo, tonica, bpm, semilla, salida):
    mq = Maqueta(estilo, int(tonica), float(bpm), int(semilla))
    os.makedirs(salida, exist_ok=True)
    usadas = set()
    resumen = []
    for i in range(3):
        op = mq.opcion(usadas)
        usadas.add(frozenset(op["receta"]))
        archivo = f"opcion{i + 1}.mid"
        mq.escribir(op, os.path.join(salida, archivo), f"P.Midi {estilo} opción {i + 1}")
        ciclo = []
        for a in op["progresion"]:
            s = f'{a["grado"]}{"" if a["tipo"] in ("mayor",) else a["tipo"] if a["tipo"] != "menor" else "m"}'
            if not ciclo or ciclo[-1][0] != s:
                ciclo.append((s, a["dur"]))
        resumen.append({"archivo": archivo, "receta": op["receta"], "acordes": [f"{s} ({d}t)" for s, d in ciclo],
                        "notas": [[round(t, 4), round(d, 4), n, v, c] for t, d, n, v, c in op["notas"]]})
    json.dump({"estilo": estilo, "tonalidad": f"{NOMBRES[int(tonica)]} menor", "bpm": float(bpm), "opciones": resumen},
              open(os.path.join(salida, "caso.json"), "w", encoding="utf-8"), ensure_ascii=False)
    for o in resumen:
        print(o["archivo"], "|", " + ".join(o["receta"]), "|", " – ".join(o["acordes"][:8]))


if __name__ == "__main__":
    main(*sys.argv[1:6])
