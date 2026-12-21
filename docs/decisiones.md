# Decisiones de P.Midi

Decisiones tomadas por P.P. (nov. 2026). Cambiar cualquiera requiere su visto bueno.

## Qué es

- **Nombre:** P.Midi (solo la P y la M en mayúscula).
- Plugin para FL Studio que genera MIDI a partir de filtros que configura el usuario.
- **Requisitos:** lo más completo posible, fácil de usar, no monótono. MIDI generado desde cero, sin repetir combinaciones.
- **Objetivo principal:** melodías lo más complejas y completas posible, y que tengan sentido.

## Generación

- **Concepto de melodía** (P.P., 2 dic. 2026): la «melodía» de P.Midi **son los acordes**. La progresión es la base (tríadas, quintas, 7.ª, 9.ª, 11.ª según el estilo; con ritmo, en bloque o arpegiada según el estilo) y sobre ella se trabaja: velocity, swing, arpegios por encima dentro de la escala y notas que complementan. La nota de arriba de los acordes no tiene que formar melodía. Ni bajo ni batería. Siguen 8 compases y 5 opciones. **En prueba con trap y neo soul hasta el visto bueno de P.P.**
- **Un MIDI por capa** (P.P., 21 dic. 2026): cada opción se exporta en varios MIDI, uno por capa (acordes, arpegio o línea de encima, adorno…), para arrastrar cada uno a un instrumento distinto en FL, como en los proyectos de P.P.
- **Estilos = los de los MIDI de P.P.** (21 dic. 2026): el filtro de estilo pasa a los estilos de sus proyectos, con reglas sacadas de sus datos (`docs/estudio/reglas-midis-pp.md`): trap, rage / synth y piano / emocional **[REVISAR: nombres y agrupación propuestos por Claude a partir de los nombres de los proyectos]**. Salen drill, boom bap, jazz rap, R&B, neo soul, soul clásico y blues (su investigación queda guardada en `docs/estudio/`).
- **Sin productores** (P.P., 21 dic. 2026): se quita el filtro de productor (Metro Boomin y Southside). El análisis de los 108 temas queda guardado como referencia.
- **Longitud:** 8 compases siempre.
- **Opciones:** 5 por generación, dinámicas y con progresiones complejas, nada repetitivas.
- **Variedad (0–100 %):** controla cuánto se diferencian las 5 opciones entre sí, de menos a más variables.

## Filtros

- **Tempo:** se lee automáticamente del proyecto de FL.
- **Estilo:** trap, boom bap, R&B, blues, drill, neo soul, jazz rap, soul clásico.
- **Productor:** Metro Boomin y Southside, de momento. Independiente del estilo; si se combinan (aunque no peguen), se aplican los dos.
- **Tonalidad y escala.**
- **Rango de octavas.**

## Funciones extra

- Swing y humanización de tiempos y velocities.
- Bloquear compases para regenerar solo el resto.
- Arrastrar cada MIDI al Piano Roll.
- Preescucha con sonido interno.
- Historial de opciones anteriores.
- **Descartado:** elegir nota de inicio o de cierre.

## Aspecto visual

- Filtros en la parte de arriba.
- Rango de octavas, humanizar, swing y variedad en un desplegable («Ajustes»).
- Paleta y tamaño en una ventana de configuración (botón arriba a la derecha).
- Paletas monocromas, nada de neón; la de por defecto, oscura (Pizarra).
- Plugin compacto: al menos un 25 % más pequeño por defecto. Ventana redimensionable.
- Desplegables tan anchos como su texto más largo.

## Estudio

- Estudio exhaustivo de cada estilo antes de desarrollar, guardado como perfiles para generar rápido.
- **Productores:** fuentes escritas completas (entrevistas, desgloses), unos 10 temas de referencia por productor que pasa P.P., y un perfil final con los patrones comunes.
- **Finalidad:** extraer reglas, estructura y recursos (no copiar patrones) para generar MIDIs nuevos.
- P.P. pasa las referencias con la melodía aislada o en MIDI cuando pueda; si no, en audio completo para separarla con herramientas.

## Reglas del generador (aprobadas el 1 dic. 2026)

- Reglas de trap, Metro Boomin y Southside medidas en 108 temas de P.P. Detalle en `docs/estudio/estudio-de-estilos.md` y datos en `docs/analisis/reglas/`.
- La melodía tiene dos capas: **esqueleto** (las notas) y **ráfagas** (repeticiones rápidas de la misma nota, como adorno).
- **Productor = modo de filtrado aparte de los estilos**, con su perfil completo. Se usa solo (estilo «Ninguno») o junto a un estilo.
- Al combinar filtros: el **productor** marca grados, intervalos y ráfagas; el **estilo** marca tempo, ritmo y densidad.
- Metro vs Southside: tendencias, no reglas firmes.
- Las reglas van en un archivo de datos (JSON) aparte, para retocarlas sin tocar el código.

## Tecnología (decidida el 1 dic. 2026)

- Plugin **VST3** de instrumento, hecho con **JUCE 8 en C++**. **Solo Windows.** Uso propio: no se vende.
- Interfaz con componentes nativos de JUCE (sin WebView).
- Motor generador como biblioteca aparte, con un programa de línea de órdenes para probarlo sin FL.
- Preescucha con un **piano sencillo**.
- Por dentro, alturas en números MIDI; en la interfaz, notación de FL (C5 = Do central).
- Detalle y partes del desarrollo en `docs/prompt-desarrollo.md`.

## Pendiente

- [x] Estudio exhaustivo de estilos y productores leyendo las páginas completas.
- [x] Lista de temas de referencia (109 temas de Drive) y análisis de 108.
- [x] Decidir la tecnología del plugin.
- [x] Prompt para Claude Code (`docs/prompt-desarrollo.md`), pendiente del visto bueno de P.P.
- [ ] Desarrollo por partes. La parte 1 se rehace con el planteamiento v2 (`docs/prompt-desarrollo.md`), pendiente del visto bueno de P.P.
- [ ] **Pasar a generar 3 MIDI** (P.P., 21 dic. 2026). Pendiente: no se genera nada todavía. **[REVISAR: confirmar si son 3 opciones por generación en vez de 5, o 3 MIDI (capas) por opción]**. Cuando se confirme, cambiar `prompt-desarrollo.md`, `CLAUDE.md` y el boceto.
