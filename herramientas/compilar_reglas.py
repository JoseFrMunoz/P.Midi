#!/usr/bin/env python3
"""Crea reglas/pmidi_reglas.json, el archivo de reglas que lee el motor de P.Midi.

Fuentes:
- Trap, Metro Boomin y Southside: docs/analisis/reglas/*.json (108 temas de P.P.).
- Los otros 7 estilos: tablas de docs/estudio/estudio-de-estilos.md, pasadas a mano aquí.

Todo lo que es propuesta mía (no sale de una cifra medida ni de una tabla del estudio)
va listado en el campo "revisar" de cada perfil.

Uso: python3 herramientas/compilar_reglas.py
"""
import json
import os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIR_ANALISIS = os.path.join(RAIZ, "docs", "analisis", "reglas")
SALIDA = os.path.join(RAIZ, "reglas", "pmidi_reglas.json")

# ---------------------------------------------------------------- escalas
# "pasos": función de cada nota dentro de la escala. Los pesos de grado del
# perfil se guardan por paso ("1".."7"); así sirven para cualquier escala.
ESCALAS = {
    "menor_natural":     {"nombre": "Menor natural",     "notas": [0, 2, 3, 5, 7, 8, 10], "pasos": ["1", "2", "3", "4", "5", "6", "7"]},
    "menor_armonica":    {"nombre": "Menor armónica",    "notas": [0, 2, 3, 5, 7, 8, 11], "pasos": ["1", "2", "3", "4", "5", "6", "7"]},
    "frigia":            {"nombre": "Frigia",            "notas": [0, 1, 3, 5, 7, 8, 10], "pasos": ["1", "2", "3", "4", "5", "6", "7"]},
    "dorica":            {"nombre": "Dórica",            "notas": [0, 2, 3, 5, 7, 9, 10], "pasos": ["1", "2", "3", "4", "5", "6", "7"]},
    "mayor":             {"nombre": "Mayor",             "notas": [0, 2, 4, 5, 7, 9, 11], "pasos": ["1", "2", "3", "4", "5", "6", "7"]},
    "mixolidia":         {"nombre": "Mixolidia",         "notas": [0, 2, 4, 5, 7, 9, 10], "pasos": ["1", "2", "3", "4", "5", "6", "7"]},
    "menor_melodica":    {"nombre": "Menor melódica",    "notas": [0, 2, 3, 5, 7, 9, 11], "pasos": ["1", "2", "3", "4", "5", "6", "7"]},
    "blues":             {"nombre": "Blues",             "notas": [0, 3, 5, 6, 7, 10],    "pasos": ["1", "3", "4", "b5", "5", "7"]},
    "pentatonica_menor": {"nombre": "Pentatónica menor", "notas": [0, 3, 5, 7, 10],       "pasos": ["1", "3", "4", "5", "7"]},
    "pentatonica_mayor": {"nombre": "Pentatónica mayor", "notas": [0, 2, 4, 7, 9],        "pasos": ["1", "2", "3", "5", "6"]},
}
# Escalas que se pueden elegir en el filtro (además de "Según estilo").
ESCALAS_FILTRO = ["menor_natural", "menor_armonica", "frigia", "dorica", "mayor", "blues"]

FAMILIA_MENOR = ["menor_natural", "menor_armonica", "frigia", "dorica", "menor_melodica", "pentatonica_menor", "blues"]
FAMILIA_MAYOR = ["mayor", "mixolidia", "pentatonica_mayor"]

# Grados cromáticos medidos (todos los temas en menor) -> paso de la escala menor.
MENOR_A_PASO = {"1": "1", "2": "2", "b3": "3", "4": "4", "5": "5", "b6": "6", "b7": "7"}
COLORES_MENOR = ["b2", "3", "#4", "6", "7"]


def r3(x):
    return round(float(x), 4)


def normaliza(d):
    t = sum(d.values())
    return {k: r3(v / t) for k, v in d.items()} if t > 0 else d


def grados_a_pasos(g):
    pasos = normaliza({MENOR_A_PASO[k]: v for k, v in g.items() if k in MENOR_A_PASO})
    colores = {k: r3(g.get(k, 0)) for k in COLORES_MENOR if g.get(k, 0) >= 0.005}
    return pasos, colores


def transiciones_a_pasos(t):
    out = {}
    for a, fila in t.items():
        if a not in MENOR_A_PASO:
            continue
        f = {MENOR_A_PASO[b]: v for b, v in fila.items() if b in MENOR_A_PASO}
        out[MENOR_A_PASO[a]] = normaliza(f)
    return out


def intervalos_medidos(iv):
    out = {}
    for k, v in iv.items():
        if k == "<=-13":
            out["-13"] = v
        elif k == ">=13":
            out["13"] = v
        else:
            out[k] = v
    return normaliza(out)


def intervalos_por_categoria(rep, semitono, tono, terceras, cuarta_quinta, triton, sexta_septima, octava, mas):
    """Reparte porcentajes por categoría en intervalos con signo (sube y baja por igual)."""
    d = {"0": rep}

    def reparte(lista, total):
        for s in lista:
            d[str(s)] = d.get(str(s), 0) + total / (2 * len(lista))
            d[str(-s)] = d.get(str(-s), 0) + total / (2 * len(lista))

    reparte([1], semitono)
    reparte([2], tono)
    reparte([3, 4], terceras)
    reparte([5, 7], cuarta_quinta)
    reparte([6], triton)
    reparte([8, 9, 10, 11], sexta_septima)
    reparte([12], octava)
    reparte([13], mas)
    return normaliza(d)


def ioi_medido(ioi):
    """Distancias entre ataques en semicorcheas. 'otro' se reparte en 5 y 7; 'mas_de_8' en 12."""
    d = {str(k): ioi[k] for k in ["1", "2", "3", "4", "6", "8"]}
    d["5"] = ioi.get("otro", 0) * 0.5
    d["7"] = ioi.get("otro", 0) * 0.5
    d["12"] = ioi.get("mas_de_8", 0)
    return normaliza(d)


def bucle_medido(b):
    d = {"1": b.get("1", 0), "2": b.get("2", 0), "4": b.get("4", 0), "8": b.get("8", 0) + b.get("0", 0)}
    return normaliza(d)


def progresiones_medidas(top, n=14):
    """Top de progresiones de 4 compases. El I mayor se lee como i (falso positivo del 808)."""
    acc = {}
    for prog, cuenta in top:
        acordes = [a.strip() for a in prog.split("–")]
        acordes = ["i" if a == "I" else a for a in acordes]
        clave = tuple(acordes)
        acc[clave] = acc.get(clave, 0) + cuenta
    lista = sorted(acc.items(), key=lambda kv: -kv[1])[:n]
    # Pesos aplanados con raíz cuadrada para que salgan más progresiones distintas
    # (decisión: «progresiones complejas, nada repetitivas»). [REVISAR]
    # Las progresiones de un solo acorde (i – i – i – i) pesan menos: P.P. pide progresiones con movimiento. [REVISAR]
    return [{"acordes": list(k), "peso": r3(v ** 0.5 * (0.35 if len(set(k)) == 1 else 1.0)), "peso_medido": v}
            for k, v in lista]


def carga(nombre):
    with open(os.path.join(DIR_ANALISIS, nombre), encoding="utf-8") as f:
        return json.load(f)


ALTURA = carga("perfil_altura_sin_voz.json")["grupos"]
RITMO = carga("perfil_ritmo_todas_las_notas.json")["grupos"]
AGREG = carga("agregado_por_grupo.json")["por_grupo"]


def perfil_medido(grupo, nombre, tipo, extra):
    a, r, g = ALTURA[grupo], RITMO[grupo], AGREG[grupo]
    pasos, colores = grados_a_pasos(a["grados_por_duracion"])
    inicio, _ = grados_a_pasos(a["grado_inicio_frase"])
    fin, _ = grados_a_pasos(a["grado_fin_frase"])
    sk = r["sk_notas_compas_activo"]
    p = {
        "nombre": nombre,
        "tipo": tipo,
        "fuente": f"Análisis de 108 temas, grupo «{grupo}» ({a['n_temas']} temas)",
        "tempo": {"min": round(g["bpm"]["p25"]), "max": round(g["bpm"]["p75"]), "medio_tiempo": True},
        "grados": {"por_paso": pasos, "colores": colores, "inicio_frase": inicio, "fin_frase": fin},
        "transiciones": transiciones_a_pasos(a["transicion_grados"]),
        "intervalos": intervalos_medidos(a["intervalos_firmados"]),
        "ritmo": {
            "modo": "libre",
            "ataque_pos16": [r3(x) for x in r["prob_ataque_pos16"]],
            "ioi": ioi_medido(r["ioi_semicorcheas"]),
            "notas_por_compas": {"min": round(sk["p25"]), "defecto": round(sk["mediana"]), "max": round(sk["p75"]) + 1},
            "legato": r3(r["legato"]["mediana"] * 0.95),
            "tresillos_pct": r3(min(r["pct_ataques_tresillo"]["mediana"], 9.0) * 0.7),
            "compas_par_densidad": 1.0,
        },
        "bucle_melodico": bucle_medido(r["bucle_melodico"]),
        "progresiones": progresiones_medidas(g["progresiones_4_compases_top"]),
        "adornos": {
            "rafaga": {
                "prob": r3(a["rafaga_prob"]["mediana"]),
                "largo": normaliza({"2": a["rafaga_largo"]["2"], "3": a["rafaga_largo"]["3"],
                                    "4": a["rafaga_largo"]["4"] + a["rafaga_largo"]["5"] + a["rafaga_largo"]["6+"]}),
                "ioi1": r3(a["rafaga_ioi1_pct"]["mediana"]),
            },
            "melisma": {"prob": 0.0},
            "apoyatura": {"prob": 0.0},
        },
        "notas_acorde_pct": round(a["pct_notas_del_acorde_en_pulso"]["mediana"]),
        "registro": {"centro": round(a["registro"]["mediana"]), "rango": round(a["rango"]["mediana"]) + 2},
        "humanizar": {"tiempo_ms": round(r["desvio_en_pulso_ms_mediana"]["mediana"]), "velocity": 8, "retraso_ms": 0},
        "swing": {"pct": 50, "rejilla": 16},
        "velocity": {"min": 80, "max": 112, "acento": 10},
        "extensiones": {"triada": 1.0},
        "revisar": ["progresiones: pesos aplanados con raíz cuadrada", "velocity", "humanizar.velocity", "registro.rango (+2 semitonos de margen)",
                    "ritmo.tresillos_pct (medido 9 %, con falsos positivos hasta 3 %)"],
    }
    for k, v in extra.items():
        if isinstance(v, dict) and isinstance(p.get(k), dict):
            p[k].update(v)
        else:
            p[k] = v
    return p


# ---------------------------------------------------------------- perfiles medidos
TRAP = perfil_medido("TODOS", "Trap", "estilo", {
    "tempo": {"min": 130, "max": 155, "medio_tiempo": True},
    "escalas": {"menor_natural": 0.85, "menor_armonica": 0.08, "frigia": 0.07},
    "ritmo": {"notas_por_compas": {"min": 4, "defecto": 5, "max": 6}},
})
METRO = perfil_medido("Metro Boomin", "Metro Boomin", "productor", {
    "escalas": {"menor_natural": 0.84, "frigia": 0.08, "menor_armonica": 0.08},
    "swing": {"pct": 52, "rejilla": 16},
})
METRO["revisar"] += ["swing (estudio: 0–10 %, sin contrastar)", "escalas (color frigio y armónico)"]
SOUTHSIDE = perfil_medido("Southside", "Southside", "productor", {
    "escalas": {"menor_natural": 0.72, "frigia": 0.2, "menor_armonica": 0.08},
    "velocity": {"min": 90, "max": 120, "acento": 12},
})
# Southside: bII en la armonía en el 24 % de sus temas (color frigio).
SOUTHSIDE["progresiones"] += [{"acordes": ["i", "i", "bII", "i"], "peso": 3}, {"acordes": ["i", "bII", "i", "bII"], "peso": 2}]
SOUTHSIDE["revisar"] += ["escalas (peso de la frigia)", "progresiones con bII (sale del 24 % de temas con bII, no de una progresión medida)"]

# ---------------------------------------------------------------- plantillas para estilos no medidos
POS_RECTO = [0.6, 0.15, 0.35, 0.15, 0.55, 0.15, 0.35, 0.15, 0.58, 0.15, 0.35, 0.15, 0.5, 0.15, 0.35, 0.12]
POS_DRILL = [0.62, 0.08, 0.1, 0.55, 0.1, 0.08, 0.52, 0.12, 0.56, 0.08, 0.1, 0.5, 0.1, 0.08, 0.45, 0.15]
POS_SOUL = [0.8, 0.08, 0.35, 0.12, 0.55, 0.08, 0.35, 0.12, 0.62, 0.08, 0.35, 0.12, 0.5, 0.08, 0.42, 0.2]
POS_NEO = [0.55, 0.05, 0.28, 0.2, 0.4, 0.05, 0.3, 0.2, 0.48, 0.05, 0.28, 0.2, 0.36, 0.05, 0.3, 0.2]
POS_SHUFFLE = [0.6, 0.02, 0.48, 0.02, 0.5, 0.02, 0.45, 0.02, 0.55, 0.02, 0.45, 0.02, 0.5, 0.02, 0.45, 0.02]
POS_RNB = [0.52, 0.15, 0.4, 0.22, 0.45, 0.15, 0.4, 0.22, 0.5, 0.15, 0.4, 0.22, 0.45, 0.15, 0.4, 0.2]
POS_JAZZ = [0.55, 0.15, 0.42, 0.2, 0.48, 0.15, 0.42, 0.2, 0.52, 0.15, 0.42, 0.2, 0.45, 0.15, 0.42, 0.2]

IOI_LENTO = {"2": 0.15, "3": 0.12, "4": 0.3, "6": 0.15, "8": 0.18, "12": 0.1}
IOI_MEDIO = {"1": 0.08, "2": 0.3, "3": 0.15, "4": 0.27, "6": 0.1, "8": 0.07, "12": 0.03}
IOI_RAPIDO = {"1": 0.2, "2": 0.3, "3": 0.18, "4": 0.18, "6": 0.07, "8": 0.05, "12": 0.02}
IOI_DRILL = {"1": 0.05, "2": 0.15, "3": 0.35, "4": 0.12, "5": 0.05, "6": 0.12, "8": 0.1, "12": 0.06}
IOI_SHUFFLE = {"2": 0.45, "4": 0.3, "6": 0.12, "8": 0.1, "12": 0.03}

PASOS_MENOR_RAP = {"1": 0.24, "2": 0.1, "3": 0.18, "4": 0.13, "5": 0.22, "6": 0.08, "7": 0.05}
PASOS_JAZZ = {"1": 0.16, "2": 0.15, "3": 0.18, "4": 0.12, "5": 0.17, "6": 0.1, "7": 0.12}
PASOS_COLOR = {"1": 0.17, "2": 0.15, "3": 0.17, "4": 0.13, "5": 0.17, "6": 0.12, "7": 0.09}
PASOS_SOUL = {"1": 0.22, "2": 0.12, "3": 0.2, "4": 0.08, "5": 0.2, "6": 0.12, "7": 0.06}
PASOS_BLUES = {"1": 0.22, "3": 0.2, "4": 0.15, "b5": 0.05, "5": 0.22, "7": 0.16, "2": 0.05, "6": 0.05}

FIN_ESTABLE = {"1": 0.4, "3": 0.2, "5": 0.3, "2": 0.04, "4": 0.03, "6": 0.02, "7": 0.01}
INICIO_COMUN = {"1": 0.3, "3": 0.2, "5": 0.3, "2": 0.06, "4": 0.06, "6": 0.05, "7": 0.03}


def estilo(clave, nombre, fuente, **k):
    p = {
        "nombre": nombre,
        "tipo": "estilo",
        "fuente": fuente,
        "tempo": k["tempo"],
        "escalas": k["escalas"],
        "grados": {"por_paso": normaliza(k["pasos"]), "colores": k.get("colores", {}),
                   "inicio_frase": INICIO_COMUN, "fin_frase": k.get("fin", FIN_ESTABLE)},
        "transiciones": {},  # sin matriz medida: el motor usa solo pesos de grado e intervalos
        "intervalos": intervalos_por_categoria(*k["intervalos"]),
        "ritmo": {
            "modo": k.get("modo_ritmo", "libre"),
            "ataque_pos16": k["pos16"],
            "ioi": normaliza(k["ioi"]),
            "notas_por_compas": k["densidad"],
            "legato": k["legato"],
            "tresillos_pct": k.get("tresillos", 2),
            "compas_par_densidad": k.get("compas_par", 1.0),
        },
        "bucle_melodico": normaliza(k["bucle"]),
        "progresiones": k["progresiones"],
        "adornos": {
            "rafaga": k.get("rafaga", {"prob": 0.0, "largo": {"2": 1.0}, "ioi1": 0.5}),
            "melisma": {"prob": k.get("melisma", 0.0)},
            "apoyatura": {"prob": k.get("apoyatura", 0.0)},
        },
        "notas_acorde_pct": k["notas_acorde"],
        "registro": k["registro"],
        "humanizar": k["humanizar"],
        "swing": k["swing"],
        "velocity": k["velocity"],
        "extensiones": k.get("extensiones", {"triada": 1.0}),
        "revisar": ["grados (plantilla, no medido)", "intervalos (repartidos desde la descripción del estudio)",
                    "ritmo.ataque_pos16 e ioi (plantilla)", "velocity", "humanizar", "registro"] + k.get("revisar", []),
    }
    return clave, p


def P(acordes, peso, escalas=None):
    d = {"acordes": acordes, "peso": peso}
    if escalas:
        d["escalas"] = escalas
    return d


ESTILOS = dict([
    ("trap", TRAP),
    estilo("drill", "Drill", "Estudio: tabla de drill (UK y Nueva York)",
           tempo={"min": 138, "max": 150, "medio_tiempo": True},
           escalas={"menor_natural": 0.65, "menor_armonica": 0.25, "frigia": 0.1},
           pasos=PASOS_MENOR_RAP, colores={"b2": 0.02},
           intervalos=(0.2, 0.08, 0.2, 0.24, 0.18, 0.01, 0.03, 0.06, 0.0),
           pos16=POS_DRILL, ioi=IOI_DRILL, densidad={"min": 2, "defecto": 3, "max": 4}, legato=0.7,
           compas_par=0.45, bucle={"1": 0.1, "2": 0.6, "4": 0.3},
           progresiones=[P(["i", "i", "i", "i"], 4), P(["i", "i", "bVI", "bVI"], 3), P(["i", "i", "iv", "iv"], 2), P(["i", "i", "bII", "bII"], 1)],
           rafaga={"prob": 0.1, "largo": {"2": 0.8, "3": 0.2}, "ioi1": 0.6},
           notas_acorde=65, registro={"centro": 70, "rango": 17},
           humanizar={"tiempo_ms": 10, "velocity": 8, "retraso_ms": 0}, swing={"pct": 50, "rejilla": 16},
           velocity={"min": 85, "max": 115, "acento": 12},
           revisar=["compas_par_densidad 0,45 («compases alternos casi vacíos»)", "ráfagas en drill (no medidas)"]),
    estilo("boom_bap", "Boom bap", "Estudio: tabla de boom bap",
           tempo={"min": 85, "max": 95, "medio_tiempo": False},
           escalas={"menor_natural": 0.4, "dorica": 0.35, "pentatonica_menor": 0.15, "mayor": 0.1},
           pasos=PASOS_MENOR_RAP,
           intervalos=(0.2, 0.12, 0.18, 0.22, 0.18, 0.01, 0.05, 0.04, 0.0),
           pos16=POS_RECTO, ioi=IOI_MEDIO, densidad={"min": 3, "defecto": 4, "max": 5}, legato=0.6,
           modo_ritmo="chops", bucle={"2": 0.35, "4": 0.65},
           progresiones=[P(["i7", "iv7", "i7", "iv7"], 3), P(["i9", "i9", "bVImaj7", "bVImaj7"], 2), P(["i7", "v7", "i7", "v7"], 2),
                         P(["i7", "bvii7", "bvi7", "bv7"], 1), P(["Imaj7", "IVmaj7", "Imaj7", "IVmaj7"], 1)],
           notas_acorde=65, registro={"centro": 70, "rango": 17},
           humanizar={"tiempo_ms": 12, "velocity": 10, "retraso_ms": 10}, swing={"pct": 58, "rejilla": 16},
           velocity={"min": 75, "max": 110, "acento": 10}, extensiones={"triada": 0.3, "septima": 0.5, "novena": 0.2},
           revisar=["modo de ritmo «chops» (grupos de 1–3 notas y silencio)"]),
    estilo("jazz_rap", "Jazz rap", "Estudio: tabla de jazz rap",
           tempo={"min": 80, "max": 100, "medio_tiempo": False},
           escalas={"dorica": 0.5, "mayor": 0.25, "menor_melodica": 0.1, "mixolidia": 0.15},
           pasos=PASOS_JAZZ, colores={"b2": 0.02, "#4": 0.02},
           intervalos=(0.12, 0.14, 0.26, 0.26, 0.14, 0.01, 0.05, 0.02, 0.0),
           pos16=POS_JAZZ, ioi=IOI_MEDIO, densidad={"min": 4, "defecto": 5, "max": 6}, legato=0.8,
           bucle={"1": 0.2, "2": 0.5, "4": 0.3},
           progresiones=[P(["i9", "IV9", "i9", "IV9"], 3), P(["i7", "i7", "i7", "i7"], 2), P(["iiø7", "V7", "i9", "i9"], 2),
                         P(["ii9", "V13", "Imaj9", "Imaj9"], 2), P(["Imaj7", "vi7", "ii7", "V7"], 1)],
           apoyatura=0.1, notas_acorde=62, registro={"centro": 70, "rango": 17},
           humanizar={"tiempo_ms": 14, "velocity": 10, "retraso_ms": 10}, swing={"pct": 60, "rejilla": 16},
           velocity={"min": 65, "max": 100, "acento": 10}, extensiones={"septima": 0.5, "novena": 0.5},
           revisar=["apoyatura cromática (teoría de jazz general)"]),
    estilo("rnb", "R&B", "Estudio: tabla de R&B contemporáneo",
           tempo={"min": 60, "max": 100, "medio_tiempo": False},
           escalas={"menor_natural": 0.4, "dorica": 0.3, "mayor": 0.3},
           pasos=PASOS_COLOR,
           intervalos=(0.12, 0.13, 0.32, 0.25, 0.12, 0.0, 0.04, 0.02, 0.0),
           pos16=POS_RNB, ioi=IOI_RAPIDO, densidad={"min": 4, "defecto": 5, "max": 7}, legato=1.0,
           bucle={"1": 0.15, "2": 0.55, "4": 0.3},
           progresiones=[P(["bVImaj7", "iv7", "v7", "i7"], 3), P(["i7", "iv7", "bVII7", "bIIImaj7"], 2), P(["i9", "ii7", "i9", "ii7"], 1),
                         P(["iii7", "IVmaj7", "ii7", "ii7"], 2), P(["Imaj7", "vi7", "ii7", "V7"], 2), P(["Imaj9", "vii7", "Imaj9", "vii7"], 1)],
           melisma=0.35, notas_acorde=60, registro={"centro": 64, "rango": 17},
           humanizar={"tiempo_ms": 10, "velocity": 8, "retraso_ms": 0}, swing={"pct": 52, "rejilla": 16},
           velocity={"min": 60, "max": 95, "acento": 8}, extensiones={"septima": 0.5, "novena": 0.5},
           revisar=["melisma al final de frase (sin cifras en las fuentes)", "registro G3–C5 leído en notación científica"]),
    estilo("neo_soul", "Neo soul", "Estudio: tabla de neo soul",
           tempo={"min": 65, "max": 100, "medio_tiempo": False},
           escalas={"dorica": 0.45, "mixolidia": 0.15, "menor_natural": 0.15, "mayor": 0.15, "pentatonica_menor": 0.1},
           pasos=PASOS_COLOR, fin={"1": 0.25, "2": 0.2, "3": 0.15, "4": 0.15, "5": 0.2, "6": 0.03, "7": 0.02},
           intervalos=(0.1, 0.16, 0.32, 0.24, 0.12, 0.0, 0.04, 0.02, 0.0),
           pos16=POS_NEO, ioi=IOI_LENTO, densidad={"min": 2, "defecto": 3, "max": 4}, legato=1.0,
           bucle={"1": 0.1, "2": 0.4, "4": 0.5},
           progresiones=[P(["i7", "IV7", "i7", "IV7"], 3), P(["i9", "IVmaj9", "i9", "IVmaj9"], 2), P(["i7", "bVII", "bVImaj7", "bVII"], 3),
                         P(["Imaj9", "IVmaj9", "iii7", "bVIImaj7"], 2)],
           apoyatura=0.25, notas_acorde=60, registro={"centro": 64, "rango": 17},
           humanizar={"tiempo_ms": 16, "velocity": 10, "retraso_ms": 12}, swing={"pct": 60, "rejilla": 16},
           velocity={"min": 55, "max": 90, "acento": 8}, extensiones={"septima": 0.3, "novena": 0.5, "oncena": 0.2},
           revisar=["fin de frase en 9.ª y 11.ª (pasos 2 y 4)", "registro G3–D5 leído en notación científica"]),
    estilo("soul_clasico", "Soul clásico", "Estudio: tabla de soul clásico",
           tempo={"min": 60, "max": 125, "medio_tiempo": False},
           escalas={"mayor": 0.7, "pentatonica_mayor": 0.15, "mixolidia": 0.15},
           pasos=PASOS_SOUL,
           intervalos=(0.15, 0.1, 0.32, 0.25, 0.13, 0.0, 0.03, 0.02, 0.0),
           pos16=POS_SOUL, ioi=IOI_MEDIO, densidad={"min": 3, "defecto": 4, "max": 5}, legato=0.9,
           bucle={"2": 0.5, "4": 0.5},
           progresiones=[P(["I", "vi", "IV", "V"], 3), P(["I", "IV", "I", "V"], 2), P(["I", "ii7", "IV", "V"], 2),
                         P(["ii7", "V7", "Imaj7", "Imaj7"], 1), P(["I", "IV", "I", "IV"], 2), P(["IV", "iii", "ii", "I"], 1)],
           melisma=0.2, notas_acorde=82, registro={"centro": 65, "rango": 15},
           humanizar={"tiempo_ms": 8, "velocity": 8, "retraso_ms": 0}, swing={"pct": 50, "rejilla": 16},
           velocity={"min": 70, "max": 105, "acento": 10}, extensiones={"triada": 0.7, "septima": 0.3},
           revisar=["registro G3–C5 leído en notación científica"]),
    estilo("blues", "Blues", "Estudio: tabla de blues (8 compases)",
           tempo={"min": 100, "max": 130, "medio_tiempo": False},
           escalas={"blues": 0.45, "pentatonica_menor": 0.3, "mixolidia": 0.15, "pentatonica_mayor": 0.1},
           pasos=PASOS_BLUES, colores={"3": 0.03},
           intervalos=(0.18, 0.18, 0.22, 0.25, 0.12, 0.02, 0.01, 0.02, 0.0),
           pos16=POS_SHUFFLE, ioi=IOI_SHUFFLE, densidad={"min": 2, "defecto": 3, "max": 5}, legato=0.85,
           bucle={"2": 1.0},
           progresiones=[
               P(["I7", "I7", "IV7", "IV7", "I7", "V7", "I7 IV7", "I7 V7"], 3, FAMILIA_MENOR + FAMILIA_MAYOR),
               P(["I7", "V7", "IV7", "IV7", "I7", "V7 IV7", "I7", "V7"], 2, FAMILIA_MENOR + FAMILIA_MAYOR),
               P(["i7", "iv7", "i7", "i7", "bVI7", "V7", "i7", "V7"], 1),
           ],
           apoyatura=0.2, notas_acorde=60, registro={"centro": 67, "rango": 17},
           humanizar={"tiempo_ms": 10, "velocity": 10, "retraso_ms": 0}, swing={"pct": 67, "rejilla": 8},
           velocity={"min": 70, "max": 110, "acento": 12}, extensiones={"septima": 1.0},
           revisar=["tempo por defecto 100–130 (shuffle medio)", "apoyatura b3→3 (en MIDI es propuesta)"]),
])
# Forma AAB del blues: riff de 2 compases repetido y respuesta.
ESTILOS["blues"]["formas"] = {"2": [{"forma": ["A", "A'", "B", "B'"], "peso": 1.0}]}
ESTILOS["boom_bap"]["formas"] = {"4": [{"forma": ["A", "A'"], "peso": 1.0}], "2": [{"forma": ["A", "A'", "A", "A''"], "peso": 1.0}]}

# ---------------------------------------------------------------- acordes (docs/estudio/acordes-por-estilo.md)
def capa(ext, voicings, ritmos, notas, registro, velocity):
    return {"extensiones": normaliza(ext),
            "acordes": {"voicings": normaliza(voicings), "ritmos": normaliza(ritmos), "notas_min": notas[0],
                        "notas_max": notas[1], "registro": registro, "velocity": velocity}}


CAPAS = {
    "trap": capa({"triada": 40, "add9": 20, "septima": 15, "sus2": 10, "quinta": 10, "novena": 5},
                 {"cerrado": 1}, {"sostenido": 65, "pulso": 20, "empujado": 15}, (3, 4), [50, 67], [55, 78]),
    "drill": capa({"triada": 45, "sus4": 20, "septima": 15, "quinta": 10, "add9": 10},
                  {"cerrado": 1}, {"sostenido": 70, "pulso": 30}, (3, 4), [48, 65], [55, 78]),
    "boom_bap": capa({"septima": 45, "novena": 40, "oncena": 10, "triada": 5},
                     {"cerrado": 60, "sin_fundamental": 40}, {"golpes": 45, "sostenido": 35, "pulso": 20}, (4, 4), [50, 67], [55, 80]),
    "jazz_rap": capa({"novena": 45, "oncena": 35, "septima": 20},
                     {"sin_fundamental": 75, "cerrado": 25}, {"charleston": 45, "sostenido": 30, "empujado": 25}, (4, 4), [50, 67], [50, 75]),
    "rnb": capa({"novena": 45, "septima": 35, "oncena": 20},
                {"cerrado": 50, "sin_fundamental": 50}, {"sostenido": 55, "empujado": 25, "pulso": 20}, (4, 4), [48, 64], [48, 72]),
    "neo_soul": capa({"oncena": 45, "novena": 40, "septima": 15},
                     {"sin_fundamental": 70, "cerrado": 30}, {"empujado": 45, "sostenido": 40, "pulso": 15}, (4, 5), [48, 64], [45, 70]),
    "soul_clasico": capa({"triada": 45, "septima": 45, "novena": 10},
                         {"cerrado": 1}, {"gospel": 45, "pulso": 30, "sostenido": 25}, (3, 4), [48, 64], [55, 80]),
    "blues": capa({"septima": 50, "novena": 30, "oncena": 20},
                  {"cerrado": 60, "sin_fundamental": 40}, {"shuffle": 65, "pulso": 20, "sostenido": 15}, (4, 4), [48, 65], [58, 82]),
    "metro_boomin": capa({"triada": 35, "add9": 30, "septima": 20, "novena": 10, "quinta": 5},
                         {"cerrado": 1}, {"sostenido": 70, "pulso": 20, "empujado": 10}, (3, 4), [50, 67], [55, 78]),
    "southside": capa({"triada": 35, "sus2": 25, "quinta": 20, "add9": 10, "septima": 10},
                      {"cerrado": 1}, {"sostenido": 60, "pulso": 40}, (3, 3), [50, 67], [58, 82]),
}
PROG_EXTRA = {
    "trap": [P(["i", "iv", "bII", "V"], 1.5), P(["i", "bVI", "i", "V"], 1.5)],
    "metro_boomin": [P(["i", "iv", "v", "i"], 2), P(["i", "bII7", "i", "bII7"], 1.5)],
    "southside": [P(["i", "i", "V", "V"], 1.5)],
    "drill": [P(["i", "iv", "i", "iv"], 2), P(["i", "bVI", "iiø7", "V"], 1)],
    "boom_bap": [P(["iv7", "iv7", "i7", "i7"], 2), P(["ii7", "V7", "Imaj7", "Imaj7"], 1)],
    "rnb": [P(["Imaj7", "IVmaj7", "Imaj7", "IVmaj7"], 3), P(["ii7", "V7", "Imaj7", "Imaj7"], 2), P(["bVIImaj7", "Imaj7", "bVIImaj7", "Imaj7"], 1)],
    "neo_soul": [P(["ii9", "V13sus", "Imaj9", "Imaj9"], 2), P(["i11", "bVImaj9", "bVII13sus", "i11"], 2)],
    "soul_clasico": [P(["Imaj7", "IVmaj7", "V7sus", "Imaj7"], 2), P(["I", "vi7", "ii7", "V7sus"], 2)],
}
for clave, perfil in list(ESTILOS.items()) + [("metro_boomin", METRO), ("southside", SOUTHSIDE)]:
    perfil.update(CAPAS[clave])
    perfil["progresiones"] = perfil["progresiones"] + PROG_EXTRA.get(clave, [])
    perfil["revisar"] = perfil["revisar"] + ["acordes: pesos de tipo, voicing y ritmo (docs/estudio/acordes-por-estilo.md)"]
# Melodía más arriba en R&B, neo soul y soul para que los acordes quepan debajo. [REVISAR]
for clave in ["rnb", "neo_soul", "soul_clasico"]:
    ESTILOS[clave]["registro"]["centro"] = 67

# ---------------------------------------------------------------- modo acordes (concepto de P.P., 2 dic. 2026)
# La «melodía» son los acordes. Encima, figuras de arpegio y notas que complementan (dentro de la escala).
# Ritmos de figura en ticks (960 por negra): 240 = semicorchea, 320 = corchea de tresillo, 480 = corchea.
def complemento(figuras, inicio, paso_escala, rango, velocity, legato, densidad):
    return {"figuras": [{"ritmo": r, "peso": w} for r, w in figuras], "inicio": inicio, "paso_escala": paso_escala,
            "rango": rango, "velocity": velocity, "legato": legato, "densidad": densidad}


COMP_TRAP = complemento(
    [([0, 320, 640], 3), ([0, 240, 480, 720], 2), ([0, 480, 960, 1440], 2), ([0, 720, 1440], 2),
     ([0, 160, 320, 480, 640, 800], 1)],
    {"0": 3, "8": 3, "12": 2, "4": 1}, 0.15, 14, [70, 100], 0.8, 0.55)
COMP_NEO = complemento(
    [([0, 480, 960], 3), ([0, 240, 480, 720, 960], 2), ([0, 960], 2), ([0, 120], 2)],
    {"8": 3, "12": 2, "4": 1, "0": 1}, 0.35, 12, [50, 80], 1.0, 0.5)
COMPLEMENTOS = {
    "trap": (COMP_TRAP, {"arp8": 40, "tresillo": 35, "arp16": 25}),
    "metro_boomin": (COMP_TRAP, {"arp8": 45, "tresillo": 35, "arp16": 20}),
    "southside": (COMP_TRAP, {"tresillo": 45, "arp16": 35, "arp8": 20}),
    "neo_soul": (COMP_NEO, {"rodado": 60, "arp8": 25, "tresillo": 15}),
}
for clave, perfil in list(ESTILOS.items()) + [("metro_boomin", METRO), ("southside", SOUTHSIDE)]:
    comp, arp = COMPLEMENTOS.get(clave, (COMP_TRAP if clave in ("drill", "boom_bap") else COMP_NEO, {"arp8": 1}))
    perfil["complemento"] = comp
    perfil["arpegios_acorde"] = normaliza(arp)
    if clave not in COMPLEMENTOS:
        perfil["revisar"].append("modo acordes: complemento y arpegios provisionales (pendiente tras validar trap y neo soul)")

PRODUCTORES = {"metro_boomin": METRO, "southside": SOUTHSIDE}

REGLAS = {
    "version": 1,
    "nota": "Archivo generado por herramientas/compilar_reglas.py. No editar a mano: cambiar el script y volver a generarlo.",
    "escalas": ESCALAS,
    "escalas_filtro": ESCALAS_FILTRO,
    "familias": {"menor": FAMILIA_MENOR, "mayor": FAMILIA_MAYOR},
    "combinar": {
        "nota": "Estilo + productor (aprobado el 1 dic. 2026): del productor, grados, transiciones, intervalos y ráfagas; el resto, del estilo. Desde el 2 dic. también el tipo de acorde (add9, sus2...) es del productor. [REVISAR]",
        "del_productor": ["grados", "transiciones", "intervalos", "adornos.rafaga", "extensiones"],
    },
    # Caracteres del modo acordes. [REVISAR: nombres nuevos; el boceto de interfaz usa los de la línea melódica]
    "caracteres": ["Sostenida", "Rítmica", "Arpegiada", "Con adornos", "Pregunta-resp."],
    "estilos": ESTILOS,
    "productores": PRODUCTORES,
}

if __name__ == "__main__":
    os.makedirs(os.path.dirname(SALIDA), exist_ok=True)
    with open(SALIDA, "w", encoding="utf-8") as f:
        json.dump(REGLAS, f, ensure_ascii=False, indent=1)
        f.write("\n")
    print(f"Escrito {os.path.relpath(SALIDA, RAIZ)}: {len(ESTILOS)} estilos, {len(PRODUCTORES)} productores")
