#!/usr/bin/env bash
# Genera el juego de MIDIs de escucha de la parte 1 en pruebas/escucha/parte1/.
# Uso: herramientas/generar_escucha.sh [ruta a pmidi-cli]
set -euo pipefail
cd "$(dirname "$0")/.."
CLI="${1:-build/pmidi-cli}"
OUT=pruebas/escucha/parte1
rm -rf "${OUT:?}"/[0-9][0-9]_*  # solo los casos: se conservan LEEME.md, escucha.html y datos.json
mkdir -p "$OUT"

caso() {  # nombre, y el resto son opciones de pmidi-cli
  local nombre="$1"; shift
  "$CLI" "$@" --salida "$OUT/$nombre" > /dev/null
  echo "  $nombre"
}

echo "Generando en $OUT:"
caso 01_trap_Cm                 --estilo trap --tonica C --bpm 140 --semilla 101
caso 02_trap_metro_Dm           --estilo trap --productor metro_boomin --tonica D --bpm 150 --semilla 102
caso 03_trap_southside_Fm       --estilo trap --productor southside --tonica F --bpm 150 --semilla 103
caso 04_solo_metro_Gm           --estilo ninguno --productor metro_boomin --tonica G --bpm 145 --semilla 104
caso 05_solo_southside_Am       --estilo ninguno --productor southside --tonica A --bpm 150 --semilla 105
caso 06_trap_variedad_0         --estilo trap --tonica E --bpm 140 --variedad 0 --semilla 106
caso 07_trap_variedad_100       --estilo trap --tonica E --bpm 140 --variedad 100 --semilla 106
caso 08_drill_Em                --estilo drill --tonica E --bpm 144 --semilla 108
caso 09_boom_bap_Am             --estilo boom_bap --tonica A --bpm 90 --semilla 109
caso 10_jazz_rap_D              --estilo jazz_rap --tonica D --bpm 90 --semilla 110
caso 11_rnb_F                   --estilo rnb --tonica F --bpm 80 --semilla 111
caso 12_neo_soul_Eb             --estilo neo_soul --tonica Eb --bpm 80 --semilla 112
caso 13_soul_clasico_C          --estilo soul_clasico --tonica C --bpm 105 --semilla 113
caso 14_blues_G                 --estilo blues --tonica G --bpm 120 --semilla 114
caso 15_soul_con_southside_C    --estilo soul_clasico --productor southside --tonica C --bpm 100 --semilla 115
