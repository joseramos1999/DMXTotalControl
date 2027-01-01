# Programar

![La página Programar](img/programar.png)

**Programar** (F3) es el programador: seleccionas fixtures, les das dimmer, color, posición, gobos o cualquier otro canal, les pones FX y paletas, y lo grabas como escena, cuelist o cue.

Lo que pones en el programador **sale al momento y manda sobre todo** (escenas, grupos y playbacks) hasta que lo limpias. El subtítulo de la página te lo recuerda: «N canales en el programador: mandan sobre los playbacks hasta limpiarlos».

La página tiene, de arriba abajo: la cabecera con sus botones, la [línea de comandos](programar.md#línea-de-comandos), el panel de **fixtures** a la izquierda y, a la derecha, el panel **Rápido** y el panel de **Features / Faders / Paletas / FX**.

## La cabecera

- **«Beam on»**: dimmer al máximo y shutter abierto en la selección.
- **«Beam off»**: dimmer a cero en la selección.
- **«Centrar»**: pan y tilt al centro.
- **«Ciego»**: consulta [Ciego](programar.md#ciego).
- **«Tiempo»**: lo que tardan en llegar las paletas, las muestras de color, los botones de porcentaje, **«Beam on»**, **«Centrar»**, **«Follow»** y los de restablecer, en vez de saltar. Vale para el dimmer, el color, pan y tilt, el zoom, el iris y el foco; los gobos, las ruedas y el shutter cambian al empezar (al restablecer, al terminar), y lo que mueves a mano va siempre al momento. Se queda puesto hasta que lo cambias (con 0, al momento) y al abrir un show empieza en 0.
- **«Restablecer todo»**: libera todas las ediciones en vivo (valores y FX). Las escenas vuelven a verse.
- **«Restablecer selección»**: libera solo las de los fixtures seleccionados.
- **«Aparcar»**: aparca en la salida los valores del programador de los fixtures seleccionados (consulta [Aparcar](programar.md#aparcar)).
- **«Snapshot»**, **«Actualizar…»** y **«Grabar…»**: consulta [Grabar](programar.md#grabar).

En una ventana estrecha algunos botones muestran solo su icono; al pasar el ratón se ve su nombre.

## Seleccionar fixtures

El panel **«Fixtures (N sel.)»** muestra una ficha por fixture con su nombre, su número (para la línea de comandos), su dirección (universo.dirección) y el icono de lo que es, en el color de su tipo, como en el plano (al pasar el ratón se lee su tipo). Una ficha seleccionada lleva arriba a la izquierda su número de orden.

- **Clic** en una ficha: selecciona solo esa.
- **Ctrl+clic**: la añade o la quita de la selección; **Alt+clic**: la quita. **Mayús+clic**: selecciona todas las fichas desde la última que pulsaste hasta esa (en ese sentido, que es el orden de la selección); **Ctrl+Mayús+clic** las añade.
- **«+ Sumar»** y **«− Quitar»**, al principio de la fila de botones (para pantallas táctiles; con las fichas a la vista, solo **+** y **−**): con «Sumar» puesto, un clic añade el fixture o lo quita, como Ctrl+clic, y lo que dibujas en el plano se añade; con «Quitar», lo que pulsas o dibujas sale de la selección, como con Alt. En un grupo o en una selección de un grupo, «Sumar» hace lo mismo que Ctrl+clic y «Quitar» saca sus fixtures de la selección (sin terminar el aislamiento). El plano lo recuerda con un aviso («Sumando» o «Quitando») junto a sus botones de zoom. Otro clic en el botón, o en el aviso, lo apaga; no se guarda con el show.
- **«Todos»** y **«Ninguno»**, en la cabecera del panel.
- **«Invertir»**: selecciona los que no lo estaban.
- **½**, **⅓**, **¼**: deja uno de cada dos, tres o cuatro.
- **◀ ▶**: desplaza la selección hacia la izquierda o la derecha.
- **«Selección ▾»**: **«Orden»** cambia el orden de los seleccionados, sin cambiar cuáles son: «Invertir el orden», «De izquierda a derecha», «De derecha a izquierda», «Del fondo al frente», «Del frente al fondo», «De los extremos al centro», «Del centro a los extremos» y «Por número». **«Patrones»** deja una parte: uno de cada dos, tres o cuatro, «Impares (1.º, 3.º…)», «Pares (2.º, 4.º…)», «Primera mitad» o «Segunda mitad». Sin nada seleccionado, los patrones toman todos los fixtures en el orden en que se lee el plano (con un grupo aislado, los de ese grupo). **«Selección anterior»** y **«Selección siguiente»** recorren las 20 últimas de la sesión. **«Por tipo»** elige todos los fixtures de una clase o de un modelo (con «Sumar» o «Quitar» puesto, los suma o los quita). **«Guardar como grupo…»** hace con ellos un grupo nuevo del Patch, en su orden. Mientras avanzas con PREV / NEXT, un aro marca en el plano los que recorres.

**El orden importa**: el orden en que seleccionas los fixtures es el orden que siguen los abanicos, los FX y los Colour FX. En el plano 2D y en las fichas cada fixture seleccionado muestra su número de orden.

**El plano a página entera**: la página **Plano** es Programar con solo sus fixtures en el plano 2D, a lo ancho de la ventana: la misma selección, los mismos grupos, la misma línea de comandos y la misma contraseña. Para dar valores, vuelve a Programar (F3): lo seleccionado sigue seleccionado. Llegó con una actualización, así que está oculta en el menú de la [barra de pestañas](index.md#la-barra-de-pestañas); desde ahí se abre o se añade a la barra. El clic derecho en su pestaña la abre también en otra ventana, donde solo se mira.

> **Consejo:** también puedes seleccionar escribiendo: `1 THRU 8` y Intro. Consulta [la línea de comandos](programar.md#línea-de-comandos).

### Grupos de fixtures y selecciones

Encima de las fichas aparecen los [grupos de fixtures](patch.md#grupos-de-fixtures) del Patch como etiquetas redondas:

- **Clic** en un grupo: selecciona sus fixtures (con el plano a la vista, además lo aísla: consulta [Aislar un grupo en el plano](programar.md#aislar-un-grupo-en-el-plano)). **Ctrl+clic** o **Mayús+clic**: los añade.
- La etiqueta se ilumina cuando todos sus fixtures están seleccionados. Al pasar el ratón se ve su número para la línea de comandos («GROUP 2 en la línea de comandos»).
- Las **selecciones** de un grupo (partes ordenadas, con su icono) seleccionan sus fixtures en su orden.
- Con muchos grupos se ven tres filas de etiquetas, que se desplazan con la rueda: **«Todos los grupos (N)»** las abre (hasta la mitad del panel) y **«Menos»** las recoge. Así las fichas de los fixtures siguen a la vista.

### Plano 2D

El botón de la rejilla en la cabecera del panel («Plano 2D») cambia las fichas por el plano del escenario:

- **Clic** en un fixture lo selecciona; **Ctrl+clic** o **Mayús+clic** lo añade o lo quita; **Alt+clic** lo quita. Un clic que no da en ningún fixture coge el más cercano si está a menos de un dedo (22 píxeles) de su centro; más lejos, en el vacío, quita la selección (con Ctrl, Mayús, Alt, «Sumar» o «Quitar», no cambia nada).
- **Arrastra** sobre el escenario vacío para seleccionar con la herramienta elegida encima del plano. **«Recuadro»** numera los fixtures en el sentido en que lo dibujas: hacia la derecha, de izquierda a derecha, y hacia la izquierda, desde la derecha; hacia abajo, primero la fila del fondo, y hacia arriba, primero la de delante; arrastrado claramente en vertical, por columnas. **«Lazo»** rodea los fixtures y los numera como se lee el plano (primero la fila del fondo, cada una de izquierda a derecha). **«Trazo»** pasa por encima de ellos (puede empezar sobre un fixture) y los numera en el orden en que los tocas. Mientras dibujas, los que van a entrar se marcan; la selección cambia una sola vez, al soltar. Con **Ctrl** o **Mayús** se añaden a la selección y con **Alt** se quitan.
- **Clic derecho** en un fixture (o mantener el dedo sobre él o muy cerca) abre su menú: su número, su nombre, su dirección y su modelo, y **«Solo este»**, **«Quitar de la selección»**, **«Los de su tipo»** (todos los de su modelo, numerados como se lee el plano), **«Su grupo»** y **«Aislar su grupo»** (con cada grupo que lo tiene; «Su grupo» lo selecciona entero, en su orden, y con grupos aislados solo sus fixtures de dentro).
- **«Etiquetas»**, encima del plano, elige qué dice debajo de cada fixture: «Nombre», «Número», «Dirección», «Número y nombre», «Número y dirección» o «Sin etiquetas». Se recuerda; el plano del Patch tiene la suya. Las de fixtures muy juntos se ocultan: acerca el zoom para leerlas.
- La **rueda** hace zoom; arrastrar con el **botón derecho** o el central mueve la vista, y un doble clic con esos botones la centra de nuevo. **«Encuadrar»**, junto a los botones de zoom de la esquina, acerca la vista a la selección (sin selección, al grupo aislado o, si no hay ninguno, a todo el escenario); pulsado otra vez, vuelve a todo el escenario. En una pantalla táctil, **dos dedos** acercan, alejan y mueven la vista. El **borde entre el plano y los controles** se arrastra para darle más o menos ancho (doble clic: el de siempre). El ancho, y si ves las fichas o el plano, se recuerdan en este ordenador.

En Programar el plano está siempre **en vivo**: cada fixture muestra su color, su dimmer, su estrobo (parpadea) y su gobo, y cada píxel de las barras y matrices. Los fixtures se colocan en el [plano 2D del Patch](patch.md#plano-2d). Los efectos especiales protegidos llevan su escudo y los fixtures aparcados su candado, como en el Patch. **«De frente»**, abajo a la izquierda, lo enseña como lo ve el público, con las alturas: sirve para seleccionar las filas de un truss que está encima de otro.

### Aislar un grupo en el plano

Con el plano a la vista, un clic en un grupo lo **aísla** y lo **selecciona entero, en su orden**: los demás fixtures quedan atenuados y bloqueados en el plano (ni un clic, ni el recuadro, el lazo o el trazo, ni la leyenda los seleccionan, y el dibujo puede empezar encima de uno), y junto a la leyenda una etiqueta dice qué grupo ves y cuántos fixtures tiene. La etiqueta del grupo aislado lleva un borde grueso y un anillo. Seleccionar no cambia la salida (solo con «Resaltar» puesto, como siempre).

- **Ctrl+clic** o **Mayús+clic** en otro grupo lo aísla también y añade sus fixtures a la selección: se ven los dos («Solo «Spots» y «Washes» · 8 fixtures»). En un grupo aislado, selecciona todo el grupo.
- Dentro del aislamiento, **«Todos»**, **«Invertir»**, **½ ⅓ ¼**, **◀ ▶** y PREV / NEXT sin nada seleccionado solo tocan sus fixtures. Sin grupos aislados, todo funciona como siempre. Con grupos aislados, una **selección** de un grupo con fixtures de fuera aísla su propio grupo y selecciona solo esos fixtures; **Ctrl+clic** en ella añade solo los de dentro (si no hay ninguno, un aviso lo dice). Una selección con fixtures de otros grupos termina el aislamiento.
- Si seleccionas un fixture de fuera (con la línea de comandos, también con `ALL`, una paleta, una cue o un FX), el aislamiento termina solo: nunca esconde un fixture seleccionado.
- Para terminar: otro clic en un grupo aislado, la **×** de la etiqueta o **Esc**: con grupos aislados, el primer Esc los quita y el segundo es «Parar todo» (el botón «Parar todo» de arriba funciona siempre y, mientras «Parar todo con fundido» funde, Esc para todo al momento). También termina al volver a las fichas, al abrir otro show o si quitas del grupo un fixture seleccionado; un grupo eliminado o vaciado sale del aislamiento. La selección se queda como estaba. No se guarda con el show.
- En las fichas, un grupo selecciona sus fixtures como siempre, sin aislar.

## El panel Rápido

### Dimmer

El fader **Dimmer** y los botones **100%**, **75%**, **50%**, **25%** y **0%** dan intensidad a la selección. En un fixture con varios dimmers dan intensidad a su dimmer principal y a los que son luz (cada cabeza, lámpara, píxel o fondo), no al destello de un estrobo, a un efecto, al humo de una máquina con LEDs ni a un control de lámpara.

### Color

Haz clic en una de las 16 muestras, o mueve **Tono** y **Sat.** El color se mezcla en los canales RGB (la parte blanca va al canal blanco si el fixture lo tiene) o CMY de cada fixture. Para las ruedas de color, usa sus presets en [Features](programar.md#features) › Color.

> **Consejo:** para un abanico de dimmer, usa la línea de comandos: `@ 0 THRU 100` va del 0 % en el primero al 100 % en el último. El abanico de la posición está en [Features › Posición](programar.md#posición-rejilla-xy-y-abanico).

## Features

**Features** muestra los canales de la selección por pestañas: **Dimmer**, **Color**, **Posición**, **Gobo**, **Haz**, **Foco** y **Otros**. Las pestañas sin canales en la selección están desactivadas.

Cada canal es una tarjeta con su nombre, su valor en %, un deslizador y sus **presets** como botones (con su color o la imagen de su gobo si el perfil los trae). Haz clic en un preset para ponerlo. La tarjeta se marca en naranja cuando el canal está en el programador; su **×** lo libera. Con dos fixtures o más, el botón **«Abanico»** de la tarjeta (las flechas) reparte el canal por la selección, en su orden: elige **«Abierto»**, **«En V»** o **«Desde el primero»**, como en la [posición](programar.md#posición-rejilla-xy-y-abanico), y mueve su deslizador. Cada fixture sale del valor que tenía; con 100 %, entre un extremo y otro está todo el recorrido. El deslizador del canal mueve el centro y el abanico se mantiene; pulsar otra vez el botón lo quita. No está en ruedas, gobos ni shutter; en un iris con pulsos, solo recorre la parte que abre y cierra.

Los canales se agrupan **por función**, no por nombre: «Red», «R» o «Rojo» de fixtures distintos son el mismo control, y lo mismo con dimmer, pan/tilt, CMY, rueda de color, gobo, shutter, iris, zoom, foco, prisma… Cada cabeza de una barra conserva sus canales. En un fixture con varios dimmers, el que va con el dimmer de los demás fixtures es su dimmer principal.

### Color: selector y favoritos

En la pestaña **Color**, el cuadro de la izquierda da el tono (de lado a lado) y la saturación (de arriba abajo). Arrastra la cruz para colocarla, o arrastra en otro sitio del cuadro para un ajuste fino. Debajo eliges cómo se reparte: **«Un color»** para toda la selección; **«Degradado»**, de un color en el primero a otro en el último (pulsa «Primero» o «Último» para elegir cuál mueve la cruz), o **«Arcoíris»**, todos los tonos una vez, desde el de la cruz. Sigue el orden de la selección y solo cuenta los fixtures que mezclan RGB o CMY, no los de rueda de color.

Debajo, **«Favoritos»**: el **+** guarda el color actual; un clic en un favorito lo pone; clic derecho lo quita. Los favoritos sirven para todos los shows.

### Posición: rejilla XY y abanico

La pestaña **Posición** solo mueve el **pan** y el **tilt** (con sus canales finos, en 16 bits). La rotación continua de pan o tilt y su velocidad están en **Otros**.

- Arrastra la **cruz** para colocarla, o arrastra en otro sitio de la rejilla para un movimiento lento y fino.
- La barra de la izquierda es el **tilt** y la de abajo el **pan**.
- Con varios fixtures, cada uno es un punto en la rejilla.
- **«Centrar»** lleva pan y tilt al centro.

A la derecha está el **Abanico**: abre la posición de la selección, en su orden, cada fixture desde donde estaba.

- **«Abierto»**: de un extremo al otro (el primero a un lado, el último al otro, el del medio quieto).
- **«En V»**: los extremos se abren y el centro queda quieto.
- **«Desde el primero»**: el primero quieto y cada uno un poco más.
- **Pan** y **Tilt**: cuánto se abre cada uno (de −100 a 100 %; doble clic, a 0). Al 100 %, los extremos se mueven media rejilla.
- **«Sin abanico»**: los fixtures vuelven a donde estaban.
- El botón **«Abanico»** bajo la rejilla hace que arrastrar en ella abra el abanico en vez de mover: de lado, el pan; arriba y abajo, el tilt.

Si después mueves la cruz, el centro se mueve y el abanico se mantiene. Si la posición cambia por otro lado (una paleta, otra selección, «Restablecer todo»), el abanico vuelve a 0 y empieza de nuevo desde donde estén.

### Fijar: unas cabezas quietas y el resto en movimiento

El botón **«Fijar»** bajo la rejilla deja quietas las cabezas seleccionadas mientras un movimiento (un [FX](programar.md#fx) de pan y tilt, un Move FX…) mueve las demás. Se graba con la escena:

1. Selecciona las cabezas que no se tienen que mover. Necesitan un pan o un tilt en el programador: la posición en la que se quedan. Si solo tiene valor uno de los dos, el otro se sigue moviendo.
2. Pulsa **«Fijar»**. En el plano 2D salen con un candado. Otra pulsación las suelta.
3. Graba la escena o actualízala.

Mientras suena esa escena, ningún movimiento de su misma prioridad o menor mueve esas cabezas; las demás siguen el movimiento que lances. También mientras programas: puedes lanzar un movimiento para probarlo. Uno de más prioridad sí las mueve. Solo se fijan el pan y el tilt: los FX de dimmer, de color y los demás siguen en ellas.

Se sueltan al quitar la escena, con su fundido, y al lanzar otra que les dé una posición. Un movimiento grabado con su propia posición cuenta como otra posición: lanzado después, manda él. El candado se guarda en las escenas estáticas y en las de FX, no en las cues, los pasos, las super escenas ni las paletas. **«Actualizar…»** y **«Guardar las ediciones en una escena»** añaden candados, pero no los quitan: para quitar uno, abre la escena con **«Editar en el programador»**, suelta la cabeza y pulsa **«Guardar el programador en esta escena»**.

### Follow: apuntar a un punto

El botón **«Follow»** bajo la rejilla cambia el abanico por un plano del escenario. Haz clic o arrastra sobre él: **todas las cabezas móviles seleccionadas apuntan a ese punto**, cada una con su pan y su tilt, y una línea va de cada una al punto.

- **«Altura del punto»**: 0 m es el suelo; súbelo para apuntar, por ejemplo, a la cara de quien canta (1,6 m).
- Cada cabeza calcula su pan y su tilt con su sitio en el plano, su altura, si está colgada o de pie y hacia dónde mira. Todo eso se ajusta en [Patch › Plano 2D › «Altura y orientación»](patch.md#altura-y-orientación-follow).
- Al arrastrar, cada cabeza va por el camino corto desde donde apuntaba, sin dar la vuelta larga.
- Los valores quedan en el programador como cualquier pan y tilt: grábalos en una escena, una cue o una paleta.
- Debajo se indica cuántas apuntan, cuáles no llegan (se quedan lo más cerca que pueden), cuáles no traen el recorrido de pan y tilt en su definición (se usan 540° y 270°) y los escáneres, que no se mueven (su espejo no sigue esta geometría).
- Las inversiones, los límites y el intercambio de pan y tilt del [Patch](patch.md#límites) ya se tienen en cuenta.

Si mueves la cruz, el abanico o «Centrar», o cambias la selección, el punto desaparece.

> **Sin probar con equipos reales:** cada fabricante orienta sus cabezas a su manera. Si una apunta mal, ajusta su orientación o pon su pan o su tilt al revés en «Altura y orientación».

## Faders

**Faders** muestra cada canal de la selección como un fader vertical, con su nombre, su grupo y su valor (0–255). El botón de la lista abre sus **presets** (cada uno con su rango a la derecha; el que le da ahora el programador, marcado) y la **×** lo libera.

> **Consejo:** después de hacer clic en un fader o un deslizador, las flechas ↑ ↓ lo mueven de uno en uno y RePág / AvPág de diez en diez. Doble clic lo devuelve a su valor de reposo (normalmente, cero; un master, a tope).

## Ciego

Con **«Ciego»** activo, el programador edita **sin sacar nada a las luces**: el escenario sigue mostrando lo que suena y tú preparas el siguiente look. El subtítulo avisa: «Modo ciego: las luces no muestran lo que programas». Puedes grabar igual que siempre. Al desactivarlo, lo que hay en el programador sale.

Con la vista **«Plano 2D»**, el plano enseña entonces lo que programas, con sus FX en movimiento, y no lo que sale: los fixtures que no has tocado aparecen apagados. El plano lleva un borde del color de los avisos y el subtítulo dice «Modo ciego: el plano muestra lo que programas, las luces no».

Para ver lo que programas en un visualizador, marca **«Con «Ciego», enviar lo que programas»** en los [ajustes de una salida de red](salidas.md#varias-salidas-y-ajustes-de-la-red).

## Efectos especiales protegidos

El programador nunca saca un [efecto especial protegido](directo.md#efectos-especiales-protegidos) (un CO2, una llama…), ni con los efectos armados:

- En una selección que mezcla efectos protegidos con otros fixtures, el programador no les da nada: ni `@ FULL`, ni niveles, colores, faders, «Localizar», «Beam on» o «Beam off», paletas «Todo», FX ni macros. Sus faders no salen, así que una escena grabada desde esa selección nunca los lleva.
- En una selección **solo de efectos protegidos**, los valores se guardan para que puedas programar una escena de CO2, pero no salen nunca, armados o no. El subtítulo dice «N canales de efectos especiales: se graban, no salen», y sus faders y tarjetas llevan un escudo rojo «no sale». La escena que grabes los dispara desde el SHOW, un pad o el móvil con los efectos armados.
- Al cargar una escena, un paso o una cue con un CO2, sus valores se quedan, y al guardarla otra vez no se pierden. Sus FX sobre efectos protegidos se guardan en la escena, pero no suenan en el programador.
- «Snapshot» los deja fuera, aunque estén disparando; «Resaltar» nunca los enciende. Los FX y las macros FX nunca suenan en ellos, y un aviso lo dice («1 efecto especial protegido queda fuera del FX»). Follow no apunta una cabeza de llamas protegida que está seleccionada con otros fixtures.

## Resaltar y localizar

En la barra de la línea de comandos:

- **«Resaltar»**: la selección a tope en blanco abierto, por encima de todo, para ver qué fixtures son. No se graba. Vuelve a pulsar para quitarlo. Nunca enciende los efectos especiales protegidos.
- **«Localizar»**: pone la selección a tope, en blanco abierto, centrada y con el haz abierto, **en el programador** (esos valores sí se graban).
- **◀ ▶** (PREV / NEXT): recorre la selección **de uno en uno**: solo queda seleccionado un fixture y se ve en cuál vas («2/8»). **«Todas»** vuelve a toda la selección (ALL). Sin nada seleccionado recorre todos los fixtures (con grupos aislados en el plano, solo los suyos).

## Paletas

Una **paleta** guarda un valor de intensidad, posición, color o haz para cada fixture, o **todo** a la vez. Las escenas, las cues y los pasos grabados con una paleta la usan **por referencia**: si actualizas la paleta, cambian solos (las ediciones en vivo también).

En **Paletas** hay cinco columnas: **Intensidad**, **Posición**, **Color**, **Haz** y **Todo**.

### Grabar una paleta

1. Selecciona fixtures y dales el valor (por ejemplo, un color).
2. En la columna **Color**, pulsa **«+ Grabar»**.

La paleta se crea con un nombre y un número («Color 1», COL 1). Desde ese momento, lo que grabes con ella la sigue.

### Paletas de todo

La columna **Todo** graba de una vez todos los valores que la selección tiene en el programador (dimmer, color, posición, gobos, zoom…), menos los canales de mantenimiento (lámpara, reset). Se crea como «Todo 1», PAL 1. Los valores que venían de otra paleta (por ejemplo, de POS 1) pasan a venir de esta: una paleta no guarda otras paletas.

Al ponerla, pone todo eso. En otro tipo de fixture, mezcla su color y el resto va por atributos, como las demás paletas. En la línea de comandos es `PAL 1` (o PALETA 1), porque `ALL` y `TODO` ya seleccionan todos los fixtures.

### Paletas que apuntan a un punto

Una paleta de **Posición** (o de **Todo**) que grabas mientras [Follow](programar.md#follow-apuntar-a-un-punto) apunta las cabezas guarda también **el punto**. Una diana en la paleta lo indica.

- Si cambias el sitio de una cabeza en el plano, su altura, su orientación, su recorrido o si va invertida, o vuelves a importar la tabla con otro montaje, la paleta calcula de nuevo su pan y su tilt: las escenas, las cues y los pasos que la usan siguen apuntando bien.
- En una cabeza que no se grabó en ella, apunta al mismo punto desde su sitio.
- Un aviso dice cuántas de las cabezas grabadas en ella no llegan al punto (se quedan lo más cerca que pueden), y la diana se pone de otro color.
- Si corriges una cabeza a mano y actualizas la paleta, esa cabeza se queda como la dejas y ya no sigue al punto. Para moverlo, apunta otra vez con Follow y elige **«Actualizar con el programador»**.
- Los escáneres y los efectos especiales protegidos no se mueven solos.

### Usar una paleta

Selecciona fixtures y haz clic en la paleta: se aplica a la selección. Una paleta se marca cuando está puesta en la selección (más fuerte si lo está en toda). En un fixture que no se grabó en la paleta, usa los valores de otro del mismo tipo (repartidos si es un abanico, ver abajo) o sus atributos: un color se mezcla en RGB o CMY, o va al hueco más parecido de la rueda de color.

También: `COL 2`, `POS 1`, `BEAM 3`, `INT 4` o `PAL 5` (la de todo) en la línea de comandos.

### Abanico en una paleta

Si grabas una paleta con valores distintos en cada fixture (un abanico de posición, una rampa de dimmer, un arcoíris), la paleta guarda el orden en que los seleccionaste. Al ponerla en fixtures que no se grabaron, el abanico **se reparte entre ellos en el orden de la selección**: el primero toma los valores del primero grabado, el último los del último, y los de en medio, lo que hay entre ellos. Pan, tilt, dimmer, colores y zoom pasan de forma suave; ruedas y gobos toman el valor del grabado más cercano. En otro tipo de fixture, el color es la mezcla que toca en su sitio y el resto viene del grabado más cercano.

Cada fixture recuerda su sitio en el abanico, aunque después pongas la paleta con otra selección. Las escenas, las cues y los pasos grabados con ella siguen a la paleta, y volver a ponerla da lo mismo. Para repartirla de otra forma, selecciona los fixtures en el nuevo orden y elige **«Repartir de nuevo por la selección»**. En un grupo del SHOW o de un mapeo, se reparte en el orden del grupo.

Una paleta grabada en un solo fixture de cada tipo, o con los mismos valores en todos, funciona igual que antes.

### El menú de una paleta

Clic derecho en una paleta:

- **«Aplicar a la selección»**.
- **«Cargar sus fixtures en el programador»**.
- **«Repartir de nuevo por la selección»**: da a los fixtures seleccionados un sitio nuevo en el abanico de la paleta, en el orden de la selección. Lo que los usa cambia también.
- **«Actualizar con el programador»**: añade o cambia los valores del programador en la paleta. Las escenas que la usan cambian también.
- **«Grabar encima»**: la graba de nuevo solo con lo que hay ahora.
- **«Renombrar…»**, **«Cambiar su número…»** y **«Eliminar»** (las escenas se quedan con los valores).

Un icono de enlace en la paleta indica que hay escenas que la usan; el texto al pasar el ratón dice cuántas, y en cuántos fixtures más se reparte.

> **Consejo:** las paletas se pueden poner en el [SHOW](show.md) (acción «Una paleta», o una página entera con la sección [Paletas](show.md#paletas)), en el [control remoto](remoto.md) y en un [mapeo](mapeos.md), sobre sus fixtures o sobre un grupo, como edición en vivo. Alt+clic en una paleta la lleva al SHOW.

## FX

Un **FX** mueve un parámetro de la selección (el dimmer, el rojo, el zoom, pan y tilt juntos…) alrededor de su valor en el programador o, si no tiene valor, alrededor de lo que mandan las escenas de debajo. Suena al momento y se graba con la escena. Un FX sin valor base queda por encima de las escenas estáticas de su misma prioridad, aunque las lances después, menos en las cabezas [fijadas](programar.md#fijar-unas-cabezas-quietas-y-el-resto-en-movimiento). En un fixture con varias cabezas (una barra de píxeles, un blinder de dos lámparas), si el parámetro no tiene un canal del fixture entero, lo hacen todas las cabezas a la vez, como un solo sitio de la ola.

En **FX** hay tres zonas: los parámetros y los FX en marcha a la izquierda, los controles del FX en el centro y las macros a la derecha.

### Poner un FX

1. Selecciona fixtures.
2. En **Parámetro**, elige qué mover. Por defecto se elige el último parámetro que has tocado. Los que ya tienen un FX en la selección llevan la marca «FX». **Pan / tilt** y **Pan** o **Tilt** mueven los mismos canales: al empezar uno, esos fixtures salen del otro.
3. Pulsa **«Empezar FX»**, o haz clic en una **macro**.
4. Ajusta los controles: el FX cambia en directo.

Los fixtures sin dimmer (solo RGB, RGBW…) también tienen **Dimmer**, marcado «virtual»: el FX atenúa su color como lo haría un dimmer, con todas sus cabezas a la vez. Las macros de intensidad (persecución, pulso, estrobo…) también funcionan en ellos. El CMY, las ruedas de color y los canales con la opción **Dimmer** apagada en el Patch no cambian. Es solo para los FX: el fader **Dimmer** del panel Rápido y `@` siguen sin dimmer en estos fixtures.

Si un fixture tiene varios dimmers propios (un estrobo con su destello y un aura de color, un wash con un dimmer de fondo, una máquina de humo con LEDs), **Dimmer** es su dimmer principal, no el del destello, el fondo o el humo: se reconoce por su nombre («Master dimmer», «Dimmer», «Aura dimmer»…), aunque no sea el primer canal. Los demás suelen salir en **Parámetro** con el nombre de su canal, cada uno con su propio FX. Las paletas de intensidad y los Colour FX que actúan sobre «Dimmer (valor)» también usan el principal.

### Los controles del FX

- **La figura o la forma** (el dibujo de la izquierda, con su nombre): haz clic en él para elegir otra. Para pan/tilt hay **12 figuras** (círculo, ocho, cuadrado, triángulo, diamante, línea de pan, línea de tilt, diagonal, trébol, lissajous, ballyhoo y cruz). Para el resto, la forma se elige en tres partes: **«Forma»** (seno, campana, triángulo, sierra que sube, cuadrada, pulso, cuadrada inversa o sierra que baja), **«Lado»** de la línea de puntos, que es el valor base («Por encima», «Por debajo» o «A ambos lados»), y **«Sentido»** (cómo recorre los fixtures: «Del primero al último» o «Del último al primero»). Las combinaciones que no existen salen desactivadas, y un clic la pone al momento, sin cerrar. Si los fixtures seleccionados no tienen todos la misma forma, su nombre dice «varios» y no sale ninguna marcada: un clic en cualquiera, también en la que se ve, se la pone a todos. Por dentro siguen siendo los **22 modos** de siempre (el número sale debajo), así que los shows y las macros suenan igual. El pulso va bien para persecuciones, con paso; la sierra «A ambos lados» cruza la base.
- **Amplitud** (de 0 a 250 %). En pan/tilt, **«Amplitud pan»** y **«Amplitud tilt»** por separado.
- **Velocidad**, en BPM (doble clic en el número: escribe el valor). **½** y **×2** la dividen o la doblan. **«BPM del show»** hace que siga el tempo y el pulso del show (un fader o dial de BPM del SHOW, o un mapeo de BPM o Tap): los FX en «BPM del show», lanzados cuando sea, van en el mismo pulso que los chases y las escenas en modo BPM, y cada pulsación del Tap los vuelve a poner en él. Grabado en una escena FX, sigue en su lugar el ritmo que marques pulsando el botón de la escena, si lo tiene ([Directo](directo.md#ritmo-de-una-escena-con-pasos)), y el panel lo avisa. **«Multiplicador»**: de ×⅛ a ×8, con ×⅙, ×⅓ y ×⅔; un valor que no está en la lista (de un Move FX convertido) sale tal cual.
- Solo pan/tilt: **«Invertir pan»**, **«Invertir tilt»**, **«Al revés»** y **«Girar»** (0–359°).
- Solo en un FX de dimmer con fixtures sin dimmer: **«Dimmer virtual»**, el nivel desde el que se atenúa su color (0–100 %). Con **«Auto»** es el de los dimmers del mismo FX o, si no hay, a tope. Al mover el nivel queda fijo; el botón de al lado vuelve a «Auto». El color de debajo (el del programador, el de la escena o lo que mandan las escenas de debajo) es su base, y un FX de color en el mismo fixture se suma.

### Timing del FX

Cómo se reparte el FX entre los fixtures:

- **Botones de timing** (encima de los campos): un clic rellena los campos de abajo. **«A la vez»**, **«Ola»**, **«Pares / impares»**, **«De 3 en 3»**, **«Persecución»**, **«Aleatorio»**, **«De fuera a dentro»** (si la forma iba del último fixture al primero, la pone del primero al último), **«De dentro a fuera»** (usa además la forma del último fixture al primero), **«Al revés»** (invierte el orden; con «De fuera a dentro», cambia dentro por fuera) y **«Corte / Suave»** (cambia la cuadrada por el seno y el pulso por la campana, y al revés). Se ilumina el que ya es el FX. No tocan la velocidad, la amplitud, la fase, la espera ni lo propio de cada fixture (su forma, su desfase y su retardo), y no cambian nada hasta que haces clic. Los que cambian la forma se desactivan si no están seleccionados todos los fixtures del FX, si no hacen todos la misma forma o si el FX está enlazado con otros, y también si la forma no tiene esa otra versión: una sierra no tiene la que va del último fixture al primero, y «Corte / Suave» solo cambia el seno, la cuadrada, la campana y el pulso. «Al revés» se desactiva además con un orden aleatorio o «Por número», y si los fixtures seleccionados están en FX con otra agrupación u otro orden. Al pasar el ratón por un botón desactivado, dice por qué. En pan/tilt no salen ni estos ni «Al revés» (la figura tiene el suyo). También están en el editor de una escena FX, en Escenas.
- **«En el plano»**: la forma recorre el plano 2D según dónde cuelga cada fixture, no según el orden en que los seleccionaste: **«De lado a lado»**, **«Desde el centro»**, **«Alrededor»** (como un faro) o **«Espiral»**. Mientras hay un patrón, «Ola por X», «Paso por X», «Agrupar» y «Espera» están apagados, y «Orden» solo tiene «Selección» e «Invertido», que le da la vuelta. Con «No», o con un botón de timing que no sea «Al revés» ni «Corte / Suave», se quita el patrón.
  - **«Repeticiones»** (en «Alrededor» y «Espiral», **«Brazos»**) es cuántas formas recorren el plano a la vez, de 1 a 8. **«Ancho»** es qué parte del plano ocupa la forma; el resto espera en la base. Con **«Ida y vuelta»** (en «De lado a lado» y «Desde el centro») vuelve por donde vino. **«Dirección»** (en «De lado a lado»): 0° va de izquierda a derecha y 90°, del fondo hacia el público. Con **«De frente»** el patrón va según la altura a la que cuelga cada fixture y no según lo atrás que está: 90° va de arriba abajo.
  - La vista previa de abajo dibuja los fixtures en su sitio del plano. La cruz es el centro del patrón: arrástrala para moverlo; un doble clic la devuelve al medio. En «De lado a lado» no hay centro.
  - La velocidad es la de una pasada o una vuelta entera, con cualquier número de repeticiones; con «Ida y vuelta», la de ir y volver. Si mueves un fixture en el plano, el FX que suena lo sigue. Si los fixtures están en una sola fila, «Alrededor» y «Espiral» la recorren de lado a lado. Una barra con varias cabezas cuenta como un solo punto.
- **«Ola por X»**: la forma se reparte entre X fixtures (o conjuntos), cada uno un poco más tarde.
- **«Paso por X»**: un fixture (o conjunto) detrás de otro, de X en X.
- **«Agrupar»**: «No», «Cada X», «Bloques de X», «Dividir en X» (X partes, que se diferencian como mucho en un fixture), «De fuera a dentro» o «Por grupo» (de fixtures).
  - **«De fuera a dentro»** junta el primer y el último fixture, luego el segundo y el penúltimo, y así hasta el centro: la ola o el paso van de fuera a dentro. X es cuántos fixtures tiene cada conjunto, la mitad de cada extremo (con 2, el primero con el último). No invierte nada; para un espejo, consulta [«El espejo»](programar.md#el-espejo). Se guarda como el antiguo «Espejo», así que los shows de antes suenan igual.
  - **«Por grupo»** usa los grupos del Patch que reparten los fixtures del FX sin solaparse. No cuenta un grupo que los tiene todos (por ejemplo, uno con todas las beams junto a los grupos de cada fila). Si se pueden repartir de varias formas, gana la que da más grupos, después la que deja menos fixtures sueltos, después la de grupos más pequeños y, por último, el orden de los grupos en el Patch. Un fixture que no está en ninguno de esos grupos forma un conjunto él solo. «Por fixture» muestra el grupo de cada uno.
- **«Orden»**: «Selección», «Invertido», «Aleatorio» (con un botón para otro orden aleatorio), «Por número» (por los números de fixture del Patch) o «Aleatorio separado»: al azar, pero con «Paso por X» no enciende a la vez dos fixtures que estén cerca en el plano 2D, ni uno justo después del otro, mientras haya sitio. Con «Ola por X» los encendidos se solapan y puede haber vecinos a la vez; con «Por grupo» solo es aleatorio el orden de los grupos. «Agrupar» dice cuántos se encienden a la vez («Bloques de X»: X; «Dividir en X»: uno de cada X). Si ninguno está en el plano, cuenta como si estuvieran en fila, en el orden de la selección.
- **«Espera»**: tiempo en la base después de cada pasada. En «BPM del show», la pasada con su espera dura el número entero de pulsos más cercano (al menos la pasada sin espera), así que cada pasada empieza en un pulso. Fuera del pulso del show (velocidad propia o ritmo marcado), un cambio de velocidad, BPM o multiplicador sigue desde donde va en la pasada; en el pulso del show, un multiplicador nuevo lo vuelve a poner en el pulso.
- **«Fase»**.

Para un desfase o un retardo propio de cada fixture, consulta [«Por fixture»](programar.md#desfase-y-retardo-por-fixture).

Debajo, una vista previa animada dibuja cada fixture como se mueve: mientras el FX suena, por donde va de verdad, con la velocidad de movimiento del SHOW y sus retardos.

### FX en marcha, enlazar y parar

- **«FX en marcha (N)»** lista los FX del programador. Un clic selecciona sus fixtures y su parámetro; la **×** lo para entero, con los FX enlazados a él, y no cambia la selección.
- **«Enlazar»**: los FX enlazados comparten la velocidad y el timing, van sobre el mismo reloj y se paran juntos. Un FX que enlazas después se pone donde van los que ya estaban enlazados. «Enlazar» lo une al grupo de enlace de otro FX de la selección o, si no hay, al último que enlazaste; una macro con varios FX enlazados forma un grupo propio, aparte de los tuyos. Con varios grupos, «FX en marcha» muestra el número de cada uno. La velocidad de movimiento del SHOW va a todo el grupo de un FX de pan/tilt.
- **«Parar»** quita los fixtures seleccionados del FX (con todos, el FX entero) y también de los FX enlazados a él; un FX enlazado en otros fixtures sigue (la **×** de «FX en marcha» lo para todo); **«Parar todos los FX»** los para todos.
- Un FX nuevo arranca sobre el reloj de lo que ya suena. En fixtures que salen de un FX en marcha del mismo parámetro (una macro sobre parte de él), sigue desde donde iba ese FX. En otros fixtures, si otro FX del parámetro va a la misma velocidad y con el mismo multiplicador, se pone donde va ese: así «Invertir pan» en un segundo grupo da un espejo en fase. Un FX con retardos empieza desde 0.

«Restablecer todo» también quita los FX del programador. «Parar todo» de la barra superior no los quita: son ediciones en vivo.

### FX propios de cada fixture

Un FX sigue siendo **uno solo** aunque cambies parte de sus fixtures. Si seleccionas solo algunos de los fixtures de un FX y cambias la **forma, el tamaño, el sentido («Al revés»), las inversiones, el giro o la fase**, el cambio es **propio de esos fixtures**, sobre el mismo reloj: siguen sincronizados con los demás. La **velocidad y el timing** son siempre de todo el FX.

- El panel avisa: «Este FX también está en otros fixtures…».
- Con todos sus fixtures seleccionados, el cambio es del FX entero.
- Si los fixtures seleccionados no hacen todos lo mismo, **«Invertir pan»**, **«Invertir tilt»** y **«Al revés»** salen a medias (con media barra de color abajo) y un clic los activa en todos; la figura o la forma, la amplitud, el giro y la fase dicen «varios».
- Si seleccionas fixtures que no estaban en ningún FX del parámetro, se unen al FX (al primero, si hay varios), cada uno en su sitio según su número de fixture. Si la selección abarca varios FX del mismo parámetro (por ejemplo, uno por fila), el panel lo dice («La selección abarca N FX») y un cambio va a cada uno: cada FX conserva su ola y su espejo. **«Unir en un FX»** los junta en uno, sobre el reloj del primero: cada fixture conserva su forma, pero no su sitio en la ola de su FX.
- En «FX en marcha» se ve cuántos tienen algo propio («N propios»).
- **«Como el resto»** quita lo propio de los seleccionados: vuelven a hacer lo mismo que el FX.

### Desfase y retardo por fixture

Debajo de los controles de un FX en marcha, **«Por fixture»** (se despliega con su flecha) lista sus fixtures en el orden del FX: número, nombre, su sitio en la ola o en el paso (con «Agrupar: Por grupo», también el grupo de su conjunto), y dos casillas que cambias a mano. Los seleccionados se ven resaltados. Un cambio suena al momento, sobre el mismo reloj.

- **«Desfase»** (0–1440°): cuánto va por detrás de los demás en la ola. 360° es un ciclo entero y, en un FX con paso, un sitio. Se suma a la ola y a la fase.
- **«Retardo»** (hasta 60 s): cuánto tiempo después hace el FX. Al empezar el FX (al lanzar su escena o su cue, o un FX nuevo en el programador) espera ese tiempo en su base, así que los fixtures arrancan uno detrás de otro. Después sigue ese tiempo por detrás. Va en segundos aunque el FX siga el BPM del show; para seguir el tempo, usa el desfase.
- **«Repartir el desfase…»** y **«Repartir el retardo…»** piden el valor del último y reparten desde 0 entre los seleccionados, en el orden del FX.
- **«Sin desfase ni retardo»** los quita de los seleccionados.
- **«Reordenar por número»** pone los fixtures del FX en el orden de sus números del Patch, por ejemplo si uno quedó al final de una fila. Sus sitios en la ola y sus parejas del espejo lo siguen.

Cambiar la fase o el timing los conserva, y «Como el resto» no los toca. No es lo mismo que la fase propia de unos fixtures: esa fase sustituye a la del FX; el desfase se suma a ella. Si pones un retardo más largo que el tiempo que lleva el FX en marcha, ese fixture espera en su base hasta llegar a él. El desfase y el retardo se graban con la escena o la cue.

### El espejo

Si los fixtures con el pan invertido propio (o que van al revés, o con el tilt invertido propio) están **todos en una mitad** del FX, cada uno sigue la ola de su pareja del otro lado, así que la ola también sale en espejo. El panel lo indica con «Espejo: …».

Ejemplo con 6 beams en círculo con ola:

1. Selecciona los 6, elige **Pan / tilt**, pulsa **«Empezar FX»**, figura **Círculo** y **«Ola por X»** en «Todos».
2. Selecciona solo los 3 últimos y activa **«Invertir pan»**.

Los 3 últimos se mueven en espejo de los 3 primeros y siguen la ola del 3.º, el 2.º y el 1.º: un espejo sincronizado, con cualquier figura. **«Al revés»** solo da un espejo en las figuras simétricas en pan (círculo, cuadrado, triángulo, diamante, trébol y línea de pan); en un ocho, una diagonal, un lissajous, una línea de tilt, un ballyhoo o una cruz, cada fixture al revés sube cuando su pareja baja, y el panel no dice «Espejo». Si inviertes alternos (2, 4 y 6) no es un espejo: cada uno conserva su sitio en la ola.

La inversión de pan o de tilt del Patch (en [«Límites»](patch.md#límites)) es una corrección física, para cabezas colgadas al revés o giradas: hace que se muevan como las demás, así que no cuenta para el espejo del FX. El espejo se hace en el FX.

Un FX tiene un solo espejo, entre sus dos mitades. Para un espejo dentro de cada fila, con una ola en cada fila, haz un FX por fila y enlázalos (**«Enlazar»**): cada uno con su ola y su mitad invertida, todos sobre el mismo reloj.

### Macros FX

A la derecha, las **macros FX** de fábrica por categorías: **Posición** (círculo, círculo en ola, ocho, ballyhoo, barrido de pan, can-can, pan en espejo, cuadrado, triángulo, trébol, diamante, ocho vertical, ola de tilt, sierra de tilt, círculo en espejo, cruzados, abanico que respira, zigzag, tilt con luz), **Intensidad** (ola de dimmer, persecución, aleatorio, pulso, respiración, estrobo, de fuera a dentro, pares / impares, ola al corte, ola en sierra, de dentro a fuera, persecución desde el centro, de tres en tres, estrobo aleatorio, aleatorio separado, persecución restando, ola restando), **Color** (arcoíris, rojo / azul, fuego, cian / magenta, colores al corte, destello blanco) y **Haz** (zoom, iris, foco, ola de zoom, persecución de iris). Un clic aplica la macro a la selección. «Pan en espejo» invierte el pan de la segunda mitad de la selección: un espejo con cualquier número de cabezas; «Círculo en espejo» hace girar la segunda mitad al revés, «Cruzados» invierte el pan de una cabeza de cada dos y «Abanico que respira» abre y cierra las cabezas desde el centro. «Tilt con luz» sube la luz de cada cabeza con su tilt: encendida en un extremo, apagada en el otro (solo en los fixtures que se mueven). Las de intensidad de «Pares / impares» en adelante, «Colores al corte», «Destello blanco» y «Persecución de iris» llegan con «BPM del show» activado: van al tempo del show, y el multiplicador dice cuántas vueltas dan en cada pulso; las de movimiento llevan su propia velocidad. «Persecución restando» y «Ola restando» bajan la luz que ya tiene cada fixture: sube antes su dimmer, o no se verán (un dimmer a 0 en el programador, como el que deja otra macro, lo ponen a tope). «Destello blanco» pone en blanco un fixture tras otro sobre el color que tiene. Con PAR RGB y cabezas CMY a la vez, «Arcoíris», «Colores al corte» y «Destello blanco» hacen una sola ola o persecución por toda la selección. Las de color, menos «Destello blanco», apagan lo que no mueven: el blanco, el ámbar y el UV (y el amarillo en cian / magenta), para que un blanco de debajo no las vuelva pastel; «Arcoíris», «Colores al corte» y «Destello blanco» mueven también el cian, el magenta y el amarillo de las cabezas CMY, nunca el cian de un fixture con rojo, verde y azul. Una macro quita los FX de lo que pone a un valor sin moverlo (el azul de «Colores al corte» al poner «Fuego»), y una de posición cambia todo el movimiento.

Arriba, **«Buscar…»** filtra por el nombre, sin mirar mayúsculas ni acentos («circ» encuentra «Círculo», «Círculo en ola» y «Círculo en espejo»); **Esc** vacía la búsqueda y devuelve el teclado a la línea de comandos. Debajo, los botones eligen qué macros se ven: **«Todas»**, **«Favoritas»**, **«Posición»**, **«Intensidad»**, **«Color»**, **«Haz»**, **«Cualquier parámetro»**, **«En el plano»**, **«Mías»** y **«Este show»**. En una ventana estrecha son un solo botón con la categoría, que abre la lista. Si nada coincide, el panel lo dice, y **«Buscar en todas»** busca lo mismo en «Todas».

- **Clic** en una macro: la pone en la selección, como se explica arriba. **Mayús+clic**: la añade **encima**: no quita ningún FX de la selección (ni por un valor ni por el movimiento); solo sustituye, en los mismos fixtures, un FX del mismo parámetro, y uno de «Pan / tilt» por uno de pan o de tilt, o al revés (van por los mismos canales).
- Al pasar el ratón por una macro, su dibujo se cambia por 8 puntos que hacen lo que haría: se encienden como una de intensidad, toman los colores de una de color o se mueven como una de posición. Solo mientras el ratón está encima, y sin mandar nada a los fixtures. Una macro con un patrón «En el plano» dibuja, en vez de los 8 puntos, los fixtures seleccionados en su sitio.
- **«Cualquier parámetro»**: seno, campana, sierra que sube, sierra que baja, triángulo y pulso, sobre el parámetro elegido a la izquierda (el dimmer, el rojo, el zoom…). En el pan o en el tilt solos llegan con un tamaño menor. Con **Pan / tilt** salen apagadas: elige otro parámetro; al pasar el ratón, dicen por qué.
- **«En el plano»**: once macros que recorren el plano 2D según dónde cuelga cada fixture: espiral, explosión, implosión, anillos, ida y vuelta, barrido, de atrás adelante, diagonal, faro, hélice y arcoíris en espiral. Aquí las casillas son más grandes y se mueven solas, sin el ratón: cada una dibuja los fixtures seleccionados en su sitio (visto desde arriba, con el público abajo) y enseña lo que haría, sin mandarles nada. Sin selección, dibuja un escenario de ejemplo; con más de 100 fixtures, solo una parte. Van sobre el parámetro elegido a la izquierda y al tempo del show. El dimmer va de apagado a lleno; otro parámetro parte del valor que tiene en el programador (si no tiene, el dibujo usa el valor por defecto del canal) y, si en la mayoría de los fixtures pasa de la mitad, el efecto baja en vez de subir. En el pan o en el tilt solos llegan con un tamaño menor, y con **Pan / tilt** salen apagadas. «Arcoíris en espiral» va siempre en el color. Después puedes cambiar el patrón, el ancho o el centro en «En el plano» del FX.
- **«Este show»**: las escenas FX del show abierto, como macros: un clic las pone en la selección. Desde aquí no se cambian; **«Duplicar en Mías»** hace una copia tuya.
- **«Favoritas»**: las marcadas con **★** en su menú, en el orden en que las marcaste. Son de este ordenador y valen para todos los shows.

Clic derecho en una macro, su **⋯**, o mantenerla pulsada (con el dedo o con el ratón) abre su menú: **«Favorita»** (no en las de «Este show»); **«Cambiar la forma»**, que pone la forma de la macro (la figura con su giro y sus inversiones de pan y tilt, o el modo) en los FX de su parámetro en la selección y conserva lo demás (la velocidad, el tamaño, el timing, la fase y, de cada fixture, su tamaño, su inversión, su desfase y su retardo; un dimmer a 0 se pone a tope si el FX pasa a solo bajar la luz, y uno a tope vuelve al valor de la macro si pasa a solo subirla; sin un FX en ese parámetro sale desactivada y dice por qué); y **«Duplicar en Mías»**, una copia tuya («… (copia)»). En las tuyas, además: **«Actualizar con el programador…»** (pregunta antes: la macro toma los FX del programador y conserva su nombre y su sitio en las favoritas), **«Renombrar»**, **«Exportar…»** (solo esa) y **«Eliminar»**.

El **⋯** de arriba: **«Exportar mis macros…»** guarda todas las tuyas en un archivo `.dtcfxlib`, para otro ordenador o para compartirlas, e **«Importar macros…»** las añade a «Mías». Un archivo que no es una biblioteca de macros FX no cambia nada, y un aviso lo dice. «Mías» guarda hasta 1000 macros: una importación que pasaría de ahí tampoco cambia nada, y con 1000 no se guarda ni se duplica ninguna más. Si una macro del archivo es otra versión de una tuya, pregunta: **«Reemplazar»**, **«Conservar las dos»** (la del archivo entra con «(2)»), **«Saltar»** o **«Cancelar»** (no entra nada); **«Lo mismo para las demás»** responde por todas. Al terminar dice cuántas ha añadido, reemplazado y saltado.

**«Guardar como macro…»** guarda los FX del programador como una macro tuya, en **«Mías»**, para todos los shows. Dos FX del mismo parámetro (un círculo en unos fixtures y un ocho en otros) entran como uno, cada fixture con lo suyo; si no iban a la misma velocidad o con el mismo timing, la macro se queda con los del primero y lo dice.

Una macro tuya guarda lo que hacía cada fixture del FX, por su sitio en él (el orden en que los seleccionaste):

- sus valores base: un abanico de posiciones, colores distintos;
- lo que hacía a su manera: la forma, el tamaño, el sentido, las inversiones (un espejo);
- su desfase y su retardo.

Al aplicarla, el primer fixture seleccionado recibe lo del primero, el segundo lo del segundo, y así. Con más o menos fixtures, el primero y el último reciben lo del primero y el último, y los de en medio se reparten: los abanicos, los retardos y las mitades se estiran, y el espejo se mantiene. Lo que se repite cada 2 o 3 fixtures (uno sí y otro no al revés, dos colores alternos) se repite igual con cualquier número de fixtures. Las ruedas de color y de gobos, el prisma y el shutter no se reparten: cada fixture toma el valor de su sitio más cercano. Si todos tenían los mismos valores y nada a su manera, la macro sirve para cualquier selección, como las de fábrica. Las macros guardadas fixture a fixture llevan la marca **1·2·3**; pasa el ratón por encima para ver cuántos fixtures tenían.

**«Macro FX en un grupo…»**, en las propiedades de un botón del [SHOW](show.md#botones) y en un [mapeo](mapeos.md) que lanza una escena, pone una macro en un grupo de fixtures sin pasar por el programador: elige el grupo y haz clic en la macro. Se crea una escena FX normal en la carpeta «Macros FX», con el nombre de la macro y el del grupo, y el botón o el mapeo ya la lanza. Lo que tienes en el programador no cambia. Los fixtures son los que tiene el grupo en ese momento: si cambias el grupo o la macro después, la escena sigue igual. Su tamaño, su fase y su velocidad se cambian en directo con un fader o un dial.

## Línea de comandos

La línea de comandos funciona como la de una consola. Al abrir Programar recibe el teclado: escribe y pulsa **Intro**. Al lado se ve qué ha hecho, o por qué no lo entiende.

| Comando | Qué hace |
|---|---|
| `1 THRU 8` | Selecciona los fixtures 1 a 8 (también `1 > 8` o `1 / 8`). `8 THRU 1`, en orden inverso. |
| `1 + 3 - 2` | Suma y quita. `1,3,5` es lo mismo que `1 + 3 + 5`. Empezar por `+ 5` o `- 5` cambia la selección que ya hay. |
| `GROUP 2` | El grupo de fixtures 2 (en el orden del Patch). `GROUP 1 THRU 3`: los grupos 1 a 3. |
| `ALL` | Todos los fixtures, por orden de número (después de NEXT / PREV, vuelve a toda la selección). |
| `@ 50` | Dimmer al 50 %. `@ 5` es 50 % (un dígito son decenas). |
| `@ FULL` / `@ OUT` | Dimmer a tope o a cero. `@ @` también es a tope. |
| `@ 0 THRU 100` | Abanico de dimmer, del 0 % en el primero al 100 % en el último. |
| `@ + 10` / `@ - 10` | Sube o baja el dimmer un 10 %. |
| `POS 1`, `COL 2`, `BEAM 3`, `INT 4`, `PAL 5` | Aplica la paleta de posición, color, haz, intensidad o de todo con ese número. |
| `LOCATE` | Localizar. |
| `HIGHLIGHT` | Resaltar (alterna). |
| `NEXT` / `PREV` | De una en una por la selección. |
| `REL` | Libera las ediciones de la selección. |
| `CLEAR` | Vacía el programador. |
| `@ 50 TIME 3` | Llega en 3 segundos. `TIME 3` deja puesto el **«Tiempo»** de la cabecera; `TIME 0` lo quita. |
| `5 THRU 8 COPY 1 THRU 4` | Los fixtures del 5 al 8 toman los valores y los FX que tienen del 1 al 4 en el programador (`COPIAR` también vale). |
| `UNDO` / `REDO` | Deshace o rehace el último cambio del programador. |

Se pueden encadenar: `1 THRU 4 @ FULL COL 2` selecciona, pone el dimmer a tope y aplica la paleta de color 2.

Las palabras también valen en español: HASTA, GRUPO, TODO, LLENO, TOPE, CERO, INTENSIDAD, POSICION, COLOR, HAZ, PALETA, LIMPIAR, RESALTAR, LOCALIZAR, SIGUIENTE, ANTERIOR, LIBERAR, TIEMPO, DESHACER, REHACER, IR, ATRÁS, GRABAR, ACTUALIZAR, ELIMINAR… y abreviadas: THR, FL, GRP (o G), CLR, LOC, HI, SIG, ANT, REL.

### Comandos de cuelists

Actúan sobre la **cuelist seleccionada**: la del playback seleccionado, la que abriste en Escenas o la última que creaste.

| Comando | Qué hace |
|---|---|
| `GO` | La cue siguiente. |
| `BACK` | La cue anterior. |
| `GO CUE 3` | Salta a la cue 3. |
| `CUE 3` | Carga la cue 3 en el programador (lo que muestra el escenario en ella) para cambiarla. |
| `REC` | Graba la cue siguiente. `REC CUE 2.5` graba la cue 2.5 (entre la 2 y la 3). |
| `UPD` | Actualiza la cue cargada en el programador o, si no hay ninguna, la que suena. `UPD CUE 4`, la cue 4. |
| `DELETE CUE 4` | Elimina la cue 4 manteniendo el aspecto de las siguientes. |
| `PB 3` | Selecciona el playback 3 de la página actual (y su cuelist). |

Si un comando se para a medias (por ejemplo, no existe la paleta), lo que ya hizo queda hecho y en la línea solo queda la parte que falta por corregir.

### Historial y teclado en pantalla

- **↑ ↓** recorren los últimos comandos.
- **Esc** vacía la línea (con la línea vacía, Esc es «Parar todo»; con grupos aislados en el plano, el primero termina el aislamiento; durante el fundido de «Parar todo con fundido», Esc para todo al momento, aunque haya texto).
- El botón del **teclado** abre un teclado en pantalla para pantallas táctiles, con números, THRU, @, FULL, OUT, GROUP, INT, POS, COL, BEAM, PAL, HIGHLIGHT, REL, CLEAR, NEXT, PREV, ALL, LOCATE, CLR y las teclas de cuelists (CUE, el punto decimal, REC, UPD, GO, BACK, DELETE, PB). CLR vacía la línea; CLEAR, el programador. Se queda abierto mientras eliges fixtures.

## Grabar

### La ventana «Grabar»

Pulsa **«Grabar…»**:

1. En **Grabar en**, elige:
   - **«Escena nueva»**: una escena estática o, si el programador tiene FX, una escena FX con sus valores base y sus FX.
   - **«Nueva cuelist»**: el programador será la cue 1 de una cuelist nueva. Con **«Ponerla en el primer playback libre»** marcada, aparece también en Playbacks.
   - **Una cuelist que ya existe**: se graba como una cue suya. La cuelist seleccionada aparece elegida por defecto.
2. Escribe el **Nombre** (y, en una cue, el número en **Cue**: vacío, el siguiente; `2.5` va entre la 2 y la 3).
3. Para una escena o una cuelist nueva: **«Añadir al grupo»** (o «Sin grupo») y **«Prioridad (0-10)»**.
4. Para una cue: **«Solo esta cue (lo que cambia no pasa a las siguientes)»** y **«Todos los valores (bloqueo)»** (también los valores iguales a lo que hereda, para que se vea igual hagan lo que hagan las cues anteriores). Si el programador tiene de más de un tipo, **«Qué grabar»** deja elegir solo unos atributos: **Intensidad**, **Color**, **Posición**, **Haz** y **FX** (los FX, sin los valores de su canal, que van con su atributo). Al abrir la ventana está todo marcado. Si grabas o actualizas solo unos atributos, el programador no se vacía y conserva el resto.
5. Pulsa **«Grabar»** (o «Grabar la cue N»).

Una cue guarda solo lo que el programador cambia respecto a lo que dejan en el escenario las cues anteriores. Si el número de cue ya existe, se pregunta qué hacer: **«Fusionar»** (el programador entra en la cue), **«Sustituir»** (la cue guarda solo lo del programador; mantiene su nombre y sus tiempos) o **«Insertar detrás»** (una cue nueva entre esta y la siguiente).

**«Limpiar el programador después de grabar»** vacía el programador después de cada grabación y actualización. La opción se recuerda.

### Snapshot

El menú **«Snapshot»** tiene:

- **«Guardar las ediciones en una escena»**: mete los valores del programador en una escena estática que ya existe. Los FX no entran (una escena estática no los tiene) y un aviso lo dice; para guardarlos, usa **«Grabar…»**.
- **«Todo lo que sale, en una escena nueva…»**: todo lo que muestran ahora las luces (escenas, ediciones en vivo y el mezclador, sin el gran master) pasa a ser una escena estática nueva, en cada fixture con luz. Si «Resaltar» está activo, hay que quitarlo antes («Quitar resaltado»). Deja fuera los efectos especiales protegidos, aunque estén disparando.
- **«Solo las ediciones, en una escena nueva…»**: también con FX (la escena nueva es una escena FX).

### Editar escenas y cues

- **Una escena estática o FX**: desde Directo o Escenas, **«Editar en el programador»** la carga en el programador. Cambia lo que quieras y, en [Escenas](escenas.md), pulsa **«Guardar el programador en esta escena»**.
- **Una cue**: al cargarla (doble clic en la cue en Escenas, «Cargar», o `CUE 3`), aparece una barra «Editando la cue 3 de «Canción 1»». Cambia los valores y pulsa **«Actualizar ▾»**: **«Actualizar la cue 3 (sigue en las siguientes)»** o **«Solo esta cue (las siguientes mantienen su aspecto)»**. La **×** deja de editar la cue (el programador mantiene sus valores). **«Solo unos atributos…»** mete en la cue solo los que elijas (por ejemplo, el color), y el resto de la cue no cambia.

### Actualizar lo que suena

Con un show en marcha, cambia lo que quieras en Programar y pulsa **«Actualizar…»**, en la cabecera. Una ventana lista lo que está sonando y tiene alguno de los canales o FX que has cambiado:

- **Escenas** estáticas y FX, con el grupo que las toca.
- **La cue en curso** de cada cuelist. Si marcas una cue, aparece **«Solo estas cues (las siguientes mantienen su aspecto)»**; sin marcarlo, el cambio sigue en las cues siguientes.
- **Las paletas** de las que vienen esos valores. Al actualizar una, cambian todas las escenas y cuelists que la usan; la ventana dice cuántas son.

Sale marcado lo que ahora manda en las luces. Lo que queda por debajo de otra escena dice «otra manda por encima» y sale sin marcar, y las paletas también. Cada elemento recibe solo los canales y los FX que ya tenía: «Actualizar» nunca le añade fixtures ni canales nuevos. Si has cambiado algo que nada de lo que suena tiene, la ventana lo cuenta y se queda en el programador; para guardarlo, usa **«Grabar…»**. También se quedan ahí los cambios en efectos especiales protegidos (actualizar nunca dispara uno) y un FX solo de pan o solo de tilt donde suena uno de pan/tilt.

Las escenas de pasos, las super escenas y los Colour FX (también los mappings) no salen en la lista: cámbialas en [Escenas](escenas.md). Con **«Limpiar el programador después de grabar»**, el programador se vacía solo si todo lo que tenía está guardado en lo que has actualizado.

## Limpiar el programador

- **«Restablecer todo»** (o `CLEAR`): libera todo el programador, valores y FX.
- **«Restablecer selección»** (o `REL`): solo los fixtures seleccionados.
- La **×** de una tarjeta o de un fader: solo ese canal.
- Las flechas **Deshacer** y **Rehacer**, al lado de la línea de comandos (también **Ctrl+Z** y **Ctrl+Y**, o `UNDO` y `REDO`), deshacen y rehacen los cambios de valores y de FX, uno a uno, hasta 100; mover un fader es un solo cambio. Al pasar el ratón dicen qué deshacen: «Deshacer: Color · 6 fixtures». La selección se queda como está. Se empieza de cero al cargar una escena o una cue, al cambiar el Patch y al actualizar o borrar una paleta. Si habías cargado una cue y deshaces un **«Restablecer todo»**, vuelven sus valores, pero para actualizarla hay que cargarla otra vez.

Qué pasa con la edición en vivo al lanzar una escena, y su prioridad frente a las escenas, se decide en [Opciones](opciones.md#reproducción).

## Aparcar

**«Aparcar»**, en la cabecera (tras «Restablecer selección»), aparca los valores que el programador tiene en los fixtures seleccionados: pasan a la salida con sus [límites](patch.md#límites) (sin el gran master), por encima de todo, y el programador los suelta. Los valores de los demás fixtures siguen en el programador, y los FX del programador no se aparcan. Está desactivado si la selección no tiene valores. Si después cambias los límites, lo aparcado no cambia. Un efecto especial protegido se aparca apagado. Para desaparcar, usa el menú del fixture en el Patch (clic derecho): consulta [Aparcar canales](patch.md#aparcar-canales).
