# Opciones

![La página Opciones](img/opciones.png)

**Opciones** (F9) reúne los ajustes del programa. A la izquierda están los ajustes generales, el arranque, el bloqueo, la seguridad en el directo, el autoguardado y los cierres inesperados, las versiones y la segunda copia, la reproducción y el audio; a la derecha, el control remoto, la biblioteca de fixtures, las actualizaciones, la ayuda y «Acerca de». Los botones de arriba llevan a cada apartado.

Los ajustes de esta página son del ordenador, no del show: valen para todos los shows que abras. Solo la parada de show (en [Seguridad en el directo](opciones.md#parada-de-show)) se guarda con el show.

## General

- **Idioma**: «Idioma del sistema», Español, English, Português, Français, Italiano o Deutsch. Se aplica la próxima vez que arranque el programa.
- **Tema**: **Oscuro**, **Claro**, **Alto contraste** o **Noche (atenuado)**. Cambia al momento. Claro, para salas con luz; Alto contraste, para leer de lejos; Noche, muy oscuro y en rojo, para una cabina a oscuras sin deslumbrarte. El [control remoto](remoto.md) sigue el mismo tema.
- **Tamaño de la interfaz**: de 80 % a 150 %, más pequeño para portátiles pequeños y más grande para pantallas táctiles. Se aplica la próxima vez que arranque el programa.
- **Abrir el último show al arrancar**.
- **Página al arrancar**: la página que se abre al arrancar, una de las pestañas o **La última que usé**. Tras un cierre inesperado se abre siempre Directo, y también si la pantalla de esa página está bloqueada (al arrancar nunca se pide la contraseña). No cuenta si el SHOW se abre a pantalla completa al arrancar.
- **Barra de pestañas**: **Personalizar…** elige qué pestañas hay en la barra lateral y en qué orden, en este ordenador. Consulta [La barra de pestañas](index.md#la-barra-de-pestañas).
- **Revisar el montaje al abrir un show** (activado): unos segundos después de abrir un show, si la [revisión del montaje](patch.md#revisar-el-montaje) encuentra algo grave, una barra lo dice en las páginas de montaje (en el SHOW, en Directo y con el SHOW bloqueado, un aviso). Apagado, no avisa y los fixtures sin su definición se avisan aparte (los de un canal, siempre aparte); «Revisar» sigue contando.

> **Consejo:** el tema Claro va mejor en ensayos de día o al aire libre; Alto contraste, cuando hay mucha luz alrededor de la pantalla.

## SHOW y bloqueo

- **Abrir el SHOW a pantalla completa al arrancar**: para instalaciones y quioscos. El programa arranca en la página Show a pantalla completa.
- **…y bloqueado**: además arranca bloqueado: solo el SHOW, sin navegación. Para salir, mantén pulsado el botón del candado (con la contraseña, si la hay). Consulta [Show](show.md#pantalla-completa-y-bloqueo).
- **Bloquear pantallas**: **«Bloquear…»** / **«Desbloquear…»**. Es lo mismo que el candado de la barra superior.

### Bloquear pantallas

El bloqueo evita que algo cambie por error durante el show. Directo y el SHOW siguen funcionando, y los playbacks siguen sonando.

1. Pulsa el **candado** de la barra superior (o «Bloquear…» aquí).
2. Elige qué bloquear:
   - **Setup**: Patch, Fixtures, Salidas, Mapeos y Opciones. Tampoco se puede abrir ni crear otro show.
   - **Programación**: Programar y Escenas. En Playbacks no se puede grabar, actualizar ni asignar.
   - **Edición del SHOW**: las páginas del SHOW se usan, no se cambian.
3. Si quieres, escribe una **contraseña** (es opcional).
4. Pulsa **«Bloquear»**.

Las páginas bloqueadas llevan un candado en la barra lateral. Al abrir una, se pide la contraseña (si la hay) y se desbloquea todo. Para desbloquear, pulsa el candado de la barra superior. **«Quitar la contraseña»** está en la misma ventana, al bloquear.

## Seguridad en el directo

Lo que protege el show durante el directo (consulta [Seguridad en el directo](directo.md#seguridad-en-el-directo)):

- **Mantener el equipo despierto** (activado por defecto): mientras el programa está abierto, Windows no suspende el equipo ni apaga la pantalla. Al cerrar el programa, o al desactivarlo, Windows vuelve a hacerlo como siempre. No cambia nada de la configuración de Windows.
- **Modo show** (desactivado por defecto): cerrar el programa o abrir otro show pide mantener pulsado un botón. Bloquear el SHOW lo activa; desbloquearlo no lo quita. El escudo de la barra superior lo pone y lo quita igual (consulta [Modo show](directo.md#modo-show)).
- **Parar todo con fundido**: de 0 a 5 s (0 por defecto: al momento, como siempre). Las funciones bajan en ese tiempo; Esc dos veces, al momento. Durante 10 segundos, Ctrl+Z recupera lo que paró (consulta [Parar todo con fundido](directo.md#parar-todo-con-fundido)).
- **Desarmar los efectos sin uso tras**: de 0 a 120 minutos sin disparos (10 por defecto; 0, «Nunca»). Nunca mientras uno dispara (consulta [Efectos especiales protegidos](directo.md#efectos-especiales-protegidos)).
- **Funcionando con batería** y **La suspensión selectiva de USB está activada** solo aparecen cuando pasa. La primera dice cuánta batería queda; la segunda tiene **«Cómo quitarla»**, que abre la sección [Suspensión selectiva de USB](opciones.md#suspensión-selectiva-de-usb), más abajo.

### Parada de show

Qué ilumina la [parada de show](directo.md#parada-de-show) y a qué nivel. Esto sí se guarda con el show, en su sección de DMX Total Control (QLC+ no lo lee).

- **Fixtures**: **«Todas las luces»** (por defecto) o **«Estos grupos…»**, que abre la lista de los grupos de fixtures del show para marcarlos («Grupos que ilumina la parada de show»). Sin ninguno marcado, todas las luces. Un grupo eliminado se quita solo. De los grupos elegidos solo se iluminan las luces: su humo, sus hazers, sus estrobos y sus láseres, nunca.
- **Nivel**: de 0 a 100 % (100 por defecto).

Se iluminan las cabezas móviles, los escáneres, los PAR y washes, las barras LED, los blinders y los dimmers. Un dimmer genérico (Generic › Generic Dimmer) solo cuando su nombre dice que es una luz (PAR, FRESNEL, DIMMER, BLINDER, FOCO, FRONTAL, CONTRA, CENITAL, LUZ, SPOT, PC, SALA…) o su icono en el plano es el de una luz. Los que se llaman VIDEO, TRIGGER, DISPARADOR, RELÉ, MOTOR, PANTALLA, KABUKI, TELÓN… se quedan como están, también dentro de un grupo elegido; un PIRO… es un efecto especial protegido y se apaga. Para iluminar uno de ellos, dale un icono de luz en Patch › «Aspecto» › «Icono». Los dimmers de la biblioteca se iluminan como siempre.

<a id="usb-selective-suspend"></a>

### Suspensión selectiva de USB

Windows puede suspender un puerto USB que le parece sin uso para ahorrar energía, y con él la interfaz DMX: la salida se para en mitad del show. Es un ajuste del plan de energía de Windows. El programa solo lo lee al arrancar (y lo avisa con una barra azul y en esta página): nunca lo cambia. Para quitarla:

1. Abre el **Panel de control** › **Hardware y sonido** › **Opciones de energía**.
2. Junto al plan que usas, pulsa **«Cambiar la configuración del plan»** y después **«Cambiar la configuración avanzada de energía»**.
3. Abre **«Configuración de USB»** › **«Configuración de suspensión selectiva de USB»** y elige **«Deshabilitado»** en **«Con batería»** y en **«Con corriente alterna»** (sin batería, solo hay un valor).
4. Pulsa **«Aceptar»**.

Si la interfaz se sigue parando, abre el **Administrador de dispositivos** y, en las propiedades de cada **«Concentrador raíz USB»**, en la pestaña **«Administración de energía»**, quita **«Permitir que el equipo apague este dispositivo para ahorrar energía»**. Los nombres pueden cambiar un poco según la versión de Windows.

> **Sin probar con equipos reales:** los cambios de batería y de corriente, el porcentaje de batería, el efecto real de mantener el equipo despierto y la lectura de la suspensión selectiva de USB.

## Autoguardado y cierres inesperados

- **Guardar una copia de recuperación**, **Cada (minutos)**: de 1 a 60.
- **Volver a abrir el programa tras un fallo** (activado): tras un fallo, el programa se vuelve a abrir solo en unos segundos, en reposo, y pregunta; no tras una sesión de menos de 60 s ni dos veces en 10 minutos (consulta [Tras un cierre inesperado](directo.md#tras-un-cierre-inesperado)).

El autoguardado no toca el archivo del show: cada pocos minutos, si hay cambios sin guardar, guarda aparte una copia de recuperación, y el punto **●** sigue ahí. Solo **Guardar** escribe el archivo; la versión que había antes del primer guardado de cada sesión se conserva como `.bak`. Además, cada Guardar conserva el archivo que reemplaza en la carpeta «Versiones» (consulta [Versiones anteriores](opciones.md#versiones-anteriores)). La copia se borra al guardar, al cerrar (guardando o no) y al abrir otro show. Si el programa se cierra de forma inesperada, al volver a abrirlo te ofrece lo que sonaba y la copia en un solo aviso («El programa se cerró de golpe», con «Recuperar también los cambios sin guardar»), o solo la copia si no sonaba nada («¿Recuperar el show sin guardar?»): al recuperarla se abre ese show con sus cambios, todavía sin guardar; guárdalo para conservarlos. Una copia que no usas no se borra: se guarda aparte, en «Copias de recuperación» (la flecha **▾** junto a «Abrir»), hasta que guardas otra vez su show o 30 días. «Descartar», en «¿Recuperar el show sin guardar?», la borra. En la barra superior se ve la hora de la última copia («copia de recuperación…»); si falla (un disco lleno), aparece un aviso en rojo, y el [piloto de salud](directo.md#piloto-de-salud) lo recuerda en naranja hasta la siguiente copia buena o hasta que guardas. «Abrir Opciones», en su lista, te trae a este apartado, que lo dice también.

## Versiones y segunda copia

Además del autoguardado, dos protecciones del archivo del show: las versiones anteriores, junto al show, y una segunda copia en otra carpeta (un USB o el portátil de reserva).

### Versiones anteriores

Cada **Guardar** conserva el archivo del show que reemplaza, tal como estaba, en una carpeta **«Versiones»** junto al show, con la fecha y la hora en que se guardó ese archivo: `Versiones\EDC 2026-11-21 23.15.07.qxw`. También al guardar encima de otro archivo con «Guardar como…» (se conserva el que había, en su propia carpeta), al hacer la copia para QLC+ encima de un archivo y con «Volver a esta versión». Si nada cambió, no hay versión; el autoguardado, las importaciones y las copias de recuperación no hacen versiones. La carpeta toma el nombre en el idioma del programa al crearla (Versiones, Versions, Versões, Versioni, Versionen) y se leen todas. El `.bak` sigue como siempre.

- **Guardar versiones anteriores** (activado por defecto). Desactivado, no se hacen versiones nuevas, pero las que hay se siguen viendo y abriendo.
- **Conservar las más nuevas**: de 5 a 100 (20 por defecto), y **…y la más nueva de cada día, durante (días)**: de 0 a 365 (30 por defecto; 0, solo las más nuevas). Como mucho 50 por show, o el número de arriba si es mayor. Las que sobran se quitan al guardar y van a la Papelera de reciclaje (si la unidad no tiene, se borran). Si bajas los números, un aviso dice cuántas quitará el próximo Guardar («Al próximo Guardar se quitarán 6 versiones de “EDC”»).

Las versiones están en la flecha **▾** junto a «Abrir», en **«Versiones anteriores»**, la más nueva arriba: «Hoy 18:40», «Ayer 23:15», «jue 19 nov · 21:02», con «· 1.1.0» si la guardó otra versión del programa, y una marca en la abierta; arriba de todo, antes de la lista, **«Abrir la carpeta de versiones»**. Sin versiones (un show sin título o que aún no se guardó dos veces), la entrada sale apagada (y, con las versiones desactivadas, lo dice). Abrir una sustituye al show abierto como «Abrir» (antes pregunta si guardar los cambios y, con el Modo show, pide mantener pulsado): se abre sin título, como «EDC (versión 2026-11-21 23.15)», con los sonidos, vídeos e imágenes de la carpeta del show, y el archivo del show no se toca. Una barra azul lo dice en las páginas de montaje (todas menos Directo y el SHOW), con **«Volver a esta versión»** (pregunta antes; el show que había pasa a ser una versión, también con las versiones desactivadas; si ya no está en su carpeta, la versión se guarda allí con su nombre), **«Guardar como…»** (en la carpeta del show, con ese nombre) y **«Abrir el show actual»**. En Directo, en el SHOW y con el SHOW bloqueado no sale la barra, que movería los botones bajo la mano: un aviso lo dice una vez al abrirla, con dónde están sus botones, y la barra sale al pasar a una página de montaje. Un archivo de una carpeta de versiones se abre siempre así, también desde el Explorador, y nunca se guarda encima de él. Para recuperar solo una escena borrada, impórtala de la versión (consulta [Patch](patch.md#importar-de-otro-show)).

### Segunda copia

Con **«Copiar también en otra carpeta»**, cada **Guardar** copia también el show en otra carpeta: un USB o una carpeta compartida del portátil de reserva. Es una copia de ida: lo que cambie allí nunca vuelve a este ordenador, y las versiones anteriores se quedan aquí. El show va a una carpeta con el nombre de la carpeta del show (`E:\DTC\DMXTotalControl\EDC.qxw`; «Shows» para un show en la raíz de una unidad), así los sonidos y los vídeos siguen en su sitio en el otro ordenador. Los fixtures van dentro del archivo del show. Las copias nunca entran en los shows recientes.

- **Copiar también en otra carpeta** (desactivado por defecto) y **Carpeta de la copia**, con **«Elegir…»**: una carpeta para todos los shows. Se ve con el nombre de su unidad: «E:\DTC («KINGSTON»)». No se puede elegir la carpeta del show abierto (ni una dentro de ella) ni una carpeta de versiones.
- **Copiar también sonidos, vídeos e imágenes** (activado por defecto): los que están dentro de la carpeta del show, solo si allí faltan o cambiaron. Los que están fuera no se copian, y debajo se dice cuántos y cuáles («1 archivo del show está fuera de su carpeta y no se copia: Outro.wav»). El SHOW guarda sus imágenes con su ruta completa: no se verán en otro ordenador si la carpeta cambia (debajo se nombran).
- Debajo, cómo va: «Última copia: “EDC” a las 19:09», «Copiando “EDC” · Intro.wav (42 %)», en naranja la carpeta que no está o que no responde, en rojo un error (la unidad llena, protegida contra escritura, un archivo de más de 4 GB en una unidad FAT32…; un archivo que no puede ir, como ese, deja ir a los demás). **«Copiar ahora»** intenta otra vez lo que espera (en Modo show, también con sus sonidos, vídeos e imágenes) o, si no espera nada, copia el show abierto.

Nunca detiene el programa: la copia se hace aparte, después de guardar el show; los sonidos y los vídeos, a 4 MB/s como mucho, y en Modo show solo el archivo del show (lo demás, con «Copiar ahora» o al quitar el Modo show; si el Modo show se pone a mitad de una copia, lo que falta espera). Si la carpeta no está al guardar (el USB no está puesto), un aviso lo dice una vez por show, debajo de «Show guardado» («La segunda carpeta no está (E:\DTC): se copiará al volver»), el nombre del show en la barra superior va seguido de **«· sin segunda copia»** en naranja hasta que se copie y el [piloto de salud](directo.md#piloto-de-salud) dice «Segunda copia pendiente» («Abrir Opciones» trae a este apartado). Se intenta otra vez al guardar, al conectar una unidad, cada minuto, con «Copiar ahora» y al abrir otra vez el programa, y al hacerse lo dice: «Copia hecha en E:\DTC». Una carpeta que tarda más de 20 s en responder sale en naranja («la carpeta no responde»): no se cancela nada. Un USB que cambia de letra (era E: y ahora es F:) se encuentra solo; uno formateado otra vez, solo si tiene el mismo nombre y la carpeta sigue en él; si no, «vuelve a elegir la carpeta en Opciones» (elegir otra vez la misma carpeta, en un USB nuevo con esa letra, también vale: se mira de nuevo en qué unidad está).

Nunca escribe encima de una copia que cambió en otro ordenador (el portátil de reserva guardó allí): antes la aparta con otro nombre, «EDC (cambiado en otro ordenador 2026-11-21 19.09).qxw», y un aviso lo dice (uno para todos los archivos de una copia); el piloto de salud lo recuerda («Una copia cambiada en otro ordenador se guardó aparte») hasta que se abre otro show. Una unidad FAT32 guarda la hora local: tras el cambio de hora de verano, sus copias no cuentan como cambiadas. Una copia a medias (un USB sacado mientras copia) nunca sustituye a la anterior. Si el show no se pudo guardar (un disco lleno), la copia se hace igual con lo que se iba a guardar: «No se pudo guardar EDC.qxw, pero hay una copia en E:\DTC\DMXTotalControl\EDC.qxw». Un show abierto desde la segunda carpeta no se copia. Al cerrar el programa se espera como mucho 3 s a una copia que no acaba; lo que falta se copia al abrirlo otra vez.

> **Sin probar con equipos reales:** memorias USB sacadas a mitad de copia, unidades FAT32 y exFAT, letras de unidad que cambian, la carpeta compartida de un portátil dormido, un USB colgado al cerrar el programa, el aviso «No hay ningún disco» de Windows, las carpetas de OneDrive y la salida DMX USB durante una copia grande.

### Un show guardado con una versión más nueva

Desde esta versión, el archivo del show dice qué partes lleva. Al abrir un show guardado con una versión más nueva de DMX Total Control, una barra lo dice (la azul y la naranja, en las páginas de montaje; en Directo, en el SHOW y con el SHOW bloqueado, un aviso con su texto al abrirlo):

- **Azul** (se puede ocultar): solo la versión es más nueva; puede tener partes que esta no conoce.
- **Naranja** (se puede ocultar): trae partes que esta versión no conoce y que se perderían al guardar encima; **«Guardar como…»** propone otro nombre, con el número de esta versión del programa («EDC (1.2.0)»).
- **Roja**, en todas las páginas, también en Directo, en el SHOW y con el SHOW bloqueado: trae ajustes de seguridad que esta versión no aplica (efectos especiales protegidos, canales aparcados, parada de show, protección del gran master). Actualiza el programa antes del show; **«Entendido»** quita la barra un momento después, para que un doble toque no pulse lo que hay debajo. Lo que guardes con esta versión ya no lleva esos ajustes: guardarlo encima (después de la pregunta) quita la barra, y guardarlo con otro nombre la deja y dice dónde siguen (el archivo de antes, o su versión en «Versiones anteriores»); actualizar el programa no los devuelve al show guardado.

Guardar encima de un archivo así (Guardar, «Guardar como…», «Volver a esta versión») pregunta antes, una vez por archivo en cada sesión, **«¿Guardar encima de “EDC”?»**: **«Guardar con otro nombre…»** (propone «EDC (1.2.0)» en la misma carpeta), «Guardar encima» (el archivo que había queda como versión) o «Cancelar». Las versiones del programa anteriores a esta no avisan: usa la misma versión en todos los ordenadores del show.

> **Sin probar con equipos reales:** las versiones de un show en una carpeta de OneDrive, de red o en un USB, y la Papelera de reciclaje de esas unidades.

## Reproducción

- **Prioridad por defecto de las escenas nuevas**: de 0 a 10. Si dos escenas controlan el mismo canal, gana la de mayor prioridad (consulta [Prioridades](directo.md#prioridades)).
- **Prioridad de la edición en vivo**: lo que pongas en Programar gana a las escenas de esta prioridad o menor. Con 10, a todas las escenas.
- **Al lanzar una escena, las ediciones en vivo**:
  - **«Le devuelven sus canales a la escena»**: los canales que toca la escena dejan de estar en el programador.
  - **«Se mantienen siempre»**.
  - **«Se restablecen todas»**: el programador se vacía.
- **El grand master actúa sobre**: **«Canales de intensidad»** (la luz: los dimmers y los colores de los fixtures sin dimmer) o **«Todos los canales»**. Nunca baja los fixtures [protegidos del gran master](patch.md#límites).

## Audio

- **Entrada de audio**: el micrófono o la entrada de línea que escuchan **Pulso** y las matrices de audio. **«Predeterminada del sistema»** usa la que tenga el sistema operativo. Pulso cambia de entrada al momento; una matriz de audio que ya esté sonando, la próxima vez que arranque. Una entrada elegida que ahora no está conectada sale como «(no conectada)», y mientras tanto se usa la predeterminada.
- **Timecode LTC**: las cuelists «Timecode» con [timecode externo](escenas.md#opciones-de-la-cuelist) siguen el LTC que llega por la entrada de audio, hacia delante y a su velocidad normal. Si la entrada es estéreo se mezclan sus dos canales: no pongas música en el otro. Es de este ordenador, no del show.
- **Tempo del show**: de dónde sale el BPM. Es de este ordenador, no del show. Los FX en «BPM del show», las escenas en BPM y los chases lo siguen solos.
  - **«A mano (Tap)»**: el que marcas con Tap o escribes, como siempre.
  - **«Escuchar la música»**: el de la música de la entrada de audio.
  - **«Reloj MIDI»**: el de un mezclador de DJ o un programa de música. Activa antes su dispositivo en [Mapeos](mapeos.md).
  - **«Programa de DJ (OS2L)»**: los pulsos de un programa de DJ por la red. El programa lo encuentra solo; si no, dale la IP de este ordenador y el puerto que sale debajo. Windows puede pedirte permiso para la red.
  - Debajo se lee si llegan los pulsos. Si se pierden, sigue el último BPM. Al marcarlo a mano (Tap, **−**, **+**, un fader o una cue) queda **fijado**: suelta **Fijar** en la sección [Ritmo](show.md#tipos-de-sección) del SHOW para volver a seguirlos.

## Shows recientes

La lista de los últimos shows abiertos (también en la flecha **▾** de la barra superior, con las [versiones anteriores](opciones.md#versiones-anteriores) del show abierto). **«Vaciar lista»** la borra. Un clic en uno lo abre.

## Control remoto

Para usar las páginas del SHOW desde un móvil o una tablet en la misma red wifi, sin instalar nada:

- **Control remoto activado**.
- **Puerto**: cámbialo si otro programa lo usa (por defecto, 8800). Si está ocupado, se avisa en rojo.
- **PIN**: se pide una vez en cada dispositivo. Vacío, cualquiera en la red puede usarlo.
- **Nombre en la red**: el móvil abre el remoto con `http://dmxtotalcontrol.local:8800/`, aunque cambie la dirección del ordenador (iPhone, iPad y móviles Android recientes). Si otro ordenador ya usa el nombre, este toma `dmxtotalcontrol-2`. Vacío, no hay nombre. Si el puerto de red 5353 no está disponible, o si otros ordenadores usan el nombre y del `-2` al `-9`, se avisa en rojo.
- Las **direcciones** que hay que abrir en el navegador del móvil, con un botón para copiarlas. Delante de cada una está el nombre de su red, como la llama Windows («Wi-Fi», «Ethernet 2»). Primero va la dirección **«Por nombre»**, luego la wifi, después el cable y al final los adaptadores virtuales y las VPN. La lista se actualiza sola unos segundos después de conectar o desconectar una red. Si el ordenador no está en ninguna red, en su lugar aparece un aviso.
- Un **código QR** de la dirección marcada con un borde (al principio, la primera numérica), para abrirla con la cámara del móvil. Haz clic en otra dirección para cambiarla. Si hay PIN, el código lo lleva y el móvil entra sin pedirlo. **«Más grande»** lo muestra en grande.
- Cuántos dispositivos están conectados.

Consulta [Control remoto](remoto.md).

## Visualizador 3D

El **visualizador 3D** es un programa aparte, que se instala por su cuenta: muestra el escenario en 3D con la luz de este show, mientras lo programas y en directo. Si está en este ordenador, la [barra superior](index.md#la-barra-superior) tiene el botón del **cubo**:

- **Un clic** en el cubo abre el visualizador (o se conecta a la ventana que abrió antes) y le pasa el show guardado. Si junto al show hay un proyecto del visualizador con el mismo nombre (`.mvr`), abre ese proyecto: el escenario que guardaste allí, sin los cambios que hagas después en el show. Al abrir aquí otro show, se abre también allí. Si el visualizador tiene cambios sin guardar, se queda con su proyecto y lo avisa: nunca se pierden.
- **Conectado**, el cubo se ve resaltado y el visualizador recibe la salida DMX de este ordenador tal como sale (con el gran master, el Blackout y los canales aparcados), aunque [Salidas](salidas.md) no tenga ninguna salida. Va por sACN solo dentro del ordenador, nunca a la red: el universo 1 es el sACN 1, el 2 el sACN 2, y así. Lleva prioridad 150, para que el visualizador lo prefiera a una salida E1.31 de los mismos universos.
- Conectado, el menú del cubo tiene **«Abrir este show en el visualizador 3D»** (el show como está guardado: guarda antes para ver tus cambios; o su `.mvr`, si lo tiene) y **«Desconectar el visualizador 3D»** (deja de mandarle DMX; el visualizador sigue abierto). Si cierras el visualizador, el cubo se apaga y se avisa. En naranja, está arrancando o ha perdido la conexión y lo vuelve a intentar.

En esta sección:

- **Programa**: dice si es el visualizador instalado o uno elegido a mano. **«Elegir…»** usa otro programa (`.exe`), por ejemplo una versión de prueba; **«Usar el instalado»** vuelve al instalado.
- **Estado**: conectado (y cuántos universos recibe) o sin conectar, con **«Abrir el visualizador 3D»** o **«Desconectar»**.

## Biblioteca de fixtures

Indica cuántas definiciones de fixtures hay disponibles (la biblioteca incluida, los genéricos y los tuyos) y permite ampliarla:

- **Fixtures del show abierto**: aparece cuando el show abierto tiene fixtures sin su definición, tipos que tu biblioteca no tiene o tipos con otra versión en ella, y dice cuántos. **«Ver…»** abre «Fixtures de este show» (consulta [Fixtures](fixtures.md#los-fixtures-viajan-con-el-show)).
- **Open Fixture Library**: **«Descargar»** (necesita internet). Ya descargada, se ve cuántos fixtures tiene y cuándo se descargó, y el botón pasa a ser **«Actualizar»**: trae los fixtures nuevos y los mejorados, y conserva tus fixtures y los que la biblioteca ya no tenga. Si hay novedades, se dice y el botón se resalta (consulta [Fixtures](fixtures.md#open-fixture-library)).
- **Importar archivos de fixtures**: **«Importar…»** definiciones `.qxf` (el formato de QLC+), archivos `.gdtf` o un `.zip` con ellos.
- **Fixtures GDTF**: **«GDTF-Share…»** busca, descarga e importa fixtures de GDTF-Share (consulta [Fixtures](fixtures.md#gdtf-share)); **«Importar GDTF…»** importa archivos, carpetas o el `.zip` de su descarga múltiple. Indica cuántos fixtures GDTF hay en la biblioteca.
- **Fixtures descargados de GDTF-Share**: aparece cuando los hay. **«Convertir otra vez»** los convierte de nuevo con esta versión del programa, desde el `.gdtf` guardado (consulta [Fixtures](fixtures.md#convertir-otra-vez)).
- **Revisiones más nuevas en GDTF-Share**: aparece cuando fixtures GDTF de la biblioteca tienen una revisión más nueva en GDTF-Share. **«Actualizar»** los muestra en GDTF-Share, donde **«Actualizar todos»** descarga la más nueva de cada uno y la convierte: los fixtures patcheados con ellos la reciben. Cuenta los que descargaste de GDTF-Share. Un archivo importado a mano cuenta si el texto de su última revisión coincide con una sola revisión de GDTF-Share. Se basa en la última lista de GDTF-Share que tiene el programa (consulta [Fixtures](fixtures.md#revisiones-más-nuevas)).
- **Importar mis fixtures de QLC+**: **«Importar»** copia los fixtures que creaste en QLC+.
- **Carpeta de fixtures de usuario**: **«Abrir carpeta»**.

Todo esto se explica en [Fixtures](fixtures.md).

## Actualizaciones

- **Buscar actualizaciones al arrancar**: una vez al día, en GitHub: el programa y, si descargaste la Open Fixture Library, si tiene fixtures nuevos (un aviso lo dice). Si guardaste tu cuenta de GDTF-Share, también se conecta a GDTF-Share y avisa si los fixtures que descargaste de allí tienen revisiones más nuevas (cada revisión se avisa una vez). No se descarga ni se instala nada sin preguntarte. Sin internet, no molesta.
- **Incluir versiones de prueba**: las novedades antes, menos probadas. Con una versión de prueba instalada está encendido, y la versión final llega como una actualización más.

Debajo se ve el estado («Tienes la última versión», «Ya está disponible la versión…») y los botones:

- **«Buscar actualizaciones»**: comprueba ahora (también la Open Fixture Library).
- **«Novedades»**: lo nuevo de esa versión.
- **«Descargar e instalar»**: descarga el instalador y comprueba su huella SHA-256 antes de guardarlo. Si una versión no publica su huella, solo se puede descargar desde su página («Ver en GitHub»).
- **«Instalar ahora»**: el programa se cierra (antes pregunta si guardar el show), se instala la versión nueva y se vuelve a abrir.
- **«Al cerrar»** / **«Al cerrar no»**: instalarla cuando cierres el programa.
- **«Ver en GitHub»**: la página de la versión.

Cuando hay una versión nueva, aparece también un aviso encima de las páginas con los mismos botones. **«Más tarde»** quita el aviso para esa versión; sigue disponible aquí.

## Ayuda

- **Manual**: **«Abrir el manual»** abre este manual en su índice. F12 o el botón **«?»** de la barra superior lo abren en la página en la que estás. Sale en el idioma del programa (español, inglés, portugués, francés, italiano o alemán); las capturas son las de la versión en español.
- **Guía de primeros pasos**: **«Empezar la guía»** vuelve a abrir la guía (consulta [Primeros pasos](primeros-pasos.md#la-guía)).
- **Shows de ejemplo**: están en la flecha **▾** junto a «Abrir» de la barra superior, en «Ejemplos» (consulta [el índice](index.md#la-guía-y-los-shows-de-ejemplo)).
- **Contar un fallo**: **«Contar un fallo…»** prepara un texto en inglés para una incidencia nueva de GitHub sobre una sesión (la versión, Windows, cómo se cerró, las interfaces y el final de su registro), sin rutas, sin tu nombre de usuario ni el del equipo; lo lees entero, lo copias con «Copiar» y «Abrir GitHub» abre una incidencia nueva vacía. El programa no envía nada.
- **Registros de las sesiones**: **«Abrir la carpeta»** abre `%LOCALAPPDATA%\DMXTotalControl\DMX Total Control\logs`: un archivo por sesión con lo que hizo el programa (en inglés, para quien arregle un fallo), las 20 últimas sesiones y 60 días como mucho. Se quedan en el ordenador.

## Acerca de

La versión del programa, su licencia (software libre, Apache 2.0) y los créditos.
