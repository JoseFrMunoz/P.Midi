"""htdemucs vs htdemucs_ft en los mismos temas -> compara_ft.json
Mide cuánto cambian tonalidad, acordes por compás, melodía (F1 entre transcripciones) y estadísticas clave."""
import json, glob, os
import numpy as np

def f1(a, b, tol=1):
    """a, b: secuencias [slot, dur, grado, midi, ...]; nota igual si misma altura y ataque a ±tol semicorcheas."""
    used = set(); tp = 0
    for x in a:
        for j, y in enumerate(b):
            if j not in used and y[3] == x[3] and abs(y[0] - x[0]) <= tol:
                used.add(j); tp += 1; break
    p = tp / max(len(b), 1); r = tp / max(len(a), 1)
    return 2 * p * r / max(p + r, 1e-9)

def sk(seq):
    s = [x for x in seq]; out = []
    for x in s:
        if out and out[-1][3] == x[3] and x[0] - out[-1][0] <= 2:
            continue
        out.append(x)
    iv = np.abs(np.diff([x[3] for x in out])) if len(out) > 1 else np.array([0])
    return {"rep": float((iv == 0).mean()), "paso": float(((iv >= 1) & (iv <= 2)).mean()), "terceras": float(((iv == 3) | (iv == 4)).mean()),
            "salto": float((iv >= 5).mean()), "notas": len(out)}

res = {}
for f in sorted(glob.glob("metricas_ft/*.json")):
    t = os.path.basename(f)[:-5]
    if not os.path.exists(f"metricas/{t}.json"):
        continue
    a = json.load(open(f"metricas/{t}.json")); b = json.load(open(f))
    sa, sb = a["melodia"].get("secuencia", []), b["melodia"].get("secuencia", [])
    pa = a["progresion_por_compas"]; pb = b["progresion_por_compas"]; n = min(len(pa), len(pb))
    ka, kb = sk(sa), sk(sb)
    res[t] = {"tonalidad": [a["tonalidad"], b["tonalidad"]], "tonalidad_igual": a["tonalidad"] == b["tonalidad"],
              "acordes_iguales_pct": round(100 * float(np.mean([pa[i] == pb[i] for i in range(n)])), 1) if n else None,
              "F1_melodia_entre_modelos": round(f1(sa, sb), 3),
              "F1_melodia_sin_voz": round(f1([x for x in sa if not x[4]], [x for x in sb if not x[4]]), 3),
              "notas": [len(sa), len(sb)],
              "esqueleto_htdemucs": {k: round(v, 3) for k, v in ka.items()}, "esqueleto_ft": {k: round(v, 3) for k, v in kb.items()}}
if res:
    v = list(res.values())
    res["_resumen"] = {"n": len(v), "tonalidad_igual_pct": round(100 * np.mean([x["tonalidad_igual"] for x in v])),
                       "acordes_iguales_pct_media": round(float(np.mean([x["acordes_iguales_pct"] for x in v if x["acordes_iguales_pct"] is not None])), 1),
                       "F1_melodia_media": round(float(np.mean([x["F1_melodia_entre_modelos"] for x in v])), 3),
                       "F1_sin_voz_media": round(float(np.mean([x["F1_melodia_sin_voz"] for x in v])), 3),
                       "dif_media_abs_esqueleto": {k: round(float(np.mean([abs(x["esqueleto_htdemucs"][k] - x["esqueleto_ft"][k]) for x in v])), 3)
                                                   for k in ["rep", "paso", "terceras", "salto"]}}
json.dump(res, open("compara_ft.json", "w"), ensure_ascii=False, indent=1)
print(json.dumps(res.get("_resumen"), indent=1, ensure_ascii=False))
for k, x in res.items():
    if not k.startswith("_"):
        print(k, x["tonalidad"], x["acordes_iguales_pct"], x["F1_melodia_entre_modelos"], x["F1_melodia_sin_voz"])
