# Atajos de teclado

Todas las teclas y combinaciones del programa, por página. Las teclas que asignes tú en [Mapeos](mapeos.md#teclado) y las teclas de los botones del [SHOW](show.md#opciones-de-un-botón) se suman a estas. Una tecla asignada en Mapeos tiene preferencia sobre el atajo del programa que use la misma tecla.

## En cualquier página

| Tecla | Qué hace |
|---|---|
| **F1** | Directo |
| **F2** | Show (en una página que no está fijada en la barra de pestañas) |
| **F3** | Programar |
| **F4** | Escenas |
| **F5** | Patch |
| **F6** | Fixtures |
| **F7** | Salidas |
| **F8** | Mapeos |
| **F9** | Opciones |
| **F10** | Playbacks |
| **Ctrl+1** … **Ctrl+9** | De la primera a la novena pestaña de la barra lateral, en su orden, también las de las páginas del SHOW (consulta [La barra de pestañas](index.md#la-barra-de-pestañas)); también con el teclado numérico. Otra tecla para cualquier pestaña: un mapeo de teclado [«Ir a una pestaña»](mapeos.md#ir-a-una-pestaña); así tienen tecla las páginas sin tecla F, como [Monitor](monitor.md) |
| **F11** | Pantalla completa (y volver a la ventana); en la [segunda ventana](show.md#en-otra-ventana), la suya |
| **F12** | Abre este manual en la página en la que estás (también el botón **«?»** de la barra superior) |
| **Ctrl+N** | Nuevo show |
| **Ctrl+O** | Abrir un show |
| **Ctrl+S** | Guardar el show (la primera vez, pide nombre) |
| **Ctrl+Mayús+S** | Guardar el show con otro nombre («Guardar como…») |
| **Ctrl+B** | Blackout (encender y apagar) |
| **Pausa** dos veces (en 2 s) | Pone o quita la [parada de show](directo.md#parada-de-show), en cualquier página, con cualquier modificador y aunque estés escribiendo. Una sola pulsación solo avisa («Parada de show: pulsa Pausa otra vez para ponerla»); mantenerla no hace nada más. No se puede asignar en Mapeos; un show que ya la tenía mapeada la conserva |
| **Esc** | Parar todo; con la lista del [piloto de salud](directo.md#piloto-de-salud) abierta, para todo igual y la cierra. En el modo Mapear, cancela el control pendiente o sale del modo; con «Grabar» armado en Playbacks, lo desarma; con grupos aislados en el plano de Patch o de Programar, termina el aislamiento y Esc otra vez para todo (con un menú, una lista desplegable o una ventana de la página abiertos, como «Añadir fixtures», «Editar» o «Límites», solo los cierra; un aviso como «¿Guardar los cambios?» no se cierra con Esc). En una ventana para escribir un nombre o un número («Crear grupo», «Renombrar», «Numerar»…), la cierra sin aplicar nada: pulsa Esc otra vez para parar todo |
| **Esc** dos veces | Durante el fundido de «Parar todo con fundido», lo para todo al momento (aunque haya grupos aislados en el plano o texto en la línea de comandos) |
| **Intro** | En una ventana con campos, como «Añadir fixtures» o «Editar»: pulsa su botón principal |
| **Ctrl+Z** | En Directo y en el SHOW (no en su modo edición ni mientras escribes), durante 10 s después de «Parar todo» o «Liberar grupos»: [recuperar lo que sonaba](directo.md#recuperar-lo-que-sonaba); tras un cierre inesperado, mientras se ofrece (con su aviso contestado): [volver a lo que sonaba](directo.md#tras-un-cierre-inesperado) |
| **Ctrl+Z** / **Ctrl+Y** | En el modo edición del SHOW: deshace / rehace el último cambio de sus páginas |
| **Ctrl+Z** / **Ctrl+Y** | En el Patch: deshace / rehace [el último cambio](patch.md#deshacer-y-rehacer) |
| **Ctrl+→** | Escena siguiente en cada grupo que suena |
| **Ctrl+←** | Escena anterior en cada grupo que suena |
| **G** | BeatGO (menos en la página Show) |

Si una página está bloqueada, su tecla pide la contraseña (si la hay) y desbloquea. Con el SHOW bloqueado (modo quiosco) las teclas de página no funcionan, y con el Setup bloqueado tampoco Ctrl+N, Ctrl+O ni Ctrl+Mayús+S.

T, G y las teclas que asignes en Mapeos no actúan mientras escribes en un campo de texto, como la línea de comandos de Programar. La tecla Pausa (la parada de show) sí funciona mientras escribes.

## Modo show

Con el [Modo show](directo.md#modo-show) puesto, al cerrar el programa o al abrir o empezar otro show:

| Tecla | Qué hace |
|---|---|
| Mantener **Espacio** o **Intro** 1,5 s | Como mantener pulsado el botón: confirma (la repetición de la tecla no cuenta) |
| **Esc** | Cancela; en esa ventana nunca para el show |

## Playbacks

| Tecla | Qué hace |
|---|---|
| **Espacio** | GO del playback seleccionado (un GO por pulsación) |
| **Mayús+Espacio** | Atrás en el playback seleccionado |
| **RePág** | Página de playbacks anterior |
| **AvPág** | Página de playbacks siguiente |
| **Esc** | Desarma «Grabar» |

Funcionan en la página Playbacks siempre que no estés escribiendo en un campo de texto.

## Programar

| Tecla | Qué hace |
|---|---|
| Escribir | Lo que escribes en la página va a la línea de comandos |
| **Intro** | Ejecuta el comando |
| **↑** / **↓** | Los últimos comandos |
| **Esc** | Vacía la línea de comandos (con la línea vacía y grupos aislados en el plano, termina el aislamiento; si no, Parar todo) |
| **Esc** en «Buscar…» de las macros FX | Vacía la búsqueda y devuelve el teclado a la línea de comandos (si ya está vacía, no toca la línea de comandos: con grupos aislados en el plano, termina el aislamiento; si no, Parar todo) |
| **Ctrl+Z** | Deshace el último cambio del programador (con texto escrito en la línea de comandos, primero ese texto) |
| **Ctrl+Y** / **Ctrl+Mayús+Z** | Rehace lo deshecho |

Consulta [la línea de comandos](programar.md#línea-de-comandos).

## Show

| Tecla | Qué hace |
|---|---|
| La tecla de un botón | Pulsa ese botón (mientras la mantienes, si es flash) |
| **Supr** / **Retroceso** | En el modo edición, quita el control de la celda seleccionada |
| **Ctrl+C** / **Ctrl+V** | En el modo edición, copia el control de la celda seleccionada y lo pega en otra, también de otra página |
| **Esc** | En el modo edición, quita la selección |

## Super escenas

| Tecla o gesto | Qué hace |
|---|---|
| **Espacio** | Reproducir o parar desde el cursor |
| **Supr** / **Retroceso** | Elimina los bloques seleccionados |
| **Ctrl+A** | Selecciona todos los bloques de las pistas a la vista |
| **Ctrl+D** | Duplica los bloques seleccionados justo detrás |
| **Ctrl+C** | Copia los bloques seleccionados |
| **Ctrl+X** | Corta los bloques seleccionados (los de pistas bloqueadas solo se copian) |
| **Ctrl+V** | Pega los bloques copiados en el cursor, desde la pista seleccionada |
| **Ctrl+Z** | Deshace el último cambio (no mientras escribes en un campo) |
| **Ctrl+Y** / **Ctrl+Mayús+Z** | Rehace lo deshecho |
| **Ctrl+clic** en un bloque | Lo añade a la selección o lo quita |
| **Mayús+clic** en un bloque | Selecciona desde el último bloque elegido hasta este |
| Arrastrar en una zona vacía de las pistas | Dibuja un recuadro que selecciona los bloques que toca (con **Ctrl** o **Mayús**, los suma) |
| Clic derecho en una zona vacía de una pista | «Pegar aquí» y «Seleccionar todo» |
| **Ctrl+rueda** | Zoom en la línea de tiempo |
| **Mayús+rueda** | Desplazarse en el tiempo |
| Doble clic en la regla | Reproducir desde ahí |

Las teclas de los bloques no actúan mientras escribes en un campo. Consulta [Seleccionar varios bloques](escenas.md#seleccionar-varios-bloques) y [Copiar y pegar](escenas.md#copiar-y-pegar).

## Faders y deslizadores

Después de hacer clic en un fader o un deslizador:

| Tecla o gesto | Qué hace |
|---|---|
| **↑** / **→** | Sube un paso |
| **↓** / **←** | Baja un paso |
| **RePág** / **AvPág** | Sube o baja diez pasos |
| Doble clic | Lo devuelve a su valor de reposo (normalmente, cero; un master, a tope) |
| Doble clic en el número | En el nivel de un playback o la velocidad de un FX: escribe el valor exacto |

## Cuelists y pasos (Escenas)

| Tecla o gesto | Qué hace |
|---|---|
| **Ctrl+clic** / **Mayús+clic** | Selecciona varias cues o pasos para cambiar sus tiempos o moverlos a la vez |
| Doble clic en una cue o un paso | Lo carga en el programador |
| Doble clic en el número de una cue | Cambia su número |
| Rueda sobre un tiempo pulsado | ±0,1 s (con **Mayús**, ±1 s) |
| **Ctrl+Z** | Deshace la última edición de la cuelist o de la escena (estática, de pasos o con FX) abierta (en un campo con texto escrito, primero ese texto) |
| **Ctrl+Y** / **Ctrl+Mayús+Z** | Rehace lo deshecho |
| **Esc** en un campo | Deja el valor como estaba |

## Ratón y modificadores

| Gesto | Dónde | Qué hace |
|---|---|---|
| **Alt+clic** | Casi cualquier control | Lo lleva a la página del SHOW abierta |
| **Mayús+clic** | Modo Mapear | Usa el control en lugar de mapearlo |
| **Mayús+clic** | Una macro FX (Programar) | La añade encima, sin quitar los demás FX de la selección (sí uno de los mismos canales) |
| **Ctrl+clic** | Botones Flash del mezclador | Dejan el flash encendido hasta el siguiente clic |
| **Ctrl+clic** / **Mayús+clic** | Fixtures, grupos y plano 2D (Programar y Patch), lista de escenas, bloques de una super escena | Añade o quita de la selección |
| **Alt+clic** / **Alt** al dibujar | Fichas de Programar, plano 2D y su leyenda (Programar y Patch) | Quita de la selección |
| Rueda | Plano 2D | Zoom |
| Arrastrar con el botón derecho o central | Plano 2D | Mueve la vista (doble clic: la centra) |
| Arrastrar algo hasta un borde | Grupos de Directo, listas, playbacks, SHOW, plano 2D y línea de tiempo | La vista se desplaza sola mientras sigas en el borde |
| Clic derecho | Botón 15° del plano 2D | Gira hacia el otro lado |
| Clic derecho, o mantener el dedo | Un fixture, un grupo de fixtures, una escena de una lista, una pestaña de página… (en una ficha de Directo o un botón del SHOW, el dedo mantenido es su pulsación) | Abre su menú |
| Clic derecho, o su **⋯** | Una macro FX (Programar) | Abre su menú: favorita, cambiar la forma, duplicar… |
| Clic derecho | Botón del SHOW (en directo) | Para lo que lanza (su escena, su grupo, su playback o su paleta), también con GO; el de «Armar efectos» los desarma |
| Mantener pulsado «Desbloquear» | Show bloqueado | Desbloquea |
| Mantener pulsado 1 s | Botón «Parada de show» del SHOW, un pad o una tecla mapeados, la mano del móvil, «Mantén para quitar» | Pone o quita la parada de show |
