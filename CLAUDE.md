# P.Midi: guía para Claude Code

Plugin para FL Studio que genera melodías MIDI desde cero. Lee primero:

1. `README.md`: resumen del plugin.
2. `docs/decisiones.md`: decisiones cerradas. No se cambian sin preguntar a P.P.
3. `docs/estudio/estudio-de-estilos.md`: perfiles de reglas por estilo y productor (tempo, swing, escalas, armonía interna, melodía, densidad, rangos, velocity) y reglas para no repetir.
4. `docs/diseno/README.md` y `docs/diseno/capturas/`: cómo se ve la interfaz.

## Cómo trabajar

- Idioma: español. Frases cortas y directas.
- Se trabaja por fases. Fase 1 (planteamiento) y fase 2 (aspecto visual) están hechas. Falta el estudio con referencias (fase 3) y el prompt de desarrollo.
- El desarrollo se divide en partes. Al terminar cada parte, se prueba y **P.P. da el visto bueno antes de pasar a la siguiente**. No encadenes partes sin ese visto bueno.
- Lo que sea suposición o invención tuya, márcalo como **[REVISAR]**.
- Tecnología del plugin (formato y framework): **por decidir**. Proponla con pros y contras antes de escribir código; no la des por hecha.

## Reglas del generador

- Melodía en sentido amplio: líneas de una nota, acordes y arpegios, y todo se exporta. La progresión de acordes guía también las notas fuertes de la línea. Ni bajo ni batería.
- **Pendiente de decidir:** cómo combinar acordes, arpegios y líneas en el resultado. Se decide **después de analizar los MIDI reales de P.P. sacados con P.MidiExtractor**. Opciones: por secciones, por capas o selector de modo. No lo programes hasta que P.P. lo decida.
- Siempre 8 compases y **un solo resultado** por generación. Varios resultados y la rueda de variedad quedan para versiones futuras; no los programes ahora.
- Cada melodía parte de un motivo corto (2–4 notas) que se desarrolla; nada de notas encadenadas al azar.
- Huella de cada melodía (estilo, tonalidad, progresión, ritmo, intervalos) para descartar repeticiones o casi repeticiones.
- Productores: extraer reglas, estructura y recursos de su forma de componer. **Nunca copiar sus melodías ni patrones concretos.**

## Referencias

- `referencias/estilos/<estilo>/` y `referencias/productores/<productor>/`: material que pasa P.P. (melodía aislada o MIDI cuando pueda; si no, audio completo para separar).
- Los audios (`*.wav`, `*.mp3`) están en `.gitignore`. Si hace falta subirlos, preguntar antes.
