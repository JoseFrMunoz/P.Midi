"""Precisión del método sobre pistas sintéticas con melodía conocida.
Uso: python evaluar_sint.py  -> evaluacion_sint.json
"""
import json, glob, os
import numpy as np

NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
ROM = {0: "i", 8: "bVI", 7: "v", 5: "iv", 10: "bVII", 3: "bIII"}

def stats(notes, beat):
    """notes: lista de (t, dur, pitch). Estadísticas comparables entre verdad y transcripción."""
    notes = sorted(notes)
    P = np.array([n[2] for n in notes]); T = np.array([n[0] for n in notes])
    iv = np.abs(np.diff(P))[np.diff(T) <= 1.5 * beat]
    st = {"rep": (iv == 0).mean(), "paso": ((iv >= 1) & (iv <= 2)).mean(), "terc": ((iv >= 3) & (iv <= 4)).mean(),
          "salto": (iv >= 5).mean(), "reg_med": float(np.median(P)), "rango": float(np.percentile(P, 95) - np.percentile(P, 5))}
    return st

out = {"pistas": {}}
F, Fpc, keyok, bpmok, chordok = [], [], [], [], []
errs = {k: [] for k in ["rep", "paso", "terc", "salto", "reg_med", "rango", "densidad"]}
for vf in sorted(glob.glob("sint/*_verdad.json")):
    name = os.path.basename(vf).replace("_verdad.json", "")
    mf = f"metricas/{name}.json"
    if not os.path.exists(mf):
        continue
    v = json.load(open(vf)); r = json.load(open(mf))
    beat = 60 / v["bpm"]
    truth = [(t, d, p) for t, d, p in v["notas"]]
    seq = r["melodia"].get("secuencia", [])
    est = [(x[5], x[1] * beat / 4, x[3]) for x in seq]
    # emparejamiento por ataque (tolerancia 70 ms) y altura
    used = set(); tp = tp_pc = 0
    for t, d, p in truth:
        best = None
        for j, (te, de, pe) in enumerate(est):
            if j in used or abs(te - t) > 0.07:
                continue
            if pe == p:
                best = (j, True); break
            if (pe - p) % 12 == 0 and best is None:
                best = (j, False)
        if best:
            used.add(best[0]); tp_pc += 1; tp += best[1]
    prec = tp / max(len(est), 1); rec = tp / max(len(truth), 1)
    f1 = 2 * prec * rec / max(prec + rec, 1e-9)
    prec_pc = tp_pc / max(len(est), 1); rec_pc = tp_pc / max(len(truth), 1)
    f1pc = 2 * prec_pc * rec_pc / max(prec_pc + rec_pc, 1e-9)
    k_ok = r["tonalidad"] == f"{v['tonica']} minor"
    b = r["bpm_probable"]; b_ok = min(abs(b - v["bpm"]), abs(b / 2 - v["bpm"]), abs(b * 2 - v["bpm"])) / v["bpm"] < 0.03
    # acordes por compás (la mezcla empieza en 0.5 s; el pulso detectado puede desplazar el compás)
    g = [x for x in r["progresion_por_compas"] if x != "N"]
    tp_prog = [ROM[x] for x in v["progresion"]]
    best_c = 0
    for sh in range(4):
        ok = [g[i] == tp_prog[(i + sh) % 4] for i in range(len(g))]
        best_c = max(best_c, float(np.mean(ok)) if ok else 0)
    st_t = stats(truth, beat); st_e = stats(est, beat) if len(est) > 5 else None
    row = {"notas_verdad": len(truth), "notas_detectadas": len(est), "precision": round(prec, 3), "recall": round(rec, 3),
           "F1_nota_exacta": round(f1, 3), "F1_ignorando_octava": round(f1pc, 3), "tonalidad_ok": k_ok,
           "tonalidad_detectada": r["tonalidad"], "tonalidad_real": f"{v['tonica']} minor", "bpm_ok": b_ok, "bpm": [b, v["bpm"]],
           "acordes_por_compas_ok_pct": round(100 * best_c, 1)}
    if st_e:
        for k in st_t:
            row[f"{k}_verdad"] = round(st_t[k], 3); row[f"{k}_detectado"] = round(st_e[k], 3)
            errs[k].append(abs(st_t[k] - st_e[k]))
        dens_t = len(truth) / (len(truth) and (max(t for t, _, _ in truth) - min(t for t, _, _ in truth)) / (4 * beat))
        dens_e = len(est) / max((max(x[0] for x in est) - min(x[0] for x in est)) / (4 * beat), 1)
        errs["densidad"].append(abs(dens_t - dens_e) / dens_t)
    out["pistas"][name] = row
    F.append(f1); Fpc.append(f1pc); keyok.append(k_ok); bpmok.append(b_ok); chordok.append(best_c)
if F:
    out["resumen"] = {"pistas": len(F), "F1_nota_exacta_media": round(float(np.mean(F)), 3),
                      "F1_ignorando_octava_media": round(float(np.mean(Fpc)), 3),
                      "tonalidad_acierto_pct": round(100 * float(np.mean(keyok)), 1), "bpm_acierto_pct": round(100 * float(np.mean(bpmok)), 1),
                      "acordes_compas_acierto_pct": round(100 * float(np.mean(chordok)), 1),
                      "error_abs_medio": {k: round(float(np.mean(v)), 3) for k, v in errs.items() if v}}
json.dump(out, open(os.environ.get("EVAL_OUT", "evaluacion_sint.json"), "w"), ensure_ascii=False, indent=1)
print(json.dumps(out.get("resumen"), indent=1, ensure_ascii=False))
for n, r in out["pistas"].items():
    print(n, r["F1_nota_exacta"], r["F1_ignorando_octava"], r["tonalidad_ok"], r["bpm"], r["acordes_por_compas_ok_pct"])
