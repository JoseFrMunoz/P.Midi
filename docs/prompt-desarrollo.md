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
> **Parte que toca:** Parte 4, hecha el 22 dic. 2026 (`docs/desarrollo/parte-4.md`), pendiente del visto bueno de P.P. Las partes 1 a 3 están en `docs/desarrollo/partes-1-a-3.md`. Después toca la parte 5. Haz solo esa parte. Al terminarla, prueba, resume qué hiciste, qué falta y qué es [REVISAR], y para. No empieces la siguiente sin el visto bueno de P.P.
>
> **Reglas que no se saltan:**
> - Las decisiones de `docs/decisiones.md` no se cambian sin preguntar.
> - **De momento, solo acordes:** cada opción es **un MIDI** con la progresión, sus voicings y el ritmo de acordes del estilo. Las capas de encima (apartado 4, paso 5) quedan desactivadas hasta que P.P. diga. Ni bajo ni batería.
> - Siempre 8 compases y **3 opciones**.
> - La capa de encima parte de una figura corta (2–4 notas) sacada del acorde, que se repite y se desarrolla. Nada de notas encadenadas al azar.
> - Las reglas salen de los proyectos de P.P. (`docs/analisis/midis_pp/`). **Ten siempre en cuenta también la investigación de estilos, progresiones y acordes** (`docs/estudio/`): rellena lo que esos datos no cubren y apoya cada recurso técnico (tabla «Recursos técnicos» en `reglas-midis-pp.md`).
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
src/plugin/         Plugin JUCE (procesador, editor y aspecto; preescucha en la parte 4)
recursos/fuentes/   Fuentes incrustadas (Inter, Space Grotesk, JetBrains Mono; OFL)
reglas/             pmidi_reglas.json: el archivo que lee el motor
herramientas/       compilar_reglas.py (reglas), generar_escucha.sh, captura/ (ventana en PNG sin FL)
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
- **Recetas de capas:** qué combinaciones de capas aparecen en los proyectos (acordes en bloque, voces repartidas, línea de encima, ostinato, arpegio, adorno) y con qué frecuencia. Medidas en `perfiles_estilo.json` (campo `recetas`).
- **Interpretación:** los MIDI de P.P. van cuantizados y con velocity fija. La variación de velocity y el swing los propone P.Midi a partir de la investigación **[REVISAR]**.

**Escalas.** Se mantiene el filtro de escala. Con «Según estilo», la escala sale de la proporción mayor/menor del estilo **[REVISAR: el análisis no distingue todavía entre dórica, frigia o armónica]**.

**Notación** (aprobada): por dentro, números MIDI (60 = Do central); en la interfaz, notación de FL (Do central = C5).

## 4 bis. Estructura 4 + 4 (manda sobre el apartado 4; maqueta v5, `analisis/prototipo/maqueta_v5.py`)

Reanálisis de las referencias de P.P. (21 dic. 2026): el patrón de 8 compases es la copia con variaciones del de 4. Reglas completas en `docs/estudio/reglas-midis-pp.md`, apartado «Estructura 4 + 4».

1. **Patrón A (4 compases):**
   - forma (AAAA, AABB, ABAB, ABCC…) con los pesos del estilo;
   - grados por las transiciones de P.P.;
   - tipo de acorde: solo los que P.P. usa en ese grado y caben en la escala;
   - 1 acorde por compás (a veces 2).
2. **A′ (compases 5–8):** copia de A con una variación medida: igual (44 %), todo sobre otro grado (16 %), compás 8 con otro acorde u otro color (10 %), compases 7–8…
3. **Ritmo de acordes:** un patrón de 1 compás del estilo que se repite y se copia en A′; el compás 8 puede añadir un golpe.
4. **Mismo acorde, mismo voicing.**
5. **Fuera de la generación:** los recursos técnicos del apartado 4 que no salen de las referencias (acordes de paso, suspensiones, bajo por grados, pedal, anticipaciones).

**Maqueta v6 (manda sobre los puntos 2–4; es la que sigue el motor):**

- AAAA pesa poco y las formas con 3 o 4 acordes pesan más.
- Hay más compases partidos.
- A′ nunca es copia exacta.
- Ritmo: base en los compases impares, una variante en los pares y un remate en el 8. La opción 1 lleva un ritmo amplio.
- En A′, un acorde puede cambiar de inversión.
- Ningún acorde pasa de 8 tiempos.

Los ajustes están en `reglas/pmidi_reglas.json` (`ajustes`).

## 4. Cómo genera el motor (lógica v3, probada en la maqueta `analisis/prototipo/maqueta.py`)

Entrada:

- estilo, tónica, escala
- BPM leído de FL
- rango de octavas
- swing, humanización y variedad
- compases bloqueados
- semilla
- historial de huellas

Salida: 3 opciones de 8 compases. Cada opción es un MIDI con varias capas, cada capa en su canal para poder separarlas más adelante, y lleva una huella.

Todas las probabilidades salen de `docs/analisis/midis_pp/perfiles_estilo.json` y `ritmo_acordes.json` (proyectos de P.P.).

1. **Perfil.** El del estilo. Si el BPM cae fuera de su rango, prueba la mitad o el doble. Si sigue fuera, genera igual y avisa.
2. **Progresión (cadena de grados).**
   - Número de acordes del ciclo: de 2 a 6, con los pesos del estilo; los de 2 acordes pesan la mitad para que salgan opciones complejas **[REVISAR]**.
   - Primer grado: según la frecuencia de inicio en los proyectos de P.P.
   - Cada grado siguiente: según las transiciones medidas («después de i viene iv o v…»), sin repetir el anterior.
   - El ciclo tiene que poder volver al principio.
   - Duración de cada acorde: 2, 4, 6 u 8 tiempos, con los pesos del estilo, cerrando un ciclo de 2, 4 u 8 compases que se repite hasta llenar 8.
   - **No copiar:** si el ciclo (grados + tipos) coincide entero con uno de un proyecto de P.P., se descarta.
   - **Recursos armónicos** (maqueta v3, tras pedir P.P. «progresiones más complejas, más técnicas»; probabilidades por estilo **[REVISAR]**):
     - acordes de paso entre dos acordes a una 3.ª;
     - suspensión que resuelve (sus4, 7sus4 o 9sus4 y luego el acorde con su 3.ª);
     - cambio de color sobre el mismo acorde (m7 → m9 → m11, maj7 → maj9…);
     - giro final distinto en los compases 7–8 (♭VI–V, iv–V, ii°–V, ♭VI–♭VII–i…);
     - V7 o V7♭9 de la menor armónica en el giro (rage y piano);
     - bajo por grados con inversiones, o nota pedal de tónica;
     - anticipaciones: el acorde entra una corchea antes.
   - Los acordes se parten siempre en partes pares (4+2, 2+2, 4+4) para no romper el medio compás.
3. **Tipo de acorde según el grado.** Se elige con el peso medido para ese grado en ese estilo: por ejemplo, en trap el iv suele ser m9 y el ♭VI mayor o maj7; en rage el v suele ser m11 o m9.
   - Solo valen acordes con todas sus notas en la escala, que es lo que pasa en los proyectos de P.P.
   - Los acordes simples (quinta, tríada, sus) pesan la mitad, para que las opciones sean complejas **[REVISAR]**.
4. **Voicing.**
   - Se colocan primero las notas que definen el acorde (fundamental, 3.ª, 7.ª, extensiones) y la 5.ª al final, si cabe.
   - Notas distintas: de 3 a 6, con los pesos del estilo.
   - Voicing abierto: una nota grave cerca del registro del estilo y, por encima, el resto, con un hueco de 5.ª, 6.ª u octava.
   - Inversión en un 23 % de los acordes.
   - Doblaje de octava con la probabilidad del estilo (50–79 %).
   - Se prueban muchas colocaciones y gana la que tiene:
     - la abertura más cercana a la del estilo (14–24 semitonos);
     - más notas comunes con el acorde anterior;
     - la voz de arriba más quieta;
     - nada de terceras por debajo de MIDI 52.
5. **Receta de capas.** Cada una de las 3 opciones elige una combinación distinta de las que usa P.P. Siempre lleva acordes (en bloque o voces largas) y algo más (línea encima, línea media u ostinato). Posibles capas:
   - **Acordes en bloque:** golpes con la posición y la duración medidas en el estilo. En trap entra en el 1 y dura; en rage hay golpes cortos repartidos; en piano, golpes en los tiempos.
   - **Voces largas:** el acorde sostenido entero.
   - **Línea encima / línea media:** frases de 4 compases: A (pregunta), B (respuesta, contorno al revés), A′ (variación rítmica) y C (cierre que baja y se alarga); la segunda vuelta varía más.
     - En cada cambio de acorde, una **nota guía** (3.ª, 7.ª o 9.ª) lo más cerca posible de la nota anterior.
     - Notas del acorde y, a veces, aproximaciones de la escala.
     - Figuras de 3–5 ataques con las posiciones del estilo y algún tresillo.
     - Ningún compás se repite igual.
   - **Arpegio:** semicorcheas, corcheas o tresillos (rage) por encima del acorde. El patrón cambia cada 2 compases en forma A A B C: arriba, abajo, arriba-abajo, quebrado, saltado, 3+3+2, pedal-arriba. Hay desplazamiento de octava en el último bloque y acentos por grupo **[REVISAR: patrones no medidos]**.
   - **Adorno:** carrerilla de 3–5 notas de la escala que llega a una nota del acorde al final de los compases 4 y 8.
6. **Límites.** Rango de octavas del usuario: plegar a la octava, nunca cortar notas. Ninguna nota se solapa con su propia repetición dentro de una capa.
7. **Interpretación.** Velocity con acento en el 1 y una dinámica que crece a lo largo de cada frase de 4 compases, más una variación pequeña. Swing y humanización: los del perfil (P.P. cuantiza; por defecto, recto) **[REVISAR]**.
8. **Variedad (0–100 %).** Con 0, las 3 opciones comparten progresión y cambian la receta. Con 100, cada una tiene progresión, tipos y receta propios.
9. **Huella y parecido.**
   - Huella: estilo, tonalidad, progresión con tipos, ritmo de las capas e intervalos de la línea.
   - Se descarta lo que repite el historial o se le parece más de un 80 %, y lo que se parece demasiado a otra de las 3 opciones según la variedad.
10. **Compases bloqueados.** Se quedan como están. El resto se rehace siguiendo la progresión de los bloqueados.

**Misma semilla = mismo resultado**, para poder repetir pruebas.

**Calibración por estilo (maqueta v4, tras la escucha de la v3).** Los recursos técnicos van con intensidad distinta según el estilo (`TECNICAS` en `maqueta.py`):

- **Trap:** acordes largos (pocos cambios de 2 tiempos), sin acordes de paso, cambio de color solo en acordes de 2 compases, giros finales solo con acordes de la menor natural (♭VI–♭VII, iv–v, ♭VI–v, ♭III–♭VII). Fuera m7♭5 (ii°), V7 y V7♭9. Un grado sin ningún acorde válido para el estilo no se usa (en trap, el II).
- **Rage / synth:** a medio camino.
- **Piano / emocional:** todos los recursos de la v3.

## 5. Partes del desarrollo

Cada parte termina con pruebas y el visto bueno de P.P.

### Parte 1: motor y reglas (sin interfaz) — hecha (21 dic. 2026)

- `compilar_reglas.py` y `reglas/pmidi_reglas.json` con los 3 estilos.
- Motor en C++ con los pasos 1–9 del apartado 4, siguiendo la maqueta validada por P.P. El bloqueo de compases queda para la parte 4.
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

### Parte 2: plugin mínimo en FL — hecha (21 dic. 2026), falta probarla en FL

- Plugin VST3 que se carga en FL como generador.
- Lee el tempo del proyecto y lo muestra.
- Un botón «Generar» y una lista sencilla con las 3 opciones.
- Cada opción se arrastra al Piano Roll o la Playlist: se escribe un `.mid` temporal y se arrastra como archivo. (Arrastre por capa: más adelante.)
- GitHub Actions compila el `.vst3` para Windows. P.P. lo instala y lo prueba.
- **[REVISAR]** Comprobar en FL que el arrastre desde la ventana del plugin funciona en el Piano Roll y en la Playlist.

### Parte 3: interfaz completa — hecha (21 dic. 2026), falta probarla en FL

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

- Preescucha con un sintetizador interno al tempo de FL, con play y pausa por opción (el silencio por capa llegará con las capas). **Selector de sonido: sierra (por defecto, como en la página de escucha) o piano sencillo** (P.P., 22 dic. 2026).
- **Sin botón «Rehacer»** (P.P., 22 dic. 2026): sería lo mismo que «Generar», que ya rehace las 3 opciones de cero.
- **«Generar» busca durante 2 segundos** (P.P., 22 dic. 2026):
  - en ese tiempo genera cientos de candidatas y se queda con las 3 que mejor puntúan con las reglas de P.P.;
  - busca siempre el mejor resultado, con riqueza dentro de sus reglas, no complejidad a cualquier precio (la v3 tuvo «demasiado movimiento»).

- **Las 10 mejores, con desplegable** (P.P., 22 dic. 2026):
  - de la búsqueda se guardan las 10 mejores;
  - al principio se ven solo las 3 mejores, como ahora;
  - debajo, una flecha despliega las 7 siguientes (de la 4.ª a la 10.ª).

  Cómo hacerlo **[REVISAR]**:
  - las 10 son distintas entre sí (huella), no variantes de la misma;
  - **las 7 siguientes van en una lista con desplazamiento dentro de la ventana**, que no crece (P.P., 22 dic. 2026);
  - cada una de las 7 se escucha y se arrastra igual que las 3 primeras;
  - las 10 se guardan con el proyecto y entran en el historial;
  - la puntuación tiene en cuenta forma, color, voicing, variedad entre ellas y que no repitan nada del historial;
  - la ventana muestra el progreso;
  - se hace en un hilo aparte, para no congelar FL.
- Bloqueo de compases (paso 10 del apartado 4).
- Historial en disco: sobrevive al cerrar FL, recupera opciones antiguas y se puede borrar.
- Huella contra el historial completo.
- Cómo quedó hecho: `docs/desarrollo/parte-4.md`.

### Parte 5: pulido

- Rendimiento: cada candidata se genera en menos de 5 ms, para que los 2 s de «Generar» den cientos de candidatas **[REVISAR]**.
- Instrucciones de instalación (copiar el `.vst3` en la carpeta de plugins de FL). Sin instalador: es para uso propio.

## 6. Respuestas de P.P.

- 1 dic. 2026: solo Windows; uso propio (no se vende); preescucha con piano sencillo.
- 2 dic. 2026: la «melodía» de P.Midi son los acordes y lo que se construye encima; sin bajo ni batería.
- 21 dic. 2026: los estilos son los de sus proyectos; se quitan los productores; **3 opciones complejas con buenos acordes, cada una un solo MIDI** (el MIDI por capa queda para más adelante).
