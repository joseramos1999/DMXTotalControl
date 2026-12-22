# Salidas

![La página Salidas](img/salidas.png)

**Salidas** (F7) conecta cada **universo** del show (512 canales DMX) a una **interfaz**: una interfaz DMX USB, un nodo Art-Net o una salida sACN. También tiene el monitor de [niveles DMX](salidas.md#niveles-dmx), que muestra en vivo lo que sale.

En la cabecera:

- **«Universos»** / **«Niveles DMX»**: las dos vistas de la página.
- **«Buscar de nuevo»**: vuelve a buscar las interfaces conectadas.
- **«Revisar»**: la [revisión del montaje](patch.md#revisar-el-montaje), con cuántos problemas graves o avisos hay.
- **«Quitar universo»** y **«Añadir universo»**.

## Conectar un universo

1. Conecta la interfaz al ordenador (o a la red, para Art-Net y sACN).
2. Si no aparece en **«Salidas detectadas»**, pulsa **«Buscar de nuevo»**.
3. En la fila del universo, abre el desplegable (pone «Sin conectar») y elige la salida.

Cada salida aparece con el nombre de su tipo y el de la interfaz o la red: «DMX USB — …», «ArtNet — …», «E1.31 — …» (E1.31 es sACN). El universo conectado se marca en verde. Para desconectarlo, elige «Sin conectar».

Las interfaces DMX USB (las FTDI, como Enttec, Eurolite o DMXKing, y las serie) se detectan solas al enchufarlas o desenchufarlas con el programa abierto. Si desenchufas la de un universo, el universo espera a esa misma interfaz («Esperando a …») y vuelve a ella al enchufarla, aunque cambie de orden: nunca pasa a otra. Solo dos interfaces idénticas con el mismo número de serie (algunos clones) no se distinguen entre sí: con dos así, abre el show con las dos enchufadas. Cuando cambian las interfaces, las salidas DMX USB abiertas se cierran y se abren un momento. Las interfaces uDMX y Peperoni conectadas con el programa abierto aparecen al reiniciarlo. El [piloto de salud](directo.md#piloto-de-salud) se pone rojo («Universo 1 sin interfaz») hasta que vuelve (naranja si el universo no tiene fixtures o si ya faltaba al abrir el show).

Un universo que sale por un puerto MIDI (poco habitual) también espera a ese puerto por su nombre («Esperando a …») y vuelve a él al conectarlo.

Las salidas Art-Net y sACN son las direcciones de red de este ordenador («ArtNet — 192.168.1.10»). Si abres un show cuya dirección no está en ninguna tarjeta de red de este ordenador (otro portátil, el cable del nodo sin conectar), el universo espera a esa dirección («Esperando a 192.168.1.10») en lugar de salir por otra tarjeta, y al guardar el show la conserva. En cuanto una tarjeta tiene esa dirección (conectas el cable, la red se la da), el universo vuelve a ella solo, en unos segundos. Una dirección que aparece con el programa abierto (otra tarjeta, una VPN) se añade al final de la lista sin mover las demás; una que desaparece sigue en la lista hasta que reinicias el programa.

Si la tarjeta de red de una salida Art-Net o sACN se queda sin conexión o desaparece durante el show (se suelta el cable, se cae la wifi), el [piloto de salud](directo.md#piloto-de-salud) avisa a los pocos segundos; si la tarjeta vuelve con otra dirección, elige esa salida. Una fila con un problema del piloto nunca se ve en verde: su borde se pone rojo (naranja sin fixtures) y bajo su nombre dice qué pasa («La interfaz no está conectada», «La interfaz no se abre», «La red 192.168.1.10 no está»).

Si la salida que pedía el show no puede esperar así (un tipo de salida que no está instalado en este ordenador, o una interfaz que no se busca por su nombre), el universo se queda sin conectar o sale por la salida que tiene su número: bajo su nombre se ve en naranja qué salida pedía el show («El show: ArtNet — 192.168.1.10 (no instalado aquí)», o «(no está aquí)»), no se marca en verde y [«Revisar»](patch.md#revisar-el-montaje) lo avisa.

> **Sin probar con equipos reales:** las tarjetas de red desconectadas y vueltas a conectar, la wifi perdida, los cambios de dirección y si los nodos Art-Net y sACN vuelven a recibir cuando vuelve su dirección.

La conexión se recuerda para la próxima vez que abras el programa, y se guarda con el show: la que pedía el show y no está en este ordenador se sigue guardando hasta que eliges otra.

> **Consejo:** las interfaces DMX USB basadas en chips FTDI necesitan sus drivers. Si no los tienes, el instalador del programa ofrece al terminar la página para descargarlos.

## Varias salidas y ajustes de la red

Un universo puede salir por varios sitios a la vez, con los mismos valores: por ejemplo, la interfaz DMX USB para las luces y Art-Net para otro ordenador. Pulsa **«Añadir salida»** en su fila y elige otra. Para quitar una, elige «Sin conectar» en su desplegable. La fila solo está en verde cuando salen todas.

Debajo de una salida de red (Art-Net o sACN) ves adónde va. El botón del engranaje abre sus ajustes:

- **Universo:** el número que tiene en la red. En Art-Net empieza en 0, y al lado lo ves como net, subred y universo, que es como lo piden muchos nodos. En sACN empieza en 1. Si no lo cambias, el universo 1 del programa es el 0 de Art-Net y el 1 de sACN.
- **Enviar a:** **«Todos»** los equipos de la red o **«Una dirección»**, la IP de un solo equipo. En Art-Net salen debajo los nodos que han respondido: haz clic en uno para poner su dirección.
- **Prioridad** (solo sACN): si dos equipos envían el mismo universo, los receptores hacen caso a la más alta. Lo normal es 100; el máximo es 200.
- **Con «Ciego», enviar lo que programas:** mientras «Ciego» está activo en Programar, esta salida envía lo que hay en el programador, con sus FX, y las demás siguen con el escenario. Es para un visualizador: **no lo marques en una salida con luces reales**. Al quitar «Ciego», vuelve a enviar lo mismo que las otras. Los efectos especiales protegidos nunca salen del programador tampoco aquí, y Blackout y la parada del show también la apagan.

Las salidas y sus ajustes se guardan con el show. Sin un show guardado, el programa solo recuerda la primera salida de cada universo, sin sus ajustes.

> **Sin probar con equipos reales:** dos salidas a la vez, los ajustes con nodos Art-Net y sACN, y la lista de nodos.

## Mezclar el DMX que entra

Un universo puede recibir también el DMX de otra mesa o programa (por Art-Net, por sACN o por una interfaz DMX USB con entrada) y mezclarlo con lo que sale: por ejemplo, el programa de vídeo da el color de las barras LED y tú haces lo demás. Pulsa **«Añadir entrada»** en su fila:

- **Viene de:** la dirección de red de este ordenador o la interfaz por la que llega. En la red, elige también el número de universo, como en las salidas. Una interfaz con un solo conector no puede enviar y recibir a la vez: si ya es una salida, no se abre como entrada.
- **Cómo se mezcla:** **«Gana el más alto, en todo el universo»**, o **«Manda ella, en los fixtures que elijas»**: en esos fixtures no se ve lo que lances ni lo que programes.

El gran master, los límites, el mezclador, los canales aparcados, Blackout y la parada de show mandan sobre lo que entra, y nunca dispara un [efecto especial protegido](directo.md#efectos-especiales-protegidos). Los canales sin fixture no bajan con el gran master, pero Blackout sí los apaga.

**«Parar todo»** (Esc) la quita de las luces, y [«Recuperar lo que sonaba»](directo.md#recuperar-lo-que-sonaba) la devuelve. El botón **«Entrada DMX»**, encima de los universos, la pone y la quita; también se puede [mapear](mapeos.md) y llevar al SHOW. Al abrir un show con entradas, están puestas.

Bajo las salidas del universo ves de dónde viene y si llega. Si en la red pasan 5 segundos sin que llegue nada, o se desenchufa su interfaz, las luces se quedan con lo último que envió y el [piloto de salud](directo.md#piloto-de-salud) avisa. De una interfaz USB no se nota si le quitan el cable DMX. Un universo que envía este mismo programa no se mezcla.

> **Sin probar con equipos reales:** la entrada de otra mesa, de otro programa o de una interfaz. Si no llega nada, comprueba que el cortafuegos de Windows deja pasar a DMX Total Control.

## Universos

- **«Añadir universo»** añade uno al final. Al patchear eliges en qué universo va cada fixture.
- Haz clic en el **nombre** de un universo para cambiarlo (el nombre se guarda con el show).
- **«Quitar universo»** quita el **último** (siempre queda uno). Si tiene fixtures patcheados, no se puede: muévelos a otro universo o elimínalos antes en el Patch. Si es la entrada de un controlador, se pregunta antes, porque ese controlador dejará de funcionar hasta que lo vuelvas a activar en Mapeos.

## Niveles DMX

**«Niveles DMX»** muestra los 512 canales de un universo tal como salen del programa, con todo aplicado (escenas, programador, mezclador, gran master, límites, canales aparcados, parada de show…); un efecto especial protegido desarmado se ve a 0 aunque su escena suene:

- Elige el **Universo** en el desplegable.
- Cada casilla tiene el número de canal y su valor (0–255). **«Mostrar en %»** cambia a porcentaje.
- Las casillas con borde pertenecen a un fixture. Pasa el ratón por un canal para ver de qué fixture es («Nombre — canal N»). Con **«Nombres de los fixtures»**, el nombre de cada fixture va encima de sus canales, una vez en cada fila.
- Arriba a la derecha de la casilla, un **candado** marca un canal [aparcado](patch.md#aparcar-canales) («aparcado a 77», «· también en blackout»), un **escudo** un [efecto especial protegido](directo.md#efectos-especiales-protegidos) («efecto especial protegido (desarmado: sale 0)», «(armado)» o, con candado, «aparcado apagado») y una **mano roja** lo que pone la [parada de show](directo.md#parada-de-show) («parada de show», o «parada de show: se queda donde está» en el pan y el tilt). Un canal aparcado bajo la parada dice «aparcado a 77, bajo la parada de show», y durante un fundido a negro uno sin «también en blackout» dice «aparcado a 77, bajando con el fundido a negro». Las marcas van en el canal propio del fixture, antes del intercambio de pan y tilt. Mientras hay alguna marca, debajo de los canales se ve su leyenda.

> **Consejo:** si un fixture no responde, mira aquí si su canal se mueve. Si se mueve, el problema está en el cable, en la dirección del aparato o en la interfaz; si no, en el patch o en lo que estás lanzando.

El mismo monitor puede ser una sección del [SHOW](show.md) («Niveles DMX») y está en la página [Monitor](monitor.md#salida-dmx), con los nombres de los fixtures.

## Entrada DMX

Una interfaz con entrada DMX (o una mesa conectada a ella) sirve para controlar el programa: se activa como dispositivo en [Mapeos](mapeos.md#dispositivos). Para mezclar con las luces lo que entra, mira [Mezclar el DMX que entra](salidas.md#mezclar-el-dmx-que-entra).
