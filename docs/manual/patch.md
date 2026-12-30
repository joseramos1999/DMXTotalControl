# Patch

![La página Patch](img/patch.png)

**Patch** (F5) tiene los fixtures de tu montaje: qué son, en qué universo y dirección están, su número, los grupos de fixtures y dónde están en el escenario.

En la cabecera eliges la vista y tienes las herramientas para añadir:

- **«Lista»**: todos los fixtures por dirección.
- **«Canales»**: los 512 canales de cada universo, con los fixtures encima.
- **«Plano 2D»**: el escenario visto desde arriba.
- **«Revisar»**: la [revisión del montaje](patch.md#revisar-el-montaje), con cuántos problemas graves (en rojo) o avisos (en naranja) hay, o un visto verde.
- **«Importar»**, **«Matriz LED»** y **«Añadir fixtures»**.
- Con fixtures aparcados, **«N aparcados · Desaparcar todo»**: cuántos hay y el botón para desaparcarlos todos (consulta [Aparcar canales](patch.md#aparcar-canales)).

## Añadir fixtures

1. Pulsa **«Añadir fixtures»**.
2. Elige el **Fabricante** y el **Modelo**. O escribe en «Buscar fabricante o modelo…» y busca en toda la biblioteca, sin saber el fabricante: arriba salen los que ya están en el show. **«En este show»**, el primero de los fabricantes, enseña solo esos.
3. En el panel **Patch**:
   - **Nombre**: el que verás en todo el programa (por defecto, el del modelo).
   - **Modo**: el modo DMX, con su número de canales.
   - **Cantidad**: cuántos iguales.
   - **Universo** y **Dirección**: la dirección se pone sola en la primera libre del universo.
   - **Separación**: canales libres entre un fixture y el siguiente.
   - Con más de uno, **«Crear un grupo con ellos»** y el nombre del **Grupo**.
4. Abajo se ve qué direcciones van a usar («Usa las direcciones 1 a 20»). Si no caben en lo que queda de universo, pasan al siguiente. Si el modo tiene más *DMX break* (un fixture GDTF con dos entradas DMX), un aviso te pide patchear también su modo «(DMX break 2)», en su propia dirección.
5. Pulsa **«Patchear fixture»** o **«Patchear N fixtures»**.

La ventana se queda abierta para seguir añadiendo, con la dirección ya en la siguiente libre. Si algo no se puede patchear (las direcciones están ocupadas, por ejemplo), el motivo aparece en rojo abajo. Pulsa **«Cerrar»** al terminar.

Para dimmers sueltos, elige **Generic › Generic Dimmer**: en lugar de modo, pides cuántos **Canales**.

**«Buscar en GDTF-Share…»**, abajo, abre [GDTF-Share](fixtures.md#gdtf-share): descarga el fixture y pulsa **«Patchearlo»** para dejarlo elegido aquí.

> **Consejo:** si no encuentras tu fixture, búscalo en GDTF-Share, descarga la [Open Fixture Library](fixtures.md#open-fixture-library), importa su GDTF o créalo en la página [Fixtures](fixtures.md).

## La lista

Columnas: casilla de selección, **#** (número), **NOMBRE**, **DIRECCIÓN** (universo . dirección), **CANALES**, **FIXTURE** (fabricante y modelo), **MODO**, **INVERTIR** (pan y tilt) y el botón de identificar. Tras el nombre, un **escudo** marca un [efecto especial protegido](patch.md#efectos-especiales-protegidos) y un **candado**, un fixture con canales [aparcados](patch.md#aparcar-canales). Encima, **«Buscar»** deja en la lista solo los fixtures que tienen todo lo que escribes: parte del nombre, el fabricante, el modelo, el modo o el tipo («wash»), el número (`12` o `#12`), la dirección (`101`), el canal de un universo (`2.101`: el fixture que lo ocupa) o un universo entero (`2.`). Al lado dice cuántos hay. Mientras buscas, **«Todos»** selecciona los que se ven; lo que ya estaba seleccionado sigue seleccionado aunque no se vea. **Esc** o la **×** la vacían.

- **«Agrupar por fixture»** los agrupa por modelo, con una casilla para seleccionar todos los de cada modelo. Un clic en la cabecera de un modelo lo pliega (oculta sus fixtures) o lo despliega.
- **Doble clic** en un fixture lo edita.
- Un fixture **sin su definición** (por ejemplo, de un show traído de otro ordenador) lleva un aviso naranja tras el nombre, y en **FIXTURE** y **MODO** el modelo y el modo con los que se guardó (el modelo, en naranja); pasa el ratón por el aviso para ver qué hace mientras tanto (consulta [Fixtures](fixtures.md#fixtures-sin-su-definición)). Al agruparlos va aparte de los demás, y el [plano](patch.md#iconos-colores-y-leyenda) lo marca igual. Si tiene varios canales, **«Límites»** no se puede usar en él.
- Arriba, la etiqueta **«Faltan definiciones»** (naranja) o **«Fixtures del show»** (gris; naranja si tu biblioteca tiene otra versión con otros canales) aparece cuando el show tiene fixtures sin su definición, o tipos que tu biblioteca no tiene o tiene con otros canales; abre «Fixtures de este show» (consulta [Fixtures](fixtures.md#los-fixtures-viajan-con-el-show)).

## Seleccionar

Las herramientas de la barra trabajan sobre la selección:

- **Clic** selecciona; **Ctrl+clic** añade o quita; **Mayús+clic** selecciona todos los fixtures desde el último que pulsaste hasta ese (en ese sentido, que es el orden de la selección), y **Ctrl+Mayús+clic** los añade. **«Todos»** y **«Ninguno»**. La casilla de una fila añade o quita su fixture (como Ctrl+clic); con Mayús, añade todos desde el último que pulsaste.
- **«Identificar»**: los fixtures seleccionados parpadean en blanco para encontrarlos en el escenario. **«Dejar de identificar»** lo para (también se para al salir de la página). El botón de cada fila identifica solo ese fixture. La lista se queda donde estaba. Los efectos especiales protegidos nunca se identifican (parpadear un CO2 lo dispararía), ni los fixtures de varios canales sin su definición (no se sabe qué hace cada canal): un aviso dice cuántos se quedaron fuera. Si todos los seleccionados son de esos, **«Identificar»** no se puede usar.
- **Invertir pan** e **invertir tilt** (los iconos de flechas): para los fixtures que lo tienen.
- **«Límites»**, el botón de la **llama** (**«Efecto especial»**), **«Editar»**, **«Redireccionar»**, **«Numerar»**, el botón de las **dos hojas** (**«Duplicar…»**, **«Copiar programación de…»** y **«Cambiar fixture…»**), **«Crear grupo»** y **«Eliminar»**: se explican a continuación.

**Clic derecho** en una fila de la lista, o en un fixture del plano 2D sin mover el ratón, abre el menú del fixture; si el fixture no estaba seleccionado, primero lo selecciona. Arriba dice sobre qué actúa: el fixture (su número, su nombre, su dirección y su tipo) o cuántos hay seleccionados y cuáles. Debajo, con los mismos iconos que la barra: **«Identificar»** (mientras hay fixtures parpadeando, **«Dejar de identificar»**, con cuántos son); en **Ajustes**, **«Límites…»**, **«Efecto especial…»** (con el escudo de la lista si hay efectos protegidos), **«Editar…»** (con un solo fixture; con varios dice «De uno en uno»), **«Cambiar fixture…»** y el interruptor **«Proteger del gran master»**; en **Aparcar**, que a la derecha dice cuántos de la selección están aparcados, **«Aparcar como está ahora»**, **«Aparcar apagado»** y, con algún fixture aparcado en la selección, el interruptor **«También en blackout»** y **«Desaparcar»**; y en **Todo el show**, con fixtures aparcados, **«Desaparcar todo»**, que desaparca todos los del show, no solo los seleccionados. Un interruptor a medias, con cuántos lo tienen (3/4), quiere decir que solo algunos de los seleccionados lo tienen: al pulsarlo, se activa en todos. Con el ratón quieto sobre la mayoría de las entradas, una nota al lado del menú dice qué hacen.

## Direcciones y universos

- **Editar un fixture**: selecciona uno y pulsa **«Editar»** (o doble clic). Puedes cambiar **Nombre**, **Modo**, **Universo**, **Dirección** y **Número**, y pulsar **«Aplicar»**. Con otro modo, las escenas, las cues, las paletas y los FX pasan a los canales nuevos; la ventana dice antes cuántas cambian y qué se pierde.
- **Redireccionar varios**: selecciónalos y pulsa **«Redireccionar»**. Elige **Universo**, **Dirección inicial** y **Separación**: reciben direcciones seguidas, en el orden en que los seleccionaste (el de los números del plano).
- **Arrastrar en la vista Canales**: elige el universo arriba y arrastra un fixture a otra dirección. La sombra se ve en verde si cabe y en rojo si los canales no están libres. Arriba se ve cuántos de los 512 canales están en uso. Doble clic en un fixture lo edita. El clic derecho abre su menú. Para pasarlo a otro universo, párate un momento sobre el botón de ese universo sin soltarlo.

Los universos se crean y se conectan a las interfaces en [Salidas](salidas.md).

## Números de fixture

Cada fixture tiene un **número**, que es el que usa la [línea de comandos](programar.md#línea-de-comandos) de Programar (`1 THRU 8 @ FULL`). Un fixture nuevo recibe el número siguiente al último.

- Cambia uno en **«Editar»** › **Número**.
- Para numerar varios seguidos, selecciónalos, pulsa **«Numerar»** y escribe el **Primer número**: se numeran en el orden en que los seleccionaste (el de los números del plano).

### Duplicar fixtures y copiar su programación

Selecciona los fixtures y pulsa el botón de las **dos hojas** de la barra.

**«Duplicar…»** añade copias al show. Elige cuántas (**«Copias»**), el **«Universo»** y la **«Dirección inicial»**: van a las siguientes direcciones libres a partir de ahí, saltando las ocupadas, y si hace falta se añaden universos. Cada copia tiene el modelo, el modo, los límites, el icono, la altura y la orientación de su fixture, se llama igual con el número siguiente («Par 8» → «Par 9»), y queda a su lado en el plano y en los mismos grupos (menos los que tienen forma de rejilla). Con **«Copiar también su programación»**, hace además lo mismo que él en las escenas, las cues, los pasos, las paletas, los FX y los valores estáticos de las super escenas.

**«Copiar programación de…»** es para fixtures que ya están en el Patch: los seleccionados harán lo mismo que los que elijas en la lista, uno a uno en el orden en que los marques (la ventana muestra las parejas). Si marcas menos, se vuelve a empezar por el primero. Antes de copiar, la ventana dice cuántas escenas y cuelists cambiarán y qué se pierde. Solo cambian aquellas en las que está el fixture de origen: ahí, lo que hacía el otro se sustituye. **«Deshacer»**, en la misma ventana, lo deja todo como estaba.

- **De otro tipo**: la programación pasa por lo que hace cada canal. El pan y el tilt, por grados; los colores, por mezcla o por la posición más parecida de la rueda; los gobos y el estrobo, por su nombre. Lo que el otro fixture no tiene sale en la lista «No tienen nada parecido».
- **Efectos especiales protegidos** y fixtures sin su definición: solo entre fixtures del mismo tipo.
- **No cambian** los Move FX, los Curve FX, los Colour FX (tampoco los mappings), los mapeos ni las selecciones guardadas. Si el fixture de origen está en alguno de esos efectos, la ventana dice en cuántos.

En la línea de comandos de Programar, `COPY` hace lo mismo con lo que hay en el programador: consulta [Línea de comandos](programar.md).

### Cambiar el modelo o el modo sin perder la programación

Si llega otro aparato, o el mismo en otro modo, no hace falta borrar y volver a patchear. Selecciona los fixtures (para todos los de un tipo, haz clic en él en la leyenda del plano) y elige **«Cambiar fixture…»** en el menú de las **dos hojas** o en el del clic derecho. Se abre la biblioteca: elige el modelo y el modo nuevos.

Antes de cambiar nada, la ventana dice cuántas escenas y cuelists cambiarán, qué se pierde (**«No tienen nada parecido»**) y cuántos fixtures van a otra dirección. **«Cambiar»** lo hace, y **«Deshacer»**, en la misma ventana, deja el patch y la programación como estaban.

- La programación pasa por lo que hace cada canal, como en «Copiar programación de…»: el pan y el tilt, por grados; los colores, por mezcla o por la posición más parecida de la rueda; los gobos y el estrobo, por su nombre. Pasan también los valores de las paletas, los pasos, los valores estáticos de las super escenas, los límites y las opciones de los canales.
- Cada fixture conserva su nombre, su número, sus grupos y su sitio en el plano. Si con más canales no cabe en su dirección, va a la siguiente libre.
- **Efectos especiales protegidos**: con otro modelo empiezan sin programación, porque otra máquina puede disparar con otros valores. Con otro modo de la misma, la conservan.
- **No cambian** los Move FX, los Curve FX ni los Colour FX (tampoco los mappings): revísalos.
- Después del cambio, los editores ya no pueden deshacer lo que se hizo antes de él.

## Grupos de fixtures

Los grupos de fixtures sirven para seleccionar de un clic en Patch y en Programar (`GROUP 2` en la línea de comandos), y cada uno tiene su tira en el [mezclador](directo.md#mezclador). También se usan en el SHOW (rueda de color, rejilla XY, paletas, dimmer y velocidad de movimiento) y en los mapeos.

1. Selecciona los fixtures.
2. Pulsa **«Crear grupo»** y escribe su nombre (por ejemplo, `Wash frontal` o `Spots`).

El panel **«Grupos de fixtures»** de la izquierda los muestra con su número de fixtures. Un clic en un grupo selecciona sus fixtures (en la vista «Plano 2D», lo aísla: consulta [Aislar un grupo en el plano](patch.md#aislar-un-grupo-en-el-plano)); **Ctrl+clic** o **Mayús+clic** los añade. Clic derecho:

- **«Renombrar»**.
- **«Subir»** y **«Bajar»**: lo mueven en la lista.
- **«Añadir la selección»**: suma al grupo los fixtures seleccionados que no tenía.
- **«Sustituir por la selección»**: el grupo pasa a tener los fixtures seleccionados.
- **«Guardar la selección aquí…»**: consulta [Selecciones](patch.md#selecciones).
- Patrones de selección, en el orden del grupo: **«Seleccionar los impares»**, **«Seleccionar los pares»**, **«Seleccionar en orden inverso»**, **«Seleccionar la primera mitad»**, **«Seleccionar la segunda mitad»**, **«Seleccionar de los extremos al centro»** y **«Seleccionar del centro a los extremos»**.
- **«Eliminar grupo»**.

**El orden de los grupos** lo eliges tú: arrastra un grupo por su asa (a la izquierda de su nombre) hasta otro sitio de la lista, o usa «Subir» y «Bajar». **«A–Z»**, en la cabecera del panel, los ordena alfabéticamente (los números, como números: «Truss 2» antes que «Truss 10»). Los grupos nuevos van al final. El orden se guarda con el show, y es el mismo en Programar y en los números de `GROUP` de la línea de comandos.

### Selecciones

Una **selección** es una parte ordenada de un grupo: por ejemplo, los spots de un grupo de seis tomados de los extremos al centro. El orden importa, porque los abanicos y los FX lo siguen.

1. Selecciona los fixtures en el orden que quieras (o con un patrón del menú del grupo).
2. Pulsa el **+** del grupo (o «Guardar la selección aquí…») y escribe un nombre.

Las selecciones aparecen bajo su grupo. Un clic selecciona sus fixtures en su orden, aquí y en Programar. Clic derecho: **«Renombrar»** y **«Eliminar la selección»**. La flecha a la izquierda del grupo oculta o muestra sus selecciones.

## Plano 2D

El plano muestra el escenario visto desde arriba, con **PÚBLICO** abajo. Sirve para seleccionar en Programar, para ver lo que sale y para los efectos de color colocados en el plano. Al abrir un show o el plano, los fixtures que no tienen sitio en él se colocan solos en una cuadrícula; los que comparten un mismo punto o están en la esquina del plano se quedan donde están, salvo en un show de QLC+. Al abrir el show, la [revisión del montaje](patch.md#revisar-el-montaje) dice cuáles se colocaron solos. **«De frente»**, abajo a la izquierda, enseña el montaje como lo ve el público, con el suelo abajo: cada fixture según la altura a la que cuelga, no según lo atrás que está. El plano de Programar también lo tiene.

En la cabecera del plano:

- **«Ancho (m)»** y **«Fondo (m)»**: el tamaño del escenario, hasta 200 m. Lo agrandan o lo reducen por la derecha y por delante; un fixture que quede fuera de un escenario más pequeño se queda donde está.
- **«Colocar automáticamente»**: reparte todos los fixtures.

Fuera del escenario, en el medio de cada lado, hay un **«−»** y un **«+»**: quitan o añaden 1 m a ese lado (a la izquierda, a la derecha, al fondo o delante, del lado del público); mantenlos pulsados para varios metros. Los fixtures se quedan donde están en el escenario: a la izquierda y al fondo se mueven con ese lado, igual que el punto al que apunta [Follow](programar.md#follow-apuntar-a-un-punto), y la franja nueva aparece en ese lado. Mientras el ratón está sobre ellos, la vista del plano no cambia y los botones no se mueven, así que puedes pulsar varias veces seguidas; al apartarlo, el plano vuelve a ajustarse (si habías hecho zoom o movido la vista, se queda como está). El **«−»** de un lado solo funciona si ningún fixture está a 1 m o menos de él: muévelo antes (al pasar el ratón por encima dice por qué).

Las herramientas (trabajan sobre la selección y en su orden):

- **«En vivo»**: muestra el color, el dimmer, el estrobo y el gobo de cada fixture, y cada píxel de las barras y matrices.
- **«Etiquetas»**: qué dice el plano debajo de cada fixture: «Nombre», «Número», «Dirección», «Número y nombre», «Número y dirección» o «Sin etiquetas». Se recuerda, independiente de la del plano de Programar.
- **«Seleccionar»**: clic para seleccionar (**Ctrl+clic** o **Mayús+clic** añade o quita, **Alt+clic** quita) o arrastra sobre el escenario vacío con la herramienta elegida tras «Mover».
- **«Mover»**: arrastra los fixtures (se mueve toda la selección) o la vista. De frente, subirlos o bajarlos cambia su altura.
- **«Recuadro»**, **«Lazo»** y **«Trazo»**: lo que dibuja ese arrastre, como en el [plano de Programar](programar.md#plano-2d). El recuadro numera los fixtures en el sentido en que lo dibujas, el lazo como se lee el plano (primero la fila del fondo) y el trazo en el orden en que los tocas (puede empezar sobre un fixture). Elegir uno vuelve a «Seleccionar». Mientras dibujas se marcan los que van a entrar; al soltar, con **Ctrl** o **Mayús** se añaden a la selección y con **Alt** se quitan.
- **«Cuadrícula»**: «Libre», 10 cm, 25 cm, 50 cm o 1 m: donde caen los fixtures al moverlos.
- **«Aspecto»**: cómo se ven los fixtures seleccionados: «Redondo», «Cuadrado» o «Rectángulo», y su **«Icono»** (consulta [Iconos, colores y leyenda](patch.md#iconos-colores-y-leyenda)).
- **«Colocar»**: los coloca en «Línea», «Línea, de delante a atrás», «Círculo», «Rejilla, por filas», «Rejilla, en zigzag», «Rejilla, por columnas» o «Rejilla, en zigzag por columnas», con la **Separación (cm)** y las **Columnas** de al lado. De frente, «Línea, de arriba abajo» en lugar de «de delante a atrás».
- **«Alinear»**: «Izquierda», «Centro», «Derecha», «Fondo», «Medio», «Frente», «Repartir a lo ancho» y «Repartir a lo hondo». De frente, «Arriba», «Abajo» y «Repartir a lo alto».
- **15°** (clic derecho: hacia el otro lado) y **90°**: giran la selección.
- **«Altura y orientación»**: a qué altura cuelgan los fixtures seleccionados y hacia dónde miran las cabezas móviles, para [Follow](patch.md#altura-y-orientación-follow).

Las cabezas móviles llevan una pequeña flecha en el borde (una muesca, cuando el plano las muestra pequeñas): hacia dónde miran. Las etiquetas de los fixtures muy juntos se ocultan para no pisarse (un número corto sigue a la vista si cabe): acerca el zoom para leerlas. Un **escudo** arriba a la izquierda marca un efecto especial protegido (tenue; rojo con los efectos armados; con un anillo que late mientras dispara) y un **candado** arriba a la derecha, un fixture aparcado.

La **rueda** hace zoom, el **botón derecho** o el central arrastran la vista y un doble clic con ellos la centra. Los botones de la esquina también hacen zoom, y **«Encuadrar»** acerca la vista a la selección (sin selección, el grupo aislado o, si no hay ninguno, todo el escenario; otra vez, vuelve a todo el escenario). Un clic derecho sin mover el ratón (o mantener el dedo sobre un fixture) abre el [menú del fixture](patch.md#seleccionar). En una pantalla táctil, **dos dedos** acercan, alejan y mueven la vista.

> **Consejo:** coloca los fixtures en el orden en que quieres que corran los efectos: selecciónalos de izquierda a derecha y usa «Colocar › Línea».

### Truss, pantallas y una imagen de fondo

El botón **«Escenario»** añade al plano lo que no es un fixture: **«Añadir un truss»**, **«Añadir una pantalla LED»**, **«Añadir una tarima»** y **«Añadir un texto»**. Son solo dibujos: no cambian la salida DMX y no se seleccionan con los fixtures. También se ven en el plano de Programar.

- Aparecen en el centro del escenario. Con **«Mover»**, arrástralos a su sitio (siguen la «Cuadrícula»); un clic abre sus ajustes: **Nombre**, **Largo**, **Fondo**, **Giro** y **«Eliminar»**.
- **Repartir fixtures en un truss:** selecciónalos en orden y usa **«Colocar» › «A lo largo de…»** con el nombre del truss, o **«Colocar aquí la selección»** en sus ajustes. Si después mueves el truss, los fixtures no van con él.
- **«Imagen de fondo…»** pone debajo del plano una imagen, por ejemplo el plano de la producción. No admite PDF: guárdalo antes como imagen.
- **«Escala de la imagen…»** la ajusta a su tamaño real: dibuja una línea sobre una distancia que conozcas y escribe cuántos metros mide. Después, con **«Mover»**, arrástrala a su sitio.
- **«Bloqueado»** deja todo esto quieto mientras mueves los fixtures.

Se guarda con el show. La imagen no va dentro: el show recuerda dónde está el archivo, así que cópialo junto al show si lo llevas a otro ordenador. Allí, al abrir el show, elígelo con «Buscar en una carpeta…».

### Iconos, colores y leyenda

Cada fixture lleva en el plano el icono de lo que es: cabeza móvil, escáner, wash o PAR, barra LED, estrobo, blinder, dimmer o convencional, láser, humo, hazer, chorro de CO2, llama, chispas frías, confeti, burbujas, nieve, ventilador, efecto u otro. Lo dice su tipo de fixture, salvo que el nombre de su modelo diga más: un «Effect» llamado «CO2 Jet» es un chorro de CO2 y un dimmer llamado «Blinder» es un blinder, pero una cabeza móvil llamada «Beam» o «Wash» sigue siendo una cabeza móvil. Un dimmer genérico, que puede estar en lugar de cualquier fixture, toma el icono de su propio nombre («CO2 1», «FLAME 3», «BLINDER1»). Las barras LED y las matrices muestran sus celdas; los demás fixtures con varias celdas (un blinder de varias lámparas, un estrobo de varios segmentos) llevan el icono al lado de sus celdas.

Para elegirlo a mano, selecciona los fixtures y usa **«Aspecto» › «Icono»**; **«Automático»** vuelve al suyo. El icono elegido se guarda con el show.

Cada tipo de fixture del show tiene además su color, en el icono y en el borde, el mismo cada vez que abres el show: dos tipos con el mismo icono se distinguen por el color. Un icono elegido a mano en un fixture de la biblioteca no cambia su color. En vivo, los fixtures encendidos muestran su luz y los apagados, su icono.

La **leyenda**, arriba a la izquierda del plano, lista los tipos de fixture con su icono, su color y cuántos hay (los dimmers genéricos, por lo que representan). Un clic en un tipo selecciona todos sus fixtures, también en el plano de Programar; **Ctrl+clic** o **Mayús+clic** los añade a la selección y **Alt+clic** los quita. Un clic en su título la pliega o la despliega, y se recuerda. El escenario se coloca al lado o debajo de la leyenda, para que no tape ningún fixture.

### Aislar un grupo en el plano

En la vista «Plano 2D», un clic en un grupo del panel «Grupos de fixtures» lo **aísla**: los demás fixtures quedan bloqueados y atenuados en el plano, y nada los selecciona ni los mueve: ni un clic, ni el recuadro, el lazo o el trazo, ni la leyenda, ni «Mover» (un clic sobre uno no hace nada, y el dibujo puede empezar encima). Así es fácil seleccionar parte de un grupo en un plano lleno de fixtures y hacer grupos más pequeños con ella. De la selección se quedan solo los fixtures del grupo que ya estaban seleccionados. El grupo aislado lleva un borde grueso y un ojo, y junto a la leyenda del plano una etiqueta dice qué grupo ves y cuántos fixtures tiene.

- **«Todos»** selecciona todos los fixtures del grupo, igual que **Ctrl+clic** en el grupo. **Ctrl+clic** en otro grupo lo aísla también y añade sus fixtures a la selección: se ven los dos («Solo «Spots» y «Washes» · 8 fixtures») y «Todos» selecciona los de los dos.
- En la leyenda, un clic en un tipo selecciona solo sus fixtures del grupo; los tipos que no tienen ninguno se ven atenuados.
- Un clic en otro grupo lo aísla en su lugar; un patrón de selección de su menú aísla antes ese grupo. Un clic en una selección selecciona siempre todos sus fixtures: si alguno está bloqueado, antes aísla el grupo de la selección o, si tiene fixtures de otros grupos, termina el aislamiento.
- Después de **«Crear grupo»**, el grupo sigue aislado: puedes seguir dividiéndolo en más grupos.
- Para terminar: otro clic en un grupo aislado, la **×** de la etiqueta o **Esc**. También termina al pasar a «Lista» o «Canales» o al abrir otro show; un grupo eliminado sale del aislamiento. No se guarda con el show.

En las vistas «Lista» y «Canales», un clic en un grupo sigue seleccionando sus fixtures, como siempre.

### Altura y orientación (Follow)

Para que [Follow](programar.md#follow-apuntar-a-un-punto) apunte bien todas las cabezas móviles a un punto, cada una necesita saber dónde está. Coloca las cabezas en el plano donde están de verdad, selecciónalas y pulsa **«Altura y orientación»**. La altura sirve para cualquier fixture (la enseña el plano visto de frente); lo demás, solo para las cabezas. Lo que cambies se aplica al momento a todas las seleccionadas y se guarda con el show:

| Campo | Qué es |
|---|---|
| **Altura** | A cuántos metros del suelo del escenario está el fixture; en una cabeza, su eje (sin ajustar: 4 m colgado, 0 m de pie). |
| **Montaje** | **«Colgada»** (de una vara o un truss, boca abajo) o **«De pie»** (en el suelo). |
| **Orientación** | Hacia dónde va el haz con el pan en el centro y el tilt inclinado hacia delante. 0° es hacia el público y gira en el sentido de las agujas del reloj; es el mismo giro que el de los botones 15° y 90°, y la flecha del plano lo muestra. |
| **Recorrido de pan** / **de tilt** | Los grados que recorre cada eje. «Su definición» usa los de la definición del fixture; si no los trae se usan 540° y 270°, y se avisa en naranja. |
| **Pan al revés** / **Tilt al revés** | Si con Follow una cabeza gira o se inclina hacia el lado contrario. Solo afecta a Follow; las inversiones del Patch están en [Límites](patch.md#límites). |

«(distintas)» indica que las cabezas seleccionadas no tienen el mismo valor; al cambiarlo, todas toman el nuevo.

## Límites

Selecciona fixtures y pulsa **«Límites»**:

- **Dimmer**, **Pan** y **Tilt**: el rango permitido, de 0 a 100 %. Por ejemplo, un dimmer que no pase del 80 % o un tilt que no apunte al público. Mueve los extremos o escribe los números.
- **«Invertir pan»**, **«Invertir tilt»** e **«Intercambiar pan y tilt»** (para cabezas colgadas al revés o giradas). Es una corrección física: hace que esas cabezas se muevan como las demás, y el espejo de un FX no la tiene en cuenta (consulta [El espejo](programar.md#el-espejo)). Con varios fixtures de los que solo algunos están invertidos, sale apagado con «(solo algunos)», como el botón de la barra, y al activarlo se invierten todos.
- **«Restablecer»**: sin límites ni ejes invertidos o intercambiados.
- **«Proteger del gran master»**: el gran master no baja ninguno de sus canales, actúe solo sobre la intensidad o sobre todos: la luz de sala, un servidor de medios, un hazer. Los masters de grupo, los dimmers de escena, el Blackout y el [fundido a negro](directo.md#fundido-a-negro) sí lo bajan. Con varios fixtures de los que solo algunos están protegidos, sale apagado con «(solo algunos)», y al activarlo se protegen todos. También está en el [menú del fixture](patch.md#seleccionar), en **Ajustes**, como interruptor: encendido cuando todos los seleccionados lo están y a medias, con cuántos (3/4), cuando solo algunos; al pulsarlo a medias, se protegen todos. En la lista, un **ancla** tras el nombre («Protegido del gran master: no baja con él»); en el plano 2D, del Patch y de Programar, un ancla abajo a la izquierda (en una barra, a su derecha). «Restablecer» no quita la protección. Se guarda con el show, en cada fixture, e [importar el patch de otro show](patch.md#importar-de-otro-show) la trae. QLC+ no la lee: allí el gran master baja el fixture.

Con un solo fixture, la lista **Canales** permite decidir para cada canal:

- **Fundidos**: si sigue los tiempos de fundido. Apagado, salta directamente a su valor (útil en ruedas de color y gobos).
- **Dimmer**: si lo escalan el gran master, los masters de grupo y los dimmers de escena. El gran master, además, solo escala la luz (consulta [Masters](directo.md#masters)). Si el fixture está protegido del gran master, solo lo escalan los masters de grupo y los dimmers de escena.

Los límites actúan en la salida: escenas, efectos y edición en vivo conservan sus valores, pero lo que sale los respeta. En un pan o un tilt de 16 bit, el límite va sobre los dos canales juntos, así que un movimiento lento sigue suave. Con varios fixtures se ven los valores del primero que tiene cada control, y lo que cambies se aplica a todos los que lo tienen.

## Efectos especiales protegidos

Un **efecto especial protegido** solo dispara con los efectos armados, desde escenas, cuelists y chasers, y cada disparo dura como mucho su tiempo máximo. Cómo se arman y qué los dispara se explica en [Directo](directo.md#efectos-especiales-protegidos).

**Cuáles lo son.** Las máquinas de **CO2**, **llamas**, **chispas frías** y **confeti** se protegen solas; las de **burbujas** y **nieve**, no (protégelas a mano si quieres). La clase sale de su tipo de fixture, de las palabras de su definición, del nombre de un dimmer genérico («CO2 1», «FLAME 3», «FUEGO 2», «PIRO 1») o del icono elegido en el plano. Las reglas automáticas solo protegen, nunca quitan la protección: cambiar el nombre o el icono nunca desprotege un fixture; un fixture que pasa a ser de una de esas clases se protege, y un aviso lo dice («CO2 4 es ahora un efecto especial protegido»); un CO2 que desprotegiste a mano sigue desprotegido aunque lo llames «CO2 9».

> **Límites:** «C02» escrito con un cero no se reconoce, y «FOCO2» no es un CO2. Una máquina que no se reconoce no está protegida: comprueba el escudo en la lista y protégela a mano.

**«Efecto especial»** (el botón de la llama, junto a «Límites», o «Efecto especial…» en el menú del fixture) abre sus ajustes para la selección:

- **«Efecto especial protegido»**: quitarlo pregunta antes («¿Quitar la protección?»). Sin ella, el fixture sale como cualquier otro canal: sin armar, sin tiempo máximo y también desde el programador, Identificar, el mezclador y los FX.
- **«Tiempo máximo de disparo»**: de 0,1 a 30 s (por defecto: CO2 3 s, llamas 2 s, chispas 5 s, confeti 2 s, el resto 3 s).
- **«Espera mínima entre disparos»**: de 0 a 60 s (1 s por defecto), desde que se suelta.
- **«Canal de seguridad»**: **«Ninguno»** o el canal del fixture que la máquina necesita para disparar, con sus **«Valores desde / hasta»** (de 0 a 255; «desde» no puede ser mayor que «hasta»). Ese canal solo sale dentro de esos valores mientras el efecto está armado y disparando («desde», si la escena no le da valor); si no, 0. Solo se elige cuando los fixtures seleccionados tienen los mismos canales, y un fixture de un solo canal no puede tener uno («… necesita otro canal para poder disparar»). Si el fixture cambia de modo o de definición y en su lugar queda otro canal, se quita el canal de seguridad, y un aviso lo dice («Se quitó el canal de seguridad de …»). Si el canal tiene una función llamada «Armed», como en las máquinas genéricas de efectos, sus valores se ponen solos al elegirlo.
- **«Según su clase (…)»**: vuelve a la protección y a los tiempos de su clase, sin canal de seguridad.

**Qué canales disparan.** Todos menos el pan, el tilt y el de seguridad, sea cual sea su tipo (intensidad, efecto, altura…): a ellos se aplica el tiempo máximo. El pan y el tilt solo salen con los efectos armados y desde escenas, sin límite de tiempo, y desarmados a 0: una escena que solo apunta la máquina no la dispara. Una máquina que no tiene más que pan y tilt dispara con todos sus canales menos el de seguridad. Un fixture entre dos universos (de un show de QLC+) no dispara nunca: la ventana lo avisa; muévelo a un solo universo.

En la lista, un **escudo** tras el nombre; en el plano, un escudo arriba a la izquierda: tenue normalmente, rojo con los efectos armados y con un anillo que late mientras dispara. **Identificar** nunca los enciende. [Niveles DMX](salidas.md#niveles-dmx) y el plano en vivo muestran lo que sale de verdad: un CO2 desarmado se ve a 0 aunque su escena suene.

La protección se guarda con el show, en su sección de DMX Total Control, e [importar el patch de otro show](patch.md#importar-de-otro-show) la trae. Al abrir un show anterior o de QLC+, un aviso dice una vez qué fixtures son ahora efectos protegidos por su clase («2 fixtures de este show son ahora efectos especiales protegidos: …»); también una máquina de humo cuyo modelo dice «CO2» o un dimmer genérico llamado «Fuego…» o «Fire…». Para cambiarlo, usa «Efecto especial». QLC+ no lee esta protección: abierto en QLC+, el show dispara estos fixtures desde cualquier sitio, sin armar y sin tiempo máximo. Las versiones anteriores de DMX Total Control tampoco la leen: disparan estos fixtures sin armar y, al guardar el show, le quitan la protección a mano, los tiempos y el canal de seguridad. Usa esta versión en todos los ordenadores del show. Desde esta versión, un show guardado con una versión más nueva avisa al abrirlo y antes de guardarlo encima (consulta [Opciones](opciones.md#un-show-guardado-con-una-versión-más-nueva)).

## Aparcar canales

Un canal **aparcado** sale siempre con un valor fijo, por encima de las escenas, las cuelists, los FX, el programador, el mezclador (Full, Flash…), el gran master y Parar todo: el hazer al 30 % toda la noche, una cabeza rota apagada y quieta, la luz de sala. Esc y Blackout nunca lo desaparcan.

En el [menú del fixture](patch.md#seleccionar) (clic derecho en la lista o en el plano), en **Aparcar**, que a la derecha dice cuántos de la selección están aparcados:

- **«Aparcar como está ahora»**: todos sus canales en lo que sale ahora, así que el gran master, el mezclador y los límites de ese momento quedan dentro. No se puede durante la parada de show ni durante un fundido a negro (su luz quedaría aparcada para siempre).
- **«Aparcar apagado»**: los canales de intensidad (dimmers y colores) a 0 y los demás como están ahora; un fixture sin canales de intensidad (una máquina de humo o un hazer de la biblioteca), todo a 0. Durante la parada de show o un fundido a negro, los demás canales se aparcan en lo que el show envía por debajo.
- **«También en blackout»** (un interruptor, con algún fixture aparcado en la selección): encendido, con el Blackout sus intensidades aparcadas siguen con su valor. Apagado, se apagan con el Blackout; el pan, el tilt, el gobo y los demás canales que no son luz siguen siempre aparcados.
- **«Desaparcar»** (con algún fixture aparcado en la selección) y, en **Todo el show**, **«Desaparcar todo»**: todos los aparcados del show, no solo los seleccionados (como el botón de la cabecera del Patch).

En [Programar](programar.md#aparcar), **«Aparcar»** aparca los valores que el programador tiene en los fixtures seleccionados.

Con fixtures aparcados, la cabecera del Patch muestra **«N aparcados · Desaparcar todo»** (en una ventana estrecha, el candado, el número y el botón con solo su icono). En la lista, un **candado** tras el nombre («Aparcado: N canales con un valor fijo en la salida»); en el plano 2D, del Patch y de Programar, un candado arriba a la derecha. En [Niveles DMX](salidas.md#niveles-dmx), un candado en cada canal aparcado.

- Un efecto especial protegido solo se puede aparcar **apagado**: «Aparcar como está ahora» o «Aparcar» de Programar lo aparcan a 0 y lo dicen («Un efecto especial protegido solo se puede aparcar apagado»). Aparcado, no dispara nunca, aunque esté armado; un disparo cortado por aparcarlo sale en el registro como «aparcado». Un fixture aparcado encendido que pasa a estar protegido se aparca apagado; si después se desprotege, sigue aparcado a 0 hasta que lo desaparques. Desaparcado, solo dispara después de soltar su escena y volver a pulsarla.
- Los canales aparcados siguen al fixture si lo redireccionas. Cambiar el modo de un fixture quita sus canales aparcados («Se quitaron los canales aparcados de Spot 3: cambió de modo»), salvo en un efecto protegido, que sigue aparcado apagado. Eliminar un fixture quita los suyos. Un pan aparcado de un fixture con pan y tilt intercambiados sale por el canal del tilt, como el pan.
- La [parada de show](directo.md#parada-de-show) gana a los canales aparcados: un fixture aparcado apagado también se ilumina, y un hazer aparcado sigue aparcado. Un [fundido a negro](directo.md#fundido-a-negro) baja los aparcados sin «También en blackout».

Los canales aparcados se guardan con el show, en su sección de DMX Total Control (importar el patch de otro show no los trae). Al abrir un show con canales aparcados se aplican al momento, y un aviso dice cuáles («2 fixtures aparcados: HAZER, Spot 3 (Patch)»). Abrir otro show o uno nuevo los quita. Al cerrar el programa se sueltan (el escenario queda en reposo), pero siguen en el show. QLC+ no aparca canales: allí suenan como digan sus escenas, y la copia para QLC+ lo avisa («2 fixtures aparcados: QLC+ no aparca canales»). Las versiones anteriores de DMX Total Control no los aplican y, al guardar el show, los quitan, igual que los ajustes de la parada de show. Desde esta versión, un show guardado con una versión más nueva lo avisa (consulta [Opciones](opciones.md#un-show-guardado-con-una-versión-más-nueva)).

> **Sin probar con equipos reales:** aparcar no se ha probado con interfaces, nodos ni hazers reales.

## Matrices y tiras LED

**«Matriz LED»** patchea de una vez una matriz o una tira de píxeles:

1. **Nombre**, **Ancho (píxeles)** y **Alto (píxeles)** (alto 1 para una tira).
2. **Colores**: el orden de cada píxel (RGB, GRB, BGR, BRG, GBR, RBG o RGBW).
3. **Cableado**: «Filas», «Filas, en zigzag», «Columnas» o «Columnas, en zigzag».
4. **Píxel 1**: la esquina donde empieza («Arriba a la izquierda», etc.).
5. **Universo** y **Dirección**.
6. Comprueba el resumen y la vista previa del **orden de los píxeles**, y pulsa **«Patchear»**.

Se crea un fixture por línea de píxeles, un grupo para los efectos de color y su sitio en el plano. Si una línea necesita más de un universo, hazla más corta o cablea en el otro sentido.

## Importar de otro show

**«Importar»** trae a este show parte de otro (de DMX Total Control o de QLC+):

- **«Patch de otro show…»**: sus fixtures. Van a sus mismas direcciones si están libres; si no, a las siguientes. Traen su protección de efecto especial, sus tiempos, su canal de seguridad, su icono del plano y su altura (lo que diga el otro show nunca desprotege un CO2), pero no sus canales aparcados. En el plano conservan su sitio, salvo los que caerían sobre un fixture de este show y, de un show de QLC+, los que comparten punto o están en la esquina: esos van a un hueco libre. Los fixtures de este show no se mueven.
- **«Escenas de otro show…»**: sus escenas, asignadas a los fixtures de este show que coinciden (por dirección y modelo, por nombre o por modelo). Entran en grupos con el mismo nombre, con sus opciones en el grupo (tamaño, fase y velocidad en vivo, liberación, flash, dimmer…). Un grupo nuevo trae también su crossfade y su master; uno que ya existe en este show conserva los suyos.
- **«Patch y escenas de otro show…»**: las dos cosas.
- **«Elegir qué traer de otro show…»**: marca lo que quieres: patch, escenas, **paletas**, **páginas de playbacks**, **páginas del SHOW** y **mapeos**. Se añaden a lo que ya hay en este show; nada se borra. Usan lo que viene con ellos (sus escenas, sus grupos, sus fixtures) y, si no lo traes, lo que aquí tiene el mismo nombre; lo que no esté se queda sin asignar y el aviso dice cuántas cosas faltan. Una paleta con la misma clase y el mismo nombre que una de este show no se trae: se usa la de aquí. Un mapeo de un control que este show ya usa tampoco: se queda el de aquí, y el aviso los cuenta. Las páginas del SHOW entran detrás de las tuyas, sin fijarse en la barra de pestañas.
- **«Patch de un programa de visualización (MVR o CSV)…»**: el montaje o la tabla de fixtures que exporta tu programa de visualización; mira [Importar un patch desde un programa de visualización](patch.md#importar-un-patch-desde-un-programa-de-visualización).

Los tipos de fixture que trae el otro show y que no están en tu biblioteca vienen con él (el aviso dice cuántos), y este show los guarda desde entonces. Un tipo que tu biblioteca tiene con otro número de canales en ese modo entra como fixture sin su definición, con su modelo. El otro show puede ser una [versión anterior](opciones.md#versiones-anteriores) de este, para recuperar una escena borrada sin volver atrás todo el show; si lo guardó una versión más nueva del programa, el aviso lo dice («guardado con una versión más nueva (1.3.0): puede faltar algo»).

## Importar un patch desde un programa de visualización

Si diseñas el montaje en un programa de visualización, expórtalo como MVR (lo mejor: lleva dentro los tipos de fixture) o exporta su tabla de fixtures (CSV) e impórtalo: DMX Total Control patchea los mismos fixtures, en los mismos universos y direcciones, con sus nombres, sus números y su sitio en el plano.

1. Pulsa **«Importar» › «Patch de un programa de visualización (MVR o CSV)…»** y elige el archivo.
2. La ventana **«Importar un patch»** dice cuántos fixtures trae la tabla, de cuántos tipos y en qué universos. Nada cambia hasta que pulses **«Importar»**.
3. En **«Tipos de fixture»**, cada tipo de la tabla (fixture, modo y canales) dice en qué se convierte y cómo se encontró en la biblioteca: **«Exacto»** (el mismo modelo y modo), **«Por número de canales»** (el modo con esos canales), **«Nombre parecido»**, **«Recordado»** o **«Elegido a mano»**. Un MVR trae además los suyos: **«En el archivo»** es un tipo que tu biblioteca no tiene y que se le añade al importar, sin sustituir a ninguno. Un **«Nombre parecido»** sale en naranja para que lo compruebes: es un modelo con un nombre parecido, no el mismo. Si no está en la biblioteca, se patchea como **«Dimmer genérico»** con sus canales, en naranja: todo queda en sus direcciones igualmente. Cada tipo muestra también el icono que tendrán sus fixtures en el plano; si se patchea como dimmer genérico, toma el que dice su nombre en la tabla (un «CO2 Jet» sale como chorro de CO2; un «Flame», como llama).
4. **«Cambiar»** elige otro fixture y modo (**«Elegir de la biblioteca…»**), un dimmer genérico o **«No importar»**. Lo que eliges a mano se recuerda para la próxima vez que importes ese tipo.
5. En **«Opciones»**:
   - **«Colocarlos en el plano del escenario»**, con la **Vista** en la que se abre: **«Desde arriba»** (el público abajo del plano) o **«Frontal»** (como ve el montaje el público: los fixtures más altos arriba). Se propone la frontal cuando el montaje cuelga a distintas alturas, y se recuerda la última que usaste. El plano crece para que quepa el montaje (nunca encoge). Cada importación que los coloca vuelve a centrar el montaje en el plano, también después de cambiar sus lados con «−» y «+».
   - **Grupos**: uno por cada tipo de fixture, uno por cada capa (si la tabla tiene más de una) y los de la columna «Groups» de la tabla.
6. Debajo de los tipos están los problemas, antes de importar: direcciones que ya usa otro fixture u otra fila (esas filas no se importan), filas sin universo o dirección, universos por encima de 128, direcciones que pasan de 512, un segundo DMX break (no se importa), números de fixture que ya tiene otro fixture o demasiado altos (reciben otro), un pan o tilt invertido que no es ni sí ni no, y los universos que se añaden al show.
7. Pulsa **«Importar N fixtures»**. Un aviso dice cuántos son nuevos y cuántos se han actualizado, y si queda algún problema.

**De un MVR** salen el tipo y el modo, la dirección de su primera entrada DMX, el nombre, el número, el sitio, la altura, el giro, si está de pie o colgado y su pan o tilt invertido; las capas y los grupos del archivo pueden hacer grupos aquí. Los truss, las pantallas y los modelos 3D no se importan. **De cada fila** de una tabla se importan el fixture y su modo, el universo y la dirección, el nombre (la columna «Unit») y el número de fixture: el de la columna «Channel», si no el de la otra columna de número de fixture, y si no, uno automático. La altura de cada fixture y, en las cabezas móviles, si están de pie (giradas boca arriba en la tabla) o colgadas y su pan o tilt invertido van a su [altura y orientación](patch.md#altura-y-orientación-follow), los coloques en el plano o no.

**Importar otra vez** la tabla (después de cambiar el montaje en el programa de visualización) actualiza los mismos fixtures: los reconoce por el identificador de cada fila de la tabla, o por el mismo nombre y fixture, y les cambia el modo, la dirección, el nombre, el número y el sitio en el plano. Si cambia el fixture o el modo, su programación pasa a los canales nuevos, como con [«Cambiar fixture…»](patch.md#cambiar-el-modelo-o-el-modo-sin-perder-la-programación), y el mensaje dice cuántas escenas se han adaptado. Los que ya no están en la tabla se quedan, salvo que marques **«Eliminar los N fixtures importados antes que ya no están en la tabla»** (debajo se ven sus nombres). Un icono que hayas elegido a mano después se conserva, salvo que cambie el fixture con el que se patchea su tipo.

> **Límites:** de cada fixture se importa solo su primer DMX break, y de las rotaciones solo se usa si la cabeza está boca arriba (la orientación no se importa). Visto desde arriba, los fixtures que cuelgan uno encima de otro quedan juntos en el plano: para verlos separados, pulsa «De frente».

## Hoja de patch

El botón de la hoja con una flecha, en la cabecera de Patch, guarda la **hoja de patch**: el número, el nombre, el fixture, el modo, la dirección (**universo.dirección**), los canales, los grupos y los interruptores DIP de cada fixture.

1. Elige qué fixtures: todos, la selección, un universo, un tipo o un grupo.
2. Pulsa **«PDF…»** para imprimirla, con una página más con el **plano 2D** y su leyenda si los fixtures están colocados en él. Con **«En el PDF, una etiqueta para pegar en cada fixture»**, añade al final las etiquetas para recortar.
3. O pulsa **«CSV…»** para abrirla en una hoja de cálculo.
4. O pulsa **«MVR…»** para llevar el montaje a un programa de visualización: cada fixture con su tipo, su modo, su dirección, su nombre, su número, su sitio en el plano, su altura y su giro.

> **Interruptores DIP:** se cuentan con el 1 como el que vale 1 (la dirección 101 es 1 + 3 + 6 + 7). Hay fabricantes que los ordenan al revés: compruébalo en el manual del fixture. La dirección 512 no cabe en nueve interruptores.

> **El MVR:** lleva dentro un GDTF de cada tipo, hecho con la definición de tu biblioteca: canales, colores, gobos y recorrido, con una forma sencilla en vez del modelo 3D del fabricante. Si un tipo no está en tu biblioteca, va solo su nombre. El primer grupo de cada fixture es su capa. Cada fixture lleva un identificador que se guarda con el show: al importar el montaje de vuelta, se actualiza en vez de repetirse. Los truss, las pantallas y la imagen de fondo no se exportan. No lo guardes con el nombre del show en su misma carpeta: el [visualizador 3D](opciones.md#visualizador-3d) lo abriría en lugar del show. Falta probarlo con programas de visualización reales.

## Eliminar fixtures

Selecciónalos y pulsa **«Eliminar»**. Se pregunta antes: sus valores se eliminan de todas las escenas. Si te equivocas, [deshazlo](patch.md#deshacer-y-rehacer).

## Deshacer y rehacer

Las dos flechas de la cabecera (**Ctrl+Z** y **Ctrl+Y**) deshacen y rehacen los últimos 100 cambios del Patch. Al pasar el ratón por encima dicen qué cambio es: «Deshacer: Eliminar 12 fixtures».

Entran añadir, eliminar, duplicar, cambiar y editar fixtures; sus direcciones, números, límites y opciones; los efectos especiales; los grupos y las selecciones; el plano, el tamaño del escenario y lo que has puesto en él; e importar el patch de un programa de visualización. Un fixture eliminado vuelve con lo que hacía en las escenas, las cues, los pasos, las paletas y los FX.

- Una escena, una cuelist o una paleta que hayas cambiado después se queda con lo que tiene, y un aviso lo dice. Si un fixture vuelve a su modelo o modo de antes, lo que hayas programado con él desde entonces se adapta.
- Un efecto especial protegido sigue protegido al deshacer y al rehacer, y un aviso lo dice: la protección se quita en «Efecto especial».
- Un grupo eliminado vuelve, pero en los botones del SHOW, los mapeos y los mappings que lo usaban hay que elegirlo otra vez.
- Los universos que se añadieron se quedan.
- Al abrir otro show, o al importar fixtures de otro, se empieza de cero.

## Revisar el montaje

![La revisión del montaje en el Patch](img/revisar.png)

**«Revisar»**, en la cabecera del Patch, de [Salidas](salidas.md) y de [Mapeos](mapeos.md), abre al lado de la página la **revisión del montaje**: lo que va a fallar en el escenario con este show en este ordenador. El botón lleva cuántos problemas graves hay (en rojo); si no hay, cuántos avisos (en naranja), o un visto verde. La revisión solo mira, sin internet: no cambia nada ni abre ninguna interfaz.

Arriba, el panel dice el show y a qué hora se revisó, con **«Revisar de nuevo»** (vuelve a leer las tarjetas de red, los dispositivos y los archivos que faltan) y la **×**; debajo, cuántos hay de cada nivel. La lista va en tres partes, cada una solo con algo que decir:

| Nivel | Qué mira |
|---|---|
| **Graves** | Universos con fixtures sin salida, esperando a su interfaz o a su dirección de red, con una salida que no se abre o de un tipo que no está instalado; una dirección de red que ya no está o cuya tarjeta no tiene conexión; un controlador con mapeos que no está, no está activado o no se abre; fixtures del archivo que no se han cargado (al guardar se pierden, y la fila se va); fixtures de varios canales sin su definición. |
| **Avisos** | Fixtures de un canal sin su definición; los LED de un controlador que salen por la salida de otro aparato (la del show no está en este ordenador); archivos del show que faltan; fixtures fuera del escenario o en el mismo punto del plano (a menos de 5 cm y a la misma altura); dimmers genéricos de varios canales que dejó una tabla importada. |
| **Información** | Cabezas móviles sin su recorrido de pan/tilt o su altura para Follow; canales que Programar entiende como otra cosa (un «CTC» que se programa como blanco); nombres repetidos (fixtures, grupos de fixtures, escenas de un mismo grupo de Directo, grupos de Directo); fixtures que el plano colocó solos al abrir; mapeos que ya no mueven nada; tipos de fixture del show con una revisión más nueva en GDTF-Share. |

Cada fila dice qué pasa, a cuántos afecta y qué hacer. Un clic en la fila, o en su botón, te lleva a donde se arregla: el universo en Salidas, los fixtures seleccionados en la lista o en el plano, «Altura y orientación», el dispositivo en Mapeos, la escena, la definición en Fixtures, los archivos que faltan o GDTF-Share. El panel se queda abierto (se cierra al ir al SHOW o a Directo, donde taparía los botones) y la lista se pone al día sola: arreglas algo y su fila desaparece. Su **«⋯»** tiene las demás acciones («Activar» un controlador, «Apagar sus LED», «Agrandar el escenario», «Usar» otra dirección de red, «Fixtures de este show…», «Buscar en GDTF-Share…») y:

- **«Está bien así»**, para lo que es del show (el plano, Follow, los canales, los nombres, los mapeos, GDTF-Share): no se vuelve a avisar en este show, y se guarda con él. Otro caso (otro fixture en ese punto, una revisión más nueva) sí se avisa. Abajo, **«Marcados como correctos»** los lista, con **«Volver a avisar»**.
- **«Ocultar por ahora»**, para cualquiera: hasta que vuelvas a abrir el show o cambie este ordenador (sus direcciones de red, sus interfaces DMX USB o MIDI, al volver de la suspensión). Nunca se guarda: lo que ocultas en casa vuelve a salir en el festival. Abajo, **«Ocultos por ahora»**, con **«Volver a mostrar»**.

Sin nada que decir, el panel muestra **«Todo en orden»** con lo que ha revisado («24 fixtures, 2 universos con salida, 1 controlador conectado, 0 archivos que faltan»): mira el show y este ordenador, no la luz del escenario. Con algo grave o un aviso oculto por ahora no dice «Todo en orden»: dice cuántos hay ocultos y cuántos son graves. Esc no cierra el panel: sigue siendo Parar todo; ciérralo con su **×** o con «Revisar». Con las pantallas bloqueadas, lo que cambia el show («Activar», «Agrandar el escenario», «Está bien así»…) no se puede usar, e ir a una página bloqueada pide la contraseña.

**Al abrir un show**, unos segundos después (cuando las interfaces DMX USB han tenido tiempo de aparecer, y tras las preguntas del arranque), si queda algo grave, una barra lo dice en las páginas de montaje: «Al abrir Festival: 2 problemas graves · …», con los fixtures de varios canales sin su definición primero, **«Revisar»** y la **×**; es naranja, y roja en [Modo show](directo.md#modo-show). Se va sola cuando ya no queda nada grave, con la × o al abrir otro show. En el SHOW, en Directo y con el SHOW bloqueado no hay barra, que movería los botones bajo tu mano: un aviso lo dice una vez. No avisa de un show nuevo ni de un ejemplo, ni si apagas **«Revisar el montaje al abrir un show»** en [Opciones](opciones.md#general); el botón sigue contando.

Nada sale a internet salvo **«Comprobar ahora»**, en la fila de GDTF-Share, que pide una lista nueva al pulsarlo (consulta [Revisiones más nuevas](fixtures.md#revisiones-más-nuevas)); la ventana de GDTF-Share que abren sus filas muestra la lista guardada. Los archivos que faltan se buscan al abrir el show y con «Revisar de nuevo». Los controladores MIDI que conectas o desconectas con el programa abierto se ven solos (consulta [Si se desconecta un controlador](mapeos.md#si-se-desconecta-un-controlador)).

> **Sin probar con equipos reales:** tarjetas de red que se desconectan, nodos Art-Net y sACN, y controladores e interfaces reales.
