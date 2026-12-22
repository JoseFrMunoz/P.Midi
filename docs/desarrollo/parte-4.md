# Parte 4: funciones extra (22 dic. 2026)

Hecha a partir de lo que pidió P.P. el 22 dic. 2026. Falta probarla en FL y el visto bueno.
Lo decidido por Claude va marcado **[REVISAR]**.

## Qué hace ahora el plugin

### «Generar» busca durante 2 segundos

- Genera candidatas sin parar durante 2 s, en un hilo aparte: FL no se congela.
  - En Linux salen unas 6000–8000 candidatas; en Windows dependerá del equipo.
- Puntúa cada una con las reglas de P.P. (0–100) y se queda con las **10 mejores**.
- El botón muestra «Buscando N %» con una barra. El pie dice cuántas candidatas lleva puntuadas.
- Sin botón «Rehacer»: «Generar» ya rehace todo (P.P.).

### Puntuación (`src/motor/puntuacion.cpp`)

Cada parte va de 0 a 1. El total es la suma con pesos, sobre 100. Los pesos están en el JSON de reglas (`ajustes.puntuacion`), no en el código.

| Parte | Peso | Qué mide | De dónde sale |
|---|---|---|---|
| Armonía | 30 % | Lo probables que son los pasos entre acordes (60 %) y los tipos de acorde (40 %) en el estilo | Proyectos de P.P. |
| Riqueza | 25 % | Número de acordes distintos en 1–4 (mejor 3, casi igual 4 y 2) y color cerca del de P.P. más un poco | Proyectos de P.P. + «busca la mayor riqueza» |
| Ritmo | 15 % | Golpes por compás entre 1,5 y 3, y variedad de figuras | Proyectos de P.P. |
| Voces | 15 % | Notas comunes entre acordes y voz de arriba que se mueve poco | Investigación (conducción de voces) |
| Estructura | 10 % | Lo habitual que es la variación de 5–8 | Maqueta v6 |
| Equilibrio | 5 % | Acordes repartidos por igual (nada de 6 + 2 tiempos) | Regla de la parte 1 |

Los pesos son **[REVISAR]**: salen de lo que P.P. valoró en las maquetas (la v3 tuvo «demasiado movimiento», la v6 gustó).

### Las 10 mejores, sin repetirse

- Las 10 son distintas entre sí: misma progresión o huella parecida (más de 0,7) no entra.
- Para que no salgan 10 variantes de lo mismo, cada opción elegida resta puntos a las siguientes que comparten **[REVISAR]**:
  - forma (ABAC, AABA…): 3 puntos;
  - variación de 5–8: 2,5;
  - primer acorde: 1,5;
  - número de acordes distintos: 1.
- La opción 1 es siempre «amplia» (acordes largos), como en la parte 3.
- Resultado medido: las 3 primeras dan una media de unos 94 puntos. Con un solo intento (`generar()` de la parte 3) daban 78–81. En cada lista salen 9–10 formas distintas.

### Lista con desplazamiento (P.P.: «lista con desplazamiento»)

- Se ven las 3 mejores, como antes.
- Debajo, «Ver las 7 siguientes». Al pulsarlo, la misma zona pasa a ser una lista que se desplaza por las 10. La ventana no crece. Al abrirla, baja directa a la opción 4.
- Cada opción muestra su puntuación arriba a la derecha del nombre.
- Las 10 se escuchan y se arrastran a FL igual.

### Preescucha

- Botón de play/pausa en cada opción. Suena al tempo de FL, en bucle, por la salida del plugin, así que pasa por el mezclador de FL.
- Sin FL, va a 140 BPM.
- Una raya vertical en el mini piano roll marca por dónde va.
- Sonido, en «Ajustes» → «Sonido de la escucha»:
  - **Sierra** (por defecto): dos sierras desafinadas ±7 cents, con filtro paso bajo a 2,4 kHz.
  - **Piano**: un piano sencillo, con 4 armónicos que se apagan.
- Las dos llevan una reverb pequeña y una saturación suave que nunca pasa de 0 dB.
- Al generar o recuperar, la escucha se para.
- Sonidos, bucle y volumen son **[REVISAR]**.

### Candados por compás

- Los números de compás (1–8) del mini piano roll son candados: un clic pone o quita el candado.
- Un compás con candado se ve marcado. Al generar, ese compás se queda igual y el resto de la opción cambia.
- La opción se rehace en su mismo puesto. Se busca, entre las 400 mejores candidatas, la que mejor encaja con los compases fijos.
- Si cambian el estilo o la tonalidad, los candados no se aplican. Lo dice el pie de la ventana.
- Con los 8 compases bloqueados, la opción se queda tal cual.
- Si el compás anterior no tiene candado, un acorde que venía sonando se vuelve a atacar al empezar el compás fijo **[REVISAR]**.

### Historial en disco

- Archivo: `%APPDATA%\P.Midi\historial.jsonl`, una generación por línea.
  - Guarda fecha, estilo, tonalidad, BPM y las 10 opciones.
  - Se comparte entre proyectos e instancias del plugin, con un cerrojo entre procesos.
- Sobrevive al cerrar FL. Al abrir el plugin se leen todas las huellas: una opción nueva nunca repite nada de lo ya salido.
- Guarda las **300 últimas generaciones** **[REVISAR]**. Son unas 3000 opciones y unos 6 MB.
- Botón con un reloj en la cabecera, junto a la rueda. Abre la ventana del historial:
  - lista de generaciones, la más reciente arriba: estilo, tonalidad, puntuación de la mejor, BPM y fecha;
  - un clic recupera esa generación (con su estilo y tonalidad);
  - «Borrar historial» pide confirmación (pulsar dos veces).

### Estado del proyecto

- Se guardan con el proyecto de FL las 10 opciones, sus candados y el sonido de la escucha (versión 2 del estado).
- Los proyectos guardados con la parte 3 se siguen abriendo.

## Pruebas

- 27 pruebas del motor pasan. Las 9 nuevas cubren:
  - búsqueda: 10 distintas, reproducible, mejor puntuación que la parte 3, lista variada, tiempo y cancelación;
  - nada del historial vuelve a salir;
  - candados: se respetan; se ignoran si cambia la tonalidad;
  - historial en disco: se escribe, se lee y se recorta.
- `pmidi-captura` (ventana en PNG sin FL) comprueba también:
  - la búsqueda da 10 opciones;
  - los candados se respetan al generar otra vez;
  - la escucha suena con sierra y con piano (pico por debajo de 1);
  - el estado se guarda y se recupera con las 10.
- pluginval nivel 10 pasa en Linux, también con las pruebas de la ventana. En Windows lo pasa la compilación de GitHub.
- Capturas nuevas en `docs/diseno/capturas/plugin/`: `buscando.png`, `desplegado.png`, `candados.png`, `escucha.png`, `historial.png`.

## Qué probar en FL

1. Abrir P.Midi: debe buscar 2 s y mostrar las 3 mejores.
2. Play en cada opción: suena al tempo del proyecto. Cambiar a piano en «Ajustes».
3. «Ver las 7 siguientes»: la lista se desplaza; arrastrar alguna de la 4 a la 10 a FL.
4. Poner candados en 2–3 compases de una opción y generar: esos compases no cambian.
5. Cerrar FL, volver a abrir y abrir el historial: deben estar las generaciones de antes.
6. Recuperar una generación antigua y «Borrar historial».

## [REVISAR]

- Pesos de la puntuación y castigos por parecido.
- Tamaño del historial: 300 generaciones.
- Sonido de la escucha (sierra y piano), volumen, reverb y que suene en bucle.
- Re-ataque del acorde al empezar un compás con candado.
- Que la búsqueda empiece sola al abrir el plugin la primera vez.
