# Monitor

La página **Monitor** reúne lo que sale por DMX, lo que suena y lo que entra de los controladores, para tenerlo a la vista durante el show. Solo sirve para mirar: nada de esta página cambia el show ni lo que sale.

## Cómo se abre

La página Monitor no tiene tecla F. Como llegó con una actualización, está fuera de la [barra de pestañas](index.md#la-barra-de-pestañas), marcada «Nueva» en su menú y en **Personalizar la barra**:

- **Pestañas ocultas › Monitor** la abre sin ponerla en la barra.
- **Añadir pestaña › Monitor**, o su interruptor **En la barra** en Personalizar la barra, la pone en la barra, antes de Opciones.
- **Ctrl+1** … **Ctrl+9** la abren si está entre las nueve primeras pestañas de la barra. Puesta en la barra de siempre es la décima: súbela si quieres una de esas teclas.
- Un mapeo [«Ir a una pestaña»](mapeos.md#ir-a-una-pestaña) (de una tecla, un pad u OSC) la abre aunque no esté en la barra, y en [Opciones](opciones.md#general) puede ser la **Página al arrancar**.

Nunca se bloquea, porque no cambia nada: se abre también con el Setup bloqueado. Con el SHOW bloqueado (consulta [Pantalla completa y bloqueo](show.md#pantalla-completa-y-bloqueo)) no se ve: solo queda el SHOW.

Solo lee mientras la ves: en otra página, con el SHOW bloqueado o con la ventana minimizada no lee nada y no le cuesta nada al ordenador.

## Salida DMX

Los 512 canales de un universo tal como salen del programa, como en [«Niveles DMX»](salidas.md#niveles-dmx) de Salidas: elige el **Universo** en el desplegable y, si quieres, **«Mostrar en %»**. Solo se lee el universo que ves, así que con muchos universos cuesta lo mismo que con uno. El universo elegido en Monitor es aparte del de Salidas y no se guarda.

**«Nombres de los fixtures»** viene encendido: el nombre de cada fixture va en una franja encima de sus canales, una vez en cada fila (si un fixture sigue en la fila siguiente, lleva su nombre en las dos), con una raya donde empieza. Pasa el ratón por un canal para ver su fixture y lo que dice su marca.

Las marcas son las de Niveles DMX: un **candado** en un canal [aparcado](patch.md#aparcar-canales), un **escudo** en un [efecto especial protegido](directo.md#efectos-especiales-protegidos) y una **mano roja** en lo que pone la [parada de show](directo.md#parada-de-show). Mientras hay alguna, debajo de los canales se ve la leyenda: «Aparcado», «Efecto especial protegido» y «Parada de show».

## Lo que suena

Una fila por cada escena que suena por sí sola: las mismas que pararía **«Parar todo»** (consulta [Pausa, liberar y parar](directo.md#pausa-liberar-y-parar)), y también las que sujeta un fader del SHOW. No salen las que suenan dentro de otra (los pasos de una escena con pasos, las pistas de una super escena): sale la que las lleva. Tampoco sale el programador. La lista se pone al día cuatro veces por segundo.

Cada fila lleva el color y el icono de su tipo, su nombre y, debajo, su tipo (seguido de «En pausa», si está en pausa) y de dónde viene: «Grupo …» (el grupo donde suena), «Playback», «Fader del SHOW» (un fader del SHOW subido la sujeta) o «Flash» (mientras se mantiene un flash); y en una cuelist, la cue que está en escena y su nombre («Cue 2 · Estribillo»). A la derecha, su nivel: el de su playback o su fader, el master de su grupo y el dimmer de la escena, antes del gran master.

Las filas no tienen botones: para parar algo, usa «Parar todo», su grupo o su playback. Sin nada sonando, la lista dice «No suena nada».

## Entradas

Es el mismo monitor que la pestaña [«Monitor» de Mapeos](mapeos.md#monitor): la hora, **IN** u **OUT**, el dispositivo (o «Teclado»), el mensaje y su valor, lo más nuevo arriba. **«Limpiar»** vacía la lista aquí y en Mapeos. Aquí se ve también con el Setup bloqueado. Con muchos mensajes seguidos, la lista se pone al día diez veces por segundo; en una ventana estrecha, la hora va sin milésimas.

> **Sin probar con equipos reales:** cuánta CPU usa Monitor en pantalla con la salida DMX USB en marcha y con muchos universos de Art-Net o sACN, y las entradas con muchos mensajes seguidos de un controlador o de una mesa DMX.
