# Estado del análisis (paso 3)

## Tubería definitiva
1. `lote3.sh <lista>`: Demucs htdemucs (-j 1) → `extract.py` (datos crudos en `crudos_htdemucs/*.json`) → stems other/bass a FLAC mono 22 kHz.
   Dos colas en paralelo (colaA.txt hacia delante con sintéticos primero; colaB.txt al revés), bloqueo por tema en `locks/`.
   OJO: >2 colas a la vez = OOM (8 GB). Los comandos dentro del bucle llevan `< /dev/null` (antes se comían la lista).
2. `metrics.py crudos/*.json` → `metricas/*.json` (rápido, repetible). Por defecto: METODO=viterbi, ACORDES=plantilla, BETA=0.3, DIAB=0.05, GAMMA=0.15.
3. `agregado.py [conf_min]` → `agregado.json` por grupo (Metro, Southside, Metro+Southside, otro trap) + pruebas Mann-Whitney Metro vs Southside.
4. `sintetico.py` + `evaluar_sint.py` → precisión del método con melodía conocida. `probar_metodo.sh` para comparar variantes.

## Validación
### Sintéticos (8 pistas, 4 timbres, con y sin "voz")
| Método melodía | F1 nota exacta | F1 sin voz | Comentario |
|---|---|---|---|
| Melodia (rejilla) | 0.34 | — | alta precisión, poco recall; se va al pad |
| Línea superior BP | 0.57 | — | coge pads y armónicos; estadísticas de intervalos muy sesgadas |
| **Viterbi (elegido)** | **0.63** | **0.82** (flauta 0.96, keys 0.99, pluck 0.70, campana 0.62) | errores medios: repetición ±0.12, paso ±0.05, salto ±0.11, registro ±4 st |
Con "voz" sintética (sierra que Demucs deja en other: peor caso) F1 ≈ 0.43 → por eso se separan estadísticas con/sin voz y pesan más los instrumentales.
- Tonalidad: 7/8. BPM: 8/8.
- Acordes por compás: madmom 45 %, plantilla+bajo 83 %, mezcla (GAMMA 0.15) 75 % y además acierta Mask Off.

### Reales con referencia publicada
- Mask Off: D menor ✓, 150 BPM ✓. Progresión: Medium dice i–VI–v–i, Hooktheory i–iv–v → discrepan; nosotros i–bVI–v–i (bajo en Sib). Melodía intro: Re–Sol–Fa/Mi–Re, una nota por pulso (coincide con Hooktheory «1 beat per note», 90 % notas del acorde → nosotros 82 %).
- Afinación de Mask Off: +0.3 semitonos (sample de «Prison Song»). El bajo de Basic Pitch no corrige afinación → a veces Si en vez de Sib.
- songbpm (Spotify) da tónica sin modo y suele dar el relativo/VI en menores (Low Life «G#» vs Do menor de Hooktheory). Útil sobre todo para BPM.

## Pendiente
- Terminar lote (≈3 h). Reanudar colas si llegan al límite de 2 h (son idempotentes).
- metrics + agregado sobre todo; contraste htdemucs_ft en ~8 temas; comparar BPM con referencia_publicada.json.
- Paso 4: reglas para P.Midi en el doc.

## Avance (tras primer límite de 2 h)
- 72/118 extraídos; colas reanudadas (borh6w317, bme9bbr0y). Al cortar: borrar locks/<B> sin json y stems parciales.
- FALLO ENCONTRADO en reales: notas partidas (ataque de 1 semicorchea + misma nota pegada). 86 % de las repeticiones eran contiguas.
  Arreglo `FUSION=1 FUS_MODO=patron` (por defecto): fusiona 1 semicorchea + misma nota en la siguiente semicorchea con dur ≥2, sin ráfaga previa.
  Sintéticos neutros (F1 0.631 vs 0.628). Mask Off pasa a Sol–Sol–Sol–Sol en pulsos (correcto). La variante por onsets (FUS_MODO=onset) se descartó: flauta sintética 0.96→0.84.
- Contraste publicado (compara_referencia.json): BPM 6/6 exacto. Tónica coherente 5/6 con la mejor fuente (Digital Dash = Do menor confirmado por audiokeychain; Draco/Scrape: songbpm da el bVI). Low Life: detectamos Mi♭ mayor (relativo del Do menor de Hooktheory) con acuerdo 20 %.
- Repeticiones restantes (IOI 1–2, misma nota): la amplitud NO las separa (ratio mediana 1.00 en reales y sintéticos) → se tratan como reataques reales (ráfagas/stutter).
  `reglas.py` → `perfil_pmidi.json`: ESQUELETO (misma nota a ≤2 semicorcheas = 1 nota) para grados/intervalos/transiciones/IOI + RÁFAGAS como adorno (prob, largo, IOI).
  secuencia ahora lleva 7º campo = amplitud Basic Pitch. metricas/ = versión con fusión; metricas_prev/ = versión vieja.
- Preliminar (64 temas): rep esqueleto ~20 %; ráfaga en ~15 % de notas (74 % de 2 notas). Southside ±1 semitono ~21 % vs Metro ~7 % (por confirmar con Mann-Whitney).
- LOTE COMPLETO (118 crudos). metrics/agregado/reglas finales hechos. 108 temas (sin remix).
- Referencia publicada, 12 temas: BPM 12/12. Tónica coherente con la mejor fuente 10/12 (5 iguales; Draco/Scrape/Drought = songbpm da el bVI; Digital Dash y No Heart confirmados por audiokeychain/AcousticBrainz). Fallos: Low Life (relativo mayor, acuerdo 20 %), Bad Guy (sin resolver: nosotros Sol# mayor, songbpm Do#, AcousticBrainz La# menor).
- htdemucs_ft en marcha sobre 8 temas (lista_ft.txt, lote_ft.sh con locks_ft/) → compara_ft.py.
- Ritmo: con notas sin voz los temas con voz pierden compases (43 % vacíos) → ritmo/densidad/ráfagas desde FUENTE=todas (perfil_todas.json, corr 0.97 con instrumentales); altura desde perfil_pmidi.json (sin voz). Altura igual en ambas → robusta.
- Acorde I mayor en 50 % = falso positivo (5.º armónico del 808 = 3.ª mayor; melodía usa 3 mayor 0,5 %) → leer como i.
- Final MW Metro vs Southside: terceras p .008, b3 p .014, semitono p .04 → con BH q ≥ .14: TENDENCIAS, no reglas firmes.
- DOC: sección «Reglas para P.Midi» insertada (rev 50, heading m2eq1hj9681.70303), checklist actualizado (rev 52). Notion actualizado.
- Falta: compara_ft.py cuando terminen bi3c71jk1 + bl4qwlkph (2 colas htdemucs_ft, ~14 min/tema) → añadir resultado a «Límites» y al método del doc; avisar a P.P.
- htdemucs_ft (6 temas): F1 melodía entre modelos 0.77 (sin voz 0.82), esqueleto ±2 puntos, tonalidad 5/6 (Jumpman cambia), acordes 73 % (87 % sin Jumpman). Añadido a Límites del doc (rev 53). Faltan Poppin Tags y Space Cadet (bjpsd6o6c), opcionales.
