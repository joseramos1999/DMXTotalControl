# Manual de DMX Total Control

DMX Total Control es un programa libre para controlar iluminación DMX desde un ordenador con Windows. Está pensado para el directo: lanzas escenas por grupos, programas rápido con el programador, operas cuelists con GO en los playbacks y, si quieres, montas tu propia pantalla táctil (el SHOW) y la usas también desde el móvil.

Con DMX Total Control puedes:

- Patchear los fixtures de tu montaje con una biblioteca de miles de definiciones, más la Open Fixture Library, GDTF-Share, la importación de GDTF y tus propios fixtures.
- Dar dimmer, color, posición, gobos y cualquier otro canal a los fixtures seleccionados, con paletas, FX y una línea de comandos.
- Grabar escenas estáticas, pasos, FX, super escenas con línea de tiempo y audio, y cuelists con tracking.
- Lanzarlas en Directo por grupos, en los Playbacks con GO o desde tu SHOW.
- Sacar DMX por interfaces DMX USB, Art-Net o sACN, y controlarlo todo desde MIDI, OSC, entrada DMX o el teclado.
- Revisar el montaje antes del show: salidas, red, controladores, fixtures sin su definición, el plano y más, con un clic a donde se arregla.

Los shows se guardan en archivos `.qxw`, el mismo formato que usa QLC+, así que puedes abrir shows hechos con QLC+. QLC+ no lee las cuelists: para llevarlas a QLC+, guarda una copia para QLC+ (ver [Escenas](escenas.md#cuelists-y-qlc)). Si el programa ya está abierto y abres un show desde el Explorador (doble clic en el archivo), se abre en esa misma ventana, que pasa al frente (antes te pregunta por los cambios sin guardar). Si todavía se está abriendo, espera hasta unos 30 s; si para entonces no responde, te lo dice en un aviso y no abre un segundo programa: nunca hay dos a la vez enviando a la misma interfaz. Si no puede escribir en su carpeta de datos, el aviso dice eso.

## Cómo abrir este manual

Pulsa **F12** o el botón **«?»** de la barra superior. El manual se abre en el lado derecho de la ventana, en la página que explica la página en la que estás: si estás en Programar, se abre en [Programar](programar.md). Los enlaces llevan a otras páginas del manual; desde el panel puedes volver a la página anterior o a este «Índice». También se abre desde Opciones › Ayuda › **«Abrir el manual»**.

## La guía y los shows de ejemplo

- **La guía de primeros pasos**: una tarjeta abajo a la derecha que te lleva por las páginas en cinco pasos (los fixtures, un look, una escena, Directo y los playbacks). Aparece la primera vez que abres el programa; después, en Opciones › Ayuda › **«Empezar la guía»**. Las páginas se pueden usar mientras está abierta. Consulta [Primeros pasos](primeros-pasos.md).
- **Los shows de ejemplo**: shows ya hechos para abrirlos y probar. Están en la flecha **▾** junto a «Abrir», en **«Ejemplos»**:
  - **Primeros pasos**: el show de prácticas de la guía, con 4 PAR, 2 cabezas móviles y el grupo «Mis escenas» vacío.
  - **Bolo pequeño**: PAR delante y detrás, estrobos y máquina de humo. Colores, efectos y generales en tres grupos, y una página de SHOW hecha con ellos.
  - **Concierto con cabezas móviles**: paletas de color y de posición, un círculo en espejo y una canción como cuelist en los playbacks.
  - **Sala con playbacks**: una cuelist por canción en la primera página de playbacks y un SHOW con esos playbacks.

Los ejemplos se abren como cualquier show: si guardas cambios, usa «Guardar como…» para dejar el ejemplo como estaba.

## La ventana del programa

La ventana tiene tres partes: la barra superior, la barra lateral con las páginas y la página que estás usando.

### Las páginas

| Página | Tecla | Para qué sirve |
|---|---|---|
| Directo | F1 | Lanzar las escenas por grupos y usar el mezclador |
| Show | F2 | Tu pantalla de show: botones, faders, diales, grupos, reloj… |
| Playbacks | F10 | Faders con GO, pausa y flash para cuelists y escenas |
| Programar | F3 | Seleccionar fixtures, darles valores, FX y paletas, y grabar |
| Escenas | F4 | Crear y editar escenas, efectos, super escenas y cuelists |
| Patch | F5 | Los fixtures del montaje, sus direcciones, grupos y plano 2D |
| Fixtures | F6 | Crear tus propias definiciones de fixtures |
| Salidas | F7 | Universos e interfaces DMX |
| Mapeos | F8 | Controladores MIDI, OSC, entrada DMX y teclado |
| Monitor | — | Lo que sale por DMX, lo que entra y lo que suena |
| Plano | — | El plano de Programar a página entera, con los grupos |
| Opciones | F9 | Ajustes del programa, biblioteca de fixtures y actualizaciones |

**F11** pone la ventana a pantalla completa o la devuelve a su tamaño. Si una página está bloqueada, en la barra lateral lleva un candado y al abrirla se pide la contraseña, si la hay (consulta [Opciones](opciones.md#show-y-bloqueo)).

Abajo de la barra lateral están la versión del programa y la **CPU** que usa («CPU 12 %», de todos los núcleos del ordenador juntos). Desde el 70 % se pone naranja, y desde el 90 %, roja: la salida puede perder el ritmo. Cierra otros programas o para algunos efectos. Con el ratón encima dice también cuánto usa todo el ordenador. El [piloto de salud](directo.md#piloto-de-salud) avisa cuando la CPU sigue alta o los fotogramas llegan con retraso, también con el SHOW bloqueado, cuando la barra lateral no se ve.

### La barra de pestañas

Las pestañas de la barra lateral se pueden ordenar y ocultar en cada ordenador. Haz clic derecho en la barra, o mantén pulsada una pestaña, para abrir su menú: **Ocultar**, **Subir**, **Bajar**, las **Pestañas ocultas** (para abrir una sin ponerla en la barra), **Añadir pestaña**, **Personalizar la barra…** y **Restablecer la barra** (las pestañas como al instalar el programa). **Personalizar la barra** (también en [Opciones](opciones.md#general)) muestra todas las páginas en orden, cada una con sus flechas y el interruptor **En la barra**. Los cambios se ven al momento y se guardan en este ordenador, no en el show. Las pestañas solo cambian de orden con las flechas o con Subir y Bajar, nunca arrastrándolas.

- **Opciones** nunca se oculta: es el camino de vuelta a esta lista.
- Ocultar no es bloquear: una página oculta se sigue abriendo con su tecla F, un enlace de «Revisar» o un mapeo [«Ir a una pestaña»](mapeos.md#ir-a-una-pestaña), y lo mapeado sigue funcionando. Mientras está en pantalla, su pestaña se ve atenuada al final de la barra, y su menú tiene **Volver a la barra**. Para protegerla, bloquea su pantalla.
- **Páginas del SHOW en la barra**: una página del [SHOW](show.md#páginas) puede tener su propia pestaña. Fíjala con el clic derecho en su nombre › **«Fijar en la barra de pestañas»**, o desde **Añadir pestaña › Páginas del SHOW**. Sus pestañas van juntas al final, después de las del programa, y se guardan con el show, no en este ordenador: así las pestañas de siempre no cambian de sitio de un show a otro. **Subir** y **Bajar** las ordenan entre ellas; **Quitar de la barra** quita su pestaña, y la página sigue en el SHOW. En **Personalizar la barra** salen aparte, bajo «Páginas del SHOW».
- La pestaña **Show** (y **F2**) abre el SHOW en una página que no está fijada: la que se ve, o la última de ellas que viste (si todas están fijadas, el SHOW como está). Mientras se ve una página fijada, se ilumina su pestaña y no la de Show.
- **Añadir pestaña › Página nueva del SHOW** crea una página, la fija en la barra y la abre: **«Página en blanco»** (para montarla en el modo edición), **«Regidor»** (el reloj, una cuenta atrás, notas y lo que suena), **«Efectos especiales»** (armarlos, la parada de show y el fundido a negro, y un botón de flash para cada escena que dispara un efecto protegido), **«Mezclador»** (el mezclador en vivo, el gran master y los masters de los grupos) o **«Paletas»** (las paletas en botones grandes con los grupos de fixtures arriba, para ponerlas y quitarlas en directo; consulta [Paletas](show.md#paletas)).
- Con el Setup bloqueado, cambiar la barra (ocultar, añadir, mover, personalizar o restablecer) pide la contraseña. Fijar, quitar o mover una página del SHOW, o crear una, cambia el show: la pide también con la edición del SHOW bloqueada.
- **Ctrl+1** a **Ctrl+9** abren de la primera a la novena pestaña de la barra, en su orden, también las de las páginas del SHOW. Las teclas F abren siempre su página, esté donde esté su pestaña.
- Si las pestañas no caben, la barra se desplaza con la rueda o con el dedo. Cuando se mueve sola (abriste una página con una tecla, un enlace o un mapeo, o cambiaron sus pestañas), no hace caso a los toques durante medio segundo.
- Las páginas nuevas que traiga una actualización llegan ocultas, marcadas «Nueva» en el menú y en Personalizar la barra, como [Monitor](monitor.md) y [Plano](programar.md).

### La barra superior

![La barra superior con el piloto de salud: todo bien, y un error](img/piloto.png)

De izquierda a derecha:

- **El piloto de salud**: el icono del programa lleva un punto verde mientras todo va bien. Si algo falla, el nombre del programa se cambia por lo que pasa, en naranja (un aviso) o sobre fondo rojo (un error), también con el SHOW bloqueado. Haz clic para ver la lista y abrir la página donde se arregla (consulta [Piloto de salud](directo.md#piloto-de-salud)).
- **El show**: su nombre. Un punto **●** delante avisa de que hay cambios sin guardar; si el autoguardado está activo, se ve también la hora de la última copia de recuperación («copia de recuperación…»). Con la [segunda copia](opciones.md#segunda-copia), **«· sin segunda copia»** en naranja dice que el último Guardar todavía no está en su carpeta (el USB no está puesto); el piloto lo dice también.
- **Archivo**: «Nuevo show (Ctrl+N)», «Abrir (Ctrl+O)», la flecha **▾** con los shows recientes, las versiones anteriores del show, las copias de recuperación y los «Ejemplos», «Guardar (Ctrl+S)» y «Guardar como…» (Ctrl+Mayús+S).
- **El cubo**: el [visualizador 3D](opciones.md#visualizador-3d), solo si está en este ordenador (con el SHOW bloqueado no se ve). Lo abre con este show y le manda la salida DMX; conectado, se ve resaltado.
- **Ritmo**: **«GO»** y **«Stop»** cambian lo que hacen los botones de las escenas (en Directo, el SHOW, los mapeos y el móvil). Con **GO** encendido, pulsar una escena la lanza y las pulsaciones siguientes marcan su ritmo, sin pararla nunca; con **Stop** encendido, pulsar una escena la para. Siempre hay uno de los dos encendido, y el programa arranca en **GO** ([Directo](directo.md#ritmo-de-una-escena-con-pasos)). Cada botón de una escena con pasos, de una cuelist o de un FX en «BPM del show» que suena (en Directo, el SHOW, los playbacks y el móvil) lleva dentro una **barra partida en dos** que enciende un lado y luego el otro en cada paso (en un FX, en cada pulso): así ves el ritmo de cada una. Después, **«BeatGO»** (siguiente división de las escenas que van por BeatGO, también con la tecla G) y **«Pulso»**, que escucha la entrada de audio del ordenador (se elige en [Opciones](opciones.md#audio)): cada pico que pasa la línea del medidor mueve las escenas que van por Pulso. Arrastra la línea del medidor para cambiar el umbral. El tempo del show, el de los FX y las escenas en modo BPM, se cambia con un fader o un dial de BPM del [SHOW](show.md) o con los [mapeos](mapeos.md).
- **El candado**: bloquea pantallas para que nada cambie por error (consulta [Opciones](opciones.md#show-y-bloqueo)).
- **El escudo**: el [Modo show](directo.md#modo-show). Encendido (naranja), cerrar el programa o abrir otro show pide mantener pulsado un botón.
- **La diana**: el modo Mapear, para asignar controles MIDI, OSC o teclas (consulta [Mapeos](mapeos.md#modo-mapear)). Su piloto verde parpadea con cada mensaje que llega.
- **«N en marcha»**: cuántas escenas y efectos están sonando.
- **GM**: el gran master. Por debajo del 100 % se pone naranja. Con fixtures protegidos de él, un **ancla** al lado (consulta [Masters](directo.md#masters)).
- **«Armar efectos»**: solo si el show tiene efectos especiales protegidos (CO2, llamas, chispas, confeti). Los arma o los desarma; su flecha **▾** muestra los últimos disparos (consulta [Directo](directo.md#efectos-especiales-protegidos)).
- **«Blackout»** (Ctrl+B): saca todo a negro mientras está encendido. También desarma los efectos especiales.
- **«Parar todo»** (Esc): para todo lo que suena. El programador no se limpia. Las escenas que sujeta un fader del SHOW subido siguen: solo las para bajar ese fader. También desarma los efectos especiales, y durante 10 s se puede [recuperar lo que sonaba](directo.md#recuperar-lo-que-sonaba).
- **«?»**: abre este manual (F12).

En una ventana estrecha o una pantalla pequeña, la barra se compacta: el nombre del show se recorta (y lo que dice el piloto de salud, que con el SHOW bloqueado ocupa también el sitio de los botones de archivo: con el ratón encima se lee entero), «Guardar como…» queda como un icono, «N en marcha» se queda en el número y, en las más estrechas, «Blackout» y «Parar todo» quedan solo con su icono (con efectos especiales en el show, también «Armar efectos», por debajo de 1450 px de ancho). Pasa el ratón por encima de un icono para ver qué es. Si todo se ve pequeño o grande, cambia el **Tamaño de la interfaz** en [Opciones](opciones.md#general).

Al cerrar el programa, o al abrir o crear otro show, si hay cambios sin guardar se pregunta «¿Guardar los cambios?» con «Cancelar», «No guardar» y «Guardar»; con el [Modo show](directo.md#modo-show) puesto, antes hay que mantener pulsado un botón. Al cerrar, el programa desarma los efectos especiales, suelta los canales aparcados, para todas las escenas, los playbacks y el programador, y deja que las salidas envíen el escenario en reposo: muchos aparatos se quedan con lo último que recibieron.

Si el show que abres usa archivos que no están (sus sonidos, vídeos o imágenes; por ejemplo, un show traído de otro ordenador), se avisa con la lista. El show funciona sin ellos. Con **«Buscar en una carpeta…»** eliges la carpeta donde están: se buscan por su nombre, también en sus subcarpetas, y el show pasa a usarlos (guárdalo para conservarlo así).

Las definiciones de los fixtures viajan dentro del show: un show traído de otro ordenador tiene sus fixtures aunque tu biblioteca no los tenga. Si falta alguna (un show guardado con una versión anterior o con QLC+), un aviso lo dice al abrir el show (el de la [revisión del montaje](patch.md#revisar-el-montaje), si son de varios canales), y en el Patch la etiqueta **«Faltan definiciones»** los muestra (consulta [Fixtures](fixtures.md#los-fixtures-viajan-con-el-show)).

> **Consejo:** si el programa se cerró de forma inesperada, al volver a abrirlo dice cómo se cerró y te ofrece **«Volver a lo que sonaba»** y los cambios sin guardar; el escenario se queda en reposo hasta que eliges (consulta [Tras un cierre inesperado](directo.md#tras-un-cierre-inesperado)).

## Cómo está organizado este manual

Empieza por **Primeros pasos** si es la primera vez. El resto de páginas explican cada página del programa y se pueden leer en cualquier orden.

1. [Primeros pasos](primeros-pasos.md): una primera sesión completa, del patch a guardar el show.
2. [Directo](directo.md): grupos, exclusiva o mezcla, crossfade, masters, liberaciones, flash, mezclador y la seguridad en el directo (Modo show, efectos especiales protegidos, parada de show, recuperar lo que sonaba y fundido a negro).
3. [Show](show.md): la pantalla táctil, sus secciones, botones, faders, diales, rueda de color, rejilla XY, edición y bloqueo.
4. [Playbacks](playbacks.md): páginas de playbacks, GO, Pausa/Atrás, Flash, niveles, grabar en un playback y controladores APC.
5. [Programar](programar.md): selección, grupos, plano 2D, dimmer, color, posición, features, faders, paletas, FX, abanico, ciego, resaltar y localizar, línea de comandos, grabar y actualizar.
6. [Escenas](escenas.md): todos los tipos de escena, super escenas, cuelists con tracking, carpetas, importar y exportar.
7. [Patch](patch.md): añadir fixtures, direcciones, universos, números, grupos de fixtures, plano 2D, límites, matrices LED, importar de otro show, efectos especiales protegidos, aparcar canales y revisar el montaje.
8. [Fixtures](fixtures.md): la biblioteca, los fixtures que viajan con el show, el creador de fixtures, la Open Fixture Library, GDTF-Share, GDTF y tus fixtures.
9. [Salidas](salidas.md): universos, interfaces DMX USB, Art-Net y sACN, y el monitor de niveles DMX.
10. [Mapeos](mapeos.md): MIDI, OSC, entrada DMX y teclado, el modo Mapear y las plantillas para Akai APC y SMC-PAD.
11. [Monitor](monitor.md): los niveles DMX de salida con los nombres de los fixtures y los canales aparcados, lo que suena y lo que entra de los controladores.
12. [Opciones](opciones.md): idioma, tema, tamaño, arranque, bloqueo, seguridad en el directo, autoguardado y cierres inesperados, versiones y segunda copia, prioridades, control remoto, biblioteca, actualizaciones.
13. [Control remoto](remoto.md): el SHOW en el móvil o la tablet.
14. [Atajos de teclado](atajos.md): todas las teclas y combinaciones.

## Palabras que verás a menudo

- **Fixture**: cada aparato de luz patcheado (un PAR, una cabeza móvil, una tira LED…).
- **Universo**: 512 canales DMX. Cada universo sale por una interfaz.
- **Programador**: donde das valores a los fixtures seleccionados. Lo que hay en el programador manda sobre todo hasta que lo limpias.
- **Escena**: lo que grabas para reproducirlo después. Hay varios tipos: estática, pasos, FX, super escena, cuelist… (consulta [Escenas](escenas.md)).
- **Grupo**: una columna de escenas en Directo. En un grupo exclusivo solo suena una escena a la vez.
- **Grupo de fixtures**: un conjunto de fixtures para seleccionarlos de golpe (se crean en [Patch](patch.md#grupos-de-fixtures)).
- **Cuelist**: una lista de cues que avanzan con GO. Cada cue guarda solo lo que cambia.
- **Playback**: un fader con sus botones (GO, Pausa/Atrás, Flash) que reproduce una cuelist o una escena.
- **Paleta**: un valor guardado (un color, una posición…) que las escenas siguen por referencia: si cambias la paleta, cambian las escenas que la usan.
- **Prioridad**: de 0 a 10. Si dos escenas controlan el mismo canal, gana la de mayor prioridad.
- **SHOW**: la pantalla de operación que montas tú.
- **Efecto especial protegido**: una máquina de CO2, de llamas, de chispas o de confeti que solo dispara con los efectos armados (consulta [Directo](directo.md#efectos-especiales-protegidos)).
- **Aparcar**: dejar canales con un valor fijo en la salida, por encima de todo lo demás (consulta [Patch](patch.md#aparcar-canales)).
