#!/usr/bin/env bash
# Genera un caso por estilo con el motor C++ en pruebas/escucha/parte1/ y su datos.json para la página.
# Uso: herramientas/generar_escucha.sh [ruta a pmidi-cli]
set -euo pipefail
cd "$(dirname "$0")/.."
CLI="${1:-build/pmidi-cli}"
OUT=pruebas/escucha/parte1
rm -rf "${OUT:?}"/[0-9][0-9]_*  # solo los casos: se conservan escucha.html y datos.json
mkdir -p "$OUT"

caso() {  # nombre, y el resto son opciones de pmidi-cli
  local nombre="$1"; shift
  "$CLI" "$@" --salida "$OUT/$nombre" > /dev/null
  echo "  $nombre"
}

echo "Generando en $OUT:"
caso 01_trap             --estilo trap            --tonica A --bpm 140 --semilla 41
caso 02_rage_synth       --estilo rage_synth      --tonica E --bpm 140 --semilla 42
caso 03_piano_emocional  --estilo piano_emocional --tonica D --bpm 130 --semilla 43

python3 -I - "$OUT" > "$OUT/datos.json" <<'PY'
import glob, json, os, sys
base = sys.argv[1]
ETQ = {"trap": "Trap", "rage_synth": "Rage / synth", "piano_emocional": "Piano / emocional"}
casos = []
for d in sorted(glob.glob(os.path.join(base, "[0-9][0-9]_*"))):
    c = json.load(open(os.path.join(d, "caso.json"), encoding="utf-8"))
    ops = []
    for k, o in enumerate(c["opciones"]):
        t, mitad = 0, [[], []]
        for x in o["acordes"]:
            mitad[0 if t < 16 else 1].append(x.split(" (")[0])
            t += int(x.split("(")[1].rstrip("t)"))
        ops.append({"caracter": f"Opción {k + 1}", "prog": " – ".join(mitad[0]) + "  ‖  " + " – ".join(mitad[1]),
                    "capas": "ritmo amplio (pocos golpes largos)" if o["receta"] == ["amplio"] else "ritmo del estilo que cambia entre compases",
                    "recursos": ", ".join(o["recursos"]),
                    "n": [[t2, d2, n, v, 1] for t2, d2, n, v, _ in o["notas"]]})
    casos.append({"id": os.path.basename(d), "titulo": f'{ETQ[c["estilo"]]} en {c["tonalidad"]}', "bpm": c["bpm"], "ops": ops})
json.dump(casos, sys.stdout, ensure_ascii=False, separators=(",", ":"))
PY
echo "  datos.json"
