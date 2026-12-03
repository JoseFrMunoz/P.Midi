# Diseño de P.Midi (boceto v2)

Referencia visual de la interfaz. Las capturas salen del boceto de interfaz; `fuente/` tiene el código de cada pantalla del boceto (HTML con estilos en línea: tamaños, colores y textos exactos).

## Pantallas

| Pantalla | Captura | Fuente |
|---|---|---|
| Ventana principal (820 × 500) | [main.png](capturas/main.png) | [Main.dc.html](fuente/Main.dc.html) |
| Desplegable «Ajustes» (360 × 270) | [ajustes.png](capturas/ajustes.png) | [Ajustes.dc.html](fuente/Ajustes.dc.html) |
| Configuración (440 × 340) | [configuracion.png](capturas/configuracion.png) | [Configuracion.dc.html](fuente/Configuracion.dc.html) |
| Paletas de color | [paletas.png](capturas/paletas.png) | [Paletas.dc.html](fuente/Paletas.dc.html) |

![Ventana principal](capturas/main.png)

## Ventana principal, de arriba abajo

1. **Cabecera (42 px):** logo y «P.Midi», píldora con el tempo leído de FL («140 BPM de FL»). A la derecha, botones de historial y configuración (rueda dentada).
2. **Barra de filtros (50 px):** Estilo, Productor, Tonalidad, Escala; a la derecha, botón «Ajustes» (abre el desplegable) y botón principal «Generar».
3. **Lista de 5 opciones (58 px cada una):** *(el boceto muestra 5; en la primera versión habrá **un solo resultado** con esta misma fila. Las 5 opciones y la rueda de variedad quedan para versiones futuras.)* botón de preescucha (play/pausa), nombre y carácter («Cantable», «Rítmica», «Con saltos», «Arpegio», «Pregunta-resp.»), mini piano roll de 8 compases, 8 botones de compás para bloquear (candado) y asa para arrastrar a FL.
4. **Pie (26 px):** «Ninguna opción repite una melodía del historial» y «Bloquea compases y pulsa Generar para rehacer el resto», con la esquina para redimensionar.

![Ajustes](capturas/ajustes.png) ![Configuración](capturas/configuracion.png)

## Paleta por defecto: Pizarra

| Uso | Color |
|---|---|
| Fondo de ventana | `#0C0D10` |
| Barras y tarjetas | `#111317` |
| Controles | `#1A1D22` |
| Bordes | `#262A31` / `#323741` |
| Texto | `#E3E5E8` |
| Texto secundario | `#8D939C` |
| Notas y acento | `#B4BDC8` |
| Botón principal | fondo `#D9DDE2`, texto `#0C0D10` |

Otras paletas (fondo · acento): **Carbón** `#0A0A0A` · `#D4D4D4` · **Sepia** `#100E0C` · `#C9BBA8` · **Niebla (clara)** `#E8E9EB` · `#2A2E35`. Valores completos en [paletas.png](capturas/paletas.png).

![Paletas](capturas/paletas.png)

## Tipografía

- Interfaz: **Inter** (400, 500, 600), 12,5 px de base.
- Títulos y botón «Generar»: **Space Grotesk** (600, 700).
- Números (BPM, porcentajes, compases): **JetBrains Mono** (500).

## A tener en cuenta al implementar

- **[REVISAR]** En el boceto, la barra de filtros no cabe en 820 px: el botón «Generar» se corta por la derecha (se ve en la captura). Al implementarlo hay que ajustar anchos o espacios para que todo quepa sin cambiar el tamaño de la ventana.
- **[REVISAR]** En la lámina de paletas, los códigos de color se pisan entre sí. Solo afecta al boceto, no al plugin.
- Las melodías del mini piano roll son de ejemplo; en el plugin salen del generador.
