# P.Midi: guía para Claude Code

Plugin para FL Studio que genera melodías MIDI desde cero. Lee primero:

1. `README.md`: resumen del plugin.
2. `docs/decisiones.md`: decisiones cerradas. No se cambian sin preguntar a P.P.
3. `docs/estudio/estudio-de-estilos.md`: perfiles de reglas por estilo y productor (tempo, swing, escalas, armonía interna, melodía, densidad, rangos, velocity), reglas para P.Midi y reglas para no repetir.
4. `docs/estudio/acordes-por-estilo.md`: tipos de acorde, voicings y ritmo de los acordes por estilo.
5. `docs/analisis/README.md` y `docs/analisis/reglas/*.json`: probabilidades medidas en 108 temas (trap, Metro, Southside). El generador las lee como datos.
6. `docs/prompt-desarrollo.md`: tecnología, cómo genera el motor y partes del desarrollo.
7. `docs/diseno/README.md` y `docs/diseno/capturas/`: cómo se ve la interfaz.

## Cómo trabajar

- Idioma: español. Frases cortas y directas.
- Se trabaja por fases. Fases 1 (planteamiento), 2 (aspecto visual), 3 (estudio y análisis de 108 temas) y 4 (prompt de desarrollo) están hechas. Toca el desarrollo por partes.
- El desarrollo se divide en partes. Al terminar cada parte, se prueba y **P.P. da el visto bueno antes de pasar a la siguiente**. No encadenes partes sin ese visto bueno.
- Lo que sea suposición o invención tuya, márcalo como **[REVISAR]**.
- Tecnología: VST3 con JUCE 8 (C++), interfaz nativa, motor como biblioteca aparte. Partes y detalle en `docs/prompt-desarrollo.md`.

## Reglas del generador

- Melodía con su capa de acordes, sin bajo ni batería. La complejidad de los acordes (tríada, quinta, add9, sus, 7.ª, 9.ª, 11.ª/13.ª) depende del estilo: `docs/estudio/acordes-por-estilo.md`. Las notas fuertes de la melodía caen en el acorde.
- Siempre 8 compases y 5 opciones por generación.
- Cada melodía parte de un motivo corto (2–4 notas) que se desarrolla; nada de notas encadenadas al azar.
- Huella de cada melodía (estilo, tonalidad, progresión, ritmo, intervalos) para descartar repeticiones o casi repeticiones.
- Productores: extraer reglas, estructura y recursos de su forma de componer. **Nunca copiar sus melodías ni patrones concretos.**

## Referencias

- `referencias/estilos/<estilo>/` y `referencias/productores/<productor>/`: material que pasa P.P. (melodía aislada o MIDI cuando pueda; si no, audio completo para separar).
- Los audios (`*.wav`, `*.mp3`) están en `.gitignore`. Si hace falta subirlos, preguntar antes.
