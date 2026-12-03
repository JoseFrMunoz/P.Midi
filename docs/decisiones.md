# Decisiones de P.Midi

Decisiones tomadas por P.P. (nov. 2026). Cambiar cualquiera requiere su visto bueno.

## Qué es

- **Nombre:** P.Midi (solo la P y la M en mayúscula).
- Plugin para FL Studio que genera MIDI a partir de filtros que configura el usuario.
- **Requisitos:** lo más completo posible, fácil de usar, no monótono. MIDI generado desde cero, sin repetir combinaciones.
- **Objetivo principal:** melodías lo más complejas y completas posible, y que tengan sentido.

## Generación

- **Melodía en sentido amplio:** líneas de una nota, acordes y arpegios; para P.P. los acordes también son melodía. Ni bajo ni batería. *(Cambiado el 3 dic. 2026; antes ponía «ni acordes».)*
- **Mezcla dentro del resultado:** pendiente. Cómo mezclar acordes, arpegios y líneas dentro del resultado: **se decide después de analizar mis MIDI reales** sacados con P.MidiExtractor, para ver cómo los mezclo yo en mis proyectos. Opciones sobre la mesa: por secciones (unos compases con acordes y otros con arpegio o línea), por capas (acordes de fondo y línea encima) o un selector de modo (acordes, arpegio, línea o mezcla).
- **Longitud:** 8 compases siempre.
- **Resultados:** uno solo por generación, dinámico y con progresiones complejas, nada repetitivo. *(Cambiado el 3 dic. 2026; antes eran 5 opciones.)*
- **Versiones futuras:** ampliar a varios resultados, con variaciones del primero o resultados ligeramente distintos.
- **Variedad (0–100 %):** se aplaza a versiones futuras, cuando haya varios resultados (controlará cuánto se diferencian entre sí).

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
- Rango de octavas, humanizar y swing en un desplegable («Ajustes»). La variedad se añadirá ahí en versiones futuras.
- Paleta y tamaño en una ventana de configuración (botón arriba a la derecha).
- Paletas monocromas, nada de neón; la de por defecto, oscura (Pizarra).
- Plugin compacto: al menos un 25 % más pequeño por defecto. Ventana redimensionable.
- Desplegables tan anchos como su texto más largo.

## Estudio

- Estudio exhaustivo de cada estilo antes de desarrollar, guardado como perfiles para generar rápido.
- **Productores:** fuentes escritas completas (entrevistas, desgloses), unos 10 temas de referencia por productor que pasa P.P., y un perfil final con los patrones comunes.
- **Finalidad:** extraer reglas, estructura y recursos (no copiar patrones) para generar MIDIs nuevos.
- P.P. pasa las referencias con la melodía aislada o en MIDI cuando pueda; si no, en audio completo para separarla con herramientas.

## Pendiente

- [ ] Estudio exhaustivo de estilos y productores leyendo las páginas completas.
- [ ] Lista de temas o MIDIs de referencia (P.P.).
- [ ] Decidir la tecnología del plugin.
- [ ] Prompt para Claude Code.
