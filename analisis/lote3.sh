#!/bin/bash
# Uso: lote3.sh <lista.txt>  Idempotente y con bloqueo por tema (varias colas a la vez).
cd "$(dirname "$0")"
. .venv/bin/activate
MODEL=htdemucs
mapfile -t LISTA < "$1"
for W in "${LISTA[@]}"; do
  [ -z "$W" ] && continue
  B=$(basename "$W" .wav)
  [ -f "crudos_$MODEL/$B.json" ] && continue
  mkdir "locks/$B" 2>/dev/null || continue
  s=$(date +%s)
  D="stems_$MODEL/$MODEL/$B"
  if [ ! -f "$D/other.wav" ]; then
    python -m demucs -n "$MODEL" -j 1 -o "stems_$MODEL" "$W" < /dev/null > "logs/$B.demucs.log" 2>&1 || { echo "FALLO_DEMUCS $B"; rmdir "locks/$B"; continue; }
  fi
  python extract.py "$W" "$D" "crudos_$MODEL" < /dev/null > "logs/$B.extract.log" 2>&1 || { echo "FALLO_EXTRACT $B"; tail -2 "logs/$B.extract.log"; rmdir "locks/$B"; continue; }
  for st in other bass; do ffmpeg -nostdin -v error -y -i "$D/$st.wav" -ac 1 -ar 22050 "$D/$st.flac" && rm -f "$D/$st.wav"; done
  rm -f "$D/drums.wav" "$D/vocals.wav"
  echo "OK $B $(( $(date +%s)-s ))s"
done
echo "FIN_LOTE $1"
