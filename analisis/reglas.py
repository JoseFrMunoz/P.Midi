"""Perfil generativo (esqueleto melódico + ráfagas como adorno) para P.Midi a partir de metricas/*.json.

Uso: python reglas.py [conf_min=50] -> perfil_pmidi.json
Cada canción pesa lo mismo (se promedian distribuciones por tema). Para altura/intervalos se usan
las notas sin voz si el tema tiene >=20; si no, todas (se cuenta cuántos temas usan cada caso).
Solo temas en menor para grados/transiciones (los mayores son pocos y mezclarían grados).
"""
import sys, os, json, glob, collections
import numpy as np

CONF = int(sys.argv[1]) if len(sys.argv) > 1 else 50
BASE = os.path.dirname(os.path.abspath(__file__))
grupos = json.load(open(os.path.join(BASE, "..", "grupos.json")))
songs = json.load(open(os.path.join(BASE, "..", "canciones.json")))
instr = {s["slug"]: s["instrumental"] for s in songs}
DEG = ["1", "b2", "2", "b3", "3", "4", "#4", "5", "b6", "6", "b7", "7"]
GAP = 4  # semicorcheas: más hueco = nueva frase
IOIS = [1, 2, 3, 4, 6, 8]

def dist(c, keys):
    t = sum(c.get(k, 0) for k in keys) or 1
    return np.array([c.get(k, 0) / t for k in keys])

def qs(v):
    v = [x for x in v if x is not None]
    if not v:
        return None
    return {"p25": round(float(np.percentile(v, 25)), 2), "mediana": round(float(np.median(v)), 2),
            "p75": round(float(np.percentile(v, 75)), 2), "n": len(v)}

def song_profile(r):
    m = r["melodia"]; seq = m.get("secuencia") or []
    sv = [x for x in seq if not x[4]]
    use = seq if os.environ.get("FUENTE") == "todas" else (sv if len(sv) >= 20 else seq)
    if len(use) < 20:
        return None
    S = np.array([x[0] for x in use]); L = np.array([x[1] for x in use]); G = np.array([x[2] for x in use]); P = np.array([x[3] for x in use])
    p = {"fuente": "sin_voz" if use is sv else "todas"}
    # grados (por duración y en pulso fuerte)
    w = L.astype(float)
    p["grados_dur"] = np.array([w[G == i].sum() for i in range(12)]) / w.sum()
    on = S % 4 == 0
    p["grados_pulso"] = np.array([(G[on] == i).sum() for i in range(12)]) / max(on.sum(), 1)
    p["grados_fuera"] = np.array([(G[~on] == i).sum() for i in range(12)]) / max((~on).sum(), 1)
    # frases
    phrases, cur = [], [0]
    for k in range(1, len(S)):
        if S[k] - (S[k - 1] + L[k - 1]) > GAP:
            phrases.append(cur); cur = [k]
        else:
            cur.append(k)
    phrases.append(cur)
    p["frase_notas"] = float(np.median([len(f) for f in phrases]))
    p["inicio_frase"] = np.bincount(G[[f[0] for f in phrases]], minlength=12) / len(phrases)
    p["fin_frase"] = np.bincount(G[[f[-1] for f in phrases]], minlength=12) / len(phrases)
    # esqueleto: misma nota a <=2 semicorcheas = una sola nota con ráfaga (adorno rítmico aparte)
    sk_phr, runs, run_ioi = [], [], collections.Counter()
    for f in phrases:
        sk = [f[0]]; n = 1
        for a, b in zip(f, f[1:]):
            if P[b] == P[a] and S[b] - S[a] <= 2:
                n += 1; run_ioi[int(S[b] - S[a])] += 1
            else:
                runs.append(n); sk.append(b); n = 1
        runs.append(n); sk_phr.append(sk)
    runs = np.array(runs)
    p["rafaga_prob"] = float((runs >= 2).mean())
    p["rafaga_largo"] = dist(collections.Counter(min(int(x), 6) for x in runs[runs >= 2]), [2, 3, 4, 5, 6])
    p["rafaga_ioi1_pct"] = float(run_ioi[1] / max(sum(run_ioi.values()), 1))
    p["sk_notas_compas_activo"] = float(sum(len(f) for f in sk_phr) / max(len(set(S // 16)), 1))
    # crudo (con ráfagas) para comparar
    ivc = collections.Counter()
    for f in phrases:
        for a, b in zip(f, f[1:]):
            ivc[max(-13, min(13, int(P[b] - P[a])))] += 1
    p["intervalos_crudo"] = dist(ivc, list(range(-13, 14)))
    # transiciones, intervalos firmados, IOI y legato sobre el esqueleto
    T = np.zeros((12, 12)); iv = collections.Counter(); ioi = collections.Counter(); leg = []
    for f in sk_phr:
        for a, b in zip(f, f[1:]):
            T[G[a], G[b]] += 1
            d = int(P[b] - P[a]); iv[max(-13, min(13, d))] += 1
            io = int(S[b] - S[a]); ioi[io if io in IOIS else ("mas" if io > 8 else "otro")] += 1
            leg.append(min(1.0, L[a] / max(io, 1)))
    p["T"] = T
    p["intervalos"] = dist(iv, list(range(-13, 14)))
    p["ioi"] = dist(ioi, IOIS + ["otro", "mas"])
    p["legato"] = float(np.median(leg)) if leg else None
    # probabilidad de ataque por posición en compases activos
    bars = collections.defaultdict(set)
    for s in S:
        bars[s // 16].add(s % 16)
    span = (S.max() // 16) - (S.min() // 16) + 1
    p["pos16"] = np.array([np.mean([k in v for v in bars.values()]) for k in range(16)])
    p["notas_compas_activo"] = float(np.mean([len(v) for v in bars.values()]))
    p["compases_vacios_pct"] = float(100 * (1 - len(bars) / span))
    p["rango"] = float(np.percentile(P, 95) - np.percentile(P, 5))
    p["registro"] = float(np.median(P))
    # ritmo por compás como máscara (para plantillas rítmicas)
    p["mascaras"] = collections.Counter("".join("x" if k in v else "." for k in range(16)) for v in bars.values())
    for k in ["pct_ataques_tresillo", "retraso_contratiempo_corchea_pct_pulso", "retraso_semicorchea_debil_pct_pulso",
              "desvio_en_pulso_ms_mediana", "pct_notas_del_acorde_en_pulso", "pct_notas_del_acorde_fuera_pulso", "pct_silencio"]:
        p[k] = m.get(k)
    rep = m.get("repeticion_por_distancia_compases") or {}
    rep = {int(k): v for k, v in rep.items() if v is not None}
    if rep:
        mx = max(rep.values())
        p["bucle"] = min(k for k, v in rep.items() if v >= 0.9 * mx) if mx > 0.15 else 0
    return p

R = []
for f in sorted(glob.glob(os.path.join(BASE, "metricas", "*.json"))):
    r = json.load(open(f))
    if r["tema"].startswith(("PRUEBA", "SINT")) or r["tema"] == "FUT_Mask_Off_remix":
        continue
    if r.get("confianza", 0) < CONF:
        continue
    r["grupo"] = grupos.get(r["tema"], {}).get("grupo", "?")
    pr = song_profile(r)
    if pr:
        pr["modo"] = r["modo"]; pr["grupo"] = r["grupo"]; pr["bpm"] = r["bpm_probable"]; pr["tema"] = r["tema"]
        pr["instrumental"] = instr.get(r["tema"], False)
        R.append(pr)

def rnd(a, n=3):
    return [round(float(x), n) for x in a]

def build(rs):
    mn = [p for p in rs if p["modo"] == "minor"]
    o = {"n_temas": len(rs), "n_menor": len(mn), "fuente_sin_voz": sum(p["fuente"] == "sin_voz" for p in rs),
         "bpm": qs([p["bpm"] for p in rs])}
    if mn:
        o["grados_por_duracion"] = dict(zip(DEG, rnd(np.mean([p["grados_dur"] for p in mn], 0))))
        o["grados_en_pulso"] = dict(zip(DEG, rnd(np.mean([p["grados_pulso"] for p in mn], 0))))
        o["grados_fuera_pulso"] = dict(zip(DEG, rnd(np.mean([p["grados_fuera"] for p in mn], 0))))
        o["grado_inicio_frase"] = dict(zip(DEG, rnd(np.mean([p["inicio_frase"] for p in mn], 0))))
        o["grado_fin_frase"] = dict(zip(DEG, rnd(np.mean([p["fin_frase"] for p in mn], 0))))
        # transición: normalizar por fila en cada tema y promediar (cada tema pesa igual)
        Ts = []
        for p in mn:
            T = p["T"]; rs_ = T.sum(1, keepdims=True)
            Ts.append(np.where(rs_ > 0, T / np.maximum(rs_, 1), np.nan))
        M = np.nanmean(np.array(Ts), 0)
        o["transicion_grados"] = {DEG[i]: {DEG[j]: round(float(M[i, j]), 3) for j in range(12) if not np.isnan(M[i, j]) and M[i, j] >= 0.01}
                                  for i in range(12) if not np.all(np.isnan(M[i]))}
    o["intervalos_firmados"] = {("<=-13" if k == -13 else ">=13" if k == 13 else str(k)): v
                                for k, v in zip(range(-13, 14), rnd(np.mean([p["intervalos"] for p in rs], 0)))}
    o["intervalos_crudo_con_rafagas"] = {("<=-13" if k == -13 else ">=13" if k == 13 else str(k)): v
                                for k, v in zip(range(-13, 14), rnd(np.mean([p["intervalos_crudo"] for p in rs], 0)))}
    o["rafaga_largo"] = dict(zip(["2", "3", "4", "5", "6+"], rnd(np.mean([p["rafaga_largo"] for p in rs if p["rafaga_prob"] > 0], 0))))
    for k in ["rafaga_prob", "rafaga_ioi1_pct", "sk_notas_compas_activo"]:
        o[k] = qs([p[k] for p in rs])
    o["ioi_semicorcheas"] = dict(zip([str(x) for x in IOIS] + ["otro", "mas_de_8"], rnd(np.mean([p["ioi"] for p in rs], 0))))
    o["prob_ataque_pos16"] = rnd(np.mean([p["pos16"] for p in rs], 0))
    allm = collections.Counter()
    for p in rs:  # cada tema aporta proporciones
        t = sum(p["mascaras"].values())
        for k, v in p["mascaras"].items():
            allm[k] += v / t
    o["mascaras_compas_top"] = [[k, round(100 * v / len(rs), 2)] for k, v in allm.most_common(15)]
    for k in ["legato", "frase_notas", "notas_compas_activo", "compases_vacios_pct", "rango", "registro",
              "pct_ataques_tresillo", "retraso_contratiempo_corchea_pct_pulso", "retraso_semicorchea_debil_pct_pulso",
              "desvio_en_pulso_ms_mediana", "pct_notas_del_acorde_en_pulso", "pct_notas_del_acorde_fuera_pulso", "pct_silencio"]:
        o[k] = qs([p.get(k) for p in rs])
    o["bucle_melodico"] = dict(collections.Counter(str(p.get("bucle")) for p in rs if p.get("bucle") is not None))
    return o

GROUPS = {"Metro Boomin": ["Metro Boomin"], "Southside": ["Southside"], "Metro + Southside": ["Metro + Southside"],
          "Otro productor (trap)": ["Otro productor (trap)"], "TODOS": None}
out = {"conf_min": CONF, "nota": "cada tema pesa igual; altura e intervalos con notas sin voz cuando hay >=20", "grupos": {}}
for g, members in GROUPS.items():
    rs = [p for p in R if members is None or p["grupo"] in members]
    if rs:
        out["grupos"][g] = build(rs)
inst = [p for p in R if p["instrumental"]]
if inst:
    out["grupos"]["Solo instrumentales"] = build(inst)
# Metro vs Southside: solo se convierte en regla de productor lo que sale significativo
from scipy.stats import mannwhitneyu
K = list(range(-13, 14))
def feats(p):
    iv = dict(zip(K, p["intervalos"]))
    return {"rep_esqueleto": iv[0], "semitono": iv[1] + iv[-1], "tono": iv[2] + iv[-2], "terceras": iv[3] + iv[-3] + iv[4] + iv[-4],
            "cuarta_quinta": iv[5] + iv[-5] + iv[7] + iv[-7], "salto_6_mas": sum(v for k, v in iv.items() if abs(k) >= 8 or abs(k) == 6),
            "ioi_1": p["ioi"][0], "rafaga_prob": p["rafaga_prob"], "notas_compas": p["sk_notas_compas_activo"], "rango": p["rango"],
            "registro": p["registro"], "bpm": p["bpm"], "tresillo": p.get("pct_ataques_tresillo"), "pos_tiempo1": p["pos16"][0],
            "acorde_en_pulso": p.get("pct_notas_del_acorde_en_pulso"), "grado_b2": p["grados_dur"][1], "grado_b6": p["grados_dur"][8],
            "grado_5": p["grados_dur"][7], "grado_1": p["grados_dur"][0], "grado_b3": p["grados_dur"][3]}
A = [feats(p) for p in R if p["grupo"] == "Metro Boomin"]; B = [feats(p) for p in R if p["grupo"] == "Southside"]
dif = {}
for k in A[0] if A else []:
    a = [x[k] for x in A if x[k] is not None]; b = [x[k] for x in B if x[k] is not None]
    if len(a) >= 5 and len(b) >= 5:
        pv = float(mannwhitneyu(a, b).pvalue)
        dif[k] = {"metro": round(float(np.median(a)), 3), "southside": round(float(np.median(b)), 3), "p": round(pv, 4), "significativa": pv < 0.05}
# corrección por pruebas múltiples (Benjamini-Hochberg)
ks = sorted(dif, key=lambda k: dif[k]["p"]); m_ = len(ks); prev = 1.0
for r_, k in reversed(list(enumerate(ks, 1))):
    prev = min(prev, dif[k]["p"] * m_ / r_); dif[k]["q_BH"] = round(prev, 4); dif[k]["robusta_BH"] = prev < 0.1
out["metro_vs_southside"] = dif
json.dump(out, open(os.path.join(BASE, os.environ.get("PERFIL_OUT", "perfil_pmidi.json")), "w"), ensure_ascii=False, indent=1)
for g, o in out["grupos"].items():
    print(g, o["n_temas"], "menor", o["n_menor"], "sin_voz", o["fuente_sin_voz"])
