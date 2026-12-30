# Show

![La página Show](img/show.png)

La página **Show** (F2) es tu pantalla de operación: la montas tú, a tu medida, con botones, faders, diales, grupos, playbacks, reloj, notas… Está pensada para pantallas táctiles, para dejarla a pantalla completa durante el show y para usarla también desde el móvil con el [control remoto](remoto.md). Se guarda con el show.

Un SHOW tiene **páginas**. Cada página está hecha de **secciones** que llenan la pantalla. Cada sección se puede dividir en dos mitades, lado a lado o una encima de otra, tantas veces como quieras, y cada sección muestra una cosa: una tabla de botones, una tabla de faders, un grupo, un reloj…

## Empezar

Con un show nuevo la página está vacía y ofrece dos botones:

- **«Página nueva»**: crea una página con una tabla de botones y entra en el modo edición.
- **«Partir de mis grupos»**: crea la página «Grupos» con todos tus grupos de Directo arriba y, abajo, una tabla de faders «Masters» (el gran master y los masters de los primeros grupos), una sección de Ritmo y un reloj. Solo aparece si ya tienes grupos.

## El modo edición

Pulsa **«Editar»** para montar la pantalla y **«Hecho»** para volver a usarla. En el modo edición:

- Haz clic en una sección para **seleccionarla** (en una tabla, en una de sus celdas o en su etiqueta de arriba a la derecha). Sus propiedades aparecen en el panel **«Propiedades»** de la derecha.
- Al pasar el ratón por una sección, y en la seleccionada, aparece arriba a la derecha una etiqueta con su tipo y tres botones: **dividir en dos mitades lado a lado**, **dividir una encima de otra** y **quitar esta sección** (en una sección con título, están en su barra de título). Los mismos están en las propiedades: «Lado a lado», «Una encima» y «Quitar sección».
- Las secciones conservan su altura: no ganan una barra al editar. Con el panel de propiedades, solo se estrechan hasta el ancho en que sus tablas caben sin desplazarse; si así no caben, la página se desplaza a los lados con la barra de abajo (como mucho, es tan ancha como sin el panel).
- Arrastra el **separador** entre dos mitades para cambiar su tamaño. Se ajusta solo a cuartos, tercios y mitades.
- Una sección **«Vacía»** muestra botones con todos los tipos: haz clic en uno para elegir qué muestra. Si la sección es pequeña y no caben, queda un solo botón, **«Qué muestra ▾»**, con la lista.
- Las flechas **Deshacer** y **Rehacer**, junto a «Hecho» (también **Ctrl+Z** y **Ctrl+Y**), deshacen y rehacen los cambios de las páginas. Una página o una sección eliminada vuelve a su sitio con sus controles. Al pasar el ratón dicen qué deshacen; varios cambios seguidos cuentan como uno. Empiezan de nuevo al abrir un show, al eliminar una escena o un grupo de fixtures y al mover o eliminar una página de playbacks.

### Tipos de sección

| Tipo | Qué muestra |
|---|---|
| **Botones** | Una tabla de botones (columnas × filas). |
| **Faders** | Una fila de faders. |
| **Un grupo** | Un grupo de Directo con botones grandes. |
| **Todos los grupos** | Todos los grupos de Directo, uno al lado de otro. |
| **Playbacks** | Los playbacks de la página Playbacks, con su GO, sus botones y su fader. |
| **Mezclador en vivo** | El [mezclador](directo.md#mezclador) de Directo. |
| **Reloj** | La hora, con segundos y fecha opcionales. |
| **Temporizador** | Un cronómetro o una cuenta atrás. |
| **Ritmo: GO y Stop** | **GO** y **Stop** grandes, como los de la barra superior (cambian lo que hacen los botones de las escenas), y **BeatGO**. Si la sección es alta, también el tempo del show, con **−** y **+** para corregirlo una décima de BPM, **Tap** (late a tempo) y **Al 1**. Con más altura, el [origen del tempo](opciones.md#audio), **Fijar**, **÷2**, **×2** y **+½** (mueve el pulso medio tiempo). Si algún mapeo sigue [la música](mapeos.md#la-música), **La música mueve las luces** la enciende y la apaga. Los botones de escenas con pasos, cuelists o FX en «BPM del show» llevan dentro su barra del ritmo. |
| **Notas** | Un texto tuyo, del tamaño que quieras. |
| **Sonando ahora** | Lo que está sonando, con un botón para pararlo. |
| **Diales y ruedas** | Una tabla de diales o ruedas sin fin. |
| **Rueda de color** | Una rueda para dar color a un grupo de fixtures. |
| **Rejilla XY (pan y tilt)** | Un área para mover cabezas móviles. |
| **Paletas** | Las paletas de Programar en botones grandes, por clase, con los grupos de fixtures arriba: cada botón pone o quita su paleta en el grupo elegido. |
| **Imagen** | Una imagen (un logo, un plano…). |
| **Niveles DMX** | Los 512 canales de un universo, en vivo. |
| **Vacía** | Nada (en el modo edición, la lista de tipos). |

### Propiedades de la sección

Según el tipo, el panel de propiedades muestra:

- **Muestra**: el tipo de sección.
- **Título**: el texto de su barra de título. Sin título, la sección no tiene barra, tampoco en el modo edición.
- **Fondo**: el color de fondo de la sección, entre los mismos colores que los botones, o **∅** (el del tema). Se ve como un tinte, al editar, al tocar y en el móvil, y el texto de encima sigue leyéndose.
- **Color de todos los botones** (de todos los faders, de todos los diales): les pone ese color a todos los de la tabla de una vez. Las celdas vacías siguen vacías.
- **Columnas** y **Filas**: el tamaño de la tabla (hasta 32). Los botones, faders y diales llenan sus celdas. En una sección demasiado pequeña para su tabla, las celdas no se encogen más de lo que se puede leer y pulsar: la tabla se desplaza (con la rueda o arrastrando).
- **Llenar con las escenas de un grupo** (botones): pone de una vez un botón por cada escena de ese grupo.
- **Grupo** (un grupo): cuál muestra.
- **Fixtures** (rueda de color y rejilla XY): sobre qué grupo de fixtures actúan, o «Todas las fixtures con color» / «Todas las cabezas móviles».
- **Clase**, **Grupo al empezar** y **Columnas** (paletas): qué paletas muestra («Todas las clases» o una sola), en qué grupo van al abrir el show («Sus propias fixtures» o un grupo de fixtures) y cuántos botones caben en cada fila.
- **Fundido de entrada** y **Fundido de salida** (paletas): lo que tarda la paleta en llegar al ponerla y en irse al quitarla. Con 0, al momento.
- **Imagen** (imagen): el archivo, y «Imagen entera» o «Llenar la sección».
- **Segundos** y **Fecha** (reloj).
- **Cuenta** (temporizador): «Hacia arriba (cronómetro)» o «Hacia abajo (cuenta atrás)», con sus **Minutos**.
- **Texto** y **Tamaño** (notas).
- **Universo** (niveles DMX).
- **Página de playbacks**, **Playbacks** y **Primer playback** (playbacks): consulta [Playbacks en el SHOW](show.md#playbacks-en-el-show).

## Botones

1. Selecciona una sección de botones y haz clic en una celda vacía (la del **+**).
2. Pulsa **«Añadir un botón aquí»**.
3. Elige su **Acción** y lo que necesite (la escena, el grupo, la paleta…).

La forma más rápida de llenar una tabla es **arrastrar escenas** desde la lista que hay bajo las propiedades («Arrastra una escena a una celda:») hasta las celdas: cada escena se convierte en un botón que la lanza.

### Acciones de un botón

| Acción | Qué hace |
|---|---|
| **Reproducir una escena** | Lanza la escena en su grupo (o sola, si no está en ningún grupo). Pulsado varias veces seguidas, marca el [ritmo](directo.md#ritmo-de-una-escena-con-pasos) de una escena con pasos, de una cuelist o de una escena FX con FX en «BPM del show». Con **Stop** en la barra superior, la para. **«Macro FX en un grupo…»** crea la escena en el momento con una [macro FX](programar.md#macros-fx) en el grupo de fixtures que elijas. |
| **Siguiente escena de un grupo** / **Escena anterior de un grupo** | En un grupo, o en «Todos los grupos». |
| **Liberar un grupo** | Un grupo, o todos. |
| **Blackout** | Activa o quita el blackout. |
| **Parar todo** | Como el botón de la barra superior. |
| **Tap tempo** | Marca el tempo del show (el de los FX y las escenas en modo BPM), con sus decimales: cuantas más pulsaciones seguidas (hasta 17), más exacto; una muy lejos de ese ritmo no lo cambia, y dos seguidas así que coinciden marcan un tempo nuevo. Cada pulsación es un pulso: los FX en «BPM del show» y los chases vuelven a caer en él, también al mismo tempo. |
| **Al 1 (los FX en BPM empiezan de nuevo)** | Púlsalo en el primer tiempo del compás: todos los FX en «BPM del show» vuelven a empezar a la vez en ese pulso, y desde ahí cuentan sus vueltas. El tempo no cambia. Los chases y las cuelists solo caen en el pulso, como con **Tap tempo**. |
| **BeatGO (siguiente división)** | Como el botón BeatGO de la barra superior. |
| **Una paleta** | Pone la paleta en los fixtures con los que se grabó («Sus propias fixtures») o en un grupo de fixtures, como una edición en vivo del programador: va por encima de las escenas hasta que vuelves a pulsar. Con **«Fundido de entrada»** y **«Fundido de salida»**, llega y se va en ese tiempo. |
| **GO de cuelist** / **Atrás de cuelist** / **Liberar una cuelist** | Sobre la cuelist que elijas en **Cuelist**. |
| **Ir a una cue…** | Salta a la **Cue** que elijas de esa cuelist. |
| **Armar efectos** | Arma o desarma los [efectos especiales protegidos](directo.md#efectos-especiales-protegidos). Encendido mientras están armados. Por defecto, rojo y con una llama. |
| **Parada de show (mantener 1 s)** | Mantenlo pulsado un segundo para poner la [parada de show](directo.md#parada-de-show), y otra vez para quitarla; mientras lo mantienes, una tira se llena en su borde inferior. Encendido mientras está puesta. Por defecto, amarillo y con una mano. |
| **Recuperar lo que sonaba** | Durante 10 s después de «Parar todo» o «Liberar grupos» (todos los grupos, no uno solo), vuelve a lanzar lo que pararon ([Recuperar lo que sonaba](directo.md#recuperar-lo-que-sonaba)). Tras un cierre inesperado, también vuelve a lo que sonaba antes del cierre ([Tras un cierre inesperado](directo.md#tras-un-cierre-inesperado)). Encendido mientras se puede. Con una flecha de deshacer. |
| **Fundido a negro** | Baja la luz en su **Tiempo** (de 0,1 a 60 s; 3 s por defecto) y luego pone el Blackout ([Fundido a negro](directo.md#fundido-a-negro)). Encendido, con una tira, mientras funde. Con una luna. |
| **Enviar OSC** / **Enviar MIDI** | Manda un mensaje a otro programa, como el de vídeo ([Enviar OSC y MIDI](mapeos.md#enviar-osc-y-midi)). |

Un botón traído de otra página con Alt+clic muestra «Un control de otra página» y debajo lo que hace («Hace: …»).

**Clic derecho** en un botón: para lo que lanza, también con **GO** en la barra superior (con GO, pulsar una escena que suena no la para). Su escena se para; los de siguiente, anterior y liberar liberan su grupo; los de una cuelist o un playback lo liberan; el de una paleta la quita. Una escena que sujeta un fader subido sigue: solo la para su fader. El de «Armar efectos» los desarma. Los demás (blackout, parar todo, tap, BeatGO, parada de show, recuperar y fundido a negro) no hacen nada. En una pantalla táctil, usa **Stop** de la barra superior.

### Opciones de un botón

- **Etiqueta**: su texto. Vacía («Automática»), muestra el nombre de la escena, de la paleta o de la acción.
- **Comportamiento** (escena, blackout y paleta): **«Alternar: encender / apagar»** o **«Flash: mientras se pulsa»**. Los botones flash llevan un rayo en la esquina. En una escena, en lugar de «Alternar» pone **«Pulsar: según GO / Stop»**: la lanza o la para según **GO** y **Stop** de la barra superior. En «Armar efectos»: **«Alternar: armar / desarmar»**, **«Armar»** o **«Desarmar»** (este se llama «Desarmar efectos» y lleva el icono de apagar).
- **Tecla**: una tecla del teclado que lo pulsa mientras estás en la página Show. La letra se ve en la esquina del botón. En un botón «Parada de show», mantén la tecla un segundo.
- **Color**, **Icono** e **Imagen** de fondo (la imagen se ve atenuada mientras el botón está apagado).

Su color va en una franja arriba (la quinta parte del botón); encendido, se rellena entero con él. Los colores son vivos y bien distintos, también en el móvil. Un pad de una Akai APC aprendido desde el botón se enciende con su color y lo sigue (consulta [Los colores del SHOW en los pads](mapeos.md#los-colores-del-show-en-los-pads)).

### Mover y quitar

En el modo edición, arrastra un botón, fader o dial a otra celda, también de otra sección, para moverlo. Los mapeos de un fader o un dial van con él. **Ctrl+C** y **Ctrl+V** (o «Copiar» y «Pegar» en las propiedades) lo copian en otra celda, también de otra página. Para quitarlo, selecciónalo y pulsa **Supr** (o «Quitar el botón» / «Quitar el fader» en las propiedades). **Esc** quita la selección.

## Faders

Un fader del SHOW puede controlar **varias cosas a la vez**. En sus propiedades, bajo **Controla**, cada elemento es una de estas:

| Elemento | Qué hace el fader |
|---|---|
| **Lanzar una escena (su intensidad)** | Al subir desde 0, la escena arranca en su grupo; al bajar a 0, se para; entre medias es su intensidad. El fader suma su escena: no quita ninguna otra (ni las de su grupo, aunque sea exclusivo, ni las que pararía su modo «Al empezar, libera»), ni otro fader le quita la suya, así que puedes subir varios a la vez. Mientras está subido, nada más la para: ni los botones del grupo, ni el suyo, ni «Liberar grupos», ni «Parar todo»; solo bajarlo del todo (al cerrar o cambiar de show, también se para). En los canales que comparten, con la misma prioridad, la intensidad es la más alta y lo demás (color, posición…) lo da la última que subiste; al bajarla, vuelve la otra. Con distinta prioridad, manda la mayor ([Prioridades](directo.md#prioridades)). |
| **Dimmer de una escena (sin lanzarla)** | Atenúa la escena la lance quien la lance (su grupo, un playback, un botón, una super escena). No la lanza ni la para. Su nivel se guarda con el show y dura mientras haya un fader o dial de dimmer en esa escena: si lo quitas, la escena vuelve al 100 %. |
| **Master de un grupo** | El master de ese grupo de Directo. |
| **Gran master** | El GM de la barra superior. |
| **Dimmer de fixtures** | El dimmer del mezclador de todos los fixtures o de un grupo de fixtures. |
| **Velocidad de movimiento de las cabezas móviles** | La velocidad de lo que mueve las cabezas móviles (todas o las de un grupo): sus FX de pan/tilt, los del programador y los pasos que las mueven. Abajo ×0,1, en medio la normal (×1), arriba ×10; el fader muestra el multiplicador y un doble clic lo devuelve a ×1. Un FX de pan/tilt y de color solo cambia la velocidad del movimiento (y de lo enlazado a él, que va sobre su reloj); una cuelist, la de sus FX. El canal de velocidad de los motores no se toca. |
| **Velocidad de una escena** | La velocidad en vivo de esa escena (×0,1 a ×10, como la de movimiento). |
| **Tamaño del FX de una escena** / **Fase del FX de una escena** | El tamaño en vivo de los FX de esa escena (0–200 %, 100 % en medio; un doble clic vuelve a 100 %) y su fase (0–359°). En un grupo de Directo son los de sus propiedades y se guardan con el show; en una escena sin grupo, no se guardan. |
| **Lanzar una escena (su velocidad)** | Como «Lanzar una escena (su intensidad)», pero el fader es su velocidad: abajo del todo la escena está parada; al subirlo, arranca en su grupo y el recorrido es su velocidad, ×0,1 justo encima de abajo, ×1 en medio y ×10 arriba. El texto dice «Parada» mientras no suena, y el fader sigue a la escena si la paran o la lanzan desde otro sitio. La velocidad es solo de esa vez: al pararse, la escena vuelve a la que tenía (la de Directo no cambia). Un doble clic la pone a ×1 (y la lanza si estaba parada). Como el de intensidad, suma su escena a su grupo y la sujeta: varios a la vez suenan juntos (también varias escenas de un mismo grupo exclusivo en un fader), y solo bajarlo del todo la para. |
| **BPM** | El tempo del show, de 20 a 300. Cambia sin saltos: el pulso sigue desde donde va. |
| **Velocidad de las cues (todas las cuelists)** | La [velocidad de todas las cuelists](playbacks.md#velocidad-de-las-cues): sus fundidos (también los que están en curso), retardos, Seguir y Esperar. De ×0,1 a ×10, como la de movimiento. No se guarda con el show. |

La diferencia entre los dos de escena: **«Lanzar una escena (su intensidad)»** es la escena misma, y la arranca y la para; **«Dimmer de una escena (sin lanzarla)»** solo la atenúa, también cuando la lanzan desde otro sitio. Se pueden usar a la vez: con el dimmer al 50 % y el fader que la lanza al 80 %, la escena sale al 40 %.

Pulsa **«Añadir otro elemento»** para sumar otro y el icono de la papelera para quitarlo. Si arrastras una escena a una celda de faders, se crea un fader que la lanza.

Con **Rango**, **De** … **a** … (de 0 a 100 %), el recorrido del fader cubre solo esa parte de lo que mueve, en todos sus elementos. Por ejemplo, la velocidad de una escena de 20 a 80 %, o un dimmer de 0 a 60 % para que no pase de ahí. Con «De» mayor que «a», o con **«Invertir»**, el fader va al revés. Un fader que lanza una escena la para en el extremo donde el valor es más bajo (abajo del todo; arriba del todo si está invertido), aunque «De» no sea 0.

El texto del fader muestra el valor real (el %, el BPM o, si solo controla velocidades, el multiplicador ×), no dónde está el fader. Si otro control lleva el valor fuera del rango, el fader se queda en el extremo. Un fader que solo controla velocidades (de movimiento, de escenas o de las cues, una o varias) vuelve a ×1 con un doble clic.

Debajo de cada fader hay un botón **«Flash»**: lo lleva arriba del todo de su recorrido mientras lo pulsas y, al soltar, devuelve exactamente lo que había. Se quita o se pone con el interruptor «Botón flash: al máximo mientras se pulsa» de sus propiedades. En el fader A/B de un playback, el Flash es el del playback: lo pone a tope mientras lo pulsas, con su ataque y su caída, sin mover el fundido cruzado ni pasar a otra cue (ver [El flash](playbacks.md#el-flash)).

> **Consejo:** un fader con «Master de un grupo» de tus washes y «Dimmer de fixtures» de los PAR del público te da un solo fader para bajar todo el frontal.

## Diales y ruedas

Los diales controlan lo mismo que los faders (la tabla de arriba), con el mismo **Rango**. Cada dial puede ser:

- Un **dial**: recorre todo su rango en tres cuartos de vuelta. Doble clic lo lleva al principio de su recorrido (el valor de «De», o el de «a» si está invertido); si controla el BPM, a 90, o al extremo del rango más cercano si 90 queda fuera; si solo controla velocidades, a ×1.
- Una **rueda incremental** («Rueda incremental: gira sin fin y cada muesca suma o resta un paso»): gira sin fin, y cada muesca suma o resta el **Paso** (de 1 a 25 %) a donde esté el valor. El paso es un % del valor, no del recorrido, y la rueda no sale del rango; al girarla hacia arriba con la escena parada, la arranca en «De». El arco de alrededor muestra el nivel.

Para girarlos, arrastra alrededor del centro con el ratón o el dedo, o arriba y abajo cerca del centro. Cada paso de la rueda del ratón lo gira un poco (en una rueda incremental, una muesca).

## Rueda de color y rejilla XY

- **Rueda de color**: toca la rueda para dar tono y saturación (blanco en el centro) a los fixtures de la sección, o pulsa una de las muestras de abajo.
- **Rejilla XY (pan y tilt)**: arrastra el punto para mover las cabezas. **«Centro»** las lleva al centro.

Las dos actúan como una edición en vivo del programador: van por encima de las escenas hasta que pulsas **«Liberar»**, y entonces las escenas vuelven a dar el color o la posición. Como el programador, dejan fuera los [efectos especiales protegidos](programar.md#efectos-especiales-protegidos) de un grupo mezclado; en un grupo solo de ellos, los valores quedan en el programador, pero no salen. Lo mismo hacen las paletas «Todo» en un grupo.

## Paletas

La sección **Paletas** pone y quita en directo las [paletas](programar.md#paletas) de Programar: no cambia la selección ni graba nada (grabar y actualizar siguen en Programar).

- Arriba, los grupos: **«Sus propias fixtures»** (cada paleta en los fixtures con los que se grabó) y tus [grupos de fixtures](patch.md#grupos-de-fixtures). Toca uno para elegirlo y se ilumina. Cambiar de grupo no quita nada: los botones muestran lo que está puesto en el grupo elegido.
- Debajo, las paletas en botones grandes con su color, por clase (**Intensidad**, **Posición**, **Color**, **Haz** y **Todo**, cada una con su título), o solo las de la **Clase** elegida. Un toque pone la paleta en el grupo elegido y el botón se enciende; otro toque, o el clic derecho, la quita y las escenas vuelven a dar esos canales. Otra paleta de la misma clase en ese grupo ocupa su lugar.
- Una paleta que no va en ningún fixture del grupo sale atenuada y no se puede pulsar.
- **«Quitar todas»** quita del grupo elegido todas las paletas de la sección.

Hace lo mismo que un botón «Una paleta»: una edición en vivo del programador, por encima de las escenas, que se ve en Programar y que «Grabar» incluye. «Restablecer todo» de Programar la quita, y también una escena que empieza en esos canales, según la opción [«Al lanzar una escena, las ediciones en vivo»](opciones.md#reproducción); «Parar todo», «Liberar grupos» y el Blackout no. Con «Limpiar el programador después de grabar» (activada de serie), grabar o actualizar en Programar también la quita, igual que cargar una escena o una cue para editarla; con «Ciego» activo, el botón se enciende pero la paleta no sale a las luces hasta que lo desactivas. La primera vez que pones una paleta en fixtures con los que no se grabó, les da su sitio en el abanico, y eso se guarda con el show.

El grupo elegido es el mismo en el ordenador y en los móviles y no se guarda: al abrir el show vuelve a su **«Grupo al empezar»**. La sección funciona también con el SHOW bloqueado y en el [control remoto](remoto.md). En el modo Mapear, una paleta se asigna a un pad sobre el grupo elegido en ese momento, y el mapeo se queda con ese grupo.

## Grupos y mezclador

Las secciones **Un grupo** y **Todos los grupos** muestran las columnas de [Directo](directo.md) con botones grandes, su anterior/siguiente, su botón de liberar y su master, sin opciones de edición. **Mezclador en vivo** muestra las tiras del mezclador ajustadas al ancho.

Los grupos también se **pliegan** aquí, con la flecha junto a su nombre: en **Todos los grupos**, el grupo queda en una tira estrecha y los demás se reparten el ancho; una sección **Un grupo** que ocupa una mitad de la página se pliega a su tira (o a su cabecera, si las mitades van una encima de otra) y la otra mitad crece. Sus escenas siguen sonando y se guarda con la página (es independiente del plegado de Directo). En un SHOW bloqueado no se pliega.

## Playbacks en el SHOW

La sección **Playbacks** muestra tiras iguales a las de la página [Playbacks](playbacks.md):

- **Página de playbacks**: **«Seguir la página actual»** (la barra de título muestra ◀ el nombre de la página ▶ para cambiarla) o una página fija.
- **Playbacks**: cuántos se ven (hasta 20) y **Primer playback**: desde cuál.
- Tres interruptores para mostrar u ocultar el **segundo botón (Pausa / Atrás)**, el **tercer botón (Flash)** y **la cue que suena y la siguiente**.

En el modo edición, suelta una escena sobre una tira para ponerla en ese playback.

## Utilidades

- **Reloj**: hora y fecha del ordenador.
- **Temporizador**: **«Iniciar»** / **«Pausa»** y **«Reiniciar»**. En cuenta atrás se pone naranja en el último minuto y rojo al llegar a cero. Sigue contando aunque cambies de página. El [control remoto](remoto.md) muestra el mismo temporizador. Al abrir otro show, vuelve a cero.
- **Ritmo**: **GO**, **Stop** y **BeatGO**.
- **Notas**: el texto que escribas en sus propiedades (la escaleta, avisos para el operador…).
- **Sonando ahora**: lo que suena, con el botón de parar al lado de cada escena.
- **Niveles DMX**: una cuadrícula con los 512 canales del universo elegido. El [control remoto](remoto.md) también la muestra.
- **Imagen**: entera o llenando la sección.

## Páginas

- En el modo edición, **«+ Página»** añade una página.
- Haz clic en el nombre de una página para verla. Las pestañas de página se ven si hay más de una. Si no caben todas, la rueda del ratón sobre ellas las desplaza.
- En el modo edición, doble clic en una pestaña la renombra; clic derecho abre **«Renombrar…»**, **«Mover a la izquierda»**, **«Mover a la derecha»** y **«Eliminar la página…»**. Al eliminar se avisa de cuántas secciones y controles se van con ella (y, si está fijada en la barra de pestañas, de que su pestaña sale también); **Ctrl+Z** la recupera.
- El clic derecho en su nombre, también fuera del modo edición, tiene **«Fijar en la barra de pestañas»**: la página gana su propia pestaña en la [barra lateral](index.md#la-barra-de-pestañas), después de las del programa, y eso se guarda con el show. Una página fijada lleva un ancla junto a su nombre; **«Quitar de la barra de pestañas»** la quita. Con el SHOW bloqueado no hay menú.
- Cada página tiene un identificador propio: su pestaña y sus mapeos [«Página del SHOW»](mapeos.md#página-del-show) la siguen aunque la muevas o la renombres. Una versión anterior del programa abre el show sin las páginas fijadas en la barra; si lo guarda, esos mapeos se quedan sin página.

## Llevar cualquier control al SHOW

**Alt+clic** en casi cualquier control del programa lo copia a la página del SHOW que tengas abierta: una escena de Directo, el master de un grupo, un botón del mezclador, el gran master, el blackout, «Armar efectos», una paleta de Programar, los botones y el fader de un playback… El programa avisa «Añadido al SHOW, página «…»».

El control nuevo va a la primera celda libre de una tabla de botones o de faders de esa página. Si no hay ninguna, una sección vacía se convierte en una (con el título «Touch»), o se divide la última sección.

## Pantalla completa y bloqueo

- **«Pantalla completa»** (F11) y **«Salir de pantalla completa»**.
- **«Bloquear»**: oculta la barra lateral y deja solo el SHOW, sin edición ni navegación. Para salir, **mantén pulsado «Desbloquear»** (una barra se llena bajo el botón). Si hay contraseña de bloqueo, la pide. Bloquear pone también el [Modo show](directo.md#modo-show).

### En otra ventana

Con dos pantallas, una página en vivo puede ir en la segunda mientras la ventana principal sigue en Programar, Escenas o Patch. Pulsa en la página Show el botón de las **dos ventanas**, o haz clic derecho en la pestaña Show, Directo, Playbacks, Monitor o en una página del SHOW fijada en la barra y elige **«Abrir en otra ventana»**.

- Los botones de arriba eligen lo que muestra: Directo, Show, Playbacks, Monitor o el **plano del escenario** tal como suena. El SHOW tiene ahí su propia página; se usa, pero no se edita.
- **«Blackout»** y **«Parar todo»** están también ahí, y **Esc** lo para todo desde las dos ventanas. **F11** la pone a pantalla completa.
- El programa recuerda su pantalla, su tamaño y lo que mostraba. Si estaba abierta al cerrar el programa, se abre sola la próxima vez.
- Con el SHOW bloqueado, esa ventana no se cierra ni cambia de vista: muestra el SHOW, o Monitor o el plano si estaban puestos.
- Los avisos del programa salen solo en la ventana principal.

### Bloqueo y modo quiosco

- En Opciones › «SHOW y bloqueo», **«Abrir el SHOW a pantalla completa al arrancar»** abre directamente el SHOW. Con **«…y bloqueado»**, además arranca bloqueado: solo el SHOW, como un quiosco.
- Si bloqueas la **«Edición del SHOW»** con el candado de la barra superior, el botón «Editar» desaparece: las páginas se usan, pero no se cambian.

Consulta [Opciones](opciones.md#show-y-bloqueo).

## Teclas, mapeos y remoto

- Las **teclas** de los botones solo funcionan en la página Show. Por eso, en esta página la tecla G no hace BeatGO.
- En el modo Mapear, los botones y los faders del SHOW se pueden asignar a un controlador; un control MIDI puede mover un fader del SHOW entero, con todos sus elementos (consulta [Mapeos](mapeos.md)).
- Un mapeo [«Página del SHOW»](mapeos.md#página-del-show) (una página, la siguiente o la anterior) cambia de página desde un pad o una tecla, también con el SHOW bloqueado.
- Las páginas del SHOW se ven y se usan en el móvil o la tablet con el [control remoto](remoto.md).
