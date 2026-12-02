# P.Midi

Plugin para FL Studio que genera **melodías MIDI desde cero** según estilo, productor, tonalidad, escala y octavas. El tempo se lee del proyecto.

> **Estado:** fases 1 a 4 cerradas: planteamiento, aspecto visual, estudio con el análisis de 108 temas y prompt de desarrollo (1 dic. 2026). Tecnología: VST3 con JUCE (C++). **Parte 1 del desarrollo (motor) hecha, pendiente del visto bueno de P.P.**

![Ventana principal](docs/diseno/capturas/main.png)

## Qué hace

- Genera **melodía con su capa de acordes** (tríadas, quintas, add9, sus, 7.ª, 9.ª y 11.ª según el estilo). Ni bajo ni batería.
- Cada vez que se genera salen **5 opciones de 8 compases**, sin repetir combinaciones (huella e historial).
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
- Rueda de **variedad** (0–100 %): cuanto más alta, más distintas son las 5 opciones entre sí.

## Otras funciones

- Preescucha con sonido interno.
- Bloquear compases y regenerar solo el resto.
- Arrastrar cada opción al Piano Roll o la Playlist de FL.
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
docs/prompt-desarrollo.md       Prompt de desarrollo: tecnología, motor y partes
docs/estudio/                   Estudio de los 8 estilos y de los productores (Markdown y Word) y notas de investigación
docs/analisis/                  Análisis de 108 temas: reglas en JSON, validación y datos por tema
analisis/                       Código Python del análisis
docs/diseno/                    Especificación visual, capturas y fuente del boceto
referencias/estilos/<estilo>/   Temas, MIDIs o loops de referencia por estilo
referencias/productores/<prod>/ Unos 10 temas de referencia por productor
reglas/pmidi_reglas.json        Reglas que lee el motor (se genera con herramientas/compilar_reglas.py)
src/motor/                      Motor generador (C++ sin JUCE)
src/cli/                        pmidi-cli: genera las 5 opciones como .mid sin FL
pruebas/                        Pruebas del motor y MIDIs de escucha (pruebas/escucha/)
herramientas/                   Scripts: compilar reglas, generar la escucha
third_party/                    nlohmann/json (MIT)
```

## Probar el motor (sin FL)

Hace falta CMake y un compilador de C++20.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
build/pmidi-cli --estilo trap --productor metro_boomin --tonica C --bpm 140 --semilla 7 --salida salida/
build/pmidi_pruebas
```

`pmidi-cli --ayuda` lista todas las opciones. Con `--lote 200` el informe hace la media de 200 generaciones.

## Hoja de ruta

1. ✅ Planteamiento
2. ✅ Aspecto visual (boceto v2)
3. ✅ Estudio exhaustivo de estilos y productores con las referencias de P.P. (108 temas analizados)
4. ✅ Prompt para Claude Code ([docs/prompt-desarrollo.md](docs/prompt-desarrollo.md))
5. ⬜ Desarrollo por partes; cada parte se prueba y P.P. da el visto bueno antes de seguir
