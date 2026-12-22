# P.Midi: guía para Claude Code

Plugin para FL Studio que genera melodías MIDI desde cero. Lee primero:

1. `README.md`: resumen del plugin.
2. `docs/decisiones.md`: decisiones cerradas. No se cambian sin preguntar a P.P.
3. `docs/estudio/reglas-midis-pp.md`: reglas sacadas de los 176 proyectos MIDI de P.P. (la fuente principal).
4. `docs/estudio/estudio-de-estilos.md`: investigación de la versión 1 (8 estilos y productores, ya fuera del filtro) (tempo, swing, escalas, armonía interna, melodía, densidad, rangos, velocity), reglas para P.Midi y reglas para no repetir.
5. `docs/estudio/acordes-por-estilo.md`: tipos de acorde, voicings y ritmo de los acordes por estilo.
6. `docs/analisis/README.md` y `docs/analisis/reglas/*.json`: análisis de 108 temas (trap, Metro, Southside). Queda como referencia; solo rellena huecos.
7. `docs/prompt-desarrollo.md`: tecnología, cómo genera el motor y partes del desarrollo.
8. `docs/diseno/README.md` y `docs/diseno/capturas/`: cómo se ve la interfaz.

## Cómo trabajar

- Idioma: español. Frases cortas y directas.
- Se trabaja por fases. Fases 1 (planteamiento), 2 (aspecto visual), 3 (estudio y análisis de 108 temas) y 4 (prompt de desarrollo) están hechas. Del desarrollo, las partes 1 a 3 (21 dic. 2026, `docs/desarrollo/partes-1-a-3.md`) y la 4 (22 dic. 2026, `docs/desarrollo/parte-4.md`) están hechas; falta probar la 4 en FL y el visto bueno de P.P. Después toca la parte 5.
- El desarrollo se divide en partes. Al terminar cada parte, se prueba y **P.P. da el visto bueno antes de pasar a la siguiente**. No encadenes partes sin ese visto bueno.
- Lo que sea suposición o invención tuya, márcalo como **[REVISAR]**.
- **Siempre** ten en cuenta las reglas medidas en los proyectos de P.P. y la investigación de estilos, progresiones y acordes (`docs/estudio/`). Cada recurso nuevo se contrasta con ellas antes de usarlo (tabla «Recursos técnicos» en `reglas-midis-pp.md`).
- Tecnología: VST3 con JUCE 8 (C++), interfaz nativa, motor como biblioteca aparte. Partes y detalle en `docs/prompt-desarrollo.md`.

## Reglas del generador

- **De momento, solo acordes** (21 dic. 2026): cada opción es un MIDI con la progresión, sus voicings y el ritmo de acordes del estilo. Las capas de encima (arpegios, líneas, adornos) y el MIDI por capa quedan para más adelante. Sin bajo ni batería.
- Estilos: los de los proyectos de P.P. (trap, rage / synth, piano / emocional). Sin productores. Reglas: `docs/estudio/reglas-midis-pp.md`; la investigación solo rellena huecos.
- Siempre 8 compases y **3 opciones** por generación.
- La capa de encima parte de una figura corta (2–4 notas) sacada del acorde, que se desarrolla; nada de notas encadenadas al azar.
- Huella de cada melodía (estilo, tonalidad, progresión, ritmo, intervalos) para descartar repeticiones o casi repeticiones.
- **Nunca copiar progresiones, voicings ni figuras concretas** de los proyectos de P.P. ni de los temas analizados: las reglas son probabilidades.

## Referencias

- `referencias/estilos/<estilo>/` y `referencias/productores/<productor>/`: material que pasa P.P. (melodía aislada o MIDI cuando pueda; si no, audio completo para separar).
- Los audios (`*.wav`, `*.mp3`) están en `.gitignore`. Si hace falta subirlos, preguntar antes.
