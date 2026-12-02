# Prompt de desarrollo de P.Midi

Este es el prompt para Claude Code (fase 4). Se pega al empezar cada parte del desarrollo y se cambia solo la línea «Parte que toca».

Lo marcado como **[REVISAR]** es suposición mía y P.P. lo tiene que confirmar.

---

## Prompt

> Vas a desarrollar **P.Midi**, un plugin para FL Studio que genera melodías MIDI desde cero. Trabaja en español, con frases cortas.
>
> **Antes de escribir nada, lee en este orden:** `CLAUDE.md`, `README.md`, `docs/decisiones.md`, `docs/prompt-desarrollo.md` (este archivo, entero), `docs/estudio/estudio-de-estilos.md`, `docs/analisis/README.md` y `docs/diseno/README.md` con sus capturas.
>
> **Parte que toca:** Parte 1. Haz solo esa parte. Al terminarla, prueba, resume qué hiciste, qué falta y qué es [REVISAR], y para. No empieces la siguiente sin el visto bueno de P.P.
>
> **Reglas que no se saltan:**
> - Las decisiones de `docs/decisiones.md` no se cambian sin preguntar.
> - Melodía con su capa de acordes (complejidad según el estilo, `docs/estudio/acordes-por-estilo.md`). Ni bajo ni batería.
> - Siempre 8 compases y 5 opciones.
> - Cada melodía nace de un motivo de 2–4 notas que se desarrolla.
> - Nunca copiar melodías ni patrones concretos de los productores ni de los temas analizados. Las reglas son probabilidades, no fragmentos.
> - Las reglas van en datos (JSON), no en el código.
> - Marca como [REVISAR] todo lo que sea suposición tuya.
> - Haz commits pequeños con mensajes en español.

---

## 1. Tecnología (decidida el 1 dic. 2026)

| Pieza | Elección |
|---|---|
| Formato | VST3, plugin de **instrumento** (generador de FL), para que la preescucha suene por el mezclador de FL |
| Sistema | Solo Windows |
| Framework | JUCE 8, versión fijada con CMake (FetchContent) |
| Lenguaje | C++20 |
| Interfaz | Componentes nativos de JUCE dibujados a mano (sin WebView) |
| Motor | Biblioteca C++ independiente de JUCE (`src/motor`), con un programa de línea de órdenes para probarla sin FL |
| JSON | nlohmann/json (cabecera única, licencia MIT) |
| Pruebas | CTest con Catch2 |
| Compilación Windows | GitHub Actions (runner Windows, Visual Studio). Saca un `.vst3` descargable. Desde la nube de Claude solo se compila en Linux |

**Licencias:** P.Midi es para uso propio, así que la licencia gratuita de JUCE basta. Las fuentes Inter, Space Grotesk y JetBrains Mono tienen licencia OFL: se pueden incrustar.

## 2. Estructura del código

```
src/motor/          Motor generador (C++ puro, sin JUCE)
src/cli/            pmidi-cli: genera las 5 opciones y las guarda como .mid
src/plugin/         Plugin JUCE (procesador, editor, preescucha, arrastre)
reglas/             pmidi_reglas.json: el archivo que lee el motor
herramientas/       compilar_reglas.py: crea reglas/pmidi_reglas.json
pruebas/            Pruebas del motor
.github/workflows/  Compilación en Windows
```

## 3. Datos de reglas

`herramientas/compilar_reglas.py` crea `reglas/pmidi_reglas.json` a partir de:

- **Trap, Metro Boomin y Southside:** `docs/analisis/reglas/*.json`. La altura sale de `perfil_altura_sin_voz.json` y el ritmo, la densidad y las ráfagas de `perfil_ritmo_todas_las_notas.json`. Tempo, tonalidades y progresiones salen de `agregado_por_grupo.json`. Los grupos son `TODOS`, `Metro Boomin`, `Southside` y `Metro + Southside`.
- **Los otros 7 estilos:** las tablas de `docs/estudio/estudio-de-estilos.md`, pasadas a mano al mismo formato. Donde la tabla no da una cifra, propón una y márcala [REVISAR] dentro del JSON (campo `"revisar"`).

Todos los perfiles tienen los mismos campos:

- tempo: rango y medio tiempo
- swing y humanización por defecto
- escalas con su peso
- progresiones con su peso y largo del bucle armónico
- peso de cada grado: en pulso, fuera de pulso y al final de frase
- transiciones entre grados
- intervalos con su peso
- probabilidad de ataque por semicorchea
- distancias entre ataques
- notas por compás
- largo del bucle melódico
- ráfagas: probabilidad, largo y separación
- porcentaje de notas del acorde
- registro y rango
- velocity
- tresillos

**Filtro de productor: otro modo de filtrado, aparte de los estilos.**

- Cada productor tiene su **perfil completo**, con los mismos campos que un estilo. Sale de sus grupos del análisis (`Metro Boomin`, `Southside`) y de su sección en «Perfiles de productor» del estudio. No hereda nada de ningún estilo.
- Hay tres modos:
  - **Solo estilo** (productor «Ninguno»): perfil del estilo.
  - **Solo productor** (estilo «Ninguno»): perfil del productor, entero.
  - **Estilo + productor** (regla aprobada en `docs/decisiones.md`): el productor marca grados, intervalos y ráfagas; el estilo marca tempo, ritmo y densidad. Escala, armonía, swing y registro los toma el estilo.
- Por eso el filtro Estilo necesita la opción «Ninguno» cuando hay productor elegido. Al menos uno de los dos filtros tiene que tener valor.

**Escalas.** Los pesos de grados del análisis son cromáticos (`1, b2, 2…`).

- Con «Según estilo», se sortea la escala con los pesos del perfil.
- Con una escala elegida, los grados fuera de esa escala se ponen a 0. Solo quedan las notas de color que el perfil marque.
- Después se normaliza.

**Notación** (aprobada):

- Por dentro, números MIDI (60 = Do central).
- En la interfaz, notación de FL (Do central = C5).
- El estudio mezcla notaciones: «Sol♯4–La4» del análisis es la notación científica (MIDI 68–69); los rangos C5–C7 de los estilos son la notación de FL. `compilar_reglas.py` lo pasa todo a MIDI.

## 4. Cómo genera el motor

Entrada:

- estilo, productor, tónica, escala
- BPM leído de FL
- rango de octavas
- swing, humanización y variedad
- compases bloqueados
- semilla
- historial de huellas

Salida: 5 melodías de 8 compases (notas con inicio, duración, altura y velocity) y su huella.

1. **Perfil.** Mezcla estilo y productor como dice el apartado 3. Si el BPM cae fuera del rango del estilo, prueba la mitad o el doble. Si sigue fuera, genera igual y avisa.
2. **Escala y progresión.** Sortea con los pesos del perfil, y también el tipo de acorde (tríada, quinta, add9, sus, 7.ª, 9.ª, 11.ª), el voicing y el ritmo de los acordes. Reparte la progresión en los 8 compases.
3. **Motivo (2–4 notas).**
   - Ritmo: ataques sorteados con la probabilidad por semicorchea y las distancias entre ataques.
   - Altura: cadena de Markov con las transiciones entre grados y los pesos de intervalo.
   - En pulso fuerte, dar más peso a las notas del acorde de ese compás.
4. **Desarrollo hasta 8 compases.**
   - Bucle de 2 o 4 compases según los pesos del perfil.
   - Forma de pregunta y respuesta: la respuesta repite casi igual y cambia el final.
   - Recursos de variación:
     - repetir
     - transponer a otra nota del acorde
     - cambiar el final
     - invertir un fragmento
     - desplazar el ritmo
     - aumentar o reducir
     - quitar o añadir una nota
   - Cambios más claros en los compases 4 y 8.
   - Fin de frase con los pesos de `grado_fin_frase`.
5. **Ráfagas.** Sobre el esqueleto, con su probabilidad, largo y separación (semicorchea o corchea).
6. **Límites.**
   - Respetar el rango de octavas del usuario: plegar a la octava, nunca cortar notas.
   - Controlar el porcentaje de notas del acorde, la densidad y el tamaño máximo de salto.
   - Si una melodía se sale mucho del perfil, se rehace.
7. **Interpretación.** Swing, humanización de tiempo (ms) y de velocity, y acentos según el perfil.
8. **Cinco caracteres.** Cada opción empuja los parámetros en una dirección:
   - Cantable: más pasos, notas más largas.
   - Rítmica: más ataques y ráfagas.
   - Con saltos: más 4.ª, 5.ª y octava.
   - Arpegio: notas del acorde en orden.
   - Pregunta-resp.: forma A–A′ marcada.
   - La **variedad** (0–100 %) controla cuánto se separan entre sí. Con 0 son variaciones del mismo motivo; con 100, cada una tiene su propio motivo, progresión y carácter fuerte.
9. **Capa de acordes.** Voicings que enlazan con poco movimiento, por debajo de la melodía, sin terceras en el grave, con el ritmo del estilo. En el MIDI, la melodía va en el canal 1 y los acordes en el 2, en la misma pista.
10. **Huella y parecido.**
   - Huella: estilo, tonalidad, progresión, máscara rítmica de 8 compases y secuencia de intervalos del esqueleto.
   - Si coincide con el historial o pasa del 80 % de parecido (intervalos y ritmo), se descarta y se vuelve a sortear.
   - Las 5 opciones tampoco se pueden parecer entre sí por encima de lo que permita la variedad.
11. **Compases bloqueados.** Se quedan como están. El resto se genera de nuevo, pero sigue el motivo y la progresión de los compases bloqueados para que no se note el corte.

**Misma semilla = mismo resultado**, para poder repetir pruebas.

## 5. Partes del desarrollo

Cada parte termina con pruebas y el visto bueno de P.P.

### Parte 1: motor y reglas (sin interfaz)

- `herramientas/compilar_reglas.py` y `reglas/pmidi_reglas.json` con los 8 estilos y los 2 productores.
- Motor C++ con los pasos 1–9 del apartado 4. El bloqueo de compases queda para la parte 4.
- `pmidi-cli`. Ejemplo:
  `pmidi-cli --estilo trap --productor metro --tonica C --escala auto --bpm 140 --variedad 50 --semilla 7 --salida salida/`
  Guarda 5 archivos `.mid` (8 compases, con el tempo dentro) y un informe con las cifras de cada melodía frente al perfil: grados, intervalos, notas por compás, notas del acorde, ráfagas y rango.
- Pruebas automáticas:
  - 8 compases y 5 opciones siempre
  - dentro del rango
  - porcentaje de notas del acorde dentro del margen
  - misma semilla = mismo resultado
  - sin huellas repetidas en 1000 generaciones
- **Para P.P.:** un juego de MIDIs de prueba. Por ejemplo, trap sin productor, trap + Metro, trap + Southside y un estilo lento (neo soul o boom bap), varias tonalidades. Los escucha en FL y dice qué suena bien y qué no.

### Parte 2: plugin mínimo en FL

- Plugin VST3 que se carga en FL como generador.
- Lee el tempo del proyecto y lo muestra.
- Un botón «Generar» y una lista sencilla con las 5 opciones.
- Cada opción se arrastra al Piano Roll o la Playlist: se escribe un `.mid` temporal y se arrastra como archivo.
- GitHub Actions compila el `.vst3` para Windows. P.P. lo instala y lo prueba.
- **[REVISAR]** Comprobar en FL que el arrastre desde la ventana del plugin funciona en el Piano Roll y en la Playlist.

### Parte 3: interfaz completa

- La ventana del boceto v2 (820 × 500, redimensionable), con sus filtros, el desplegable «Ajustes» y la ventana de configuración.
- 4 paletas de color, tamaño del 75 al 150 % y fuentes incrustadas.
- Mini piano roll en cada opción.
- Arreglar el fallo del boceto: el botón «Generar» no cabe en 820 px.
- Los ajustes se guardan con el proyecto de FL. La paleta y el tamaño se guardan como preferencia global.

### Parte 4: funciones extra

- Preescucha con un sintetizador interno de **piano sencillo** al tempo de FL, con play y pausa por opción.
- Bloqueo de compases (paso 10 del apartado 4).
- Historial en disco: sobrevive al cerrar FL, recupera opciones antiguas y se puede borrar.
- Huella contra el historial completo.

### Parte 5: pulido

- Rendimiento: generar las 5 opciones en menos de 200 ms **[REVISAR]**.
- Revisar con P.P. los perfiles de los 7 estilos no medidos.
- Instrucciones de instalación (copiar el `.vst3` en la carpeta de plugins de FL). Sin instalador: es para uso propio.

## 6. Respuestas de P.P. (1 dic. 2026)

- Solo Windows.
- Uso propio: no se vende.
- Preescucha con piano sencillo.
- El filtro de productor es un modo aparte de los estilos (apartado 3).
