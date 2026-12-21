#!/usr/bin/env python3
"""Inventario de los MIDI de P.P. (referencias/midis/).

Cada carpeta es un proyecto de FL: «<n.º> - <nombre> - <BPM> BPM - <tonalidad>».
Cada .mid es un canal (patrón) exportado por P.MidiExtractor, sin batería.

Saca, por archivo: notas, compases, polifonía, registro, duraciones y un papel
(acordes, melodía, arpegio, bajo, adorno) a partir del contenido y del nombre.

Uso: python3 -I analisis/midis_pp/inventario.py referencias/midis salida.json
"""
import json
import os
import re
import statistics
import sys

import mido

NOTAS = {"Do": 0, "Do#": 1, "Reb": 1, "Re": 2, "Re#": 3, "Mib": 3, "Mi": 4, "Fa": 5, "Fa#": 6, "Solb": 6,
         "Sol": 7, "Sol#": 8, "Lab": 8, "La": 9, "La#": 10, "Sib": 10, "Si": 11}
RX_CARPETA = re.compile(r"^(?:(?P<num>\d+)\s*-\s*)?(?P<nombre>.*?)\s*-\s*(?P<bpm>[\d.]+)\s*BPM\s*-\s*(?P<ton>\S+)\s+(?P<modo>mayor|menor)\s*$")

PALABRAS = [  # (papel por nombre, palabras)
    ("bajo", ["BASS", "808", "SUB"]),
    ("pad", ["PAD", "STRING", "CHOIR", "ORCHESTRAL", "CELLO", "VIOLA", "VIOLIN", "ESEMBLE", "ENSEMBLE"]),
    ("teclas", ["PIANO", "KEYS", "KEY]", "EPIANO", "RHODES", "KEYZONE", "ORGAN"]),
    ("campana", ["BELL"]),
    ("adorno", ["EAR CANDY", "ACCENT", "FX", "VOX", "RISER", "REVERSE"]),
    ("lead", ["LEAD", "PLUCK", "SYNTH", "ARP", "FLUTE", "MELODY", "SEQUENCER", "GUITAR"]),
]


def papel_por_nombre(n):
    u = n.upper()
    for papel, palabras in PALABRAS:
        if any(p in u for p in palabras):
            return papel
    return "sin nombre"


def leer_notas(ruta):
    m = mido.MidiFile(ruta)
    ppq = m.ticks_per_beat
    notas = []
    for pista in m.tracks:
        t = 0
        on = {}
        for msg in pista:
            t += msg.time
            if msg.type == "note_on" and msg.velocity > 0:
                on.setdefault((msg.channel, msg.note), []).append((t, msg.velocity))
            elif msg.type in ("note_off", "note_on") and on.get((msg.channel, msg.note)):
                ini, vel = on[(msg.channel, msg.note)].pop(0)
                notas.append((ini / ppq, max(t - ini, 1) / ppq, msg.note, vel))
    notas.sort()
    return notas, ppq


def describir(notas):
    if not notas:
        return None
    # Golpes: notas que empiezan juntas (a menos de 1/16 de negra).
    golpes = []
    for n in notas:
        if golpes and n[0] - golpes[-1][0][0] < 1 / 16:
            golpes[-1].append(n)
        else:
            golpes.append([n])
    tam = [len(g) for g in golpes]
    alturas = [n[2] for n in notas]
    fin = max(n[0] + n[1] for n in notas)
    return {
        "notas": len(notas),
        "golpes": len(golpes),
        "notas_por_golpe": round(statistics.mean(tam), 2),
        "pct_golpes_acorde": round(100 * sum(1 for x in tam if x >= 3) / len(tam), 1),
        "compases": round(fin / 4, 2),
        "altura_min": min(alturas),
        "altura_max": max(alturas),
        "altura_mediana": statistics.median(alturas),
        "dur_mediana_negras": round(statistics.median(n[1] for n in notas), 3),
        "ioi_mediano_negras": round(statistics.median([b[0][0] - a[0][0] for a, b in zip(golpes, golpes[1:])]), 3) if len(golpes) > 1 else None,
        "vel_min": min(n[3] for n in notas),
        "vel_max": max(n[3] for n in notas),
        "clases": len({a % 12 for a in alturas}),
    }


def papel_por_contenido(d, nombre):
    """Acordes si casi todos los golpes tienen 3+ notas; bajo si es grave y de una nota; arpegio si
    es de una nota, rápido y repetitivo; melodía si es de una nota y se mueve; adorno si hay muy pocas notas."""
    if d["notas"] <= 4:
        return "adorno"
    if d["pct_golpes_acorde"] >= 50:
        return "acordes"
    if d["altura_mediana"] < 48 and d["notas_por_golpe"] < 1.5:
        return "bajo"
    if d["notas_por_golpe"] >= 1.6:
        return "acordes parciales"
    if d["ioi_mediano_negras"] is not None and d["ioi_mediano_negras"] <= 0.25 and d["clases"] <= 6:
        return "arpegio"
    return "melodía"


def main(base, salida):
    proyectos = []
    for carpeta in sorted(os.listdir(base)):
        ruta = os.path.join(base, carpeta)
        if not os.path.isdir(ruta):
            continue
        mt = RX_CARPETA.match(carpeta)
        p = {"carpeta": carpeta, "num": None, "nombre": carpeta, "bpm": None, "tonica": None, "modo": None, "canales": []}
        if mt:
            p.update(num=int(mt["num"]) if mt["num"] else None, nombre=mt["nombre"].strip(), bpm=float(mt["bpm"]),
                     tonica=NOTAS.get(mt["ton"]), modo=mt["modo"])
        for f in sorted(os.listdir(ruta)):
            if not f.lower().endswith(".mid"):
                continue
            try:
                notas, ppq = leer_notas(os.path.join(ruta, f))
            except Exception as e:  # archivo dañado
                p["canales"].append({"archivo": f, "error": str(e)})
                continue
            d = describir(notas)
            if d is None:
                p["canales"].append({"archivo": f, "vacio": True})
                continue
            nombre = re.sub(r"\s+\d+\.mid$", "", f, flags=re.I)
            d.update(archivo=f, canal=nombre, ppq=ppq, papel_nombre=papel_por_nombre(nombre),
                     papel=papel_por_contenido(d, nombre))
            p["canales"].append(d)
        proyectos.append(p)
    with open(salida, "w", encoding="utf-8") as fh:
        json.dump(proyectos, fh, ensure_ascii=False, indent=1)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
