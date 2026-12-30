# Mapeos

![La página Mapeos](img/mapeos.png)

**Mapeos** (F8) sirve para controlar el show desde fuera: controladores **MIDI**, **OSC** desde otra aplicación, una mesa por **entrada DMX** o el **teclado**. Un mapeo une un control de tu dispositivo (un pad, un fader, una tecla…) con algo del programa (una escena, un master, un GO…). Los mapeos se guardan con el show.

La página tiene tres pestañas: **«Mapeos»**, **«Dispositivos»** y **«Monitor»**, y los botones **«Revisar»** (la [revisión del montaje](patch.md#revisar-el-montaje)) y **«Aprender»**.

## Dispositivos

En **«Dispositivos»** aparecen los dispositivos de entrada que el programa encuentra, con su tipo (MIDI, OSC o DMX), su nombre y el universo que usan. Primero salen los controladores (MIDI y OSC) y los dispositivos que ya usas, en **«Controladores y dispositivos en uso»**; después, en **«Entradas DMX: interfaces y red»**, las demás entradas DMX, con una línea por cada tarjeta de red.

1. Conecta el controlador: aparece solo (si no, pulsa **«Buscar de nuevo»**).
2. Activa su **«Entrada»**.
3. Si el dispositivo tiene salida, activa **«Feedback (LEDs)»** para que el programa encienda sus LEDs o mueva sus faders motorizados.

En una Akai APC (APC mini, APC mini mk2 o APC40 mkII) o en un SMC-PAD por USB, con la entrada y el feedback activados aparece **«Preparar»**. Pone el controlador en el modo que usan sus mapeos y le vuelve a enviar todos sus LEDs. Al volver a enchufarlo esto se hace solo; úsalo si sus LEDs no están bien o después de cambiarle el modo.

Un dispositivo **OSC** activado muestra debajo **«Escucha en el puerto»** y **«Feedback a»**, con su IP y su puerto. Puedes cambiarlos: se guardan en el show. Si no los tocas, los puertos dependen del universo del dispositivo. `127.0.0.1` solo llega a este ordenador: para enviar el feedback a una tableta o a otro ordenador, activa el dispositivo con la dirección de tu tarjeta de red y escribe en «Feedback a» la IP del otro.

Un mapeo de un dispositivo que no está conectado se conserva y vuelve a funcionar cuando lo conectas (consulta [Si se desconecta un controlador](mapeos.md#si-se-desconecta-un-controlador)). Un controlador con mapeos que no está conectado, no está activado o no se abre sale como grave en [«Revisar»](patch.md#revisar-el-montaje); si solo sus LED salen por la salida de otro aparato, como aviso. Desactivar el dispositivo que se quedó con su número no lo quita del show: al guardar se sigue guardando el controlador del show.

La entrada de un dispositivo MIDI también trae su timecode MIDI (MTC) a las [cuelists «Timecode»](escenas.md#opciones-de-la-cuelist) que lo siguen. Basta con activar su **«Entrada»**; no hace falta ningún mapeo. La de Art-Net trae igual el timecode de la red.

### La música

Debajo de los dispositivos, **«La música (entrada de audio)»** hace de un controlador más: sus **graves**, **medios**, **agudos** y su **volumen** mueven lo que tú elijas. Por ejemplo, los graves mueven el master de un grupo, un golpe de bombo hace el flash de los blinders y los agudos suben la velocidad de un FX.

1. Pulsa **«Mapear»** y haz clic en lo que quieres mover.
2. En la barra de arriba, junto a **«O con la música:»**, pulsa **Graves**, **Medios**, **Agudos** o **Volumen**.

- Un **fader** sigue el nivel. Con su **mínimo** y su **máximo** eliges entre qué valores se mueve.
- Un **botón** queda pulsado mientras el nivel pasa de su **umbral** (la raya del medidor). Empieza en modo **Flash**.
- **Ganancia**: cuánto sube el nivel. El programa ya se ajusta solo a lo fuerte que llega la música.
- **Caída**: lo que tarda en bajar después de un golpe.
- **«Entrada»** apaga la música para todos sus mapeos: es como si callara. En el SHOW está también en la sección [Ritmo](show.md#tipos-de-sección), con **«La música mueve las luces»**.

**Parar todo** no apaga la música: el siguiente golpe vuelve a lanzar lo suyo. El armado de los efectos especiales, la parada de show, Blackout, Parar todo y el fundido a negro no se pueden mapear a la música. Mientras los **efectos especiales están armados**, la música no pulsa ningún botón ni mueve los masters, los dimmers de las escenas ni los faders de los playbacks y del SHOW (se quedan donde estaban): solo la mano los dispara. La entrada se elige en [Opciones › Audio](opciones.md#audio); estos ajustes son del ordenador, no del show.

### Si se desconecta un controlador

Si desenchufas un controlador MIDI activado con el programa abierto (o se suelta su cable, o un concentrador USB se queda sin corriente), su fila de «Dispositivos» se queda, con su universo y sus mapeos, y dice en naranja **«Esperando a que se conecte»**. Lo que tenías pulsado en él se suelta, como si levantaras el dedo: un flash se apaga, un disparo de un efecto especial se para y una parada de show que estabas manteniendo no llega a ponerse (una ya puesta sigue puesta). Los faders se quedan donde estaban y los efectos especiales armados siguen armados. Un aviso rojo lo dice («APC mini mk2 se ha desconectado. Lo que tenía pulsado se ha soltado; sus mapeos vuelven solos al conectarlo.») y, si tiene mapeos, el [piloto de salud](directo.md#piloto-de-salud) se queda en rojo hasta que vuelve. Mientras falta no se le envía nada, ni a otro dispositivo en su lugar.

Al volver a enchufarlo, el programa lo abre solo en uno o dos segundos y le vuelve a enviar todos sus LEDs; una Akai APC vuelve además a su modo: «APC mini mk2 conectado de nuevo: su modo y sus LEDs, listos». Un fader con «Recoger el fader» que moviste mientras estaba desenchufado no hace saltar nada: primero tiene que pasar por su valor. Si solo vuelve su entrada, funciona y dice **«LEDs: esperando a que se conecte»** hasta que vuelve su salida. Los demás dispositivos MIDI no se tocan: ni al desenchufar o enchufar este, ni al enchufar o desenchufar una interfaz DMX USB.

Un show que se abre sin su controlador lo espera: nunca usa otro dispositivo MIDI en su lugar, lo dice («APC mini mk2 no está conectado: sus mapeos funcionarán al conectarlo»; si tiene mapeos y «Revisar el montaje al abrir un show» está activado, lo dice el aviso de la revisión) y, al guardarlo, conserva su nombre. Funciona en cuanto lo enchufas.

Si al volver Windows le da el nombre de un segundo aparato igual («2- APC mini mk2»), el programa lo usa como el suyo y lo dice («APC mini mk2 conectado como «2- APC mini mk2»»); el show sigue guardando su nombre. Si vuelve con cualquier otro nombre, su fila espera: pulsa **«Usar otro…»** y elige el dispositivo; su universo y todos sus mapeos pasan a él (el show cambia). El botón está también en los controladores MIDI que el programa no conoce, para pasar sus mapeos a otro dispositivo que aún no tenga. Dos controladores con exactamente el mismo nombre no se distinguen: si desenchufas uno, el otro puede quedarse con su sitio hasta que vuelva.

Un controlador conectado que no se puede abrir (lo usa otro programa) sale en rojo, **«No se puede abrir: puede que otro programa lo esté usando»**, con un aviso: cierra ese programa y el controlador se abre solo en unos segundos. **«Buscar de nuevo»** busca los que faltan y además cierra y abre un momento los controladores conectados y les vuelve a enviar su modo y sus LEDs, por si alguno dejó de responder; al volver de una suspensión, el programa lo hace solo. Un controlador nuevo que el show no usa aparece solo en la lista; si es una Akai APC o un SMC-PAD por USB, o si tiene mapeos en este show, una barra lo dice en las páginas de montaje, **«Nuevo controlador MIDI: …»**, con **«Activar»**. En el SHOW, en Directo y con el SHOW bloqueado no hay barra, que movería los botones bajo tu mano: un aviso abajo lo dice, «Nuevo controlador MIDI: … · actívalo en Mapeos › Dispositivos», y la barra espera en las páginas de montaje. Nunca se activa solo.

> **Sin probar con equipos reales:** solo que Windows ve desenchufar y volver a enchufar una APC mini mk2 en el mismo puerto USB. Falta probar el programa con ella, otro puerto USB, desenchufarla y enchufarla muy rápido, la vuelta de la suspensión, otro programa usándola, dos controladores iguales, la APC40 mkII y los pads MIDI por Bluetooth.

## Modo Mapear

La forma más rápida de crear mapeos es el **modo Mapear** (aprender):

1. Activa la entrada de tu dispositivo en «Dispositivos».
2. Pulsa la **diana** de la barra superior (o **«Aprender»** en esta página). Los controles que se pueden mapear se marcan en **morado**; un número en la esquina dice cuántos mapeos tienen ya.
3. Haz clic en un control del programa: una escena de Directo, un master, un botón del mezclador, un playback…
4. La barra morada dice «Mueve un control de tu dispositivo o pulsa una tecla para: …». Mueve el fader, pulsa el pad o pulsa una tecla.
5. El programa avisa «Mapeado: …». Sigue con el siguiente control.
6. Pulsa **«Hecho»** (o Esc) para salir.

En el modo Mapear, **Mayús+clic** sigue usando el control en lugar de mapearlo. **Esc** cancela el control pendiente; otro Esc sale del modo. El botón «Mapeos» de la barra morada te trae a esta página.

Un control del programa puede tener varios mapeos (por ejemplo, un pad de un controlador y una tecla).

> **Consejo:** al aprender un botón de una Akai APC o un pad de un SMC-PAD por USB, el mapeo ya trae los LEDs en verde mientras suena. Si lo aprendes desde un botón del SHOW o desde un playback, en lugar del verde toma su color (consulta [Los colores del SHOW en los pads](mapeos.md#los-colores-del-show-en-los-pads)).

### Qué se puede mapear

- **Barra superior**: el [piloto de salud](directo.md#piloto-de-salud), GO, Stop, BeatGO, gran master, Blackout, Parar todo y «Armar efectos».
- **Directo**: cada escena, ◀ ▶, Pausa y Liberar grupos de la cabecera, y en cada grupo su liberar, anterior, siguiente y master.
- **Mezclador**: en cada tira, el dimmer, el tono, la saturación, el estrobo y su velocidad, y los botones Full, Blackout, Flash, Flash excl. y Full excl.
- **Programar**: las paletas.
- **Playbacks**: los nombres de página, ◀ ▶ de página, «Liberar todo», «Atrás», el GO grande, y en cada playback su ×, su nombre (seleccionar), sus tres botones y su fader.
- **SHOW**: los botones y los faders (el fader entero, con todos sus elementos), ◀ ▶ de las secciones de playbacks y las paletas de las secciones [Paletas](show.md#paletas) (sobre el grupo elegido en ese momento).
- **La barra de pestañas** no: en el modo Mapear sigue cambiando de página. Para abrir una pestaña desde un pad o una tecla, crea en esta página un mapeo [«Ir a una pestaña»](mapeos.md#ir-a-una-pestaña), y para una página del SHOW, uno [«Página del SHOW»](mapeos.md#página-del-show).

## La lista de mapeos

En **«Mapeos»**, cada fila muestra el control del dispositivo, lo que controla y su comportamiento. Un punto morado indica un botón y uno azul un fader. Haz clic en un mapeo para editarlo a la derecha, o pulsa **«Añadir»** para crear uno vacío.

Las teclas y los botones del controlador de las listas de cues de QLC+ se pueden traer como mapeos, y los de tus cuelists viajan a la copia para QLC+ (consulta [Escenas](escenas.md#cuelists-y-qlc)).

## Editar un mapeo

### Control

- **El tipo**: **MIDI**, **OSC**, **«Entrada DMX»**, **«Teclado»** o **«La música»** (sus graves, medios, agudos o volumen).
- **Dispositivo**: uno concreto o **«Cualquier dispositivo»**.
- **MIDI**: **CC** o **Nota**, su número (0–127) y el **Canal** MIDI (1–16).
- **OSC**: la ruta, por ejemplo `/scene/1`.
- **Entrada DMX**: el **Canal** (1–512).
- **Teclado**: la tecla, por ejemplo `Q` o `F9`.
- **«Aprender el control»**: pulsa y mueve el control del dispositivo para rellenar todo lo anterior.

### Controla

Lo que hace el mapeo. Los **botones**:

| Destino | Qué hace |
|---|---|
| Lanzar una escena | La escena elegida (o «La escena seleccionada»), en su grupo. **«Macro FX en un grupo…»** crea una nueva con una [macro FX](programar.md#macros-fx). |
| Escena N de un grupo | La escena que está en ese puesto del grupo (**Número de escena**). |
| Liberar un grupo / Escena siguiente de un grupo / Escena anterior de un grupo | En un grupo o en «Todos los grupos». |
| Blackout, Parar todo, Pausar todo, Tap tempo, Al 1, BeatGO, GO, Stop | Como sus botones (GO y Stop eligen el modo, como en la barra superior: siempre hay uno encendido). El LED de Tap tempo late al tempo del show. |
| Entrada DMX | Pone y quita de las luces el [DMX que entra](salidas.md#mezclar-el-dmx-que-entra). Apagado si el show no tiene entradas. |
| Paleta | La paleta en sus propias fixtures o en un grupo de fixtures, con su tiempo de entrada y de salida. |
| Mezclador: full, blackout, flash, flash exclusivo, full exclusivo, estrobo | En la tira elegida del mezclador. |
| Playback: GO, atrás, pausa / atrás, flash, liberar, seleccionar | En un playback. |
| Playback: ir a una cue | Salta a la **Cue** indicada (1 es la primera de la lista). |
| GO del playback seleccionado / Atrás del playback seleccionado | Como el GO grande y «Atrás» de Playbacks. |
| Página de playbacks N / siguiente / anterior | Cambia la página de playbacks. |
| Liberar todos los playbacks | Como «Liberar todo». |
| Armar los efectos especiales | Arma o desarma los [efectos especiales protegidos](directo.md#efectos-especiales-protegidos). |
| Parada de show (mantener 1 s) | Mantenido un segundo, pone o quita la [parada de show](directo.md#parada-de-show). |
| Recuperar lo que sonaba | Durante 10 s después de Parar todo o Liberar grupos (en «Todos los grupos», no en uno solo), vuelve a lanzar lo que pararon; tras un cierre inesperado, también vuelve a lo que sonaba antes del cierre (su LED se enciende mientras se ofrece). |
| Fundido a negro | Baja la luz en su **Tiempo** (3 s por defecto; en la lista se ve «Fundido a negro — 3 s») y luego pone el Blackout. |
| Estado del directo | Dice que has visto los problemas del [piloto de salud](directo.md#piloto-de-salud): su pad deja de parpadear. No cambia nada más, y las acciones de las cues nunca lo pulsan. |
| Ir a una pestaña | Abre la página que eliges debajo, también si está oculta en la barra. Consulta [Ir a una pestaña](mapeos.md#ir-a-una-pestaña). |
| Página del SHOW / Página siguiente del SHOW / Página anterior del SHOW | El SHOW en pantalla en esa página, también bloqueado. Consulta [Página del SHOW](mapeos.md#página-del-show). |
| Shift: al mantenerlo, los controles hacen otra cosa | Mientras lo mantienes, los controles hacen sus mapeos **«Con Shift mantenido»**. Consulta [Shift y bancos](mapeos.md#shift-y-bancos). |
| Banco: los 8 grupos siguientes / Banco: las 8 escenas siguientes | Los mapeos que siguen los bancos pasan a los 8 siguientes; después de los últimos, a los primeros. |
| Enviar OSC / Enviar MIDI | Manda un mensaje a otro programa, como el de vídeo. Consulta [Enviar OSC y MIDI](mapeos.md#enviar-osc-y-midi). |

Los **faders**:

| Destino | Qué mueve |
|---|---|
| Gran master | El GM. |
| Master de un grupo | El master de ese grupo. |
| Velocidad en vivo de un grupo | La velocidad en vivo de las escenas que suenan en ese grupo (×1 en medio). |
| Dimmer en vivo de una escena / Velocidad en vivo de una escena / Tamaño en vivo de una escena / Fase en vivo de una escena | Sus deslizadores en vivo, de la escena elegida (o «La escena seleccionada»). El tamaño (0–200 %, 100 % en medio) y la fase (0–359°) son los de sus FX. |
| BPM | El tempo. |
| Mezclador: dimmer, tono, saturación, velocidad del estrobo | En la tira elegida. |
| Fader del SHOW | Un fader del SHOW entero. |
| Playback: fader | El fader de un playback. |
| Velocidad de las cues (todas las cuelists) | La [velocidad de todas las cuelists](playbacks.md#velocidad-de-las-cues): ×0,1 abajo, ×1 en medio, ×10 arriba. |
| Tiempo en vivo de un playback / Tiempo en vivo del playback seleccionado | El [tiempo de la cue](playbacks.md#tiempo-en-vivo) que está haciendo su fundido. Como fader: en medio, el tiempo con el que empezó; abajo ×0,1 y arriba ×10. Como encoder o con pulsaciones: un 10 % más o menos por paso. |

Para los playbacks se elige la **página** («Página actual (sigue)», que sigue a la página que se ve, o una fija) y el número de **Playback**. Con **«O una cuelist o una escena, esté donde esté»** el mapeo actúa sobre esa cuelist o escena en cualquier playback donde esté. En «ir a una cue» se ve a qué cue lleva ahora («Ahora: cue 3 de Canción 1»).

### La escena seleccionada

En «Lanzar una escena», «Dimmer en vivo de una escena», «Velocidad en vivo de una escena», «Tamaño en vivo de una escena» y «Fase en vivo de una escena», la lista de escenas empieza por **«La escena seleccionada»**. Ese mapeo actúa sobre la última escena que pulsaste.

- **Seleccionan una escena**: pulsarla en Directo, en un botón del SHOW, en un controlador o en el móvil, y lanzarla con «Escena siguiente» o «Escena anterior» de su grupo.
- **No la cambian**: los faders del SHOW, los playbacks, las acciones de las cues ni «Probar» en Escenas.
- Sigue seleccionada cuando se para. No se guarda: al abrir un show o empezar uno nuevo no hay ninguna.
- Debajo de la lista se ve cuál es ahora («Ahora: Verso»). Sin ninguna, el mapeo no hace nada y su LED queda apagado.
- Un botón lanza, para o hace flash de la escena seleccionada en el momento de pulsarlo, en su grupo y según GO / Stop. Su LED muestra el estado de esa escena.
- En un fader absoluto se activa **«Recoger el fader (sin motor)»**: al cambiar de escena, el nivel no salta. El fader manda cuando alcanza el nivel de la nueva escena. Puedes desactivarlo.
- En Directo, la escena seleccionada lleva una barra fina en su borde inferior, mientras algún mapeo use «La escena seleccionada» o en el modo Mapear.

Ejemplo: los pads de la APC lanzan escenas, y así las seleccionan. Un mando va a «Velocidad en vivo de una escena» › «La escena seleccionada». El mando cambia la velocidad de la última escena que pulsaste.

### Ir a una pestaña

**«Ir a una pestaña»** abre una página del programa desde un pad, una tecla, OSC o una entrada DMX, también si está oculta en la [barra de pestañas](index.md#la-barra-de-pestañas). Elige la pestaña debajo de **Controla**. Así cualquier pestaña puede tener una tecla, también las que no tienen tecla F, como [Monitor](monitor.md). Y una fila de pads de una APC puede hacer de barra de pestañas.

- Actúa al pulsar y no tiene **Comportamiento**.
- Nunca pide la contraseña: si la pantalla de esa página está bloqueada, no cambia de página y un aviso lo dice.
- No hace nada con el SHOW bloqueado ni con un diálogo o un menú abiertos: nada cambia de página detrás de ellos.
- En el modo Mapear, con un control pendiente, pulsar el pad lo aprende y no cambia de página.
- Su LED luce **«En pantalla»** mientras se ve esa página y **«Otra página»** si no.
- No se puede llevar al SHOW ni pulsar desde el móvil o desde una cue: el móvil nunca cambia la página de este ordenador.
- Un mapeo a una pestaña que esta versión no tiene (de un show hecho con una versión más nueva) se guarda tal cual y no hace nada: en la lista se ve «(no está en esta versión)» y «Revisar» lo cuenta entre los mapeos que ya no hacen nada.

No se ha probado con los controladores.

### Página del SHOW

**«Página del SHOW»** pone el SHOW en pantalla en la página que eliges debajo de **Controla**. **«Página siguiente del SHOW»** y **«Página anterior del SHOW»** van a la de al lado de la que tiene ahora el SHOW. Así una fila de pads cambia las páginas del SHOW sin tocar la pantalla, también en el quiosco.

- Actúa al pulsar y no tiene **Comportamiento**.
- Funciona también con el SHOW bloqueado (el quiosco), sin desbloquearlo, y nunca pide la contraseña.
- No hace nada con un diálogo o un menú abiertos. Después de la última página, «siguiente» no hace nada, y antes de la primera, «anterior» tampoco: no da la vuelta.
- Sigue a su página aunque la muevas o la renombres. Si la borras, en la lista se ve «página borrada», no hace nada y «Revisar» lo cuenta entre los mapeos que ya no hacen nada.
- En el modo Mapear, con un control pendiente, pulsar el pad lo aprende y no cambia de página.
- Su LED: en «Página del SHOW», **«En pantalla»** mientras el SHOW se ve en esa página y **«Otra página»** si no; en «siguiente» y «anterior», encendido mientras hay una página a la que ir.
- No se puede llevar al SHOW ni pulsar desde el móvil o desde una cue.

No se ha probado con los controladores.

### Enviar OSC y MIDI

**«Enviar OSC»** y **«Enviar MIDI»** mandan un mensaje a otro programa, como el de vídeo o el de sonido, a la vez que las luces. Los puede enviar un control mapeado, un botón del SHOW, una cue en sus acciones al empezar y una escena cuando empieza o cuando para (en Directo, en sus propiedades, **«Mensajes…»**).

- **OSC**: la **dirección** (por ejemplo, `/capa1/clip2`), el **valor**, y la **IP** y el **puerto** del otro programa. En el valor, `1` es un número entero, `0.5` un decimal y cualquier otra cosa un texto; vacío, el mensaje va sin valor. La IP `127.0.0.1` es este mismo ordenador.
- **MIDI**: el **dispositivo**, el **mensaje** (nota, control o program change), el **canal**, el **número** y el **valor**. El dispositivo necesita su entrada y su feedback activados en **Dispositivos**. Una nota se suelta sola al momento.
- **«Enviar ahora»** lo manda para probarlo.

Un control o un botón envía al pulsarlo; al soltarlo no envía nada. Los mensajes de una escena se guardan en el show, pero no se copian al duplicarla. Al recuperar lo que sonaba, sus mensajes de empezar se envían otra vez; al actualizar una escena que está sonando, no.

### Enviar el tempo del show

Un dispositivo MIDI puede recibir el BPM del show como **reloj MIDI**: así el programa de vídeo o una caja de ritmos van con las luces. En **Dispositivos**, activa su entrada, su feedback y **«Enviar el tempo»**. Se guarda en el show. Los controladores que el programa conoce no tienen esta opción.

- Para otro programa de este ordenador hace falta un puerto MIDI virtual. En ese programa, elige el puerto como reloj de entrada.
- Al activarlo, recibe un «Start» en el primer tiempo del compás siguiente. **«Al 1»** le envía otro en ese momento.
- Si tocas el **Tap**, el reloj se acerca al pulso nuevo en un par de tiempos, sin saltos.

No se ha probado con un programa de vídeo.

### Shift y bancos

Con **Shift**, un pad o un fader puede hacer dos cosas. Mapea un botón del controlador a «Shift: al mantenerlo, los controles hacen otra cosa». Mientras lo mantienes:

- Los controles que tienen un mapeo **«Con Shift mantenido»** hacen solo ese. Los demás siguen igual.
- Sus LEDs muestran lo que hacen ahora, y los faders con «Recoger el fader» tienen que alcanzar otra vez su nivel.
- Al soltar un pad se suelta lo que pulsó, aunque hayas soltado Shift antes.

Para aprender un mapeo con Shift, mantén Shift y mueve el control: en la lista se ve como «Shift + …». Hay un solo Shift para todos los controladores.

Los **bancos** llegan más allá de los 8 primeros grupos y escenas. Cada pulsación de «Banco: los 8 grupos siguientes» o «Banco: las 8 escenas siguientes» pasa al banco siguiente, y un aviso dice cuál se ve. Cambian los mapeos con **«Sigue los bancos»**: en el segundo banco, el del grupo 1 es del 9 y el de la escena 3, de la 11. Donde no hay grupo o escena, el pad se apaga.

No se ha probado con los controladores.

### Comportamiento

En los **botones**:

- **«Alternar: on / off»**: cada pulsación enciende o apaga. En una escena se llama **«Pulsar: según GO / Stop»**: la lanza o la para según GO y Stop de la barra superior.
- **«Flash: mientras se pulsa»**.
- **«Solo encender»** / **«Solo apagar»**.

Los botones de playback actúan al pulsar, salvo el flash, y no tienen esta opción.

En **«Armar los efectos especiales»**, «Alternar: on / off» arma o desarma, «Solo encender» arma, «Solo apagar» desarma y «Flash: mientras se pulsa» los deja armados mientras lo mantienes. **«Parada de show»**, **«Recuperar lo que sonaba»** y **«Fundido a negro»** no tienen esta opción: la parada de show cuenta cuánto mantienes pulsado y cuándo sueltas (si se pierde el mensaje de soltar, cambia igual al segundo, y la siguiente vez funciona como siempre); los otros dos actúan al pulsar. Las acciones de las cues nunca arman los efectos, ni ponen la parada de show, ni recuperan, ni hacen un fundido a negro.

El flash de un playback usa el ataque y la caída de ese playback (ver [Propiedades de un playback](playbacks.md#propiedades-de-un-playback)). Con «O una cuelist o una escena, esté donde esté», usa los del primer playback que la tiene; si no está en ningún playback, es al momento. Con «Alternar», una pulsación durante la caída lo vuelve a subir.

En los **faders**:

- **«Absoluto: sigue al fader»**.
- **«Incremental: un paso por pulsación»** (para botones que suben o bajan).
- **«Relativo: encoder sin fin»** y **«Relativo: encoder, 1 sube y 127 baja»** (encoders sin fin).
- **«De»** … **«a»**: el rango, de 0 a 100 %. **«Invertir»** le da la vuelta.
- **«Paso %»** y **«En bucle»** (incremental y relativo).
- **«Recoger el fader (sin motor)»** (absoluto): el fader del controlador solo mueve el nivel después de alcanzarlo, sin saltos. Con un fader motorizado no hace falta. En el fader A/B de un playback, el primer valor que llega solo dice dónde está; después, el fader del controlador tiene que alcanzar al de la pantalla.

### Feedback

Con MIDI u OSC, **«Feedback»** hace que el programa **encienda el botón del dispositivo** o **mueva su fader motorizado**. Solo se envía lo que cambia.

Un fader motorizado (absoluto) no se mueve mientras lo mueves tú. El programa espera a que lo dejes quieto 0,4 s y solo lo corrige si su destino quedó en otro valor, por ejemplo porque otra cosa lo cambió. Mientras no lo tocas, la pantalla, otra página de playbacks u otro control lo mueven enseguida. Los encoders y los botones no esperan.

Para los LEDs de los botones MIDI:

1. En **«LEDs de»**, elige **«Cualquier controlador (números)»** o tu controlador: **Akai APC mini**, **Akai APC mini mk2**, **Akai APC40 mkII** o **SMC-PAD**.
2. Para **«Encendido»**, **«Apagado»**, **«En pausa»** y, en las escenas, **«En fundido»**, elige el color en las muestras (en una APC) o escribe el valor (0–127) para cualquier otro controlador.
3. En los pads RGB, elige también cómo se encienden: **«Tenue»**, **«Pleno»**, **«Pulsando»** o **«Parpadeo»** en la APC mini mk2 y el SMC-PAD, y **«Fijo»**, **«Pulsando»** o **«Parpadeo»** en la APC40 mkII. Pulsando o en parpadeo, el pad alterna entre el color y apagado. Sin elegir nada, «Encendido» luce en **«Pleno»** (**«Fijo»** en la APC40 mkII), «Apagado» en **«Tenue»** (**«Fijo»** en la APC40 mkII) y «En fundido» en **«Pulsando»**.

**«En fundido»** (en «Lanzar una escena» y «Escena N de un grupo»): activa **«Color propio durante el fundido»** y el botón luce ese color mientras la escena entra con su fundido y mientras sale con el suyo. En una cuelist, luce mientras su cue hace el fundido. Sin él, al entrar luce como «Encendido» y al salir como «Apagado». Una escena en pausa o esperando luce como «En pausa».

Al aprender un pad de una Akai APC: **«Armar los efectos especiales»** luce en rojo mientras están armados y apagado si no (rojo al 100 % en la APC mini mk2); **«Parada de show»**, en rojo mientras está puesta y en rojo con parpadeo mientras la mantienes; **«Recuperar lo que sonaba»**, en amarillo mientras se puede (pulsando en la APC mini mk2 y en la APC40 mkII); **«Fundido a negro»** se enciende mientras funde. Los botones de un solo LED se encienden como siempre (la parada de show parpadea mientras la mantienes). No se ha probado con los controladores.

**«Estado del directo»** tiene cuatro estados: **«Error nuevo»**, **«Todo bien»**, **«Aviso»** y **«Error visto»** (este, siempre con su color: no tiene interruptor). Al aprenderlo en un pad de una APC mini mk2 o de una APC40 mkII: magenta parpadeando con un error nuevo, magenta con un error visto, naranja con solo avisos y apagado con todo bien (un pad verde encendido es «sonando» en las plantillas). En un pad de esas dos hecho a mano (eligiéndolo en **«Controla»**, también en un pad que controlaba otra cosa), sin elegir nada, «Error nuevo» luce en **«Parpadeo»** y «Error visto» en **«Pleno»** (**«Fijo»** en la APC40 mkII) con el color de «Error nuevo» (o el de «En fundido», si lo traía de una escena) si no le eliges otro; lo que elijas en sus filas manda. Un pad que controlaba otra cosa se queda con sus colores y con la forma de lucir de «Aviso», salvo si así luciría igual que «Error nuevo» o «Error visto»: entonces «Aviso» pasa a **«Pulsando»**; si era verde, elige otros colores, porque verde encendido es «sonando». La APC mini de primera generación no tiene más colores: rojo parpadeando con un error nuevo, rojo con uno visto y amarillo parpadeando con avisos; ponlo lejos del pad de «Armar los efectos especiales». En un pad de la APC mini de primera generación hecho a mano, parpadear es una muestra más (las que llevan «~», como «Rojo, parpadeando»), y en otro controlador, un número más: cada estado luce con la muestra o el número que tenga, y «Error visto», sin uno propio, como «Error nuevo». Pulsarlo es «enterado»: los problemas de ahora, también los avisos, quedan vistos y el pad deja de parpadear; uno nuevo lo vuelve a hacer parpadear. El pad de un controlador desconectado no puede mostrar nada. No se ha probado con los controladores.

Los LEDs del controlador se apagan al cerrar el programa, al borrar un mapeo o moverlo a otro control, al abrir otro show o al desactivar el dispositivo o su feedback.

### Los colores del SHOW en los pads

Un pad RGB de una Akai APC (APC mini mk2 o APC40 mkII) que aprendes desde un **botón del SHOW** se enciende con el color de ese botón: pleno mientras suena, tenue mientras está apagado (en la APC40 mkII, un tono más oscuro del mismo color) y pulsando en pausa. Si le cambias el color al botón, el pad cambia con él, y si mueves el botón dentro de su sección, el pad lo sigue. Un botón en **«Flash: mientras se pulsa»** da un pad en flash. La APC mini de primera generación solo tiene verde, rojo y amarillo: el pad toma el más parecido y se apaga cuando no suena nada; con un botón azul, cian, violeta, blanco o gris se queda con sus propios colores. Un botón sin color propio da al pad el azul que tiene en el tema «Oscuro» y en el móvil, aunque uses otro tema.

Los pads que aprendes desde los botones de un **playback** (GO, Pausa/Atrás, Flash) toman el color del playback: el suyo o, si no tiene, el de su tipo de escena. Siguen al playback que está en ese puesto: si cambias de página de playbacks, toman el color del de la nueva página; con el puesto vacío se quedan como estaban.

En el editor del mapeo, **«Color del LED»** dice de dónde lo toma («Del botón del SHOW: Rojo · Principal»):

- **«Buscar en el SHOW»**: los botones del SHOW que hacen lo mismo que el mapeo, con su color. Elige uno y el pad toma el suyo.
- **«Colores propios»**: quita el enlace. El pad se queda con los colores que tiene y puedes elegirlos en las muestras.
- **«Apagado»**: **«Su color, tenue»** u **«Oscuro»**.

Si su botón ya no está (por ejemplo, borraste su sección), el pad toma el color del botón que hace lo mismo en otro sitio del SHOW; si hay varios de distintos colores, se queda con los que tenía hasta que eliges uno. Parar todo, tap y BeatGO no tienen estado: su pad luce tenue y se enciende pleno mientras lo mantienes. Los pads de **«Armar los efectos especiales»**, **«Parada de show»**, **«Recuperar lo que sonaba»**, **«Fundido a negro»** y **«Estado del directo»** se quedan siempre con sus colores; los botones de un solo LED y las teclas no tienen color.

Para los pads de un controlador que ya tiene mapeos (por ejemplo, de «Mapear todo»), abre **«Mapear todo»** en su fila de «Dispositivos» y elige **«Tomar los colores del SHOW»**. Cada pad que hace lo mismo que un botón del SHOW toma su color, y los botones de un playback sin botón en el SHOW, el del playback. Un aviso dice cuántos pads tomaron color y cuántos hacen lo mismo que botones de varios colores: en esos, elige uno con «Buscar en el SHOW». Los pads que ya toman un color no cambian.

En la lista de mapeos, un cuadrado muestra el color con el que se enciende cada pad, con un eslabón si es el de un botón del SHOW o de un playback. El enlace se guarda con el show.

> **Sin probar con equipos reales:** cuánto se parecen los colores de los pads a los de la pantalla, si el tenue se distingue bien del apagado, los tonos oscuros de la APC40 mkII y los tiempos de los mensajes MIDI. Los colores salen de la tabla de colores de cada controlador.

### Duplicar y eliminar

**«Duplicar»** crea una copia del mapeo (útil para otro dispositivo o canal) y **«Eliminar»** lo borra. Antes pregunta. En la lista, **↑** y **↓** pasan de un mapeo a otro, **Supr** elimina el seleccionado y **«Buscar…»** la filtra.

## Teclado

Los mapeos de teclado funcionan en cualquier página y tienen preferencia sobre los atajos del programa que usen la misma tecla. No se disparan mientras escribes en un campo de texto (en Programar, mientras la línea de comandos tiene el teclado) ni con Ctrl o Alt pulsados. Los botones del SHOW tienen además su propia tecla, que funciona solo en la página Show (consulta [Show](show.md#opciones-de-un-botón)). La tecla **Pausa** es la de la [parada de show](directo.md#parada-de-show) (pulsada dos veces) y no se puede aprender. Si un show ya tenía un mapeo en Pausa, Pausa sigue haciendo lo de ese mapeo y no la parada de show, que sigue con un botón del SHOW, un pad o el móvil: al abrirlo un aviso lo dice una vez («Este show tiene la tecla Pausa mapeada: …»), su fila sale en naranja («Tecla PAUSA (en lugar de la parada de show)») y el editor avisa bajo la tecla. Bórralo o dale otra tecla para tener la parada de show en Pausa. Un mapeo de teclado a «Parada de show» en otra tecla se mantiene 1 s, como un pad (en un portátil sin Pausa); si el programa pierde el teclado mientras la mantienes (otra ventana, un aviso de Windows), se suelta y no cambia nada.

## Plantillas para Akai APC

**«Mapear todo»** asigna de una vez un controlador entero. Está en cada dispositivo MIDI de la pestaña «Dispositivos»:

1. Pulsa **«Mapear todo»** en tu controlador.
2. Elige la plantilla:
   - **«Akai APC mini → Grupos»** / **«Akai APC mini mk2 → Grupos»**
   - **«Akai APC mini → Playbacks»** / **«Akai APC mini mk2 → Playbacks»**
   - **«Akai APC40 mkII → Playbacks»**
   - **«SMC-PAD → Grupos»** (consulta [El SMC-PAD por USB](mapeos.md#el-smc-pad-por-usb))
3. Lee qué hace cada control y pulsa **«Mapear»**. Los mapeos que tuviera ese dispositivo se sustituyen; si su entrada estaba apagada, se activa.

**→ Grupos** (APC mini y mk2): cada columna de pads lanza las escenas de un grupo (verde: sonando; amarillo: lista; apagado: no hay escena). Los faders son los masters de los grupos y el último el gran master. Los botones de debajo de los pads liberan los grupos; los de la derecha son banco de grupos, banco de escenas, pausa, tap, BeatGO, anterior, siguiente y flash. Con Shift mantenido, cada pad hace el flash de su escena, cada fader es la velocidad de su grupo, y el primer botón de la derecha es blackout y el último, parar todo. Los faders recogen el nivel.

**→ Playbacks** (APC mini y mk2): cada columna es un playback 1-8 de la página de playbacks actual: su fader (recoge el nivel) y, desde abajo, GO, Pausa/Atrás, Flash y sus 5 primeras cues (la cue 1 arriba). El botón de debajo de los pads lo libera. El último fader es el gran master; los botones de la derecha son página anterior y siguiente, GO y Atrás del playback seleccionado, blackout (con Shift), tap, BeatGO y parar todo (con Shift). Si el fader de un playback está en A/B (ver [El fader](playbacks.md#el-fader)), cada recorrido del fader de la APC es un GO cuyo fundido haces a mano.

**→ Playbacks** (APC40 mkII): cada pista es un playback 1-8 de la página actual: su fader, GO en el botón de pista, Pausa/Atrás en S, Flash en el armado de grabación, seleccionar y liberar, y sus 5 primeras cues en los clips (verde: sonando; verde pulsando: la siguiente; azul tenue: las demás). Los botones de escena van a las páginas 1-5, los de banco cambian la página y el grupo, y Play y Record son GO y Atrás del playback seleccionado. Los mandos de device son los faders de los playbacks 9-16 y los mandos de pista, los masters de los primeros grupos.

La APC mini mk2 se pone sola en modo Session, y la APC40 mkII en modo Ableton: al arrancar el programa, al abrir un show, al activar su feedback, al volver a enchufarla y con «Mapear todo». En los modos Nota o Batería, los pads de la mk2 no llegan a los mapeos.

> **Consejo:** después de «Mapear todo», cada control aparece como un mapeo normal en la lista: puedes cambiar cualquiera, o borrarlo, sin tocar los demás.

**Tus plantillas:** en el mismo menú, **«Guardar sus mapeos como plantilla…»** guarda en un archivo `.dtcmap` los mapeos del controlador, con los colores de sus LEDs. **«Con una plantilla mía…»** la aplica a cualquier controlador, en este show o en otro, y sustituye los mapeos de ese dispositivo. Cada control va a lo que en ese show tiene el mismo nombre (su escena, su grupo, su paleta o su página del SHOW); los playbacks van por su página y su número. Lo que no está se queda sin hacer nada, y un aviso dice cuántas cosas faltan. Los mapeos de faders del SHOW solo pasan entre shows con las mismas páginas, como dos versiones de un mismo show. Úsala en un controlador del mismo modelo: cada modelo tiene sus notas y sus colores.

## El SMC-PAD por USB

El **SMC-PAD** (16 pads de colores, 8 ruedas y 5 botones) toma sus colores del programa **conectado por USB**: actívalo en «Dispositivos» con su nombre, **SMC-PAD** (sus otros puertos, «MIDIIN2 (SMC-PAD)» y «MIDIIN3 (SMC-PAD)», no hacen falta). Sus pads tienen los mismos colores que los de la APC mini mk2 y lucen de las mismas formas, también con los [colores del SHOW](mapeos.md#los-colores-del-show-en-los-pads). Sus ruedas y sus botones se mapean, pero no tienen luz.

- **Por Bluetooth** se mapea igual, pero sus pads no toman colores. Si ya lo tenías mapeado por Bluetooth, conéctalo por USB y, en la fila de su puerto Bluetooth, pulsa **«Usar otro…»** y elige **SMC-PAD**: todos sus mapeos pasan al USB, ya con colores.
- **«Mapear todo» › «SMC-PAD → Grupos»**: cada columna de pads lanza las 4 primeras escenas de un grupo, desde arriba (verde: sonando; amarillo: lista; apagado: no hay escena): los grupos 1-4 con PAD BANK encendido y los 5-8 con él apagado. Las ruedas son los masters de los grupos y recogen el nivel. ◀ cambia el banco de grupos, ▶ el de escenas, play es BeatGO, stop es parar todo y grabar es Shift. Con Shift mantenido, los pads lanzan las escenas 5-8, las ruedas son la velocidad de los grupos, play es tap y stop es blackout.
- **Con PAD BANK apagado**, las notas de sus pads cambian con la octava del aparato. La plantilla usa la que tiene al enchufarlo.
- **Mientras pulsas un pad**, el aparato le cambia la luz por su cuenta; al soltarlo vuelve el color del programa.
- **Sus propios colores no se pierden**: el programa no guarda nada en su memoria. Vuelven al desactivarlo, al apagar su feedback, al cerrar el programa y al desenchufarlo.

> **Sin probar con equipos reales:** en un SMC-PAD real se han visto sus colores, sus brillos y el pulso, con una prueba aparte. Falta usarlo con el programa en un show, durante horas y con otra versión del aparato.

## Monitor

**«Monitor»** muestra los **mensajes de entrada y salida**: la hora, **IN** u **OUT**, el dispositivo (o «Teclado»), el mensaje y su valor. Mueve un control de un dispositivo activado para ver qué envía. **«Limpiar»** vacía la lista. El mismo monitor, con la misma lista, está en la página [Monitor](monitor.md#entradas), junto a la salida DMX y lo que suena.

El Monitor muestra como **OUT** los cambios de modo que envía el programa: «SysEx · modo Session» en la APC mini mk2 y «SysEx · modo Ableton» en la APC40 mkII.

El piloto verde de la diana, en la barra superior, parpadea con cada mensaje que llega.

## Alt+clic

Fuera del modo Mapear, **Alt+clic** en un control que se puede mapear lo lleva al SHOW: consulta [Show](show.md#llevar-cualquier-control-al-show).
