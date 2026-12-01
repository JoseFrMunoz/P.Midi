"""Agregado por grupo (Metro, Southside, Metro+Southside, otro trap) de metricas/*.json.

Uso: python agregado.py [conf_min]  -> agregado.json + agregado.md
Cada cifra va con mediana, rango intercuartílico y nº de temas; se marcan diferencias Metro vs Southside
con la prueba de Mann-Whitney (p<0.05) para no tomar como regla lo que es ruido.
"""
import sys, os, json, glob, collections
import numpy as np
from scipy.stats import mannwhitneyu

CONF = int(sys.argv[1]) if len(sys.argv) > 1 else 50
BASE = os.path.dirname(os.path.abspath(__file__))
inv = json.load(open(os.path.join(BASE, "..", "inventario2.json")))
songs = json.load(open(os.path.join(BASE, "..", "canciones.json")))
grupos = json.load(open(os.path.join(BASE, "..", "grupos.json")))
group_of = {k: v["grupo"] for k, v in grupos.items()}
instr = {s["slug"]: s["instrumental"] for s in songs}
DEG = ["1", "b2", "2", "b3", "3", "4", "#4", "5", "b6", "6", "b7", "7"]

R = []
for f in sorted(glob.glob(os.path.join(BASE, "metricas", "*.json"))):
    r = json.load(open(f))
    if r["tema"].startswith(("PRUEBA", "SINT")) or r["tema"] == "FUT_Mask_Off_remix":
        continue  # el remix es la misma base que Mask Off: no se cuenta dos veces
    r["grupo"] = group_of.get(r["tema"], "?"); r["instrumental"] = instr.get(r["tema"], False)
    R.append(r)

def q(v):
    v = [x for x in v if x is not None]
    if not v:
        return None
    return {"mediana": round(float(np.median(v)), 1), "p25": round(float(np.percentile(v, 25)), 1),
            "p75": round(float(np.percentile(v, 75)), 1), "min": round(float(min(v)), 1), "max": round(float(max(v)), 1), "n": len(v)}

def seq_stats(seq):
    """Estadísticas desde la secuencia [slot, dur16, grado, midi, con_voz, t] (para recalcular solo con notas sin voz)."""
    if len(seq) < 12:
        return None
    S = np.array([x[0] for x in seq]); L = np.array([x[1] for x in seq]); G = np.array([x[2] for x in seq]); P = np.array([x[3] for x in seq])
    gap = S[1:] - (S[:-1] + L[:-1]); iv = np.abs(np.diff(P))[gap <= 4]
    o = {"notas": len(seq)}
    if len(iv) >= 8:
        o["rep"] = float((iv == 0).mean() * 100); o["paso"] = float(((iv >= 1) & (iv <= 2)).mean() * 100)
        o["terceras"] = float(((iv == 3) | (iv == 4)).mean() * 100); o["salto5mas"] = float((iv >= 5).mean() * 100)
    o["dur_med"] = float(np.median(L)); o["rango"] = float(np.percentile(P, 95) - np.percentile(P, 5)); o["reg_med"] = float(np.median(P))
    o["en_pulso"] = float((S % 4 == 0).mean() * 100)
    bars = len(set(S // 16)); o["notas_por_compas_activo"] = len(seq) / max(bars, 1)
    w = L.astype(float)
    for i, d in enumerate(DEG):
        o["g_" + d] = float(100 * w[G == i].sum() / w.sum())
    return o

GROUPS = ["Metro Boomin", "Southside", "Metro + Southside", "Otro productor (trap)"]
out = {"umbral_confianza": CONF, "temas_total": len(R), "por_grupo": {}, "diferencias_metro_vs_southside": {}}

def mel(r, k, sub=None):
    m = r.get("melodia", {})
    v = m.get(k)
    if sub is not None and isinstance(v, dict):
        v = v.get(sub)
    return v

def group_stats(rs):
    g = {"n_temas": len(rs)}
    ok = [r for r in rs if r.get("confianza", 0) >= CONF and r.get("melodia", {}).get("notas", 0) >= 20]
    g["n_temas_melodia_fiable"] = len(ok)
    g["bpm"] = q([r["bpm_probable"] for r in rs])
    g["pct_menor"] = round(100 * np.mean([r["modo"] == "minor" for r in rs]), 1)
    g["tonicas"] = dict(collections.Counter(r["tonalidad"] for r in rs).most_common())
    g["acuerdo_tonalidad"] = q([r["tonalidad_acuerdo_mismas_notas_pct"] for r in rs])
    # armonía
    prog_loops = collections.Counter(); vocab = collections.Counter(); nch = []
    loopH = collections.Counter()
    for r in rs:
        p = [x for x in r["progresion_por_compas"]]
        vocab.update(set(x for x in p if x != "N"))
        nch.append(len(r["acordes_distintos"]))
        hr = {int(k): v for k, v in r["armonia_repeticion_pct_por_distancia"].items() if v is not None}
        if hr:
            best = min([L for L, v in hr.items() if v >= 0.9 * max(hr.values())])
            loopH[best] += 1
        # bucles de 4 compases más frecuentes (normalizados a su rotación que empieza en i/I si existe)
        seen = set()
        for i in range(0, max(len(p) - 3, 0)):
            w = tuple(p[i:i + 4])
            if "N" in w:
                continue
            rots = [w[j:] + w[:j] for j in range(4)]
            starts = [x for x in rots if x[0] in ("i", "I")]
            key = min(starts) if starts else min(rots)
            if key not in seen:
                seen.add(key); prog_loops[key] += 1
    g["acordes_distintos_por_tema"] = q(nch)
    g["grados_presentes_pct_temas"] = {k: round(100 * v / len(rs), 1) for k, v in vocab.most_common()}
    g["bucle_armonico_compases"] = dict(sorted(loopH.items()))
    g["progresiones_4_compases_top"] = [[" – ".join(k), v] for k, v in prog_loops.most_common(12)]
    # melodía
    if ok:
        for k in ["pct_diatonica", "pct_pentatonica", "notas_por_compas", "pct_silencio", "rango_p5_p95_semitonos",
                  "registro_mediana_midi", "duracion_mediana_semicorcheas", "pct_en_pulso", "pct_en_corchea_debil",
                  "pct_en_semicorchea", "pct_en_tiempo1", "pct_sincopa", "pct_notas_del_acorde",
                  "pct_notas_del_acorde_en_pulso", "pct_notas_del_acorde_fuera_pulso", "dir_ascendente_pct",
                  "dir_descendente_pct", "compensa_salto_pct"]:
            g[k] = q([mel(r, k) for r in ok])
        g["grados_por_duracion"] = {d: q([mel(r, "grados_pct_por_duracion", d) for r in ok]) for d in DEG}
        g["intervalos"] = {k: q([mel(r, "intervalos_pct", k) for r in ok]) for k in
                           ["repeticion", "semitono", "tono", "terceras", "cuarta_quinta", "triton", "sexta_septima", "octava_o_mas"]}
        g["duraciones"] = {k: q([mel(r, "duracion_semicorcheas_hist", k) for r in ok]) for k in ["1", "2", "3", "4", "6", "8", "mas_de_8"]}
        g["posiciones16"] = {str(k): q([mel(r, "ataques_posicion16_pct", str(k)) for r in ok]) for k in range(16)}
        loopM = collections.Counter()
        for r in ok:
            lp = {int(k): v for k, v in mel(r, "repeticion_por_distancia_compases").items() if v is not None}
            if lp:
                best = min([L for L, v in lp.items() if v >= 0.9 * max(lp.values())])
                loopM[best] += 1
        g["bucle_melodico_compases"] = dict(sorted(loopM.items()))
        # patrones rítmicos por compás (máscara de 16 ataques) y n-gramas de intervalos / grados
        rhy = collections.Counter(); iv3 = collections.Counter(); dg3 = collections.Counter(); cont = collections.Counter()
        for r in ok:
            seq = mel(r, "secuencia")
            bars = collections.defaultdict(lambda: ["."] * 16)
            for s, l, dg, p, v, *_ in seq:
                bars[s // 16][s % 16] = "x"
            for b, mask in bars.items():
                if mask.count("x") >= 2:
                    rhy["".join(mask)] += 1
            P = [x[3] for x in seq]; D = [DEG[x[2]] for x in seq]
            for i in range(len(seq) - 3):
                if seq[i + 3][0] - seq[i][0] <= 16:
                    iv3[tuple(np.diff(P[i:i + 4]).tolist())] += 1
            for i in range(len(seq) - 2):
                if seq[i + 2][0] - seq[i][0] <= 12:
                    dg3[tuple(D[i:i + 3])] += 1
            # contorno de 4 notas (U/D/R)
            for i in range(len(seq) - 4):
                c = "".join("U" if b > a else "D" if b < a else "R" for a, b in zip(P[i:i + 4], P[i + 1:i + 5]))
                cont[c] += 1
        # matriz de transición de grados (dentro de frase) ponderada por tema (cada tema pesa igual)
        M = np.zeros((12, 12))
        for r in ok:
            seq = mel(r, "secuencia")
            Mt = np.zeros((12, 12))
            for a_, b_ in zip(seq[:-1], seq[1:]):
                if b_[0] - (a_[0] + a_[1]) <= 4:
                    Mt[a_[2], b_[2]] += 1
            if Mt.sum():
                M += Mt / Mt.sum()
        if M.sum():
            Mr = M / np.maximum(M.sum(1, keepdims=True), 1e-9)
            g["transicion_grados"] = {DEG[i]: {DEG[j]: round(float(Mr[i, j] * 100), 1) for j in range(12) if Mr[i, j] >= 0.02}
                                      for i in range(12) if M[i].sum() / M.sum() >= 0.01}
        tot = sum(rhy.values()) or 1
        g["ritmos_compas_top"] = [[k, round(100 * v / tot, 1)] for k, v in rhy.most_common(15)]
        t3 = sum(iv3.values()) or 1
        g["intervalos_3gramas_top"] = [[list(k), round(100 * v / t3, 2)] for k, v in iv3.most_common(20)]
        t4 = sum(dg3.values()) or 1
        g["grados_3gramas_top"] = [[" ".join(k), round(100 * v / t4, 2)] for k, v in dg3.most_common(20)]
        tc = sum(cont.values()) or 1
        g["contornos_top"] = [[k, round(100 * v / tc, 1)] for k, v in cont.most_common(12)]
    # contraste: todas las notas vs solo tramos sin voz (la melodía del beat se lee mejor sin voz)
    cmp = {}
    for k in ["rep", "paso", "terceras", "salto5mas", "dur_med", "rango", "reg_med", "en_pulso", "notas_por_compas_activo"] + ["g_" + d for d in DEG]:
        a = []; b = []
        for r in ok:
            seq = mel(r, "secuencia") or []
            sa = seq_stats(seq); sb = seq_stats([x for x in seq if not x[4]])
            if sa and k in sa: a.append(sa[k])
            if sb and k in sb: b.append(sb[k])
        cmp[k] = {"todas": q(a), "sin_voz": q(b)}
    g["contraste_todas_vs_sin_voz"] = cmp
    return g

for G in GROUPS + ["TODOS"]:
    rs = R if G == "TODOS" else [r for r in R if r["grupo"] == G]
    if rs:
        out["por_grupo"][G] = group_stats(rs)

# diferencias Metro vs Southside (solo temas de un único productor)
A = [r for r in R if r["grupo"] == "Metro Boomin" and r.get("confianza", 0) >= CONF]
B = [r for r in R if r["grupo"] == "Southside" and r.get("confianza", 0) >= CONF]
def test(name, fa):
    a = [x for x in (fa(r) for r in A) if x is not None]; b = [x for x in (fa(r) for r in B) if x is not None]
    if len(a) >= 5 and len(b) >= 5:
        p = mannwhitneyu(a, b).pvalue
        out["diferencias_metro_vs_southside"][name] = {"metro_mediana": round(float(np.median(a)), 1),
            "southside_mediana": round(float(np.median(b)), 1), "p": round(float(p), 4), "significativa": bool(p < 0.05)}
test("bpm", lambda r: r["bpm_probable"])
for k in ["notas_por_compas", "pct_silencio", "rango_p5_p95_semitonos", "registro_mediana_midi", "pct_en_pulso",
          "pct_sincopa", "pct_notas_del_acorde", "pct_pentatonica", "duracion_mediana_semicorcheas"]:
    test(k, lambda r, k=k: mel(r, k))
for k in ["repeticion", "tono", "terceras", "cuarta_quinta", "octava_o_mas"]:
    test("intervalo_" + k, lambda r, k=k: mel(r, "intervalos_pct", k))
for d in ["b2", "2", "b3", "5", "b6", "b7", "7"]:
    test("grado_" + d, lambda r, d=d: mel(r, "grados_pct_por_duracion", d))
test("acordes_distintos", lambda r: len(r["acordes_distintos"]))

out["temas"] = [{k: r.get(k) for k in ["tema", "grupo", "instrumental", "tonalidad", "bpm_probable", "confianza",
                 "tonalidad_acuerdo_mismas_notas_pct", "pct_tiempo_con_voz"]} | {"notas": r.get("melodia", {}).get("notas", 0),
                 "progresion": " ".join(r["progresion_por_compas"][:8])} for r in R]
json.dump(out, open(os.path.join(BASE, "agregado.json"), "w"), ensure_ascii=False, indent=1)
print(json.dumps({G: {k: v for k, v in g.items() if k in ("n_temas", "n_temas_melodia_fiable", "bpm", "pct_menor")} for G, g in out["por_grupo"].items()}, ensure_ascii=False, indent=1))
