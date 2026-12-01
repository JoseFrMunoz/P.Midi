# Análisis de los temas de referencia

108 temas de P.P. (trap: Metro Boomin, Southside, los dos juntos y otros productores). Hecho el 1 dic. 2026. Las reglas que salen de aquí están **aprobadas por P.P.** y resumidas en [estudio-de-estilos.md](../estudio/estudio-de-estilos.md#reglas-para-pmidi-trap-metro-boomin-y-southside).

## Cómo se hizo

1. Separar pistas con Demucs (htdemucs): 90 s de cada tema con voz y los instrumentales enteros.
2. Notas de la melodía y del bajo con Basic Pitch; camino de Viterbi para quedarse con la línea melódica.
3. Pulso, compases y acordes con madmom; tonalidad por votación de 10 estimadores (Essentia y madmom).
4. Estadísticas por tema y luego por grupo (cada tema pesa igual). Diferencias Metro vs Southside con Mann-Whitney y corrección de Benjamini-Hochberg.

El código está en [`/analisis`](../../analisis/); `ESTADO.md` explica cada decisión.

## Archivos

| Carpeta | Qué hay |
|---|---|
| `reglas/perfil_altura_sin_voz.json` | Grados, transiciones entre grados, intervalos, inicio y fin de frase. Por grupo. Incluye la prueba Metro vs Southside. |
| `reglas/perfil_ritmo_todas_las_notas.json` | Probabilidad de ataque por semicorchea, distancia entre ataques, densidad, ráfagas y plantillas rítmicas por compás. |
| `reglas/agregado_por_grupo.json` | Tempo, tonalidades, progresiones de acordes y bucles. |
| `validacion/` | Pistas de prueba con melodía conocida, BPM y tonalidad contra datos publicados, contraste con htdemucs_ft. |
| `datos/` | Estadísticas de cada tema (sin las notas transcritas) y lista de temas con su productor. |

Grupos en los JSON: `Metro Boomin`, `Southside`, `Metro + Southside`, `Otro productor (trap)`, `TODOS`, `Solo instrumentales`.

## Cómo leer las reglas

- **Esqueleto** = la melodía (la misma nota repetida a 1–2 semicorcheas cuenta como una). **Ráfagas** = esas repeticiones rápidas; se añaden como adorno.
- La altura sale de los tramos sin voz; el ritmo, de todas las notas (correlación 0,97 con los instrumentales).
- Grados en semitonos desde la tónica: `1, b2, 2, b3, 3, 4, #4, 5, b6, 6, b7, 7`. Solo temas en menor.
- Metro vs Southside son tendencias, no reglas firmes (ninguna pasa la corrección por pruebas múltiples).
- Al combinar filtros: el productor marca grados, intervalos y ráfagas; el estilo marca tempo, ritmo y densidad.
- Valen para trap. Los otros 7 estilos usan las reglas de la investigación.

## Fiabilidad

- Pistas de prueba: nota exacta F1 0,63 (0,82 sin voz). Tonalidad 7/8, BPM 8/8.
- Datos publicados: BPM 12/12; tónica coherente 10/12.
- Separador más preciso (8 temas): estadísticas ±2 puntos, 76 % de notas iguales, tonalidad 7/8.

No se suben los audios, las pistas separadas ni las melodías transcritas de cada tema (derechos de autor; no hacen falta para el plugin).
