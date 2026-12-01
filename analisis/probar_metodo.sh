#!/bin/bash
# Uso: VARS... ./probar_metodo.sh  -> imprime resumen de evaluación sintética con el método indicado
cd "$(dirname "$0")"; . .venv/bin/activate
T=$(mktemp -d); OUT=$T python metrics.py crudos_htdemucs/SINT_*.json > /dev/null
mv metricas metricas_bak_$$; mv $T metricas; python evaluar_sint.py | head -22; mv metricas $T; mv metricas_bak_$$ metricas; rm -rf $T
