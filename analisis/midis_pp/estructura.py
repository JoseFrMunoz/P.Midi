#!/usr/bin/env python3
"""Estructura 4 + 4 de los MIDI de P.P.: el patrón de 8 compases como copia con variaciones del de 4.

Para cada canal de 8 compases compara los compases 1–4 (A) con los 5–8 (A′):
- si A′ es copia exacta de A;
- qué compases cambian (compás k frente a k+4);
- cómo cambian: vacío, transporte, mismo ritmo con otras notas, mismas notas con otro ritmo,
  notas añadidas, notas quitadas u otro cambio.
Y a nivel de proyecto (todas las capas menos el bajo), compara la armonía de A y A′ compás a compás:
mismo acorde, mismo acorde con otro color (otra extensión), u otro acorde.
Además mira cómo se reparte la armonía dentro de los 4 compases.

Uso: python3 -I analisis/midis_pp/estructura.py referencias/midis docs/analisis/midis_pp/inventario.json \
        docs/analisis/midis_pp/proyectos.json docs/analisis/midis_pp/estructura.json
"""
import collections
import json
import os
import statistics as st
import sys

import mido

ESTILOS = {
    "rage_synth": ["rage", "synth", "ken carson", "alien", "toxic", "vicious", "envy", "swag", "bouncy"],
    "piano_emocional": ["piano", "sad", "cry", "emotional", "melancol", "drake", "keys"],
}


def estilo_de(carpeta):
    c = carpeta.lower()
    for e, ps in ESTILOS.items():
        if any(w in c for w in ps):
            return e
    return "trap"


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
                on.setdefault(msg.note, []).append(t)
            elif msg.type in ("note_off", "note_on") and on.get(msg.note):
                ini = on[msg.note].pop(0)
                out.append((ini / ppq, (t - ini) / ppq, msg.note))
    return sorted(out)


def compas(notas, k):
    """Notas que empiezan en el compás k, como (semicorchea dentro del compás, altura)."""
    return sorted((int(round((t - 4 * k) * 4)), n) for t, d, n in notas if 4 * k <= t < 4 * k + 4 - 1e-6)


def tipo_cambio(a, b):
    if a == b:
        return None
    if not a or not b:
        return "uno vacío"
    ra, rb = [x[0] for x in a], [x[0] for x in b]
    pa, pb = sorted(x[1] for x in a), sorted(x[1] for x in b)
    if ra == rb:
        difs = {y[1] - x[1] for x, y in zip(a, b)}
        if len(difs) == 1:
            return "transporte"
        return "mismo ritmo, otras notas"
    if pa == pb:
        return "mismas notas, otro ritmo"
    sa, sb = set(a), set(b)
    if sa < sb:
        return "añade notas"
    if sb < sa:
        return "quita notas"
    comunes = len(sa & sb) / max(len(sa | sb), 1)
    return "cambio parcial" if comunes >= 0.5 else "otro"


def main(base, inventario, proyectos, salida):
    inv = json.load(open(inventario, encoding="utf-8"))
    pro = {p["carpeta"]: p for p in json.load(open(proyectos, encoding="utf-8"))}
    R = collections.defaultdict(lambda: {
        "canales_8": 0, "copia_exacta": 0, "compases_distintos": collections.Counter(), "n_distintos": collections.Counter(),
        "tipos": collections.Counter(), "bucle_interno": collections.Counter(), "papel_copia": collections.Counter(),
        "papel_total": collections.Counter(), "arm_proyectos": 0, "arm_igual": 0, "arm_compas": collections.Counter(),
        "arm_tipo": collections.Counter(), "arm_acordes_en_4": collections.Counter(), "arm_cambios_por_compas": collections.Counter(),
        "arm_ultimo_compas": collections.Counter()})
    for p in inv:
        est = estilo_de(p["carpeta"])
        for c in p["canales"]:
            if "compases" not in c or not (7.5 <= c["compases"] <= 8.6) or c["papel"] == "bajo":
                continue
            notas = leer(os.path.join(base, p["carpeta"], c["archivo"]))
            if len(notas) < 4:
                continue
            for e in (est, "todos"):
                r = R[e]
                r["canales_8"] += 1
                r["papel_total"][c["papel"]] += 1
            difs = []
            for k in range(4):
                tc = tipo_cambio(compas(notas, k), compas(notas, k + 4))
                if tc:
                    difs.append((k, tc))
            # ¿El patrón de 4 ya repite algo dentro? (bucle de 1 o 2 compases)
            A = [compas(notas, k) for k in range(4)]
            interno = "1 compás" if A[0] == A[1] == A[2] == A[3] else "2 compases" if (A[0] == A[2] and A[1] == A[3]) else "4 compases"
            for e in (est, "todos"):
                r = R[e]
                r["bucle_interno"][interno] += 1
                r["n_distintos"][len(difs)] += 1
                if not difs:
                    r["copia_exacta"] += 1
                    r["papel_copia"][c["papel"]] += 1
                for k, tc in difs:
                    r["compases_distintos"][k + 5] += 1
                    r["tipos"][tc] += 1

        # Armonía del proyecto: acorde por compás (el que más suena) en A y en A′.
        q = pro.get(p["carpeta"])
        if not q or not q["acordes"] or q["tiempos"] < 32:
            continue
        por_compas = []
        for k in range(8):
            peso = collections.Counter()
            for a in q["acordes"]:
                sol = min(a["inicio"] + a["tiempos"], 4 * k + 4) - max(a["inicio"], 4 * k)
                if sol > 0:
                    peso[(a["grado"], a["tipo"])] += sol
            por_compas.append(peso.most_common(1)[0][0] if peso else None)
        cambios_compas = []  # cuántos acordes distintos (por fundamental) hay dentro de cada compás
        for k in range(4):
            raices = {a["grado"] for a in q["acordes"] if a["inicio"] < 4 * k + 4 and a["inicio"] + a["tiempos"] > 4 * k}
            cambios_compas.append(len(raices))
        for e in (est, "todos"):
            r = R[e]
            r["arm_proyectos"] += 1
            iguales = all(por_compas[k] == por_compas[k + 4] for k in range(4))
            r["arm_igual"] += iguales
            r["arm_acordes_en_4"][len({x[0] for x in por_compas[:4] if x})] += 1
            for n in cambios_compas:
                r["arm_cambios_por_compas"][n] += 1
            for k in range(4):
                a, b = por_compas[k], por_compas[k + 4]
                if a != b:
                    r["arm_compas"][k + 5] += 1
                    r["arm_tipo"]["otro color (misma fundamental)" if a and b and a[0] == b[0] else "otro acorde"] += 1
            r["arm_ultimo_compas"]["igual" if por_compas[3] == por_compas[7] else "otro color" if por_compas[3] and por_compas[7] and por_compas[3][0] == por_compas[7][0] else "otro acorde"] += 1

    out = {}
    for e, r in R.items():
        n = max(1, r["canales_8"])
        nd = sum(v for k, v in r["n_distintos"].items() if k)
        npj = max(1, r["arm_proyectos"])
        out[e] = {
            "canales_8_compases": r["canales_8"],
            "pct_copia_exacta": round(100 * r["copia_exacta"] / n, 1),
            "compases_que_cambian_en_A_prima": {k: round(100 * v / max(1, nd), 1) for k, v in sorted(r["compases_distintos"].items())},
            "cuantos_compases_cambian": {k: round(100 * v / n, 1) for k, v in sorted(r["n_distintos"].items())},
            "como_cambian": {k: round(100 * v / max(1, sum(r["tipos"].values())), 1) for k, v in r["tipos"].most_common()},
            "bucle_dentro_de_los_4": {k: round(100 * v / n, 1) for k, v in r["bucle_interno"].most_common()},
            "copia_exacta_por_papel": {k: round(100 * r["papel_copia"][k] / v, 1) for k, v in r["papel_total"].most_common()},
            "armonia_proyectos": r["arm_proyectos"],
            "armonia_A_prima_igual": round(100 * r["arm_igual"] / npj, 1),
            "armonia_compases_que_cambian": {k: round(100 * v / npj, 1) for k, v in sorted(r["arm_compas"].items())},
            "armonia_como_cambia": {k: round(100 * v / max(1, sum(r["arm_tipo"].values())), 1) for k, v in r["arm_tipo"].most_common()},
            "armonia_compas_8_frente_al_4": {k: round(100 * v / npj, 1) for k, v in r["arm_ultimo_compas"].most_common()},
            "acordes_distintos_en_los_4": {k: round(100 * v / npj, 1) for k, v in sorted(r["arm_acordes_en_4"].items())},
            "acordes_por_compas": {k: round(100 * v / max(1, sum(r["arm_cambios_por_compas"].values())), 1) for k, v in sorted(r["arm_cambios_por_compas"].items())},
        }
    with open(salida, "w", encoding="utf-8") as fh:
        json.dump(out, fh, ensure_ascii=False, indent=1)
    return out


if __name__ == "__main__":
    o = main(*sys.argv[1:5])
    for e in ("todos", "trap", "rage_synth", "piano_emocional"):
        print("=====", e)
        for k, v in o[e].items():
            print("  ", k, ":", v)
