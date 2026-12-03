# P.Midi

Plugin para FL Studio que genera **melodías MIDI desde cero** según estilo, productor, tonalidad, escala y octavas. El tempo se lee del proyecto.

> **Estado:** fase 2 cerrada (aspecto visual). Falta el estudio exhaustivo con referencias y el prompt para Claude Code. Aún no hay código.

![Ventana principal](docs/diseno/capturas/main.png)

## Qué hace

- Genera **melodía en sentido amplio**: líneas de una nota, acordes y arpegios, todo dinámico. Ni bajo ni batería.
- Cada vez que se genera sale **un solo resultado de 8 compases**, sin repetir combinaciones (huella e historial). En versiones futuras se ampliará a más resultados, con variaciones o resultados ligeramente distintos.
- Melodías complejas, completas, dinámicas y con sentido dentro del estilo.

## Filtros (arriba)

| Filtro | Valores |
|---|---|
| Estilo | Trap, drill, boom bap, jazz rap, R&B, neo soul, soul clásico, blues |
| Productor | Ninguno, Metro Boomin, Southside. Independiente del estilo: si se combinan, se aplican los dos |
| Tonalidad | C a B |
| Escala | Según estilo, menor natural, menor armónica, frigia, dórica, mayor, blues |
| Tempo | Se lee de FL, no se elige |

## Desplegable «Ajustes»

- Rango de octavas (desde / hasta).
- Swing y humanización de tiempos y velocities (por defecto, el valor del perfil del estilo).
- Rueda de **variedad** (0–100 %): queda para versiones futuras, cuando haya varios resultados.

## Otras funciones

- Preescucha con sonido interno.
- Bloquear compases y regenerar solo el resto.
- Arrastrar el resultado al Piano Roll o la Playlist de FL.
- Historial de generaciones anteriores.
- Descartado: elegir nota de inicio o de cierre.

## Aspecto visual

- Compacto (820 × 500 por defecto, un 25–35 % más pequeño) y redimensionable.
- Configuración en ventana aparte (rueda dentada, arriba a la derecha): paleta y tamaño (75–150 %).
- Paletas monocromas, nada de neón: **Pizarra** (por defecto, muy oscura), Carbón, Sepia y Niebla (clara).
- Desplegables tan anchos como su texto más largo.

Todo el detalle está en [docs/diseno](docs/diseno/README.md).

## Estructura

```
CLAUDE.md                       Instrucciones para Claude Code
docs/decisiones.md              Todas las decisiones tomadas
docs/estudio/                   Estudio de los 8 estilos y de los productores
docs/diseno/                    Especificación visual, capturas y fuente del boceto
referencias/estilos/<estilo>/   Temas, MIDIs o loops de referencia por estilo
referencias/productores/<prod>/ Unos 10 temas de referencia por productor
src/                            Código (cuando empiece el desarrollo)
herramientas/                   Herramientas utilizadas para P.Midi (P.MidiExtractor)
```

## Herramientas utilizadas

- [P.MidiExtractor](https://github.com/JoseFrMunoz/P.MidiExtractor): extrae los MIDI melódicos de mis proyectos de FL Studio como referencias para P.Midi. Más en [herramientas](herramientas/README.md).

## Hoja de ruta

1. ✅ Planteamiento
2. ✅ Aspecto visual (boceto v2)
3. ⬜ Estudio exhaustivo de estilos y productores con las referencias de P.P.
4. ⬜ Prompt para Claude Code
5. ⬜ Desarrollo por partes; cada parte se prueba y P.P. da el visto bueno antes de seguir
