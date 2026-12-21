#!/usr/bin/env python3
"""Análisis de los MIDI de P.P. por proyecto (todas las capas juntas).

Un proyecto de FL reparte la música en canales: voces de acorde, acordes en bloque, líneas por encima,
ostinatos, adornos y bajo. Aquí se juntan para saber qué acordes suenan y qué hace cada capa con ellos.

1. Cada canal recibe un papel (inventario.py) y se marca como «armónico» si sostiene notas
   (acordes, acordes parciales o voces largas).
2. Por cada tiempo (negra) se juntan las notas armónicas que suenan (y el bajo, solo para la fundamental)
   y se nombra el acorde: fundamental relativa a la tónica del proyecto, tipo (tríada, quinta, sus, 7.ª,
   add9, 9.ª, 11.ª...) y nota más grave del voicing (inversión).
3. Los tiempos seguidos con el mismo acorde forman un tramo (ritmo armónico).
4. Cada capa no armónica se mide frente al acorde que suena: notas del acorde, de la escala o fuera de
   ella, intervalos, ritmo y velocity.

Uso: python3 -I analisis/midis_pp/analisis.py referencias/midis docs/analisis/midis_pp/inventario.json salida.json
"""
import collections
import json
import os
import statistics
import sys

import mido

ESC_MAYOR = [0, 2, 4, 5, 7, 9, 11]
ESC_MENOR = [0, 2, 3, 5, 7, 8, 10]
ROMANOS = ["I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"]

# Plantillas de acorde: intervalos desde la fundamental (clases de altura) -> nombre.
PLANTILLAS = [
    ((0, 4, 7), "mayor"), ((0, 3, 7), "menor"), ((0, 3, 6), "dim"), ((0, 4, 8), "aum"),
    ((0, 7), "quinta"), ((0, 2, 7), "sus2"), ((0, 5, 7), "sus4"),
    ((0, 4, 7, 11), "maj7"), ((0, 3, 7, 10), "m7"), ((0, 4, 7, 10), "7"), ((0, 3, 6, 10), "m7b5"),
    ((0, 3, 6, 9), "dim7"), ((0, 3, 7, 11), "m(maj7)"),
    ((0, 2, 4, 7), "add9"), ((0, 2, 3, 7), "madd9"), ((0, 4, 7, 9), "6"), ((0, 3, 7, 9), "m6"),
    ((0, 2, 4, 7, 11), "maj9"), ((0, 2, 3, 7, 10), "m9"), ((0, 2, 4, 7, 10), "9"),
    ((0, 3, 5, 7, 10), "m11"), ((0, 2, 3, 5, 7, 10), "m11"), ((0, 2, 4, 7, 9, 10), "13"), ((0, 4, 7, 9, 10), "13"),
    ((0, 4, 6, 7, 11), "maj7#11"), ((0, 2, 5, 7, 10), "9sus4"), ((0, 5, 7, 10), "7sus4"),
    ((0, 3, 7, 8), "m(b6)"), ((0, 1, 3, 7), "m(b9)"), ((0, 4, 7, 8), "mayor(b6)"),
]
FAMILIA = {  # para resumir: tipo -> familia de complejidad
    "quinta": "quinta", "mayor": "tríada", "menor": "tríada", "dim": "tríada", "aum": "tríada",
    "sus2": "sus", "sus4": "sus", "add9": "add9", "madd9": "add9", "6": "6.ª", "m6": "6.ª",
    "maj7": "7.ª", "m7": "7.ª", "7": "7.ª", "m7b5": "7.ª", "dim7": "7.ª", "m(maj7)": "7.ª", "7sus4": "7.ª",
    "maj9": "9.ª", "m9": "9.ª", "9": "9.ª", "9sus4": "9.ª", "m11": "11.ª", "13": "13.ª", "maj7#11": "11.ª",
    "m(b6)": "color", "m(b9)": "color", "mayor(b6)": "color",
}


def leer(ruta):
    m = mido.MidiFile(ruta)
    ppq = m.ticks_per_beat
    out = []
    for pista in m.tracks:
        t = 0
        on = {}
        for msg in pista:
            t += msg.time
            if msg.type == "note_on" and msg.velocity > 0:
                on.setdefault(msg.note, []).append((t, msg.velocity))
            elif msg.type in ("note_off", "note_on") and on.get(msg.note):
                ini, vel = on[msg.note].pop(0)
                out.append((ini / ppq, max(t - ini, 1) / ppq, msg.note, vel, ini))
    out.sort()
    return out, ppq


def nombrar(pcs, bajo, tonica):
    """Mejor acorde para un conjunto de clases (relativas a C). Devuelve (fundamental rel. tónica, tipo, fiel)."""
    pcs = set(pcs)
    if not pcs:
        return None
    mejor = None
    for raiz in pcs:
        rel = tuple(sorted((p - raiz) % 12 for p in pcs))
        for plantilla, tipo in PLANTILLAS:
            sp = set(plantilla)
            falta = sp - set(rel)
            faltan = len(falta)
            sobran = len(set(rel) - sp)
            # Se permite que falte la 5.ª (muy común en voicings) o, en acordes de 4+ notas, una nota más.
            permitido = (falta <= {7}) or (len(sp) >= 4 and faltan <= 1) or (len(sp) >= 5 and faltan <= 2 and 7 in falta)
            if faltan and not permitido:
                continue
            pena = 3 * sobran + 1.2 * faltan + (0 if raiz == bajo else 1.5) + 0.2 * len(sp) + (0.6 if rel == (0, 7) else 0)
            if mejor is None or pena < mejor[0]:
                mejor = (pena, (raiz - tonica) % 12, tipo, sobran == 0 and faltan == 0)
    if mejor is None:
        return ((min(pcs) - tonica) % 12, "otro", False)
    return mejor[1:]


def sonando(notas, t0, t1):
    """Notas que suenan al menos 1/3 del intervalo [t0, t1)."""
    r = []
    for ini, dur, alt, vel, _ in notas:
        solape = min(ini + dur, t1) - max(ini, t0)
        if solape >= (t1 - t0) / 3:
            r.append(alt)
    return r


def analizar_proyecto(base, p):
    canales = {}
    for c in p["canales"]:
        if "notas" not in c:
            continue
        notas, ppq = leer(os.path.join(base, p["carpeta"], c["archivo"]))
        c["_notas"] = notas
        c["_ppq"] = ppq
        armonico = c["papel"] in ("acordes", "acordes parciales") or (
            c["papel"] == "melodía" and c["dur_mediana_negras"] >= 2 and c["notas"] <= 48)
        c["armonico"] = armonico and c["papel"] != "bajo"
        canales[c["archivo"]] = c
    if not canales:
        return None
    ton, modo = p["tonica"], p["modo"]
    # Mayor o relativa menor: el nombre de la carpeta a veces da la relativa. Gana la tonalidad cuya
    # tríada de tónica pesa más (por duración, en todas las capas menos el bajo, y el bajo en la fundamental).
    peso = collections.Counter()
    for c in canales.values():
        for ini, dur, alt, vel, _ in c["_notas"]:
            peso[alt % 12] += dur * (1.5 if c["papel"] == "bajo" else 1.0)
    def fuerza_tonica(t, m):
        tri = [t, (t + (3 if m == "menor" else 4)) % 12, (t + 7) % 12]
        return 1.6 * peso[t] + peso[tri[1]] + 0.8 * peso[tri[2]]
    # Krumhansl-Kessler: correlación del perfil de duraciones con las 24 tonalidades.
    KK_MAY = [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88]
    KK_MEN = [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]
    def corr(t, m):
        perfil = KK_MEN if m == "menor" else KK_MAY
        x = [peso[(t + i) % 12] for i in range(12)]
        mx, my = statistics.mean(x), statistics.mean(perfil)
        num = sum((a - mx) * (b - my) for a, b in zip(x, perfil))
        den = (sum((a - mx) ** 2 for a in x) * sum((b - my) ** 2 for b in perfil)) ** 0.5
        return num / den if den else 0
    candidatas = sorted(((corr(t, m) + 0.02 * fuerza_tonica(t, m) / max(1e-9, sum(peso.values())), t, m)
                         for t in range(12) for m in ("mayor", "menor")), reverse=True)
    mejor = candidatas[0]
    propia = next(c for c in candidatas if c[1] == ton and c[2] == modo)
    tonalidad_corregida = False
    # La tonalidad que puso P.P. manda; solo se corrige la que detectó P.MidiExtractor.
    if p.get("escala_detectada") and mejor[0] - propia[0] > 0.05:
        ton, modo = mejor[1], mejor[2]
        tonalidad_corregida = True
    esc = [(ton + i) % 12 for i in (ESC_MENOR if modo == "menor" else ESC_MAYOR)]
    largo = max(max(n[0] + n[1] for n in c["_notas"]) for c in canales.values())
    tiempos = int(min(64, max(4, round(largo))))  # hasta 16 compases

    arm = [n for c in canales.values() if c["armonico"] for n in c["_notas"]]
    baj = [n for c in canales.values() if c["papel"] == "bajo" for n in c["_notas"]]
    if not arm:  # sin capa armónica: se usa todo menos el bajo
        arm = [n for c in canales.values() if c["papel"] != "bajo" for n in c["_notas"]]

    # Acorde por medio compás: cada nota pesa lo que dura dentro de la ventana (las de capas armónicas
    # pesan el doble); se quedan las clases con al menos el 30 % del peso de la más fuerte. Así las notas
    # de paso cortas no cambian el acorde y los arpegios suman sus notas.
    otras = [n for c in canales.values() if not c["armonico"] and c["papel"] != "bajo" for n in c["_notas"]]
    VENT = 2
    por_ventana = []
    for b in range(0, tiempos, VENT):
        peso = collections.Counter()
        for lista, f in ((arm, 1.0), (otras, 0.5)):
            for ini, dur, alt, vel, _ in lista:
                sol = min(ini + dur, b + VENT) - max(ini, b)
                if sol > 0:
                    peso[alt % 12] += f * sol
        if not peso:
            por_ventana.append(None)
            continue
        mx = max(peso.values())
        pcs = {pc for pc, w in peso.items() if w >= 0.3 * mx}
        bj = sonando(baj, b, b + VENT)
        if bj:
            pcs.add(min(bj) % 12)
        voz = sorted(set(sonando(arm, b, b + VENT))) or sorted({a for _, _, a, _, _ in arm if False})
        if not voz:
            voz = sorted({alt for ini, dur, alt, vel, _ in otras if min(ini + dur, b + VENT) - max(ini, b) > 0.25 * VENT})
        bajo = (min(bj) if bj else (min(voz) if voz else min(pcs))) % 12
        raiz, tipo, fiel = nombrar(pcs, bajo, ton)
        x = {"raiz": raiz, "tipo": tipo, "fiel": fiel, "bajo_rel": (bajo - ton) % 12, "voz": voz, "n_voz": len(voz),
             "span": (voz[-1] - voz[0]) if voz else 0, "grave": voz[0] if voz else None, "agudo": voz[-1] if voz else 0}
        por_ventana.append(x)
    por_tiempo = [por_ventana[min(len(por_ventana) - 1, b // VENT)] for b in range(tiempos)]

    # Tramos (ritmo armónico).
    tramos = []
    for b, x in enumerate(por_tiempo):  # tiempos (negras)
        clave = None if x is None else (x["raiz"], x["tipo"])
        if tramos and tramos[-1]["clave"] == clave:
            tramos[-1]["tiempos"] += 1
        else:
            tramos.append({"clave": clave, "inicio": b, "tiempos": 1, "x": x})
    acordes = [t for t in tramos if t["clave"]]

    # Capas no armónicas frente al acorde.
    capas = []
    for c in canales.values():
        if c["armonico"] or c["papel"] == "bajo":
            continue
        notas = c["_notas"]
        en_ac = en_esc = fuera = 0
        sobre = 0
        for ini, dur, alt, vel, _ in notas:
            x = por_tiempo[int(ini)] if int(ini) < len(por_tiempo) else None
            pc = alt % 12
            if x and (pc - ton - x["raiz"]) % 12 in _intervalos(x["tipo"]):
                en_ac += 1
            elif pc in esc:
                en_esc += 1
            else:
                fuera += 1
            if x and alt > x["agudo"]:
                sobre += 1
        n = len(notas)
        alturas = [a for _, _, a, _, _ in notas]
        mono = [notas[0]]
        for q in notas[1:]:
            if q[0] - mono[-1][0] >= 1 / 16:
                mono.append(q)
        inter = [b[2] - a[2] for a, b in zip(mono, mono[1:])]
        pos16 = [int(round((q[0] % 4) * 4)) % 16 for q in mono]
        capas.append({
            "canal": c["canal"], "papel": c["papel"], "papel_nombre": c["papel_nombre"], "notas": n,
            "pct_acorde": round(100 * en_ac / n, 1), "pct_escala": round(100 * en_esc / n, 1), "pct_fuera": round(100 * fuera / n, 1),
            "pct_encima_acorde": round(100 * sobre / n, 1),
            "intervalos": inter, "pos16": pos16, "dur": [round(q[1], 3) for q in mono],
            "registro_mediana": statistics.median(alturas), "notas_por_compas": round(len(mono) / max(1, tiempos / 4), 2),
        })

    # Timing y velocity de todo el proyecto.
    todas = [n for c in canales.values() for n in c["_notas"]]
    ppq = next(iter(canales.values()))["_ppq"]
    en_rejilla = sum(1 for n in todas if n[4] % (ppq // 4) == 0) / len(todas)
    vel_por_canal = [statistics.pstdev([n[3] for n in c["_notas"]]) for c in canales.values() if len(c["_notas"]) > 3]
    off8 = [n for n in todas if (n[4] % (ppq // 2)) != 0 and (n[4] % (ppq // 4)) == 0]

    return {
        "carpeta": p["carpeta"], "bpm": p["bpm"], "modo": modo, "tonica": ton, "tonalidad_corregida": tonalidad_corregida, "escala_detectada": bool(p.get("escala_detectada")), "tiempos": tiempos,
        "n_canales": len(canales), "n_armonicos": sum(1 for c in canales.values() if c["armonico"]),
        "papeles": collections.Counter(c["papel"] for c in canales.values()),
        "acordes": [{"grado": ROMANOS[t["clave"][0]], "tipo": t["clave"][1], "familia": FAMILIA.get(t["clave"][1], "otro"),
                     "tiempos": t["tiempos"], "inicio": t["inicio"], "fiel": t["x"]["fiel"],
                     "inversion": t["x"]["bajo_rel"] != t["clave"][0], "n_voz": t["x"]["n_voz"], "span": t["x"]["span"],
                     "grave": t["x"]["grave"], "agudo": t["x"]["agudo"], "voz": t["x"]["voz"]} for t in acordes],
        "pct_silencio_armonico": round(100 * sum(1 for x in por_tiempo if x is None) / tiempos, 1),
        "capas": capas,
        "pct_en_rejilla_16": round(100 * en_rejilla, 1),
        "desvio_velocity_medio": round(statistics.mean(vel_por_canal), 2) if vel_por_canal else None,
        "pct_semicorchea_debil": round(100 * len(off8) / len(todas), 1),
    }


def _intervalos(tipo):
    for plantilla, t in PLANTILLAS:
        if t == tipo:
            return set(plantilla)
    return set()


def detectadas(base):
    """Carpetas cuya tonalidad detectó P.MidiExtractor (marcadas «(escala detectada)» en su informe)."""
    r = set()
    for f in os.listdir(base):
        if f.startswith("informe") and f.endswith(".txt"):
            for linea in open(os.path.join(base, f), encoding="utf-8"):
                if "(escala detectada)" in linea and linea.startswith("✓ "):
                    r.add(linea[2:].split(" (escala detectada)")[0].strip())
    return r


def main(base, inventario, salida):
    proyectos = json.load(open(inventario, encoding="utf-8"))
    det = detectadas(base)
    for p in proyectos:
        p["escala_detectada"] = p["carpeta"].strip() in det
    out = []
    for p in proyectos:
        r = analizar_proyecto(base, p)
        if r:
            out.append(r)
    with open(salida, "w", encoding="utf-8") as fh:
        json.dump(out, fh, ensure_ascii=False)
    print(f"{len(out)} proyectos analizados")


if __name__ == "__main__":
    main(*sys.argv[1:4])
