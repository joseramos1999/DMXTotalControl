# Fixtures

![La página Fixtures](img/fixtures.png)

Para patchear un aparato, el programa necesita su **definición**: qué canales tiene, qué hace cada uno y en qué modos trabaja. Esta página explica de dónde salen las definiciones y cómo crear las tuyas en la página **Fixtures** (F6).

## La biblioteca de fixtures

Al añadir fixtures en el [Patch](patch.md#añadir-fixtures) eliges entre todas estas definiciones:

- **La biblioteca incluida**: miles de fixtures de muchos fabricantes, en formato `.qxf`.
- **Los genéricos**: 36 fixtures en el fabricante **Generic**: los básicos (PAR LED RGB, RGBA, RGBW, RGBWA, RGBWA+UV y blanco, barra LED de 8 segmentos, cabezas spot, beam y wash, scanner, estrobo, blinder, láser, máquina de humo y hazer), además del **Generic Dimmer**, y las máquinas de efectos especiales del visualizador 3D, con sus mismos canales: chorro de CO2 (también con LED de color), máquina de llamas, máquina de chispas frías, cañón y soplador de confeti, láser de barrido RGB y pirotecnia (gerb, cascada, cometa, mina, airburst, flash, bote de humo, pastel, abanico y línea de gerbs, y una batería de fuegos artificiales de 24 canales). La pirotecnia lleva «Pyro» en el nombre y es un efecto protegido, como las llamas.
- **La Open Fixture Library**, si la descargas.
- **Los fixtures GDTF** que descargues de GDTF-Share o importes.
- **Tus fixtures**: los que creas en esta página o importas.

En [Opciones › Biblioteca de fixtures](opciones.md#biblioteca-de-fixtures) se ve cuántas definiciones hay disponibles y está todo lo necesario para ampliarla.

> **Consejo:** para que Programar, los FX y las paletas reconozcan la función de cada canal (dimmer, rojo, pan, gobo…), la definición tiene que traer el grupo o el preset del canal. Las de la biblioteca lo traen; en las tuyas, elige bien el preset de cada canal.

## Los fixtures viajan con el show

Al guardar, el show lleva dentro la definición de cada tipo de fixture que usan sus fixtures: los tuyos, los GDTF (con las imágenes de sus ruedas), los de la Open Fixture Library y también los de la biblioteca incluida. Solo quedan fuera el Generic Dimmer y los paneles RGB genéricos, que el programa crea solo. Así, el show abierto en otro ordenador, en un portátil de reserva o con otra versión del programa tiene sus fixtures tal como los programaste, aunque esa biblioteca no los tenga. Basta con copiar el archivo del show (`.qxw`): no hace falta ningún archivo aparte, y no lleva ninguna ruta de tu ordenador.

Al abrir un show, cada definición que trae se compara con la de tu biblioteca:

- Si tu biblioteca no la tiene, se usa la del show.
- Si tu biblioteca tiene una con los mismos canales en los modos que usa el show, se usa la tuya. Cuentan el número, el nombre, la función y los rangos de cada canal: un canal con otro nombre es otro canal.
- Si la tuya tiene otros canales, el show usa la suya mientras está abierto, porque sus escenas tienen valores para esos canales. Tu biblioteca no cambia.
- Si el show no la trae (uno guardado con una versión anterior o con QLC+), se usa el `.qxf` con su nombre que haya junto al show, como hace QLC+, pero solo si tu biblioteca no tiene ese modelo; si tampoco está, el fixture se queda [sin su definición](fixtures.md#fixtures-sin-su-definición).

Nada de esto abre una ventana por sí solo. Si faltan definiciones de fixtures de varios canales, el aviso de la [revisión del montaje](patch.md#revisar-el-montaje) lo dice al abrir el show, antes que lo demás; las de fixtures de un canal (y todas, con la revisión apagada en Opciones o con el SHOW bloqueado) las dice un aviso propio. En el [Patch](patch.md#la-lista), la etiqueta **«Faltan definiciones»** (naranja) o **«Fixtures del show»** (gris; naranja si tu biblioteca tiene otra versión con otros canales) abre **«Fixtures de este show»**, que también se abre desde [Opciones › Biblioteca de fixtures](opciones.md#biblioteca-de-fixtures). Tiene tres apartados, cada uno solo cuando hay algo que decir:

- **«Faltan sus definiciones»**: los fixtures sin su definición, por modelo y modo, y por qué: no está en tu biblioteca, tu versión no tiene ese modo, o tu versión del modo tiene otro número de canales. **«Buscar en GDTF-Share…»** abre [GDTF-Share](fixtures.md#gdtf-share) con su modelo ya escrito (hace falta internet y tu cuenta), e **«Importar archivos de fixtures…»** importa un `.qxf`, un `.gdtf` o un `.zip`. En cuanto llega la definición, el fixture la recibe y su fila desaparece; guarda el show para conservarlo así.
- **«Traídos con el show»**: los tipos que el show trae y tu biblioteca no tiene, con su origen. **«Añadir a mi biblioteca»** añade los marcados: los GDTF a tus fixtures GDTF (con las imágenes de sus ruedas y su registro de GDTF-Share, para que se vean sus [revisiones más nuevas](fixtures.md#revisiones-más-nuevas)), los de la Open Fixture Library a su carpeta si la has descargado, y los demás a «Mis fixtures». Si ya hay otro archivo con ese nombre, el nuevo se llama `-2`, `-3`… Los fixtures del show siguen igual. **«Ahora no»** los deja solo en el show, y este ordenador lo recuerda para cada tipo.
- **«Distintos de tu biblioteca»**: los tipos que el show usa en su propia versión porque la tuya tiene otros canales, con la diferencia (por ejemplo, «Modo Basic: el canal 5 es “Gobo” en el show y “Color” en tu biblioteca»). **«Usar la de mi biblioteca»**, tras preguntar, pasa todos sus fixtures a tu versión, a un modo con su mismo nombre y su mismo número de canales. Si un modo que usan tiene otro número de canales en tu versión (por ejemplo, «Modo Basic: 26 canales en el show, 24 en tu biblioteca»), no cambia ninguno, porque el show solo puede llevar una versión de cada modelo: vuelve a patchear antes esos fixtures (Patch › Editar). Sus escenas, cues y paletas siguen en los mismos números de canal: comprueba que hacen lo mismo.

La copia para QLC+ (consulta [Cuelists y QLC+](escenas.md#cuelists-y-qlc)) también guarda, junto a ella, un `.qxf` de cada tipo que QLC+ no trae.

## Fixtures sin su definición

Si al abrir un show falta la definición de un fixture (no está su modelo o su modo, o ese modo tiene otros canales que los que guardó el show), el fixture se queda en su dirección con sus canales, a la espera de su definición. Sus escenas y cues siguen enviando sus valores, y al guardar, el show conserva su fabricante, su modelo y su modo.

Mientras tanto, si tiene **varios canales**, solo se apaga, porque el programa no sabe qué hace cada canal (un pan, un estrobo, un gobo…): el Blackout, el gran master, los masters, los faders del SHOW, el dimmer y el Blackout del mezclador, el fundido a negro y Parar todo bajan todos sus canales, y la [parada de show](directo.md#parada-de-show) los deja a 0. Nada más lo enciende: ni el programador (`@`, el fader **Dimmer** del panel Rápido, «Beam on», «Localizar», las paletas), ni Identificar, Resaltar, el [mezclador](directo.md#mezclador) (Full, Flash, color, estrobo), los FX y sus macros, los Move FX, los Colour FX o los Curve FX; los efectos nuevos lo dejan fuera y Programar no muestra sus canales. Si tiene **un solo canal**, es un dimmer normal.

Cuando llega su definición (la importas, la descargas de GDTF-Share o de la Open Fixture Library, la creas en esta página o la trae otro show que importas), el fixture la recibe al momento, en su dirección, si tiene un modo con su mismo nombre y sus mismos canales (con «(GDTF)» en el modelo o sin él): sus límites y las demás opciones de sus canales siguen en los mismos canales. Si no, sigue esperando.

Si cambia una definición que usa el show abierto (la editas en esta página, la importas otra vez, la actualizas), con los mismos canales en los modos que usa el show, el show usa la nueva; con otros canales, el show se queda con la suya hasta que lo cierras, y la guarda consigo, porque sus escenas tienen valores para esos canales. El aviso lo dice.

## Crear un fixture

La página **Fixtures** es el creador de fixtures. A la izquierda, **«Mis fixtures»** lista los que has creado; a la derecha, el editor.

1. Pulsa **«Nuevo fixture»**, o **«Partir de la biblioteca…»** para empezar desde una copia de uno que ya existe (se llama igual con «(copia)»).
2. En **Fixture**, escribe el **Fabricante** (por ejemplo `Generic` o la marca), el **Modelo** (`PAR 18x10W RGBWA`) y elige el **Tipo**.
3. Añade los **canales** (consulta abajo).
4. Prepara los **modos**.
5. Pulsa **«Guardar fixture»**.

El fixture queda disponible al momento en el Patch, dentro de su fabricante. Arriba se ve su estado: «Cambios sin guardar», «Guardado en tus fixtures» o «Sin guardar todavía». Si abres otro fixture con cambios sin guardar, se pregunta si descartarlos («Seguir editando» / «Descartar cambios»).

### Canales

En **Canales**, el botón **«Añadir»** ofrece los canales más habituales (dimmer, rojo, verde, azul, blanco, ámbar, UV, pan y pan fino, tilt y tilt fino, estrobo, rueda de color, rueda de gobos, velocidad de pan/tilt) y **«Canal personalizado»**.

En cada canal:

- Su **nombre** y su **preset** (el desplegable): el preset dice qué hace el canal. Cambiar de preset cambia también el nombre, salvo que le hayas puesto uno propio.
- La papelera lo elimina.

Un canal **«Personalizado»** tiene además:

- **Grupo**: su función general (intensidad, color, gobo, haz…).
- **Color**: en un canal de intensidad, qué color es (rojo, verde…) o «Ninguno» para un dimmer.
- **Fino**: es el canal fino (16 bits) de otro.
- **«Rangos (N)»**: qué hace cada rango de valores DMX, por ejemplo 0-7 Cerrado, 8-255 Estrobo. Pulsa **«Añadir rango»** y escribe su **Descripción**. Los rangos no se pueden solapar. Son los presets que luego verás como botones en Programar.

Los canales nuevos se añaden al final del modo que tengas abierto.

### Modos

En **Modos**, **«Añadir»** crea un modo con todos los canales. Cada pestaña es un modo:

- **Nombre** del modo y la papelera para eliminarlo (siempre queda uno).
- La lista es el **orden DMX** del modo: marca los canales que usa y muévelos con **▲ ▼** hasta su posición. El número de la izquierda es su canal DMX dentro del modo.
- Si el modo tiene varios dimmers (canales de intensidad con **Color** «Ninguno»), pon primero el principal y llámalo «Dimmer» o «Master dimmer»: es el **Dimmer** del fixture en Programar y en sus FX. Cada uno de los demás tiene su propio FX con su nombre. Si uno no es luz que deba subir con el dimmer, sino el destello de un estrobo, un efecto, humo o un control de lámpara, pon esa palabra en inglés en su nombre («Flash», «Strobe», «Effect», «Fog», «Lamp»): así el fader **Dimmer** del panel Rápido, `@` y **«Beam on»** no lo tocan.

### Eliminar un fixture tuyo

Abre el fixture en «Mis fixtures» y pulsa **«Eliminar»**. Desaparece de la biblioteca en el próximo arranque. Los shows que guardaste con él lo siguen trayendo.

Tus fixtures se guardan como archivos `.qxf` en la carpeta de fixtures de usuario (en Opciones › «Carpeta de fixtures de usuario» › «Abrir carpeta»).

## Open Fixture Library

La Open Fixture Library es una biblioteca abierta con miles de fixtures adicionales (licencia MIT).

1. Abre **Opciones** (F9).
2. En **Biblioteca de fixtures › Open Fixture Library**, pulsa **«Descargar»**. Hace falta internet.
3. Espera a que termine la barra de progreso («Cancelar» la para).

Al terminar se dice cuántos fixtures se han descargado y cuántos son nuevos. Después, en el mismo sitio se ve cuántos tiene y cuándo se descargó.

Para ponerla al día, pulsa **«Actualizar»** (el mismo botón). Si en Opciones está activado «Buscar actualizaciones al arrancar», el programa mira una vez al día en GitHub si la biblioteca tiene fixtures nuevos o mejorados desde tu descarga, te avisa y resalta el botón; «Buscar actualizaciones» lo comprueba en el momento. La actualización:

- añade los fixtures nuevos (debajo se listan);
- cambia los que han mejorado, también los que tengas patcheados (si su modo nuevo no cabe donde están, se quedan con la versión anterior hasta que los vuelvas a patchear);
- conserva los que la biblioteca ya no tiene, por si un show los usa;
- no toca tus fixtures ni los de la biblioteca incluida: si tienen el mismo fabricante y modelo, se queda el tuyo (o el incluido).

Una descarga que no se puede leer, o que se corta, no cambia nada.

## GDTF-Share

GDTF-Share es la web donde los fabricantes publican sus fixtures en GDTF. El programa la consulta con tu propia cuenta gratuita.

Se abre con **«GDTF-Share…»** en **Opciones › Biblioteca de fixtures › Fixtures GDTF**, o con **«Buscar en GDTF-Share…»** en **Patch › Añadir fixtures**. Abajo, **«gdtf-share.com»** abre su web.

### La cuenta

Pulsa **«Iniciar sesión»** y escribe tu usuario y tu contraseña de gdtf-share.com. Solo se envían a gdtf-share.com. Si no tienes cuenta, **«Crear una cuenta gratuita»** abre su web.

- Sin **«Recordar en este ordenador»**, la contraseña queda solo en memoria hasta que cierras el programa: se pide una vez en cada sesión.
- Con ella, se guarda cifrada para tu usuario de Windows: quien use esa cuenta de Windows puede iniciar sesión con ella.
- El usuario se recuerda siempre.

Con la sesión iniciada, el botón muestra tu usuario. Su menú tiene **«Cerrar sesión»** (la contraseña guardada se queda para la próxima vez) y, si la guardaste, **«Olvidar la contraseña guardada»**, que la borra del ordenador. Tras cerrar sesión con la contraseña guardada, el botón **«Iniciar sesión»** abre ese menú: **«Iniciar sesión»** y **«Olvidar la contraseña guardada»**.

### Buscar

La lista de GDTF-Share se guarda en el ordenador y se puede usar sin internet. Arriba se ve su fecha («Lista del…»). Se descarga otra vez si tiene más de 20 horas (abierta desde la [revisión del montaje](patch.md#revisar-el-montaje), no: usa la guardada), o con **«Actualizar la lista»** (las flechas). Si GDTF-Share envía una lista vacía, se queda la anterior.

- Escribe parte del fabricante o del nombre, en cualquier orden.
- Los filtros: **«Todos»**, **«De fabricantes»** (subidos por el propio fabricante), **«En mi biblioteca»** y **«Actualizaciones»** (los de tu biblioteca con una revisión más nueva).
- A la izquierda, los fabricantes de lo que encuentras y cuántos fixtures tiene cada uno.
- Cada fixture dice quién lo subió (**Fabricante** o **Usuario**), su valoración, y si está **En la biblioteca**, tiene una **Revisión más nueva** o lo importaste **De un archivo**.
- Se muestran 400 como máximo: escribe más para acotar la lista.

### Descargar e importar

Elige un fixture: a la derecha se ven sus detalles (quién lo subió, la revisión, la versión de GDTF, el tamaño y los canales de cada modo).

1. Si quieres una revisión anterior, elígela en **Revisiones**.
2. Pulsa **«Descargar e importar»**. Se descarga y se convierte como con «Importar GDTF», con una barra de progreso. **«Cancelar»** lo para. Si descargas varios a la vez, los que ya llegaron se importan igualmente. El `.gdtf` original se guarda (consulta «Convertir otra vez», abajo).
3. Desde Añadir fixtures, **«Patchearlo»** deja el fixture elegido para patchear (también uno que ya estaba en tu biblioteca).

Si el fixture ya está en tu biblioteca, el botón es **«Actualizar a esta revisión»** o **«Descargar otra vez»**. Si tienes otra subida del mismo fixture, se avisa: la nueva la sustituye.

### Revisiones más nuevas

Un fixture de tu biblioteca tiene una revisión más nueva cuando GDTF-Share tiene una revisión posterior del mismo fixture. Cuentan los que descargaste de GDTF-Share y los importados de un archivo cuya última revisión tiene el mismo texto que una sola revisión de GDTF-Share.

- En GDTF-Share, **«Actualizaciones»** los lista y **«Actualizar todos»** descarga la revisión más nueva de cada uno. Los fixtures patcheados con ellos la reciben.
- En **Opciones › Biblioteca de fixtures**, la fila **«Revisiones más nuevas en GDTF-Share»** dice cuántos hay, y **«Actualizar»** abre GDTF-Share en «Actualizaciones».
- La [revisión del montaje](patch.md#revisar-el-montaje) dice qué tipos de fixture del show tienen una revisión más nueva, según la lista guardada y sin internet; **«Comprobar ahora»**, en su fila, pide una lista nueva a GDTF-Share.
- Con la contraseña guardada y **«Buscar actualizaciones al arrancar»** activado ([Opciones](opciones.md#actualizaciones)), una vez al día, al arrancar, el programa inicia sesión sin preguntarte, descarga la lista y avisa si los fixtures que descargaste de GDTF-Share tienen revisiones más nuevas. Cada revisión se avisa una vez. Si no puede, no dice nada.

### Convertir otra vez

El programa guarda el `.gdtf` de cada fixture que descargas de GDTF-Share. **«Convertir otra vez»**, en **Opciones › Biblioteca de fixtures › Fixtures descargados de GDTF-Share**, los convierte de nuevo con la versión del programa que tienes, sin descargarlos: así reciben las mejoras de una versión nueva. Los fixtures patcheados con ellos reciben el cambio. La fila aparece cuando hay fixtures descargados de GDTF-Share.

## Importar GDTF

GDTF es el formato abierto que publican los fabricantes en GDTF-Share (con una cuenta gratuita).

1. Descarga los `.gdtf` de tus aparatos de gdtf-share.com (o el `.zip` de su descarga múltiple). Para buscarlos y descargarlos desde el programa, consulta GDTF-Share, arriba.
2. En **Opciones › Biblioteca de fixtures › Fixtures GDTF**, pulsa **«Importar GDTF…»** y elige los archivos, carpetas o el `.zip`.
3. Se convierten en segundo plano, con una barra de progreso. **«Parar»** detiene la importación.

Al terminar se indica cuántos se han convertido y, si alguno no se ha podido leer, por qué. Si el mismo fixture ya está en otra biblioteca, el de GDTF se añade como «(GDTF)» y puedes usar los dos. Importarlo otra vez lo actualiza.

Un modo con varios *DMX break* (dos entradas DMX, o una parte en otro universo) se convierte en varios modos. El primer break conserva el nombre del modo. Cada uno de los demás es otro modo, por ejemplo «Standard (DMX break 2)», con solo sus canales, desde la dirección 1. Patchéalo como otro fixture, en su propia dirección: **«Añadir fixtures»** te lo recuerda al elegir el modo.

Los canales virtuales (sin DMX) se omiten. No hacen falta: un fixture RGB sin dimmer se enciende con sus colores, y el grand master los baja.

Algunos canales cambian de función según el valor de otro canal (por ejemplo, la rotación del prisma solo gira con el prisma en «rotación»). En ellos se omiten las funciones que no hacen nada y, donde hay varias, cada tramo lleva sus nombres juntos (por ejemplo, «0 deg / Stop»).

Para ver estos cambios en un fixture importado antes, importa su `.gdtf` otra vez. Para los descargados de GDTF-Share, pulsa «Convertir otra vez».

## Importar archivos de fixtures

**Opciones › Importar archivos de fixtures › «Importar…»** admite definiciones `.qxf` (el formato de QLC+), archivos `.gdtf` o un `.zip` que los contenga. Se añaden a la biblioteca y se indica cuántos son nuevos.

### Importar mis fixtures de QLC+

Si creaste fixtures en QLC+ en este ordenador, **Opciones › «Importar mis fixtures de QLC+» › «Importar»** los copia a tus fixtures.

## Formatos que no se importan

Las bibliotecas de otros programas en formatos cerrados o cifrados no se pueden importar. La mayoría de los fixtures están en la Open Fixture Library o en GDTF-Share, donde los buscas desde el programa; los que falten, créalos en esta página.
