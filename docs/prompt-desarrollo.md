# Prompt de desarrollo de P.Midi

Este es el prompt para Claude Code. Se pega al empezar cada parte del desarrollo y se cambia solo la línea «Parte que toca».

**Versión 2 (21 dic. 2026).** Rehecho tras analizar los 176 proyectos MIDI de P.P. (`docs/estudio/reglas-midis-pp.md`). Cambios frente a la versión 1:

- La «melodía» de P.Midi son **capas sobre una progresión de acordes**, no una línea de una nota.
- **3 opciones complejas** por generación, cada una **un solo MIDI** con buenos acordes. La separación en un MIDI por capa queda para más adelante (21 dic. 2026).
- Los estilos pasan a ser **los de los proyectos de P.P.**
- **Se quitan los productores.**

Lo marcado como **[REVISAR]** es suposición mía y P.P. lo tiene que confirmar.

---

## Prompt

> Vas a desarrollar **P.Midi**, un plugin para FL Studio que genera MIDI desde cero en capas: una progresión de acordes y, encima, arpegios, líneas y adornos que salen de ella. Trabaja en español, con frases cortas.
>
> **Antes de escribir nada, lee en este orden:** `CLAUDE.md`, `README.md`, `docs/decisiones.md`, `docs/prompt-desarrollo.md` (este archivo, entero), `docs/estudio/reglas-midis-pp.md`, `docs/estudio/acordes-por-estilo.md` y `docs/diseno/README.md` con sus capturas.
>
> **Parte que toca:** Parte 1. Haz solo esa parte. Al terminarla, prueba, resume qué hiciste, qué falta y qué es [REVISAR], y para. No empieces la siguiente sin el visto bueno de P.P.
>
> **Reglas que no se saltan:**
> - Las decisiones de `docs/decisiones.md` no se cambian sin preguntar.
> - Cada opción es **un MIDI** con varias capas juntas (acordes, capa de encima, adorno). Lo importante son unos **acordes buenos y complejos**. Ni bajo ni batería.
> - Siempre 8 compases y **3 opciones**.
> - La capa de encima parte de una figura corta (2–4 notas) sacada del acorde, que se repite y se desarrolla. Nada de notas encadenadas al azar.
> - Las reglas salen de los proyectos de P.P. (`docs/analisis/midis_pp/`). La investigación solo rellena lo que esos datos no cubren.
> - Nunca copiar progresiones, voicings ni figuras concretas de los proyectos de P.P. ni de los temas analizados. Las reglas son probabilidades, no fragmentos.
> - Las reglas van en datos (JSON), no en el código.
> - Marca como [REVISAR] todo lo que sea suposición tuya.
> - Haz commits pequeños con mensajes en español.

---

## 1. Tecnología (decidida el 1 dic. 2026, sin cambios)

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
src/cli/            pmidi-cli: genera las 3 opciones y guarda un .mid por opción
src/plugin/         Plugin JUCE (procesador, editor, preescucha, arrastre)
reglas/             pmidi_reglas.json: el archivo que lee el motor
herramientas/       compilar_reglas.py: crea reglas/pmidi_reglas.json
analisis/midis_pp/  Análisis de los proyectos de P.P. (de aquí salen las reglas)
pruebas/            Pruebas del motor y escuchas
.github/workflows/  Compilación en Windows
```

**Qué se aprovecha del código actual:**

- Se aprovecha: el generador aleatorio con semilla, la escritura de MIDI, la huella y el historial, los tipos de acorde y los voicings de `teoria.cpp`, el programa de línea de órdenes y las pruebas.
- Se quita: el modo de línea melódica de una nota, el filtro de productor y los perfiles de los 7 estilos de la investigación (su estudio queda guardado en `docs/estudio/`).

## 3. Datos de reglas

`herramientas/compilar_reglas.py` crea `reglas/pmidi_reglas.json` a partir del análisis de los proyectos de P.P. (`analisis/midis_pp/` → `docs/analisis/midis_pp/proyectos.json`). La investigación (`acordes-por-estilo.md`, análisis de los 108 temas) solo rellena huecos, marcados [REVISAR].

**Estilos** (decisión del 21 dic. 2026; nombres y agrupación [REVISAR]):

| Estilo | Proyectos de P.P. | Rasgo principal |
|---|---|---|
| Trap | 114 | Tríadas, quintas y sus, con 9.ª en un 18 % |
| Rage / synth | 46 | 9.ª y 11.ª, casi la mitad del tiempo |
| Piano / emocional | 16 | 7.ª y 9.ª, la mitad del tiempo |

**Campos de cada perfil**, todos medidos por estilo en los proyectos de P.P.:

- **Tempo y tonalidad:** rango de BPM, proporción mayor/menor.
- **Progresión:** grados con su peso (por modo), acordes por ciclo (1 a 6 o más), ritmo armónico (medio compás, 1 compás, 2 compases) y probabilidad de nota pedal.
- **Tipo de acorde:** pesos de quinta, tríada, sus, add9, 6.ª, 7.ª, 9.ª, 11.ª y 13.ª.
- **Voicing:**
  - notas distintas (3–5);
  - abertura (mediana de 17 semitonos);
  - registro (grave hacia MIDI 57, agudo hacia MIDI 74);
  - probabilidad de doblar a la octava (62 %);
  - notas comunes con el acorde anterior (75 %);
  - movimiento de la voz de arriba;
  - inversiones (23 %).
- **Capa de encima:**
  - notas del acorde (85 %), de la escala (12 %), nunca fuera;
  - intervalos;
  - ataques por semicorchea;
  - duraciones;
  - notas por compás.
- **Recetas de capas:** qué combinaciones de capas aparecen en los proyectos (acordes en bloque, voces repartidas, línea de encima, ostinato, arpegio, adorno) y con qué frecuencia. **[REVISAR: hay que medirlo antes de la parte 1]**
- **Interpretación:** los MIDI de P.P. van cuantizados y con velocity fija. La variación de velocity y el swing los propone P.Midi a partir de la investigación **[REVISAR]**.

**Escalas.** Se mantiene el filtro de escala. Con «Según estilo», la escala sale de la proporción mayor/menor del estilo **[REVISAR: el análisis no distingue todavía entre dórica, frigia o armónica]**.

**Notación** (aprobada): por dentro, números MIDI (60 = Do central); en la interfaz, notación de FL (Do central = C5).

## 4. Cómo genera el motor

Entrada:

- estilo, tónica, escala
- BPM leído de FL
- rango de octavas
- swing, humanización y variedad
- compases bloqueados
- semilla
- historial de huellas

Salida: 3 opciones de 8 compases. Cada opción tiene varias capas (marcadas por dentro, para poder separarlas más adelante), se exporta en un solo MIDI y lleva una huella.

1. **Perfil.** El del estilo. Si el BPM cae fuera de su rango, prueba la mitad o el doble. Si sigue fuera, genera igual y avisa.
2. **Progresión.** Sortea el número de acordes del ciclo, los grados y el ritmo armónico con los pesos del estilo. Reparte la progresión en los 8 compases. En el modo acordes no hay progresiones de un solo acorde salvo con nota pedal **[REVISAR]**.
3. **Tipo de acorde y voicing.**
   - Tipo por acorde o por opción, con los pesos del estilo.
   - Voicing abierto y en el registro del estilo, con doblajes de octava y el mayor número posible de notas comunes con el acorde anterior.
   - La voz de arriba se queda quieta o se mueve poco.
   - Sin terceras en el grave.
4. **Receta de capas.** Cada opción elige una combinación de capas de las que usa P.P. (por ejemplo: acordes en bloque + línea de encima + adorno; voces largas + arpegio; acordes rítmicos + ostinato).
5. **Capa de encima.** Figura de 2–4 notas sacada del acorde: ritmo por las posiciones de ataque del estilo e intervalos por sus pesos. Se repite adaptada a cada acorde y cambia en los compases 4 y 8.
6. **Adorno.** Pocas notas en los huecos y en los finales de frase.
7. **Límites.**
   - Rango de octavas del usuario: plegar a la octava, nunca cortar notas.
   - Ninguna nota se solapa con su propia repetición dentro de una capa.
8. **Interpretación.** Velocity con dinámica de frase y acentos, swing y humanización. Son propuesta de P.Midi.
9. **Variedad (0–100 %).** Con 0, las 3 opciones comparten progresión y figura y cambian receta y ritmo. Con 100, cada una tiene progresión, tipo de acorde y figura propios.
10. **Huella y parecido.**
    - Huella: estilo, tonalidad, progresión, tipo de acorde, ritmo de las capas e intervalos de la capa de encima.
    - Se descarta lo que repite el historial o se le parece más de un 80 %, y lo que se parece demasiado a otra de las 3 opciones según la variedad.
11. **Compases bloqueados.** Se quedan como están. El resto se rehace siguiendo la progresión y la figura de los bloqueados.

**Misma semilla = mismo resultado**, para poder repetir pruebas.

## 5. Partes del desarrollo

Cada parte termina con pruebas y el visto bueno de P.P.

### Parte 1: motor y reglas (sin interfaz) — se rehace

- Medir las recetas de capas en los proyectos de P.P. y añadirlas al análisis.
- `compilar_reglas.py` y `reglas/pmidi_reglas.json` con los 3 estilos.
- Motor con los pasos 1–10 del apartado 4. El bloqueo de compases queda para la parte 4.
- `pmidi-cli` guarda un `.mid` por opción (3), con el tempo dentro, y un informe con las cifras frente al perfil del estilo. Las capas se marcan por dentro para poder separarlas más adelante.
- Pruebas automáticas:
  - 8 compases y 3 opciones siempre
  - un acorde sonando en cada compás
  - capa de encima por encima de los acordes
  - dentro del rango
  - sin solapes de la misma nota
  - misma semilla = mismo resultado
  - sin huellas repetidas en 1000 generaciones
- **Para P.P.:** primero **un caso por estilo** en la página de escucha (con las capas por separado y juntas). Si da el visto bueno, el juego completo.

### Parte 2: plugin mínimo en FL

- Plugin VST3 que se carga en FL como generador.
- Lee el tempo del proyecto y lo muestra.
- Un botón «Generar» y una lista sencilla con las 3 opciones.
- Cada opción se arrastra al Piano Roll o la Playlist: se escribe un `.mid` temporal y se arrastra como archivo. (Arrastre por capa: más adelante.)
- GitHub Actions compila el `.vst3` para Windows. P.P. lo instala y lo prueba.
- **[REVISAR]** Comprobar en FL que el arrastre desde la ventana del plugin funciona en el Piano Roll y en la Playlist.

### Parte 3: interfaz completa

- La ventana del boceto v2 (820 × 500, redimensionable), con sus filtros, el desplegable «Ajustes» y la ventana de configuración.
- **[REVISAR] Cambios en el boceto:**
  - quitar el filtro de productor;
  - Estilo con los 3 estilos nuevos;
  - 3 opciones en lugar de 5;
  - nombres de los 3 caracteres según las recetas de capas.
- 4 paletas de color, tamaño del 75 al 150 % y fuentes incrustadas.
- Mini piano roll en cada opción, con las capas en tonos distintos.
- Arreglar el fallo del boceto: el botón «Generar» no cabe en 820 px.
- Los ajustes se guardan con el proyecto de FL. La paleta y el tamaño se guardan como preferencia global.

### Parte 4: funciones extra

- Preescucha con un sintetizador interno de **piano sencillo** al tempo de FL, con play y pausa por opción y silencio por capa.
- Bloqueo de compases (paso 11 del apartado 4).
- Historial en disco: sobrevive al cerrar FL, recupera opciones antiguas y se puede borrar.
- Huella contra el historial completo.

### Parte 5: pulido

- Rendimiento: generar las 3 opciones en menos de 200 ms **[REVISAR]**.
- Instrucciones de instalación (copiar el `.vst3` en la carpeta de plugins de FL). Sin instalador: es para uso propio.

## 6. Respuestas de P.P.

- 1 dic. 2026: solo Windows; uso propio (no se vende); preescucha con piano sencillo.
- 2 dic. 2026: la «melodía» de P.Midi son los acordes y lo que se construye encima; sin bajo ni batería.
- 21 dic. 2026: los estilos son los de sus proyectos; se quitan los productores; **3 opciones complejas con buenos acordes, cada una un solo MIDI** (el MIDI por capa queda para más adelante).
