# Decisiones de P.Midi

Decisiones tomadas por P.P. (nov. 2026). Cambiar cualquiera requiere su visto bueno.

## Qué es

- **Nombre:** P.Midi (solo la P y la M en mayúscula).
- Plugin para FL Studio que genera MIDI a partir de filtros que configura el usuario.
- **Requisitos:** lo más completo posible, fácil de usar, no monótono. MIDI generado desde cero, sin repetir combinaciones.
- **Objetivo principal:** melodías lo más complejas y completas posible, y que tengan sentido.

## Generación

- **Concepto de melodía** (P.P., 2 dic. 2026): la «melodía» de P.Midi **son los acordes**. La progresión es la base (tríadas, quintas, 7.ª, 9.ª, 11.ª según el estilo; con ritmo, en bloque o arpegiada según el estilo) y sobre ella se trabaja: velocity, swing, arpegios por encima dentro de la escala y notas que complementan. La nota de arriba de los acordes no tiene que formar melodía. Ni bajo ni batería. 8 compases.
- **Un MIDI por capa — aplazado** (P.P., 21 dic. 2026): la separación en capas (acordes, arpegio, adorno, cada una en su MIDI) se hará más adelante. **De momento, cada opción es un solo MIDI complejo** con buenos acordes.
- **Solo acordes, de momento** (P.P., 21 dic. 2026): «vamos a hacerlo más sencillo, vamos a hacer solo acordes». Cada opción es la progresión con sus voicings y el ritmo de acordes del estilo, sin líneas, arpegios ni adornos por encima. Las capas de encima quedan para más adelante.
- **Estilos = los de los MIDI de P.P.** (21 dic. 2026): el filtro de estilo pasa a los estilos de sus proyectos, con reglas sacadas de sus datos (`docs/estudio/reglas-midis-pp.md`): trap, rage / synth y piano / emocional **[REVISAR: nombres y agrupación propuestos por Claude a partir de los nombres de los proyectos]**. Salen drill, boom bap, jazz rap, R&B, neo soul, soul clásico y blues (su investigación queda guardada en `docs/estudio/`).
- **Sin productores** (P.P., 21 dic. 2026): se quita el filtro de productor (Metro Boomin y Southside). El análisis de los 108 temas queda guardado como referencia.
- **Longitud:** 8 compases siempre.
- **Opciones:** **3 por generación** (P.P., 21 dic. 2026; antes 5), complejas, con buenos acordes y progresiones que se mueven, nada repetitivas.
- **Variedad (0–100 %):** controla cuánto se diferencian las 3 opciones entre sí, de menos a más variables.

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
- [x] Desarrollo por partes 1 a 3 (21 dic. 2026). Pendiente: probarlas en FL en Windows (`docs/desarrollo/partes-1-a-3.md`) y las partes 4 y 5.
- [x] **3 opciones por generación** (aclarado el 21 dic. 2026). Ya en la interfaz (parte 3).
- [x] **Parte 4 (P.P., 22 dic. 2026)**, hecha el 22 dic. 2026 (`docs/desarrollo/parte-4.md`). Pendiente: probarla en FL y el visto bueno.
  - selector de sonido de la preescucha: sierra o piano;
  - sin botón «Rehacer»: hace lo mismo que «Generar»;
  - «Generar» busca durante **2 segundos**: genera miles de candidatas y se queda con las 10 que mejor puntúan con las reglas;
  - se ven las 3 mejores y, con una flecha debajo, se despliegan las 7 siguientes en una **lista con desplazamiento** dentro de la ventana, que no crece (P.P., 22 dic. 2026);
  - candados por compás e historial en disco.
- [ ] **Futuras versiones:** selector de escala y de modo (menor o mayor) en el plugin (P.P., 21 dic. 2026). La maqueta v2 solo genera en menor.

## Desarrollo de las partes 1 a 3 (21 dic. 2026, noche)

- P.P.: «continúa hasta la fase 3, incluida. Toma las decisiones que hagan falta sabiendo que busco siempre el mejor resultado». Las partes 1, 2 y 3 se hicieron seguidas, sin visto bueno entre ellas. Lo decidido por Claude va marcado [REVISAR] y está en `docs/desarrollo/partes-1-a-3.md`.
- El motor sigue la maqueta v6 (8 de 9 bien), con dos reglas más:
  - ningún acorde pasa de 8 tiempos y una mitad con 2 acordes los reparte por igual;
  - los compases 5–8 nunca repiten los 1–4.
- Escucha con onda de sierra en lugar del one-shot de piano (P.P., 21 dic. 2026).
- Interfaz:
  - sin productor;
  - 3 estilos y 3 opciones;
  - escala fija en menor natural hasta que llegue el selector;
  - sin play, candados ni historial hasta la parte 4. [REVISAR]
- Ajustes por defecto [REVISAR]:
  - rango C4–C7;
  - swing y humanización a 0 %, porque los proyectos de P.P. van cuantizados;
  - variedad 50, que es la maqueta v6.
- El archivo del plugin es `PMidi.vst3`, porque el punto rompe la herramienta de JUCE. En FL se llama «P.Midi».
