# Controllo remoto

Il **controllo remoto** mostra le pagine dello [SHOW](show.md) nel browser di un telefono o di un tablet collegati alla stessa rete wifi del computer. Non serve installare niente: funziona in entrambe le direzioni, quindi ciò che tocchi sul telefono cambia sul computer e ciò che cambia sul computer si vede sul telefono.

## Attivarlo

1. Sul computer, apri **Opzioni** (F9) › **Controllo remoto**.
2. Attiva **«Controllo remoto attivo»**.
3. Se vuoi, scrivi un **PIN**. Senza PIN, chiunque si trovi sulla rete può usarlo.
4. Sotto compaiono gli **indirizzi** del computer (per esempio `http://192.168.1.20:8800/`), uno per ogni rete a cui è collegato, con il nome della rete davanti. Il wifi viene per primo. Il tasto per copiare mette l'indirizzo negli appunti. Se il computer ha un **nome sulla rete**, il primo è quello del nome, per esempio `http://dmxtotalcontrol.local:8800/` (più sotto).

## Collegare il telefono o il tablet

1. Collega il telefono alla **stessa rete wifi** del computer.
2. Apri il browser e scrivi uno degli indirizzi, oppure inquadra il codice QR (più sotto).
3. Se c'è un PIN, scrivilo e premi **OK**. Viene chiesto una sola volta su ogni dispositivo.

In Opzioni si vede quanti dispositivi sono collegati.

> **Consiglio:** aggiungi la pagina alla schermata Home del telefono: si apre come un'applicazione, con l'icona del programma.

> **Consiglio:** se il telefono non si collega, controlla che entrambi siano sulla stessa rete e che il firewall di Windows permetta a DMX Total Control di usare la rete. Se un altro programma usa la porta, cambiala in Opzioni (l'avviso compare in rosso).

> **Consiglio:** la prima volta che attivi il controllo remoto, Windows chiede se DMX Total Control può usare la rete. Consentilo sulle reti **private**. Se Windows considera il wifi una rete **pubblica**, il telefono non raggiunge il computer: impostala come privata nelle impostazioni di rete di Windows.

> **Consiglio:** se il wifi del locale non lascia che i dispositivi si vedano tra loro, attiva sul computer l'**hotspot mobile** di Windows e collega il telefono a quello. Il remoto è sempre in `http://192.168.137.1:8800/`.

## Inquadrare il codice QR

Con il controllo remoto attivo, sotto gli indirizzi compare un **codice QR**. Con questo il remoto si apre senza scrivere niente:

1. Collega il telefono o il tablet alla **stessa rete wifi** del computer.
2. Inquadra il codice con la fotocamera.
3. Tocca il link che compare.

- Il codice contiene l'indirizzo con il bordo colorato: all'inizio, il primo indirizzo numerico, che funziona su tutti i telefoni. Per usarne un altro, fai clic sulla sua riga o sul suo tasto del codice QR.
- Se c'è un PIN, il codice contiene anche quello: il telefono entra senza chiederlo. Il PIN non resta nella barra degli indirizzi del browser.
- Per questo, con un PIN, chiunque fotografi il codice può entrare.
- **«Più grande»** mostra il codice in grande, per inquadrarlo da un paio di metri.
- Nel tema **Notte** il codice è più tenue, per non abbagliare.

## Profili: un PIN per ogni persona

In Opzioni › Controllo remoto, **«Aggiungi un profilo»** crea un altro PIN che apre solo una parte del remoto: il direttore di scena vede il timer e ciò che suona, chi si occupa degli effetti ha la sua pagina e il suo tasto per armarli, e il PIN qui sopra continua ad aprire tutto.

- **Pagine:** scegli quali pagine dello SHOW riceve, oppure **«Tutte le pagine»**. **«Playback»** è la pagina dei playback del remoto.
- **«Toccare»:** disattivato, il telefono vede le sue pagine ma non può cambiare niente.
- **«Blackout, arresto dello show e «Recupera»»** e **«Armare gli effetti speciali»:** i tasti della barra del remoto. Senza di essi non compaiono, e nemmeno il computer li accetta da quel telefono.
- **«Puntare le luci»:** aggiunge la pagina [«Puntamento»](remoto.md#puntare-dal-palco). Serve anche «Toccare».
- I profili si salvano su questo computer, non nello show. Le pagine vanno per **nome**, quindi un profilo serve per tutti gli show che hanno una pagina con lo stesso nome. Se rinomini una pagina, il profilo non la vede più.
- Con il PIN qui sopra vuoto e un profilo con PIN, il remoto chiede un PIN ed entrano solo i profili.
- Un profilo senza PIN, o con uno che un altro usa già, non fa entrare nessuno: lo dice sotto.
- Se cambi un profilo, i telefoni che lo usano cambiano subito. Se cambi il suo PIN, escono.
- Sotto gli indirizzi puoi scegliere per chi è il **codice QR**: contiene il PIN di quel profilo.

> **Importante:** un tasto dello SHOW fa sul telefono la stessa cosa che sul computer. Se una pagina del profilo ha un tasto Blackout o uno per armare, quel tasto funziona anche se il profilo non ha il permesso.

## Trovarlo per nome

Il router può dare al computer un altro indirizzo da un giorno all'altro. Il nome non cambia: con il controllo remoto attivo, il telefono apre `http://dmxtotalcontrol.local:8800/` anche se l'indirizzo è un altro. Così l'icona nella schermata Home continua a funzionare.

Se apri il remoto con il codice QR o con un indirizzo numerico, il telefono controlla in background se raggiunge il computer per nome. Se ci riesce, passa da solo a `http://dmxtotalcontrol.local:8800/`, sulla stessa pagina e senza chiedere il PIN. Aggiungi l'icona alla schermata Home dopo questo cambio: la barra degli indirizzi mostra già il nome.

- In Opzioni, l'indirizzo **«Per nome»** è il primo dell'elenco.
- Il nome si cambia in **Nome sulla rete**. Accetta lettere, numeri e trattini; le maiuscole diventano minuscole e gli spazi trattini. Se è vuoto, non c'è nessun nome.
- Funziona su iPhone e iPad, e sui telefoni con Android 12 o successivo. Su quelli più vecchi usa un indirizzo numerico o il codice QR.
- Non funziona se il telefono ha una VPN attiva o usa i dati mobili.
- Se il telefono non raggiunge il computer per nome, resta sull'indirizzo numerico senza avvisare.
- Se poi il nome smette di rispondere, il telefono torna all'indirizzo numerico, purché quell'indirizzo risponda.
- Se un altro computer della rete usa già il nome (per esempio un altro DMX Total Control), questo prende il successivo, `dmxtotalcontrol-2`, e Opzioni lo indica sotto il nome.
- Se la porta di rete 5353 non è disponibile, o se altri computer usano già il nome e da `-2` a `-9`, compare un avviso in rosso. Gli indirizzi numerici continuano a funzionare.

## Cosa si vede

In alto c'è la barra del controllo remoto:

- Il **nome dello show** e le **schede** delle pagine dello SHOW. Il telefono ricorda l'ultima pagina che hai aperto. Su un telefono stretto il nome si accorcia, e si nasconde solo se le schede non avrebbero spazio (in uno show con effetti speciali, il cui tasto per armare è nella barra).
- Lo **stato del computer** (un triangolo con un numero): solo quando la [spia di salute](directo.md#spia-di-salute) vede qualcosa, in arancione (avvisi) o in rosso (errori), con quanti problemi ci sono; lampeggia tre volte con un errore nuovo. Un tocco mostra l'elenco «Stato del computer», con l'ora e un testo breve di ogni problema (senza numeri né indirizzi; i primi cinque, e quanti altri ce ne sono), e «Correggilo sul computer.»; un tocco fuori lo chiude. Finché tutto va bene non si vede.
- Un **punto** che indica se c'è connessione con il computer.
- **BO**: blackout.
- **Arma** (con una fiamma): solo se lo show ha effetti speciali protetti; in rosso, «ARMATI», con gli effetti armati. Su un telefono in verticale (480 px di larghezza o meno) mostra solo la fiamma.
- La **mano**: l'[arresto dello show](directo.md#arresto-dello-show). Tienila premuta un secondo (si riempie una striscia); in rosso finché è attivo.
- Il tasto **schermo intero**.

Sotto, la pagina con le sue sezioni, come sul computer:

- **Tasti**: si premono con il dito, anche quelli flash (finché il dito è sopra). Si illuminano quando sono attivi.
- **Fader**: si trascinano; quelli che hanno il tasto **Flash** ce l'hanno sotto.
- **Manopole e ruote**: si muovono trascinando il dito su e giù. I fader e le manopole seguono lo stesso [intervallo](show.md#fader) del computer e mostrano il valore reale.
- **Gruppi**: le loro scene come tasti e il loro master.
- **Playback**: le strisce con il loro nome, la cue in riproduzione e la successiva, **GO**, **Indietro**, il loro fader e **Flash**. Un fader A/B mostra «A/B» e a che punto è la sua dissolvenza, con il bordo tratteggiato. Le sezioni che seguono la pagina attuale hanno ◀ ▶ per cambiarla.
- **Ruota dei colori** e **griglia XY**, con i loro tasti **Rilascia** e **Centro**.
- **Palette**: i gruppi in alto e le palette per classe. Un tocco mette o toglie la palette sul gruppo scelto, e **Togli tutte** le toglie tutte. Il gruppo scelto è lo stesso sul computer e sui telefoni.
- **Orologio**, **Ritmo** (**GO**, **Stop** e **BeatGO**; i tasti di scene a passi, di cuelist o di FX in «BPM dello show» contengono la loro barra del ritmo), **note**, **in riproduzione ora** e **immagine**.
- **Timer**: è lo stesso del computer, con **Avvia** / **Pausa** e **Azzera**. Se lo avvii sul telefono, conta anche sul computer. Se lo metti in pausa sul computer, si ferma su tutti i telefoni. Nel conto alla rovescia diventa arancione nell'ultimo minuto e rosso quando arriva a zero.
- **Livelli DMX**: i 512 canali dell'universo scelto, come sul computer: più alto è il valore, più la casella è luminosa. Il telefono li riceve circa 8 volte al secondo, solo mentre quella pagina è sullo schermo.
- **Mixer dal vivo**: le stesse strisce del [mixer](directo.md#mixer) del computer, una accanto all'altra: «Tutte le fixture» e una per ogni gruppo di fixture. Se non ci stanno, si scorrono di lato con il dito. Ogni striscia ha il dimmer, **Full**, **Blackout**, **Tonalità**, **Saturazione**, **Ripristina colore**, **Strobo** con la sua velocità, **Flash**, **Flash escl.** e **Full escl.**
  - **Flash** e **Flash escl.** funzionano finché il dito è sopra. Si rilasciano se il telefono perde la connessione, si blocca o cambi app.
  - Quando si rilasciano si spengono, anche se erano bloccati accesi sul computer (Ctrl+clic).
  - Il bordo della striscia diventa arancione con un flash o un full, e rosso con il blackout.
  - Ciò che cambi sul telefono cambia sul computer, e viceversa.

Se un playback ha qualcosa assegnato, il controllo remoto aggiunge una pagina **«Playback»** con le strisce della pagina di playback attuale.

Il controllo remoto usa lo stesso [tema](opciones.md#generale) del programma ed è nella lingua del telefono se è spagnolo, portoghese, francese, italiano o tedesco (altrimenti, in inglese).

## Puntare dal palco

Una pagina del telefono per muovere le luci mentre sei sul palco. Attivala in **Opzioni › Controllo remoto › «Pagina per puntare le luci»**, o nel profilo di chi punta. Il remoto la aggiunge alla fine, con il nome **«Puntamento»**:

1. Scrivi il **numero** di una fixture e premi **OK**, o tocca un **gruppo**.
2. Con **◀** e **▶** passi alla precedente e alla successiva: una alla volta dentro il gruppo o, con una sola fixture, per numero. **«Tutte»** torna al gruppo intero.
3. **«Evidenzia»** la mette in bianco e al massimo, per trovarla.
4. Trascina il punto della **griglia** per muoverla. Con **«Fine»**, il dito la muove da dove si trova e dieci volte più piano. **«Centro»** la porta al centro.
5. Nelle barre ci sono lo zoom, il fuoco, l’iris, il gobo e il resto di ciò che dà forma al fascio, se la fixture ce l’ha. **−** e **+** vanno passo a passo; su una ruota, di gobo in gobo.
6. Tocca una **palette di posizione** per portarci le luci. Correggi la posizione e tieni premuto per un secondo **«Tieni premuto per aggiornare»**: la palette conserva quella nuova.

- È la **stessa selezione** e lo stesso programmatore di Programma: ciò che fai sul telefono si vede sul computer, e viceversa. Due persone che puntano insieme muovono le stesse luci.
- Ciò che muovi resta nel programmatore finché non premi **«Rilascia»** o lo registri sul computer. «Rilascia» lascia tutto ciò che il programmatore ha di quelle fixture, anche il colore o il dimmer impostati sul computer.
- Aggiornare una palette cambia tutte le scene che la usano, e non si può annullare.
- Funziona anche se Programma è bloccato con password sul computer: il permesso è questa opzione o il profilo.
- Se Programma è in Cieco, le luci non si muovono, e la pagina lo dice.
- Gli effetti speciali protetti non si possono muovere da qui.

## Sicurezza sul telefono

- **Arma**: un tocco chiede il contrario di ciò che mostra il telefono, quindi un messaggio che arriva tardi o due volte non arma mai ciò che è appena stato disarmato. Armati, una barra rossa **«EFFETTI ARMATI»** dice cosa si attiva e ha **«Disarma»** (vedi [Effetti speciali protetti](directo.md#effetti-speciali-protetti)).
- **Arresto dello show**: la mano della barra, o un tasto «Arresto dello show» dello SHOW, tenuti premuti un secondo. Attivo, una barra rossa **«ARRESTO DELLO SHOW»** con **«Tieni premuto per togliere»**. Un telefono che si disconnette mentre lo tiene premuto lo rilascia senza cambiare nulla, e due telefoni insieme contano come una sola pressione (vedi [Arresto dello show](directo.md#arresto-dello-show)).
- **Recupera ciò che suonava**: dopo Ferma tutto, una barra blu con **«Recupera»** e una striscia di 10 s (un tocco nel suo primo mezzo secondo non conta). Dopo una chiusura inattesa, la stessa barra dice «Prima della chiusura: tornare a ciò che suonava»: tieni premuto 1 s **«Tieni premuto per tornare»** (vedi [Dopo una chiusura inattesa](directo.md#dopo-una-chiusura-inattesa)).
- Queste barre stanno sotto la barra del controllo remoto, e la pagina si accorcia. I tasti dello SHOW «Arma effetti», «Arresto dello show», «Recupera» e «Dissolvenza al nero» funzionano dal telefono e si accendono anche lì.

> **Non provato con apparecchi reali:** il controllo remoto non è stato provato su un telefono reale con un Wi-Fi che cade; solo il lato del computer e la pagina in un browser.

## Se la connessione cade

Se il telefono perde la connessione, compare «Nessuna connessione con DMX Total Control. Nuovo tentativo…» e si ricollega da solo. Ciò che il dito teneva premuto (un flash, un tasto) viene rilasciato sul computer, perché niente resti acceso. Anche un arresto dello show che si stava tenendo premuto viene rilasciato, senza cambiare nulla.
