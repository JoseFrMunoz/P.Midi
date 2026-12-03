# Estudio de estilos — P.Midi

2026-11-28 · P.P

## Decisiones de P.Midi

P.Midi es un plugin para FL Studio que genera melodía MIDI (líneas, acordes y arpegios) desde cero y sin repetir combinaciones; este estudio y las decisiones de abajo servirán para escribir el prompt para Claude Code.

- **Nombre:** P.Midi (solo la P y la M en mayúscula).
- **Qué genera:** melodía en sentido amplio: líneas de una nota, acordes y arpegios. Ni bajo ni batería. *(Cambiado el 3 dic. 2026; antes ponía «ni acordes».)*
- **Filtros:** estilo, escala, rango de octavas. El tempo se lee del proyecto de FL.
- **Paleta de color:** fría por defecto (de momento), con más paletas para que el plugin pueda cambiar de color.
- **Ventana:** se puede cambiar de tamaño.

- **Filtro por productor:** filtro independiente de los estilos (de momento Metro Boomin y Southside); se usa solo o combinado con cualquier estilo. P.Midi genera melodías nuevas inspiradas en su forma de componer; nunca copia melodías suyas.

**Generación**

- **Longitud:** cada melodía dura siempre 8 compases, en todos los estilos (el blues usa su forma de 8 compases).
- **Resultados:** cada vez que se genera sale un solo resultado para escuchar y arrastrar a FL. *(Cambiado el 3 dic. 2026; antes eran 5 opciones.)* Más adelante se ampliará a varios.
- **Carácter:** dinámicas, nada repetitivas ni monótonas, sobre progresiones complejas del estilo elegido.
- **Rueda de variedad (0–100 %):** aplazada a versiones futuras, cuando haya varios resultados. Controlará cuánto se diferencian entre sí. Con valores bajos son variaciones de una misma idea; con valores altos cada una va por su lado (una más rítmica, otra más cantable, otra con más saltos, etc.).
- **Otros controles:** de momento ninguno más.

**Funciones añadidas**

- **Swing y humanización:** control para ajustar el swing y la variación humana de tiempos y velocities; por defecto toma el valor del perfil del estilo.
- **Bloquear compases:** marcar compases de una melodía que gusten y regenerar solo el resto.
- **Arrastrar a FL:** el resultado se arrastra directamente al Piano Roll o a la Playlist como MIDI.
- **Preescucha:** sonido interno sencillo para escuchar el resultado antes de arrastrarlo.
- **Historial:** guarda las generaciones anteriores para recuperar opciones que se hayan perdido.
- **Descartado:** elegir la nota de inicio o de cierre.

**Objetivo de las melodías**

P.Midi tiene que crear melodías lo más complejas y completas posible, y que tengan sentido musical dentro del estilo elegido. Para conseguirlo:

- **Motivo que se desarrolla:** cada melodía parte de un motivo corto de 2–4 notas y lo desarrolla con variaciones (repetición, transposición, inversión, cambio de ritmo, respuesta) a lo largo de los 8 compases, en vez de encadenar notas al azar.
- **Notas del acorde en los tiempos fuertes:** las notas que caen en tiempos fuertes pertenecen al acorde de la progresión interna; las de paso usan las tensiones típicas del estilo (9ª y 11ª en neo soul y R&B, blue notes en blues, aproximaciones cromáticas en jazz rap, b2 en drill y trap).
- **Huella para no repetir:** cada melodía guarda una huella (estilo, tonalidad, progresión, ritmo e intervalos) y se descarta cualquier resultado igual o demasiado parecido a uno anterior (ver la sección de comparativa).

**Pendiente**

- [ ] Estudio exhaustivo de los 8 estilos y de los productores (Metro Boomin, Southside), leyendo las páginas completas, cuando P.P. dé acceso a su PC.
- [ ] P.P. pasa la lista de temas a analizar (títulos o archivos MIDI) de cada estilo y de cada productor.
- [x] Boceto visual v2 de la interfaz: [P.Midi — Boceto de interfaz](https://claude.ai/artifact/SkvFaTxAc3VauUkEnR5v5i). Se deja así de momento.

En los perfiles de cada estilo, la armonía guía la melodía para que caiga en notas que suenen al estilo, y también se puede exportar como acordes o arpegios. Las filas de bajo quedan como referencia y P.Midi no las genera.

## Cómo se usa este estudio

Cada estilo se convierte en un perfil de reglas que el plugin lee para generar una melodía MIDI desde cero. El tempo no se elige: se lee del proyecto de FL, y el perfil solo indica el rango en el que el estilo suena natural y si se piensa a medio tiempo.

Todos los perfiles usan los mismos parámetros, para que luego pasarlos a datos sea directo:

| Parámetro | Qué controla |
|---|---|
| Tempo | Rango típico en BPM y si el groove va a medio tiempo |
| Swing y groove | Cuánto se retrasan las notas a contratiempo y cuánta variación humana llevan |
| Escalas | Escalas permitidas y su peso (cuánto se usa cada una) |
| Armonía | Tipo de acordes (tríadas, 7ª, 9ª, 11ª, 13ª), progresiones típicas y ritmo armónico |
| Bajo | Rol del bajo (808 con glide, bajo eléctrico, walking), notas y ritmo |
| Melodía | Longitud de motivo, saltos, repetición, notas de adorno |
| Densidad | Cuántas notas por compás y cuánto silencio |
| Rangos | Octavas típicas de bajo, acordes y melodía (en notación de FL, C5 = Do central) |
| Velocity | Rango de intensidad y acentos |

Las cifras son puntos de partida sacados de guías de producción y de teoría musical; se ajustan al probar el plugin con tu oído.

## Trap

Trap es oscuro, en menor y a medio tiempo: el MIDI clave es el 808, que hace a la vez de bombo y de bajo, y una melodía corta y repetitiva por encima. Las guías sitúan el tempo entre 130 y 150 BPM, con 140 como valor más habitual ([Sample Focus](https://samplefocus.com/blog/make-a-trap-beat-with-fl-studio-cheat-sheet-beginners-guide/), [Native Instruments](https://blog.native-instruments.com/how-to-make-a-trap-beat/)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 130–160 BPM, medio tiempo (caja en el tiempo 3). Si el proyecto va a 65–80, se interpreta como doble |
| Swing y groove | Recto; 0–15 % de swing solo en hi-hats. Melodía y 808 cuantizados |
| Escalas | Menor natural (peso alto), menor armónica (medio), frigia (medio, por el semitono b2 tan oscuro), dórica (bajo). Mayor casi nunca |
| Armonía | Tríadas menores y mayores sin extensiones; a menudo solo 2 acordes. Progresiones: i–VI, i–VI–VII, i–iv, i–bII (frigio), i–VI–III–VII. Un acorde cada 1–2 compases |
| Bajo (808) | Sigue la fundamental del acorde y repite el ritmo del bombo; notas largas que se solapan para hacer glide; saltos de octava y bajadas de semitono al final de frase |
| Melodía | Motivo de 2–3 notas en 1 compás, repetido 4 veces con pequeños cambios; arpegios de la tríada; corcheas y semicorcheas, algún tresillo |
| Densidad | Melodía baja-media (4–8 notas/compás); 808 baja (2–5 golpes/compás) |
| Rangos | 808: C2–C4 · acordes/pads: C4–C6 · melodía (campanas, pluck, piano): C5–C7 |
| Velocity | Melodía constante (90–110); 808 al máximo; variar solo en hats |
| Longitud | Loop de 4 u 8 compases |

Para que no suene a lo mismo: alternar entre motivo arpegiado y motivo de notas repetidas, cambiar la posición del acento dentro del compás y meter un compás de respuesta distinto en el 4.º o el 8.º.

## Drill (UK y Nueva York)

Drill comparte el 808 con el trap, pero su sello es un 808 que se desliza de nota en nota con ritmo sincopado y huecos. UK y Brooklyn drill rondan 140–145 BPM a medio tiempo, con 808 deslizantes y melódicos ([Orphiq](https://orphiq.com/resources/what-is-drill-music)). Los hi-hats dejan el patrón de tresillos del trap por un patrón 3+3+2 y la caja cae en el cuarto tiempo ([Wikipedia](https://en.wikipedia.org/wiki/UK_drill)). Algunos productores ya suben a 146–149 BPM ([DJ Mag](https://direct.djmag.com/longreads/evolving-sound-uk-drill)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 138–150 BPM, medio tiempo |
| Swing y groove | Recto pero sincopado: ritmo 3+3+2 en semicorcheas (tresillo) como esqueleto de 808 y melodía |
| Escalas | Menor armónica (peso alto, por la 7ª mayor tensa), menor natural (alto), frigia (medio), algo de cromático en notas de paso |
| Armonía | Muy poca: 1–2 acordes o solo una línea; i–bVI, i–V (con 7ª mayor de la menor armónica), i–bII. Pads o cuerdas sostenidos 2–4 compases |
| Bajo (808) | Protagonista: 3–6 notas por compás en posiciones sincopadas; glide hacia la siguiente nota (subidas de 5ª, 7ª u octava y bajadas de semitono); la última nota del compás 2 o 4 suele deslizar hacia la tónica |
| Melodía | Motivo frío de 3–5 notas, piano, cuerdas en pizzicato o campanas; mucho silencio; respuesta a la octava alta en el compás siguiente |
| Densidad | Melodía baja (3–6 notas/compás), 808 media |
| Rangos | 808: C2–C4 · pads/cuerdas: C4–C6 · melodía: C5–C7 |
| Velocity | Melodía 80–105 con acento en la primera nota del motivo |
| Longitud | Ciclo de 2 compases repetido hasta 8 |

Para que no suene a lo mismo: variar qué notas del 808 llevan glide, desplazar el 3+3+2 una semicorchea y alternar compases con melodía y compases vacíos.

## Boom bap

Boom bap vive del swing: todo lo que genere el plugin debe ir con las semicorcheas pares retrasadas, como una MPC. El rango clásico es 85–95 BPM con 90 como punto medio ([Industry Hackerz](https://industryhackerz.us.com/blog/how-to-make-boom-bap-beats)), y el swing se aplica empujando una de cada dos semicorcheas ligeramente tarde. Un swing MPC del 60 % equivale más o menos al 25 % en el cuantizado de FL ([Audeobox](https://www.audeobox.com/learn/fl-studio/how-to-make-boom-bap-beats-in-fl-studio/)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 84–98 BPM, tiempo normal (caja en 2 y 4) |
| Swing y groove | 54–62 % estilo MPC en semicorcheas; notas 0–20 ms por detrás del tiempo |
| Escalas | Menor natural y dórica (peso alto), menor pentatónica (medio), mayor con 7ª (bajo, para loops soul más claros) |
| Armonía | Simula un sample: 2–4 acordes en bucle, de 7ª y 9ª (m7, maj7, m9). Progresiones: i7–iv7, im7–bVImaj7, ii7–V7, i7–bVII–bVI–V, acordes menores que bajan por tonos (paralelismo). Un acorde cada 1–2 compases |
| Bajo | Eléctrico o contrabajo, no 808: fundamental y 5ª, notas cortas en la primera corchea y anticipándose al tiempo 3; pocas notas |
| Melodía | Frase corta tipo "chop" de 2–4 notas repetida; también riff de vientos de 1 compás |
| Densidad | Baja: deja hueco para el rap (3–6 notas/compás en melodía) |
| Rangos | Bajo: C2–C4 · acordes: C4–C6 · melodía/vientos: C5–C7 |
| Velocity | 60–100 con variación aleatoria de ±10 para que suene a disco sampleado |
| Longitud | Loop de 2 o 4 compases; el compás 2 varía en el final |

Para que no suene a lo mismo: cambiar la cantidad de swing entre generaciones dentro del rango, alternar inversiones de los acordes y mover el chop una corchea.

## Jazz rap

Jazz rap es boom bap con armonía de jazz: el plugin tiene que generar acordes extendidos y bajos de contrabajo que caminan. La guía de referencia pide acordes maj7, m9, 11ª y 13ª, movimientos ii–V–I y vamps modales, con Rhodes, contrabajo y vientos ([Melodigging](https://www.melodigging.com/genre/jazz-rap-3085)); el tempo ronda 85–95 BPM con swing marcado ([Melodigging, jazz boom bap](https://www.melodigging.com/genre/jazz-boom-bap)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 82–100 BPM |
| Swing y groove | 56–64 % en semicorcheas; la melodía puede ir en corcheas de tresillo (swing de jazz) |
| Escalas | Dórica (peso alto), menor melódica y mixolidia (medio), mayor (medio), bebop y pentatónica menor para frases de vientos |
| Armonía | Siempre con extensiones: m9, m11, maj7, maj9, 7(9), 7(13), 7alt en dominantes. Progresiones: ii–V–I (mayor y menor), I–vi–ii–V, iii–vi–ii–V, vamp de un acorde dórico, acordes menores que suben o bajan un tono, sustitución de tritono (bII7–I). Un acorde por compás o dos por compás en ii–V |
| Bajo | Contrabajo: walking en negras (fundamental, notas de la escala, cromatismo de aproximación al acorde siguiente) u ostinato de 1–2 compases |
| Melodía | Frases de vientos o vibráfono de 1–2 compases tipo pregunta-respuesta; notas objetivo en 3ª, 7ª y 9ª del acorde; aproximaciones cromáticas |
| Densidad | Media; más densa en la respuesta que en la pregunta |
| Rangos | Bajo: E2–G4 · voicings de Rhodes/piano: C4–C6 (sin 3ª y 7ª por debajo de C4) · vientos: C5–C7 |
| Velocity | Acordes suaves (55–85), melodía 70–105 |
| Longitud | 4 u 8 compases |

Para que no suene a lo mismo: elegir distintas extensiones para el mismo acorde (m9 frente a m11), voicings sin fundamental y rearmonizar el último compás del ciclo.

## R&B contemporáneo

R&B es el estilo de los acordes: el plugin debe priorizar acordes de 7ª y 9ª bien enlazados, con un bajo que puede ser 808 o eléctrico. Las guías dan 60–75 BPM para baladas, 75–95 para el R&B contemporáneo estándar y hasta 115 para el más rápido, y señalan el acorde m9 como el más usado del R&B moderno ([Music Production Wiki](https://musicproductionwiki.com/articles/how-to-make-rnb-music.html)). Una progresión mayor muy reconocible es Cmaj9 a Bm7 ([Native Instruments](https://blog.native-instruments.com/rhythm-and-blues-chord-progressions/)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 60–100 BPM; por debajo de 75 se trata como balada (más espacio, notas largas) |
| Swing y groove | 0–15 % de swing; hats con tresillos y semifusas al estilo trap en el R&B actual |
| Escalas | Menor natural y dórica (peso alto), mayor y lidia (medio), pentatónicas y escala de blues para adornos melódicos |
| Armonía | 7ª, 9ª y 11ª; acordes prestados (iv menor en tonalidad mayor, bVII), acordes con bajo distinto (slash). Progresiones: Imaj9–viim7 (Cmaj9–Bm7), ii9–V13–Imaj9, IVmaj7–iii7–vi9, im9–ivm9–bVIImaj7–bIIImaj7, vi9–ii9–V7sus–Imaj9. Un acorde cada 1–2 compases |
| Conducción de voces | Moverse lo mínimo entre acordes (notas comunes, pasos de 1–2 semitonos); usar inversiones |
| Bajo | 808 con glide (R&B actual) o eléctrico con notas de paso y cromatismos; fundamental en el tiempo 1 y anticipación del siguiente acorde |
| Melodía | Pensada para voz: frases de 1–2 compases, grados conjuntos, adornos (melismas) de 3–5 notas rápidas al final de frase |
| Densidad | Acordes sostenidos, melodía media (5–10 notas/compás contando adornos) |
| Rangos | Bajo: C2–C4 (808) o E2–G4 · acordes: C4–C6 · melodía: G4–C6 (rango vocal) |
| Velocity | Acordes 60–90, melodía 70–100, adornos más suaves |
| Longitud | 4 u 8 compases |

Para que no suene a lo mismo: alternar tonalidad mayor y menor entre generaciones, cambiar la nota superior de los acordes y elegir al azar qué acorde se sustituye por uno prestado.

## Neo soul

Neo soul combina armonía de jazz con groove de hip hop "borracho": lo que lo distingue en MIDI es la temporización desplazada y los voicings en racimo. A diferencia del jazz, usa pocos dominantes y prefiere bucles de 3–4 acordes que no resuelven ([PianoGroove](https://www.pianogroove.com/?p=21017)). El rango de tempo va de 65 a 100 BPM, con m9, maj9 y m7 como acordes base y el vamp dórico im7–IV7 como progresión típica ([BeatKey](https://beatkey.pages.dev/how-to-make-neo-soul-music)). Muchos temas clásicos rondan un 58–62 % de swing ([Music Production Wiki](https://musicproductionwiki.com/articles/how-to-make-neo-soul)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 65–100 BPM |
| Swing y groove | 58–62 % y "tiempo Dilla": notas de acordes y bajo 10–25 ms tarde, algunas ligeramente adelantadas; variación aleatoria de ±10 ms |
| Escalas | Dórica (peso alto), menor natural, mayor y lidia (medio), pentatónica menor para la melodía |
| Armonía | m9, m11, maj9, maj7(#11), 13sus, add9; pocos dominantes. Progresiones: im9–IV9 (vamp dórico), ivm9–iiim7–iim9, Imaj9–iiim7–vim9–IVmaj9, IVmaj9–ivm9 (cambio a menor), acordes que comparten la nota superior. Un acorde cada 1–2 compases |
| Voicings | Sin fundamental en la mano derecha; racimos con 9ª, 3ª y 11ª juntas; nota común arriba entre acordes |
| Bajo | Eléctrico melódico y sincopado: notas cortas, pequeños glides, notas fantasma, respuesta al final del compás |
| Melodía | Frases relajadas detrás del tiempo, pentatónica con 9ª y 11ª como notas largas, adornos cortos |
| Densidad | Media; acordes rearticulados con ritmo sincopado (no sostenidos todo el compás) |
| Rangos | Bajo: E2–G4 · voicings: C4–C6 · melodía: G4–C6 |
| Velocity | Muy dinámica: 45–95, acordes suaves y notas fantasma a 30–45 |
| Longitud | 4 compases en bucle u 8 con variación |

Para que no suene a lo mismo: elegir distinta extensión en cada repetición del bucle (m7, luego m9, luego m11) y variar el desplazamiento de tiempo de cada generación.

## Soul clásico

El soul clásico (años 60 y principios de los 70) es el más mayor y luminoso de la lista: progresiones diatónicas con color gospel y un bajo melódico que sube hacia el IV o el V. La guía de referencia da como progresiones I–vi–IV–V, I–IV–I–V, ii–V–I y suspensiones en IV–V, con el bVII prestado, y pide bajos que marquen notas del acorde con aproximaciones cromáticas ([Melodigging](https://www.melodigging.com/genre/classic-soul)). También son típicos el maj7 en el IV, las suspensiones en el V y los bucles de dos acordes ([Outwood Music](https://sites.google.com/adwick.outwood.com/musicoaa/genres/soul/soul-musical-features)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 60–125 BPM; baladas 60–80, medios tiempos 90–110, Motown bailable 110–125 |
| Swing y groove | Recto (Motown) o ligero swing en baladas de 12/8 (tresillos de corchea) |
| Escalas | Mayor (peso alto), mayor pentatónica (alto, sobre todo en el bajo), mixolidia (medio), menor natural (bajo), blue notes como adorno |
| Armonía | Tríadas y 7ª sencillas, maj7 en el IV, 7sus4 en el V, 7ª de dominante con sabor blues. Progresiones: I–vi–IV–V, I–IV–I–V, I–iii–IV–V, ii–V–I, I–bVII–IV, vamp de 2 acordes (I–IV). Un acorde por compás o dos por compás |
| Bajo | Eléctrico melódico: fundamental, 3ª, 5ª y 6ª; subidas cromáticas al siguiente acorde; corcheas sincopadas tipo Motown |
| Melodía | Cantable, por grados conjuntos con saltos de 3ª y 4ª; pregunta-respuesta entre voz y vientos; melismas al final de frase |
| Densidad | Media; vientos con golpes cortos (stabs) en contratiempo |
| Rangos | Bajo: E2–G4 · piano/órgano/vientos: C4–C6 · melodía: G4–C6 |
| Velocity | 70–110, acentos en 2 y 4 en los acordes |
| Longitud | 4 u 8 compases |

Para que no suene a lo mismo: alternar la progresión entre diatónica y con bVII prestado, cambiar entre ritmo recto y 12/8 cuando el tempo es lento, y variar la subida del bajo al final de cada ciclo.

## Blues

Blues es el único estilo de la lista con forma fija: 12 compases, acordes de 7ª de dominante en todos los grados y ritmo shuffle. La forma básica es I I I I – IV IV I I – V V I I, y la variante con V–IV–I en los últimos cuatro es la estándar hoy ([Wikipedia](https://en.wikipedia.com/wiki/Blues_jazz)). El shuffle es una sensación de tresillo largo-corto ([Guitar Player](https://guitarplayer.com/lessons/how-to-play-the-blues-chords-patterns-and-fills-for-major-and-minor-blues)), y el blues menor usa acordes m7 en I y IV con el turnaround bVI7–V7–im7–V7. La escala de blues en Do es C, Eb, F, F#, G, Bb ([Ask.Audio](https://ask.audio/articles/music-theory-the-blues-an-introduction-part-1)).

| Parámetro | Valor para el plugin |
|---|---|
| Tempo | 55–160 BPM; lento 55–75 (12/8), shuffle medio 100–130 |
| Swing y groove | Shuffle fijo de tresillo (67 %): corcheas en la 1.ª y 3.ª nota del tresillo; constante, sin variar entre compases |
| Escalas | Escala de blues y pentatónica menor (peso alto), pentatónica mayor y mixolidia (medio); mezclar 3ª menor y mayor en la melodía |
| Armonía | 7ª de dominante en I, IV y V (9ª y 13ª como variante). Formas: 12 compases clásica, "quick change" (IV en el compás 2), V–IV–I final, blues menor (im7, ivm7, turnaround bVI7–V7). Opción de 8 y 16 compases |
| Turnaround | Últimos 2 compases: I7–IV7–I7–V7 o línea cromática bajando hacia el V |
| Bajo | Shuffle de fundamental-5ª-6ª-b7 (patrón boogie) o walking en negras con aproximaciones cromáticas |
| Melodía | Riff de 2 compases repetido sobre los cambios (forma AAB: frase, repetición, respuesta); blue notes (b3, b5, b7) como notas de paso o bends simulados con notas de adorno de un semitono |
| Densidad | Media; pregunta en compases 1–2, respuesta (fill) en 3–4 |
| Rangos | Bajo: E2–G4 · acordes: C4–C6 · melodía: C4–C6 (registro de guitarra/voz) |
| Velocity | 70–115, acento en el tiempo 1 de la respuesta |
| Longitud | 8 compases (forma de blues de 8 compases) |

Para que no suene a lo mismo: elegir al azar la variante de forma y el turnaround, alternar entre riff repetido y frase libre, y transponer el riff al IV en vez de mantenerlo.

## Perfiles de productor

El filtro de productor es independiente de los estilos musicales: se puede usar solo o combinado con cualquier estilo para ver qué sale. P.Midi genera melodías nuevas con su forma de componer, nunca copia melodías reales. Lo marcado como *propuesta* es criterio mío a partir de las descripciones y se afina al probar.

### Metro Boomin

Metro es oscuro, cinematográfico y con espacio. Sus beats se apoyan en melodías en menor y progresiones inquietantes hechas con pads, sintes tipo campana y sonidos invertidos que refuerzan un loop melódico ([RouteNote](https://create.routenote.com/blog/?p=20240)). Deja mucho hueco y construye con pocos sonidos bien elegidos, y en *Heroes & Villains* lleva el trap a arreglos orquestales ([RouteNote](https://create.routenote.com/blog/producer-profile-metro-boomin/)). Cita bandas sonoras y a Hans Zimmer como influencia ([Melodics](https://melodics.com/blog/metro-boomin-producer-deep-dive)), y usa arpegios menores para dar sensación de soledad ([HotNewHipHop](https://hotnewhiphop.com/126785-the-art-of-the-dark-banger-news)).

| Parámetro | Ajuste sobre el estilo |
|---|---|
| Base | Tempo habitual 130–160 BPM |
| Escalas | Menor natural y menor armónica (peso alto); frigia como toque inquietante (*propuesta*) |
| Armonía interna | Progresiones menores lentas, un acorde cada 2 compases; i–bVI–bIII–bVII y i–iv con el V mayor de la menor armónica para el tono de película (*propuesta*) |
| Motivo | Arpegio menor de la tríada o frase de campana de 3–5 notas, ciclo de 2 compases con el 2.º compás como respuesta |
| Espacio | Densidad baja: notas largas y silencios; nunca más de 6 notas por compás (*propuesta*) |
| Carácter | Modo "orquestal" opcional (con un solo resultado, se elige al azar o queda para versiones futuras): frase más larga y épica tipo cuerdas o metales, con saltos de 5ª y octava (*propuesta*) |
| Registro | Campanas y sintes: C6–C7 · piano y cuerdas: C4–C6 (notación de FL) |
| Swing | Ligero, para dar bote (0–10 %) |

### Southside

Southside, cofundador de 808 Mafia, es más agresivo y callejero que Metro. Se le conoce por 808 agresivos y melodías oscuras ([Splice](https://splice.com/blog/?p=36452)), y el sonido de 808 Mafia se describe como loops melódicos oscuros y siniestros, normalmente minimalistas, sobre baterías duras ([Cymatics](https://cymatics.fm/blogs/production/808-mafia-style-sample-packs)). En su disco con G Herbo alterna melodías de piano melancólicas y guiños al drill de Chicago ([Apple Music](https://toolbox.marketingtools.apple.com/en-us/apple-music/us/artist/292461)).

| Parámetro | Ajuste sobre el estilo |
|---|---|
| Base | Tempo habitual 130–160 BPM |
| Escalas | Menor natural y menor armónica (peso alto); movimientos de semitono (b2 y 7ª mayor contra la tónica) para tensión (*propuesta*) |
| Armonía interna | 1–2 acordes, muy estática: i–bVI o i–bII; la tensión sale de la melodía, no del cambio de acorde (*propuesta*) |
| Motivo | Loop minimalista de campanas o piano, corto y repetitivo (1 compás), con notas cortas en semicorcheas y algún tresillo; cambio solo en el último compás de cada 4 (*propuesta*) |
| Carácter | Dos variantes (con un solo resultado, se elige una al azar): campana agresiva (staccato, acentuada) y piano melancólico (notas más largas y cantables) |
| Registro | Campanas: C6–C7 · piano: C4–C6 (notación de FL) |
| Velocity | Alta y acentuada en campanas (95–120); piano más suave (70–100) (*propuesta*) |

**Combinación con el estilo:** con solo un productor elegido, P.Midi usa su perfil completo. Con productor y estilo a la vez, mezcla los dos sin restricciones, aunque no sean afines (por ejemplo Southside con neo soul): del estilo toma escala, armonía interna y swing, y del productor el motivo, el carácter y el registro (propuesta).

## Comparativa y reglas para no repetir

Los ocho estilos se separan sobre todo por swing, tipo de acorde y rol del bajo; el tempo los agrupa en dos familias (lentos 60–100 y rápidos a medio tiempo 130–150).

| Estilo | Tempo (BPM) | Swing | Escala principal | Acorde típico | Bajo |
|---|---|---|---|---|---|
| Trap | 130–160 | 0–15 % (hats) | Menor natural | Tríada | 808 con glide |
| Drill | 138–150 | Recto, 3+3+2 | Menor armónica | Tríada o nada | 808 sincopado con glide |
| Boom bap | 84–98 | 54–62 % | Menor / dórica | m7, m9 | Eléctrico corto |
| Jazz rap | 82–100 | 56–64 % | Dórica | m9, maj7, 13 | Walking |
| R&B | 60–100 | 0–15 % | Menor / dórica / mayor | m9, maj9 | 808 o eléctrico |
| Neo soul | 65–100 | 58–62 % + desfase | Dórica | m11, maj9, 13sus | Eléctrico sincopado |
| Soul clásico | 60–125 | Recto o 12/8 | Mayor | Tríada, maj7, 7sus4 | Eléctrico melódico |
| Blues | 55–160 | Shuffle 67 % | Escala de blues | 7ª de dominante | Boogie o walking |

**Tempo leído de FL.** Si el tempo del proyecto cae fuera del rango del estilo, el plugin prueba la mitad o el doble (70 BPM en trap se trata como 140); si sigue fuera, genera igual y muestra un aviso discreto.

**Generar desde cero.** Nada sale de una biblioteca de loops. Cada generación sortea, dentro del perfil y con sus pesos: escala, progresión (o una nueva construida con las reglas del estilo), inversiones y extensiones, ritmo de la melodía, motivo melódico (con una cadena de Markov de intervalos propia de cada estilo) y cantidad exacta de swing y humanización.

**No repetir combinaciones.** Cada resultado se resume en una huella: estilo + tonalidad + progresión + ritmo + secuencia de intervalos de la melodía. Las huellas se guardan en un historial en disco que sobrevive al cerrar FL. Si una nueva generación coincide con una guardada, o se parece demasiado (por ejemplo, más del 80 % de intervalos y ritmo iguales), se descarta y se vuelve a sortear. El historial se puede borrar desde el plugin.

**Cuánta variedad hay.** Solo con 4–6 progresiones base, 12 tonalidades, 3–4 escalas, variantes de extensión e inversión y miles de motivos posibles por estilo, el espacio supera los millones de combinaciones, así que el filtro de parecido casi nunca tendrá que descartar.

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

