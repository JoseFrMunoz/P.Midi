# Estudio de estilos — P.Midi

Nov 28, 2026 · @P.P

## Decisiones de P.Midi

P.Midi es un plugin para FL Studio que genera solo melodía MIDI, desde cero y sin repetir combinaciones; este estudio y las decisiones de abajo servirán para escribir el prompt para Claude Code.

- **Nombre:** P.Midi (solo la P y la M en mayúscula).

- **Qué genera:** solo melodía. Ni acordes, ni bajo, ni batería.

- **Filtros:** estilo, escala, rango de octavas. El tempo se lee del proyecto de FL.

- **Paleta de color:** fría por defecto (de momento), con más paletas para que el plugin pueda cambiar de color.

- **Ventana:** se puede cambiar de tamaño.

<!-- -->

- **Filtro por productor:** filtro independiente de los estilos (de momento Metro Boomin y Southside); se usa solo o combinado con cualquier estilo. P.Midi genera melodías nuevas inspiradas en su forma de componer; nunca copia melodías suyas.

**Generación**

- **Longitud:** cada melodía dura siempre 8 compases, en todos los estilos (el blues usa su forma de 8 compases).

- **Opciones:** cada vez que se genera salen 5 melodías distintas para escuchar y arrastrar a FL.

- **Carácter:** dinámicas, nada repetitivas ni monótonas, sobre progresiones complejas del estilo elegido.

- **Rueda de variedad (0–100 %):** controla cuánto se diferencian las 5 melodías entre sí. Con valores bajos son variaciones de una misma idea; con valores altos cada una va por su lado (una más rítmica, otra más cantable, otra con más saltos, etc.).

- **Otros controles:** de momento ninguno más.

**Funciones añadidas**

- **Swing y humanización:** control para ajustar el swing y la variación humana de tiempos y velocities; por defecto toma el valor del perfil del estilo.

- **Bloquear compases:** marcar compases de una melodía que gusten y regenerar solo el resto.

- **Arrastrar a FL:** cada una de las 5 melodías se arrastra directamente al Piano Roll o a la Playlist como MIDI.

- **Preescucha:** sonido interno sencillo para escuchar cada opción antes de arrastrarla.

- **Historial:** guarda las generaciones anteriores para recuperar opciones que se hayan perdido.

- **Descartado:** elegir la nota de inicio o de cierre.

**Objetivo de las melodías**

P.Midi tiene que crear melodías lo más complejas y completas posible, y que tengan sentido musical dentro del estilo elegido. Para conseguirlo:

- **Motivo que se desarrolla:** cada melodía parte de un motivo corto de 2–4 notas y lo desarrolla con variaciones (repetición, transposición, inversión, cambio de ritmo, respuesta) a lo largo de los 8 compases, en vez de encadenar notas al azar.

- **Notas del acorde en los tiempos fuertes:** las notas que caen en tiempos fuertes pertenecen al acorde de la progresión interna; las de paso usan las tensiones típicas del estilo (9ª y 11ª en neo soul y R&B, blue notes en blues, aproximaciones cromáticas en jazz rap, b2 en drill y trap).

- **Huella para no repetir:** cada melodía guarda una huella (estilo, tonalidad, progresión, ritmo e intervalos) y se descarta cualquier resultado igual o demasiado parecido a uno anterior (ver la sección de comparativa).

**Pendiente**

- [ ] Estudio exhaustivo: 8 estilos y 2 productores hechos el 1 dic. 2026; productores pendientes de revisión de P.P.

- [x] P.P. pasa la lista de temas a analizar (títulos o archivos MIDI) de cada estilo y de cada productor.

- [x] Análisis de los 108 temas hecho (1 dic. 2026). Reglas en Reglas para P.Midi, aprobadas por P.P. el 1 dic. 2026.

- [ ] Prompt para Claude Code con las reglas aprobadas.

- [x] Boceto visual v2 de la interfaz: [P.Midi — Boceto de interfaz](https://claude.ai/artifact/SkvFaTxAc3VauUkEnR5v5i). Se deja así de momento.

En los perfiles de cada estilo, la armonía se usa solo por dentro, como progresión oculta para que la melodía caiga en notas que suenen al estilo; no se exporta. Las filas de bajo quedan como referencia y P.Midi no las genera.

## Cómo se usa este estudio

Cada estilo se convierte en un perfil de reglas que el plugin lee para generar una melodía MIDI desde cero. El tempo no se elige: se lee del proyecto de FL, y el perfil solo indica el rango en el que el estilo suena natural y si se piensa a medio tiempo.

Todos los perfiles usan los mismos parámetros, para que luego pasarlos a datos sea directo:

| Parámetro      | Qué controla                                                                       |
|----------------|------------------------------------------------------------------------------------|
| Tempo          | Rango típico en BPM y si el groove va a medio tiempo                               |
| Swing y groove | Cuánto se retrasan las notas a contratiempo y cuánta variación humana llevan       |
| Escalas        | Escalas permitidas y su peso (cuánto se usa cada una)                              |
| Armonía        | Tipo de acordes (tríadas, 7ª, 9ª, 11ª, 13ª), progresiones típicas y ritmo armónico |
| Bajo           | Rol del bajo (808 con glide, bajo eléctrico, walking), notas y ritmo               |
| Melodía        | Longitud de motivo, saltos, repetición, notas de adorno                            |
| Densidad       | Cuántas notas por compás y cuánto silencio                                         |
| Rangos         | Octavas típicas de bajo, acordes y melodía (en notación de FL, C5 = Do central)    |
| Velocity       | Rango de intensidad y acentos                                                      |

Las cifras son puntos de partida sacados de guías de producción y de teoría musical; se ajustan al probar el plugin con tu oído.

## Trap

La melodía de trap es corta, repetitiva y estrecha: un motivo diatónico en menor, por grados conjuntos, de 2 a 4 compases, que se repite sobre 1 a 4 acordes y deja mucho aire al 808. Los tres temas medidos en Hooktheory (No Type, Hot N-gga, Hot) son 100 % diatónicos, se mueven por grados conjuntos y tienen una complejidad melódica muy baja (4–14 sobre 100).

| Regla              | Valor para P.Midi                                                                                                                               | Estado                                                   |
|--------------------|-------------------------------------------------------------------------------------------------------------------------------------------------|----------------------------------------------------------|
| Tempo              | 130–160 BPM a medio tiempo (caja en el 3); hasta 180 en trap rápido                                                                             | Confirmado (5 fuentes)                                   |
| Swing              | 0–15 %, solo en notas rápidas; la melodía va recta                                                                                              | Rango (NI: sin swing; Beatstorapon: 10–15 %)             |
| Escalas            | Menor natural (peso alto); menor armónica y frigia como color (7ª elevada o b2)                                                                 | Confirmado                                               |
| Armonía interna    | Bucle de 1–4 acordes; muy típica la oscilación de 2 acordes (i–VI, VI–i, i–v, i–bII); i–VI–III–VII como bucle de 4; un acorde cada 1–2 compases | Confirmado (Adams 2020, TIDAL, Hooktheory)               |
| Motivo             | 2–4 notas por compás; bucle de 2 compases (a veces 1 o 4) repetido con cambios mínimos                                                          | Confirmado                                               |
| Movimiento         | Grados conjuntos con algún salto a la 5ª u octava; arpegios de la tríada (a veces en tresillos)                                                 | Confirmado                                               |
| Rango              | Estrecho: 3–12 semitonos por frase (media ~7)                                                                                                   | Confirmado (Hooktheory, 3 temas)                         |
| Notas del acorde   | 50–75 % de las notas; tensión en grados 2, 4 y 6 que resuelve a 1, 3 o 5                                                                        | Confirmado                                               |
| Densidad y espacio | Baja; 2–3 silencios completos de 1–2 tiempos en el loop; nunca competir con el 808                                                              | Confirmado (2 fuentes); silencios exactos sin contrastar |
| Forma              | Pregunta (compás 1–2) y respuesta casi igual (3–4), con el cambio al final                                                                      | Confirmado (PML, Adams)                                  |
| Registro           | Campanas, plucks y piano altos: C5–C7 (notación de FL)                                                                                          | Propuesta                                                |

Temas comprobados: No Type (Mike WiLL Made-It; D menor, VI–i, rango de una octava), Hot N-gga (C# menor, iv–i–iiø–III), Hot (Wheezy; C menor, i–v, rango de 3 semitonos), March Madness (Future; Gm–Eb, arpegios en tresillo).

**Fuentes:** [Adams 2020, *Music Theory Online*](https://www.mtosmt.org/ojs/index.php/mto/article/view/506/65) (académica) · [TIDAL: What makes trap trap](https://tidal.com/magazine/article/what-makes-trap-trap/1-72722) (análisis de temas) · Hooktheory: [No Type](https://www.hooktheory.com/theorytab/view/rae-sremmurd/no-type), [Hot N-gga](https://www.hooktheory.com/theorytab/view/bobby-shmurda/hot-n-gga), [Hot](https://www.hooktheory.com/theorytab/view/young-thug/hot) (análisis de temas) · [Beatstorapon: cinco tipos de trap](https://beatstorapon.com/blog/top-five-types-of-trap-beats/) (guía) · [Composerdeck](https://composerdeck.com/genre/trap) (guía) · [ProductionMusicLive: escalas](https://www.productionmusiclive.com/blogs/news/trap-beat-guide-melodies-3-essential-scales-for-making-melodies) (guía) · [Native Instruments](https://blog.native-instruments.com/how-to-make-a-trap-beat/) (guía) · [Wikipedia: Trap music](https://en.wikipedia.org/wiki/Trap_music) (enciclopédica) · [UCLA Ethnomusicology Review](https://ethnomusicologyreview.ucla.edu/content/trap-reappraisal-stigmatized-practices-and-music-experimentation) (académica, contexto)

## Drill (UK y Nueva York)

Lo que separa el drill del trap es el ritmo: todo se organiza sobre el patrón 3+3+2 (tresillo) en semicorcheas y un ciclo de 2 compases que «flota», con la segunda caja desplazada al 4.º tiempo. La melodía es aún más escasa que en trap (motivos fríos de 2 a 4 notas con mucho silencio), porque el 808 deslizante hace de segunda melodía. Productores como MKThePlug lo dicen así: «los bajos hacen de melodía».

| Regla           | Valor para P.Midi                                                                                                | Estado                                                        |
|-----------------|------------------------------------------------------------------------------------------------------------------|---------------------------------------------------------------|
| Tempo           | 138–150 BPM a medio tiempo; tendencia actual a 146–149                                                           | Confirmado (5 fuentes)                                        |
| Ritmo base      | Acentos y ataques de la melodía sobre 3+3+2 en semicorcheas (posiciones 1, 4 y 7 de cada 8); ciclo de 2 compases | Confirmado (Wikipedia, NYMag, Attack, Pond5, DJ Mag)          |
| Swing           | Recto; la sensación de bote viene del tresillo, no del swing                                                     | Confirmado                                                    |
| Escalas         | Menor natural (peso alto), menor armónica, b2 como color puntual                                                 | Menor confirmado; menor armónica y b2 sin contrastar en drill |
| Armonía interna | 0–2 acordes (pads o cuerdas sostenidos 2–4 compases); a menudo solo una línea                                    | Confirmado                                                    |
| Motivo          | 2–4 notas: fundamental, 3ª menor, 5ª y una nota de tensión                                                       | Confirmado (Beatstorapon, NYMag, Melodigging)                 |
| Espacio         | Al menos un hueco claro en cada compás; compases alternos casi vacíos                                            | Confirmado (2 fuentes)                                        |
| Variación       | Cambiar una nota, la octava o el final del motivo en el compás 4 y en el 8                                       | Sin contrastar (1 fuente)                                     |
| Variante UK     | Motivos más fríos, más espacio, notas largas                                                                     | Confirmado (Beatstorapon, DJ Mag)                             |
| Variante NY     | Más repetición tipo gancho, carácter cinematográfico (cuerdas, violines, metales)                                | Confirmado (DJ Mag, Beatstorapon, NYMag)                      |
| Registro        | Piano o campanas C5–C7; cuerdas C4–C6                                                                            | Propuesta                                                     |

**Fuentes:** [Wikipedia: UK drill](https://en.wikipedia.org/wiki/UK_drill) (enciclopédica) · [DJ Mag: The evolving sound of UK drill](https://direct.djmag.com/longreads/evolving-sound-uk-drill) (entrevistas a Bkay, Carns Hill, MKThePlug y Ghosty) · [What is the sound of drill (New York Magazine, vía AUB)](https://graduateschool.aub.ac.uk/top-news/what-is-the-sound-of-drill.html) (análisis) · [Attack Magazine: Beat Dissected UK drill](https://www.attackmagazine.com/technique/beat-dissected/uk-drill/) (análisis técnico) · [Beatstorapon: how to make a drill beat](https://beatstorapon.com/blog/how-to-make-a-drill-beat/) (guía) · [Pond5: UK drill](https://contributor.pond5.com/2024/05/27/music-briefs-uk-drill/) (guía) · [Orphiq](https://orphiq.com/resources/what-is-drill-music) (guía) · [Melodigging](https://www.melodigging.com/genre/uk-drill) (guía)

## Boom bap

La melodía de boom bap no se compone como una línea continua: se construye como un sample troceado. Son fragmentos cortos (una nota, un golpe, medio compás), uno detrás de otro sin solaparse, a veces transpuestos, que forman un riff nuevo de 2 a 4 compases con swing de MPC. Así lo describen Exarchos (2019) y el propio DJ Premier: trozos «cortos como un guion», reordenados y bajados de tono. Para P.Midi, cada «chop» es un grupo de 1 a 3 notas seguido de silencio.

| Regla                       | Valor para P.Midi                                                                                                                                  | Estado                                                   |
|-----------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------|----------------------------------------------------------|
| Tempo                       | 85–95 BPM (rango amplio 80–100)                                                                                                                    | Confirmado (6 fuentes)                                   |
| Swing                       | 54–62 % en semicorcheas tipo MPC; hasta ~66 % (casi tresillo) en estilo Premier                                                                    | Confirmado; el 66 % es una lectura de Exarchos           |
| Microtiming                 | Notas 0–20 ms por detrás del tiempo, variación de velocity ±10                                                                                     | Propuesta (apoyada en Exarchos y Dilla Time)             |
| Escalas                     | Menor natural y dórica (peso alto), pentatónica menor; mayor con 7ª en el carril soul                                                              | Confirmado                                               |
| Armonía interna             | 1–4 acordes de 7ª y 9ª (m7, m9, maj7); oscilación de 2 acordes; acordes menores paralelos que bajan por tonos (Em–Dm–Cm–Bbm, «The World Is Yours») | Confirmado (Adams, Hein, Beatstorapon)                   |
| Motivo                      | Riff de 2–4 compases hecho de «chops» de 1–3 notas o de medio compás, monofónico (cada trozo corta el anterior)                                    | Confirmado (Exarchos, Premier, MusicRadar, Beatstorapon) |
| Variación por transposición | Repetir un chop desplazado -1 a -5 semitonos (o +2 a +5) para crear la respuesta                                                                   | Confirmado (Beatstorapon, MusicRadar, Attack)            |
| Forma                       | Bucle de 4 compases; compases 1–3 repetidos y el 4 (u 8) con remate distinto; variación quitando notas                                             | Confirmado (Exarchos, MusicRadar, Beatstorapon)          |
| Densidad                    | Baja-media; silencio entre frases para dejar sitio al rap                                                                                          | Confirmado                                               |
| Registro                    | Vientos o teclas C5–C7; acordes C4–C6                                                                                                              | Propuesta                                                |

Temas comprobados: «The World Is Yours» (Pete Rock; frases de 4 compases sobre menores que bajan por tonos, sample acelerado de 80 a 87 BPM), «Passin' Me By» (J-Swift; i a v7), estilo DJ Premier (chops transpuestos, «Take It Personal» con mucho swing).

**Fuentes:** [Exarchos 2019, *Boom Bap ex Machina*](https://repository.uwl.ac.uk/5150/1/Boom%20Bap%20ex%20Machina-%20Hip-Hop%20Aesthetics%20and%20the%20Akai%20MPC.pdf) (académica) · [Adams 2020, *Music Theory Online*](https://www.mtosmt.org/ojs/index.php/mto/article/view/506/65) (académica) · [DJ Premier, conferencia RBMA](https://www.redbullmusicacademy.com/lectures/dj-premier-you-know-my-steez) (productor) · [Microchop sobre DJ Premier](https://microchop.substack.com/p/dj-premier-and-the-importance-of) (análisis) · [Ethan Hein: Ahmad Jamal y el hip hop](https://ethanhein.substack.com/p/ahmad-jamal-and-hip-hop) (musicología) · [Rolling Stone: Dilla Time](https://www.rollingstone.com/music/music-features/charnas-dilla-time-1286599/) (libro) · [MusicRadar: estilo DJ Premier](https://www.musicradar.com/tuition/tech/how-to-recreate-dj-premiers-sample-slicing-and-sequencing-style-645485) (guía técnica) · [Attack Magazine: 90s boom bap](https://www.attackmagazine.com/technique/beat-dissected/90s-boom-bap-hip-hop/) (análisis técnico) · [Beatstorapon: boom bap](https://beatstorapon.com/blog/how-to-make-a-boom-bap-beat/) (guía) · [Audeobox](https://www.audeobox.com/learn/fl-studio/how-to-make-boom-bap-beats-in-fl-studio/) (guía)

## Jazz rap

El jazz rap es boom bap con timbre y armonía de jazz. La melodía es una frase corta de vientos, vibráfono o guitarra que se repite en bucle y dialoga con la voz, sobre acordes extendidos y una figura de contrabajo también en bucle. Williams (2010) lo resume así: lo que identifica el jazz en estos temas es más el timbre y la interpretación (contrabajo, saxo, trompeta con sordina, vibráfono, swing) que la sintaxis armónica.

| Regla              | Valor para P.Midi                                                                                                                        | Estado                                                                |
|--------------------|------------------------------------------------------------------------------------------------------------------------------------------|-----------------------------------------------------------------------|
| Tempo              | 80–100 BPM                                                                                                                               | Confirmado (3 fuentes)                                                |
| Swing              | 56–64 % en semicorcheas, o corcheas swing; microtiming detrás del tiempo                                                                 | Confirmado (Williams, Melodigging, NI)                                |
| Escalas            | Dórica (peso alto), mayor, menor melódica, mixolidia                                                                                     | Dórica y mayor confirmadas; menor melódica es propuesta               |
| Armonía interna    | Siempre extendida: m7, m9, m11, maj7, maj9, 9, 13; ii–V–I; vamp de un acorde; menores en paralelo (ii–V–i descontextualizado, Pete Rock) | Confirmado                                                            |
| Motivo             | Frase de 1–2 compases (viento, vibráfono o guitarra) repetida, en pregunta-respuesta con la voz                                          | Confirmado (Williams, Melodigging, Wikipedia)                         |
| Notas objetivo     | 3ª, 7ª y 9ª del acorde en tiempos fuertes; aproximaciones cromáticas de semitono                                                         | Propuesta (teoría de jazz general; no aparece en fuentes de jazz rap) |
| Forma              | Bloques de 4 compases; la figura se mantiene y cambia en el último bloque de 4 (Rebirth of Slick)                                        | Confirmado (Williams, Adams)                                          |
| Bucles irregulares | Ocasionales de 3 compases (Electric Relaxation)                                                                                          | Confirmado (Adams), uso puntual                                       |
| Densidad           | Media; respuesta más densa que pregunta; espacio para mini-solos                                                                         | Confirmado (Melodigging)                                              |
| Registro           | Vientos y vibráfono C5–C7; voicings de Rhodes C4–C6                                                                                      | Propuesta                                                             |

Temas comprobados: «Excursions» (A Tribe Called Quest; contrabajo de Art Blakey en bucle, oscilación Em–F), «Rebirth of Slick» (Digable Planets; intro 4+4+4+4 y bajo variado en el último bloque), «Jazz (We've Got)» (4 compases de *On Green Dolphin Street*).

**Fuentes:** [Williams 2010, *The Construction of Jazz Rap as High Art*](https://www.amherst.edu/media/view/353983/original/Williams+-+The+Construction+of+Jazz+Rap+as+High+Art+in+Hip-Hop+Music.pdf) (académica) · [Adams 2020, *Music Theory Online*](https://www.mtosmt.org/ojs/index.php/mto/article/view/506/65) (académica) · [Ethan Hein: Ahmad Jamal y el hip hop](https://ethanhein.substack.com/p/ahmad-jamal-and-hip-hop) (musicología) · [Ubisoft: A Tribe Called Quest](https://www.ubisoft.com/en-us/game/rocksmith/plus/news-updates/1SvZ37Jz0UwIoSXjeDqjwQ/a-tribe-called-quests-marriage-of-jazz-and-hiphop) (análisis de temas) · [Native Instruments: jazz rap](https://blog.native-instruments.com/how-to-make-a-jazz-rap-beat/) (guía técnica) · [Melodigging: jazz rap](https://www.melodigging.com/genre/jazz-rap) (guía) · [Melodigging: jazz boom bap](https://www.melodigging.com/genre/jazz-boom-bap) (guía) · [Wikipedia: Jazz rap](https://en.wikipedia.org/wiki/Jazz_rap) (enciclopédica)

## R&B contemporáneo

En R&B la melodía se piensa como una voz: se mueve por grados conjuntos y tiene un rango más amplio que en el rap (hasta dos octavas en un tema, una o una y media por sección). Va sobre bucles diatónicos de 2 a 4 acordes de 7ª y 9ª, y usa más tensiones (59–64 % de notas del acorde frente al 75–89 % del soul). El rasgo armónico más característico, según Hudson (2022), es que el bajo reinterpreta el acorde: una 3ª por debajo convierte Dm en Bbmaj7, y un bajo que desciende bajo voces fijas da movimiento sin cambiar de acorde.

| Regla            | Valor para P.Midi                                                                                                                               | Estado                                                    |
|------------------|-------------------------------------------------------------------------------------------------------------------------------------------------|-----------------------------------------------------------|
| Tempo            | 60–100 BPM sentidos; a menudo programado al doble (120–145) a medio tiempo                                                                      | Confirmado (MPW, Audeobox, Hooktheory)                    |
| Swing            | 0–15 % en lo moderno; hasta 50–65 % de groove en lo clásico                                                                                     | Rango (MPW)                                               |
| Escalas          | Menor natural y dórica (peso alto), mayor; pentatónicas para adornos                                                                            | Confirmado                                                |
| Armonía interna  | Bucles de 2–4 acordes de 7ª/9ª: VI7–iv7–v7–i7, iii7–IV7–ii7, Imaj7–vi7–ii7–V7, i–iv–VII–III, Imaj9–viim7; acordes prestados (iv menor en mayor) | Confirmado (Hooktheory, MPW, Musokit, NI)                 |
| Bajo interno     | Extensiones inversas: bajo una 3ª por debajo del acorde; bajo descendente bajo voces fijas                                                      | Confirmado en lo académico (Hudson), apoyado por MPW      |
| Melodía          | Grados conjuntos; corcheas en versos (≈0,5–1 tiempo por nota); notas largas al final de frase                                                   | Confirmado (Hooktheory, 2 temas)                          |
| Rango            | 10–17 semitonos por sección (G3–C5 típico)                                                                                                      | Confirmado (Hooktheory, 2 temas)                          |
| Notas del acorde | ~60 %; 9ª, 11ª y 6ª como notas largas de color                                                                                                  | Confirmado                                                |
| Adornos          | Grupos rápidos de 3–5 notas (melismas) al final de frase, más suaves                                                                            | Propuesta (rasgo vocal reconocido; sin cifras en fuentes) |
| Forma            | Frase de 1–2 compases; contramelodía que responde y rellena los huecos de la principal                                                          | Confirmado (MPW, BeatKey)                                 |
| Registro         | Voz y lead G3–C5; teclas C4–C6                                                                                                                  | Confirmado (Hooktheory)                                   |

Temas comprobados: «Thinkin Bout You» (Frank Ocean; A menor VI7–iv7–v7–i7, rango G3–G5), «Snooze» (SZA; C mayor iii7–IV7–ii7, 64 % notas del acorde), «God's Plan» y «Passionfruit» (Drake; bucles i–ii y bajo descendente, según Hudson), «Be Without You» (Mary J. Blige; Dm que pasa a Bbmaj7 por el bajo).

**Fuentes:** [Hudson 2022, *Current Musicology*](https://pdfs.semanticscholar.org/5d6e/7178a144fe367d7fb7395d7a065d9b42c327.pdf) (académica) · Hooktheory: [Thinkin Bout You](https://www.hooktheory.com/theorytab/view/frank-ocean/thinkin-bout-you), [Snooze](https://www.hooktheory.com/theorytab/view/sza/snooze) (análisis de temas) · [Music Production Wiki: R&B](https://musicproductionwiki.com/articles/how-to-make-rnb-music.html) (guía) · [Musokit: progresiones R&B](https://musokit.com/rnb-chord-progressions) (guía) · [Native Instruments: R&B](https://blog.native-instruments.com/rhythm-and-blues-chord-progressions/) (guía) · [Audeobox: R&B en FL](https://www.audeobox.com/learn/fl-studio/how-to-make-rnb-beats-in-fl-studio/) (guía) · [Wikipedia: Contemporary R&B](https://en.wikipedia.org/wiki/Contemporary_R%26B) (enciclopédica)

## Neo soul

El neo soul combina armonía de jazz sin resolver con un groove microrrítmico. Usa bucles de 3 a 4 acordes extendidos (m9, m11, maj9, 13sus) que se mueven por pasos y evitan las resoluciones dominantes. La melodía es lenta, por grados conjuntos y llena de color (9ª, 11ª), sobre una base donde unos elementos van adelantados y otros atrasados a la vez. Es el «tiempo Dilla» que D'Angelo y Questlove copiaron de las cintas de J Dilla.

| Regla               | Valor para P.Midi                                                                                                                                                        | Estado                                                                                                   |
|---------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------|----------------------------------------------------------------------------------------------------------|
| Tempo               | 65–100 BPM (clásico 70–85; época Soulquarians 60–80)                                                                                                                     | Confirmado (BeatKey, MPW)                                                                                |
| Groove              | Swing 58–62 % o hats 10–15 %; unas notas adelantadas 2–5 ms y otras atrasadas 10–20 ms; nunca cuantizado del todo                                                        | Concepto confirmado (Dilla Time, Danielsen vía Wikipedia, BeatKey, MPW); cifras en ms de una sola fuente |
| Escalas             | Dórica (peso alto), mixolidia, menor natural, mayor; pentatónica menor en la melodía                                                                                     | Confirmado (BeatKey, Hooktheory, MPW)                                                                    |
| Armonía interna     | Bucles de 3–4 acordes: im7–IV7 (vamp dórico), im9–IVmaj9, i7–VII–VImaj7–VII, Imaj9–IVmaj9–iiim7–bVIImaj7; turnaround iim7b5–V7b9–im9 cada 4/8 compases; pocos dominantes | Confirmado (PianoGroove, BeatKey, Musokit)                                                               |
| Voicings internos   | Sin fundamental arriba; racimos 9ª-3ª-11ª; nota superior común entre acordes; inversiones constantes                                                                     | Confirmado (PianoGroove, Orange Candy, Hooktheory D'Angelo)                                              |
| Melodía             | Lenta (≈1,5–2 tiempos por nota), grados conjuntos, notas largas en 9ª y 11ª                                                                                              | Sin contrastar (1 tema medido); coherente con R&B                                                        |
| Adornos             | Nota de adorno desde un semitono por debajo hacia la 3ª o la 7ª                                                                                                          | Sin contrastar (PianoGroove)                                                                             |
| Rango               | Hasta ~1,5 octavas (F#3–D5)                                                                                                                                              | Sin contrastar (1 tema)                                                                                  |
| Notas del acorde    | ~60 %                                                                                                                                                                    | Confirmado (Hooktheory D'Angelo, coherente con R&B)                                                      |
| Color fuera de tono | iv prestado, disminuido de paso, voz interna cromática                                                                                                                   | Confirmado (Orange Candy, MPW)                                                                           |
| Registro            | Melodía G3–D5; voicings C4–C6                                                                                                                                            | Propuesta                                                                                                |

Temas comprobados: «Untitled (How Does It Feel)» (D'Angelo; D mixolidio en 6/8, vi–I–VII–v–IV9 con inversiones, complejidad armónica 95/100), «Brown Sugar» y «On & On» (bucle i7–VII–VImaj7–VII), discos *Voodoo* y *Baduizm* como referencia del groove.

**Fuentes:** [Rolling Stone: Dilla Time (Charnas)](https://www.rollingstone.com/music/music-features/charnas-dilla-time-1286599/) (libro) · [Wikipedia: Neo soul](https://en.wikipedia.org/wiki/Neo_soul) (enciclopédica, cita a Danielsen) · [Hooktheory: Untitled](https://www.hooktheory.com/theorytab/view/dangelo/untitled-how-does-it-feel) (análisis de tema) · [Hudson 2022](https://pdfs.semanticscholar.org/5d6e/7178a144fe367d7fb7395d7a065d9b42c327.pdf) (académica) · [PianoGroove: neo soul](https://www.pianogroove.com/?p=21017) (clase) · [BeatKey: neo soul](https://beatkey.pages.dev/how-to-make-neo-soul-music) (guía) · [Music Production Wiki: neo soul](https://musicproductionwiki.com/articles/how-to-make-neo-soul) (guía) · [Orange Candy: acordes fuera de tono](https://orangecandymusic.com/how-neo-soul-uses-out-of-key-chords/) (guía) · [Musokit](https://musokit.com/rnb-chord-progressions) (guía)

## Soul clásico

El soul clásico es el estilo más consonante y cantable de la lista: tonalidad mayor, progresiones diatónicas con color gospel, una melodía por grados conjuntos con muchísimas notas del acorde (89 % en «My Girl») y frases en pregunta-respuesta entre voz y vientos o coros. El análisis del bajo de James Jamerson da una regla de colocación aplicable a cualquier línea melódica: las notas del acorde van siempre en el tiempo 1 y casi siempre en los tiempos fuertes, y las de paso o cromáticas, en las partes débiles, sobre todo justo antes del cambio de acorde.

| Regla            | Valor para P.Midi                                                                                                                              | Estado                                                 |
|------------------|------------------------------------------------------------------------------------------------------------------------------------------------|--------------------------------------------------------|
| Tempo            | 60–125 BPM: baladas 60–72 (a menudo 12/8), medio tiempo 88–110, Motown bailable ~120                                                           | Confirmado (Melodigging, Outwood, Hooktheory)          |
| Swing            | Recto en Motown; tresillos de corchea en baladas 12/8                                                                                          | Confirmado                                             |
| Escalas          | Mayor (peso alto), pentatónica mayor, mixolidia; blue notes solo como adorno                                                                   | Confirmado                                             |
| Armonía interna  | I–vi–IV–V, I–IV–I–V, I–ii7–IV–V, ii7–V7–Imaj7, IV–iii–ii–I, vamp de 2 acordes (I–IV); maj7 en el IV, 7sus4 en el V, bVII prestado              | Confirmado (Melodigging, Outwood, Musokit, Hooktheory) |
| Melodía          | Cantable, grados conjuntos con saltos de 3ª y 4ª; ≈1 nota por tiempo                                                                           | Confirmado                                             |
| Notas del acorde | 75–90 %, las más altas de la lista                                                                                                             | Confirmado (Hooktheory, Jamerson)                      |
| Colocación       | Notas del acorde en el tiempo 1 y en tiempos fuertes; de paso y cromáticas en «y» y contratiempos, sobre todo en el «y» del 4 antes del cambio | Confirmado (StudyBass, Zarbo 2014)                     |
| Forma            | Pregunta (voz) y respuesta (riff corto sincopado de vientos o coros); repetir la línea clave                                                   | Confirmado (Wikipedia, Melodigging, Outwood)           |
| Adornos          | Melismas al final de frase; anticipación de la nota objetivo un tiempo antes                                                                   | Confirmado (Melodigging, Outwood, Zarbo)               |
| Rango            | 12–15 semitonos (G3–A4 en «My Girl»)                                                                                                           | Sin contrastar (1 tema), coherente con R&B             |
| Registro         | Melodía G3–C5; vientos C4–C6                                                                                                                   | Propuesta                                              |

Temas comprobados: «My Girl» (Temptations; C mayor 105 BPM, verso I–IV, estribillo I–ii7–IV–V, 89 % notas del acorde), «Heat Wave» (ostinato en pentatónica mayor), «My Guy» (vi–ii–V–I), «Reach Out» (fundamental-5ª-octava con anticipación).

**Fuentes:** [Zarbo 2014, tesis sobre James Jamerson](https://www.olliedudekplaysbass.com/uploads/6/6/9/5/6695290/zarbo-thesis-2014_james_jamerson.pdf) (académica) · [StudyBass: mapa de calor de Jamerson](https://www.studybass.com/lessons/harmony/heat-map-james-jamerson/) (análisis) · [Hooktheory: My Girl](https://www.hooktheory.com/theorytab/view/the-temptations/my-girl) (análisis de tema) · [Wikipedia: Soul music](https://en.wikipedia.org/wiki/Soul_music) (enciclopédica) · [Outwood: rasgos del soul](https://sites.google.com/adwick.outwood.com/musicoaa/genres/soul/soul-musical-features) (educativa) · [Melodigging: classic soul](https://www.melodigging.com/genre/classic-soul) (guía) · [Musokit](https://musokit.com/rnb-chord-progressions) (guía)

## Blues

El blues es el único estilo con forma fija y armonía «imposible» en términos clásicos. Todos los acordes son dominantes, no hay una sola tonalidad y la 3ª mayor y la menor se mezclan, incluso a la vez. Para 8 compases, la melodía típica es un riff de 2 compases que se repite sobre los cambios ajustando una nota a cada acorde, en forma AAB y con shuffle fijo. Las blue notes (b3, b5, b7) en la voz real están entre medias de las notas del piano: la b3 mide unos 316 cents (Cutting 2019). En MIDI se imitan con una nota de adorno de un semitono.

| Regla                        | Valor para P.Midi                                                                                                                                                                   | Estado                                                   |
|------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|----------------------------------------------------------|
| Tempo                        | 55–160 BPM: lento 55–75 (12/8), shuffle medio 100–130 (el más común)                                                                                                                | Confirmado (Audiotool, Guitar Player)                    |
| Swing                        | Shuffle de tresillo fijo, 67 %, sin variar entre compases                                                                                                                           | Confirmado                                               |
| Escalas                      | Escala de blues (1 b3 4 b5 5 b7) y pentatónica menor (peso alto), pentatónica mayor, mixolidia; 3ª natural después de la b3 sobre I y V                                             | Confirmado (JazzStandards, Guitar Player, OMT)           |
| Armonía interna (8 compases) | I–I–IV–IV / I–V–I IV–I V («Worried Life Blues», la más común); I–V–IV–IV / I–V IV–I–V; I–I7–IV–iv / I VI7–ii V–I IV–I V («Trouble in Mind»); todos los acordes como 7ª de dominante | Formas: 1 fuente (Wikipedia); dominantes confirmados     |
| Blues menor                  | im7 e ivm7, V dominante; giro final bVI7–V7–im7–V7                                                                                                                                  | Confirmado (OMT, JazzStandards, Guitar Player)           |
| Motivo                       | Riff de 2 compases repetido sobre los cambios, cambiando una nota para encajar con el acorde; forma AAB (frase, repetición variada, respuesta)                                      | Confirmado (JazzStandards, Audiotool, Outwood)           |
| Blue notes                   | b3→3 como adorno de semitono; b5 de paso hacia la 4ª o la 5ª; b7 sobre I; acentuar la b7 justo antes de pasar al IV                                                                 | Confirmado en lo teórico; el adorno en MIDI es propuesta |
| Densidad                     | Pocas notas y hueco para la respuesta; «menos notas con más sentimiento»                                                                                                            | Confirmado (Audiotool, Guitar Player)                    |
| Final                        | Giro de vuelta en los 2 últimos compases (I–V o línea cromática hacia el V)                                                                                                         | Confirmado                                               |
| Registro                     | Melodía C4–C6 (registro de guitarra y voz)                                                                                                                                          | Propuesta                                                |

Temas comprobados: «Worried Life Blues» (Big Maceo), «Key to the Highway» (V en el compás 2), «Trouble in Mind», «The Thrill Is Gone» (giro menor bVI7–V7), riff blues de «One O'Clock Jump» (Basie).

**Fuentes:** [Open Music Theory: Blues harmony](https://viva.pressbooks.pub/openmusictheory/chapter/blues-harmony/) (académica, libro de texto) · [JazzStandards.com: blues](https://jazzstandards.com/theory/blues.htm) (referencia) · [Wikipedia: Eight-bar blues](https://en.wikipedia.org/wiki/Eight-bar_blues) (enciclopédica) · [Wikipedia: Blue note](https://en.wikipedia.org/wiki/Blue_note) (enciclopédica, cita a Cutting 2019 y van der Merwe) · [Guitar Player: how to play the blues](https://guitarplayer.com/lessons/how-to-play-the-blues-chords-patterns-and-fills-for-major-and-minor-blues) (revista especializada) · [Audiotool: blues](https://www.audiotool.com/genres/lexicon/blues) (guía) · [Ask.Audio: the blues](https://ask.audio/articles/music-theory-the-blues-an-introduction-part-1) (guía)

## Perfiles de productor

El filtro de productor es independiente de los estilos: se puede usar solo o combinado con cualquier estilo. P.Midi saca de cada productor reglas de estructura (escalas, intervalos, longitud de motivo, ritmo, registro, espacio) y genera melodías nuevas con ellas; nunca copia melodías suyas. Con productor y estilo a la vez, del estilo se toman escala, armonía interna y swing, y del productor el motivo, el carácter y el registro (*propuesta*).

### Metro Boomin

La melodía de Metro es todavía más simple que la media del trap. Los cuatro temas suyos medidos en Hooktheory dan complejidad melódica entre 0 y 29 sobre 100, 100 % de notas dentro de la escala, rango de una octava o menos, movimiento por grados conjuntos y un ritmo lento (de negra a blanca por nota). Lo que da carácter es el color de la escala, el registro y el espacio: menor natural pura, un toque frigio o armónico, campanas agudas y silencios usados como tensión. Él mismo lo resume como «melódico y que pega fuerte». Lo de «cinematográfico» que tanto se repite sale de las capas (pads, cuerdas, coros) que se suman alrededor de un motivo mínimo, no de melodías complejas.

| Regla               | Valor para P.Midi                                                                                                                                                               | Estado                                                                                       |
|---------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|----------------------------------------------------------------------------------------------|
| Escalas             | Menor natural (peso alto: progresiones con todos los acordes menores, i–iv–v); frigia (bII) y V mayor de la menor armónica como color                                           | Confirmado (4 temas: Mask Off, Low Life, Bad and Boujee, Creepin')                           |
| Armonía interna     | Bucle de 2–3 acordes: i–iv–v, i(add9)–bII7, i–v–VI–VII; oscilación desigual de 2 acordes                                                                                        | Confirmado (Hooktheory, Adams 2020)                                                          |
| Motivo              | 2–4 notas en bucle de 1–2 compases; en «Jumpman», dos notas de piano                                                                                                            | Confirmado (Hooktheory, Melodics, Fader)                                                     |
| Ritmo de la melodía | Lento: 0,8–1,6 tiempos por nota (negras, blancas, alguna corchea)                                                                                                               | Confirmado (3 temas)                                                                         |
| Movimiento y rango  | Grados conjuntos; rango de 7–12 semitonos; arpegios menores en tresillo como variante                                                                                           | Confirmado (4 temas + HotNewHipHop)                                                          |
| Notas del acorde    | Muy alta: 67–90 %                                                                                                                                                               | Confirmado (3 temas)                                                                         |
| Espacio             | Silencio y espacio negativo como herramienta de tensión; huecos entre compases                                                                                                  | Confirmado (RouteNote, Melodics, Image-Line)                                                 |
| Capas               | 2–3 partes melódicas en registros separados que se suman (campana aguda + piano medio + pad o cuerdas); a veces escalas distintas por capa (melodía en menor sobre bajo frigio) | Confirmado (análisis de Bad and Boujee, Sound on Sound, RouteNote)                           |
| Registro            | Campanas C6–C7 (en Bad and Boujee C#5–A#5 real); piano y flauta C4–C5                                                                                                           | Confirmado en lo general; rangos exactos de FL como propuesta                                |
| Carácter            | Opción «cinematográfica»: frase de cuerdas o metales más larga sobre el motivo, con saltos de 5ª y octava                                                                       | Concepto confirmado (Sound on Sound, Melodics, Rolling Stone); forma concreta como propuesta |
| Swing               | 0–10 % para dar bote (influencia de Timbaland)                                                                                                                                  | Sin contrastar (RouteNote)                                                                   |

Temas comprobados: «Mask Off» (D menor, 150 BPM, i–iv–v, flauta A3–A4, 90 % notas del acorde), «Bad and Boujee» (D# menor, 127 BPM, i(add9)–bII7, campana C#5–A#5, 1,6 tiempos por nota), «Creepin'» (C# menor, 98 BPM, i–v6–VI–VII–V6), «Low Life» (C menor, 144 BPM, i–iv–v, complejidad melódica 0), «Jumpman» (piano de dos notas).

**Fuentes:** [Sound on Sound: Inside Track Heroes & Villains](https://www.soundonsound.com/techniques/inside-track-metro-boomin-heroes-villains) (estudio, equipo de Metro) · [Red Bull Music Academy: Metro Boomin, Sonny Digital y Zaytoven](https://www.redbullmusicacademy.com/lectures/metro-boomin-sonny-digital-zaytoven/) (productor) · [The Fader: Beat Construction 2013](https://www.thefader.com/2013/08/14/beat-construction-metro-boomin) (productor) · [The Fader: portada 2016](https://www.thefader.com/2016/04/12/metro-boomin-cover-story-interview) (productor) · [Highsnobiety](https://www.highsnobiety.com/p/metro-boomin-interview/) (productor) · Hooktheory: [Mask Off](https://www.hooktheory.com/theorytab/view/future/mask-off), [Bad and Boujee](https://www.hooktheory.com/theorytab/view/migos-ft-lil-uzi-vert/bad-and-boujee), [Creepin'](https://www.hooktheory.com/theorytab/view/metro-boomin-with-the-weeknd-and-21-savage/creepin), [Low Life](https://www.hooktheory.com/theorytab/view/future-and-the-weeknd/low-life) (análisis de temas) · [Weekly Billboard Theory: Bad and Boujee](https://medium.com/that-good-you-need/weekly-billboard-theory-bad-and-boujee-a6b3723efe8b) (análisis de tema) · [Adams 2020](https://www.mtosmt.org/ojs/index.php/mto/article/view/506/65) (académica) · [Melodics: deep dive](https://melodics.com/blog/metro-boomin-producer-deep-dive) (análisis) · [RouteNote: producer profile](https://create.routenote.com/blog/producer-profile-metro-boomin/) (análisis) · [Rolling Stone: reseña Heroes & Villains](https://www.rollingstone.com/music/music-features/metro-boomin-trap-symphony-1234643162) (crítica) · [Image-Line](https://image-line.com/artists/metro-boomin/) (perfil) · [HotNewHipHop: The Art of the Dark Banger](https://hotnewhiphop.com/126785-the-art-of-the-dark-banger-news) (análisis) · [Wikipedia](https://en.wikipedia.org/wiki/Metro_Boomin) (enciclopédica)

### Southside

Southside, cofundador de 808 Mafia, sale en las fuentes como más agresivo, crudo y «amenazante» que Metro. Su sello son loops melódicos oscuros y minimalistas (un patrón de 3 notas en «Danny Glover»), pianos o sonidos «raros» troceados y una orquestación por capas de metales, cuerdas y maderas. Él lo resume como «hago películas con beats», y TM88 añade que las bandas sonoras de terror inspiran su sonido. Aviso honesto: hay muy poco escrito sobre cómo construye la melodía y solo un tema suyo está medido («Nightcrawler»). El análisis de tus canciones será la fuente principal para este perfil.

| Regla                   | Valor para P.Midi                                                                                              | Estado                                                                                  |
|-------------------------|----------------------------------------------------------------------------------------------------------------|-----------------------------------------------------------------------------------------|
| Escalas                 | Menor natural (peso alto); frigia como color fuerte (b2 marcado)                                               | Menor confirmado (5 fuentes); frigio sin contrastar (1 tema: Nightcrawler en D# frigio) |
| Armonía interna         | 1–2 acordes, muy estática; la tensión sale de la melodía y de acordes ambiguos (sus2, \#5)                     | Sin contrastar (Nightcrawler, Cymatics)                                                 |
| Motivo                  | Loop mínimo de 3–4 notas, repetitivo, de 1–2 compases; sonido «extraño» como gancho                            | Confirmado (Cymatics, Complex, Wikipedia)                                               |
| Variante piano troceado | Piano rápido cortado en fragmentos y recolocado («Commas»)                                                     | Sin contrastar (1 tema)                                                                 |
| Movimiento y rango      | Grados conjuntos; rango de una octava                                                                          | Sin contrastar (1 tema)                                                                 |
| Notas del acorde        | ~60 %; más tensión entre melodía y acorde que en Metro                                                         | Sin contrastar (Nightcrawler: tensión 91/100)                                           |
| Carácter                | Dos variantes: campana o lead «siniestro» acentuado y staccato, y piano melancólico con notas más largas       | Confirmado (Wikipedia, Apple Music, Coda)                                               |
| Capas                   | Orquestación en capas: metales, cuerdas, maderas y teclas sobre el motivo                                      | Confirmado (Wikipedia, Coda, Splice)                                                    |
| Variedad                | Alta: «una noche algo malvado y oscuro, la siguiente una guitarra acústica»; «nunca hago lo mismo»             | Confirmado (Complex, Vingt Sept)                                                        |
| Ritmo                   | El ritmo de la melodía acompaña al flow: notas cortas en semicorcheas y algún tresillo; en drill, patrón 3+3+2 | Propuesta (apoyada en «el hi-hat al ritmo al que rapea» y en *Swervo*)                  |
| Registro                | Campanas C6–C7; piano C4–C6                                                                                    | Propuesta                                                                               |
| Velocity                | Alta y acentuada en campanas (95–120); piano más suave (70–100)                                                | Propuesta                                                                               |

Temas comprobados: «Nightcrawler» (Travis Scott; D# frigio, 120 BPM, i–III6sus2–vii(#5), melodía D#3–D#4, 63 % notas del acorde), «Commas» (Future; B menor, 139 BPM, piano troceado), «Danny Glover» (Young Thug; patrón de 3 notas, con TM88).

**Fuentes:** [Complex: «I Make Movies With Beats»](https://www.complex.com/music/a/shawn-setaro/southside-808-mafia-interview) (productor) · [Complex: TM88 y Southside](https://www.complex.com/music/a/david-drake/meet-tm88-and-southside-of-808-mafia) (productores) · [Lyrical Lemonade](https://blog.lyricallemonade.com/p/southside-interview-putting-the-craft-first-watching-success-come-after/) (productor) · [HotNewHipHop: Behind the Beat](https://www.hotnewhiphop.com/37287-behind-the-beat-southside-news) (productor) · [Vingt Sept](https://www.vingtseptmagazine.com/post/in-isolation-with-southside) (productor) · [Splice](https://splice.com/blog/?p=36452) (productor) · [Hooktheory: Nightcrawler](https://www.hooktheory.com/theorytab/view/travis-scott/nightcrawler) (análisis de tema) · [sfrbeats: Commas](https://sfrbeats.com/tools/bpm/future/commas) (datos de tema) · [Wikipedia](https://en.wikipedia.org/wiki/Southside_(music_producer)) (enciclopédica) · [Coda Music](https://codamusic.me/articles/southside-808-mafia-atlanta-producer) (análisis) · [Image-Line](https://image-line.com/artists/southside) (perfil) · [Cymatics: estilo 808 Mafia](https://cymatics.fm/blogs/production/808-mafia-style-sample-packs) (guía) · [Apple Music](https://toolbox.marketingtools.apple.com/en-us/apple-music/us/artist/292461) (reseña)

## Reglas para P.Midi: trap, Metro Boomin y Southside

Salen del análisis de **108 temas de P.P.**: 90 s de cada tema con voz y los 13 instrumentales enteros, separados con Demucs y transcritos con Basic Pitch. Cada tema pesa lo mismo y las cifras son medianas entre temas. Todo lo que aquí es regla para el generador es *propuesta* hasta que lo revises. La columna Estado compara con lo que decía la investigación: comprobado, contradicho, parcial o nuevo (no lo decía ninguna fuente).

**Dos capas de melodía.** El **esqueleto** es la melodía en sí: la misma nota repetida a 1–2 semicorcheas cuenta como una sola. Las **ráfagas** son esas repeticiones rápidas, muy del trap, que P.Midi añade después como adorno. La altura de las notas sale de los tramos sin voz; el ritmo, de todas las notas, comprobado contra los instrumentales (correlación 0,97).

### Base común del trap

| Parámetro               | Regla para P.Midi                                                                                                                  | Dato medido                                      | Estado                                                                                     |
|-------------------------|------------------------------------------------------------------------------------------------------------------------------------|--------------------------------------------------|--------------------------------------------------------------------------------------------|
| Modo                    | Menor por defecto                                                                                                                  | 85 % de los temas en menor                       | comprobado                                                                                 |
| Tempo                   | 130–155 BPM por defecto                                                                                                            | mediana 146 (mitad central 130–154)              | comprobado                                                                                 |
| Peso de grados          | 1: 24 · 5: 22 · ♭3: 16 · 4: 13 · ♭6: 10 · 2: 10 · ♭7: 3 · ♭2 y 7: menos de 1 (solo color)                                          | % del tiempo que suena cada grado                | comprobado el menor natural; el frigio y el armónico son color raro: parcial               |
| Notas en pulso          | 1, 5 y ♭3 = 63 % de las notas que caen en pulso                                                                                    | —                                                | nuevo                                                                                      |
| Fin de frase            | 1 (23 %), 5 (21 %), ♭3 (17 %), 4 (15 %)                                                                                            | —                                                | nuevo                                                                                      |
| Notas del acorde        | ~68 %, igual en pulso que fuera                                                                                                    | mitad central 58–78 %                            | comprobado (50–75 %)                                                                       |
| Intervalos              | repetir 17 % · 1–2 semitonos 22 % · 3–4 semitonos 23 % · 5 y 7 semitonos 24 % · octava 3–4 % · resto saltos; sube y baja por igual | esqueleto                                        | contradicho: no va «por grados conjuntos»; terceras y cuartas pesan tanto como los pasos   |
| Ataque por posición     | tiempos 48–53 % · corchea débil 39–42 % · semicorcheas 29–39 %; la última semicorchea de cada tiempo es la menos usada             | instrumentales: tiempo 1 = 68 %, tiempo 3 = 63 % | nuevo                                                                                      |
| Densidad                | 4–6 notas de esqueleto por compás (5 por defecto)                                                                                  | mediana 5,0                                      | comprobado (0,8–1,6 tiempos por nota)                                                      |
| Distancia entre ataques | 1 semicorchea 27 % · 2: 22 % · 3: 19 % · 4: 15 % · 6 o más: 8 % · otras (tresillo, 5, 7): 9 %                                      | —                                                | nuevo                                                                                      |
| Ráfagas                 | 15–20 % de las notas llevan ráfaga: 71 % de 2 notas, 18 % de 3, el resto 4 o más; 57 % a semicorchea, el resto a corchea           | —                                                | nuevo                                                                                      |
| Frases                  | 10–15 notas seguidas y pausa de más de un tiempo                                                                                   | —                                                | parcial                                                                                    |
| Bucle melódico          | motivo de 2 compases (35 %) o de 4 (38 %); de 8 un 15 %. En 8 compases: motivo de 2 o 4 repetido con variación                     | —                                                | comprobado                                                                                 |
| Registro                | centro en Sol♯4–La4; mitad central Fa4–Re5                                                                                         | rango total 17 semitonos                         | parcial: más amplio que «una octava» por los saltos de octava; el motivo cabe en ~1 octava |
| Tresillos               | 5–9 % de los ataques                                                                                                               | 9 % medido; falsos positivos hasta 3 %           | nuevo                                                                                      |
| Swing y humanize        | casi recto: swing 0 y humanize ±10–15 ms por defecto                                                                               | contratiempo +1 % del pulso; desvío típico 12 ms | nuevo                                                                                      |
| Armonía implícita       | i fijo, i–iv, i–♭VI, i–♭VI–♭VII; bucle de 1 o 4 compases                                                                           | i en 84 % de los temas, iv 64 %, ♭VI 59 %        | comprobado                                                                                 |

El acorde **I mayor** sale en la mitad de los temas, pero se descarta: la melodía casi nunca toca la 3.ª mayor (0,5 %) y el 5.º armónico del 808 suena justo como esa 3.ª. Se lee como i.

### Filtro de productor

Metro y Southside se distinguen en pocas cosas, y ninguna es firme: salen con p \< 0,05 una a una, pero con 20 pruebas a la vez ninguna aguanta la corrección de Benjamini-Hochberg (q ≈ 0,14). Southside tiene solo 17 temas. Por eso son tendencias para el filtro, no reglas duras.

| Rasgo                      | Metro (53 temas) | Southside (17) | Prueba           |
|----------------------------|------------------|----------------|------------------|
| Terceras entre notas       | 26 %             | 12 %           | p 0,008 · q 0,14 |
| Grado ♭3 en la melodía     | 16 %             | 0 % (mediana)  | p 0,014 · q 0,14 |
| Medio tono                 | 6 %              | 11 %           | p 0,04 · q 0,27  |
| Notas por compás (sin voz) | 2,9              | 2,2            | p 0,09           |
| Tempo                      | 146 (125–156)    | 150 (146–154)  | p 0,11           |

**Metro Boomin** (*propuesta*): grados 1: 24 · 5: 21 · ♭3: 18 · 4: 13 · 2: 10 · ♭6: 9. Terceras en un 26 % de los intervalos. Ritmo más cuadrado: tiempos con 51–58 % de ataque; los patrones más comunes son blanca-blanca y negra en cada tiempo. Ráfagas en un 20 % de las notas. Tempo 125–156.

**Southside** (*propuesta*): grados 1: 28 · 5: 28 · ♭6: 15 · ♭3: 11 · 2: 7 · 4: 6. Más medio tono (el ♭6 que cae al 5) y menos terceras: sonido más oscuro y quieto. Ritmo menos cuadrado: tiempos con 40–49 %; patrón de dos notas en el tiempo 2 y su semicorchea final. ♭II en la armonía en un 24 % de los temas (color frigio). Tempo 146–154, rango algo más amplio (22 semitonos) y registro un poco más alto.

**Metro + Southside**: queda entre los dos, con más peso del grado 4 (17 %).

**Al combinar estilo y productor** (*propuesta*): el productor fija los pesos de grados, intervalos y ráfagas; el estilo fija tempo, ritmo base y densidad.

### Límites

- Estos datos valen para trap. Drill, boom bap, jazz rap, R&B, neo soul, soul y blues siguen con las reglas de la investigación.

- Transcripción en pistas de prueba: acierto de nota exacta 0,63 en general y 0,82 sin voz. El método prefiere intervalos pequeños, así que los saltos pueden estar algo por debajo de lo real.

- BPM: 12 de 12 iguales a los publicados. Tónica: 10 de 12 coherentes con la mejor fuente; fallan Low Life (sale el relativo mayor) y Bad Guy (fuentes en desacuerdo).

- Las ráfagas podrían incluir algún eco de delay: su intensidad no permite separarlos.

- Contraste con el separador más preciso (htdemucs_ft) en 8 temas: las estadísticas de intervalos cambian 2 puntos como mucho y coincide el 76 % de las notas (80 % sin voz). Tonalidad igual en 7 de 8; Jumpman cambia (ya era dudoso en las fuentes). Conclusión: el separador rápido basta para estas reglas.

## Comparativa y reglas para no repetir

Los ocho estilos se separan sobre todo por swing, tipo de acorde y rol del bajo; el tempo los agrupa en dos familias (lentos 60–100 y rápidos a medio tiempo 130–150).

| Estilo       | Tempo (BPM) | Swing             | Escala principal       | Acorde típico       | Bajo                    |
|--------------|-------------|-------------------|------------------------|---------------------|-------------------------|
| Trap         | 130–160     | 0–15 % (hats)     | Menor natural          | Tríada              | 808 con glide           |
| Drill        | 138–150     | Recto, 3+3+2      | Menor armónica         | Tríada o nada       | 808 sincopado con glide |
| Boom bap     | 85–95       | 54–62 %           | Menor / dórica         | m7, m9              | Eléctrico corto         |
| Jazz rap     | 80–100      | 56–64 %           | Dórica                 | m9, maj7, 13        | Walking                 |
| R&B          | 60–100      | 0–15 %            | Menor / dórica / mayor | m9, maj9            | 808 o eléctrico         |
| Neo soul     | 65–100      | 58–62 % + desfase | Dórica                 | m11, maj9, 13sus    | Eléctrico sincopado     |
| Soul clásico | 60–125      | Recto o 12/8      | Mayor                  | Tríada, maj7, 7sus4 | Eléctrico melódico      |
| Blues        | 55–160      | Shuffle 67 %      | Escala de blues        | 7ª de dominante     | Boogie o walking        |

**Tempo leído de FL.** Si el tempo del proyecto cae fuera del rango del estilo, el plugin prueba la mitad o el doble (70 BPM en trap se trata como 140); si sigue fuera, genera igual y muestra un aviso discreto.

**Generar desde cero.** Nada sale de una biblioteca de loops. Cada generación sortea, dentro del perfil y con sus pesos: escala, progresión (o una nueva construida con las reglas del estilo), inversiones y extensiones, ritmo de la melodía, motivo melódico (con una cadena de Markov de intervalos propia de cada estilo) y cantidad exacta de swing y humanización.

**No repetir combinaciones.** Cada resultado se resume en una huella: estilo + tonalidad + progresión + ritmo + secuencia de intervalos de la melodía. Las huellas se guardan en un historial en disco que sobrevive al cerrar FL. Si una nueva generación coincide con una guardada, o se parece demasiado (por ejemplo, más del 80 % de intervalos y ritmo iguales), se descarta y se vuelve a sortear. El historial se puede borrar desde el plugin.

**Cuánta variedad hay.** Solo con 4–6 progresiones base, 12 tonalidades, 3–4 escalas, variantes de extensión e inversión y miles de motivos posibles por estilo, el espacio supera los millones de combinaciones, así que el filtro de parecido casi nunca tendrá que descartar.

## Plan de trabajo acordado (1 dic. 2026)

Objetivo: el mejor resultado posible, con información contrastada y de calidad, no una recopilación de datos. Cada paso se revisa con P.P. antes de pasar al siguiente.

1.  **Investigación web de estilos y productores.** 10–12 fuentes leídas completas por estilo (8 estilos) y 12–15 por productor (2): unas 105–125 en total, más si un estilo está poco documentado. Revisión en dos tandas: primero estilos, luego productores.

2.  **Inventario de canciones.** Carpeta de Google Drive *Claude › Referencias musicales*. Productor de cada tema comprobado en Genius (si no se puede leer, en otra fuente de créditos, indicándola). Tres grupos: Metro Boomin, Southside, otro productor (referencia de trap). Las coproducciones cuentan para los dos productores. Se revisa la tabla antes de seguir.

3.  **Análisis de canciones** con el método de la sección siguiente, en la nube de Claude (todas las herramientas disponibles tras permitir Hugging Face y dl.fbaipublicfiles.com).

4.  **Perfil final** de cada productor y del trap: cruce de investigación y análisis, convertido en reglas para P.Midi.

**Tipos de fuente, por orden de peso:** académicas y de musicología; entrevistas a los productores; análisis de temas reales; guías técnicas de producción (solo apoyo); enciclopédicas (solo contexto).

**Reglas de contraste:** un dato es *confirmado* si lo recogen al menos dos fuentes independientes, idealmente de los tres primeros tipos; si las fuentes no coinciden se da el rango y quién dice qué; con una sola fuente queda *sin contrastar*; las reglas se comprueban con temas concretos siempre que se pueda. Cada perfil lleva su tabla de fuentes con el tipo de cada una.

## Inventario de canciones de referencia (actualizado el 1 dic. 2026)

Hay 110 canciones en Drive › Claude › REFERENCIAS MUSICALES P.MIDI, repartidas en 8 discos. Metro Boomin cuenta para 74 temas (73 bases distintas, porque el remix de «Mask Off» usa la misma) y Southside para 37; 20 de ellos los coproducen los dos y cuentan para ambos. Otros 18 son de otros productores y sirven de referencia de trap, y 1 queda por confirmar.

| Grupo                                             | Temas |
|---------------------------------------------------|-------|
| Solo Metro Boomin (con o sin otros coproductores) | 54    |
| Metro Boomin + Southside (cuentan para los dos)   | 20    |
| Solo Southside (con o sin otros coproductores)    | 17    |
| Otro productor, referencia de trap                | 18    |
| Por confirmar                                     | 1     |

**Fuente de los créditos:** Genius bloquea el acceso desde la nube de Claude, así que se usaron los artículos de Wikipedia de cada disco: [DS2](https://en.wikipedia.org/wiki/DS2_(album)) (créditos del libreto del disco y de Tidal), [FUTURE](https://en.wikipedia.org/wiki/Future_(Future_album)) (créditos de The Fader y Tidal), [EVOL](https://en.wikipedia.org/wiki/Evol_(Future_album)), [What a Time to Be Alive](https://en.wikipedia.org/wiki/What_a_Time_to_Be_Alive), [Not All Heroes Wear Capes](https://en.wikipedia.org/wiki/Not_All_Heroes_Wear_Capes), [Savage Mode](https://en.wikipedia.org/wiki/Savage_Mode), [We Don't Trust You](https://en.wikipedia.org/wiki/We_Don%27t_Trust_You) y [Without Warning](https://en.wikipedia.org/wiki/Without_Warning_(album)) (créditos de Tidal).

**Notas:** «Like I Never Left» (DS2 Deluxe) no tiene productor en la fuente y pesa 25 MB, unas 7 veces más que el resto, así que queda fuera hasta confirmarlo. «30 for 30 Freestyle» es de 40, el productor de Drake, con un estilo más ambiental que trap; cuenta como referencia de trap con menos peso.

| Grupo                 | Tema                                    | Disco                     | Productores                                                    |
|-----------------------|-----------------------------------------|---------------------------|----------------------------------------------------------------|
| Metro Boomin          | Blood On the Money                      | DS2 Deluxe                | Metro Boomin; Zaytoven; Cassius Jay                            |
| Metro Boomin          | Freak Hoe                               | DS2 Deluxe                | Metro Boomin                                                   |
| Metro Boomin          | I Serve the Base                        | DS2 Deluxe                | Metro Boomin                                                   |
| Metro Boomin          | Thought It Was a Drought                | DS2 Deluxe                | Metro Boomin; Allen Ritter                                     |
| Metro Boomin          | Where Ya At                             | DS2 Deluxe                | Metro Boomin                                                   |
| Metro Boomin          | Low Life                                | EVOL                      | Metro Boomin; Ben Billions; DaHeala; The Weeknd                |
| Metro Boomin          | Mask Off                                | FUTURE                    | Metro Boomin                                                   |
| Metro Boomin          | Mask Off (remix con Kendrick Lamar)     | FUTURE                    | Metro Boomin (misma base que Mask Off)                         |
| Metro Boomin          | Scrape                                  | FUTURE                    | Metro Boomin                                                   |
| Metro Boomin          | 10 Freaky Girls (instrumental)          | Not All Heroes Wear Capes | Metro Boomin                                                   |
| Metro Boomin          | 10AM / Save The World (instrumental)    | Not All Heroes Wear Capes | Metro Boomin; Dre Moon; Prince 85                              |
| Metro Boomin          | Borrowed Love (instrumental)            | Not All Heroes Wear Capes | Metro Boomin                                                   |
| Metro Boomin          | Don't Come Out The House (instrumental) | Not All Heroes Wear Capes | Metro Boomin; Tay Keith                                        |
| Metro Boomin          | Dreamcatcher (instrumental)             | Not All Heroes Wear Capes | Metro Boomin; Allen Ritter                                     |
| Metro Boomin          | No Complaints (instrumental)            | Not All Heroes Wear Capes | Metro Boomin                                                   |
| Metro Boomin          | No More (instrumental)                  | Not All Heroes Wear Capes | Metro Boomin                                                   |
| Metro Boomin          | Only 1 (Interlude) (instrumental)       | Not All Heroes Wear Capes | Metro Boomin                                                   |
| Metro Boomin          | Only You (instrumental)                 | Not All Heroes Wear Capes | Metro Boomin; Allen Ritter                                     |
| Metro Boomin          | Overdue (instrumental)                  | Not All Heroes Wear Capes | Metro Boomin; Milan Beker (adicional)                          |
| Metro Boomin          | Space Cadet (instrumental)              | Not All Heroes Wear Capes | Metro Boomin; Wheezy; Allen Ritter (adicional)                 |
| Metro Boomin          | Bad Guy                                 | Savage Mode               | Metro Boomin; Sonny Digital                                    |
| Metro Boomin          | Feel It                                 | Savage Mode               | Metro Boomin; Zaytoven                                         |
| Metro Boomin          | Mad High                                | Savage Mode               | Metro Boomin                                                   |
| Metro Boomin          | No Advance                              | Savage Mode               | Metro Boomin                                                   |
| Metro Boomin          | Real Nigga                              | Savage Mode               | Metro Boomin                                                   |
| Metro Boomin          | Savage Mode                             | Savage Mode               | Metro Boomin                                                   |
| Metro Boomin          | X                                       | Savage Mode               | Metro Boomin; 21 Savage                                        |
| Metro Boomin          | Ain't No Love                           | We Don't Trust You        | Metro Boomin; Zaytoven; Lil 88; Outta Town                     |
| Metro Boomin          | Cinderella                              | We Don't Trust You        | Metro Boomin; Allen Ritter; Dre Moon                           |
| Metro Boomin          | Claustrophobic                          | We Don't Trust You        | Metro Boomin; Will-a-Fool                                      |
| Metro Boomin          | Everyday Hustle                         | We Don't Trust You        | Metro Boomin                                                   |
| Metro Boomin          | Fried (She a Vibe)                      | We Don't Trust You        | Metro Boomin; Doughboy                                         |
| Metro Boomin          | Like That                               | We Don't Trust You        | Metro Boomin                                                   |
| Metro Boomin          | Runnin Outta Time                       | We Don't Trust You        | Metro Boomin; Zaytoven; Chris Xz (adicional)                   |
| Metro Boomin          | Seen It All                             | We Don't Trust You        | Metro Boomin; Allen Ritter; Peter Lee Johnson                  |
| Metro Boomin          | Slimed In                               | We Don't Trust You        | Metro Boomin; Prince85                                         |
| Metro Boomin          | Type Shit                               | We Don't Trust You        | Metro Boomin; D. Rich (adicional)                              |
| Metro Boomin          | WTFYM                                   | We Don't Trust You        | Metro Boomin                                                   |
| Metro Boomin          | We Don't Trust You                      | We Don't Trust You        | Metro Boomin; Prince85; D. Rich y Chris Xz (adicionales)       |
| Metro Boomin          | Where My Twin @                         | We Don't Trust You        | Metro Boomin; G Koop                                           |
| Metro Boomin          | Young Metro                             | We Don't Trust You        | Metro Boomin; Mike Dean; David x Eli                           |
| Metro Boomin          | Big Rings                               | What a Time to Be Alive   | Metro Boomin                                                   |
| Metro Boomin          | Diamonds Dancing                        | What a Time to Be Alive   | Metro Boomin; Allen Ritter; Frank Dukes                        |
| Metro Boomin          | Jumpman                                 | What a Time to Be Alive   | Metro Boomin                                                   |
| Metro Boomin          | Scholarships                            | What a Time to Be Alive   | Metro Boomin                                                   |
| Metro Boomin          | Darth Vader                             | Without Warning           | Metro Boomin                                                   |
| Metro Boomin          | Disrespectful                           | Without Warning           | Metro Boomin                                                   |
| Metro Boomin          | Ghostface Killers                       | Without Warning           | Metro Boomin                                                   |
| Metro Boomin          | Mad Stalkers                            | Without Warning           | Metro Boomin; Dre Moon                                         |
| Metro Boomin          | My Choppa Hate Niggas                   | Without Warning           | Metro Boomin; Cubeatz                                          |
| Metro Boomin          | Nightmare                               | Without Warning           | Metro Boomin                                                   |
| Metro Boomin          | Rap Saved Me                            | Without Warning           | Metro Boomin                                                   |
| Metro Boomin          | Ric Flair Drip                          | Without Warning           | Metro Boomin; Bijan Amir                                       |
| Metro Boomin          | Still Serving                           | Without Warning           | Metro Boomin; Cubeatz                                          |
| Metro + Southside     | Blow a Bag                              | DS2 Deluxe                | Metro Boomin; Sonny Digital; Southside                         |
| Metro + Southside     | Groupies                                | DS2 Deluxe                | Metro Boomin; Sonny Digital; Southside                         |
| Metro + Southside     | Lil One                                 | DS2 Deluxe                | Metro Boomin; Southside                                        |
| Metro + Southside     | Rich \$ex                               | DS2 Deluxe                | Metro Boomin; Southside; Frank Dukes                           |
| Metro + Southside     | Rotation                                | DS2 Deluxe                | Metro Boomin; Southside                                        |
| Metro + Southside     | Slave Master                            | DS2 Deluxe                | Metro Boomin; Southside                                        |
| Metro + Southside     | Wicked                                  | EVOL                      | Metro Boomin; Southside                                        |
| Metro + Southside     | Xanny Family                            | EVOL                      | Metro Boomin; Southside                                        |
| Metro + Southside     | Lesbian (instrumental)                  | Not All Heroes Wear Capes | Metro Boomin; Southside                                        |
| Metro + Southside     | Up To Something (instrumental)          | Not All Heroes Wear Capes | Metro Boomin; Allen Ritter; Southside                          |
| Metro + Southside     | No Heart                                | Savage Mode               | Metro Boomin; Southside; Cubeatz                               |
| Metro + Southside     | Ocean Drive                             | Savage Mode               | Metro Boomin; Southside; G Koop                                |
| Metro + Southside     | GTA                                     | We Don't Trust You        | Metro Boomin; Southside; Wheezy                                |
| Metro + Southside     | Ice Attack                              | We Don't Trust You        | Metro Boomin; Southside; Oz                                    |
| Metro + Southside     | Magic Don Juan (Princess Diana)         | We Don't Trust You        | Metro Boomin; Southside; Boi-1da; Honorable C.N.O.T.E.; Deputy |
| Metro + Southside     | Digital Dash                            | What a Time to Be Alive   | Metro Boomin; Southside                                        |
| Metro + Southside     | I'm The Plug                            | What a Time to Be Alive   | Metro Boomin; Southside                                        |
| Metro + Southside     | Jersey                                  | What a Time to Be Alive   | Metro Boomin; Southside                                        |
| Metro + Southside     | Live From The Gutter                    | What a Time to Be Alive   | Metro Boomin; Southside; Boi-1da                               |
| Metro + Southside     | Run Up the Racks                        | Without Warning           | Metro Boomin; Southside                                        |
| Southside             | Fuck Up Some Commas                     | DS2 Deluxe                | Southside; DJ Spinz                                            |
| Southside             | Kno The Meaning                         | DS2 Deluxe                | Southside                                                      |
| Southside             | Stick Talk                              | DS2 Deluxe                | Southside                                                      |
| Southside             | The Percocet & Stripper Joint           | DS2 Deluxe                | Southside; Jake One; G Koop                                    |
| Southside             | Ain't No Time                           | EVOL                      | Southside                                                      |
| Southside             | In Her Mouth                            | EVOL                      | Southside                                                      |
| Southside             | Maybach                                 | EVOL                      | Southside                                                      |
| Southside             | Photo Copied                            | EVOL                      | Southside                                                      |
| Southside             | Program                                 | EVOL                      | Southside                                                      |
| Southside             | Flip                                    | FUTURE                    | Southside; DJ Spinz                                            |
| Southside             | Good Dope                               | FUTURE                    | Southside                                                      |
| Southside             | Massage In My Room                      | FUTURE                    | Southside; DY                                                  |
| Southside             | Outta Time                              | FUTURE                    | Southside; Jake One                                            |
| Southside             | POA                                     | FUTURE                    | Southside                                                      |
| Southside             | Poppin' Tags                            | FUTURE                    | Southside                                                      |
| Southside             | Super Trapper                           | FUTURE                    | Southside; DY                                                  |
| Southside             | Zoom                                    | FUTURE                    | Southside; Fuse; Illmind                                       |
| Otro productor (trap) | Colossal                                | DS2 Deluxe                | Zaytoven                                                       |
| Otro productor (trap) | Real Sisters                            | DS2 Deluxe                | Zaytoven                                                       |
| Otro productor (trap) | Fly Shit Only                           | EVOL                      | DJ Spinz; SK                                                   |
| Otro productor (trap) | Lie to Me                               | EVOL                      | DJ Spinz; SK                                                   |
| Otro productor (trap) | Lil Haiti Baby                          | EVOL                      | Ben Billions; Schife Karbeen                                   |
| Otro productor (trap) | Seven Rings                             | EVOL                      | TM88                                                           |
| Otro productor (trap) | Draco                                   | FUTURE                    | DJ Spinz                                                       |
| Otro productor (trap) | Extra Luv                               | FUTURE                    | Detail; The Olympicks                                          |
| Otro productor (trap) | Feds Did a Sweep                        | FUTURE                    | Zaytoven                                                       |
| Otro productor (trap) | High Demand                             | FUTURE                    | DY; Tre Pounds                                                 |
| Otro productor (trap) | I'm So Groovy                           | FUTURE                    | Tarentino; Tre Pounds                                          |
| Otro productor (trap) | Might as Well                           | FUTURE                    | Tarentino                                                      |
| Otro productor (trap) | Rent Money                              | FUTURE                    | The Beat Bully; Chef Tate; DJ Khaled                           |
| Otro productor (trap) | Used to This                            | FUTURE                    | Zaytoven                                                       |
| Otro productor (trap) | When I Was Broke                        | FUTURE                    | Zaytoven                                                       |
| Otro productor (trap) | 30 for 30 Freestyle                     | What a Time to Be Alive   | 40                                                             |
| Otro productor (trap) | Change Locations                        | What a Time to Be Alive   | Cadastre                                                       |
| Otro productor (trap) | Plastic Bag                             | What a Time to Be Alive   | Neenyo                                                         |
| Por confirmar         | Like I Never Left                       | DS2 Deluxe                | Sin crédito en la fuente                                       |

## Método de análisis de los temas de referencia

El estudio no copia melodías: saca reglas (estructura, intervalos, escalas, motivos, silencios) para que P.Midi genere desde cero. Se hace en tres bloques: fuentes escritas leídas completas, unos 10 temas por productor (y por estilo) y un perfil final que cruza ambos y marca como *propuesta* lo no confirmado.

**Material que pasa P.P.:** el MIDI si existe; si no, la melodía aislada a mano; si no, el tema completo.

| Paso                              | Herramienta                                                          | Qué saca                                                                                         |
|-----------------------------------|----------------------------------------------------------------------|--------------------------------------------------------------------------------------------------|
| 1\. Separar pistas                | BS-RoFormer (principal) y HTDemucs htdemucs_ft / 6 pistas (respaldo) | Melodía separada de batería, bajo y voz                                                          |
| 2\. Audio a MIDI                  | Basic Pitch (Spotify); YourMT3+ como segunda opinión                 | Notas de la melodía en MIDI                                                                      |
| 3\. Acordes                       | BTC o ChordFormer (vocabulario amplio: 7ª, 9ª, inversiones)          | Progresión de acordes                                                                            |
| 4\. Tonalidad, tempo y estructura | Essentia (tonalidad) y All-In-One (pulsos, compases, partes)         | Tonalidad, BPM, dónde empieza cada compás                                                        |
| 5\. Análisis de notas             | music21 y pretty_midi                                                | Intervalos, escala real, longitud de motivos, densidad, registro, silencios, variación de frases |
| 6\. Comprobación                  | Datos publicados de cada tema + escucha de P.P. en FL                | Corregir errores de la transcripción                                                             |

Todo es software libre en Python y se instala en el PC de P.P. (descarga de modelos y acceso a los audios); con tarjeta gráfica va más rápido. La pista "otros", donde suele ir la melodía, es la que peor se separa: lo aislado a mano o en MIDI es siempre más fiable. Opción de pago descartada: RipX DeepLab.

Fuentes del método: [benchmark de separación 2026](https://dev.to/codesugar_lin_037a57b06a4/htdemucs-vs-bs-roformer-vs-spleeter-a-2026-audio-source-separation-benchmark-2ll8), [guía de transcripción](https://www.github.com/vpavlenko/study-music/blob/main/parts/transcription.md), [Basic Pitch](https://engineering.atspotify.com/meet-basic-pitch/), [YourMT3+](https://arxiv.org/html/2407.04822v3), [BTC](https://arxiv.org/pdf/1907.02698), [ChordFormer](https://arxiv.org/html/2502.11840v1), [Essentia](https://essentia.upf.edu/tutorial_tonal_chords.html).

## Fuentes

- [Sample Focus — Trap beat cheat sheet en FL Studio](https://samplefocus.com/blog/make-a-trap-beat-with-fl-studio-cheat-sheet-beginners-guide/)

- [Native Instruments — How to make a trap beat](https://blog.native-instruments.com/how-to-make-a-trap-beat/)

- [Orphiq — What is drill music](https://orphiq.com/resources/what-is-drill-music)

- [Wikipedia — UK drill](https://en.wikipedia.org/wiki/UK_drill)

- [DJ Mag — The evolving sound of UK drill](https://direct.djmag.com/longreads/evolving-sound-uk-drill)

- [Industry Hackerz — How to make boom bap beats](https://industryhackerz.us.com/blog/how-to-make-boom-bap-beats)

- [Audeobox — Boom bap en FL Studio](https://www.audeobox.com/learn/fl-studio/how-to-make-boom-bap-beats-in-fl-studio/)

- [Melodigging — Jazz rap](https://www.melodigging.com/genre/jazz-rap-3085)

- [Melodigging — Jazz boom bap](https://www.melodigging.com/genre/jazz-boom-bap)

- [Music Production Wiki — How to make R&B](https://musicproductionwiki.com/articles/how-to-make-rnb-music.html)

- [Native Instruments — R&B chord progressions](https://blog.native-instruments.com/rhythm-and-blues-chord-progressions/)

- [PianoGroove — Neo soul](https://www.pianogroove.com/?p=21017)

- [BeatKey — How to make neo soul](https://beatkey.pages.dev/how-to-make-neo-soul-music)

- [Music Production Wiki — How to make neo soul](https://musicproductionwiki.com/articles/how-to-make-neo-soul)

- [Melodigging — Classic soul](https://www.melodigging.com/genre/classic-soul)

- [Outwood Music — Soul musical features](https://sites.google.com/adwick.outwood.com/musicoaa/genres/soul/soul-musical-features)

- [Wikipedia — Twelve-bar blues](https://en.wikipedia.com/wiki/Blues_jazz)

- [Guitar Player — How to play the blues](https://guitarplayer.com/lessons/how-to-play-the-blues-chords-patterns-and-fills-for-major-and-minor-blues)

- [Ask.Audio — Music theory: the blues](https://ask.audio/articles/music-theory-the-blues-an-introduction-part-1)

Productores:

- [RouteNote — Producer profile: Metro Boomin](https://create.routenote.com/blog/producer-profile-metro-boomin/)

- [RouteNote — Metro Boomin (melodías y progresiones)](https://create.routenote.com/blog/?p=20240)

- [Melodics — Metro Boomin producer deep dive](https://melodics.com/blog/metro-boomin-producer-deep-dive)

- [HotNewHipHop — The art of the dark banger](https://hotnewhiphop.com/126785-the-art-of-the-dark-banger-news)

- [Splice — Southside cooks up a beat](https://splice.com/blog/?p=36452)

- [Cymatics — 808 Mafia style sample packs](https://cymatics.fm/blogs/production/808-mafia-style-sample-packs)

- [Apple Music — Southside](https://toolbox.marketingtools.apple.com/en-us/apple-music/us/artist/292461)

Las cifras se tomaron de los fragmentos de estas páginas que devolvió el buscador; los rangos de octava, velocity y densidad son criterio de producción propuesto para afinar al probar.
