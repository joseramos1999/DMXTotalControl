# Monitor

**Monitor** riunisce in una pagina ciò che esce in DMX, ciò che suona e ciò che entra dai controller, per averlo sott'occhio durante lo show. Serve solo a guardare: niente in questa pagina cambia lo show o ciò che esce.

## Come aprirlo

Monitor non ha un tasto F. Siccome è arrivato con un aggiornamento, la sua scheda è fuori dalla [barra delle schede](index.md#la-barra-delle-schede), segnata «Nuova» nel menu e in **Personalizza la barra**:

- **Schede nascoste › Monitor** lo apre senza mettere la sua scheda nella barra.
- **Aggiungi scheda › Monitor**, o il suo interruttore **Nella barra** in Personalizza la barra, mette la sua scheda nella barra, prima di Opzioni.
- **Ctrl+1** … **Ctrl+9** lo aprono se la sua scheda è tra le prime nove della barra. Messa nella barra di sempre è la decima: spostala su se vuoi uno di quei tasti.
- Una mappatura [«Vai a una scheda»](mapeos.md#vai-a-una-scheda) (da un tasto, un pad o OSC) lo apre anche fuori dalla barra, e in [Opzioni](opciones.md#generale) può essere la **Pagina all'avvio**.

Non si blocca mai, perché non cambia niente: si apre anche con il Setup bloccato. Con lo SHOW bloccato (vedi [Schermo intero e blocco](show.md#schermo-intero-e-blocco)) non si vede: resta solo lo SHOW.

Legge solo mentre lo vedi: su un'altra pagina, con lo SHOW bloccato o con la finestra ridotta a icona non legge niente e non costa niente al computer.

## Uscita DMX

I 512 canali di un universo così come escono dal programma, come in [«Livelli DMX»](salidas.md#livelli-dmx) di Uscite: scegli l'**Universo** nel menu a tendina e, se vuoi, **«Mostra in %»**. Si legge solo l'universo che vedi, quindi con molti universi costa come con uno. Monitor sceglie il suo universo indipendentemente da Uscite, e la scelta non si salva.

**«Nomi delle fixture»** è già acceso: il nome di ogni fixture va in una fascia sopra i suoi canali, una volta per ogni riga (se una fixture continua nella riga seguente, ha il nome su tutte e due), con una linea dove comincia. Passa il mouse su un canale per vedere la sua fixture e cosa dice il suo segno.

I segni sono quelli dei Livelli DMX: un **lucchetto** su un canale [parcheggiato](patch.md#parcheggiare-i-canali), uno **scudo** su un [effetto speciale protetto](directo.md#effetti-speciali-protetti) e una **mano rossa** su ciò che mette l'[arresto dello show](directo.md#arresto-dello-show). Finché ce n'è uno, sotto i canali si vede la legenda: «Parcheggiato», «Effetto speciale protetto» e «Arresto dello show».

## Ciò che suona

Una riga per ogni scena che suona da sola: le stesse che ferma **«Ferma tutto»** (vedi [Pausa, rilascio e arresto](directo.md#pausa-rilascio-e-arresto)), e anche quelle che trattiene un fader dello SHOW. Quelle che suonano dentro un'altra (i passi di una scena a passi, le tracce di una super scena) non compaiono: compare quella che le contiene. Nemmeno il programmatore compare. L'elenco si aggiorna quattro volte al secondo.

Ogni riga ha il colore e l'icona del suo tipo, il suo nome e, sotto, il suo tipo (seguito da «In pausa», se è in pausa) e da dove viene: «Gruppo …» (il gruppo dove suona), «Playback», «Fader dello SHOW» (un fader dello SHOW alzato la trattiene) o «Flash» (mentre un flash è tenuto premuto); e in una cuelist, la cue in scena e il suo nome («Cue 2 · Ritornello»). A destra, il suo livello: quello del suo playback o del suo fader, il master del suo gruppo e il dimmer della scena, prima del grand master.

Le righe non hanno tasti: per fermare qualcosa, usa «Ferma tutto», il suo gruppo o il suo playback. Senza niente in riproduzione, l'elenco dice «Niente in riproduzione».

## Ingressi

È lo stesso monitor della scheda [«Monitor» di Mappature](mapeos.md#monitor): l'ora, **IN** o **OUT**, il dispositivo (o «Tastiera»), il messaggio e il suo valore, i più recenti in alto. **«Pulisci»** svuota l'elenco qui e in Mappature. Qui si vede anche con il Setup bloccato. Con molti messaggi di seguito, l'elenco si aggiorna dieci volte al secondo; in una finestra stretta, l'ora è senza millisecondi.

> **Non provato con apparecchi reali:** quanta CPU usa Monitor sullo schermo con l'uscita DMX USB in funzione e con molti universi Art-Net o sACN, e gli ingressi con molti messaggi di seguito da un controller o da una console DMX.
