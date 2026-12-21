# Fixture

![La pagina Fixture](../img/fixtures.png)

Per patchare un apparecchio, il programma ha bisogno della sua **definizione**: quali canali ha, cosa fa ciascuno e in quali modalità lavora. Questa pagina spiega da dove vengono le definizioni e come creare le tue nella pagina **Fixture** (F6).

## La libreria di fixture

Quando aggiungi fixture nel [Patch](patch.md#aggiungere-fixture) scegli tra tutte queste definizioni:

- **La libreria integrata**: migliaia di fixture di molti produttori, in formato `.qxf`.
- **Le generiche**: 36 fixture nel produttore **Generic**: quelle di base (PAR LED RGB, RGBA, RGBW, RGBWA, RGBWA+UV e bianco, barra LED a 8 segmenti, teste spot, beam e wash, scanner, strobo, blinder, laser, macchina del fumo e hazer), più il **Generic Dimmer**, e le macchine per effetti speciali del visualizzatore 3D, con gli stessi canali: getto di CO2 (anche con LED colorati), macchina delle fiamme, macchina delle scintille fredde, cannone e soffiatore di coriandoli, laser a scansione RGB e pirotecnica (gerb, cascata, cometa, mina, airburst, flash, fumogeno, cake, ventaglio e linea di gerb, e una batteria di fuochi d’artificio a 24 canali). La pirotecnica ha «Pyro» nel nome ed è un effetto protetto, come le fiamme.
- **La Open Fixture Library**, se la scarichi.
- **Le fixture GDTF** che scarichi da GDTF-Share o importi.
- **Le tue fixture**: quelle che crei in questa pagina o importi.

In [Opzioni › Libreria di fixture](opciones.md#libreria-di-fixture) si vede quante definizioni sono disponibili e c'è tutto il necessario per ampliarla.

> **Consiglio:** perché Programma, gli FX e le palette riconoscano la funzione di ogni canale (dimmer, rosso, pan, gobo…), la definizione deve riportare il gruppo o il preset del canale. Quelle della libreria lo riportano; nelle tue, scegli bene il preset di ogni canale.

## Le fixture viaggiano con lo show

Al salvataggio, lo show porta con sé la definizione di ogni tipo di fixture che usano le sue fixture: le tue, quelle GDTF (con le immagini delle loro ruote), quelle della Open Fixture Library e anche quelle della libreria integrata. Restano fuori solo il Generic Dimmer e i pannelli RGB generici, che il programma crea da solo. Così lo show aperto su un altro computer, su un portatile di riserva o con un'altra versione del programma ha le sue fixture come le hai programmate, anche se quella libreria non le ha. Basta copiare il file dello show (`.qxw`): non serve nessun file a parte, e non contiene nessun percorso del tuo computer.

All'apertura di uno show, ogni definizione che porta viene confrontata con quella della tua libreria:

- Se la tua libreria non ce l'ha, si usa quella dello show.
- Se la tua libreria ne ha una con gli stessi canali nelle modalità che usa lo show, si usa la tua. Contano il numero, il nome, la funzione e gli intervalli di ogni canale: un canale con un altro nome è un altro canale.
- Se la tua ha altri canali, lo show usa la sua finché resta aperto, perché le sue scene hanno valori per quei canali. La tua libreria non cambia.
- Se lo show non la porta (uno salvato con una versione precedente o con QLC+), si usa il `.qxf` con il suo nome che si trova accanto allo show, come fa QLC+, ma solo se la tua libreria non ha quel modello; se non c'è neanche quello, la fixture resta [senza la sua definizione](fixtures.md#fixture-senza-la-loro-definizione).

Niente di tutto questo apre una finestra da solo. Se mancano definizioni di fixture di più canali, l'avviso del [controllo dell'impianto](patch.md#controllare-limpianto) lo dice all'apertura dello show, prima del resto; quelle di fixture di un canale (e tutte, con il controllo disattivato in Opzioni o con lo SHOW bloccato) le dice un avviso a parte. Nel [Patch](patch.md#lelenco), l'etichetta **«Definizioni mancanti»** (arancione) o **«Fixture dello show»** (grigia; arancione se la tua libreria ha un'altra versione con altri canali) apre **«Fixture di questo show»**, che si apre anche da [Opzioni › Libreria di fixture](opciones.md#libreria-di-fixture). Ha tre parti, ciascuna solo quando c'è qualcosa da dire:

- **«Mancano le loro definizioni»**: le fixture senza la loro definizione, per modello e modalità, e perché: non è nella tua libreria, la tua versione non ha quella modalità, o la tua versione della modalità ha un altro numero di canali. **«Cerca su GDTF-Share…»** apre [GDTF-Share](fixtures.md#gdtf-share) con il suo modello già scritto (servono internet e il tuo account), e **«Importa file di fixture…»** importa un `.qxf`, un `.gdtf` o uno `.zip`. Appena arriva la definizione, la fixture la riceve e la sua riga sparisce; salva lo show per mantenerlo così.
- **«Portati con lo show»**: i tipi che lo show porta e la tua libreria non ha, con la loro origine. **«Aggiungi alla mia libreria»** aggiunge quelli spuntati: quelli GDTF alle tue fixture GDTF (con le immagini delle loro ruote e il loro record di GDTF-Share, perché si vedano le loro [revisioni più recenti](fixtures.md#revisioni-più-recenti)), quelli della Open Fixture Library nella sua cartella se l'hai scaricata, e gli altri in «Le mie fixture». Se c'è già un altro file con quel nome, il nuovo si chiama `-2`, `-3`… Le fixture dello show restano come sono. **«Non ora»** li lascia solo nello show, e questo computer lo ricorda per ogni tipo.
- **«Diversi dalla tua libreria»**: i tipi che lo show usa nella sua versione perché la tua ha altri canali, con la differenza (per esempio, «Modalità Basic: il canale 5 è “Gobo” nello show e “Color” nella tua libreria»). **«Usa quella della mia libreria»**, dopo averlo chiesto, passa tutte le sue fixture alla tua versione, verso una modalità con lo stesso nome e lo stesso numero di canali. Se una modalità che usano ha un altro numero di canali nella tua versione (per esempio, «Modalità Basic: 26 canali nello show, 24 nella tua libreria»), non ne cambia nessuna, perché lo show può portare una sola versione di ogni modello: patcha di nuovo prima quelle fixture (Patch › Modifica). Le loro scene, cue e palette restano sugli stessi numeri di canale: controlla che facciano lo stesso.

La copia per QLC+ (vedi [Cuelist e QLC+](escenas.md#cuelist-e-qlc)) salva anche, accanto a sé, un `.qxf` di ogni tipo che QLC+ non ha.

## Fixture senza la loro definizione

Se all'apertura di uno show manca la definizione di una fixture (non c'è il suo modello o la sua modalità, o quella modalità ha canali diversi da quelli salvati nello show), la fixture resta al suo indirizzo con i suoi canali, in attesa della sua definizione. Le sue scene e cue continuano a inviare i loro valori, e al salvataggio lo show conserva il suo produttore, il suo modello e la sua modalità.

Nel frattempo, se ha **più canali**, si spegne soltanto, perché il programma non sa cosa fa ogni canale (un pan, uno strobo, un gobo…): il Blackout, il grand master, i master, i fader dello SHOW, il dimmer e il Blackout del mixer, la dissolvenza al nero e Ferma tutto abbassano tutti i suoi canali, e l'[arresto dello show](directo.md#arresto-dello-show) li tiene a 0. Nient'altro la accende: né il programmatore (`@`, il fader **Dimmer** del pannello Rapido, «Beam on», «Localizza», le palette), né Identifica, Evidenzia, il [mixer](directo.md#mixer) (Full, Flash, colore, strobo), gli FX e le loro macro, i Move FX, i Colour FX o i Curve FX; i nuovi effetti la lasciano fuori e Programma non mostra i suoi canali. Con **un solo canale** è un dimmer normale.

Quando arriva la sua definizione (la importi, la scarichi da GDTF-Share o dalla Open Fixture Library, la crei in questa pagina o la porta un altro show che importi), la fixture la riceve subito, al suo indirizzo, se ha una modalità con lo stesso nome e gli stessi canali (con o senza «(GDTF)» nel modello): i suoi limiti e le altre opzioni dei suoi canali restano sugli stessi canali. Altrimenti continua ad aspettare.

Se cambia una definizione che usa lo show aperto (la modifichi in questa pagina, la importi di nuovo, la aggiorni), con gli stessi canali nelle modalità che usa lo show, lo show usa la nuova; con altri canali, lo show tiene la sua finché non lo chiudi, e la salva con sé, perché le sue scene hanno valori per quei canali. L'avviso lo dice.

## Creare una fixture

La pagina **Fixture** è il creatore di fixture. A sinistra, **«Le mie fixture»** elenca quelle che hai creato; a destra, l'editor.

1. Premi **«Nuova fixture»**, o **«Parti dalla libreria…»** per iniziare da una copia di una che esiste già (si chiama uguale con «(copia)»).
2. In **Fixture**, scrivi il **Produttore** (per esempio `Generic` o la marca), il **Modello** (`PAR 18x10W RGBWA`) e scegli il **Tipo**.
3. Aggiungi i **canali** (vedi sotto).
4. Prepara le **modalità**.
5. Premi **«Salva fixture»**.

La fixture è subito disponibile nel Patch, sotto il suo produttore. In alto si vede il suo stato: «Modifiche non salvate», «Salvata nelle tue fixture» o «Non ancora salvata». Se apri un'altra fixture con modifiche non salvate, viene chiesto se scartarle («Continua a modificare» / «Scarta modifiche»).

### Canali

In **Canali**, il tasto **«Aggiungi»** offre i canali più comuni (dimmer, rosso, verde, blu, bianco, ambra, UV, pan e pan fine, tilt e tilt fine, strobo, ruota colori, ruota gobo, velocità pan/tilt) e **«Canale personalizzato»**.

In ogni canale:

- Il suo **nome** e il suo **preset** (il menu a tendina): il preset dice cosa fa il canale. Cambiare preset cambia anche il nome, a meno che tu non gliene abbia dato uno tuo.
- Il cestino lo elimina.

Un canale **«Personalizzato»** ha inoltre:

- **Gruppo**: la sua funzione generale (intensità, colore, gobo, fascio…).
- **Colore**: in un canale di intensità, quale colore è (rosso, verde…) o «Nessuno» per un dimmer.
- **Fine**: è il canale fine (16 bit) di un altro.
- **«Intervalli (N)»**: cosa fa ogni intervallo di valori DMX, per esempio 0-7 Chiuso, 8-255 Strobo. Premi **«Aggiungi intervallo»** e scrivi la sua **Descrizione**. Gli intervalli non si possono sovrapporre. Sono i preset che poi vedrai come tasti in Programma.

I nuovi canali si aggiungono alla fine della modalità che hai aperta.

### Modalità

In **Modalità**, **«Aggiungi»** crea una modalità con tutti i canali. Ogni scheda è una modalità:

- **Nome** della modalità e il cestino per eliminarla (ne resta sempre una).
- L'elenco è l'**ordine DMX** della modalità: spunta i canali che usa e spostali con **▲ ▼** fino alla loro posizione. Il numero a sinistra è il suo canale DMX all'interno della modalità.
- Se la modalità ha più dimmer (canali di intensità con **Colore** «Nessuno»), metti per primo quello principale e chiamalo «Dimmer» o «Master dimmer»: è il **Dimmer** della fixture in Programma e nei suoi FX. Ognuno degli altri ha un FX proprio, con il suo nome. Se uno non è luce che deve seguire il dimmer ma il flash di uno strobo, un effetto, il fumo o un controllo della lampada, metti quella parola in inglese nel suo nome («Flash», «Strobe», «Effect», «Fog», «Lamp»): così il fader **Dimmer** del pannello Rapido, `@` e **«Beam on»** non lo toccano.

### Eliminare una tua fixture

Apri la fixture in «Le mie fixture» e premi **«Elimina»**. Scompare dalla libreria al prossimo avvio. Gli show che hai salvato con lei continuano a portarla.

Le tue fixture si salvano come file `.qxf` nella cartella delle fixture utente (in Opzioni › «Cartella delle fixture utente» › «Apri cartella»).

## Open Fixture Library

La Open Fixture Library è una libreria aperta con migliaia di fixture aggiuntive (licenza MIT).

1. Apri **Opzioni** (F9).
2. In **Libreria di fixture › Open Fixture Library**, premi **«Scarica»**. Serve internet.
3. Aspetta che finisca la barra di avanzamento («Annulla» la interrompe).

Alla fine viene indicato quante fixture sono state scaricate e quante sono nuove. Poi, nello stesso punto si vede quante ne ha e quando è stata scaricata.

Per aggiornarla, premi **«Aggiorna»** (lo stesso tasto). Se in Opzioni è attivo «Cerca aggiornamenti all'avvio», il programma controlla una volta al giorno su GitHub se la libreria ha fixture nuove o migliorate dal tuo download, ti avvisa ed evidenzia il tasto; «Cerca aggiornamenti» lo controlla subito. L'aggiornamento:

- aggiunge le fixture nuove (sono elencate sotto);
- cambia quelle migliorate, anche quelle già patchate (se la loro nuova modalità non ci sta dove sono, restano con la versione precedente finché non le patchi di nuovo);
- conserva quelle che la libreria non ha più, nel caso uno show le usi;
- non tocca le tue fixture né quelle della libreria integrata: se hanno lo stesso produttore e modello, resta la tua (o quella integrata).

Un download che non si può leggere, o che si interrompe, non cambia niente.

## GDTF-Share

GDTF-Share è il sito dove i produttori pubblicano le loro fixture in GDTF. Il programma lo consulta con il tuo account gratuito.

Si apre con **«GDTF-Share…»** in **Opzioni › Libreria di fixture › Fixture GDTF**, o con **«Cerca su GDTF-Share…»** in **Patch › Aggiungi fixture**. In basso, **«gdtf-share.com»** apre il suo sito.

### L'account

Premi **«Accedi»** e scrivi il nome utente e la password di gdtf-share.com. Vengono inviati solo a gdtf-share.com. Se non hai un account, **«Crea un account gratuito»** apre il suo sito.

- Senza **«Ricorda su questo computer»**, la password resta solo in memoria, finché chiudi il programma: viene chiesta una volta per sessione.
- Con questa opzione, viene salvata cifrata per il tuo utente Windows: chi usa quell'account Windows può accedere con essa.
- Il nome utente viene sempre ricordato.

Dopo l'accesso, il tasto mostra il tuo nome utente. Il suo menu ha **«Esci»** (la password salvata resta per la prossima volta) e, se l'hai salvata, **«Dimentica la password salvata»**, che la cancella dal computer. Dopo l'uscita con la password salvata, il tasto **«Accedi»** apre quel menu: **«Accedi»** e **«Dimentica la password salvata»**.

### Cercare

L'elenco di GDTF-Share viene salvato sul computer e funziona senza internet. La sua data è in alto («Elenco del…»). Viene scaricato di nuovo quando ha più di 20 ore (non quando è aperto dal [controllo dell'impianto](patch.md#controllare-limpianto): usa quello salvato), o con **«Aggiorna l'elenco»** (le frecce). Se GDTF-Share invia un elenco vuoto, resta quello precedente.

- Scrivi parte del produttore o del nome, in qualsiasi ordine.
- I filtri: **«Tutte»**, **«Dei produttori»** (caricate dal produttore stesso), **«Nella mia libreria»** e **«Aggiornamenti»** (quelle della tua libreria con una revisione più recente).
- A sinistra, i produttori di ciò che trovi e quante fixture ha ciascuno.
- Ogni fixture indica chi l'ha caricata (**Produttore** o **Utente**), la valutazione, e se è **Nella libreria**, ha una **Revisione più recente** o l'hai importata **Da un file**.
- Se ne mostrano al massimo 400: scrivi di più per restringere l'elenco.

### Scaricare e importare

Scegli una fixture: i suoi dettagli sono a destra (chi l'ha caricata, la revisione, la versione GDTF, la dimensione e i canali di ogni modalità).

1. Per una revisione precedente, sceglila in **Revisioni**.
2. Premi **«Scarica e importa»**. Viene scaricata e convertita come con «Importa GDTF», con una barra di avanzamento. **«Annulla»** la ferma. Se ne scarichi diverse insieme, quelle già arrivate vengono importate comunque. Il `.gdtf` originale viene conservato (vedi «Converti di nuovo», più sotto).
3. Da Aggiungi fixture, **«Patchala»** sceglie la fixture da patchare (anche una che era già nella tua libreria).

Se la fixture è già nella tua libreria, il tasto è **«Aggiorna a questa revisione»** o **«Scarica di nuovo»**. Se hai un altro caricamento della stessa fixture, un avviso lo dice: la nuova lo sostituisce.

### Revisioni più recenti

Una fixture della tua libreria ha una revisione più recente quando GDTF-Share ha una revisione successiva della stessa fixture. Contano quelle che hai scaricato da GDTF-Share e quelle importate da un file la cui ultima revisione ha lo stesso testo di una sola revisione di GDTF-Share.

- In GDTF-Share, **«Aggiornamenti»** le elenca e **«Aggiorna tutte»** scarica la revisione più recente di ciascuna. Le fixture patchate con esse la ricevono.
- In **Opzioni › Libreria di fixture**, la riga **«Revisioni più recenti su GDTF-Share»** dice quante sono, e **«Aggiorna»** apre GDTF-Share su «Aggiornamenti».
- Il [controllo dell'impianto](patch.md#controllare-limpianto) dice quali tipi di fixture dello show hanno una revisione più recente, secondo l'elenco salvato e senza internet; **«Chiedi ora a GDTF-Share»**, nella sua riga, chiede un nuovo elenco a GDTF-Share.
- Con la password salvata e **«Cerca aggiornamenti all'avvio»** attivo ([Opzioni](opciones.md#aggiornamenti)), il programma accede da solo una volta al giorno all'avvio, scarica l'elenco e avvisa se le fixture che hai scaricato da GDTF-Share hanno revisioni più recenti. Ogni revisione viene segnalata una volta. Se non ci riesce, non dice nulla.

### Converti di nuovo

Il programma conserva il `.gdtf` di ogni fixture che scarichi da GDTF-Share. **«Converti di nuovo»**, in **Opzioni › Libreria di fixture › Fixture scaricate da GDTF-Share**, le converte di nuovo con la versione del programma che hai, senza scaricarle: così ricevono i miglioramenti di una nuova versione. Le fixture patchate con esse ricevono la modifica. La riga compare quando ci sono fixture scaricate da GDTF-Share.

## Importare GDTF

GDTF è il formato aperto che i produttori pubblicano su GDTF-Share (con un account gratuito).

1. Scarica i `.gdtf` dei tuoi apparecchi da gdtf-share.com (o lo `.zip` del suo download multiplo). Per cercarli e scaricarli dal programma, vedi GDTF-Share, più sopra.
2. In **Opzioni › Libreria di fixture › Fixture GDTF**, premi **«Importa GDTF…»** e scegli i file, le cartelle o lo `.zip`.
3. Vengono convertiti in background, con una barra di avanzamento. **«Ferma»** interrompe l'importazione.

Alla fine viene indicato quante sono state convertite e, se qualcuna non si è potuta leggere, perché. Se la stessa fixture è già in un'altra libreria, quella GDTF viene aggiunta come «(GDTF)» e puoi usarle entrambe. Importarla di nuovo la aggiorna.

Una modalità con più *DMX break* (due ingressi DMX, o una parte su un altro universo) diventa più modalità. Il primo break mantiene il nome della modalità. Ognuno degli altri è un'altra modalità, per esempio «Standard (DMX break 2)», con solo i suoi canali, dall'indirizzo 1. Patchala come un'altra fixture, al suo indirizzo: **«Aggiungi fixture»** te lo ricorda quando scegli la modalità.

I canali virtuali (senza DMX) vengono omessi. Non servono: una fixture RGB senza dimmer si accende con i suoi colori, e il grand master li abbassa.

Alcuni canali cambiano funzione secondo il valore di un altro canale (per esempio, la rotazione del prisma gira solo con il prisma su «rotazione»). In questi canali si omettono le funzioni che non fanno nulla e, dove ce ne sono diverse, ogni tratto porta i loro nomi insieme (per esempio «0 deg / Stop»).

Per vedere queste modifiche su una fixture importata prima, importa di nuovo il suo `.gdtf`. Per quelle scaricate da GDTF-Share, premi «Converti di nuovo».

## Importare file di fixture

**Opzioni › Importa file di fixture › «Importa…»** accetta definizioni `.qxf` (il formato di QLC+), file `.gdtf` o uno `.zip` che li contenga. Vengono aggiunte alla libreria e viene indicato quante sono nuove.

### Importare le mie fixture di QLC+

Se hai creato fixture in QLC+ su questo computer, **Opzioni › «Importa le mie fixture di QLC+» › «Importa»** le copia tra le tue fixture.

## Formati che non si importano

Le librerie di altri programmi in formati chiusi o cifrati non si possono importare. La maggior parte delle fixture si trova nella Open Fixture Library o su GDTF-Share, che puoi consultare dal programma; quelle che mancano, creale in questa pagina.
