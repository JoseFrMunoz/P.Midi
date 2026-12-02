# Acordes por estilo — P.Midi

2 dic. 2026 · Investigación pedida por P.P. tras la escucha de la parte 1.

## Por qué

En la escucha de la parte 1 sonaba solo la línea melódica. Los acordes existían por dentro, pero no se oían. P.P. aclara que «solo melodía» excluye bajo y batería, **no los acordes**. La parte melódica tiene que llevar su progresión, con acordes más o menos complejos según el estilo: tríadas, quintas, séptimas, novenas e incluso oncenas.

Este documento cruza los tipos de acorde con los 8 estilos y los 2 productores, y saca las reglas que ahora lee el motor (`reglas/pmidi_reglas.json`, campos `extensiones` y `acordes`).

## Tipos de acorde que usa P.Midi

Notas en semitonos desde la fundamental.

| Tipo | Notas | Carácter | Dónde |
|---|---|---|---|
| Quinta | 1 – 5 (– 8) | Vacío, duro, sin modo | Trap, drill, Southside |
| Tríada | 1 – 3 – 5 | Directo | Trap, drill, soul clásico |
| add9 | 1 – 3 – 5 – 9 | Color sin la 7.ª; el menor add9 es oscuro y abierto | Trap (Metro), pop oscuro |
| sus2 / sus4 | 1 – 2 – 5 / 1 – 4 – 5 | Ambiguo, sin 3.ª | Southside, drill UK |
| Séptima | m7, maj7, 7, ø7 | La base del soul, el boom bap y el R&B | Casi todos menos trap puro |
| Novena | m9, maj9, 9 | Color de jazz y R&B | Boom bap, jazz rap, R&B, neo soul, blues |
| Oncena / trecena | m11 (en menores); 13 (en mayores y dominantes: la 11.ª natural choca con la 3.ª mayor) | Lo más abierto | Neo soul, jazz rap, blues (13) |
| 7sus4 (V7sus) | 1 – 4 – 5 – ♭7 (+9, +13) | Dominante suave, gospel | Soul, neo soul |

Reglas de construcción (teoría general):

- En los acordes extendidos se puede quitar la 5.ª sin perder el carácter. Lo que define el acorde es la 3.ª y la 7.ª ([Wikipedia: Extended chord](https://en.wikipedia.org/wiki/Extended_chord)).
- **Voicing sin fundamental (rootless):** 3.ª y 7.ª más tensiones (9.ª, 13.ª), sin la fundamental, porque la pone el bajo. Tipo A: 3-5-7-9. Tipo B: 7-9-3-5. En dominantes, la 13.ª sustituye a la 5.ª ([piano.org](https://piano.org/theory/rootless-voicings/), [voicinglab](https://voicinglab.com/learn/what-are-rootless-voicings), [Piano With Jonny](https://pianowithjonny.com/piano-lessons/play-rootless-voicings-on-a-jazz-piano-ballad/), [Earl MacDonald](https://www.earlmacdonald.com/jazz-piano-lessons/rootless-left-hand-piano-voicings/)). Como P.Midi no genera bajo, el voicing sin fundamental deja la raíz implícita, igual que en un sample de Rhodes.
- **Enlace de voces:** las notas comunes se mantienen en la misma voz, el resto se mueve por grado y ninguna voz salta más de una 3.ª si se puede evitar ([Berklee: voicings](https://online.berklee.edu/takenote/basic-piano-voicing-techniques/), [Berklee: voice leading](https://online.berklee.edu/takenote/voice-leading-paradigms-for-harmony-in-music-composition/), [Wikipedia: Voice leading](https://en.wikipedia.org/wiki/Voice_leading)). En pop y jazz es una tendencia, no una norma: un salto vale si luego vuelve a moverse poco ([Yamaha Hub](https://hub.yamaha.com/poprock-voicings-part-1)).
- **Graves sin barro:** por debajo de Mi4 en FL (MIDI 52) se evitan terceras y segundas juntas, porque suenan turbias. Es el «límite de intervalo grave» de la teoría clásica **[REVISAR: teoría general, sin fuente en esta búsqueda]**.
- **Acordes por debajo de la melodía:** la nota más aguda del acorde queda por debajo de la nota más grave de la melodía en ese tramo **[REVISAR: criterio de producción]**.

Dato general: en un análisis de transcripciones de 10 géneros, la **m7** es la séptima más común, seguida de la **dominante 7**. La **maj7** es rara salvo en folk y músicas del mundo ([arXiv 2512.14602](https://arxiv.org/pdf/2512.14602)). No hay estadísticas públicas de novenas por género. Hooktheory solo da una «complejidad de acordes» por tema.

## Cruce con los estilos

Pesos = probabilidad de que una opción use ese tipo de acorde en toda la progresión. Cada opción sortea su tipo, así que las 5 opciones no suenan igual de densas.

| Estilo | Tipos de acorde (peso) | Voicing | Ritmo de los acordes | Fuentes |
|---|---|---|---|---|
| **Trap** | tríada 40 · add9 20 · m7 15 · sus2 10 · quinta 10 · 9.ª 5 | cerrado, 3–4 notas | sostenido 65 · pulso 20 · empujado 15 | Tríadas menores como base; add9, sus2 y m7 como color sin llegar al R&B ([emastered](https://emastered.com/blog/trap-chord-progressions), [chordprogressionmaker](https://chordprogressionmaker.com/blog/trap-chord-progressions/), [drumloopai](https://www.drumloopai.com/blog/trap-chord-progressions/)). El trap soul usa m7 y m9 ([beatkey](https://beatkey.app/how-to-make-trap-soul-music)). Análisis de 108 temas: i, iv y ♭VI en bucles de 1–4 acordes. |
| **Metro Boomin** | tríada 35 · add9 30 · 7.ª 20 · 9.ª 10 · quinta 5 | cerrado, 3–4 | sostenido 70 · pulso 20 · empujado 10 | Estudio: i(add9)–♭II7 (Bad and Boujee), i–iv–v todo menor, V mayor de la menor armónica como color. |
| **Southside** | tríada 35 · sus2 25 · quinta 20 · add9 10 · 7.ª 10 | cerrado o quinta, 3 | sostenido 60 · pulso 40 | Estudio: armonía estática, acordes ambiguos (sus2, ♯5), ♭II frigio (24 % de sus temas). Menor armónica e i–iv–♭II–V como color oscuro ([ffunk](https://ffunk.com/blog/dark-trap-chord-progressions)). |
| **Drill** | tríada 45 · sus4 20 · 7.ª 15 (ø en ii) · quinta 10 · add9 10 | cerrado, 3–4 | sostenido 70 · pulso 30 | UK: sus4 y disminuidos donde el trap usa tríadas, cuerdas y piano cinematográficos. NY: dos acordes menores ([orphiq](https://orphiq.com/resources/drill-chords), [wavgrind](https://wavgrind.com/blogs/music-production/drill-chord-progressions), [LANDR](https://blog.landr.com/drill-chords/)). |
| **Boom bap** | 7.ª 45 · 9.ª 40 · 11.ª 10 · tríada 5 | cerrado 60 · sin fundamental 40, 4 notas | golpes 45 · sostenido 35 · pulso 20 | Tríadas sustituidas por 7.ª y 9.ª del soul y el jazz; m7, 9 dominante y semidisminuido; mucho dórico; i7–iv7 y ii7–V7–Imaj7 ([beatstorapon](https://beatstorapon.com/blog/how-to-make-a-boom-bap-beat/), [veena](https://veena.studio/blog/chord-progressions-for-hip-hop), [chordoo](https://www.chordoo.com/blog/hip-hop-chord-progressions-for-beats)). La armonía viene del sample. Estudio: menores paralelos que bajan por tonos (Pete Rock). |
| **Jazz rap** | 9.ª 45 · 11.ª/13.ª 35 · 7.ª 20 | sin fundamental 75 · cerrado 25, 4 notas | charleston 45 · sostenido 30 · empujado 25 | Voicings A/B de 3-7-9-13 ([piano.org](https://piano.org/theory/rootless-voicings/)). Estudio: siempre extendida, m7, m9, m11, maj7, maj9, 9 y 13; ii–V–I; vamp de un acorde (Williams 2010). Las 7.ª mayores y menores mezcladas en los samples de soul (Dilla, Pete Rock) ([Lofi Weekly](https://lofiweekly.com/2024/10/07/3-jazz-soul-inspired-chord-progressions-for-hip-hop-producers/)). |
| **R&B** | 9.ª 45 · 7.ª 35 · 11.ª/13.ª 20 | cerrado 50 · sin fundamental 50, 4 notas | sostenido 55 · empujado 25 · pulso 20 | Las maj7 son el color típico; m9 y 9 dominante; G13 por G7; voicings cerrados sin fundamental para que los acordes se fundan; ii7–V7–Imaj7, Imaj7–IVmaj7, ♭VIImaj7–Imaj7 ([Native Instruments](https://blog.native-instruments.com/rhythm-and-blues-chord-progressions/), [violetrecording](https://violetrecording.com/rnb-chord-progressions/), [chordmap](https://chordmap.io/blog/rnb-chord-progressions-guide), [orangecandy](https://orangecandymusic.com/10-distinctive-rnb-chord-progressions-every-producer-should-know/)). Hudson 2022: el bajo reinterpreta el acorde. |
| **Neo soul** | 11.ª/13.ª 45 · 9.ª 40 · 7.ª 15 | sin fundamental 70 · cerrado 30, 4–5 notas | empujado 45 · sostenido 40 · pulso 15 | m9 y m11 como base; dominantes cambiados por sus (V13sus); racimos sin fundamental (Glasper); maj7, m11; vamp dórico im9–IVmaj9; evitar el ii–V–I ([PianoGroove](https://www.pianogroove.com/live-seminars/neo-soul-jazz-harmony/), [orangecandy](https://orangecandymusic.com/top-neo-soul-chords-you-need-to-know-and-how-to-use-them/), [freejazzlessons](https://www.freejazzlessons.com/robert-glasper-piano/), [Piano World](https://forum.pianoworld.com/ubbthreads.php/topics/3204378/chord-voicings-for-neo-soul-chords-m9-11-13.html)). |
| **Soul clásico** | tríada 45 · 7.ª 45 (maj7, 7sus4) · 9.ª 10 | cerrado, 3–4 | gospel (1, 2 y 4) 45 · pulso 30 · sostenido 25 | Progresiones sencillas cercanas al gospel y al blues, con golpes limpios ([chordmap](https://chordmap.io/blog/rnb-chord-progressions-guide)); I–vi–IV–V y Imaj7–IVmaj7–V7–Imaj7 ([beatkey](https://beatkey.app/how-to-make-soul-music)); V7sus4 gospel, más suave que V7 ([Piano With Jonny](https://pianowithjonny.com/piano-lessons/play-gospel-piano-the-6-step-beginner-guide/), [piano.org](https://piano.org/chords/dominant-7th-sus4/c/), [Jazz Piano Blog](https://jazzpianoblog.com/the-dominant-7-sus4-chord/)); m7 alternando con 7 dominante en soul ([Wikipedia: Major seventh chord](https://en.wikipedia.org/wiki/Major_seventh_chord)). |
| **Blues** | 7.ª dominante 50 · 9.ª 30 · 13.ª 20 | cerrado 60 · sin fundamental 40, 4 notas | shuffle 65 · pulso 20 · sostenido 15 | Todos dominantes; 9.ª y 13.ª como color; mano izquierda 3.ª–♭7 y derecha 13-9-5 ([PianoGroove](https://www.pianogroove.com/blues-piano-lessons/blues-comping-patterns-rhythms/), [Piano With Jonny](https://pianowithjonny.com/piano-lessons/quartal-voicings-blues-band-accompaniment/), [piano-ology](https://piano-ology.com/blues-piano-lessons/major-12-bar-blues-shuffle-comping-pattern-7/)). Shuffle de tresillo ([Piano With Jonny](https://pianowithjonny.com/piano-lessons/how-to-play-a-blues-shuffle-for-beginner-piano/)). |

### Ritmos de la capa de acordes

| Ritmo | Golpes por compás | Estilos |
|---|---|---|
| Sostenido | Uno por acorde; los iguales seguidos se unen hasta 2 compases | Trap, drill, R&B, neo soul |
| Pulso | En 1 y 3 | Varios |
| Empujado | Entra una corchea antes del compás | Neo soul, R&B, jazz rap |
| Charleston | 1 y el «y» del 2 (comping de jazz) | Jazz rap |
| Gospel | 1, 2 y 4 (golpes cortos) | Soul clásico |
| Shuffle | 1, «y» del 2, 3, «y» del 4, con swing de tresillo | Blues |
| Golpes | 1 y el «y» del 3, cortos (como un chop) | Boom bap |

### Registro

- Acordes por debajo de la melodía.
- **Trap, drill y productores:** acordes entre Re4 y Sol5 en FL (MIDI 50–67) y melodía encima.
- **R&B, neo soul y soul:** la melodía sube a un centro de Sol5 en FL (MIDI 67) y los acordes quedan entre Do4 y Mi5 en FL (MIDI 48–64) **[REVISAR]**.

## Progresiones añadidas

Se mantienen las medidas en tus 108 temas y las del estudio. Se añaden, con poco peso, progresiones que piden las fuentes:

- **Trap:** i–iv–♭II–V y i–♭VI–i–V (menor armónica, color oscuro).
- **Metro:** i–iv–v–i (todo menor) e i–♭II7 (oscilación).
- **Southside:** i–i–V–V (menor armónica).
- **Drill:** i–iv–i–iv (NY, dos menores) e i–♭VI–iiø–V (UK).
- **Boom bap:** iv7–iv7–i7–i7 e ii7–V7–Imaj7.
- **R&B:** Imaj7–IVmaj7, ii7–V7–Imaj7 y ♭VIImaj7–Imaj7.
- **Neo soul:** ii9–V13sus–Imaj9 e i11–♭VImaj9–♭VII13sus–i11.
- **Soul:** Imaj7–IVmaj7–V7sus–Imaj7 e I–vi7–ii7–V7sus.

Son progresiones genéricas del estilo, no de un tema concreto.

## Límites

- Para trap, drill, Metro y Southside no hay transcripciones fiables de voicings. Las fuentes son blogs de producción y el propio estudio. Los pesos son propuesta **[REVISAR]**.
- Para jazz, blues, soul y voicings en general hay fuentes de enseñanza sólidas (Berklee, lecciones de jazz).
- Ninguna fuente da porcentajes de uso de 9.ª u 11.ª por estilo. Los pesos salen del cruce de descripciones y se afinan al escuchar.
