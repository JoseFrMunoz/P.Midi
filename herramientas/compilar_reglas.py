#!/usr/bin/env python3
"""Crea reglas/pmidi_reglas.json (versión 2: solo acordes, estructura 4 + 4) a partir del análisis de los
proyectos de P.P. (docs/analisis/midis_pp/). Sigue la maqueta v6 aprobada por P.P. (21 dic. 2026).

Uso: python3 -I herramientas/compilar_reglas.py [salida]
"""
import datetime
import json
import os
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATOS = os.path.join(RAIZ, "docs", "analisis", "midis_pp")
ESTILOS = {"trap": "Trap", "rage_synth": "Rage / synth", "piano_emocional": "Piano / emocional"}

# Tipos que no se usan por estilo (maqueta v4/v5): en las referencias no hay nada fuera de la escala. [REVISAR]
EXCLUIR = {
    "trap": ["m7b5", "7", "7b9", "dim"],
    "rage_synth": ["7", "7b9"],
    "piano_emocional": ["7", "7b9"],
}
# Ajustes de la maqueta v6 («más variedad»). No están medidos: reparten los pesos de P.P. [REVISAR]
AJUSTES = {
    "peso_acordes_distintos": {"1": 0.12, "2": 1.0, "3": 2.2, "4": 2.0},
    "peso_variacion": {"====": 0.25, "xxxx": 1.3, "===x": 3.0, "==xx": 3.5, "===c": 2.0, "cccc": 2.0},
    "factor_dos_acordes": 1.9,
    "max_pct_dos_acordes": 60.0,
    "partir_factor": 0.8,
    "peso_simples": 0.5,
    "prob_inversion_A2": 0.4,
    "max_tiempos_acorde": 8,
    "grave_minimo": 50,
    # Búsqueda de la parte 4: cómo se puntúa cada candidata (0–100). Pesos no medidos: [REVISAR].
    "puntuacion": {
        "pesos": {"armonia": 0.30, "riqueza": 0.25, "ritmo": 0.15, "voces": 0.15, "estructura": 0.10, "equilibrio": 0.05},
        "acordes_distintos": {"1": 0.15, "2": 0.8, "3": 1.0, "4": 0.95},
        # Al elegir las 10: puntos que se restan por cada opción ya elegida con lo mismo (lista variada).
        "diversidad": {"forma": 3.0, "variacion": 2.5, "inicio": 1.5, "distintos": 1.0},
        "color_extra": 10.0,
        "golpes_min": 1.5,
        "golpes_max": 3.0,
        "parecido_max": 0.7,
    },
}
VARIACIONES = ["====", "xxxx", "===x", "===c", "==xx", "cccc"]


def cargar(nombre):
    with open(os.path.join(DATOS, nombre), encoding="utf-8") as f:
        return json.load(f)


def redondear(d, n=4):
    return {k: round(v, n) for k, v in d.items() if v > 0}


def main(salida):
    perf = cargar("perfiles_estilo.json")
    ritmo = cargar("ritmo_acordes.json")
    est1 = cargar("estructura.json")
    est = cargar("estructura_detalle.json")
    proyectos = cargar("proyectos.json")

    def mezcla(e, clave):
        """Piano / emocional (16 proyectos) se mezcla 50/50 con todos los proyectos. [REVISAR]"""
        a = est[e][clave]
        if e != "piano_emocional":
            return dict(a)
        b = est["todos"][clave]
        return {k: 0.5 * a.get(k, 0) + 0.5 * b.get(k, 0) for k in set(a) | set(b)}

    estilos = {}
    for e, nombre in ESTILOS.items():
        P, R = perf[e], ritmo[e]
        compas8 = {k: v for k, v in mezcla(e, "compas_8_cuando_cambia").items() if "→" in k and ":" not in k}
        estilos[e] = {
            "nombre": nombre,
            "proyectos": P["proyectos"],
            "bpm": P["bpm"],
            "inicio": redondear(P["menor_inicio"]),
            "transiciones": {g: redondear(t) for g, t in P["menor_transiciones"].items()},
            "tipo_por_grado": {g: redondear(t) for g, t in P["menor_tipo_por_grado"].items()},
            "excluir": EXCLUIR[e],
            "formas": redondear(mezcla(e, "forma_del_patron_de_4")),
            "variaciones": redondear({k: v for k, v in mezcla(e, "A_prima_compas_a_compas").items() if k in VARIACIONES}),
            "cambios_otro_grado": redondear(mezcla(e, "compases_5_7_cuando_cambian")),
            "cambios_compas_8": redondear(compas8),
            "pct_dos_acordes": est1[e]["acordes_por_compas"].get("2", 25.0),
            "ritmo": {
                "pos16": R["ataque_pos16"],
                "duracion_negras": R["duracion_negras"],
                "golpes_mediana": R["golpes_por_compas"]["mediana"],
            },
            "voicing": {
                "notas_distintas": {k: v for k, v in P["voicing_notas_distintas"].items() if int(k) >= 3},
                "abertura": P["voicing_abertura"]["mediana"],
                "grave": P["voicing_grave"]["mediana"],
                "doblaje": P["voicing_doblaje"],
            },
        }

    # Progresiones de P.P. (sin repetir acordes seguidos, hasta 8): el motor no puede copiar ninguna entera.
    ciclos = set()
    for p in proyectos:
        seq = []
        for a in p["acordes"]:
            x = f'{a["grado"]}:{a["tipo"]}'
            if not seq or seq[-1] != x:
                seq.append(x)
        if seq:
            ciclos.add(tuple(seq[:8]))

    reglas = {
        "version": 2,
        "fecha": datetime.date.today().isoformat(),
        "fuente": "docs/analisis/midis_pp (176 proyectos de P.P.) y maqueta v6",
        "ajustes": AJUSTES,
        "estilos": estilos,
        "ciclos_pp": [list(c) for c in sorted(ciclos)],
    }
    os.makedirs(os.path.dirname(salida), exist_ok=True)
    with open(salida, "w", encoding="utf-8") as f:
        json.dump(reglas, f, ensure_ascii=False, indent=1)
    print(f"{salida}: {len(estilos)} estilos, {len(ciclos)} progresiones de P.P. bloqueadas")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(RAIZ, "reglas", "pmidi_reglas.json"))
