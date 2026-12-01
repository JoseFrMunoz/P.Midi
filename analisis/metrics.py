"""Métricas por tema a partir de los datos crudos de extract.py (rápido, se puede repetir).

Uso: python metrics.py <crudo.json> [<crudo.json> ...]  -> escribe metricas/<tema>.json y <tema>_melodia.mid
Método de melodía v2 ("rejilla + Melodia"):
  f0 predominante del stem melódico, corregido de afinación, se lee en una rejilla de semicorcheas
  sacada del pulso detectado; los reataques de la misma nota se detectan con los ataques de Basic Pitch
  y de librosa; se quitan saltos de octava aislados y las notas que en realidad son voz filtrada.
"""
import sys, os, json
import numpy as np

NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
FLAT = {"Db": "C#", "Eb": "D#", "Gb": "F#", "Ab": "G#", "Bb": "A#"}
DEG = ["1", "b2", "2", "b3", "3", "4", "#4", "5", "b6", "6", "b7", "7"]
MAJ = [0, 2, 4, 5, 7, 9, 11]; MIN = [0, 2, 3, 5, 7, 8, 10]
OUT = os.environ.get("OUT", "metricas")
METODO = os.environ.get("METODO", "viterbi")
AMP = float(os.environ.get("AMP", "0.3"))
RETRIG = os.environ.get("RETRIG", "0") == "1"
ACORDES = os.environ.get("ACORDES", "plantilla")
BETA = float(os.environ.get("BETA", "0.3"))
DIAB = float(os.environ.get("DIAB", "0.05"))
GAMMA = float(os.environ.get("GAMMA", "0.15"))

def pc_of(s):
    s = s.strip()
    return NOTES.index(FLAT.get(s, s))

def parse_key(lab):
    lab = lab.replace(" maj", " major").replace(" min", " minor")
    t, m = lab.split()[:2]
    return pc_of(t), ("major" if m.startswith("maj") else "minor")

def key_name(t, m):
    return f"{NOTES[t]} {m}"

def chord_pcs(lab):
    if lab == "N" or ":" not in lab:
        return None
    r, q = lab.split(":")
    r = pc_of(r)
    return r, q, {r, (r + (3 if q.startswith("min") else 4)) % 12, (r + 7) % 12}

def roman(rel, q):
    names = ["I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"]
    n = names[rel]
    return n.lower() if q.startswith("min") else n

def analyse(path):
    d = json.load(open(path))
    name = d["tema"]
    res = {"tema": name, "duracion_s": d.get("duracion_s")}
    beats = np.array(d["beats"])
    if len(beats) < 8:
        res["error"] = "pocos pulsos"; return res
    ibi = float(np.median(np.diff(beats)))
    bpm = 60 / ibi
    res["bpm_madmom"] = round(bpm, 1)
    res["bpm_librosa"] = d.get("bpm_librosa")
    # en trap el pulso detectado suele ser la mitad del tempo de producción
    res["bpm_probable"] = round(bpm * 2, 1) if bpm < 95 else round(bpm, 1)
    res["estabilidad_pulso_cv"] = round(float(np.std(np.diff(beats)) / ibi), 3)

    # ---------------- compases ----------------
    dbt = d["downbeat_tracker"]
    first_db = next((t for t, k in dbt if k == 1), beats[0])
    b0 = int(np.argmin(np.abs(beats - first_db)))
    # índice de pulso dentro del compás para cada pulso
    beat_in_bar = [((i - b0) % 4) for i in range(len(beats))]

    # ---------------- tonalidad: votación ponderada ----------------
    votes = {}
    for src, (lab, st) in d["tonalidad_votos"].items():
        try:
            t, m = parse_key(lab)
        except Exception:
            continue
        w = 1.0
        votes[(t, m)] = votes.get((t, m), 0) + w
    # bajo: clase de nota más pesada en primeros pulsos de compás (el 808 suele marcar la tónica)
    bass = [n for n in d["notas_bass"] if n[3] > 0.2]
    bass_w = np.zeros(12)
    for s, e, p, a in bass:
        bass_w[p % 12] += (e - s) * a
    res["bajo_clases_pct"] = {NOTES[i]: round(float(100 * bass_w[i] / max(bass_w.sum(), 1e-9)), 1) for i in range(12)}
    # agrupar relativos (mismas notas): decidir modo por evidencia de la tónica en el bajo
    best = max(votes, key=votes.get)
    t, m = best
    rel = ((t + 3) % 12, "major") if m == "minor" else ((t - 3) % 12, "minor")
    rel_votes = votes.get(rel, 0)
    pitchset_votes = votes[best] + rel_votes
    chosen = best
    if rel_votes > 0 and bass_w.sum() > 0:
        if bass_w[rel[0]] > 1.5 * bass_w[best[0]]:
            chosen = rel
    tonic, mode = chosen
    total = sum(votes.values())
    res["tonalidad"] = key_name(tonic, mode)
    res["tonalidad_votos_resumen"] = {key_name(*k): v for k, v in sorted(votes.items(), key=lambda x: -x[1])}
    res["tonalidad_acuerdo_pct"] = round(100 * votes.get(chosen, 0) / total, 1)
    res["tonalidad_acuerdo_mismas_notas_pct"] = round(100 * pitchset_votes / total, 1)

    # ---------------- rejilla de semicorcheas ----------------
    grid = []
    for i in range(len(beats) - 1):
        a, b = beats[i], beats[i + 1]
        for k in range(4):
            grid.append((a + (b - a) * k / 4, a + (b - a) * (k + 1) / 4, i, beat_in_bar[i] * 4 + k))
    hop = d["f0_hop_s"]
    fo = np.array(d["f0_other"]); fv = np.array(d["f0_vocals"])
    voiced = fo > 0
    tuning = float(np.median(fo[voiced] - np.round(fo[voiced]))) if voiced.sum() > 50 else 0.0
    res["afinacion_desvio_semitonos"] = round(tuning, 2)
    fo_c = np.where(voiced, fo - tuning, 0)
    # ataques: notas de Basic Pitch (con su altura) para detectar reataques de la MISMA nota
    bp_on = np.array([n[0] for n in d["notas_other"] if n[3] > 0.25])
    bp_p = np.array([n[2] for n in d["notas_other"] if n[3] > 0.25])
    slots = []
    for (a, b, bi, pos) in grid:
        i0, i1 = int(a / hop), max(int(b / hop), int(a / hop) + 1)
        seg = fo_c[i0:i1]; segv = fv[i0:i1]
        v = seg[seg > 0]
        if len(seg) == 0 or len(v) < 0.5 * len(seg):
            slots.append(None); continue
        p = int(round(float(np.median(v))))
        # filtrado de voz: si la voz suena en la misma nota a la vez, probable fuga de voz
        both = (seg > 0) & (segv > 0)
        leak = both.sum() > 0.5 * len(seg) and np.median(np.abs(seg[both] - segv[both])) < 0.5
        w = (b - a)
        near = (bp_on > a - 0.35 * w) & (bp_on < a + 0.35 * w)
        att_bp = bool(np.any(near & ((bp_p - p) % 12 == 0)))
        # hueco sin altura justo antes del slot (la nota se cortó y vuelve a empezar)
        pre = fo_c[max(i0 - int(0.3 * (i1 - i0)) - 1, 0):i0 + 1]
        att_gap = len(pre) > 0 and (pre <= 0).mean() > 0.5
        att = att_bp or att_gap
        slots.append({"p": p, "att": att, "leak": bool(leak), "t": a, "bi": bi, "pos": pos})
    # saltos de octava aislados
    for i in range(1, len(slots) - 1):
        s, l, r = slots[i], slots[i - 1], slots[i + 1]
        if s and l and r and l["p"] == r["p"] and abs(s["p"] - l["p"]) == 12:
            s["p"] = l["p"]
    # notas
    notes = []
    for i, s in enumerate(slots):
        if s is None:
            continue
        prev = slots[i - 1] if i > 0 else None
        if prev is not None and notes and prev["p"] == s["p"] and not s["att"]:
            notes[-1]["len"] += 1; notes[-1]["leak"] += s["leak"]; continue
        notes.append({"slot": i, "p": s["p"], "len": 1, "leak": int(s["leak"]), "t": s["t"], "bi": s["bi"], "pos": s["pos"]})
    n_all = len(notes)
    notes = [n for n in notes if n["leak"] <= 0.5 * n["len"]]
    res["melodia_notas_descartadas_por_voz"] = n_all - len(notes)
    # notas de una semicorchea aisladas y sin ataque claro suelen ser ruido de transición
    notes_melodia = [n for n in notes if not (n["len"] == 1 and not slots[n["slot"]]["att"])]

    # ---- método B: "línea superior" de Basic Pitch en la rejilla ----
    starts = np.array([g[0] for g in grid]); widths = np.array([g[1] - g[0] for g in grid])
    allbp = sorted(d["notas_other"])
    bp = [n for n in allbp if n[3] > AMP and n[2] >= 48]
    rv_ = np.array(d.get("rms_vocals_corcheas", [])); ro_ = np.array(d.get("rms_other_corcheas", []))
    half_ = np.array(d.get("rejilla_corcheas", []))
    keep = []; n_leak = n_retrig = 0
    for s_, e_, p_, a_ in bp:
        i0, i1 = int(s_ / hop), max(int(e_ / hop), int(s_ / hop) + 1)
        sv = fv[i0:i1]
        if len(sv) and (np.abs(sv - tuning - p_) < 0.6).mean() > 0.5 and len(half_):
            k_ = int(np.clip(np.searchsorted(half_, s_) - 1, 0, len(rv_) - 1))
            if rv_[k_] > ro_[k_]:
                n_leak += 1; continue  # la misma nota suena más fuerte en la voz: es voz filtrada
        # reataque falso: la misma nota acababa de terminar (<25 ms) sin ganar intensidad
        prev = [x for x in allbp if x[2] == p_ and 0 <= s_ - x[1] < 0.025 and x[0] < s_]
        if RETRIG and prev and a_ < max(x[3] for x in prev) + 0.1:
            n_retrig += 1; continue
        keep.append((s_, e_, p_, a_))
    res["linea_superior_descartes"] = {"voz": n_leak, "reataque_falso": n_retrig}
    # franja de registro con más energía (24 semitonos) para descartar armónicos y restos
    best_w, band = -1, (0, 127)
    for lo in range(36, 100):
        w_ = sum(a_ for s_, e_, p_, a_ in keep if lo <= p_ <= lo + 24)  # por ataques, no por duración (los pads duran mucho)
        if w_ > best_w:
            best_w, band = w_, (lo, lo + 24)
    if os.environ.get("FRANJA", "0") == "1":
        keep = [n for n in keep if band[0] <= n[2] <= band[1]]
    keep = [n for n in keep if n[2] <= 96]
    res["franja_melodia_midi"] = list(band)
    cand = {}
    for s_, e_, p_, a_ in keep:
        i = int(np.argmin(np.abs(starts - s_)))
        if abs(starts[i] - s_) > 0.6 * widths[i]:
            continue
        cand.setdefault(i, []).append((s_, e_, p_, a_))
    idx = sorted(cand)
    notes_sky = []
    for k, i in enumerate(idx):
        c = cand[i]
        # quitar armónicos: nota a +12/+19/+24 (o +17/+18 si es débil) de otra del mismo ataque con amplitud parecida
        def is_harm(x):
            for y in c:
                dlt = x[2] - y[2]
                if x[3] < 0.45 and y[3] >= x[3] and dlt in (12, 17, 18, 19, 24):
                    return True
            return False
        c2 = [x for x in c if not is_harm(x)] or c
        s_, e_, p_, a_ = max(c2, key=lambda x: x[2])
        j = int(np.searchsorted(starts, e_ - 0.5 * widths[i]))
        nxt = idx[k + 1] if k + 1 < len(idx) else len(grid)
        L_ = max(1, min(j, nxt) - i)
        g = grid[i]
        notes_sky.append({"slot": i, "p": int(p_), "len": int(L_), "leak": 0, "t": g[0], "bi": g[2], "pos": g[3]})
    # ---- método C: camino de Viterbi sobre los candidatos de cada ataque ----
    # prefiere notas fuertes y altas, penaliza saltos grandes y permite saltarse ataques que no son melodía
    LH, MU, TAU = float(os.environ.get("VLH", "0.6")), float(os.environ.get("VMU", "0.6")), float(os.environ.get("VTAU", "0.1"))
    allp = [x[2] for i in idx for x in cand[i]]
    medp = float(np.median(allp)) if allp else 60
    states = {None: (0.0, [])}  # última nota elegida -> (puntuación, camino)
    for i in idx:
        c0 = cand[i]
        c = [x for x in c0 if x[3] >= 0.25 and not any(x[3] < 0.45 and y[3] >= x[3] and (x[2] - y[2]) in (12, 17, 18, 19, 24) for y in c0)]
        new = {}
        for last, (sc, path) in states.items():
            # saltarse este ataque
            v_ = sc - TAU
            if last not in new or v_ > new[last][0]:
                new[last] = (v_, path)
            for x in c:
                em = x[3] + LH * (x[2] - medp) / 12
                tr = 0 if last is None else -MU * max(0, abs(x[2] - last) - 2) / 12 - (0.5 if abs(x[2] - last) > 12 else 0)
                v_ = sc + em + tr
                if x[2] not in new or v_ > new[x[2]][0]:
                    new[x[2]] = (v_, path + [(i, x)])
        # poda
        states = dict(sorted(new.items(), key=lambda kv: -kv[1][0])[:24])
    bestpath = max(states.values(), key=lambda v: v[0])[1] if states else []
    notes_vit = []
    for k, (i, x) in enumerate(bestpath):
        s_, e_, p_, a_ = x
        j = int(np.searchsorted(starts, e_ - 0.5 * widths[i]))
        nxt = bestpath[k + 1][0] if k + 1 < len(bestpath) else len(grid)
        g = grid[i]
        notes_vit.append({"slot": i, "p": int(p_), "len": int(max(1, min(j, nxt) - i)), "leak": 0, "t": g[0], "bi": g[2], "pos": g[3], "tr": float(s_), "a": float(a_)})
    # fusión de notas partidas: misma nota, pegada a la anterior y sin ataque real (onset de librosa) -> es una sola nota
    if os.environ.get("FUSION", "1") == "1":
        ons = np.array(sorted(d.get("ataques_other", [])))
        TOL = float(os.environ.get("FUS_TOL", "0.035"))
        def has_onset(t):
            if len(ons) == 0:
                return True
            k = np.searchsorted(ons, t)
            return any(abs(ons[j] - t) <= TOL for j in (k - 1, k) if 0 <= j < len(ons))
        merged, n_fus = [], 0
        modo_f = os.environ.get("FUS_MODO", "patron")
        for k, n in enumerate(notes_vit):
            a = merged[-1] if merged else None
            if a is not None and a["p"] == n["p"]:
                if modo_f == "onset":
                    ok = a["slot"] + a["len"] >= n["slot"] and not has_onset(n["tr"])
                else:  # ataque partido: 1 semicorchea + misma nota en la siguiente, larga, y sin ráfaga antes
                    pre = merged[-2] if len(merged) > 1 else None
                    rafaga = pre is not None and pre["p"] == a["p"] and a["slot"] - pre["slot"] == 1
                    ok = a["len"] == 1 and n["slot"] - a["slot"] == 1 and n["len"] >= 2 and not rafaga and not a.get("fus")
                if ok:
                    a["len"] = n["slot"] + n["len"] - a["slot"]; a["fus"] = 1; n_fus += 1
                    continue
            merged.append(n)
        notes_vit = merged
        res["notas_fusionadas"] = n_fus
    # acuerdo entre métodos (indicador de fiabilidad): % de notas de B con nota de A igual en ±1 semicorchea
    sl = {n["slot"]: n["p"] for n in notes_melodia}
    agr = [any(sl.get(n["slot"] + o) == n["p"] for o in (-1, 0, 1)) for n in notes_sky]
    res["acuerdo_metodos_pct"] = round(100 * float(np.mean(agr)), 1) if agr else None
    res["metodo_melodia"] = METODO
    notes = {"linea_superior": notes_sky, "melodia": notes_melodia, "viterbi": notes_vit}[METODO]

    # secciones sin voz (para contrastar: la melodía del beat se lee mejor sin voz)
    rv = np.array(d.get("rms_vocals_corcheas", [])); ro = np.array(d.get("rms_other_corcheas", []))
    half = np.array(d.get("rejilla_corcheas", []))
    def vocal_at(t):
        if len(half) == 0:
            return False
        i = int(np.clip(np.searchsorted(half, t) - 1, 0, len(rv) - 1))
        return rv[i] > 0.5 * max(ro[i], 1e-4) and rv[i] > 0.01
    for n in notes:
        n["con_voz"] = bool(vocal_at(n["t"]))
    res["pct_tiempo_con_voz"] = round(float(np.mean([(rv[i] > 0.5 * max(ro[i], 1e-4) and rv[i] > 0.01) for i in range(len(rv))]) * 100), 1) if len(rv) else None

    # ---------------- acordes por compás ----------------
    chords = [(a, b, l) for a, b, l in d["acordes_other"]]
    def chord_at(t):
        for a, b, l in chords:
            if a <= t < b:
                return chord_pcs(l)
        return None
    bar_starts = [beats[i] for i in range(b0, len(beats), 4)]
    chroma = np.array(d.get("croma_other_corcheas", []))
    prog = []
    for j, bs in enumerate(bar_starts):
        be = bar_starts[j + 1] if j + 1 < len(bar_starts) else bs + 4 * ibi
        # acorde dominante del compás por duración
        acc = {}
        for a, b, l in chords:
            ov = min(b, be) - max(a, bs)
            if ov > 0 and l != "N":
                acc[l] = acc.get(l, 0) + ov
        lab = max(acc, key=acc.get) if acc else "N"
        # raíz del bajo en el compás
        bw = np.zeros(12)
        for s, e, p, a in bass:
            ov = min(e, be) - max(s, bs)
            if ov > 0:
                bw[p % 12] += ov * a
        broot = int(np.argmax(bw)) if bw.sum() > 0 else None
        lab_madmom = lab
        if ACORDES == "plantilla" and len(chroma):
            h0 = int(np.searchsorted(half, bs - 0.01)); h1 = int(np.searchsorted(half, be - 0.01))
            cv = chroma[h0:h1].sum(0) if h1 > h0 else np.zeros(12)
            if cv.sum() > 0:
                cv = cv / np.linalg.norm(cv)
                bn = bw / bw.sum() if bw.sum() > 0 else np.zeros(12)
                best_sc, best_lab = -1, "N"
                for r_ in range(12):
                    for q_, iv_ in (("maj", 4), ("min", 3)):
                        tpl = np.zeros(12); tpl[[r_, (r_ + iv_) % 12, (r_ + 7) % 12]] = 1
                        sc_ = float(cv @ tpl) / np.sqrt(3) + BETA * bn[r_]
                        # leve preferencia por acordes diatónicos de la tonalidad
                        rel_ = (r_ - tonic) % 12
                        dia = (MIN if mode == "minor" else MAJ)
                        if all(((r_ + x) - tonic) % 12 in dia for x in (0, iv_, 7)):
                            sc_ += DIAB
                        if f"{NOTES[r_]}:{q_}" == lab_madmom:
                            sc_ += GAMMA
                        if sc_ > best_sc:
                            best_sc, best_lab = sc_, f"{NOTES[r_]}:{q_}"
                lab = best_lab
        cp = chord_pcs(lab)
        prog.append({"compas": j, "acorde": lab,
                     "grado": roman((cp[0] - tonic) % 12, cp[1]) if cp else "N",
                     "bajo": NOTES[broot] if broot is not None else None,
                     "bajo_grado": DEG[(broot - tonic) % 12] if broot is not None else None,
                     "bajo_es_raiz": (cp is not None and broot is not None and broot == cp[0])})
    res["progresion_por_compas"] = [p["grado"] for p in prog]
    res["bajo_por_compas"] = [p["bajo_grado"] for p in prog]
    res["pct_bajo_coincide_raiz_acorde"] = round(100 * float(np.mean([p["bajo_es_raiz"] for p in prog if p["acorde"] != "N"])), 1) if prog else None
    # bucle armónico: menor L en {1,2,4,8} con mayor coincidencia de grados a distancia L
    g = res["progresion_por_compas"]
    loopH = {}
    for L in (1, 2, 4, 8):
        pairs = [(g[i], g[i + L]) for i in range(len(g) - L) if g[i] != "N" and g[i + L] != "N"]
        loopH[str(L)] = round(100 * float(np.mean([x == y for x, y in pairs])), 1) if pairs else None
    res["armonia_repeticion_pct_por_distancia"] = loopH
    res["acordes_distintos"] = sorted(set(p["grado"] for p in prog if p["grado"] != "N"))
    bar_arr = np.array(bar_starts)
    def chord_at(t):
        j = int(np.searchsorted(bar_arr, t, side="right") - 1)
        if 0 <= j < len(prog):
            return chord_pcs(prog[j]["acorde"])
        return None

    # ---------------- métricas de melodía ----------------
    m = {}
    if len(notes) >= 8:
        P = np.array([n["p"] for n in notes]); L = np.array([n["len"] for n in notes]); S = np.array([n["slot"] for n in notes])
        POS = np.array([n["pos"] for n in notes])
        pc = (P - tonic) % 12
        scale = MAJ if mode == "major" else MIN
        m["notas"] = int(len(notes))
        m["notas_sin_voz"] = int(sum(not n["con_voz"] for n in notes))
        m["pct_diatonica"] = round(float(np.isin(pc, scale).mean() * 100), 1)
        pent = [0, 3, 5, 7, 10] if mode == "minor" else [0, 2, 4, 7, 9]
        m["pct_pentatonica"] = round(float(np.isin(pc, pent).mean() * 100), 1)
        w = L.astype(float)
        m["grados_pct_por_duracion"] = {DEG[i]: round(float(100 * w[pc == i].sum() / w.sum()), 1) for i in range(12)}
        m["grados_pct_por_nota"] = {DEG[i]: round(float(100 * (pc == i).mean()), 1) for i in range(12)}
        # intervalos dentro de frase (hueco <= 1 tiempo = 4 semicorcheas entre fin y siguiente ataque)
        gap = S[1:] - (S[:-1] + L[:-1])
        iv = np.diff(P)[gap <= 4]
        if len(iv):
            a = np.abs(iv)
            m["intervalos_pct"] = {
                "repeticion": round(float((a == 0).mean() * 100), 1),
                "semitono": round(float((a == 1).mean() * 100), 1),
                "tono": round(float((a == 2).mean() * 100), 1),
                "terceras": round(float(((a == 3) | (a == 4)).mean() * 100), 1),
                "cuarta_quinta": round(float(((a == 5) | (a == 7)).mean() * 100), 1),
                "triton": round(float((a == 6).mean() * 100), 1),
                "sexta_septima": round(float(((a >= 8) & (a <= 11)).mean() * 100), 1),
                "octava_o_mas": round(float((a >= 12).mean() * 100), 1),
            }
            m["dir_ascendente_pct"] = round(float((iv > 0).mean() * 100), 1)
            m["dir_descendente_pct"] = round(float((iv < 0).mean() * 100), 1)
            # tras un salto >= 5, ¿se mueve en sentido contrario? (compensación de salto)
            rec = [np.sign(iv[i]) != np.sign(iv[i + 1]) and iv[i + 1] != 0 for i in range(len(iv) - 1) if abs(iv[i]) >= 5]
            m["compensa_salto_pct"] = round(float(np.mean(rec) * 100), 1) if rec else None
        m["rango_p5_p95_semitonos"] = int(np.percentile(P, 95) - np.percentile(P, 5))
        m["registro_mediana_midi"] = int(np.median(P))
        m["registro_p5_p95_midi"] = [int(np.percentile(P, 5)), int(np.percentile(P, 95))]
        m["duracion_semicorcheas_hist"] = {str(k): round(float((L == k).mean() * 100), 1) for k in (1, 2, 3, 4, 6, 8)}
        m["duracion_semicorcheas_hist"]["mas_de_8"] = round(float((L > 8).mean() * 100), 1)
        m["duracion_mediana_semicorcheas"] = float(np.median(L))
        nbars = (S.max() - S.min() + L[-1]) / 16
        m["notas_por_compas"] = round(float(len(notes) / max(nbars, 1)), 2)
        cover = np.zeros(S.max() + L[-1] + 1)
        for s_, l_ in zip(S, L):
            cover[s_:s_ + l_] = 1
        m["pct_silencio"] = round(float(100 - cover[S.min():].mean() * 100), 1)
        m["ataques_posicion16_pct"] = {str(k): round(float((POS == k).mean() * 100), 1) for k in range(16)}
        m["pct_en_pulso"] = round(float(np.isin(POS % 4, [0]).mean() * 100), 1)
        m["pct_en_corchea_debil"] = round(float(np.isin(POS % 4, [2]).mean() * 100), 1)
        m["pct_en_semicorchea"] = round(float(np.isin(POS % 4, [1, 3]).mean() * 100), 1)
        m["pct_en_tiempo1"] = round(float((POS == 0).mean() * 100), 1)
        # síncopa: ataque en posición débil que se prolonga sobre la siguiente posición fuerte de corchea
        sync = [(p_ % 2 == 1 or p_ % 4 == 2) and l_ >= 2 for p_, l_ in zip(POS, L)]
        m["pct_sincopa"] = round(float(np.mean(sync) * 100), 1)
        # microtiempo con los ataques reales (solo métodos con ataque real): tresillos y swing
        TR = [n["tr"] for n in notes if "tr" in n]
        if len(TR) >= 8:
            ph = []
            for t_ in TR:
                bi_ = int(np.searchsorted(beats, t_) - 1)
                if 0 <= bi_ < len(beats) - 1:
                    ph.append((t_ - beats[bi_]) / (beats[bi_ + 1] - beats[bi_]))
            ph = np.array(ph)
            d16 = np.abs(ph * 4 - np.round(ph * 4)) / 4; d3 = np.abs(ph * 3 - np.round(ph * 3)) / 3
            trip = (d3 < 0.035) & (d16 > 0.06)
            m["pct_ataques_tresillo"] = round(float(trip.mean() * 100), 1)
            off8 = ph[(ph > 0.4) & (ph < 0.62)]
            m["retraso_contratiempo_corchea_pct_pulso"] = round(float(np.median(off8 - 0.5) * 100), 1) if len(off8) >= 5 else None
            off16 = ph[((ph > 0.17) & (ph < 0.33)) | ((ph > 0.67) & (ph < 0.83))]
            if len(off16) >= 5:
                dev = np.where(off16 < 0.5, off16 - 0.25, off16 - 0.75)
                m["retraso_semicorchea_debil_pct_pulso"] = round(float(np.median(dev) * 100), 1)
            ontop = ph[(ph < 0.08) | (ph > 0.92)]
            m["desvio_en_pulso_ms_mediana"] = round(float(np.median(np.abs(np.where(ontop > 0.5, ontop - 1, ontop))) * ibi * 1000), 1) if len(ontop) >= 5 else None
        # notas del acorde
        ct, ct_s, ct_w = [], [], []
        for n in notes:
            c = chord_at(n["t"])
            if c is None:
                continue
            ok = (n["p"] % 12) in c[2]
            ct.append(ok); (ct_s if n["pos"] % 4 == 0 else ct_w).append(ok)
        m["pct_notas_del_acorde"] = round(float(np.mean(ct) * 100), 1) if ct else None
        m["pct_notas_del_acorde_en_pulso"] = round(float(np.mean(ct_s) * 100), 1) if ct_s else None
        m["pct_notas_del_acorde_fuera_pulso"] = round(float(np.mean(ct_w) * 100), 1) if ct_w else None
        # bucle melódico: similitud de compases (clase de nota x posición) a distancia L
        first_bar_slot = S.min() - (POS[0])
        nb = int((S.max() - first_bar_slot) // 16) + 1
        bars = np.zeros((nb, 12 * 16))
        for p_, s_, pos_ in zip(pc, S, POS):
            bi = int((s_ - first_bar_slot) // 16)
            if 0 <= bi < nb:
                bars[bi, int(p_) * 16 + int(pos_)] = 1
        loop = {}
        for Lb in (1, 2, 4, 8):
            sims = [float(np.dot(bars[i], bars[i + Lb]) / np.sqrt(bars[i].sum() * bars[i + Lb].sum()))
                    for i in range(nb - Lb) if bars[i].sum() and bars[i + Lb].sum()]
            loop[str(Lb)] = round(float(np.mean(sims)), 2) if sims else None
        m["repeticion_por_distancia_compases"] = loop
        # contorno por compás: dirección media (sube/baja/arco/plano)
        m["registro_medio_por_compas"] = [round(float(np.mean(P[(S - first_bar_slot) // 16 == b])), 1) if np.any((S - first_bar_slot) // 16 == b) else None for b in range(nb)]
        # secuencia de notas para análisis agregado (motivos, n-gramas)
        m["secuencia"] = [[int(n["slot"] - first_bar_slot), int(n["len"]), int((n["p"] - tonic) % 12), int(n["p"]), int(n["con_voz"]), round(float(n["t"]), 3), round(float(n.get("a", 0)), 3)] for n in notes]
    res["melodia"] = m
    res["tonica_pc"] = tonic; res["modo"] = mode
    # confianza global (0-100): acuerdo de tonalidad, nº de notas, estabilidad de pulso, % de notas sin voz
    conf = 0
    conf += 30 * min(1, res["tonalidad_acuerdo_mismas_notas_pct"] / 80)
    conf += 25 * min(1, m.get("notas", 0) / 60)
    conf += 20 * (1 if res["estabilidad_pulso_cv"] < 0.05 else 0.5 if res["estabilidad_pulso_cv"] < 0.1 else 0)
    conf += 25 * (m.get("notas_sin_voz", 0) / max(m.get("notas", 1), 1))
    res["confianza"] = round(conf)
    # MIDI de la melodía
    try:
        import pretty_midi
        pm = pretty_midi.PrettyMIDI(initial_tempo=res["bpm_probable"])
        ins = pretty_midi.Instrument(0)
        sp = 60 / res["bpm_probable"] / 4 * (2 if bpm < 95 else 1)
        for n in notes:
            ins.notes.append(pretty_midi.Note(90, int(n["p"]), (n["slot"]) * sp, (n["slot"] + n["len"]) * sp))
        pm.instruments.append(ins)
        pm.write(os.path.join(OUT, f"{name}_melodia.mid"))
    except Exception as ex:
        res["midi_error"] = str(ex)[:100]
    return res

if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for f in sys.argv[1:]:
        r = analyse(f)
        json.dump(r, open(os.path.join(OUT, r["tema"] + ".json"), "w"), ensure_ascii=False, indent=1)
        print(r["tema"], r.get("tonalidad"), r.get("tonalidad_acuerdo_pct"), "conf", r.get("confianza"))
