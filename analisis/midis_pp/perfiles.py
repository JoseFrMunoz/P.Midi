#!/usr/bin/env python3
"""Perfiles por estilo para la lógica de P.Midi v2, medidos en los proyectos de P.P.

Además de lo que da agregado.py, mide lo que hace falta para generar:
- transiciones entre fundamentales (qué grado sigue a cuál), por modo;
- tipo de acorde según el grado (el iv suele ser m9, el bVI maj7...);
- largo del ciclo y ritmo armónico;
- voicing: notas distintas, abertura, registro, doblaje;
- recetas de capas: qué combinación de capas lleva cada proyecto;
- capa de encima: ataques, duraciones, intervalos, notas por compás.

Uso: python3 -I analisis/midis_pp/perfiles.py docs/analisis/midis_pp/proyectos.json docs/analisis/midis_pp/perfiles_estilo.json
"""
import collections
import json
import statistics as st
import sys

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


def norm(c):
    t = sum(c.values())
    return {k: round(v / t, 4) for k, v in c.most_common()} if t else {}


def cuart(xs):
    xs = sorted(xs)
    if not xs:
        return None
    if len(xs) < 4:
        return {"mediana": st.median(xs)}
    q = st.quantiles(xs, n=4)
    return {"p25": round(q[0], 2), "mediana": round(q[1], 2), "p75": round(q[2], 2)}


def por_raiz(acordes, hasta=32):
    t = []
    for a in acordes:
        if a["inicio"] >= hasta:
            break
        if t and t[-1]["grado"] == a["grado"]:
            t[-1]["tiempos"] += a["tiempos"]
            t[-1]["tipos"][a["tipo"]] += a["tiempos"]
        else:
            t.append({"grado": a["grado"], "tiempos": a["tiempos"], "tipos": collections.Counter({a["tipo"]: a["tiempos"]}), "a": a})
    return t


def ciclo(seq):
    for L in range(1, len(seq) + 1):
        if all(seq[i] == seq[i % L] for i in range(len(seq))):
            return L
    return len(seq)


def receta(p):
    """Capas del proyecto: bloque (acordes en un canal), voces (acorde repartido en canales de una nota),
    encima (línea por encima del acorde), media (línea dentro del registro del acorde), arpegio, adorno."""
    capas = set()
    pap = p["papeles"]
    if pap.get("acordes", 0) + pap.get("acordes parciales", 0) > 0:
        capas.add("bloque")
    if p["n_armonicos"] > pap.get("acordes", 0) + pap.get("acordes parciales", 0):
        capas.add("voces")
    for c in p["capas"]:
        if c["notas"] < 6:
            capas.add("adorno")
        elif c["papel"] == "arpegio" or (c["notas_por_compas"] >= 8 and c["pct_acorde"] >= 80):
            capas.add("arpegio / ostinato")
        elif c["pct_encima_acorde"] >= 50:
            capas.add("encima")
        else:
            capas.add("media")
    return tuple(sorted(capas))


def main(entrada, salida):
    P = json.load(open(entrada, encoding="utf-8"))
    out = {}
    for est in ("trap", "rage_synth", "piano_emocional"):
        sel = [p for p in P if estilo_de(p["carpeta"]) == est and p["acordes"]]
        r = {"proyectos": len(sel)}
        r["modo"] = norm(collections.Counter(p["modo"] for p in sel))
        r["bpm"] = cuart([p["bpm"] for p in sel])
        for modo in ("menor", "mayor"):
            sm = [p for p in sel if p["modo"] == modo]
            trans = collections.defaultdict(collections.Counter)
            inicio = collections.Counter()
            tipo_grado = collections.defaultdict(collections.Counter)
            largo = collections.Counter()
            for p in sm:
                t = por_raiz(p["acordes"])
                seq = [x["grado"] for x in t]
                if not seq:
                    continue
                L = ciclo(seq)
                largo[L] += 1
                inicio[seq[0]] += 1
                cic = seq[:L]
                for i in range(len(cic)):
                    trans[cic[i]][cic[(i + 1) % len(cic)]] += 1 if L > 1 else 0
                for x in t:
                    for k, v in x["tipos"].items():
                        tipo_grado[x["grado"]][k] += v
            r[f"{modo}_inicio"] = norm(inicio)
            r[f"{modo}_transiciones"] = {g: norm(c) for g, c in trans.items() if sum(c.values())}
            r[f"{modo}_tipo_por_grado"] = {g: norm(c) for g, c in tipo_grado.items()}
            r[f"{modo}_acordes_por_ciclo"] = norm(largo)
        dur = collections.Counter()
        for p in sel:
            for x in por_raiz(p["acordes"]):
                dur[min(x["tiempos"], 16)] += 1
        r["duracion_acorde_tiempos"] = norm(dur)
        ac = [a for p in sel for a in p["acordes"] if a["voz"]]
        r["voicing_notas_distintas"] = norm(collections.Counter(min(len({v % 12 for v in a["voz"]}), 6) for a in ac))
        r["voicing_abertura"] = cuart([a["span"] for a in ac if a["n_voz"] >= 2])
        r["voicing_grave"] = cuart([a["grave"] for a in ac])
        r["voicing_agudo"] = cuart([a["agudo"] for a in ac])
        r["voicing_doblaje"] = round(sum(1 for a in ac if len(a["voz"]) > len({v % 12 for v in a["voz"]})) / max(1, len(ac)), 3)
        r["recetas"] = norm(collections.Counter(" + ".join(receta(p)) for p in sel))
        capas_n = collections.Counter()
        for p in sel:
            for k in receta(p):
                capas_n[k] += 1
        r["capas_presencia"] = {k: round(v / len(sel), 3) for k, v in capas_n.most_common()}
        enc = [c for p in sel for c in p["capas"] if c["notas"] >= 6]
        pos = collections.Counter(x for c in enc for x in c["pos16"])
        r["encima_ataque_pos16"] = [round(pos[i] / max(1, sum(pos.values())), 4) for i in range(16)]
        durs = collections.Counter()
        for c in enc:
            for d in c["dur"]:
                durs[0.25 if d <= 0.26 else 0.5 if d <= 0.51 else 1 if d <= 1.01 else 2 if d <= 2.01 else 4] += 1
        r["encima_duracion_negras"] = norm(durs)
        inter = collections.Counter(max(-13, min(13, i)) for c in enc for i in c["intervalos"])
        r["encima_intervalos"] = norm(inter)
        r["encima_notas_por_compas"] = cuart([c["notas_por_compas"] for c in enc])
        r["encima_pct_acorde"] = cuart([c["pct_acorde"] for c in enc])
        out[est] = r
    with open(salida, "w", encoding="utf-8") as fh:
        json.dump(out, fh, ensure_ascii=False, indent=1)
    return out


if __name__ == "__main__":
    o = main(sys.argv[1], sys.argv[2])
    for est, r in o.items():
        print("=====", est, r["proyectos"], r["modo"], r["bpm"])
        print(" acordes por ciclo (menor):", r["menor_acordes_por_ciclo"])
        print(" duración acorde:", r["duracion_acorde_tiempos"])
        print(" inicio menor:", r["menor_inicio"])
        print(" transiciones menor:", {k: dict(list(v.items())[:4]) for k, v in r["menor_transiciones"].items()})
        print(" tipo por grado menor:", {k: dict(list(v.items())[:4]) for k, v in r["menor_tipo_por_grado"].items() if k in ("I", "IV", "V", "bVI", "bIII", "bVII", "II")})
        print(" recetas:", dict(list(r["recetas"].items())[:6]))
        print(" capas presencia:", r["capas_presencia"])
        print(" voicing:", r["voicing_notas_distintas"], r["voicing_abertura"], r["voicing_grave"], r["voicing_agudo"], r["voicing_doblaje"])
        print(" encima npc", r["encima_notas_por_compas"], "dur", r["encima_duracion_negras"])
