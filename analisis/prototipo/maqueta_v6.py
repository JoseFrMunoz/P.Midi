#!/usr/bin/env python3
"""Maqueta v6 de P.Midi: la v5 (solo acordes, estructura 4 + 4) con más variedad.

P.P. sobre la v5 (21 dic. 2026): «demasiado monótonos y repetitivos», «más variedad». Cambios:
1. Forma del patrón de 4: AAAA pesa mucho menos y las formas con 3 o 4 acordes distintos pesan más. [REVISAR]
2. Más acordes distintos: más compases partidos en dos acordes (sin pasar de la mitad). [REVISAR]
3. A′: la copia idéntica pesa poco; mandan «compás 8 otro acorde», «compases 7–8», «otro grado» y los
   cambios de color. Si sale «igual», el compás 8 cambia de color igualmente. [REVISAR]
4. Ritmo: un patrón base y una variante; los compases 2 y 4 llevan la variante, y el compás 8 lleva
   un remate propio. Ninguna opción va sostenida del todo: la opción 1 lleva un ritmo amplio. [REVISAR]
5. El mismo acorde ya no repite siempre el voicing: en A′ puede cambiar de inversión. [REVISAR]
6. Ajuste tras la escucha: ningún acorde pasa de 8 tiempos y una mitad con 2 acordes los reparte por igual. [REVISAR]

Las probabilidades de base siguen siendo las de los proyectos de P.P. (estructura_detalle.json); solo se
reparten los pesos hacia el lado más variado de lo que P.P. ya usa.

Uso: python3 -I analisis/prototipo/maqueta_v6.py <estilo> <tónica 0-11> <bpm> <semilla> <carpeta_salida>
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import maqueta_v5 as v5  # noqa: E402
from maqueta import elegir  # noqa: E402

# Peso por número de acordes distintos en el patrón de 4. [REVISAR]
PESO_DISTINTOS = {1: 0.12, 2: 1.0, 3: 2.2, 4: 2.0}
# Reparto de A′ hacia las variaciones que mueven algo. [REVISAR]
PESO_VAR = {"====": 0.25, "xxxx": 1.3, "===x": 3.0, "==xx": 3.5, "===c": 2.0, "cccc": 2.0}


class MaquetaV6(v5.MaquetaV5):
    def patron_A(self):
        viejo = v5.PESO_FORMA
        formas = v5.mezcla(self.estilo, "forma_del_patron_de_4")
        v5.PESO_FORMA = {k: PESO_DISTINTOS[len(set(k))] for k in formas}
        try:
            return super().patron_A()
        finally:
            v5.PESO_FORMA = viejo

    def variacion(self, compases, forma):
        original = v5.mezcla
        estilo = self.estilo

        def mezcla(est, clave):
            p = original(est, clave)
            if clave == "A_prima_compas_a_compas" and est == estilo:
                p = {k: v * PESO_VAR.get(k, 1.0) for k, v in p.items()}
            return p

        v5.mezcla = mezcla
        try:
            segunda, nombre = super().variacion(compases, forma)
        finally:
            v5.mezcla = original
        if nombre == "igual":  # nunca una copia exacta: al menos el compás 8 cambia de color
            g, t = segunda[3]
            for _ in range(10):
                t2 = self.tipo(g)
                if t2 and t2 != t:
                    segunda[3] = (g, t2)
                    return segunda, "compás 8 otro color"
            nuevo = self.grado_siguiente(g, {g})
            if nuevo:
                segunda[3] = (nuevo, self.tipo(nuevo))
                return segunda, f"compás 8 otro acorde ({g} → {nuevo})"
        return segunda, nombre

    def progresion(self):
        # Más compases partidos: se sube el peso de «2 acordes por compás» solo dentro de esta llamada. [REVISAR]
        apc = v5.EST1[self.estilo]["acordes_por_compas"]
        viejo = apc.get("2", 25)
        apc["2"] = min(60.0, viejo * 1.9)
        try:
            for _ in range(200):
                prog, rec = super().progresion()
                if self.equilibrada(prog):
                    return prog, rec
            return prog, rec
        finally:
            apc["2"] = viejo

    @staticmethod
    def equilibrada(prog):
        """Trap opción 2 de la v6 sonó mal (6 + 10 tiempos por mitad): ningún acorde pasa de 8 tiempos y,
        si una mitad tiene solo 2 acordes, duran lo mismo. [REVISAR]"""
        if any(a["dur"] > 8 for a in prog):
            return False
        for m in (0, 16):
            durs = [a["dur"] for a in prog if m <= a["inicio"] < m + 16]
            if len(durs) <= 2 and len(set(durs)) > 1:
                return False
        return True

    def variante(self, base):
        """Variante del patrón de 1 compás: mueve, quita o añade un golpe (nunca el del tiempo 1)."""
        r = self.r
        pos = {i: p for i, p in enumerate(self.R["ataque_pos16"])}
        golpes = list(base)
        accion = r.choice(["mover", "añadir", "añadir", "quitar"] if len(golpes) > 1 else ["añadir", "añadir"])
        if accion == "quitar":
            golpes.pop(r.randrange(1, len(golpes)))
        elif accion == "mover":
            k = r.randrange(1, len(golpes))
            t = golpes[k][0] + r.choice([-0.5, 0.5])
            if 0.5 <= t <= 3.5 and all(abs(t - x) > 0.4 for i, (x, _) in enumerate(golpes) if i != k):
                golpes[k] = (t, golpes[k][1])
        else:
            for _ in range(20):
                t = elegir(r, pos) / 4
                if t > 0 and all(abs(t - x) > 0.4 for x, _ in golpes):
                    golpes.append((t, 0.5))
                    break
        golpes.sort()
        # Duraciones: cada golpe dura hasta el siguiente como mucho.
        return [(t, min(d, (golpes[i + 1][0] if i + 1 < len(golpes) else 4) - t)) for i, (t, d) in enumerate(golpes)]

    def remate(self, base):
        """Compás 8: el patrón base con un empuje en la segunda mitad (corcheas o semicorcheas). [REVISAR]"""
        r = self.r
        golpes = [g for g in base if g[0] < 2]
        inicio = r.choice([2.0, 2.5, 3.0])
        paso = r.choice([0.5, 0.5, 0.25]) if self.estilo != "piano_emocional" else 0.5
        t = inicio
        while t < 4:
            golpes.append((t, paso))
            t += paso if r.random() < 0.7 else 2 * paso
        golpes.sort()
        return [(t, min(d, (golpes[i + 1][0] if i + 1 < len(golpes) else 4) - t)) for i, (t, d) in enumerate(golpes)]

    def capa_acordes(self, prog, voces, receta):
        r = self.r
        base = self.ritmo_compas()
        if receta == {"amplio"}:  # opción 1: pocos golpes largos (tiempo 1 y un empuje)
            base = [(0.0, 2.5)] + ([(2.5, 1.5)] if r.random() < 0.5 else [(3.0, 1.0)])
        var = self.variante(base)
        fin = self.remate(base) if receta != {"amplio"} or r.random() < 0.6 else self.variante(var)
        por_compas = {k: (base if k % 2 == 0 else var) for k in range(8)}
        por_compas[7] = fin
        notas = []
        for a, v in zip(prog, voces):
            golpes = []
            for k in range(a["inicio"] // 4, (a["inicio"] + a["dur"] - 1) // 4 + 1):
                for t, d in por_compas[k]:
                    tt = 4 * k + t
                    if a["inicio"] <= tt < a["inicio"] + a["dur"]:
                        golpes.append((tt - a["inicio"], min(d, a["inicio"] + a["dur"] - tt)))
            if not golpes or golpes[0][0] > 0:  # un acorde nuevo siempre suena al entrar
                golpes.insert(0, (0.0, min(a["dur"], golpes[0][0] if golpes else a["dur"])))
            for t, d in golpes:
                abs_t = a["inicio"] + t
                vel = 74 + (8 if abs_t % 4 == 0 else (3 if abs_t % 1 == 0 else -4)) + 2 * ((int(abs_t) // 4) % 4) + r.randint(-5, 5)
                for k, n in enumerate(v):
                    notas.append((abs_t, max(0.2, d), n, max(40, min(110, vel - 2 * k)), 0))
        return notas

    def opcion(self, usadas, indice=0):
        prog, recursos = self.progresion()
        voces, previo, bajo_previo, vistos = [], None, None, {}
        for a in prog:
            clave = (a["grado"], a["tipo"])
            v = vistos.get(clave)
            # En A′ el mismo acorde puede cambiar de inversión (un 40 %). [REVISAR]
            if v is None or (a["inicio"] >= 16 and self.r.random() < 0.4):
                nuevo = self.voicing(a, previo, bajo_previo)
                v = nuevo if v is None or nuevo != v else self.invertir(v)
            vistos.setdefault(clave, v)
            previo, bajo_previo = v, v[0]
            voces.append(v)
        rec = {"amplio"} if indice == 0 else {"bloque"}
        notas = self.sin_solapes(sorted(self.capa_acordes(prog, voces, rec)))
        return {"progresion": prog, "voces": voces, "receta": sorted(rec), "recursos": recursos, "notas": notas}

    @staticmethod
    def invertir(v):
        """Sube la nota más grave de las de arriba una octava (el bajo se queda)."""
        bajo, resto = v[0], sorted(v[1:])
        if len(resto) < 2 or resto[0] + 12 > 84:
            return v
        return [bajo] + sorted(resto[1:] + [resto[0] + 12])


if __name__ == "__main__":
    v5.MaquetaV5 = MaquetaV6  # main() de la v5 crea la clase por nombre
    v5.main(*sys.argv[1:6])
