#!/usr/bin/env python3
"""Detalle de la estructura 4 + 4: patrón de 4 compases (acordes por compás), qué cambia en A′ y transportes.

Uso: python3 -I analisis/midis_pp/estructura_detalle.py referencias/midis docs/analisis/midis_pp/inventario.json \
        docs/analisis/midis_pp/proyectos.json docs/analisis/midis_pp/estructura_detalle.json
"""
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from estructura import compas, estilo_de, leer  # noqa: E402


def acorde_por_compas(q):
    out = []
    for k in range(8):
        peso = collections.Counter()
        for a in q["acordes"]:
            sol = min(a["inicio"] + a["tiempos"], 4 * k + 4) - max(a["inicio"], 4 * k)
            if sol > 0:
                peso[(a["grado"], a["tipo"])] += sol
        out.append(peso.most_common(1)[0][0] if peso else None)
    return out


def main(base, inventario, proyectos, salida):
    inv = json.load(open(inventario, encoding="utf-8"))
    pro = {p["carpeta"]: p for p in json.load(open(proyectos, encoding="utf-8"))}
    R = collections.defaultdict(lambda: {"forma_A": collections.Counter(), "cambio_8": collections.Counter(),
                                         "cambio_5_7": collections.Counter(), "transporte": collections.Counter(),
                                         "forma_A_prima": collections.Counter(), "n": 0})
    for p in inv:
        est = estilo_de(p["carpeta"])
        q = pro.get(p["carpeta"])
        if q and q["acordes"] and q["tiempos"] >= 32:
            pc = acorde_por_compas(q)
            if all(pc):
                # Forma del patrón de 4 por fundamentales: letras por orden de aparición (AABB, ABAB, ABCB...).
                letras, mapa = [], {}
                for g, _ in pc[:4]:
                    mapa.setdefault(g, "ABCD"[len(mapa)])
                    letras.append(mapa[g])
                forma = "".join(letras)
                # A′ frente a A, compás a compás: «=» igual, «c» otro color, «x» otro acorde.
                fa = "".join("=" if pc[k] == pc[k + 4] else "c" if pc[k][0] == pc[k + 4][0] else "x" for k in range(4))
                for e in (est, "todos"):
                    r = R[e]
                    r["n"] += 1
                    r["forma_A"][forma] += 1
                    r["forma_A_prima"][fa] += 1
                    if pc[3] != pc[7]:
                        r["cambio_8"][f"{pc[3][0]} → {pc[7][0]}" if pc[3][0] != pc[7][0] else f"{pc[3][0]}: {pc[3][1]} → {pc[7][1]}"] += 1
                    for k in range(3):
                        if pc[k][0] != pc[k + 4][0]:
                            r["cambio_5_7"][f"{pc[k][0]} → {pc[k + 4][0]}"] += 1
        for c in p["canales"]:
            if "compases" not in c or not (7.5 <= c["compases"] <= 8.6) or c["papel"] == "bajo":
                continue
            notas = leer(os.path.join(base, p["carpeta"], c["archivo"]))
            for k in range(4):
                a, b = compas(notas, k), compas(notas, k + 4)
                if a and b and a != b and [x[0] for x in a] == [x[0] for x in b]:
                    difs = {y[1] - x[1] for x, y in zip(a, b)}
                    if len(difs) == 1:
                        for e in (est, "todos"):
                            R[e]["transporte"][next(iter(difs))] += 1
    out = {}
    for e, r in R.items():
        n = max(1, r["n"])
        pct = lambda c, t: {k: round(100 * v / max(1, t), 1) for k, v in c.most_common(14)}
        out[e] = {"proyectos": r["n"], "forma_del_patron_de_4": pct(r["forma_A"], n),
                  "A_prima_compas_a_compas": pct(r["forma_A_prima"], n),
                  "compas_8_cuando_cambia": pct(r["cambio_8"], sum(r["cambio_8"].values())),
                  "compases_5_7_cuando_cambian": pct(r["cambio_5_7"], sum(r["cambio_5_7"].values())),
                  "transportes_semitonos": pct(r["transporte"], sum(r["transporte"].values()))}
    with open(salida, "w", encoding="utf-8") as fh:
        json.dump(out, fh, ensure_ascii=False, indent=1)
    return out


if __name__ == "__main__":
    o = main(*sys.argv[1:5])
    for e in ("todos", "trap", "rage_synth", "piano_emocional"):
        print("=====", e, o[e]["proyectos"])
        for k, v in o[e].items():
            if k != "proyectos":
                print("  ", k, ":", v)
