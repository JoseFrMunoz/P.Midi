#!/usr/bin/env python3
"""Resumen de los MIDI de P.P.: lo que se repite en sus proyectos (reglas) y cuánto varía.

Uso: python3 -I analisis/midis_pp/agregado.py docs/analisis/midis_pp/proyectos.json docs/analisis/midis_pp/resumen.json
"""
import collections
import json
import statistics as st
import sys

ESTILOS = [  # etiqueta por palabras del nombre del proyecto (orientativo)
    ("rage / synth", ["rage", "synth", "ken carson", "alien", "toxic", "vicious", "envy", "swag", "bouncy"]),
    ("piano / emocional", ["piano", "sad", "cry", "emotional", "melancol", "drake", "keys"]),
    ("jersey / drill", ["drill", "jersey"]),
]


def pct(c, total):
    return {k: round(100 * v / total, 1) for k, v in c.most_common()}


def cuartiles(xs):
    xs = sorted(xs)
    if len(xs) < 4:
        return {"mediana": st.median(xs) if xs else None}
    q = st.quantiles(xs, n=4)
    return {"p25": round(q[0], 2), "mediana": round(q[1], 2), "p75": round(q[2], 2), "min": xs[0], "max": xs[-1]}


def progresion(acordes, max_tiempos=32):
    """Grados de los 8 primeros compases, sin repetir seguidos."""
    seq = []
    for a in acordes:
        if a["inicio"] >= max_tiempos:
            break
        g = a["grado"] + ("m" if a["tipo"] in ("menor", "m7", "m9", "m11", "madd9", "m6", "m7b5", "m(b6)", "m(b9)") else "")
        if not seq or seq[-1] != g:
            seq.append(g)
    return seq


def bucle(seq):
    """Largo del ciclo de la progresión (en acordes)."""
    for L in range(1, len(seq) + 1):
        if all(seq[i] == seq[i % L] for i in range(len(seq))):
            return L
    return len(seq)


def main(entrada, salida):
    P = json.load(open(entrada, encoding="utf-8"))
    r = {"proyectos": len(P)}
    r["modo"] = dict(collections.Counter(p["modo"] for p in P))
    r["bpm"] = cuartiles([p["bpm"] for p in P])

    for modo in ("menor", "mayor", None):
        sel = [p for p in P if modo is None or p["modo"] == modo]
        clave = modo or "todos"
        tipo_t = collections.Counter()
        fam_t = collections.Counter()
        grado_t = collections.Counter()
        tot = 0
        for p in sel:
            for a in p["acordes"]:
                tipo_t[a["tipo"]] += a["tiempos"]
                fam_t[a["familia"]] += a["tiempos"]
                grado_t[a["grado"]] += a["tiempos"]
                tot += a["tiempos"]
        r[f"tipos_{clave}"] = pct(tipo_t, tot)
        r[f"familias_{clave}"] = pct(fam_t, tot)
        r[f"grados_{clave}"] = pct(grado_t, tot)
        progs = collections.Counter(" – ".join(progresion(p["acordes"])[:4]) for p in sel if p["acordes"])
        r[f"progresiones_{clave}"] = progs.most_common(25)
        r[f"acordes_distintos_{clave}"] = cuartiles([len({(a["grado"], a["familia"]) for a in p["acordes"] if a["inicio"] < 32}) for p in sel if p["acordes"]])
        r[f"bucle_acordes_{clave}"] = dict(collections.Counter(bucle(progresion(p["acordes"])) for p in sel if p["acordes"]))

    # Por fundamental: los tramos seguidos con la misma fundamental (m9 -> m11...) son el mismo acorde.
    def por_raiz(acordes):
        t = []
        for a in acordes:
            if t and t[-1]["grado"] == a["grado"]:
                t[-1]["tiempos"] += a["tiempos"]
            else:
                t.append({"grado": a["grado"], "tiempos": a["tiempos"], "inicio": a["inicio"]})
        return t
    for modo in ("menor", "mayor"):
        sel = [p for p in P if p["modo"] == modo and p["acordes"]]
        progs = collections.Counter()
        largos = collections.Counter()
        for p in sel:
            t = [x for x in por_raiz(p["acordes"]) if x["inicio"] < 32]
            seq = [x["grado"] for x in t]
            L = bucle(seq)
            progs[" – ".join(seq[:L])] += 1
            largos[L] += 1
        r[f"progresiones_raiz_{modo}"] = progs.most_common(30)
        r[f"acordes_en_ciclo_{modo}"] = dict(sorted(largos.items()))
    dr = [x["tiempos"] for p in P for x in por_raiz(p["acordes"])]
    r["ritmo_armonico_raiz_tiempos"] = pct(collections.Counter(min(d, 32) for d in dr), len(dr))
    for etiqueta, palabras in ESTILOS + [("otro trap / rap", None)]:
        sel = [p for p in P if (palabras and any(w in p["carpeta"].lower() for w in palabras)) or
               (palabras is None and not any(any(w in p["carpeta"].lower() for w in ps) for _, ps in ESTILOS))]
        fam = collections.Counter()
        for p in sel:
            for a in p["acordes"]:
                fam[a["familia"]] += a["tiempos"]
        r[f"familias_estilo_{etiqueta}"] = {"proyectos": len(sel), **pct(fam, max(1, sum(fam.values())))}

    dur = [a["tiempos"] for p in P for a in p["acordes"]]
    r["ritmo_armonico_tiempos"] = pct(collections.Counter(min(d, 16) for d in dur), len(dur))
    r["voicing_notas"] = pct(collections.Counter(min(a["n_voz"], 8) for p in P for a in p["acordes"]), sum(1 for p in P for a in p["acordes"]))
    r["voicing_span"] = cuartiles([a["span"] for p in P for a in p["acordes"] if a["n_voz"] >= 2])
    r["voicing_grave"] = cuartiles([a["grave"] for p in P for a in p["acordes"] if a["grave"] is not None])
    r["voicing_agudo"] = cuartiles([a["agudo"] for p in P for a in p["acordes"] if a["agudo"]])
    r["pct_inversiones"] = round(100 * sum(a["inversion"] for p in P for a in p["acordes"]) / max(1, sum(len(p["acordes"]) for p in P)), 1)
    r["pct_silencio_armonico"] = cuartiles([p["pct_silencio_armonico"] for p in P])

    r["canales_por_proyecto"] = cuartiles([p["n_canales"] for p in P])
    r["armonicos_por_proyecto"] = cuartiles([p["n_armonicos"] for p in P])
    papeles = collections.Counter()
    for p in P:
        papeles.update(p["papeles"])
    r["papeles"] = dict(papeles)

    capas = [c for p in P for c in p["capas"] if c["notas"] >= 6]
    r["capas_n"] = len(capas)
    r["capas_pct_acorde"] = cuartiles([c["pct_acorde"] for c in capas])
    r["capas_pct_escala"] = cuartiles([c["pct_escala"] for c in capas])
    r["capas_pct_fuera"] = cuartiles([c["pct_fuera"] for c in capas])
    r["capas_pct_encima"] = cuartiles([c["pct_encima_acorde"] for c in capas])
    r["capas_notas_por_compas"] = cuartiles([c["notas_por_compas"] for c in capas])
    inter = collections.Counter()
    for c in capas:
        for i in c["intervalos"]:
            a = abs(i)
            inter["repetir" if a == 0 else "1-2" if a <= 2 else "3-4" if a <= 4 else "5 y 7" if a in (5, 7) else "octava+" if a >= 12 else "otros"] += 1
    r["capas_intervalos"] = pct(inter, sum(inter.values()))
    pos = collections.Counter(x for c in capas for x in c["pos16"])
    r["capas_ataque_pos16"] = [round(100 * pos[i] / max(1, sum(pos.values())), 1) for i in range(16)]
    durs = collections.Counter()
    for c in capas:
        for d in c["dur"]:
            durs["≤1/16" if d <= 0.26 else "1/8" if d <= 0.51 else "1/4" if d <= 1.01 else "1/2" if d <= 2.01 else "más"] += 1
    r["capas_duraciones"] = pct(durs, sum(durs.values()))

    r["pct_en_rejilla_16"] = cuartiles([p["pct_en_rejilla_16"] for p in P])
    r["desvio_velocity"] = cuartiles([p["desvio_velocity_medio"] for p in P if p["desvio_velocity_medio"] is not None])
    r["estilos_por_nombre"] = dict(collections.Counter(next((e for e, ps in ESTILOS if any(w in p["carpeta"].lower() for w in ps)), "otro trap / rap") for p in P))

    with open(salida, "w", encoding="utf-8") as fh:
        json.dump(r, fh, ensure_ascii=False, indent=1)
    return r


if __name__ == "__main__":
    r = main(sys.argv[1], sys.argv[2])
    for k, v in r.items():
        print(k, ":", v if not isinstance(v, list) else v[:15])
