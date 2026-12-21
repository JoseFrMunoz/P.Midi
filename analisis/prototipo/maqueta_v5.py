#!/usr/bin/env python3
"""Maqueta v5 de P.Midi: solo acordes con la estructura 4 + 4 de los MIDI de P.P.

Reglas (docs/analisis/midis_pp/estructura.json y estructura_detalle.json, 21 dic. 2026):
1. Patrón A de 4 compases con una de las formas de P.P. (AAAA, AABB, ABAB, ABCC, ABAC, AAAB...): cada letra
   es un acorde; las letras nuevas siguen las transiciones entre grados de P.P.; un acorde por compás
   (el 73 % de los compases) y a veces dos (el segundo adelanta el acorde del compás siguiente).
2. A′ (compases 5–8) es la copia de A con una de las variaciones de P.P.: igual (44 %), todo sobre otro grado
   (16 %, sobre todo I → V e IV → I), solo el compás 8 con otro acorde u otro color, compases 7–8, color en
   toda la mitad...
3. Ritmo de acordes: un patrón de 1 compás con las posiciones y duraciones del estilo, que se repite en los
   4 compases y se copia en A′; el compás 8 a veces añade un golpe. Opción 1: acordes sostenidos.
4. Tipo de acorde por grado y voicings: como la v4 (perfiles de P.P., dentro de la escala, voicings abiertos
   con notas comunes); el mismo acorde repite su voicing.

Uso: python3 -I analisis/prototipo/maqueta_v5.py <estilo> <tónica 0-11> <bpm> <semilla> <carpeta_salida>
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from maqueta import DATOS, GRADOS, NOMBRES, TIPOS, Maqueta, elegir, simbolo  # noqa: E402

TIPOS_OK = set(TIPOS)

EST = json.load(open(os.path.join(DATOS, "estructura_detalle.json"), encoding="utf-8"))
EST1 = json.load(open(os.path.join(DATOS, "estructura.json"), encoding="utf-8"))
# Formas con poco peso para opciones «complejas» pero sin perder el bucle: AAAA (un solo acorde) pesa la mitad. [REVISAR]
PESO_FORMA = {"AAAA": 0.5}
# Variaciones de A′ que la maqueta sabe hacer (las demás formas medidas son mezclas raras de estas).
VARIACIONES = {"====": "igual", "xxxx": "otro grado", "===x": "compás 8 otro acorde", "===c": "compás 8 otro color",
               "==xx": "compases 7–8", "cccc": "otro color en la mitad"}


def mezcla(est, clave):
    """Pesos del estilo; para piano / emocional (16 proyectos) se mezclan con los de todos. [REVISAR]"""
    a = EST[est][clave]
    if est != "piano_emocional":
        return a
    b = EST["todos"][clave]
    return {k: 0.5 * a.get(k, 0) + 0.5 * b.get(k, 0) for k in set(a) | set(b)}


class MaquetaV5(Maqueta):
    def __init__(self, *a):
        super().__init__(*a)
        self.T = dict(self.T)
        self.T["excluir"] = self.T["excluir"] | ({"7", "7b9"})  # en las referencias, nada fuera de la escala

    def medidos(self, grado):
        """Tipos de acorde que P.P. usa en ese grado y que caben en la escala (sin reservas genéricas)."""
        pesos = self.P[f"{self.modo}_tipo_por_grado"].get(grado, {})
        return {k: v * (0.5 if k in ("quinta", "mayor", "menor", "sus2", "sus4") else 1.0) for k, v in pesos.items()
                if k in TIPOS_OK and k not in self.T["excluir"] and self.en_escala(grado, k)}

    def valido(self, grado):
        return grado in GRADOS and bool(self.medidos(grado))

    def tipo(self, grado):
        pesos = self.medidos(grado)
        return elegir(self.r, pesos) if pesos else None

    def grado_siguiente(self, actual, usados):
        tr = self.P[f"{self.modo}_transiciones"].get(actual, {})
        sig = {k: v for k, v in tr.items() if self.valido(k) and k not in usados}
        if not sig:
            sig = {k: v for k, v in self.P[f"{self.modo}_inicio"].items() if self.valido(k) and k not in usados}
        return elegir(self.r, sig) if sig else None

    def patron_A(self):
        r = self.r
        formas = {k: v * PESO_FORMA.get(k, 1.0) for k, v in mezcla(self.estilo, "forma_del_patron_de_4").items()}
        for _ in range(300):
            forma = elegir(r, formas)
            letras = sorted(set(forma), key=forma.index)
            grados = {letras[0]: elegir(r, {k: v for k, v in self.P[f"{self.modo}_inicio"].items() if self.valido(k)})}
            ok = True
            for L in letras[1:]:
                g = self.grado_siguiente(grados[letras[letras.index(L) - 1]], set(grados.values()))
                if not g:
                    ok = False
                    break
                grados[L] = g
            if not ok:
                continue
            # El ciclo tiene que volver: del último compás al primero (o a la variación) debe ser natural.
            tipos = {L: self.tipo(g) for L, g in grados.items()}
            if any(t is None for t in tipos.values()):
                continue
            compases = [(grados[L], tipos[L]) for L in forma]
            if tuple(compases) in self.ciclos_pp or tuple(dict.fromkeys(compases)) in self.ciclos_pp:
                continue  # no copiar el patrón de un proyecto de P.P.
            return forma, compases
        raise RuntimeError("no sale patrón")

    def variacion(self, compases, forma):
        r = self.r
        pesos = {k: v for k, v in mezcla(self.estilo, "A_prima_compas_a_compas").items() if k in VARIACIONES}
        if forma == "AAAA":  # un solo acorde: A′ tiene que moverse (otro grado u otro acorde en el 8) [REVISAR]
            pesos = {k: v for k, v in pesos.items() if k in ("xxxx", "===x", "==xx")}
        var = elegir(r, pesos)
        nombre = VARIACIONES[var]
        segunda = list(compases)
        if nombre == "otro grado":
            # Todo el patrón sobre otro grado: el salto de fundamental se elige de los cambios medidos (I → V, IV → I...).
            cambios = mezcla(self.estilo, "compases_5_7_cuando_cambian")
            for _ in range(50):
                c = elegir(r, cambios)
                desde, hacia = c.split(" → ")
                salto = (GRADOS[hacia] - GRADOS[desde]) % 12
                inv = {v: k for k, v in GRADOS.items()}
                nueva, mapa = [], {}
                for g, t in compases:
                    if (g, t) not in mapa:  # cada acorde de A se convierte una sola vez: A′ sigue siendo copia
                        g2 = inv[(GRADOS[g] + salto) % 12]
                        mapa[(g, t)] = (g2, self.tipo(g2) if self.valido(g2) else None)
                    if mapa[(g, t)][1] is None:
                        break
                    nueva.append(mapa[(g, t)])
                if len(nueva) == 4:
                    return nueva, f"compases 5–8 sobre otro grado ({desde} → {hacia})"
            return segunda, "igual"
        if nombre in ("compás 8 otro acorde", "compases 7–8"):
            cambios = {k: v for k, v in mezcla(self.estilo, "compas_8_cuando_cambia").items() if "→" in k and ":" not in k}
            desde = compases[3][0]
            opciones = {k.split(" → ")[1]: v for k, v in cambios.items() if k.split(" → ")[0] == desde}
            if not opciones:
                opciones = {g: 1.0 for g in (self.grado_siguiente(desde, {desde}),) if g}
            hacia = elegir(r, opciones) if opciones else None
            if hacia and self.valido(hacia):
                segunda[3] = (hacia, self.tipo(hacia))
                if nombre == "compases 7–8":
                    segunda[2] = segunda[3]
                return segunda, f"{nombre} ({desde} → {hacia})"
            return segunda, "igual"
        if nombre in ("compás 8 otro color", "otro color en la mitad"):
            idx = [3] if nombre == "compás 8 otro color" else [0, 1, 2, 3]
            for k in idx:
                g, t = segunda[k]
                for _ in range(10):
                    t2 = self.tipo(g)
                    if t2 and t2 != t:
                        segunda[k] = (g, t2)
                        break
            return segunda, nombre
        return segunda, "igual"

    def progresion(self):
        r = self.r
        forma, A = self.patron_A()
        A2, var = self.variacion(A, forma)
        compases = A + A2
        prog = []
        p2 = EST1[self.estilo]["acordes_por_compas"].get("2", 25) / 100
        # Qué compases de A llevan dos acordes: se decide en A y se copia en A′.
        partidos = {k for k in range(3) if r.random() < p2 * 0.8}
        for k, (g, t) in enumerate(compases):
            sig = compases[(k + 1) % 8]
            # Dos acordes en el compás: la segunda mitad adelanta el acorde siguiente (si es otro). [REVISAR]
            if sig[0] != g and (k % 4) in partidos:
                prog.append({"grado": g, "tipo": t, "inicio": 4 * k, "dur": 2, "recurso": ""})
                prog.append({"grado": sig[0], "tipo": sig[1], "inicio": 4 * k + 2, "dur": 2, "recurso": "adelanto"})
            elif prog and prog[-1]["grado"] == g and prog[-1]["tipo"] == t and prog[-1]["inicio"] // 16 == k // 4:
                prog[-1]["dur"] += 4  # mismo acorde seguido dentro de la mitad: un solo acorde largo
            else:
                prog.append({"grado": g, "tipo": t, "inicio": 4 * k, "dur": 4, "recurso": ""})
        # Si el adelanto ya puso el acorde, el compás siguiente lo continúa.
        limpia = []
        for a in prog:
            if limpia and limpia[-1]["grado"] == a["grado"] and limpia[-1]["tipo"] == a["tipo"] and limpia[-1]["inicio"] + limpia[-1]["dur"] == a["inicio"] and a["inicio"] % 16 != 0:
                limpia[-1]["dur"] += a["dur"]
            else:
                limpia.append(a)
        self.bajo_grados = False
        self.pedal = False
        self.anticipa = False
        self.forma = forma
        return limpia, [f"forma {forma}", f"A′: {var}"]

    def ritmo_compas(self):
        """Patrón de ritmo de 1 compás con las posiciones y duraciones del estilo (se repite)."""
        r, R = self.r, self.R
        pos = {i: p for i, p in enumerate(R["ataque_pos16"])}
        n = max(1, round(r.gauss(R["golpes_por_compas"]["mediana"], 0.7)))
        ps = {0}
        while len(ps) < n:
            ps.add(elegir(r, pos))
        ps = sorted(ps)
        durs = {float(k): w for k, w in R["duracion_negras"].items()}
        golpes = []
        for i, p in enumerate(ps):
            t = p / 4
            hueco = (ps[i + 1] / 4 if i + 1 < len(ps) else 4) - t
            golpes.append((t, min(hueco, float(elegir(r, durs)))))
        return golpes

    def capa_acordes(self, prog, voces, receta):
        r = self.r
        notas = []
        sostenido = receta == {"voces"}
        ritmo = self.ritmo_compas()
        # Compás 8: a veces añade un golpe (las variaciones de A′ «añaden notas» un 11 %). [REVISAR]
        extra = None
        if not sostenido and r.random() < 0.35:
            libres = [p for p in (6, 10, 12, 14) if all(abs(p / 4 - t) > 0.4 for t, _ in ritmo)]
            if libres:
                extra = r.choice(libres) / 4
        for a, v in zip(prog, voces):
            if sostenido:
                golpes = [(0.0, a["dur"])]
            else:
                golpes = []
                for k in range(a["inicio"] // 4, (a["inicio"] + a["dur"] - 1) // 4 + 1):
                    patron = list(ritmo) + ([(extra, 0.5)] if extra is not None and k == 7 else [])
                    for t, d in sorted(patron):
                        tt = 4 * k + t
                        if a["inicio"] <= tt < a["inicio"] + a["dur"]:
                            golpes.append((tt - a["inicio"], min(d, a["inicio"] + a["dur"] - tt)))
                if not golpes or golpes[0][0] > 0:  # un acorde nuevo siempre suena al entrar
                    golpes.insert(0, (0.0, min(a["dur"], golpes[0][0] if golpes else a["dur"])))
            for t, d in golpes:
                vel = 76 + (6 if (a["inicio"] + t) % 4 == 0 else 0) + 2 * ((int(a["inicio"] + t) // 4) % 4) + r.randint(-4, 4)
                for k, n in enumerate(v):
                    notas.append((a["inicio"] + t, max(0.2, d), n, max(40, vel - 2 * k), 0))
        return notas

    def opcion(self, usadas, indice=0):
        prog, recursos = self.progresion()
        # Mismo acorde, mismo voicing (las referencias copian el patrón de 4 en A′).
        voces, previo, bajo_previo, vistos = [], None, None, {}
        for a in prog:
            clave = (a["grado"], a["tipo"])
            v = vistos.get(clave) or self.voicing(a, previo, bajo_previo)
            vistos[clave] = v
            previo, bajo_previo = v, v[0]
            voces.append(v)
        rec = {"voces"} if indice == 0 else {"bloque"}
        notas = self.sin_solapes(sorted(self.capa_acordes(prog, voces, rec)))
        return {"progresion": prog, "voces": voces, "receta": sorted(rec), "recursos": recursos, "notas": notas}


def main(estilo, tonica, bpm, semilla, salida):
    mq = MaquetaV5(estilo, int(tonica), float(bpm), int(semilla))
    os.makedirs(salida, exist_ok=True)
    resumen, vistos = [], set()
    i = 0
    while len(resumen) < 3:
        op = mq.opcion(set(), len(resumen))
        clave = tuple((a["grado"], a["tipo"]) for a in op["progresion"])
        i += 1
        if clave in vistos and i < 30:
            continue  # las 3 opciones con progresiones distintas
        vistos.add(clave)
        archivo = f"opcion{len(resumen) + 1}.mid"
        mq.escribir(op, os.path.join(salida, archivo), f"P.Midi {estilo} opción {len(resumen) + 1}")
        resumen.append({"archivo": archivo, "receta": op["receta"], "recursos": op["recursos"],
                        "acordes": [f'{simbolo(a)} ({a["dur"]}t)' for a in op["progresion"]],
                        "notas": [[round(t, 4), round(d, 4), n, v, c] for t, d, n, v, c in op["notas"]]})
    json.dump({"estilo": estilo, "tonalidad": f"{NOMBRES[int(tonica)]} menor", "bpm": float(bpm), "opciones": resumen},
              open(os.path.join(salida, "caso.json"), "w", encoding="utf-8"), ensure_ascii=False)
    for o in resumen:
        print(o["archivo"], "|", ", ".join(o["recursos"]))
        print("    ", " – ".join(o["acordes"]))


if __name__ == "__main__":
    main(*sys.argv[1:6])
