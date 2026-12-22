# P.Midi

Plugin VST3 para FL Studio que genera **progresiones de acordes MIDI** con el estilo de los proyectos de P.P.: 3 opciones de 8 compases cada vez, que se arrastran al Piano Roll o a la Playlist. El tempo se lee del proyecto.

> **Estado (21 dic. 2026):** partes 1, 2 y 3 del desarrollo hechas (motor, plugin mínimo e interfaz completa). Falta probarlo en FL en Windows: ver [docs/desarrollo/partes-1-a-3.md](docs/desarrollo/partes-1-a-3.md), con cómo instalarlo y qué comprobar.

![Ventana del plugin](docs/diseno/capturas/plugin/main_pizarra.png)

## Qué hace

- **Solo acordes** de momento: progresión, voicings y ritmo de acordes del estilo. Ni bajo ni batería. Las capas de encima (arpegios, líneas, adornos) y un MIDI por capa llegarán más adelante.
- Estructura de los MIDI de P.P.: un patrón de 4 compases y los compases 5–8 como copia con variación (otro grado, otro acorde en el compás 8, otro color…), nunca idéntica.
- **3 opciones de 8 compases** por generación, con progresiones distintas y sin repetir nada del historial (huella).
- Nunca copia una progresión de los proyectos de P.P.: las reglas son probabilidades medidas en sus 176 proyectos.

## Filtros (arriba)

| Filtro | Valores |
|---|---|
| Estilo | Trap, Rage / synth, Piano / emocional (los de los proyectos de P.P.) |
| Tonalidad | C a B |
| Escala | Menor natural (el selector de escala y modo llegará en una versión futura) |
| Tempo | Se lee de FL, no se elige |

## Desplegable «Ajustes»

- Rango de octavas (desde / hasta, en notación de FL).
- Swing y humanización (por defecto 0 %: los proyectos de P.P. van cuantizados).
- **Variedad** (0–100): 0 = pesos de P.P. tal cual, 50 = lo aprobado en la maqueta v6, 100 = más movimiento.

## Estado (partes 4 y 5, y futuras versiones)

- Parte 4 (hecha el 22 dic. 2026, pendiente de probar en FL; `docs/desarrollo/parte-4.md`):
  - preescucha con selector de sonido (sierra o piano);
  - «Generar» busca durante 2 segundos las 10 mejores opciones: se ven las 3 primeras y una flecha despliega una lista con las 7 siguientes;
  - candados por compás;
  - historial en disco.
- Parte 5: rendimiento e instrucciones de instalación.
- Futuras versiones: selector de escala y modo; capas por encima de los acordes y un MIDI por capa.

## Aspecto visual

- Compacto (820 × 500 por defecto, un 25–35 % más pequeño) y redimensionable.
- Configuración en ventana aparte (rueda dentada, arriba a la derecha): paleta y tamaño (75–150 %).
- Paletas monocromas, nada de neón: **Pizarra** (por defecto, muy oscura), Carbón, Sepia y Niebla (clara).
- Fuentes incrustadas: Inter, Space Grotesk y JetBrains Mono (OFL).

Todo el detalle está en [docs/diseno](docs/diseno/README.md); capturas del plugin en `docs/diseno/capturas/plugin/`.

## Estructura

```
CLAUDE.md                       Instrucciones para Claude Code
docs/decisiones.md              Todas las decisiones tomadas
docs/prompt-desarrollo.md       Prompt de desarrollo: tecnología, motor y partes
docs/desarrollo/                Qué se hizo en cada parte, cómo instalarlo y qué comprobar
docs/estudio/                   Reglas de los proyectos de P.P. e investigación de estilos y acordes
docs/analisis/                  Análisis (proyectos de P.P. y 108 temas)
analisis/                       Código Python del análisis y maquetas
docs/diseno/                    Especificación visual, capturas y fuente del boceto
reglas/pmidi_reglas.json        Reglas que lee el motor (herramientas/compilar_reglas.py)
recursos/fuentes/               Fuentes incrustadas en el plugin (OFL)
src/motor/                      Motor generador (C++ sin JUCE)
src/cli/                        pmidi-cli: genera las opciones como .mid sin FL
src/plugin/                     Plugin JUCE: procesador, ventana y aspecto
pruebas/                        Pruebas del motor y páginas de escucha (pruebas/escucha/)
herramientas/                   Compilar reglas, generar la escucha, capturas de la ventana
.github/workflows/compilacion.yml  Compila en Windows y Linux, pasa las pruebas y pluginval
third_party/                    nlohmann/json (MIT)
```

## Compilar y probar

Hace falta CMake 3.22+ y un compilador de C++20. JUCE 8 y Catch2 se descargan solos. En Windows lo compila GitHub Actions (artefacto `PMidi-vst3-windows`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
build/pmidi-cli --estilo trap --tonica A --bpm 140 --semilla 41 --salida salida/
```

```bash
build/pmidi_pruebas
```

`pmidi-cli --ayuda` lista las opciones. Con `--lote 300` da la media de 300 generaciones. Sin el plugin: `-DPMIDI_PLUGIN=OFF`.

## Hoja de ruta

1. ✅ Planteamiento
2. ✅ Aspecto visual (boceto v2)
3. ✅ Estudio exhaustivo de estilos y productores con las referencias de P.P. (108 temas analizados)
4. ✅ Prompt para Claude Code ([docs/prompt-desarrollo.md](docs/prompt-desarrollo.md))
5. 🟡 Desarrollo por partes: 1 (motor), 2 (plugin mínimo) y 3 (interfaz) hechas; pendiente probarlas en FL. La 4 (búsqueda de 2 s, preescucha, candados, historial en disco) está hecha, pendiente de probar. Falta la 5 (pulido)
