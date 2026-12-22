# Partes 1 a 3 del desarrollo (21 dic. 2026)

P.P. pidió seguir sin parar hasta la parte 3, incluida, tomando las decisiones necesarias. Aquí está lo hecho, cómo probarlo y qué queda por comprobar en Windows. Las decisiones que tomé yo van marcadas **[REVISAR]**.

## Parte 1: motor y reglas

- `herramientas/compilar_reglas.py` crea `reglas/pmidi_reglas.json` (versión 2) desde `docs/analisis/midis_pp/`: los 3 estilos, sus formas 4 + 4, variaciones de A′, transiciones, tipos de acorde por grado, ritmo y voicing, y las 172 progresiones de P.P. que el motor no puede copiar.
- `src/motor/` es nuevo y sigue la maqueta v6 aprobada (8 de 9 bien), con el ajuste pedido después: ningún acorde pasa de 8 tiempos y una mitad con 2 acordes los reparte por igual.
- Una corrección frente a la maqueta: si el cambio de color de A′ no encuentra otro tipo, ahora cambia el compás 8 igualmente. En la maqueta, 1 de cada 180 opciones salía con los compases 5–8 idénticos a los 1–4.
- `pmidi-cli` guarda los 3 `.mid` (con el tempo), `caso.json` e `informe.txt`. Con `--lote N` da la media de N generaciones.
- Pruebas: 18 casos (8 compases y 3 opciones siempre, progresiones distintas, acorde en cada compás, nada fuera de la escala, rango, sin solapes, estructura 4 + 4, acordes equilibrados, tipos de acorde de P.P., misma semilla, sin huellas repetidas en 1000 generaciones, MIDI con tempo y ajustes).
- Escucha: `pruebas/escucha/parte1/` (un caso por estilo hecho con el motor en C++).

**Cifras en lote** (300 generaciones por estilo, 900 opciones):

| | Trap | Rage / synth | Piano / emocional |
|---|---|---|---|
| Acordes distintos en 1–4 | 2,7 | 2,6 | 2,5 |
| Compases de 5–8 iguales a 1–4 | 1,5 / 4 | 1,7 / 4 | 1,9 / 4 |
| Golpes por compás | 2,3 | 2,2 | 2,1 |
| Acordes con 7.ª o más | 58 % | 68 % | 75 % |
| Notas fuera de la escala | 0 | 0 | 0 |

- **[REVISAR]** En trap salen más acordes con 7.ª o más (58 %) de lo que medí en tus proyectos (tríadas, quintas y sus casi siempre). Viene de la maqueta v6, que aprobaste, porque los acordes simples pesan la mitad. Si el trap suena demasiado «jazz», se sube ese peso en `reglas/pmidi_reglas.json` (`ajustes.peso_simples`) sin tocar el código.

## Parte 2: plugin mínimo en FL

- Plugin VST3 de instrumento (JUCE 8.0.8). En FL se carga como generador. El archivo es `PMidi.vst3`; en FL aparece como «P.Midi». El nombre de archivo va sin el punto porque el punto rompe la herramienta de JUCE que prepara el VST3.
- Lee el tempo del proyecto y lo muestra arriba («140 BPM de FL»). El tempo va dentro del MIDI que se arrastra.
- «Generar» crea 3 opciones. Al abrir el plugin por primera vez ya genera 3.
- Cada opción se arrastra al Piano Roll o a la Playlist desde su mini piano roll o desde el asa (⋮⋮). Por dentro se escribe un `.mid` temporal en `%TEMP%\P.Midi\` y se arrastra como archivo.
- Las opciones y los ajustes se guardan con el proyecto de FL. Al reabrirlo salen las mismas 3 opciones.
- **pluginval**, la herramienta de pruebas de plugins de Tracktion, lo valida en el nivel máximo (10):
  - comprueba carga, ventana, procesado y guardado y recuperación del estado, también desde otro hilo;
  - en Linux pasa entero, también con detectores de errores de memoria (ASan y UBSan);
  - en Windows pasa todo menos las pruebas de ventana.
- **Las pruebas de ventana en Windows** se quitan:
  - en el Windows de GitHub, que no tiene pantalla, pluginval se cierra solo en «Editor Automation»;
  - el registro del plugin muestra que en ese momento el plugin no hace nada: la ventana está abierta y su temporizador va bien;
  - pluginval avisa de que esas pruebas pueden fallar en sistemas sin pantalla.
  
  **[REVISAR]** Hay que confirmarlo abriendo la ventana en FL.
- GitHub Actions (`.github/workflows/compilacion.yml`):
  - en Windows compila el VST3, la versión independiente (`PMidi.exe`), `pmidi-cli` y las pruebas;
  - en Linux, las pruebas y pluginval con ventana;
  - el `.vst3` de Windows queda como artefacto descargable de cada ejecución.
- **Registro de diagnóstico:**
  - si la variable de entorno `PMIDI_TRAZA` apunta a un archivo, el plugin apunta ahí cada paso de la ventana y, si falla, la pila;
  - sin la variable no hace nada;
  - sirve si FL se cierra con el plugin.

## Parte 3: interfaz completa

- Ventana del boceto v2, 820 × 500, redimensionable del 75 al 150 % (esquina inferior derecha o Configuración).
- Cambios frente al boceto:
  - sin el filtro de productor;
  - Estilo con los 3 estilos de tus proyectos;
  - 3 opciones;
  - el botón «Generar» ya cabe en 820 px.
- **Escala:** se ve «Menor natural» y está bloqueada; el selector de escala y modo es para una versión futura.
- **Opciones:**
  - cada una lleva su nombre (Amplia, Rítmica o Movida) y su estructura (por ejemplo, «ABAB · cambia el compás 8»);
  - el mini piano roll tiene los nombres de los acordes encima y los números de compás debajo.
- **Desplegable «Ajustes»** (se guarda con el proyecto):
  - Rango de octavas en notación de FL. Por defecto, C4–C7.
  - Swing y humanización. Por defecto, 0 %, porque tus proyectos van cuantizados.
  - Variedad: 0 = tus pesos tal cual; 50 = lo aprobado en la maqueta v6 (por defecto); 100 = más movimiento.
- **Configuración:**
  - 4 paletas (Pizarra, Carbón, Sepia y Niebla) y tamaño (75, 100, 125 y 150 %);
  - se guardan como preferencia global, para todos los proyectos.
- **Fuentes incrustadas:** Inter, Space Grotesk y JetBrains Mono, con licencia OFL (`recursos/fuentes/`).
- **Revisar sin FL:** `pmidi-captura` dibuja la ventana en PNG. Capturas en `docs/diseno/capturas/plugin/`.

### Decisiones mías en la interfaz [REVISAR]

- **Sin botón de play, sin candados de compás y sin botón de historial.** Son de la parte 4; prefiero no enseñar botones que no hacen nada.
- **Nombres de las opciones:**
  - la 1 es «Amplia» (pocos golpes largos);
  - las otras, «Rítmica», o «Movida» si llevan más de 2,5 golpes por compás.
- **Tonalidades:** en inglés (C, C#…), como en FL. La tonalidad por defecto es La.
- **Swing:**
  - las corcheas débiles se retrasan hasta una semicorchea con el 100 %;
  - las semicorcheas débiles, hasta una fusa.
- **Humanización:**
  - el golpe se mueve hasta ±12 ms y las notas del acorde se separan hasta 4 ms;
  - la velocity cambia hasta ±10.
- **Variedad:** escala los ajustes de la maqueta v6. Con 0 deja tus pesos medidos tal cual, pero los compases 5–8 siguen sin poder ser una copia exacta.

## Cómo instalarlo en FL (Windows)

1. Abre la pestaña **Actions** del repositorio en GitHub. Elige la última ejecución verde de «Compilación» en la rama `claude/wizardly-cori-896lzn` y descarga el artefacto **PMidi-vst3-windows**.
2. Descomprímelo. Copia la carpeta `PMidi.vst3` entera en `C:\Program Files\Common Files\VST3\`.
3. En FL: *Options → Manage plugins → Find installed plugins*. «P.Midi» aparece como generador.
4. Añádelo al Channel Rack. Abre su ventana, pulsa «Generar» y arrastra una opción al Piano Roll o a la Playlist.

`PMidi-independiente-windows` es la misma ventana sin FL (`PMidi.exe`). Sirve para ver la interfaz, pero no lee ningún tempo.

## Qué falta comprobar en tu PC (no se puede desde aquí)

- [ ] FL carga el plugin como generador y la ventana se ve bien (fuentes, paletas, tamaño).
- [ ] El tempo de arriba cambia al cambiar el tempo del proyecto (se lee mientras FL procesa audio).
- [ ] **Arrastre al Piano Roll y a la Playlist**: llega el MIDI con sus 8 compases y el tempo correcto.
- [ ] Al guardar y reabrir el proyecto salen las mismas 3 opciones y los mismos ajustes.
- [ ] La esquina de redimensionar y los tamaños de Configuración funcionan dentro de FL.
- [ ] **[REVISAR]** Licencia de JUCE 8: para uso propio sin vender, sirve la licencia gratuita.
