# Reglas sacadas de los MIDI de P.P.

21 dic. 2026 · Análisis de los proyectos propios de P.P. Pendiente de su visto bueno: **todavía no se ha cambiado el motor.**

## Qué se ha analizado

- **176 proyectos** de FL Studio de la carpeta `TRAP_RAP_BEATS`, exportados con P.MidiExtractor: 1053 MIDI, uno por canal, sin batería. No se suben al repositorio (`referencias/midis/` está en `.gitignore`): para repetir el análisis hay que volver a ponerlos en esa carpeta.
- Casi todos los patrones son de **8 compases** (870 de 1053).
- Tus proyectos se construyen **por capas**: varios canales, cada uno con una voz del acorde, un acorde entero, una línea por encima, un ostinato o un adorno. Por eso no se analiza canal por canal, sino **todo el proyecto junto** (menos el bajo, que solo sirve para saber la fundamental).
- Código: `analisis/midis_pp/` (`inventario.py`, `analisis.py`, `agregado.py`). Datos: `docs/analisis/midis_pp/`.
- Tonalidad: manda la que pusiste tú en el nombre. Las 128 que detectó el extractor se han comprobado contra el perfil de Krumhansl y ninguna hacía falta corregirla.

Por nombre, los proyectos son: 114 de trap/rap general, 46 de rage o synth (Ken Carson, nine vicious, alien, bouncy…) y 16 de piano o emocionales. No hay drill, R&B, neo soul, soul ni blues.

## Lo que se repite (reglas)

Cada cifra es sobre los 176 proyectos. Los acordes se miden por tiempo que suenan.

### Tonalidad y tempo

| | Tus MIDI | 108 temas analizados |
|---|---|---|
| Menor | 81 % (143 de 176) | 85 % |
| Tempo | mediana 140; la mitad entre 130 y 140 (80–164) | mediana 146 |
| Tónicas más usadas | La (44), Mi (34), Fa# (20), Re (18) | — |

### Tipos de acorde

| Familia | Todos | Menor | Mayor | Rage / synth | Piano / emocional |
|---|---|---|---|---|---|
| 9.ª (m9, maj9, 9sus4) | **21 %** | 21 % | 21 % | 25 % | 24 % |
| 7.ª (m7, maj7, 7sus4, m7♭5) | **17 %** | 16 % | 20 % | 17 % | 28 % |
| Tríada | 14 % | 16 % | 6 % | 8 % | 12 % |
| 11.ª (m11) | **13 %** | 14 % | 12 % | 21 % | 13 % |
| Quinta (sin 3.ª) | 13 % | 12 % | 18 % | 10 % | 8 % |
| sus2 / sus4 | 10 % | 11 % | 10 % | 8 % | 6 % |
| add9 | 4 % | 4 % | 5 % | 3 % | 3 % |
| 6.ª | 4 % | 3 % | 5 % | 4 % | 4 % |
| 13.ª | 2 % | 2 % | 2 % | 2 % | 2 % |

Los tipos concretos más usados son m9 (16 %), quinta (13 %), m11 (12 %), tríada menor (10 %) y m7 (8 %).

**Cruce:** esto **contradice la investigación**. Las fuentes de trap hablaban de tríadas menores como base, y por eso propuse un 40 % de tríadas para trap. En tus proyectos, **más de la mitad del tiempo suenan acordes de 7.ª, 9.ª u 11.ª**. En rage/synth, la 9.ª y la 11.ª juntas son casi la mitad. Para tu estilo mandan tus datos.

### Progresiones

| | Menor | Mayor |
|---|---|---|
| Grados (por tiempo) | i 47 % · iv 16 % · v 15 % · ♭VI 8 % · ♭III 7 % · ii 3 % · ♭VII 3 % | V 25 % · I 22 % · ii 21 % · IV 13 % · vi 9 % |
| Ciclos más comunes | i (15) · iv–i (12) · i–v (10) · i–iv (8) · i–♭VI (7) | IV–V · V–I · V–ii–V–I–ii |
| Acordes distintos en 8 compases | mediana 4 (3–6) | mediana 4 (3–5) |
| Acordes por ciclo | 2 acordes en 47 de 143 proyectos; 1 en 18; 3–4 en 29; 5 o más en 49 | 2 en 9 de 33; 4–5 en 13 |

- El ciclo de **2 acordes** es lo más típico, pero **en más de un tercio de los proyectos el ciclo tiene 5 o más acordes**: hay movimiento.
- **Ritmo armónico:** el acorde cambia cada medio compás (49 % de los tramos), cada compás (23 %) o cada 2 compases (11 %).
  - Salvedad: parte de los cambios de medio compás son una nota pedal fija con la voz de arriba moviéndose, o líneas de dos notas, más que acordes nuevos de verdad.
- **Cruce:** coincide con los 108 temas (i, iv y ♭VI como base), pero **tú usas más la v menor** (i–v en 10 proyectos) y más acordes por ciclo que la media de esos temas.

### Voicings (lo que suena a la vez en las capas armónicas)

| Rasgo | Dato |
|---|---|
| Notas distintas por acorde | 3–5 lo normal (4: 25 % · 3: 22 % · 5: 22 %); 2 notas un 18 % |
| Doblaje a la octava | **62 % de los acordes** repiten alguna nota en otra octava, normalmente entre capas |
| Abertura (grave a agudo) | mediana 17 semitonos (12–26): **voicings abiertos**, más de una octava |
| Registro | nota grave mediana MIDI 57 (La4 en FL), aguda mediana MIDI 74 (Re6 en FL) |
| Notas comunes con el acorde anterior | mediana 75 %: **se mantiene casi todo el acorde** y se mueven una o dos voces |
| Voz de arriba | se queda quieta en el 34 % de los cambios; se mueve 2 semitonos de mediana |
| Inversiones | 23 % de los acordes |

**Cruce:** encaja con la investigación sobre enlace de voces (notas comunes y poco movimiento). Pero tus voicings son **más abiertos y con más doblajes** de lo que hacía el motor, que usaba voicings cerrados en una octava.

### Capas por encima del acorde (líneas, arpegios, adornos)

| Rasgo | Dato |
|---|---|
| Canales por proyecto | mediana 5 (4–8), de ellos 3 armónicos |
| Notas que son del acorde | **mediana 85 %**; de la escala, 12 %; fuera de la escala, 0 % |
| Notas por compás | mediana 4 (2–6) |
| Intervalos | 3.ª 29 % · paso 23 % · 4.ª/5.ª 21 % · octava 11 % · repetir 8 % |
| Dónde atacan | en el tiempo 56 % (1.º 17 %, 2.º 12 %, 3.º 13 %, 4.º 14 %); en el «y» 24 %; en semicorcheas 20 % |
| Duraciones | semicorchea 28 % · corchea 32 % · negra 24 % · más largas 16 % |

**Cruce:** confirma el concepto que me explicaste. Las capas de encima son sobre todo **notas del acorde** (arpegios y saltos de 3.ª, 4.ª, 5.ª y octava), con algo de escala de paso y **nunca notas fuera de la escala**. Frente a los 108 temas repiten menos la misma nota (8 % frente a 17 %) y saltan más a la octava.

### Interpretación

| Rasgo | Dato | Qué implica |
|---|---|---|
| Cuantizado | mediana 99 % de las notas en la rejilla de semicorcheas | Tu MIDI va recto; el swing y la humanización los pone P.Midi o el sonido. |
| Velocity | desviación mediana 0 dentro de cada canal | **No varías la velocity** (va fija). Como pediste, variarla es trabajo de P.Midi: no hay referencia tuya, así que la propuesta sale de la investigación **[REVISAR]**. |

## Qué cambiaría en el planteamiento

1. **El resultado son capas, no una sola línea.** Cada opción tendría:
   - una capa armónica (voicing abierto, con doblajes y notas comunes);
   - una o dos capas encima: arpegio o línea de notas del acorde, ostinato y adorno;
   - el ritmo de cada capa según tus datos.
2. **Tipos de acorde con tus pesos** (tabla de arriba) para trap, rage/synth y piano/emocional, en lugar de los de la investigación.
3. **Progresiones** de 1 a 6 acordes con tus grados y ciclos, sin copiar ninguna progresión concreta tuya.
4. **Velocity y swing:** variación propuesta por P.Midi, porque tú no la usas.

## Preguntas para P.P.

1. **Respondida (21 dic. 2026): un MIDI por capa.** ~~¿Una sola pista o una por capa?~~ Tú trabajas cada capa en su propio canal con su sonido. ¿Quieres que P.Midi exporte un MIDI por capa (acordes, arpegio, adorno) para arrastrar cada uno a un instrumento distinto, o todo en uno?
2. **Respondida (21 dic. 2026): los estilos de tus MIDI** (trap, rage / synth, piano / emocional). ~~¿Con qué estilos nos quedamos?~~ Tus MIDI son todos trap/rap: general, rage/synth y piano/emocional. Los otros estilos del filtro (drill, boom bap, jazz rap, R&B, neo soul, soul, blues) no salen en tus proyectos. ¿Los mantenemos con la investigación, o cambiamos la lista de estilos a lo que haces tú?
3. **Respondida (21 dic. 2026): se quitan los productores.** ~~Los productores (Metro y Southside): ¿siguen como filtro aparte con las reglas de los 108 temas?~~

## Escucha de la maqueta v2 (21 dic. 2026)

| Caso | Opción 1 | Opción 2 | Opción 3 |
|---|---|---|---|
| Trap, La menor | bien | bien | bien |
| Rage / synth, Mi menor | **mal** (i m7 – ♭VI 5, 2 acordes de 2 compases, bloque + media + voces) | bien | bien |
| Piano / emocional, Re menor | **mal** | **mal** | **mal** |

Trap queda validado. Piano / emocional no funciona: es el estilo con menos proyectos (16) y sus voicings son los más graves (nota grave mediana MIDI 48,5) y anchos.

## Recursos técnicos de la maqueta v3 frente a las reglas y la investigación

P.P. (21 dic. 2026): «ten siempre en cuenta las reglas y la investigación que hiciste de los estilos y progresiones». Cada recurso de la maqueta v3 se contrasta aquí con tus proyectos (`reglas-midis-pp.md`), el análisis de los 108 temas y el estudio de estilos y acordes (`estudio-de-estilos.md`, `acordes-por-estilo.md`).

| Recurso | Qué lo apoya | Estado |
|---|---|---|
| Transiciones entre grados, tipo de acorde por grado, voicings, recetas de capas | Medidos en tus 176 proyectos | Reglas tuyas |
| Giro final distinto (compases 7–8) | Estudio, trap: «pregunta (compás 1–2) y respuesta casi igual (3–4), con el cambio al final», confirmado (PML, Adams) | Apoyado |
| V7 de la menor armónica en el giro | Estudio, trap: «menor armónica y frigia como color (7.ª elevada)»; Metro: «V mayor de la menor armónica como color»; Southside: menor armónica (ffunk) | Apoyado como color, poco peso |
| Cambio de color sobre el mismo acorde (m7 → m9 → m11) | Tus proyectos: m9 y m11 sobre la misma fundamental, seguidos (el 183, el 170); acordes-por-estilo: m9 y m11 como base en neo soul y rage | Apoyado |
| Suspensión que resuelve (sus4 → menor, 9sus4 → m9) | Tus proyectos: el v suele ser sus4 (38 % en trap) y 7sus4/9sus4 aparecen en iv y ♭VII; acordes-por-estilo: 7sus4 gospel y V13sus en neo soul | Apoyado en parte: tú usas el sus, pero no está medido que lo resuelvas **[REVISAR]** |
| Acorde de paso entre dos acordes a una 3.ª | Estudio, neo soul: «disminuido de paso»; Berklee: enlace de voces por grados | Apoyado en teoría; no medido en tus proyectos ni en el trap **[REVISAR]** |
| Bajo por grados con inversiones | Estudio, R&B: «bajo descendente bajo voces fijas» (Hudson 2022); tus proyectos: 23 % de inversiones | Apoyado en parte **[REVISAR]** |
| Nota pedal de tónica | Estudio, Southside: «armonía muy estática»; tus proyectos: parte de los cambios de medio compás son pedal con la voz de arriba moviéndose | Apoyado en parte **[REVISAR]** |
| Anticipación (el acorde entra una corchea antes) | Estudio, neo soul («empujado») y soul («anticipación de la nota objetivo»); en tu ritmo de acordes de rage hay golpes en el «y» del 4 | Apoyado en parte **[REVISAR]** |
| Líneas por frases A B A′ C con notas guía | Estudio, trap: forma pregunta–respuesta; jazz rap y soul: pregunta-respuesta; tus capas: 85 % notas del acorde | Apoyado |
| Arpegios con patrones que cambian cada 2 compases | Tu petición (arpegios menos repetitivos); patrones no medidos | **[REVISAR]** |

**Falta de la investigación en la maqueta v3** (para la siguiente iteración):

- ♭II frigio: i–♭II en trap (Adams 2020) y en Southside (24 % de sus temas); i(add9)–♭II7 en Metro. La maqueta lo deja fuera porque solo acepta acordes dentro de la escala menor natural. Propuesta: añadirlo como giro o color con poco peso **[REVISAR]**.
- La tabla de transiciones y ciclos de los 108 temas (i, i–iv, i–♭VI, i–♭VI–♭VII) como apoyo cuando un estilo tiene pocos proyectos tuyos (piano / emocional: 16).

## Escucha de la maqueta v3 (21 dic. 2026, con el one-shot «Key Piano 06»)

| Caso | Opción 1 | Opción 2 | Opción 3 | Total | En la v2 |
|---|---|---|---|---|---|
| Trap, La menor | mal | mal | mal | 0/3 | 3/3 |
| Rage / synth, Mi menor | mal | mal | bien | 1/3 | 2/3 |
| Piano / emocional, Re menor | bien | bien | mal | 2/3 | 0/3 |

Lectura:

- Los recursos técnicos y el desarrollo de las líneas **han mejorado el piano / emocional y han empeorado el trap**.
- En tus proyectos de trap lo típico son ciclos de 2 acordes, acordes largos y figuras que se repiten. En la v3, el trap cambia de color cada 2 tiempos, mete acordes de paso y no repite ningún compás.
- Hay que confirmar si el trap empeora por eso o por el cambio de sonido (en la v3 se cambió a la vez el piano sintético por el one-shot) **[REVISAR]**.

## Maqueta v4: solo acordes (21 dic. 2026)

- Tras la escucha de la v3, P.P. marca en el trap «demasiado movimiento» y «acordes que no pegan», y pide «hacerlo más sencillo, solo acordes».
- La v4 genera solo la capa de acordes. El trap vuelve a acordes largos y de la menor natural (sin ii°, V7 ni acordes de paso), rage queda a medio camino y el piano mantiene los recursos de la v3.
- Comprobado: 0 notas fuera de la escala en los tres casos.

## Estructura 4 + 4 (reanálisis, 21 dic. 2026)

P.P.: «por lo general se dividen en dos patrones, de 4 y de 8, y el patrón de 8 es una copia con variaciones del de 4». Comprobado en las referencias: casi todos los patrones exportados duran 8 compases, y dentro de ellos los compases 5–8 (A′) son la copia de los compases 1–4 (A) con variaciones. Datos: `docs/analisis/midis_pp/estructura.json` y `estructura_detalle.json`. Código: `analisis/midis_pp/estructura.py` y `estructura_detalle.py`.

### El patrón de 4 compases (A)

| Rasgo | Todos | Trap | Rage / synth | Piano / emocional |
|---|---|---|---|---|
| Forma (un acorde por letra) | AAAA 37 % · AABB 20 % · ABAB 16 % · ABCC 5 % · ABAA, ABAC, AAAB 3 % | AAAA 37 · AABB 18 · ABAB 17 | AAAA 43 · AABB 23 · ABAB 14 · ABCC 7 | AABB 25 · AAAA 19 · ABCC, AAAB, ABAB 13 |
| Acordes distintos en los 4 compases | 1: 37 % · 2: 46 % · 3: 14 % · 4: 3 % | igual | 1: 43 % · 2: 41 % | 2: 63 % |
| Acordes por compás | 1 acorde: 73 % · 2 acordes: 27 % | 72 / 28 | 74 / 26 | 78 / 22 |
| ¿Se repite algo dentro de los 4? (por canal) | no: 79 % · bucle de 2 compases: 14 % · de 1: 8 % | | | |

**Cruce:** esto corrige las maquetas v3 y v4, que metían de 6 a 13 cambios de acorde en 8 compases. En tus referencias, el patrón de 4 tiene **1 o 2 acordes** casi siempre.

### A′: la copia con variaciones (compases 5–8)

| Rasgo | Dato (todos) |
|---|---|
| Armonía de A′ igual que A | 44 % |
| A′ entero sobre otro grado | 16 % (sobre todo I → V e IV → I) |
| Solo cambia el compás 8 | 10 % (otro acorde 5 %, otro color 5 %) |
| Compases 7–8, color en toda la mitad, otros | 3 % cada uno o menos |
| Compás 8 frente al 4 | igual 57 % · otro acorde 29 % · otro color 14 % |
| Compás 8, cuando cambia de acorde | I → V 12 % · IV → I 9 % · I → IV 8 % · V → I 5 % |
| Canal a canal: copia exacta | 44 % (acordes en bloque 56 %, adornos 63 %) |
| Canal a canal: compás que más cambia | el 8 (88 % de los canales que varían) |
| Cómo cambian las notas | transporte 31 % (−5 semitonos: 47 % de los transportes) · mismo ritmo con otras notas 24 % · añade notas 11 % · uno vacío 5 % |

### Reglas para P.Midi (maqueta v5)

1. **Patrón A de 4 compases:**
   - forma sorteada con los pesos del estilo; AAAA pesa la mitad para que las opciones no sean estáticas **[REVISAR]**;
   - grados por las transiciones de P.P.;
   - en cada grado, solo los tipos de acorde que P.P. usa en él y que caben en la escala;
   - un acorde por compás o, a veces, dos (la segunda mitad adelanta el acorde siguiente).
2. **A′ (compases 5–8):** copia de A con la variación sorteada con tus pesos: igual, todo sobre otro grado (cada acorde se convierte una vez), compás 8 con otro acorde u otro color, o compases 7–8. Si A es AAAA, A′ tiene que moverse **[REVISAR]**.
3. **Ritmo de acordes:**
   - un patrón de 1 compás con las posiciones y duraciones del estilo, que se repite y se copia en A′;
   - el compás 8 a veces añade un golpe **[REVISAR]**;
   - opción 1 con acordes sostenidos.
4. **Voicing:** el mismo acorde repite su voicing.
5. **Recursos de la v3** (acordes de paso, suspensiones, bajo por grados, pedal, anticipaciones): fuera, porque no salen de tus referencias.

## Maqueta v6: más variedad (21 dic. 2026)

P.P. sobre la v5: «demasiado monótonos y repetitivos», «más variedad». La v6 (`analisis/prototipo/maqueta_v6.py`) parte de la v5 y reparte los pesos medidos hacia el lado más variado de lo que P.P. ya usa:

- **Forma del patrón de 4:** AAAA pesa ×0,12; las formas con 3 o 4 acordes distintos pesan ×2. [REVISAR]
- **Compases partidos:** el peso de «2 acordes por compás» se multiplica por 1,9. [REVISAR]
- **A′:** la copia idéntica pesa ×0,25; «compás 8 otro acorde» ×3 y «compases 7–8» ×3,5. Si sale igual, el compás 8 cambia de color: A′ nunca es una copia exacta. [REVISAR]
- **Ritmo:** patrón base en los compases 1, 3, 5 y 7, una variante (mueve, añade o quita un golpe) en los 2, 4 y 6, y un remate con corcheas o semicorcheas en el compás 8. [REVISAR]
- **Opción 1:** ya no va sostenida; lleva pocos golpes largos (tiempo 1 y un empuje). [REVISAR]
- **Voicings:** en A′ el mismo acorde puede cambiar de inversión (40 %). [REVISAR]

Escucha: `pruebas/escucha/maqueta_v6/` (trap en La, 140, semilla 41; rage en Mi, 140, 42; piano en Re, 130, 43). 0 notas fuera de la escala.

**Escucha de la v6 (P.P., 21 dic. 2026): 8 de 9 bien.** Trap 2/3, rage 3/3, piano 3/3. «Esto ya está mejor.»
- Mal: trap opción 2 (`Im9 (6t) – Vsus4 (10t) ‖ bVII7sus4 (6t) – IVm9 (10t)`). Posible causa: solo dos acordes por mitad, con duraciones desiguales (6 + 10 tiempos), por el adelanto de un compás partido. [REVISAR]
- P.P. pide escuchar con una onda de sierra: la página de escucha v6 ya suena con dos sierras algo desafinadas y un filtro paso bajo, en vez del one-shot de piano.
- **Ajuste tras la escucha:** ningún acorde pasa de 8 tiempos y, si una mitad tiene solo 2 acordes, duran lo mismo. [REVISAR] Los casos de escucha se regeneraron con esta regla (las mismas semillas dan otras progresiones).
