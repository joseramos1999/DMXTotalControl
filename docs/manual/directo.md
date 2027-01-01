# Directo

![La página Directo](img/directo.png)

**Directo** (F1) es la página para lanzar escenas durante el show. Las escenas se ordenan en **grupos**, que son columnas que funcionan en paralelo: cada grupo tiene sus escenas, su modo (exclusiva o mezcla), su tiempo de crossfade y su master.

En la cabecera de la página tienes:

- **◀ ▶**: escena anterior o siguiente en cada grupo que suena (también con Ctrl+← y Ctrl+→).
- **«Pausa»** / **«Reanudar»**: congela todo lo que suena y lo continúa.
- **«Liberar grupos»**: para las escenas de todos los grupos.
- **«Plegar grupos»** / **«Desplegar grupos»**: pliega todas las columnas a la vez para verlas todas; cuando ya están todas plegadas, las despliega.
- **«Mezclador»**: cambia a la vista del [mezclador](directo.md#mezclador). Un punto naranja avisa de que el mezclador está cambiando la salida.
- **«Nuevo grupo»**: añade una columna.

## Grupos

### Crear y organizar grupos

1. Pulsa **«Nuevo grupo»** (o el recuadro «Añadir grupo» al final de las columnas).
2. Haz clic en el nombre de la columna para cambiarlo (por ejemplo `Wash`, `Spots`, `Strobos`, `Efectos`) y pulsa Intro.

El botón del engranaje de cada columna abre su menú: sus **colores** (un clic en uno se lo pone al grupo), **«Mover a la izquierda»**, **«Mover a la derecha»** y **«Eliminar grupo»**. También puedes arrastrar el grupo por el asa que hay a la izquierda de su nombre y soltarlo sobre otro grupo para ocupar su lugar. Si el sitio no está a la vista, llévalo hasta un borde: la página se desplaza sola.

La flecha **‹** junto al nombre **pliega** el grupo: queda una tira estrecha con su nombre y cuántas escenas suenan, para dejar sitio a los demás. Sus escenas siguen sonando. La flecha **›** de la tira lo despliega. Se guarda con el show. Para plegarlos o desplegarlos todos a la vez, usa **«Plegar grupos»** / **«Desplegar grupos»** en la cabecera.

### Añadir y ordenar escenas

1. Pulsa **«Añadir escenas»** al final de la columna.
2. En la lista, haz clic en las escenas que quieras (se marcan con ✓). Puedes buscar por nombre o por carpeta y verlas por carpetas o por grupos.
3. Pulsa **«Añadir N»**. Con doble clic en una escena se añade directamente.

Para reordenar, pasa el ratón por una ficha y arrástrala por su asa (a la derecha de la ficha): suéltala sobre otra escena para ponerla delante, o en el hueco de la columna para ponerla al final. Puedes soltarla en **otro grupo** y se mueve con sus opciones. En el menú de la ficha (clic derecho) también tienes **«Subir»**, **«Bajar»** y **«Quitar del grupo»**. Al llegar a un borde, la página y la lista del grupo se desplazan solas.

> **Consejo:** al grabar desde Programar puedes meter la escena directamente en un grupo con «Añadir al grupo». Consulta [Grabar](programar.md#grabar).

## Lanzar escenas

Haz clic en una ficha para lanzar la escena (con **GO**, el modo en el que arranca el programa). Para liberarla, pulsa el cuadrado de la cabecera del grupo («Liberar este grupo») o cambia a **Stop** y púlsala. La ficha que suena se colorea con el color del grupo y tiene un punto que late.

En cada ficha se ve:

- El **nombre** y, debajo, el **tipo** de escena. En una cuelist que suena, la cue en la que está («Q 3 · Verso»). Detrás, el [ritmo marcado](directo.md#ritmo-de-una-escena-con-pasos) si lo tiene («120 BPM»).
- **P7**, **P2**…: la prioridad, solo cuando no es la normal (5). En naranja si es mayor que 5.
- Un **rayo**: es una escena flash.
- Una **barra partida en dos** abajo: una escena con pasos, una cuelist o un FX en «BPM del show» que suena; alterna en cada paso (en un FX, en cada pulso), a su ritmo.

### Exclusiva o mezcla

El botón de cada columna alterna entre:

- **«Exclusiva»**: solo suena una escena a la vez. Al lanzar otra, hace crossfade a la nueva. Los [faders del SHOW](show.md#faders) que lanzan escenas son la excepción: suman la suya, así que puedes subir varios del mismo grupo a la vez.
- **«Mezcla»**: las escenas se suman; puedes tener varias sonando a la vez.

### Tiempo de crossfade

El desplegable junto a «Exclusiva»/«Mezcla» es el tiempo de fundido del grupo:

- **«Por escena»**: cada escena usa sus propios fundidos de entrada y salida.
- **«Corte»**: sin fundido.
- **0,5 s a 10 s**: ese tiempo para todas las escenas del grupo, en lugar de los suyos.
- **«Otro…»**: el tiempo que escribas, en segundos.
- Una escena FX que sale sigue moviéndose mientras funde hacia lo de debajo, con el crossfade del grupo o con su propio fundido de salida (también con «Parar todo con fundido»).

### Escena anterior y siguiente

Los botones **◀ ▶** de cada columna lanzan la escena anterior o siguiente del grupo, en el orden de la columna. Los de la cabecera de la página hacen lo mismo en todos los grupos que están sonando.

### Escenas flash

Una escena con **flash** suena solo mientras mantienes pulsada su ficha. Se activa en sus [propiedades](directo.md#propiedades-de-la-escena) con «Flash (suena mientras se pulsa)».

### Cuelists en un grupo

Una cuelist en un grupo es una ficha más: el clic la lanza (con **Stop**, la para). Su menú (clic derecho) añade **«GO (cue siguiente)»**, **«Atrás (cue anterior)»** y **«Liberar la cuelist»**. Para operarla con GO cómodamente, ponla en un [playback](playbacks.md).

### Ritmo de una escena con pasos

Las escenas con pasos (secuencias y chasers), las cuelists y las escenas FX con FX en «BPM del show» siguen el ritmo al que pulsas su ficha:

- Un clic la lanza (con **GO**, el modo en el que arranca el programa; ver más abajo).
- Con la escena sonando, pulsa su ficha **varias veces seguidas** al ritmo de la música, con menos de 2 segundos entre pulsaciones. Cada pulsación pasa al paso siguiente (en una cuelist, da un GO) y la escena sigue sola a ese ritmo: un paso en cada pulso, en lugar de sus propios tiempos. El ritmo sale de las últimas 17 pulsaciones: cuantas más seguidas, más exacto, y una que llega tarde no lo estropea. Una pulsación muy lejos de ese ritmo (en el compás siguiente, para volver a cuadrarla, o tras un pulso que te saltaste) es un pulso que no lo cambia; dos seguidas así que coinciden marcan un ritmo nuevo. Una pulsación que llega un poco tarde, justo después del paso de ese pulso (menos de medio pulso), es ese mismo paso: no da otro, solo pone el ritmo a tiempo.
- Solo cuentan las pulsaciones con la escena sonando: la que la lanza empieza la cuenta. Así, cambiar de escena en un grupo exclusivo y volver no le pone ritmo a ninguna.
- Tras una pausa de más de 2 segundos, un clic da un paso sin cambiar su ritmo, y la escena sigue sonando. Para pararla, cambia a **Stop** y púlsala.
- Se reproduce el ritmo que marcaste, también con una **velocidad en vivo** puesta; si luego mueves la velocidad, el ritmo se acelera o se frena con ella. En pausa, las pulsaciones no dan pasos.
- El ritmo se guarda con la escena y es suyo: también lo sigue cuando suena en una super escena o en un playback. En sus [propiedades](directo.md#propiedades-de-la-escena) (y en [Escenas](escenas.md#cómo-suena-una-escena)) puedes escribirlo o pulsar **«Quitar»** para que vuelva a sus tiempos.
- En una **escena FX**, el ritmo es el de sus FX en **«BPM del show»**: la primera pulsación de una serie vuelve a empezar su ciclo (como al lanzarla), y cada una de las siguientes los lleva al pulso más cercano de su reloj (una persecución pasa al fixture siguiente; a ×¼, avanzan un cuarto de ciclo; una pulsación un compás después, al pulso por el que van). Varias seguidas les dan un ciclo en cada pulso (por su multiplicador), en lugar del BPM del show. Los FX con una velocidad propia no cambian. Sin ritmo marcado, o tras «Quitar», siguen el BPM y el pulso del show: el Tap del show los vuelve a poner en él, y una pulsación de su ficha los saca de él hasta entonces. Si quitas «BPM del show» a todos sus FX, la escena pierde su ritmo marcado.

Funciona igual con sus botones del [SHOW](show.md), con sus mapeos de controladores y teclas en modo «Alternar» y con el [control remoto](remoto.md).

#### GO y Stop

Los botones **GO** y **Stop** de la barra superior (y de la sección «Ritmo» del SHOW) deciden lo que hace una pulsación de cualquier escena, para todo el que la pulse. Siempre hay uno de los dos encendido: el programa arranca siempre en **GO**, y al pulsar el otro cambia de modo:

- **GO** encendido: pulsar una escena la **lanza**; en una que ya suena, cada pulsación da un paso (en una cuelist, un GO; en una escena FX, la primera vuelve a empezar el ciclo de sus FX en «BPM del show» y las siguientes los llevan al pulso siguiente) y varias seguidas marcan su ritmo. Nunca la para, aunque pases más de 2 segundos sin pulsar: así marcas el tiempo tranquilo.
- **Stop** encendido: pulsar una escena la **para**. Una que no suena se queda como está.
- Para liberar las escenas de un grupo sin cambiar de modo, pulsa el cuadrado de su cabecera («Liberar este grupo»); **«Parar todo»** (Esc) lo para todo.

Las escenas flash siguen funcionando mientras las mantienes pulsadas, en cualquier modo.

Mientras suena, cada ficha de una escena con pasos, de una cuelist o de una escena FX con FX en «BPM del show» lleva abajo una **barra del ritmo** partida en dos: se enciende un lado y luego el otro en cada paso (en una cuelist, en cada cue; en una escena FX, en cada pulso, un ciclo de esos FX a ×1). Así ves a qué ritmo va cada una. La llevan también sus botones del SHOW, sus tiras de playback y sus botones en el móvil.

## Masters

- **Master del grupo**: el deslizador «Master» al pie de cada columna escala la intensidad de todas sus escenas.
- **Gran master**: el «GM» de la barra superior escala la luz de toda la salida: los dimmers y, en los fixtures sin dimmer, sus colores. No toca la mezcla de color (cian, magenta, amarillo, tono y saturación) ni los colores de un fixture o una cabeza con dimmer propio, que bajan con su dimmer. En Opciones decides si actúa solo sobre la intensidad o sobre todos los canales. No baja los fixtures **protegidos del gran master** (en los [límites del fixture](patch.md#límites) o en su menú): la luz de sala, un servidor de medios, un hazer. Si hay alguno, un **ancla** junto a «GM» lo recuerda (si la barra tiene sitio) y, al pasar el ratón, dice cuántos («El gran master no baja 3 fixtures protegidos de él»).
- **Dimmer en vivo**: cada escena tiene además su propio dimmer, en sus propiedades, por encima del master del grupo.

Los masters y el gran master no afectan a los canales que tienen desactivada la opción «Dimmer» en los [límites del fixture](patch.md#límites). Si es el dimmer de un fixture, ya no cuenta como su dimmer propio: el gran master baja entonces sus colores.

## Propiedades de la escena

Haz clic derecho en una ficha y elige **«Propiedades…»**.

| Campo | Qué hace |
|---|---|
| **Nombre** | El nombre de la escena. |
| **Fundido de entrada** / **Fundido de salida** | Sus tiempos, en segundos. Si el grupo tiene un tiempo de crossfade puesto, se usa ese. |
| **Prioridad (0-10)** | Qué escena gana cuando dos tocan el mismo canal (consulta [Prioridades](directo.md#prioridades)). |
| **Al empezar, libera** | Qué para al arrancar: [modos de liberación](directo.md#modos-de-liberación-y-protección). |
| **Protegida de liberaciones de** | Qué liberaciones ignora. |
| **Flash (suena mientras se pulsa)** | La convierte en escena flash. |
| **Dimmer en vivo** | Su intensidad, encima del master del grupo. |
| **Ritmo marcado** | Pasos, cuelists y escenas FX con FX en «BPM del show»: el [ritmo marcado](directo.md#ritmo-de-una-escena-con-pasos) con su ficha, en BPM. Escríbelo o pulsa «Quitar» para volver a sus tiempos (en una escena FX, al BPM del show). Actúa al momento. |
| **Velocidad en vivo** | De ×0,1 a ×10 (escenas que se mueven: pasos, FX, cuelists…). |
| **Fase en vivo** / **Tamaño en vivo** | La fase (0–359°) y el tamaño (0–200 %) de los FX. |
| **Velocidad de fundido** | Acelera o frena sus fundidos, de ×0,1 a ×10. |

Los deslizadores en vivo actúan al momento, mientras los mueves, y cambian cómo suena la escena en ese grupo, no la escena grabada. El resto de campos se aplican al pulsar **«Aplicar»**.

**«Mensajes…»** abre los mensajes OSC y MIDI que la escena envía cuando empieza y cuando para ([Enviar OSC y MIDI](mapeos.md#enviar-osc-y-midi)). Son de la escena, no de ese grupo, y se guardan al momento, sin **«Aplicar»**.

El mismo menú de la ficha tiene **«Abrir en Escenas»**, **«Editar en el programador»** (escenas estáticas) y el submenú **«Prioridad: N»** para cambiarla sin abrir las propiedades.

## Prioridades

Cada escena tiene una prioridad de 0 a 10; las nuevas toman la que indiques en [Opciones](opciones.md#reproducción) (5 por defecto).

- La escena de **mayor prioridad manda en todos los canales que toca**, ceros incluidos: una escena roja de prioridad 8 sobre una azul de prioridad 5 da rojo, no magenta.
- Con la **misma prioridad**, en los canales de intensidad (dimmer, RGB…) se mezclan y gana el valor más alto; en el resto de canales gana el **último cambio**: la última escena lanzada o el último GO de una cuelist que cambió ese canal. Lo que una cuelist solo mantiene de cues anteriores no lo retoma.
- Si cambias la prioridad de una escena que suena, se aplica al momento.
- Un movimiento se suma a la posición que haya debajo. Para que no mueva algunas cabezas, [fíjalas](programar.md#fijar-unas-cabezas-quietas-y-el-resto-en-movimiento) en la escena de la posición.
- Al liberar una escena de mayor prioridad con fundido, hace un fundido hacia lo que hay debajo.
- **El programador manda sobre todo**, intensidades incluidas. En Opciones puedes bajar la prioridad de la edición en vivo.

## Modos de liberación y protección

**Al empezar, libera** decide qué escenas se paran cuando arranca esta:

- **«La del grupo»**: en un grupo exclusivo, las demás de su grupo; en uno de mezcla, ninguna.
- **«Ninguno»**: no para nada.
- **«Su grupo»**: las demás escenas de su grupo.
- **«Todas las escenas»**: todas las demás.
- **«Los demás grupos»**: las escenas de los otros grupos.

Cuando la lanza un [fader del SHOW](show.md#faders), no libera nada, sea cual sea su modo: suma la suya. Con su botón, libera como siempre. Y mientras ese fader está subido, nada la para salvo bajarlo del todo.

**Protegida de liberaciones de** hace que la escena ignore esas liberaciones:

- **«Ninguno»**: se libera como siempre.
- **«Todo (solo se para a mano)»**: solo la paras tú.
- **«Su propio grupo»**: ignora las de su grupo.
- **«Los demás grupos»**: ignora las que vienen de otros grupos.

> **Consejo:** pon una escena de ambiente con protección «Todo (solo se para a mano)» y lanza encima escenas con «Todas las escenas»: el ambiente se queda.

## Pausa, liberar y parar

- **«Pausa»** congela todo lo que suena. **«Reanudar»** lo continúa.
- **«Liberar grupos»** para las escenas de todos los grupos; el cuadrado de cada columna, solo las de ese grupo. Durante 10 s, [«Recuperar lo que sonaba»](directo.md#recuperar-lo-que-sonaba) vuelve a lanzar lo que paró «Liberar grupos» (su botón, o un pad o un botón del SHOW en «Todos los grupos»); no se puede recuperar lo que se libera en un solo grupo (su cuadrado, o un pad o un botón del SHOW de ese grupo) ni con una acción de una cue.
- **«Parar todo»** (Esc), en la barra superior, para todo lo que suena, también fuera de los grupos. No vacía el programador. Ni «Parar todo» ni «Liberar grupos» paran las escenas que sujeta un [fader del SHOW](show.md#faders) subido: solo bajarlo del todo. También desarma los [efectos especiales](directo.md#efectos-especiales-protegidos), y durante 10 s se puede [recuperar lo que sonaba](directo.md#recuperar-lo-que-sonaba). Con [«Parar todo con fundido»](directo.md#parar-todo-con-fundido), las funciones bajan antes de pararse.
- **«Blackout»** (Ctrl+B) saca la salida a negro sin parar nada. Las cabezas no se mueven: el pan, el tilt, el zoom, el foco y los demás canales que no son luz se quedan donde están. También desarma los efectos especiales. Para bajar la luz poco a poco y acabar en Blackout, usa un [«Fundido a negro»](directo.md#fundido-a-negro).

## Seguridad en el directo

Para que un error o un fallo del ordenador no estropee el show: el [Modo show](directo.md#modo-show), el [piloto de salud](directo.md#piloto-de-salud), los [efectos especiales protegidos](directo.md#efectos-especiales-protegidos), los [canales aparcados](directo.md#canales-aparcados), la [parada de show](directo.md#parada-de-show), [recuperar lo que sonaba](directo.md#recuperar-lo-que-sonaba), [parar todo con fundido](directo.md#parar-todo-con-fundido) y el [fundido a negro](directo.md#fundido-a-negro). Sus ajustes están en [Opciones › Seguridad en el directo](opciones.md#seguridad-en-el-directo).

> **Importante:** el ordenador nunca debe ser la única seguridad de una máquina de CO2, de llamas, de chispas frías o de confeti. Configura las máquinas y los nodos DMX para que se apaguen si pierden la señal DMX (no para que mantengan el último valor), pon una parada de emergencia o un pulsador de hombre muerto por hardware donde la máquina lo necesite y sigue las normas del lugar y las instrucciones del fabricante. Si el programa se cuelga o el ordenador se apaga, ningún software puede cortar un disparo: solo lo corta el equipo.

### Modo show

El **escudo** de la barra superior, justo después del candado, pone o quita el **Modo show** con un clic. Encendido se ve naranja, y la segunda línea del título empieza por «Modo show ·». Bloquear el SHOW (también al arrancar con «…y bloqueado») lo pone solo; desbloquearlo no lo quita. Con el SHOW bloqueado, el escudo se ve, pero no se puede pulsar. Es un ajuste del ordenador, no del show.

Con el Modo show puesto, estas acciones piden mantener pulsado un botón 1,5 s («Mantén para cerrar», «Mantén para abrir» o «Mantén para seguir»), aunque no haya cambios sin guardar:

- cerrar el programa (la × de la ventana, Alt+F4, la barra de tareas) e instalar una actualización;
- **Nuevo** y **Abrir** (también Ctrl+N y Ctrl+O), los shows recientes, las versiones anteriores (y «Abrir el show actual» de su barra), los ejemplos y el show de práctica de la guía;
- abrir un show desde el Explorador de Windows.

Soltar antes de tiempo, **«Cancelar»** o Esc cancelan; Esc en esa ventana nunca para el show. También vale mantener pulsado Espacio o Intro (la repetición de la tecla no cuenta). Después, si hay cambios sin guardar, llega «¿Guardar los cambios?» como siempre. Al apagar Windows o cerrar la sesión con el Modo show puesto, la pregunta puede detener el apagado: cierra antes el programa.

Con el Modo show, si el portátil pasa a batería, una barra roja «Funcionando con batería: conecta el cargador» sale en todas las páginas (también bloqueado y a pantalla completa) hasta que vuelve el cargador; con un 20 % o menos añade «Batería al N %». La batería se mira cada 30 s y con cada aviso de energía de Windows. Sin el Modo show, un aviso lo dice una vez (y otra al quedar poca), y [Opciones](opciones.md#seguridad-en-el-directo) lo muestra.

Si el plan de energía de Windows tiene puesta la suspensión selectiva de USB, al arrancar una barra azul avisa de que la interfaz DMX puede pararse, con **«Cómo quitarla»** (abre [Suspensión selectiva de USB](opciones.md#suspensión-selectiva-de-usb)) y una × que la oculta hasta el próximo arranque. El programa solo lee estos ajustes de Windows: nunca los cambia.

### Piloto de salud

![La lista del piloto de salud](img/piloto-lista.png)

El **piloto de salud** es el icono del programa, a la izquierda de la barra superior: vigila el ordenador y sus conexiones durante el show, en todas las páginas, también con el SHOW bloqueado, y en el [móvil](remoto.md#qué-se-ve). Solo mira: nunca reconecta, reabre ni para nada.

- **Todo bien**: un punto verde en la esquina del icono.
- **Un aviso** (naranja): un riesgo; todavía no se pierde nada. El nombre del programa se cambia por lo que pasa, en naranja.
- **Un error** (rojo): algo que el público ve o que no controlas, perdido durante la sesión. El icono y lo que pasa van sobre fondo rojo, como las barras de seguridad.

Con varios problemas dice el más nuevo de los más graves, y «+N» los demás. Con un problema nuevo, o uno que pasa de aviso a error, parpadea tres veces; nunca parpadea sin parar. Con el ratón encima, una línea por problema («Universo 1 sin interfaz · desde 22:41»).

Qué vigila, cada cosa con su espera para no dar falsas alarmas:

- **Salidas**: un universo que espera a su interfaz, o cuya interfaz está pero no se abre («Universo 1 sin interfaz», «Universo 1: la interfaz no se abre»), tras 1 s. Rojo si el universo tiene fixtures; naranja si no.
- **Entrada DMX**: el [DMX que entra](salidas.md#mezclar-el-dmx-que-entra) y se mezcla con las luces deja de llegar («Universo 1: no llega la entrada DMX»). Naranja. Con la entrada quitada no avisa.
- **Red**: la tarjeta de red de una salida Art-Net o sACN, o de una entrada OSC con mapeos, que se queda sin conexión o desaparece («Red 192.168.1.10 desconectada»), tras unos 4 s. La dirección 127.0.0.1 no se vigila.
- **Controladores**: un controlador activado con mapeos que se desconecta («APC mini mk2 desconectada») o que está pero no se abre, tras 2 s, hasta que vuelve (consulta [Si se desconecta un controlador](mapeos.md#si-se-desconecta-un-controlador)).
- **Fotogramas con retraso**: perder el 2 % de los fotogramas en 5 s es un aviso; el 10 %, o la salida parada medio segundo, un error. Se quita tras 15 s tranquilos. No se juzga en los segundos después de arrancar, de abrir un show o de enchufar o desenchufar una interfaz, ni al volver de la suspensión.
- **CPU**: este programa desde el 70 %, o todo el ordenador desde el 95 %, durante 6 s es un aviso (nunca un error: lo son los fotogramas con retraso); se quita tras 10 s por debajo del 60 % y del 85 %.
- **La salida no avanza**: el reloj de la salida o un universo parados 2 s, o el reloj que no llega a arrancar. Es un error: guarda el show y reinicia el programa.
- **Autoguardado fallido**: naranja hasta la siguiente copia buena, hasta que guardas, abres otro show o quitas el autoguardado.
- **Batería**: en batería, naranja; con el 20 % o menos, o con el Modo show, rojo.
- **Control remoto**: sin red (si la tuvo, o hubo un móvil, en esta sesión) o parado por un error, tras 10 s.
- Y lo que dicen otras partes del programa: un show con ajustes de seguridad de una versión más nueva, tras «Entendido» (rojo, ya visto); una versión anterior que no se pudo conservar; la [segunda copia](opciones.md#segunda-copia) que espera a su carpeta («Segunda copia pendiente»), falla («La segunda copia falla») o no responde («La segunda carpeta no responde»), y una copia cambiada en otro ordenador que se apartó («Una copia cambiada en otro ordenador se guardó aparte»), en naranja; y la foto del directo que no se puede escribir.

Lo que ya faltaba al abrir el show sale en **naranja** y sin aviso, porque ya lo cuenta la [revisión del montaje](patch.md#revisar-el-montaje): su aviso al abrir (si está activado en [Opciones](opciones.md#general)) y la lista de «Revisar». Solo es rojo lo que se pierde durante la sesión, y sigue rojo si vuelves a abrir un show mientras falta. «Ocultar por ahora», en «Revisar», calla el naranja de ese problema, nunca un rojo.

Un problema que pasa a error da un aviso rojo abajo con lo que pasa y, cuando se quita, otro: «Resuelto: …», unos 10 s después, si no ha vuelto. Los avisos (naranja) no dan aviso, ni lo que ya avisa por su cuenta (el autoguardado, la batería, los controladores, un show de una versión más nueva, las versiones, la segunda copia). Un problema que se va y vuelve en menos de 10 s es el mismo: no avisa otra vez. Una salida que se para es un solo problema: «La salida no avanza» ocupa el sitio del aviso de «Fotogramas con retraso».

Haz clic en el piloto para abrir **«Estado del directo»**:

- **«Ahora»**: cada problema con su detalle, desde cuándo y un botón a la página donde se arregla: **«Abrir Salidas»** (con su universo a la vista), **«Abrir Mapeos»** (con su dispositivo) o **«Abrir Opciones»** (con su apartado a la vista). La CPU, los fotogramas, la batería y la salida que no avanza no tienen página: su detalle dice qué hacer.
- Sin problemas: «Todo en orden.» y lo que vigila (los universos con su interfaz, los controladores, las redes, la CPU y los fotogramas, y la hora del último autoguardado).
- **«Últimos problemas»**: los diez últimos de la sesión, el más nuevo primero, con su hora y cuánto duraron («sigue» si no ha acabado). Se conservan al abrir otro show y no se guardan; también van, sin direcciones ni rutas, al texto de [«Contar el fallo»](directo.md#tras-un-cierre-inesperado).

Abrir la lista marca los problemas como vistos. La lista nunca toma el teclado: **Esc** para todo igual y la cierra en la misma pulsación; un clic fuera de ella también la cierra.

Con el SHOW bloqueado, el piloto y su lista son los mismos, y sus botones dicen **«Desbloquear y abrir …»**: mantenlos pulsados un segundo, como el botón «Desbloquear» del SHOW. Si hay contraseña, se pide en una ventana para escribirla (Esc la cierra). Desbloquea a la vez el SHOW y las pantallas bloqueadas y lleva a la página.

En el móvil es un botón de la barra del remoto (consulta [Control remoto](remoto.md#qué-se-ve)). Un pad de un controlador también puede mostrarlo: mapea **«Estado del directo»** (en el modo Mapear, haz clic en el piloto y pulsa el pad; consulta [Feedback](mapeos.md#feedback)). Alt+clic en el piloto lo lleva al SHOW, como un botón que se enciende mientras hay un problema.

> **Sin probar con equipos reales:** desenchufar de verdad una interfaz DMX USB, un controlador o el cable de red, perder la wifi, un portátil en batería y los colores del pad. Todavía no detecta una interfaz que sigue conectada pero deja de enviar.

### Efectos especiales protegidos

Un **efecto especial protegido** es un fixture que no puede disparar por error. Las máquinas de CO2, de llamas, de chispas frías y de confeti lo son solas, y cualquier fixture puede serlo a mano (consulta [Patch › Efectos especiales protegidos](patch.md#efectos-especiales-protegidos)). Llevan un escudo en la lista y en el plano del Patch.

- **Desarmados** (así arranca siempre el programa), todos sus canales salen a 0, suene lo que suene.
- **Armados**, solo salen desde **escenas** (también flash), **cuelists**, **chasers**, **secuencias**, **super escenas** y los valores base de las **escenas FX**. Así los disparas con un botón del SHOW en flash (dispara mientras lo mantienes), una ficha de Directo, un pad de la APC, un playback o el [móvil](remoto.md#seguridad-en-el-móvil).
- **Nunca** los disparan, ni armados: el programador, Identificar, Resaltar, el mezclador (Full, Flash, color, estrobo), los FX y sus macros, los Move FX, los Colour FX y los mappings del plano, los Curve FX, los scripts ni una entrada DMX que pasa a la salida. El gran master no los escala.
- Los [límites](patch.md#límites) solo cuentan mientras disparan: en reposo sale siempre 0. No inviertas los canales de una máquina de efectos: un canal de disparo invertido solo dispara con un valor que, invertido, encienda.
- Sus canales de pan y tilt (los de una cabeza de llamas) solo salen armados y desde esas funciones, sin tiempo máximo; desarmados, a 0. Todos los demás, menos el de seguridad, disparan y se les aplica el tiempo máximo (consulta [Patch › Efectos especiales protegidos](patch.md#efectos-especiales-protegidos)).

#### Armar efectos

El botón **«Armar efectos»** (con una llama) está en la barra superior, junto a «Blackout», solo cuando el show tiene efectos protegidos, también con el SHOW bloqueado. Un clic los arma y otro los desarma. Armados, el botón se pone rojo con el tiempo que falta para que se desarmen solos («ARMADOS · 9:59»), y su borde late mientras uno dispara. En una ventana más estrecha pone «Armar» o solo la llama: por debajo de 1450 px de ancho, «Armar efectos», «Blackout» y «Parar todo» quedan solo con su icono, y por debajo de unos 1200 px se oculta la cuenta de lo que está en marcha y el gran master se acorta.

Armados, una barra roja grande **«EFECTOS ARMADOS»** sale en todas las páginas (también bloqueado y a pantalla completa) con lo que dispara («Disparando: CO2 1») o lo que espera a que lo suelten, y un botón **«Desarmar»**.

La flecha **▾** de al lado muestra si están armados y cuánto falta para que se desarmen solos, **«Disparando ahora»**, **«Esperan a que se suelten»** (suelta su escena, su botón o su fader, a 0, y podrá disparar), **«Últimos disparos»** (nombre · hora · segundos · cómo terminó: soltado, cortado por su tiempo máximo, desarmado…), **«Abrir el registro»** y **«Ajustes de cada efecto: Patch»** (estos dos, no con el SHOW bloqueado).

No se arman si ningún fixture está protegido, con el Blackout puesto («El Blackout está puesto: quítalo para armar los efectos») ni con la parada de show puesta. También se arman con un [botón del SHOW](show.md#acciones-de-un-botón), un [mapeo](mapeos.md#controla) o el [móvil](remoto.md#seguridad-en-el-móvil).

#### Tiempo máximo y espera mínima

- Un disparo dura mientras su escena, su botón o su fader lo dan, como mucho su **tiempo máximo** (por defecto: CO2 3 s, llamas 2 s, chispas 5 s, confeti 2 s). Al llegar se corta, aunque sigas pulsando, y no vuelve hasta que lo sueltes.
- Entre un disparo y el siguiente hay una **espera mínima** (1 s por defecto) desde que se suelta. Una pulsación durante la espera no dispara después: suelta y vuelve a pulsar.
- Armar mientras una escena o un fader ya dan valor al efecto no lo dispara: espera a que lo sueltes. Desarmar mientras uno dispara lo corta, aunque vuelvas a armar enseguida (no vuelve hasta que lo sueltes); un control que solo arma no hace nada si ya están armados.
- El **canal de seguridad**, si la máquina tiene uno, solo sale dentro de sus valores mientras el efecto está armado y disparando; si no, 0. Por sí solo nunca dispara la máquina.
- Si el programa deja de enviar fotogramas (está muy ocupado), cada universo corta igual un disparo a su tiempo, como mucho 40 ms tarde.

#### Cuándo se desarman

Se desarman solos:

- con **Parar todo** (Esc, su botón, un pad, un botón del SHOW o el móvil) y con el **Blackout** (Ctrl+B, su botón, un botón del SHOW, un pad o el móvil; no el «Blackout» de una tira del mezclador);
- con la **parada de show**, un **fundido a negro** (al empezar) y **recuperar lo que sonaba**;
- al abrir o empezar **otro show**, y al **cerrar** el programa;
- tras unos **minutos sin disparos** (10 por defecto: «Desarmar los efectos sin uso tras», en [Opciones](opciones.md#seguridad-en-el-directo)), nunca mientras uno dispara;
- al quitar o desproteger el último efecto protegido, y **a mano**.

Un aviso lo dice («Efectos especiales desarmados: Parar todo»). Nunca se guardan armados. Un fader del SHOW que sujeta una escena con un CO2 la sigue sujetando después de Esc, pero el CO2 se queda a 0 hasta que bajas el fader del todo.

#### El registro de disparos

Cada sesión escribe un archivo en `%LOCALAPPDATA%\DMXTotalControl\DMX Total Control\effects-log` («Abrir el registro» abre la carpeta): cada disparo con su hora, el número y el nombre del fixture, cuánto duró y cómo terminó (soltado, cortado por su tiempo máximo, desarmado, parada de show, aparcado, quitado), y cuándo se armaron y se desarmaron los efectos y por qué.

> **Sin probar con equipos reales:** nada de esto se ha probado con máquinas de CO2, de llamas, de chispas ni de confeti, con sus canales de seguridad, con nodos Art-Net o sACN ni con lo que hacen al perder la señal DMX. Pruébalo con tu equipo, sin público y con la máquina sin cargar, antes de usarlo en un show.

### Canales aparcados

Un canal **aparcado** sale siempre con un valor fijo, por encima de las escenas, el programador, el mezclador, el gran master y Parar todo: el hazer al 30 % toda la noche, una cabeza rota apagada y quieta. Esc y Blackout nunca lo desaparcan; con el Blackout, sus intensidades se apagan, salvo con «También en blackout». Se aparca en el [Patch](patch.md#aparcar-canales) y en [Programar](programar.md#aparcar). Al abrir un show con canales aparcados se aplican al momento, y un aviso dice cuáles («2 fixtures aparcados: HAZER, Spot 3 (Patch)»).

### Parada de show

La **parada de show** es una luz de seguridad para parar el show y dar luz a la gente: por encima de todo, pone blanco abierto en las luces, apaga los estrobos y los láseres, deja quietas las cabezas y desarma los efectos especiales.

Para **ponerla o quitarla**, pulsa **la tecla Pausa dos veces** (en menos de 2 s; no en un show que la tiene mapeada, consulta [Mapeos](mapeos.md#teclado)), o **mantén pulsado 1 s** un botón del SHOW «Parada de show (mantener 1 s)», un pad o una tecla [mapeados](mapeos.md#controla), o la mano de la barra del [móvil](remoto.md#seguridad-en-el-móvil). Una pulsación más corta no hace nada, y una sola pulsación de la tecla Pausa solo avisa («Parada de show: pulsa Pausa otra vez para ponerla»). Mientras mantienes, una barra naranja «Parada de show: sigue manteniendo…» se llena. Puesta, una barra roja grande **«PARADA DE SHOW»** sale en todas las páginas (también bloqueado y a pantalla completa) con **«Mantén para quitar»** (mantenlo un segundo). Si el programa pierde el teclado mientras mantienes una tecla mapeada (otra ventana, un aviso de Windows), se suelta y no cambia nada.

Mientras está puesta:

- los efectos especiales se desarman («…desarmados: parada de show») y no se pueden armar («La parada de show está puesta: quítala para armar los efectos»);
- las luces (cabezas móviles, escáneres, PAR y washes, barras LED, blinders y dimmers) de los grupos elegidos van a **blanco abierto** al nivel elegido: el dimmer al nivel, el rojo, el verde, el azul y el blanco a tope (sin dimmer, los colores al nivel), CMY, ámbar y UV a 0, el shutter abierto, la rueda de color en blanco o abierta y los programas internos en «sin función»;
- los estrobos se apagan (sus intensidades a 0, o todos sus canales si no tienen) y los láseres van a 0 en todos sus canales (un láser DMX se apaga a 0: compruébalo con el tuyo);
- todos los shutters se abren (sin estrobo; un canal de estrobo «de lento a rápido» va a 0) y el estrobo del mezclador se para;
- las cabezas móviles se quedan donde están (pan y tilt, también los finos);
- un fixture sin su definición, de varios canales, a 0 en todos ellos ([Fixtures](fixtures.md#fixtures-sin-su-definición));
- el humo, los hazers, los ventiladores, las burbujas, la nieve, otros efectos, los gobos, los prismas y el zoom se quedan como están, y los efectos protegidos, a 0.

Gana al programador, al gran master, al Blackout (lo demás se queda a negro) y a los canales aparcados: un fixture aparcado apagado también se ilumina, y un hazer aparcado sigue aparcado. Los [límites](patch.md#límites) siguen contando (un dimmer invertido, un máximo). Qué fixtures ilumina y a qué nivel se elige en [Opciones › Parada de show](opciones.md#parada-de-show).

- **Parar todo** (Esc) durante la parada para las funciones de debajo, y la parada sigue.
- Al **quitarla**, el show queda como lo tocan ahora sus funciones (siguen sonando debajo) y vuelve el estrobo del mezclador. Los efectos siguen desarmados: ármalos a mano; un CO2 sujeto tiene que soltarse antes.
- **Nuevo**, **Abrir** y cerrar el programa la quitan. Nunca se guarda con el show: tras un cierre inesperado vuelve sola si estaba puesta (si el programa se cerró hace menos de 10 minutos y se abre el mismo show); al reiniciar, ponla otra vez.
- El registro de los efectos de la sesión apunta «Parada de show puesta» y «Parada de show quitada».

> **Sin probar con equipos reales:** el blanco abierto y los valores de shutter de los fixtures reales, que un láser quede apagado a 0, la tecla Pausa de los teclados reales, los LEDs de la APC y el móvil por una wifi real.

### Recuperar lo que sonaba

Después de **Parar todo** (Esc, su botón, un pad, un botón del SHOW o el móvil) o de **«Liberar grupos»** (todos los grupos, no uno solo), una barra azul bajo la barra superior dice lo que se paró («Parado: 4 escenas y 1 cuelist · Recuperar lo que sonaba (Ctrl+Z)»; «Liberado: …» tras «Liberar grupos»), con el botón **«Recuperar»**, una tira que se vacía en 10 segundos y una × que la oculta hasta el siguiente Parar todo. Sale también con el SHOW bloqueado. **Ctrl+Z** hace lo mismo en Directo y en el SHOW (no mientras lo editas ni mientras escribes), y la barra solo dice «(Ctrl+Z)» donde funciona. «Recuperar» no hace caso de un toque en su primer medio segundo (un segundo toque de pánico en Parar todo). Como las demás barras de encima de las páginas (menos «PARADA DE SHOW» y «EFECTOS ARMADOS», que responden siempre), no hace caso de un toque en el medio segundo después de llegar o de moverse (otra barra de encima llega, se va o cambia de alto), y al cerrarla tú, con su × o «Recuperar», la página de debajo tampoco: un doble toque no pulsa lo que sube a su sitio.

Vuelven, con un fundido de 0,5 s:

- la escena que tocaba cada grupo;
- las escenas lanzadas desde botones del SHOW, desde Escenas o desde playbacks;
- las cuelists, en la cue en la que estaban, con el nivel de su playback; una cuelist en pausa vuelve en pausa.

Los FX y los pasos empiezan su ciclo de nuevo, las funciones en beats usan su propio fundido y las cuelists «Timecode» siguen su timecode. No vuelven: los flashes que se mantenían (en Directo, el SHOW, los pads o los playbacks), las escenas que sujeta un fader del SHOW (nunca se pararon), el programador, el mezclador, el gran master, el armado de los efectos, los canales aparcados ni la parada de show.

Funciona una vez, y un aviso dice lo que volvió («Recuperado: 4 escenas y 1 cuelist»). Otro Parar todo dentro de los 10 s se suma al primero (no el segundo Esc durante el fundido de «Parar todo con fundido»); «Liberar grupos» guarda solo los grupos, y un Parar todo después se suma. Las funciones eliminadas mientras tanto se saltan, y un show nuevo o abierto lo borra.

Recuperar **nunca arma** los efectos especiales: si estaban armados (después de «Liberar grupos», que no desarma, o al volver a armarlos tras Parar todo), primero los desarma («Efectos especiales desarmados: Recuperar lo que sonaba»). Lo que vuelve con un CO2 espera a que lo sueltes y se queda a 0, también después de armar otra vez.

Tras un cierre inesperado, el mismo botón, el pad, Ctrl+Z y el móvil traen lo que sonaba antes del cierre (consulta [Tras un cierre inesperado](directo.md#tras-un-cierre-inesperado)).

### Parar todo con fundido

Con **«Parar todo con fundido»** en [Opciones](opciones.md#seguridad-en-el-directo) (de 0 a 5 s; 0, al momento, como siempre), Parar todo baja las funciones en ese tiempo. Las escenas que sujetan los faders del SHOW y los canales aparcados se quedan; los efectos protegidos se apagan al momento (se desarman). Mientras funde, el botón «Parar todo» lleva una tira y dice «Fundiendo: Esc otra vez para al momento»: **Esc otra vez** lo para todo al momento, también lo que hayas lanzado durante el fundido. Después se puede recuperar lo que paró el primer Esc; lo que lanzaste durante el fundido no vuelve.

### Fundido a negro

Un **«Fundido a negro»** (un [botón del SHOW](show.md#acciones-de-un-botón) o un [mapeo](mapeos.md#controla), con su tiempo: 3 s por defecto) baja las intensidades en la salida en ese tiempo y luego pone el Blackout, por ejemplo al final de un set. Por debajo, la luz vuelve a estar a tope: al quitar el Blackout, vuelve.

- Actúa por encima del gran master (también en los fixtures protegidos de él) y en los canales aparcados sin «También en blackout».
- No toca los aparcados con «También en blackout», el pan, el tilt ni otros canales que no son luz, ni los efectos protegidos.
- Al empezar, desarma los efectos especiales.
- Otra pulsación, o el Blackout, lo terminan al momento. Con el Blackout ya puesto, no hace nada.
- Mientras funde, el botón «Blackout» lleva una tira y dice «Fundido a negro: al final llega el Blackout (Blackout ahora: al momento)».

> **Sin probar con equipos reales:** el Modo show (la batería, el equipo despierto, la suspensión de USB), Recuperar, Parar todo con fundido y el Fundido a negro no se han probado con portátiles, interfaces DMX, LEDs de la APC ni máquinas de efectos reales.

### Tras un cierre inesperado

Si el programa se cierra de golpe (un fallo, un corte de luz, el Administrador de tareas, Windows que se apaga), al abrirse otra vez dice cómo y a qué hora se cerró y, si sonaba algo, ofrece volver a ponerlo. El escenario se queda **en reposo**: no se enciende nada hasta que eliges, y los efectos especiales siguen desarmados.

- **Tras un fallo, el programa se vuelve a abrir solo** en unos segundos, en reposo, y pregunta. No lo hace si la sesión duró menos de 60 s, si estaba arrancando, abriendo un show, volviendo a lo que sonaba o cerrándose, si Windows lo apagó o se instalaba una actualización, ni dos veces en 10 minutos; nunca tras el Administrador de tareas ni un corte de luz. Se quita en [Opciones](opciones.md#autoguardado-y-cierres-inesperados) («Volver a abrir el programa tras un fallo»). Si lo abres tú a la vez, se queda uno solo: nunca hay dos programas abiertos.
- **«El programa se cerró de golpe»** dice lo que sonaba («Sonaba: 6 escenas, 2 cuelists, el mezclador y el gran master al 80 %.») con **«Volver a lo que sonaba»** y **«Ahora no»**. Ninguna tecla lo contesta, salvo una asignada a «Recuperar lo que sonaba» (Esc sigue siendo Parar todo), y en su primer medio segundo no cuentan ni un clic ni el pad, una tecla o el móvil. Si quedaron cambios sin guardar del mismo show, **«Recuperar también los cambios sin guardar»** está marcado; desmarcado, la copia se guarda aparte y nunca se borra.
- **Vuelve**, con un fundido de 1 s: la escena de cada grupo con sus opciones, las escenas sueltas y las que sujetaban los faders del SHOW (a su nivel), las cuelists en su cue, los playbacks a su nivel, las super escenas por donde irían ahora, los relojes del SHOW, los masters, el gran master, el Blackout, el mezclador, el BPM, GO/Stop, Pulso y las páginas. Lo que estaba en pausa vuelve en pausa.
- **Nunca vuelven**: el armado de los efectos especiales (siguen desarmados), las escenas que solo disparan efectos especiales, los sonidos y vídeos sueltos, los flashes ni el programador. Los canales aparcados son los del show, como siempre.
- **«Ahora no»** deja la oferta en una barra azul, «Antes del cierre (23:41): … · Volver a lo que sonaba (Ctrl+Z)», con **«Volver»** y una ×. También la aceptan el pad o el botón del SHOW «Recuperar lo que sonaba» (encendidos mientras se ofrece), **Ctrl+Z** en Directo y en el SHOW, y el [móvil](remoto.md#seguridad-en-el-móvil) manteniendo pulsada su barra 1 s. Si antes hay algo que [recuperar](directo.md#recuperar-lo-que-sonaba) de un Parar todo, eso va primero. Si «Volver» tiene que abrir su show en lugar del que tienes abierto con cambios sin guardar, antes pregunta «¿Guardar los cambios?»; desde el pad o el móvil no puede preguntarlo y no hace nada hasta que los guardas o los descartas. Cuando la oferta se acaba en el SHOW o en Directo, o con el SHOW bloqueado, la barra se queda unos segundos en su sitio para que los botones no salten bajo el dedo.
- **La oferta se acaba** al usarla, con la ×, al abrir o empezar otro show, a los 30 minutos o al lanzar algo a mano (una escena, una cuelist, un playback o un fader del SHOW, desde el ordenador, el móvil, una tecla o un controlador MIDI). La parada de show, los canales aparcados, el Blackout, el gran master, los masters, los mapeos OSC o de entrada DMX y el timecode no la acaban. Lo que sonaba hace más de 12 horas no se ofrece.
- **La parada de show**, si estaba puesta, vuelve sola si el programa se cerró hace menos de 10 minutos y se abre el mismo show.
- **Un show que cerró el programa al abrirse** no se vuelve a abrir solo tras un fallo, ni tras dos cierres seguidos al abrirlo: «El programa se cerró al abrir un show», con «Abrir de todos modos». Tras un solo corte de luz se abre como siempre, y abrirlo a mano funciona siempre. Una copia de recuperación que lo cerró se guarda aparte.
- **Arranque seguro**: tras dos cierres seguidos al arrancar no se abre solo el último show (uno que abras desde el Explorador sí se abre); tras tres, tampoco se cargan los fixtures de tu carpeta (un show sigue trayendo los suyos).
- Las copias de recuperación que no se usan se guardan aparte, en la flecha **▾** junto a «Abrir», en **«Copias de recuperación»**: cada una se abre como un show sin título (guárdala con «Guardar como») o se borra con «Descartar la copia». Se van al guardar otra vez su show o a los 30 días (20 como mucho).
- **«Contar el fallo»** prepara un texto en inglés para una incidencia de GitHub, sin rutas, sin tu nombre de usuario ni el del equipo (sí lleva los nombres de las interfaces y los controladores, y puede quedar algún nombre: léelo antes de publicarlo); el programa no envía nada (consulta [Opciones](opciones.md#ayuda)).

> **Consejo:** si tus interfaces DMX, nodos o máquinas de efectos dejan elegir qué hacen al perder la señal DMX, ponlos a 0 (no a «mantener»): un programa que se cierra a mitad de un disparo deja un CO2 disparando hasta que vuelve.

> **Sin probar con equipos reales:** un cierre de verdad, el programa que se vuelve a abrir solo, un apagado o una actualización de Windows a mitad del show, «Volver a lo que sonaba» con un equipo real y la interfaz DMX USB que el programa cerrado aún retenía (se busca otra vez a los 3, 10 y 30 s).

## Mezclador

El mezclador actúa sobre lo que sale, por encima de cada escena y de la edición en vivo. Pulsa **«Mezclador»** para verlo: hay una tira para **«Todos los fixtures»** y una por cada [grupo de fixtures](patch.md#grupos-de-fixtures).

Cada tira tiene:

- Un **fader de dimmer** con su porcentaje.
- **«Full»**: el grupo a tope. **«Blackout»**: el grupo a negro, salvo los efectos especiales protegidos (ningún botón del mezclador los apaga ni los desarma).
- **«Tono»** y **«Saturación»**: tiñen el color. **«Restablecer color»** quita el tinte.
- **«Estrobo»** y su velocidad, de 0,5 a 20 Hz.
- **«Flash»**: a tope mientras se pulsa. **«Flash excl.»**: a tope ese grupo y el resto a negro mientras se pulsa.
- **«Full excl.»**: ese grupo a tope y el resto a negro.

Ctrl+clic en un botón de flash lo deja encendido hasta el siguiente clic. **«Restablecer el mezclador»** lo devuelve todo a su estado normal. El borde de una tira se pone naranja con un flash o un full, y rojo con blackout.

> **Consejo:** el mezclador también puede ser una sección del [SHOW](show.md), y sus faders y botones se pueden [mapear](mapeos.md) a un controlador MIDI.

## Controles en el SHOW y en controladores

Las fichas de escena, los masters de los grupos, los botones ◀ ▶ y de liberar de cada grupo, los de la cabecera (◀ ▶, «Pausa» y «Liberar grupos») y los controles del mezclador:

- Con **Alt+clic** se copian a la página del SHOW que esté abierta (consulta [Show](show.md#llevar-cualquier-control-al-show)).
- En el modo Mapear se pueden asignar a un controlador (consulta [Mapeos](mapeos.md#modo-mapear)).

Mientras algún mapeo use «La escena seleccionada», o en el modo Mapear, la ficha de la escena seleccionada (la última que pulsaste) lleva una barra fina en su borde inferior (consulta [Mapeos](mapeos.md#la-escena-seleccionada)).
