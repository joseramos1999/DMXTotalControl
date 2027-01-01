# Programma

![La pagina Programma](../img/programar.png)

**Programma** (F3) è il programmatore: selezioni le fixture, dai loro dimmer, colore, posizione, gobo o qualsiasi altro canale, aggiungi FX e palette, e registri il tutto come scena, cuelist o cue.

Ciò che metti nel programmatore **esce subito e prevale su tutto** (scene, gruppi e playback) finché non lo svuoti. Il sottotitolo della pagina te lo ricorda: «N canali nel programmatore — prevalgono sui playback finché non li togli».

La pagina ha, dall'alto in basso: l'intestazione con i suoi tasti, la [riga di comando](programar.md#riga-di-comando), il pannello delle **fixture** a sinistra e, a destra, il pannello **Rapido** e il pannello **Funzioni / Fader / Palette / FX**.

## L'intestazione

- **«Beam on»**: dimmer al massimo e shutter aperto sulla selezione.
- **«Beam off»**: dimmer a zero sulla selezione.
- **«Centra»**: pan e tilt al centro.
- **«Cieco»**: vedi [Cieco](programar.md#cieco).
- **«Tempo»**: quanto impiegano ad arrivare le palette, i campioni di colore, i pulsanti di percentuale, **«Beam on»**, **«Centra»**, **«Follow»** e quelli per azzerare, invece di saltare. Vale per il dimmer, il colore, pan e tilt, lo zoom, l'iris e il fuoco; i gobo, le ruote e lo shutter cambiano all'inizio (alla fine, quando azzeri), e quello che muovi a mano va sempre subito. Resta impostato finché non lo cambi (a 0, subito) e parte da 0 quando si apre uno show.
- **«Azzera tutto»**: rilascia tutte le modifiche dal vivo (valori e FX). Le scene tornano visibili.
- **«Azzera selezione»**: rilascia solo quelle delle fixture selezionate.
- **«Parcheggia»**: parcheggia in uscita i valori del programmatore delle fixture selezionate (vedi [Parcheggiare](programar.md#parcheggiare)).
- **«Snapshot»**, **«Aggiorna…»** e **«Registra…»**: vedi [Registrare](programar.md#registrare).

In una finestra stretta alcuni tasti mostrano solo la loro icona; passando il mouse se ne vede il nome.

## Selezionare le fixture

Il pannello **«Fixture (N sel.)»** mostra un riquadro per ogni fixture con il suo nome, il suo numero (per la riga di comando), il suo indirizzo (universo.indirizzo) e l'icona di ciò che è, nel colore del suo tipo, come nella pianta (passa il mouse sopra per leggerne il tipo). Un riquadro selezionato mostra in alto a sinistra il suo numero d'ordine.

- **Clic** su un riquadro: seleziona solo quella.
- **Ctrl+clic**: la aggiunge o la toglie dalla selezione; **Alt+clic**: la toglie. **Maiusc+clic**: seleziona tutti i riquadri dall'ultimo che hai cliccato fino a quello (in quel senso, che è l'ordine della selezione); **Ctrl+Maiusc+clic** li aggiunge.
- **«+ Aggiungi»** e **«− Rimuovi»**, all'inizio della fila di pulsanti (per gli schermi touch; con i riquadri in vista, solo **+** e **−**): con «Aggiungi» attivo, un clic aggiunge la fixture o la toglie, come Ctrl+clic, e ciò che disegni sulla pianta viene aggiunto; con «Rimuovi», ciò che clicchi o disegni esce dalla selezione, come con Alt. Su un gruppo o una selezione di un gruppo, «Aggiungi» fa come Ctrl+clic e «Rimuovi» toglie le sue fixture dalla selezione (l'isolamento resta). La pianta lo ricorda con un avviso («Modalità aggiunta» o «Modalità rimozione») accanto ai suoi tasti dello zoom. Un altro clic sul pulsante, o sull'avviso, lo spegne; non si salva con lo show.
- **«Tutte»** e **«Nessuno»**, nell'intestazione del pannello.
- **«Inverti»**: seleziona quelle che non lo erano.
- **½**, **⅓**, **¼**: ne lascia una ogni due, tre o quattro.
- **◀ ▶**: sposta la selezione verso sinistra o destra.
- **«Selezione ▾»**: **«Ordine»** cambia l'ordine delle fixture selezionate, senza cambiare quali sono: «Inverti l'ordine», «Da sinistra a destra», «Da destra a sinistra», «Da dietro a davanti», «Da davanti a dietro», «Dagli estremi al centro», «Dal centro agli estremi» e «Per numero». **«Schemi»** ne lascia una parte: una ogni due, tre o quattro, «Dispari (1ª, 3ª…)», «Pari (2ª, 4ª…)», «Prima metà» o «Seconda metà». Senza niente di selezionato, gli schemi prendono tutte le fixture nell'ordine in cui si legge la pianta (con un gruppo isolato, quelle di quel gruppo). **«Selezione precedente»** e **«Selezione successiva»** ripercorrono le ultime 20 della sessione. **«Per tipo»** sceglie tutte le fixture di una classe o di un modello (con «Aggiungi» o «Rimuovi» attivo, le aggiunge o le rimuove). **«Salva come gruppo…»** ne fa un nuovo gruppo del Patch, nel loro ordine. Mentre avanzi con PREV / NEXT, un anello segna sulla pianta quelle che stai percorrendo.

**L'ordine conta**: l'ordine in cui selezioni le fixture è l'ordine seguito dai ventagli, dagli FX e dai Colour FX. Nella pianta 2D e nei riquadri ogni fixture selezionata mostra il suo numero d'ordine.

**La pianta a pagina intera**: la pagina **Pianta** è Programma con solo le sue fixture sulla pianta 2D, larga quanto la finestra: la stessa selezione, gli stessi gruppi, la stessa riga di comando e la stessa password. Per dare valori, torna a Programma (F3): ciò che è selezionato resta selezionato. È arrivata con un aggiornamento, quindi è nascosta nel menu della [barra delle schede](index.md#la-barra-delle-schede); da lì la apri o la aggiungi alla barra. Il clic destro sulla sua scheda la apre anche in un'altra finestra, dove serve solo per guardare.

> **Consiglio:** puoi anche selezionare scrivendo: `1 THRU 8` e Invio. Vedi [la riga di comando](programar.md#riga-di-comando).

### Gruppi di fixture e selezioni

Sopra i riquadri compaiono i [gruppi di fixture](patch.md#gruppi-di-fixture) del Patch come etichette rotonde:

- **Clic** su un gruppo: seleziona le sue fixture (con la pianta in vista, inoltre lo isola: vedi [Isolare un gruppo nella pianta](programar.md#isolare-un-gruppo-nella-pianta)). **Ctrl+clic** o **Maiusc+clic**: le aggiunge.
- L'etichetta si illumina quando tutte le sue fixture sono selezionate. Passando il mouse si vede il suo numero per la riga di comando («GROUP 2 nella riga di comando»).
- Le **selezioni** di un gruppo (parti ordinate, con la loro icona) selezionano le sue fixture nel loro ordine.
- Con molti gruppi si vedono tre righe di etichette, che scorrono con la rotella: **«Tutti i gruppi (N)»** le apre (fino a metà del pannello) e **«Meno»** le richiude. Così i riquadri delle fixture restano in vista.

### Pianta 2D

Il tasto con la griglia nell'intestazione del pannello («Pianta 2D») sostituisce i riquadri con la pianta del palco:

- **Clic** su una fixture la seleziona; **Ctrl+clic** o **Maiusc+clic** la aggiunge o la toglie; **Alt+clic** la toglie. Un clic che non prende nessuna fixture prende la più vicina se è a meno di un dito (22 pixel) dal suo centro; più lontano, nel vuoto, annulla la selezione (con Ctrl, Maiusc, Alt, «Aggiungi» o «Rimuovi», non cambia nulla).
- **Trascina** sul palco vuoto per selezionare con lo strumento scelto sopra la pianta. **«Rettangolo»** numera le fixture nel verso in cui lo disegni: verso destra, da sinistra a destra, e verso sinistra, da destra; verso il basso, prima la fila in fondo, e verso l'alto, prima quella davanti; trascinato chiaramente in verticale, per colonne. **«Lazo»** gira attorno alle fixture e le numera come si legge la pianta (prima la fila in fondo, ognuna da sinistra a destra). **«Tratto»** passa sopra di esse (può iniziare su una fixture) e le numera nell'ordine in cui le tocchi. Mentre disegni, quelle che entreranno sono segnate; la selezione cambia una sola volta, quando rilasci. Con **Ctrl** o **Maiusc** si aggiungono alla selezione e con **Alt** si tolgono.
- Un **clic destro** su una fixture (o tenerci il dito sopra o molto vicino) apre il suo menu: il suo numero, il suo nome, il suo indirizzo e il suo modello, e **«Solo questa»**, **«Togli dalla selezione»**, **«Quelle del suo tipo»** (tutte quelle del suo modello, numerate come si legge la pianta), **«Il suo gruppo»** e **«Isola il suo gruppo»** (con ogni gruppo che la contiene; «Il suo gruppo» lo seleziona tutto, nel suo ordine, e con gruppi isolati solo le sue fixture dentro).
- **«Etichette»**, sopra la pianta, sceglie cosa c'è scritto sotto ogni fixture: «Nome», «Numero», «Indirizzo», «Numero e nome», «Numero e indirizzo» o «Senza etichette». Viene ricordato; la pianta del Patch ha il suo. Quelle delle fixture molto vicine si nascondono: aumenta lo zoom per leggerle.
- La **rotella** fa lo zoom; trascinare con il **tasto destro** o centrale sposta la vista, e un doppio clic con quei tasti la ricentra. **«Inquadra»**, accanto ai tasti dello zoom nell'angolo, avvicina la vista alla selezione (senza selezione, al gruppo isolato o, se non ce n'è, a tutto il palco); premuto di nuovo, torna a tutto il palco. Su uno schermo touch, **due dita** ingrandiscono, riducono e spostano la vista. Trascina il **bordo tra la pianta e i controlli** per allargarla o stringerla (doppio clic: la larghezza di sempre). Questo computer ricorda la larghezza e se vedi i riquadri o la pianta.

In Programma la pianta è sempre **dal vivo**: ogni fixture mostra il suo colore, il suo dimmer, il suo strobo (lampeggia) e il suo gobo, e ogni pixel delle barre e delle matrici. Le fixture si posizionano nella [pianta 2D del Patch](patch.md#pianta-2d). Gli effetti speciali protetti hanno il loro scudo e le fixture parcheggiate il loro lucchetto, come nel Patch. **«Vista frontale»**, in basso a sinistra, la mostra come la vede il pubblico, con le altezze: serve per selezionare le file di un truss che sta sopra un altro.

### Isolare un gruppo nella pianta

Con la pianta in vista, un clic su un gruppo lo **isola** e lo **seleziona tutto, nel suo ordine**: le altre fixture restano sbiadite e bloccate nella pianta (né un clic, né il rettangolo, il lazo o il tratto, né la legenda le selezionano, e il disegno può iniziare sopra una di esse), e accanto alla legenda un'etichetta dice quale gruppo vedi e quante fixture ha. L'etichetta del gruppo isolato ha un bordo spesso e un anello. Selezionare non cambia l'uscita (solo con «Evidenzia» attivo, come sempre).

- **Ctrl+clic** o **Maiusc+clic** su un altro gruppo isola anche quello e aggiunge le sue fixture alla selezione: si vedono entrambi («Solo «Spots» e «Washes» · 8 fixture»). Su un gruppo isolato, seleziona tutto il gruppo.
- Dentro l'isolamento, **«Tutte»**, **«Inverti»**, **½ ⅓ ¼**, **◀ ▶** e PREV / NEXT senza niente di selezionato toccano solo le sue fixture. Senza gruppi isolati, tutto funziona come sempre. Con gruppi isolati, una **selezione** di un gruppo con fixture di fuori isola il suo gruppo e seleziona solo quelle fixture; **Ctrl+clic** su di essa aggiunge solo quelle dentro (se non ce n'è nessuna, un avviso lo dice). Una selezione con fixture di altri gruppi termina l'isolamento.
- Se selezioni una fixture da fuori (con la riga di comando, anche con `ALL`, una palette, una cue o un FX), l'isolamento termina da solo: non nasconde mai una fixture selezionata.
- Per terminare: un altro clic su un gruppo isolato, la **×** dell'etichetta o **Esc**: con gruppi isolati, il primo Esc li toglie e il secondo è «Ferma tutto» (il pulsante «Ferma tutto» in alto funziona sempre e, durante la dissolvenza di «Ferma tutto con dissolvenza», Esc ferma tutto subito). Termina anche tornando ai riquadri, aprendo un altro show o togliendo dal gruppo una fixture selezionata; un gruppo eliminato o svuotato esce dall'isolamento. La selezione resta com'era. Non si salva con lo show.
- Nei riquadri, un gruppo seleziona le sue fixture come sempre, senza isolare.

## Il pannello Rapido

### Dimmer

Il fader **Dimmer** e i tasti **100%**, **75%**, **50%**, **25%** e **0%** danno intensità alla selezione. In una fixture con più dimmer danno intensità al suo dimmer principale e a quelli che sono luce (ogni testa, lampada, pixel o sfondo), non al flash di uno strobo, a un effetto, al fumo di una macchina con LED né a un controllo della lampada.

### Colore

Fai clic su uno dei 16 campioni, o muovi **Tonalità** e **Sat**. Il colore si miscela nei canali RGB (la parte bianca va al canale bianco se la fixture ce l'ha) o CMY di ogni fixture. Per le ruote colori, usa i loro preset in [Funzioni](programar.md#funzioni) › Colore.

> **Consiglio:** per un ventaglio di dimmer, usa la riga di comando: `@ 0 THRU 100` va dallo 0 % sulla prima al 100 % sull'ultima. Il ventaglio della posizione è in [Funzioni › Posizione](programar.md#posizione-griglia-xy-e-ventaglio).

## Funzioni

**Funzioni** mostra i canali della selezione per schede: **Dimmer**, **Colore**, **Posizione**, **Gobo**, **Fascio**, **Fuoco** e **Altro**. Le schede senza canali nella selezione sono disattivate.

Ogni canale è un riquadro con il suo nome, il suo valore in %, un cursore e i suoi **preset** come tasti (con il loro colore o l'immagine del gobo se il profilo li fornisce). Fai clic su un preset per applicarlo. Il riquadro si segna in arancione quando il canale è nel programmatore; la sua **×** lo rilascia. Con due o più fixture, il tasto **«Ventaglio»** del riquadro (le frecce) distribuisce il canale sulla selezione, nel suo ordine: scegli **«Aperto»**, **«A V»** o **«Dal primo»**, come nella [posizione](programar.md#posizione-griglia-xy-e-ventaglio), e muovi il suo cursore. Ogni fixture parte dal valore che aveva; al 100 %, tra un'estremità e l'altra c'è tutta la corsa. Il cursore del canale sposta il centro e il ventaglio resta; premere di nuovo il tasto lo toglie. Ruote, gobo e shutter non lo hanno; in un'iride con impulsi percorre solo la parte che apre e chiude.

I canali si raggruppano **per funzione**, non per nome: «Red», «R» o «Rosso» di fixture diverse sono lo stesso controllo, e lo stesso vale per dimmer, pan/tilt, CMY, ruota colori, gobo, shutter, iris, zoom, fuoco, prisma… Ogni testa di una barra conserva i suoi canali. In una fixture con più dimmer, quello che va con il dimmer delle altre fixture è il suo dimmer principale.

### Colore: selettore e preferiti

Nella scheda **Colore**, il quadrato a sinistra dà la tonalità (da un lato all'altro) e la saturazione (dall'alto in basso). Trascina la croce per posizionarla, o trascina in un altro punto del quadrato per una regolazione fine. Sotto scegli come si distribuisce: **«Un colore»** per tutta la selezione; **«Sfumatura»**, da un colore sulla prima a un altro sull'ultima (premi «Prima» o «Ultima» per scegliere quale muove la croce), o **«Arcobaleno»**, tutte le tonalità una volta, a partire da quella della croce. Segue l'ordine della selezione e conta solo le fixture che mescolano RGB o CMY, non quelle con ruota colori.

Sotto, **«Preferiti»**: il **+** salva il colore attuale; un clic su un preferito lo applica; il clic destro lo rimuove. I preferiti valgono per tutti gli show.

### Posizione: griglia XY e ventaglio

La scheda **Posizione** muove solo il **pan** e il **tilt** (con i loro canali fini, a 16 bit). La rotazione continua di pan o tilt e la sua velocità sono in **Altro**.

- Trascina la **croce** per posizionarla, o trascina in un altro punto della griglia per un movimento lento e fine.
- La barra a sinistra è il **tilt** e quella in basso il **pan**.
- Con più fixture, ognuna è un punto sulla griglia.
- **«Centra»** porta pan e tilt al centro.

A destra c'è il **Ventaglio**: apre la posizione della selezione, nel suo ordine, ogni fixture da dove si trovava.

- **«Aperto»**: da un estremo all'altro (la prima da un lato, l'ultima dall'altro, quella centrale ferma).
- **«A V»**: gli estremi si aprono e il centro resta fermo.
- **«Dal primo»**: la prima ferma e ognuna un po' di più.
- **Pan** e **Tilt**: quanto si apre ciascuno (da −100 a 100 %; doppio clic, a 0). Al 100 %, gli estremi si spostano di mezza griglia.
- **«Senza ventaglio»**: le fixture tornano dov'erano.
- Il tasto **«Ventaglio»** sotto la griglia fa sì che trascinare su di essa apra il ventaglio invece di muovere: in orizzontale, il pan; in verticale, il tilt.

Se poi muovi la croce, il centro si sposta e il ventaglio si mantiene. Se la posizione cambia per un'altra via (una palette, un'altra selezione, «Azzera tutto»), il ventaglio torna a 0 e riparte da dove si trovano.

### Fissa: alcune teste ferme e le altre in movimento

Il tasto **«Fissa»** sotto la griglia tiene ferme le teste selezionate mentre un movimento (un [FX](programar.md#fx) di pan e tilt, un Move FX…) muove le altre. Si registra con la scena:

1. Seleziona le teste che non si devono muovere. Serve loro un pan o un tilt nel programmatore: la posizione in cui restano. Se solo uno dei due ha un valore, l'altro continua a muoversi.
2. Premi **«Fissa»**. Nella pianta 2D hanno un lucchetto. Premi di nuovo per sbloccarle.
3. Registra la scena o aggiornala.

Finché quella scena è in riproduzione, nessun movimento con la sua stessa priorità o più bassa muove quelle teste; le altre seguono il movimento che avvii. Anche mentre programmi: puoi avviare un movimento per provarlo. Uno con priorità più alta le muove. Si fissano solo il pan e il tilt: gli FX di dimmer, di colore e gli altri continuano su di esse.

Si sbloccano quando rilasci la scena, con la sua dissolvenza, e quando ne avvii un'altra che dà loro una posizione. Un movimento registrato con la propria posizione conta come un'altra posizione: avviato dopo, comanda lui. Il lucchetto si salva nelle scene statiche e in quelle di FX, non nelle cue, nei passi, nelle super scene né nelle palette. **«Aggiorna…»** e **«Salva le modifiche in una scena»** aggiungono lucchetti ma non li tolgono: per toglierne uno, apri la scena con **«Modifica nel programmatore»**, sblocca la testa e premi **«Salva il programmatore in questa scena»**.

### Follow: puntare a un punto

Il tasto **«Follow»** sotto la griglia sostituisce il ventaglio con una pianta del palco. Fai clic o trascina su di essa: **tutte le teste mobili selezionate puntano a quel punto**, ognuna con il suo pan e il suo tilt, e una linea va da ciascuna al punto.

- **«Altezza del punto»**: 0 m è il pavimento; alzala per puntare, per esempio, al viso di chi canta (1,6 m).
- Ogni testa calcola il suo pan e il suo tilt in base alla sua posizione nella pianta, alla sua altezza, al fatto che sia appesa o in piedi e alla direzione in cui guarda. Tutto questo si regola in [Patch › Pianta 2D › «Altezza e orientamento»](patch.md#altezza-e-orientamento-follow).
- Trascinando, ogni testa segue il percorso breve da dove puntava, senza fare il giro lungo.
- I valori restano nel programmatore come qualsiasi pan e tilt: registrali in una scena, una cue o una palette.
- Sotto viene indicato quante puntano, quali non arrivano (restano il più vicino possibile), quali non hanno l'escursione di pan e tilt nella loro definizione (si usano 540° e 270°) e gli scanner, che non si muovono (il loro specchio non segue questa geometria).
- Le inversioni, i limiti e lo scambio di pan e tilt del [Patch](patch.md#limiti) sono già tenuti in conto.

Se muovi la croce, il ventaglio o «Centra», o cambi la selezione, il punto scompare.

> **Non provato con apparecchi reali:** ogni produttore orienta le sue teste a modo suo. Se una punta male, regola il suo orientamento o inverti il suo pan o il suo tilt in «Altezza e orientamento».

## Fader

**Fader** mostra ogni canale della selezione come un fader verticale, con il suo nome, il suo gruppo e il suo valore (0–255). Il tasto con l'elenco apre i suoi **preset** (ognuno con il suo intervallo a destra; quello che gli dà ora il programmatore, spuntato) e la **×** lo rilascia.

> **Consiglio:** dopo aver fatto clic su un fader o un cursore, le frecce ↑ ↓ lo muovono di uno in uno e PgUp / PgDn di dieci in dieci. Il doppio clic lo riporta al suo valore di riposo (di solito zero; un master, al massimo).

## Cieco

Con **«Cieco»** attivo, il programmatore modifica **senza mandare niente alle luci**: il palco continua a mostrare ciò che è in riproduzione e tu prepari il look successivo. Il sottotitolo avvisa: «Cieco: le luci non mostrano ciò che programmi». Puoi registrare come sempre. Quando lo disattivi, ciò che c'è nel programmatore esce.

Con la vista **«Pianta 2D»**, la pianta mostra allora ciò che programmi, con i suoi FX in movimento, e non ciò che esce: le fixture che non hai toccato appaiono spente. La pianta prende un bordo del colore degli avvisi e il sottotitolo dice «Cieco: la pianta mostra ciò che programmi, le luci no».

Per vedere ciò che programmi in un visualizzatore, attiva **«Con «Cieco», inviare ciò che programmi»** nelle [impostazioni di un'uscita di rete](salidas.md#più-uscite-e-impostazioni-di-rete).

## Effetti speciali protetti

Il programmatore non manda mai in uscita un [effetto speciale protetto](directo.md#effetti-speciali-protetti) (un CO2, una fiamma…), nemmeno con gli effetti armati:

- In una selezione che mescola effetti protetti e altre fixture, il programmatore non dà loro niente: né `@ FULL`, né livelli, colori, fader, «Localizza», «Beam on» o «Beam off», palette «Tutto», FX o macro. I loro fader non compaiono, quindi una scena registrata da quella selezione non li contiene mai.
- In una selezione **di soli effetti protetti**, i valori si tengono perché tu possa programmare una scena di CO2, ma non escono mai, armati o no. Il sottotitolo dice «N canali di effetti speciali: si registrano, non escono», e i loro fader e riquadri hanno uno scudo rosso «non esce». La scena che registri li attiva dallo SHOW, da un pad o dal telefono con gli effetti armati.
- Quando carichi una scena, un passo o una cue con un CO2, i suoi valori restano, e salvarla di nuovo non li perde. I suoi FX su effetti protetti restano nella scena, ma non suonano nel programmatore.
- «Snapshot» li lascia fuori, anche mentre si attivano; «Evidenzia» non li accende mai. Gli FX e le macro FX non suonano mai su di loro, e un avviso lo dice («1 effetto speciale protetto resta fuori dall'FX»). Follow non punta una testa a fiamma protetta selezionata insieme ad altre fixture.

## Evidenziare e localizzare

Nella barra della riga di comando:

- **«Evidenzia»**: la selezione al massimo in bianco aperto, sopra tutto, per vedere quali fixture sono. Non viene registrato. Premi di nuovo per toglierlo. Non accende mai gli effetti speciali protetti.
- **«Localizza»**: mette la selezione al massimo, in bianco aperto, centrata e con il fascio aperto, **nel programmatore** (questi valori invece vengono registrati).
- **◀ ▶** (PREV / NEXT): percorre la selezione **una alla volta**: resta selezionata una sola fixture e si vede a quale sei («2/8»). **«Tutte»** torna a tutta la selezione (ALL). Senza niente di selezionato percorre tutte le fixture (con gruppi isolati nella pianta, solo le loro).

## Palette

Una **palette** salva un valore di intensità, posizione, colore o fascio per ogni fixture, oppure **tutto** insieme. Le scene, le cue e i passi registrati con una palette la usano **per riferimento**: se aggiorni la palette, cambiano da soli (anche le modifiche dal vivo).

In **Palette** ci sono cinque colonne: **Intensità**, **Posizione**, **Colore**, **Fascio** e **Tutto**.

### Registrare una palette

1. Seleziona le fixture e dai loro il valore (per esempio, un colore).
2. Nella colonna **Colore**, premi **«+ Registra»**.

La palette si crea con un nome e un numero («Colore 1», COL 1). Da quel momento, ciò che registri con essa la segue.

### Palette «Tutto»

La colonna **Tutto** registra in una volta tutti i valori che la selezione ha nel programmatore (dimmer, colore, posizione, gobo, zoom…), tranne i canali di manutenzione (lampada, reset). Si crea come «Tutto 1», PAL 1. I valori che venivano da un’altra palette (per esempio da POS 1) passano a venire da questa: una palette non contiene altre palette.

Applicandola, mette tutto questo. Su un altro tipo di fixture, mescola il suo colore e il resto va per attributi, come le altre palette. Nella riga di comando è `PAL 1` (o PALETA 1), perché `ALL` e `TODO` selezionano già tutte le fixture.

### Palette che puntano a un punto

Una palette di **Posizione** (o di **Tutto**) che registri mentre [Follow](programar.md#follow-puntare-a-un-punto) punta le teste conserva anche **il punto**. Un bersaglio sulla palette lo indica.

- Se cambi il posto di una testa sulla pianta, la sua altezza, il suo orientamento, la sua corsa o se è invertita, o importi di nuovo la tabella con un altro montaggio, la palette ricalcola il suo pan e il suo tilt: le scene, le cue e i passi che la usano continuano a puntare bene.
- Su una testa che non vi è stata registrata, punta allo stesso punto da dove si trova.
- Un avviso dice quante delle teste registrate nella palette non arrivano al punto (restano il più vicino possibile), e il bersaglio cambia colore.
- Se correggi una testa a mano e aggiorni la palette, quella testa resta come la lasci e non segue più il punto. Per spostarlo, punta di nuovo con Follow e scegli **«Aggiorna con il programmatore»**.
- Gli scanner e gli effetti speciali protetti non si muovono da soli.

### Usare una palette

Seleziona le fixture e fai clic sulla palette: si applica alla selezione. Una palette si segna quando è applicata alla selezione (più marcata se lo è su tutta). Su una fixture che non è stata registrata nella palette, usa i valori di un'altra dello stesso tipo (distribuiti se è un ventaglio, vedi sotto) o i suoi attributi: un colore si miscela in RGB o CMY, o va alla posizione più simile della ruota colori.

Anche: `COL 2`, `POS 1`, `BEAM 3`, `INT 4` o `PAL 5` (quella di tutto) nella riga di comando.

### Ventaglio in una palette

Se registri una palette con valori diversi su ogni fixture (un ventaglio di posizione, una rampa di dimmer, un arcobaleno), la palette ricorda l'ordine in cui le hai selezionate. Quando la applichi a fixture che non sono state registrate, il ventaglio **si distribuisce tra di esse nell'ordine della selezione**: la prima prende i valori della prima registrata, l'ultima quelli dell'ultima, e quelle in mezzo ciò che sta tra di esse. Pan, tilt, dimmer, colori e zoom passano in modo graduale; ruote e gobo prendono il valore della registrata più vicina. Su un altro tipo di fixture, il colore è la miscela al suo posto e il resto viene dalla registrata più vicina.

Ogni fixture ricorda il suo posto nel ventaglio, anche se poi applichi la palette con un'altra selezione. Le scene, le cue e i passi registrati con essa seguono la palette, e applicarla di nuovo dà gli stessi valori. Per distribuirla in un altro modo, seleziona le fixture nel nuovo ordine e scegli **«Distribuisci di nuovo sulla selezione»**. Su un gruppo dello SHOW o di una mappatura, si distribuisce nell'ordine del gruppo.

Una palette registrata su una sola fixture per tipo, o con gli stessi valori su tutte, funziona come prima.

### Il menu di una palette

Clic destro su una palette:

- **«Applica alla selezione»**.
- **«Carica le sue fixture nel programmatore»**.
- **«Distribuisci di nuovo sulla selezione»**: dà alle fixture selezionate un nuovo posto nel ventaglio della palette, nell'ordine della selezione. Cambia anche ciò che le usa.
- **«Aggiorna con il programmatore»**: aggiunge o cambia i valori del programmatore nella palette. Cambiano anche le scene che la usano.
- **«Registra sopra»**: la registra di nuovo solo con ciò che c'è adesso.
- **«Rinomina…»**, **«Cambia numero…»** e **«Elimina»** (le scene mantengono i valori).

Un'icona di collegamento sulla palette indica che ci sono scene che la usano; il testo che compare passando il mouse dice quante, e su quante fixture in più è distribuita.

> **Consiglio:** le palette si possono mettere nello [SHOW](show.md) (azione «Una palette», o una pagina intera con la sezione [Palette](show.md#palette)), nel [controllo remoto](remoto.md) e in una [mappatura](mapeos.md), sulle loro fixture o su un gruppo, come modifica dal vivo. Alt+clic su una palette la porta nello SHOW.

## FX

Un **FX** muove un parametro della selezione (il dimmer, il rosso, lo zoom, pan e tilt insieme…) intorno al suo valore nel programmatore o, se non ha valore, intorno a ciò che inviano le scene sottostanti. Parte subito e si registra con la scena. Un FX senza valore base resta sopra le scene statiche della sua stessa priorità, anche se le avvii dopo, tranne sulle teste [fissate](programar.md#fissa-alcune-teste-ferme-e-le-altre-in-movimento). Su una fixture con più teste (una barra di pixel, un blinder a due lampade), se il parametro non ha un canale della fixture intera, lo fanno tutte le teste insieme, come un solo posto dell'onda.

In **FX** ci sono tre zone: i parametri e gli FX attivi a sinistra, i controlli dell'FX al centro e le macro a destra.

### Avviare un FX

1. Seleziona le fixture.
2. In **Parametro**, scegli cosa muovere. Di default viene scelto l'ultimo parametro che hai toccato. Quelli che hanno già un FX nella selezione hanno il segno «FX». **Pan / tilt** e **Pan** o **Tilt** muovono gli stessi canali: avviandone uno, quelle fixture escono dall'altro.
3. Premi **«Avvia FX»**, o fai clic su una **macro**.
4. Regola i controlli: l'FX cambia dal vivo.

Anche le fixture senza dimmer (solo RGB, RGBW…) hanno **Dimmer**, segnato «virtuale»: l'FX ne attenua il colore come farebbe un dimmer, con tutte le teste insieme. Anche le macro di intensità (chase, impulso, strobo…) funzionano su di loro. Il CMY, le ruote colori e i canali con l'opzione **Dimmer** disattivata nel Patch non cambiano. È solo per gli FX: il fader **Dimmer** del pannello Rapido e `@` continuano a non trovare un dimmer in queste fixture.

Se una fixture ha più dimmer propri (uno strobo con il suo flash e un'aura di colore, un wash con un dimmer di sfondo, una macchina del fumo con LED), **Dimmer** è il suo dimmer principale, non quello del flash, dello sfondo o del fumo: si riconosce dal nome («Master dimmer», «Dimmer», «Aura dimmer»…), anche se non è il primo canale. Gli altri di solito compaiono in **Parametro** con il nome del loro canale, ognuno con un FX proprio. Anche le palette di intensità e i Colour FX che agiscono su «Dimmer (valore)» usano quello principale.

### I controlli dell'FX

- **La figura o la forma** (il disegno a sinistra, con il suo nome): fai clic su di esso per sceglierne un'altra. Per pan/tilt ci sono **12 figure** (cerchio, otto, quadrato, triangolo, diamante, linea di pan, linea di tilt, diagonale, trifoglio, lissajous, ballyhoo e croce). Per il resto, la forma si sceglie in tre parti: **«Forma»** (sinusoide, gobba, triangolo, sega in salita, quadra, impulso, quadra inversa o sega in discesa), **«Lato»** della linea punteggiata, che è il valore base («Sopra», «Sotto» o «Da entrambi i lati»), e **«Direzione»** («Dalla prima all'ultima» fixture o «Dall'ultima alla prima»). Le combinazioni che non esistono sono disattivate, e un clic la applica subito, senza chiudere. Se le fixture selezionate non hanno tutte la stessa forma, il nome dice «vari» e nessuna risulta segnata: un clic su una qualsiasi, anche quella che si vede, la applica a tutte. Dentro restano le **22 modalità** di sempre (il numero appare sotto), quindi gli show e le macro suonano uguali. L'impulso va bene per gli inseguimenti, con passo; la sega «Da entrambi i lati» attraversa la base.
- **Ampiezza** (da 0 a 250 %). In pan/tilt, **«Ampiezza pan»** e **«Ampiezza tilt»** separate.
- **Velocità**, in BPM (doppio clic sul numero: scrivi il valore). **½** e **×2** la dimezzano o la raddoppiano. **«BPM dello show»** fa sì che segua il tempo e il battito dello show (un fader o una manopola di BPM dello SHOW, o una mappatura di BPM o Tap): gli FX in «BPM dello show», avviati in qualsiasi momento, vanno sullo stesso battito dei chase e delle scene in modalità BPM, e ogni pressione del Tap li rimette su di esso. Registrato in una scena FX, segue invece il ritmo che batti premendo il tasto della scena, se ce l'ha ([Live](directo.md#ritmo-di-una-scena-a-passi)), e il pannello lo segnala. **«Moltiplicatore»**: da ×⅛ a ×8, con ×⅙, ×⅓ e ×⅔; un valore che non è nella lista (di un Move FX convertito) appare così com'è.
- Solo pan/tilt: **«Inverti pan»**, **«Inverti tilt»**, **«Al contrario»** e **«Ruota»** (0–359°).
- Solo in un FX di dimmer con fixture senza dimmer: **«Dimmer virtuale»**, il livello da cui si attenua il loro colore (0–100 %). Con **«Auto»** è quello dei dimmer dello stesso FX o, se non ce ne sono, al massimo. Spostare il livello lo fissa; il tasto accanto torna ad «Auto». Il colore sotto (quello del programmatore, della scena o ciò che inviano le scene sottostanti) è la sua base, e un FX di colore sulla stessa fixture vi si somma.

### Timing dell'FX

Come si distribuisce l'FX tra le fixture:

- **Tasti di timing** (sopra i campi): un clic riempie i campi qui sotto. **«Insieme»**, **«Onda»**, **«Pari / dispari»**, **«A 3 a 3»**, **«Chase»**, **«Casuale»**, **«Da fuori a dentro»** (se la forma andava dall'ultima fixture alla prima, poi va dalla prima all'ultima), **«Da dentro a fuori»** (usa anche la forma dall'ultima fixture alla prima), **«Al contrario»** (inverte l'ordine; con «Da fuori a dentro», scambia dentro e fuori) e **«Taglio / Morbido»** (scambia la quadra con la sinusoide e l'impulso con la gobba, e viceversa). Si accende quello che l'FX è già. Non toccano la velocità, l'ampiezza, la fase, l'attesa né ciò che ogni fixture ha di proprio (la sua forma, il suo sfasamento e il suo ritardo), e non cambiano nulla finché non fai clic. Quelli che cambiano la forma sono disattivati se non sono selezionate tutte le fixture dell'FX, se non hanno tutte la stessa forma o se l'FX è collegato ad altri, e anche se la forma non ha quell'altra versione: una sega non ha quella dall'ultima fixture alla prima, e «Taglio / Morbido» scambia solo la sinusoide, la quadra, la gobba e l'impulso. «Al contrario» è disattivato anche con un ordine casuale o «Per numero», e se le fixture selezionate sono in FX con un altro raggruppamento o un altro ordine. Passando il mouse su un tasto disattivato, dice perché. In pan/tilt non ci sono né questi né «Al contrario» (la figura ha il suo). Sono anche nell'editor di una scena FX, in Scene.
- **«Sulla pianta»**: la forma percorre la pianta 2D secondo dove è appesa ogni fixture, non secondo l'ordine in cui le hai selezionate: **«Da un lato all'altro»**, **«Dal centro»**, **«Intorno»** (come un faro) o **«Spirale»**. Finché c'è un motivo, «Onda per X», «Passo per X», «Raggruppamento» e «Attesa» sono disattivati, e «Ordine» ha solo «Selezione» e «Invertito», che lo gira al contrario. Con «No», o con un tasto di timing che non sia «Al contrario» né «Taglio / Morbido», il motivo si toglie.
  - **«Ripetizioni»** (in «Intorno» e «Spirale», **«Bracci»**) è quante forme percorrono la pianta insieme, da 1 a 8. **«Larghezza»** è quanta parte della pianta occupa la forma; il resto aspetta alla base. Con **«Andata e ritorno»** (in «Da un lato all'altro» e «Dal centro») torna da dove è venuta. **«Direzione»** (in «Da un lato all'altro»): 0° va da sinistra a destra e 90° dal fondo verso il pubblico. Con **«Vista frontale»** il motivo segue l'altezza a cui è appesa ogni fixture e non la profondità: 90° va dall'alto in basso.
  - L'anteprima qui sotto disegna le fixture al loro posto sulla pianta. La croce è il centro del motivo: trascinala per spostarlo; un doppio clic la riporta nel mezzo. In «Da un lato all'altro» non c'è un centro.
  - La velocità è quella di una passata o di un giro intero, con qualsiasi numero di ripetizioni; con «Andata e ritorno», quella di andare e tornare. Se sposti una fixture sulla pianta, l'FX che suona la segue. Se le fixture sono in una sola fila, «Intorno» e «Spirale» la percorrono da un lato all'altro. Una barra con più teste conta come un solo punto.
- **«Onda per X»**: la forma si distribuisce tra X fixture (o insiemi), ognuna un po' più tardi.
- **«Passo per X»**: una fixture (o insieme) dopo l'altra, X alla volta.
- **«Raggruppamento»**: «No», «Ogni X», «Blocchi di X», «Dividi in X» (X parti, che differiscono al massimo di una fixture), «Da fuori a dentro» o «Per gruppo» (di fixture).
  - **«Da fuori a dentro»** unisce la prima e l'ultima fixture, poi la seconda e la penultima, e così fino al centro: l'onda o il passo vanno da fuori a dentro. X è quante fixture ha ogni insieme, metà da ogni estremità (con 2, la prima con l'ultima). Non inverte niente; per uno specchio, vedi [«Lo specchio»](programar.md#lo-specchio). Si salva come il vecchio «Specchio», quindi gli show di prima suonano uguali.
  - **«Per gruppo»** usa i gruppi del Patch che dividono le fixture dell'FX senza sovrapporsi. Un gruppo che le ha tutte non conta (per esempio, uno con tutte le beam accanto ai gruppi di ogni fila). Se si possono dividere in più modi, vince quello con più gruppi, poi quello che lascia meno fixture da sole, poi quello con i gruppi più piccoli e, infine, l'ordine dei gruppi nel Patch. Una fixture che non è in nessuno di quei gruppi forma un insieme da sola. «Per fixture» mostra il gruppo di ognuna.
- **«Ordine»**: «Selezione», «Invertito», «Casuale» (con un tasto per un altro ordine casuale), «Per numero» (per i numeri di fixture del Patch) o «Casuale distanziato»: a caso, ma con «Passo per X» non accende insieme due fixture vicine sulla pianta 2D, né una subito dopo l'altra, finché c'è spazio. Con «Onda per X» si sovrappongono e possono esserci vicine accese insieme; con «Per gruppo» è casuale solo l'ordine dei gruppi. «Raggruppamento» dice quante si accendono insieme («Blocchi di X»: X; «Dividi in X»: una ogni X). Se nessuna è sulla pianta, conta come se fossero in fila, nell'ordine della selezione.
- **«Attesa»**: tempo alla base dopo ogni passata. In «BPM dello show», la passata con la sua attesa dura il numero intero di battiti più vicino (almeno la passata senza attesa), così ogni passata comincia su un battito. Fuori dal battito dello show (velocità propria o ritmo battuto), un cambio di velocità, BPM o moltiplicatore prosegue da dove si trova nella passata; sul battito dello show, un moltiplicatore nuovo lo rimette sul battito.
- **«Fase»**.

Per uno sfasamento o un ritardo proprio di ogni fixture, vedi [«Per fixture»](programar.md#sfasamento-e-ritardo-per-fixture).

Sotto, un'anteprima animata disegna ogni fixture mentre si muove: mentre l'FX suona, dove si trova davvero, con la velocità di movimento dello SHOW e i suoi ritardi.

### FX attivi, collegare e fermare

- **«FX attivi (N)»** elenca gli FX del programmatore. Un clic seleziona le loro fixture e il loro parametro; la **×** ferma tutto l'FX, con gli FX collegati a esso, senza cambiare la selezione.
- **«Collega»**: gli FX collegati condividono la velocità e il timing, vanno sullo stesso orologio e si fermano insieme. Un FX che colleghi dopo si mette dove sono quelli già collegati. «Collega» lo unisce al gruppo di collegamento di un altro FX della selezione o, se non c'è, all'ultimo che hai collegato; una macro con più FX collegati forma un gruppo a sé, separato dai tuoi. Con più gruppi, «FX attivi» mostra il numero di ciascuno. La velocità di movimento dello SHOW va a tutto il gruppo di un FX di pan/tilt.
- **«Ferma»** toglie le fixture selezionate dall'FX (con tutte, l'FX intero) e anche dagli FX collegati a esso; un FX collegato su altre fixture continua (la **×** di «FX attivi» ferma tutto); **«Ferma tutti gli FX»** li ferma tutti.
- Un FX nuovo parte sull'orologio di ciò che già suona. Su fixture che vengono da un FX attivo dello stesso parametro (una macro su una parte di esso), continua da dove era quell'FX. Su altre fixture, se un altro FX del parametro va alla stessa velocità e con lo stesso moltiplicatore, si mette dove è quello: così «Inverti pan» su un secondo gruppo dà uno specchio in fase. Un FX con ritardi parte da 0.

«Azzera tutto» toglie anche gli FX dal programmatore. «Ferma tutto» della barra superiore non li toglie: sono modifiche dal vivo.

### FX propri di ogni fixture

Un FX resta **uno solo** anche se cambi una parte delle sue fixture. Se selezioni solo alcune delle fixture di un FX e cambi **la forma, la dimensione, la direzione («Al contrario»), le inversioni, la rotazione o la fase**, la modifica è **propria di quelle fixture**, sullo stesso orologio: restano sincronizzate con le altre. La **velocità e il timing** sono sempre di tutto l'FX.

- Il pannello avvisa: «Questo FX è anche su altre fixture…».
- Con tutte le sue fixture selezionate, la modifica è dell'FX intero.
- Se le fixture selezionate non fanno tutte lo stesso, **«Inverti pan»**, **«Inverti tilt»** e **«Al contrario»** appaiono a metà (con mezza barra colorata in basso) e un clic li attiva su tutte; la figura o la forma, l'ampiezza, la rotazione e la fase dicono «vari».
- Se selezioni fixture che non erano in nessun FX del parametro, si uniscono all'FX (al primo, se ce ne sono più), ognuna al suo posto secondo il suo numero di fixture. Se la selezione abbraccia più FX dello stesso parametro (per esempio, uno per fila), il pannello lo dice («La selezione abbraccia N FX») e una modifica va a ciascuno: ogni FX conserva la sua onda e il suo specchio. **«Unisci in un FX»** li riunisce in uno, sull'orologio del primo: ogni fixture conserva la sua forma, ma non il suo posto nell'onda del suo FX.
- In «FX attivi» si vede quante hanno qualcosa di proprio («N proprie»).
- **«Come le altre»** toglie ciò che è proprio dalle selezionate: tornano a fare lo stesso dell'FX.

### Sfasamento e ritardo per fixture

Sotto i controlli di un FX attivo, **«Per fixture»** (si apre con la sua freccia) elenca le sue fixture nell'ordine dell'FX: numero, nome, il suo posto nell'onda o nel passo (con «Raggruppamento: Per gruppo», anche il gruppo del suo insieme), e due campi che cambi a mano. Le selezionate sono evidenziate. Una modifica si sente subito, sullo stesso orologio.

- **«Sfasamento»** (0–1440°): quanto va dietro alle altre nell'onda. 360° è un ciclo intero e, in un FX con passo, un posto. Si somma all'onda e alla fase.
- **«Ritardo»** (fino a 60 s): quanto più tardi fa l'FX. Quando l'FX parte (alla partenza della sua scena o della sua cue, o di un nuovo FX nel programmatore), aspetta quel tempo alla base, così le fixture partono una dopo l'altra. Poi resta quel tempo indietro. È in secondi anche quando l'FX segue il BPM dello show; per seguire il tempo, usa lo sfasamento.
- **«Distribuisci lo sfasamento…»** e **«Distribuisci il ritardo…»** chiedono il valore dell'ultima e distribuiscono da 0 tra le selezionate, nell'ordine dell'FX.
- **«Senza sfasamento né ritardo»** li toglie dalle selezionate.
- **«Riordina per numero»** mette le fixture dell'FX nell'ordine dei loro numeri del Patch, per esempio se una è finita in fondo a una fila. I loro posti nell'onda e le loro gemelle dello specchio lo seguono.

Cambiare la fase o il timing li conserva, e «Come le altre» non li tocca. Non è lo stesso della fase propria di alcune fixture: quella fase sostituisce quella dell'FX; lo sfasamento si somma a essa. Se metti un ritardo più lungo del tempo da cui l'FX è attivo, quella fixture aspetta alla base finché non lo raggiunge. Lo sfasamento e il ritardo si registrano con la scena o la cue.

### Lo specchio

Se le fixture con il pan invertito proprio (o che vanno al contrario, o con il tilt invertito proprio) sono **tutte in una metà** dell'FX, ognuna segue l'onda della sua gemella dall'altro lato, quindi anche l'onda esce a specchio. Il pannello lo indica con «Specchio: …».

Esempio con 6 beam in cerchio con onda:

1. Seleziona tutte e 6, scegli **Pan / tilt**, premi **«Avvia FX»**, figura **Cerchio** e **«Onda per X»** su «Tutte».
2. Seleziona solo le ultime 3 e attiva **«Inverti pan»**.

Le ultime 3 si muovono a specchio delle prime 3 e seguono l'onda della 3ª, della 2ª e della 1ª: uno specchio sincronizzato, con qualsiasi figura. **«Al contrario»** dà uno specchio solo sulle figure simmetriche nel pan (cerchio, quadrato, triangolo, diamante, trifoglio e linea di pan); su un otto, una diagonale, un lissajous, una linea di tilt, un ballyhoo o una croce, ogni fixture al contrario sale quando la sua gemella scende, e il pannello non dice «Specchio». Se inverti quelle alterne (2, 4 e 6) non è uno specchio: ognuna conserva il suo posto nell'onda.

L'inversione di pan o di tilt del Patch (in [«Limiti»](patch.md#limiti)) è una correzione fisica, per teste appese al contrario o ruotate: le fa muovere come le altre, quindi non conta per lo specchio dell'FX. Lo specchio si fa nell'FX.

Un FX ha un solo specchio, tra le sue due metà. Per uno specchio dentro ogni fila, con un'onda in ogni fila, fai un FX per fila e collegali (**«Collega»**): ognuno con la sua onda e la sua metà invertita, tutti sullo stesso orologio.

### Macro FX

A destra, le **macro FX** di fabbrica per categorie: **Posizione** (cerchio, cerchio a onda, otto, ballyhoo, spazzata pan, can-can, pan a specchio, quadrato, triangolo, trifoglio, diamante, otto verticale, onda di tilt, dente di sega di tilt, cerchio a specchio, incrociati, ventaglio che respira, zigzag, tilt con luce), **Intensità** (onda di dimmer, chase, casuale, impulso, respiro, strobo, da fuori a dentro, pari / dispari, onda a taglio, onda a dente di sega, da dentro a fuori, chase dal centro, a tre a tre, strobo casuale, casuale distanziato, chase sottrattivo, onda sottrattiva), **Colore** (arcobaleno, rosso / blu, fuoco, ciano / magenta, colori a taglio, lampo bianco) e **Fascio** (zoom, iris, fuoco, onda di zoom, chase di iris). Un clic applica la macro alla selezione. «Pan a specchio» inverte il pan della seconda metà della selezione: uno specchio con qualsiasi numero di teste; «Cerchio a specchio» fa girare la seconda metà al contrario, «Incrociati» inverte il pan di una testa ogni due e «Ventaglio che respira» apre e chiude le teste dal centro. «Tilt con luce» alza la luce di ogni testa con il suo tilt: accesa a un estremo, spenta all'altro (solo sulle fixture che si muovono). Quelle di intensità da «Pari / dispari» in poi, «Colori a taglio», «Lampo bianco» e «Chase di iris» arrivano con «BPM dello show» attivo: vanno al tempo dello show, e il moltiplicatore dice quanti cicli fanno a ogni battito; quelle di movimento hanno la loro velocità. «Chase sottrattivo» e «Onda sottrattiva» abbassano la luce che ogni fixture ha già: alza prima il suo dimmer, o non si vedono (un dimmer a 0 nel programmatore, come quello che lascia un'altra macro, va al massimo). «Lampo bianco» porta al bianco una fixture dopo l'altra sopra il colore che ha. Con PAR RGB e teste CMY insieme, «Arcobaleno», «Colori a taglio» e «Lampo bianco» fanno una sola onda o un solo chase su tutta la selezione. Quelle di colore, tranne «Lampo bianco», spengono ciò che non muovono: il bianco, l'ambra e l'UV (e il giallo in ciano / magenta), così un bianco sotto non le rende pastello; «Arcobaleno», «Colori a taglio» e «Lampo bianco» muovono anche il ciano, il magenta e il giallo delle teste CMY, mai il ciano di una fixture con rosso, verde e blu. Una macro toglie gli FX di ciò che mette a un valore senza muoverlo (il blu di «Colori a taglio» quando si mette «Fuoco»), e una di posizione sostituisce tutto il movimento.

In alto, **«Cerca…»** filtra per nome, senza badare a maiuscole e accenti («cerc» trova «Cerchio», «Cerchio a onda» e «Cerchio a specchio»); **Esc** svuota la ricerca e restituisce la tastiera alla riga di comando. Sotto, i pulsanti scelgono quali macro si vedono: **«Tutte»**, **«Preferite»**, **«Posizione»**, **«Intensità»**, **«Colore»**, **«Fascio»**, **«Qualsiasi parametro»**, **«Sulla pianta»**, **«Mie»** e **«Questo show»**. In una finestra stretta diventano un solo pulsante con la categoria, che apre l'elenco. Se non c'è nulla che corrisponda, il pannello lo dice, e **«Cerca in tutte»** cerca lo stesso in «Tutte».

- **Clic** su una macro: va sulla selezione, come spiegato sopra. **Maiusc+clic**: si aggiunge **sopra**: nessun FX della selezione se ne va (né per un valore né per il movimento); viene sostituito solo, sulle stesse fixture, un FX dello stesso parametro, e uno di «Pan / tilt» con uno di pan o di tilt, o viceversa (usano gli stessi canali).
- Con il mouse sopra una macro, il suo disegno diventa 8 punti che fanno ciò che farebbe: si accendono come una di intensità, prendono i colori di una di colore o si muovono come una di posizione. Solo finché il mouse è sopra, e senza mandare nulla alle fixture. Una macro con un motivo «Sulla pianta» disegna, invece degli 8 punti, le fixture selezionate al loro posto.
- **«Qualsiasi parametro»**: sinusoide, gobba, sega in salita, sega in discesa, triangolo e impulso, sul parametro scelto a sinistra (il dimmer, il rosso, lo zoom…). Sul pan o sul tilt da soli arrivano con una dimensione minore. Con **Pan / tilt** sono spente: scegli un altro parametro; con il mouse sopra, dicono perché.
- **«Sulla pianta»**: undici macro che percorrono la pianta 2D secondo dove è appesa ogni fixture: spirale, esplosione, implosione, anelli, andata e ritorno, spazzata, dal fondo in avanti, diagonale, faro, elica e arcobaleno a spirale. Qui le caselle sono più grandi e si muovono da sole, senza il mouse: ognuna disegna le fixture selezionate al loro posto (viste dall'alto, con il pubblico in basso) e mostra ciò che farebbe, senza mandare loro nulla. Senza selezione disegna un palco di esempio; con più di 100 fixture, solo una parte. Vanno sul parametro scelto a sinistra e al tempo dello show. Il dimmer va da spento a pieno; un altro parametro parte dal valore che ha nel programmatore (se non ne ha, il disegno usa il valore predefinito del canale) e, se nella maggior parte delle fixture supera la metà, l'effetto scende invece di salire. Sul pan o sul tilt da soli arrivano con una dimensione minore, e con **Pan / tilt** sono spente. «Arcobaleno a spirale» va sempre sul colore. Dopo puoi cambiare il motivo, la larghezza o il centro in «Sulla pianta» dell'FX.
- **«Questo show»**: le scene FX dello show aperto, come macro: un clic le mette sulla selezione. Da qui non si modificano; **«Duplica in Mie»** ne fa una copia tua.
- **«Preferite»**: quelle segnate con **★** nel loro menu, nell'ordine in cui le hai segnate. Sono di questo computer e valgono per tutti gli show.

Clic destro su una macro, sul suo **⋯**, o tenerla premuta (con il dito o con il mouse) apre il suo menu: **«Preferita»** (non in quelle di «Questo show»); **«Cambia la forma»**, che mette la forma della macro (la figura con la sua rotazione e le sue inversioni di pan e tilt, o il modo) sugli FX del suo parametro nella selezione e conserva il resto (la velocità, la dimensione, il timing, la fase e, di ogni fixture, la sua dimensione, la sua inversione, il suo sfasamento e il suo ritardo; un dimmer a 0 va al massimo quando l'FX passa a solo abbassare la luce, e uno al massimo torna al valore della macro quando passa a solo alzarla; senza un FX su quel parametro è disattivata e dice perché); e **«Duplica in Mie»**, una copia tua («… (copia)»). Nelle tue, inoltre: **«Aggiorna con il programmatore…»** (chiede prima: la macro prende gli FX del programmatore e conserva il suo nome e il suo posto tra le preferite), **«Rinomina»**, **«Esporta…»** (solo quella) e **«Elimina»**.

Il **⋯** in alto: **«Esporta le mie macro…»** salva tutte le tue in un file `.dtcfxlib`, per un altro computer o per condividerle, e **«Importa macro…»** le aggiunge a «Mie». Un file che non è una libreria di macro FX non cambia nulla, e un avviso lo dice. «Mie» tiene fino a 1000 macro: un'importazione che andrebbe oltre non cambia nulla neanche lei, e con 1000 non se ne salva né se ne duplica un'altra. Se una macro del file è un'altra versione di una tua, chiede: **«Sostituisci»**, **«Tieni entrambe»** (quella del file entra con «(2)»), **«Salta»** o **«Annulla»** (non entra nulla); **«Lo stesso per le altre»** risponde per tutte. Alla fine dice quante ne ha aggiunte, sostituite e saltate.

**«Salva come macro…»** salva gli FX del programmatore come una tua macro, in **«Mie»**, per tutti gli show. Due FX dello stesso parametro (un cerchio su alcune fixture e un otto su altre) entrano come uno solo, ogni fixture con il suo; se non andavano alla stessa velocità o con lo stesso timing, la macro tiene quelli del primo e lo segnala.

Una tua macro conserva quello che faceva ogni fixture dell'FX, secondo il suo posto nell'FX (l'ordine in cui le hai selezionate):

- i suoi valori base: un ventaglio di posizioni, colori diversi;
- quello che faceva a modo suo: la forma, l'ampiezza, il verso, le inversioni (uno specchio);
- il suo sfasamento e il suo ritardo.

Quando la applichi, la prima fixture selezionata riceve quello della prima, la seconda quello della seconda, e così via. Con più o meno fixture, la prima e l'ultima ricevono quello della prima e dell'ultima, e quelle in mezzo si distribuiscono: i ventagli, i ritardi e le metà si allungano, e lo specchio resta uno specchio. Quello che si ripete ogni 2 o 3 fixture (una sì e una no al contrario, due colori alterni) si ripete uguale con qualsiasi numero di fixture. Le ruote colori e gobo, il prisma e lo shutter non si distribuiscono: ogni fixture prende il valore del posto più vicino. Se tutte avevano gli stessi valori e niente a modo loro, la macro va bene per qualsiasi selezione, come quelle di fabbrica. Le macro salvate fixture per fixture hanno il segno **1·2·3**; passa il mouse sopra per vedere quante fixture avevano.

**«Macro FX su un gruppo…»**, nelle proprietà di un tasto dello [SHOW](show.md#tasti) e in una [mappatura](mapeos.md) che avvia una scena, mette una macro su un gruppo di fixture senza passare dal programmatore: scegli il gruppo e fai clic sulla macro. Crea una normale scena FX nella cartella «Macro FX», con il nome della macro e quello del gruppo, e il tasto o la mappatura la avvia già. Quello che hai nel programmatore non cambia. Le fixture sono quelle che il gruppo ha in quel momento: se poi cambi il gruppo o la macro, la scena resta com’è. La sua dimensione, la sua fase e la sua velocità si cambiano dal vivo con un fader o una manopola.

## Riga di comando

La riga di comando funziona come quella di una console. Quando apri Programma riceve la tastiera: scrivi e premi **Invio**. Accanto si vede cosa ha fatto, o perché non lo capisce.

| Comando | Cosa fa |
|---|---|
| `1 THRU 8` | Seleziona le fixture da 1 a 8 (anche `1 > 8` o `1 / 8`). `8 THRU 1`, in ordine inverso. |
| `1 + 3 - 2` | Aggiunge e toglie. `1,3,5` è lo stesso di `1 + 3 + 5`. Iniziare con `+ 5` o `- 5` cambia la selezione già presente. |
| `GROUP 2` | Il gruppo di fixture 2 (nell'ordine del Patch). `GROUP 1 THRU 3`: i gruppi da 1 a 3. |
| `ALL` | Tutte le fixture, in ordine di numero (dopo NEXT / PREV, torna a tutta la selezione). |
| `@ 50` | Dimmer al 50 %. `@ 5` è 50 % (una cifra sola indica le decine). |
| `@ FULL` / `@ OUT` | Dimmer al massimo o a zero. Anche `@ @` è al massimo. |
| `@ 0 THRU 100` | Ventaglio di dimmer, dallo 0 % sulla prima al 100 % sull'ultima. |
| `@ + 10` / `@ - 10` | Alza o abbassa il dimmer del 10 %. |
| `POS 1`, `COL 2`, `BEAM 3`, `INT 4`, `PAL 5` | Applica la palette di posizione, colore, fascio, intensità o «Tutto» con quel numero. |
| `LOCATE` | Localizza. |
| `HIGHLIGHT` | Evidenzia (alterna). |
| `NEXT` / `PREV` | Una alla volta lungo la selezione. |
| `REL` | Rilascia le modifiche della selezione. |
| `CLEAR` | Svuota il programmatore. |
| `@ 50 TIME 3` | Arriva in 3 secondi. `TIME 3` imposta il **«Tempo»** dell'intestazione; `TIME 0` lo toglie. |
| `5 THRU 8 COPY 1 THRU 4` | Le fixture da 5 a 8 prendono i valori e gli FX che da 1 a 4 hanno nel programmatore. |
| `UNDO` / `REDO` | Annulla o ripete l'ultima modifica del programmatore. |

Si possono concatenare: `1 THRU 4 @ FULL COL 2` seleziona, mette il dimmer al massimo e applica la palette colore 2.

Valgono anche le parole in spagnolo: HASTA, GRUPO, TODO, LLENO, TOPE, CERO, INTENSIDAD, POSICION, COLOR, HAZ, PALETA, LIMPIAR, RESALTAR, LOCALIZAR, SIGUIENTE, ANTERIOR, LIBERAR, TIEMPO, DESHACER, REHACER, IR, ATRÁS, GRABAR, ACTUALIZAR, ELIMINAR… e le abbreviazioni: THR, FL, GRP (o G), CLR, LOC, HI, SIG, ANT, REL.

### Comandi delle cuelist

Agiscono sulla **cuelist selezionata**: quella del playback selezionato, quella che hai aperto in Scene o l'ultima che hai creato.

| Comando | Cosa fa |
|---|---|
| `GO` | La cue successiva. |
| `BACK` | La cue precedente. |
| `GO CUE 3` | Salta alla cue 3. |
| `CUE 3` | Carica la cue 3 nel programmatore (ciò che mostra il palco in quella cue) per modificarla. |
| `REC` | Registra la cue successiva. `REC CUE 2.5` registra la cue 2.5 (tra la 2 e la 3). |
| `UPD` | Aggiorna la cue caricata nel programmatore o, se non ce n'è nessuna, quella in riproduzione. `UPD CUE 4`, la cue 4. |
| `DELETE CUE 4` | Elimina la cue 4 mantenendo l'aspetto delle successive. |
| `PB 3` | Seleziona il playback 3 della pagina attuale (e la sua cuelist). |

Se un comando si ferma a metà (per esempio, la palette non esiste), ciò che ha già fatto resta fatto e nella riga resta solo la parte da correggere.

### Cronologia e tastierino a schermo

- **↑ ↓** scorrono gli ultimi comandi.
- **Esc** svuota la riga (con la riga vuota, Esc è «Ferma tutto»; con gruppi isolati nella pianta, il primo termina l'isolamento; durante la dissolvenza di «Ferma tutto con dissolvenza», Esc ferma tutto subito, anche con testo scritto).
- Il tasto del **tastierino** apre un tastierino a schermo per gli schermi touch, con numeri, THRU, @, FULL, OUT, GROUP, INT, POS, COL, BEAM, PAL, HIGHLIGHT, REL, CLEAR, NEXT, PREV, ALL, LOCATE, CLR e i tasti delle cuelist (CUE, il punto decimale, REC, UPD, GO, BACK, DELETE, PB). CLR svuota la riga, CLEAR il programmatore. Resta aperto mentre scegli le fixture.

## Registrare

### La finestra «Registra»

Premi **«Registra…»**:

1. In **Registra in**, scegli:
   - **«Nuova scena»**: una scena statica o, se il programmatore ha FX, una scena FX con i suoi valori base e i suoi FX.
   - **«Nuova cuelist»**: il programmatore sarà la cue 1 di una nuova cuelist. Con **«Mettila sul primo playback libero»** spuntata, compare anche in Playback.
   - **Una cuelist già esistente**: si registra come una sua cue. La cuelist selezionata risulta scelta di default.
2. Scrivi il **Nome** (e, per una cue, il numero in **Cue**: vuoto, il successivo; `2.5` va tra la 2 e la 3).
3. Per una scena o una nuova cuelist: **«Aggiungi al gruppo»** (o «Nessun gruppo») e **«Priorità (0-10)»**.
4. Per una cue: **«Solo questa cue (ciò che cambia non passa alle successive)»** e **«Tutti i valori (cue di blocco)»** (anche i valori uguali a ciò che eredita, perché appaia uguale qualunque cosa facciano le cue precedenti). Se il programmatore ha più di un tipo di attributo, **«Cosa registrare»** permette di sceglierne solo alcuni: **Intensità**, **Colore**, **Posizione**, **Fascio** e **FX** (gli FX senza i valori del loro canale, che vanno con il loro attributo). All'apertura della finestra è tutto selezionato. Se registri o aggiorni solo alcuni attributi, il programmatore non viene svuotato e conserva il resto.
5. Premi **«Registra»** (o «Registra la cue N»).

Una cue salva solo ciò che il programmatore cambia rispetto a ciò che lasciano sul palco le cue precedenti. Se il numero di cue esiste già, viene chiesto cosa fare: **«Unisci»** (il programmatore entra nella cue), **«Sostituisci»** (la cue salva solo ciò che c'è nel programmatore; mantiene il suo nome e i suoi tempi) o **«Inserisci dopo»** (una nuova cue tra questa e la successiva).

**«Svuota il programmatore dopo la registrazione»** svuota il programmatore dopo ogni registrazione e aggiornamento. L'opzione viene ricordata.

### Snapshot

Il menu **«Snapshot»** ha:

- **«Salva le modifiche in una scena»**: mette i valori del programmatore in una scena statica già esistente. Gli FX non entrano (una scena statica non li ha) e un avviso lo dice; per tenerli, usa **«Registra…»**.
- **«Tutto ciò che è in scena, in una nuova scena…»**: tutto ciò che mostrano ora le luci (scene, modifiche dal vivo e il mixer, senza il grand master) diventa una nuova scena statica, su ogni fixture accesa. Se «Evidenzia» è attivo, bisogna toglierlo prima («Disattiva evidenziazione»). Lascia fuori gli effetti speciali protetti, anche mentre si attivano.
- **«Solo le modifiche, in una nuova scena…»**: anche con FX (la nuova scena è una scena FX).

### Modificare scene e cue

- **Una scena statica o FX**: da Live o da Scene, **«Modifica nel programmatore»** la carica nel programmatore. Cambia ciò che vuoi e, in [Scene](escenas.md), premi **«Salva il programmatore in questa scena»**.
- **Una cue**: quando la carichi (doppio clic sulla cue in Scene, «Carica», o `CUE 3`), compare una barra «Modifica della cue 3 di «Canzone 1»». Cambia i valori e premi **«Aggiorna ▾»**: **«Aggiorna la cue 3 (vale anche per le successive)»** o **«Solo questa cue (le successive mantengono il loro aspetto)»**. La **×** smette di modificare la cue (il programmatore mantiene i suoi valori). **«Solo alcuni attributi…»** mette nella cue solo quelli che scegli (per esempio il colore), e il resto della cue non cambia.

### Aggiornare ciò che è in esecuzione

Con uno show in corso, cambia ciò che vuoi in Programma e premi **«Aggiorna…»**, nell'intestazione. Una finestra elenca ciò che è in esecuzione e contiene qualcuno dei canali o degli FX che hai cambiato:

- **Le scene** statiche e FX, con il gruppo che le esegue.
- **La cue in corso** di ogni cuelist. Se spunti una cue, compare **«Solo queste cue (le successive mantengono il loro aspetto)»**; senza, la modifica vale anche per le cue successive.
- **Le palette** da cui vengono quei valori. Quando ne aggiorni una, cambiano tutte le scene e le cuelist che la usano; la finestra dice quante sono.

È spuntato ciò che le luci mostrano adesso. Ciò che sta sotto un'altra scena dice «un'altra prevale» e non è spuntato, e nemmeno le palette. Ogni elemento riceve solo i canali e gli FX che aveva già: «Aggiorna» non gli aggiunge mai fixture né canali nuovi. Se hai cambiato qualcosa che niente di ciò che è in esecuzione contiene, la finestra lo conta e resta nel programmatore; per tenerlo, usa **«Registra…»**. Restano lì anche le modifiche agli effetti speciali protetti (un aggiornamento non ne attiva mai uno) e un FX solo di pan o solo di tilt dove ne è in esecuzione uno di pan/tilt.

Le scene a passi, le super scene e i Colour FX (anche i mapping) non sono nell'elenco: cambiali in [Scene](escenas.md). Con **«Svuota il programmatore dopo la registrazione»**, il programmatore si svuota solo se tutto ciò che conteneva è salvato in ciò che hai aggiornato.

## Svuotare il programmatore

- **«Azzera tutto»** (o `CLEAR`): rilascia tutto il programmatore, valori e FX.
- **«Azzera selezione»** (o `REL`): solo le fixture selezionate.
- La **×** di un riquadro o di un fader: solo quel canale.
- Le frecce **Annulla** e **Ripeti**, accanto alla riga di comando (anche **Ctrl+Z** e **Ctrl+Y**, o `UNDO` e `REDO`), annullano e ripetono le modifiche di valori e di FX, una alla volta, fino a 100; muovere un fader è una sola modifica. Passando il mouse dicono cosa annullano: «Annulla: Colore · 6 fixture». La selezione resta com'è. Si riparte da zero quando carichi una scena o una cue, quando cambia il Patch e quando una palette viene aggiornata o eliminata. Se avevi caricato una cue e annulli un **«Azzera tutto»**, i suoi valori tornano, ma per aggiornarla devi caricarla di nuovo.

Cosa succede alle modifiche dal vivo quando avvii una scena, e la loro priorità rispetto alle scene, si decide in [Opzioni](opciones.md#riproduzione).

## Parcheggiare

**«Parcheggia»**, nell'intestazione (dopo «Azzera selezione»), parcheggia i valori che il programmatore ha sulle fixture selezionate: passano in uscita con i loro [limiti](patch.md#limiti) (senza il grand master), sopra tutto, e il programmatore li rilascia. I valori delle altre fixture restano nel programmatore, e gli FX del programmatore non si parcheggiano. È disattivato se la selezione non ha valori. Se poi cambi i limiti, ciò che è parcheggiato non cambia. Un effetto speciale protetto si parcheggia spento. Per toglierlo dal parcheggio, usa il menu della fixture nel Patch (clic destro): vedi [Parcheggiare i canali](patch.md#parcheggiare-i-canali).
