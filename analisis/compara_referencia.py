"""Compara BPM y tónica detectados con referencia_publicada.json -> compara_referencia.json"""
import json, os
NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
ref = json.load(open("referencia_publicada.json"))
out, ok_b, ok_t = {}, [], []
for k, r in ref.items():
    if k.startswith("_") or not os.path.exists(f"metricas/{k}.json"):
        continue
    m = json.load(open(f"metricas/{k}.json"))
    b = m["bpm_probable"]
    cands = [b, b / 2, b * 2, b * 2 / 3, b * 3 / 2]
    err = min(abs(c - r["bpm"]) / r["bpm"] for c in cands)
    exact = abs(b - r["bpm"]) / r["bpm"] < 0.03
    ton, modo = m["tonalidad"].split()
    t = NOTES.index(ton); rt = NOTES.index(r["tonica"])
    rel = (t + 3) % 12 if modo == "minor" else (t + 9) % 12  # relativo
    tipo = "igual" if t == rt else ("relativo" if rel == rt else ("quinta" if (t - rt) % 12 in (5, 7) else "distinta"))
    out[k] = {"bpm_detectado": b, "bpm_ref": r["bpm"], "bpm_exacto": exact, "bpm_ok_salvo_doble_mitad": err < 0.03,
              "tonalidad_detectada": m["tonalidad"], "tonica_ref": r["tonica"], "relacion_tonica": tipo,
              "otra_ref": r.get("tonalidad_ref") or r.get("otra_fuente"), "acuerdo_votos": m.get("tonalidad_acuerdo_pct")}
    ok_b.append(exact); ok_t.append(tipo in ("igual", "relativo"))
out["_resumen"] = {"n": len(ok_b), "bpm_exacto_pct": round(100 * sum(ok_b) / max(len(ok_b), 1)),
                   "tonica_igual_o_relativa_pct": round(100 * sum(ok_t) / max(len(ok_t), 1))}
json.dump(out, open("compara_referencia.json", "w"), ensure_ascii=False, indent=1)
for k, v in out.items():
    print(k, v)
