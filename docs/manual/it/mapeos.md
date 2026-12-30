# Mappature

![La pagina Mappature](../img/mapeos.png)

**Mappature** (F8) serve a controllare lo show dall'esterno: controller **MIDI**, **OSC** da un'altra applicazione, una console tramite **ingresso DMX** o la **tastiera**. Una mappatura collega un controllo del tuo dispositivo (un pad, un fader, un tasto…) a qualcosa del programma (una scena, un master, un GO…). Le mappature si salvano con lo show.

La pagina ha tre schede: **«Mappature»**, **«Dispositivi»** e **«Monitor»**, e i tasti **«Controlla»** (il [controllo dell'impianto](patch.md#controllare-limpianto)) e **«Apprendi»**.

## Dispositivi

In **«Dispositivi»** compaiono i dispositivi di ingresso che il programma trova, con il loro tipo (MIDI, OSC o DMX), il loro nome e l'universo che usano. Prima vengono i controller (MIDI e OSC) e i dispositivi che usi già, sotto **«Controller e dispositivi in uso»**; poi, sotto **«Ingressi DMX: interfacce e rete»**, gli altri ingressi DMX, con una riga per ogni scheda di rete.

1. Collega il controller: compare da solo (se no, premi **«Cerca di nuovo»**).
2. Attiva il suo **«Ingresso»**.
3. Se il dispositivo ha un'uscita, attiva **«Feedback (LED)»** perché il programma accenda i suoi LED o muova i suoi fader motorizzati.

In un Akai APC (APC mini, APC mini mk2 o APC40 mkII) o in un SMC-PAD via USB, con ingresso e feedback attivati compare **«Prepara»**. Mette il controller nella modalità usata dalle sue mappature e rinvia tutti i suoi LED. Quando lo ricolleghi lo fa da solo; usalo se i LED non sono giusti o dopo averne cambiato la modalità.

Un dispositivo **OSC** attivato mostra sotto **«Ascolta sulla porta»** e **«Feedback a»**, con il suo IP e la sua porta. Puoi cambiarli: si salvano nello show. Se non li tocchi, le porte dipendono dall'universo del dispositivo. `127.0.0.1` raggiunge solo questo computer: per inviare il feedback a un tablet o a un altro computer, attiva il dispositivo con l'indirizzo della tua scheda di rete e scrivi in «Feedback a» l'IP dell'altro.

Una mappatura di un dispositivo non collegato viene conservata e torna a funzionare quando lo colleghi (vedi [Se un controller si scollega](mapeos.md#se-un-controller-si-scollega)). Un controller con mappature che non è collegato, non è attivato o non si apre compare come grave in [«Controlla»](patch.md#controllare-limpianto); se solo i suoi LED escono dall'uscita di un altro apparecchio, come avviso. Disattivare il dispositivo che ha preso il suo numero non lo toglie dallo show: salvando si conserva il controller dello show.

L'ingresso di un dispositivo MIDI porta anche il suo timecode MIDI (MTC) alle [cuelist «Timecode»](escenas.md#opzioni-della-cuelist) che lo seguono. Basta attivare il suo **«Ingresso»**; non serve nessuna mappatura. Quello di Art-Net porta allo stesso modo il timecode della rete.

### La musica

Sotto i dispositivi, **«La musica (ingresso audio)»** fa da controller in più: i suoi **bassi**, **medi**, **alti** e il suo **volume** muovono quello che scegli tu. Per esempio, i bassi muovono il master di un gruppo, un colpo di cassa fa il flash dei blinder e gli alti alzano la velocità di un FX.

1. Premi **«Mappa»** e fai clic su quello che vuoi muovere.
2. Nella barra in alto, accanto a **«O con la musica:»**, premi **Bassi**, **Medi**, **Alti** o **Volume**.

- Un **fader** segue il livello. Con il suo **minimo** e il suo **massimo** scegli tra quali valori si muove.
- Un **tasto** resta premuto finché il livello supera la sua **soglia** (la linea dell'indicatore). Comincia in modo **Flash**.
- **Guadagno**: quanto sale il livello. Il programma si adatta già da solo a quanto forte arriva la musica.
- **Caduta**: quanto ci mette a scendere dopo un colpo.
- **«Ingresso»** spegne la musica per tutte le sue mappature: come se tacesse. Nello SHOW è anche nella sezione [Ritmo](show.md#tipi-di-sezione), con **«La musica muove le luci»**.

**Ferma tutto** non spegne la musica: il colpo successivo rilancia ciò che le tocca. L'armamento degli effetti speciali, l'arresto dello show, il Blackout, Ferma tutto e la dissolvenza a nero non si possono mappare alla musica. Finché gli **effetti speciali sono armati**, la musica non preme nessun tasto e non muove i master, i dimmer delle scene né i fader dei playback e dello SHOW (restano dov'erano): solo la mano li fa partire. L'ingresso si sceglie in [Opzioni › Audio](opciones.md#audio); queste impostazioni sono del computer, non dello show.

### Se un controller si scollega

Se scolleghi un controller MIDI attivato con il programma aperto (o si stacca il suo cavo, o un hub USB resta senza corrente), la sua riga in «Dispositivi» resta, con il suo universo e le sue mappature, e dice in arancione **«In attesa che venga collegato»**. Ciò che tenevi premuto su di esso viene rilasciato, come se alzassi il dito: un flash si spegne, uno sparo di un effetto speciale si ferma e un arresto dello show che stavi tenendo non arriva a inserirsi (uno già inserito resta inserito). I fader restano dove erano e gli effetti speciali armati restano armati. Un avviso rosso lo dice («APC mini mk2 si è scollegato. Ciò che teneva premuto è stato rilasciato; le sue mappature tornano da sole quando lo ricolleghi.») e, se ha mappature, la [spia di salute](directo.md#spia-di-salute) resta rossa finché non torna. Nel frattempo non gli si invia nulla, né a un altro dispositivo al suo posto.

Quando lo ricolleghi, il programma lo apre da solo in uno o due secondi e gli rinvia tutti i LED; un Akai APC torna anche nella sua modalità: «APC mini mk2 ricollegato: la sua modalità e i suoi LED, pronti». Un fader con «Aggancia il fader» che hai mosso mentre era scollegato non fa saltare nulla: prima deve passare per il suo valore. Se torna solo il suo ingresso, funziona e dice **«LED: in attesa che venga collegato»** finché non torna la sua uscita. Gli altri dispositivi MIDI non vengono toccati: né quando scolleghi o colleghi questo, né quando colleghi o scolleghi un'interfaccia DMX USB.

Uno show aperto senza il suo controller lo attende: non usa mai un altro dispositivo MIDI al suo posto, lo dice («APC mini mk2 non è collegato: le sue mappature funzioneranno appena viene collegato»; se ha mappature e «Controlla l'impianto all'apertura di uno show» è attivato, lo dice l'avviso del controllo) e, salvandolo, conserva il suo nome. Funziona appena lo colleghi.

Se, al ritorno, Windows gli dà il nome di un secondo apparecchio uguale («2- APC mini mk2»), il programma lo usa come il suo e lo dice («APC mini mk2 collegato come «2- APC mini mk2»»); lo show continua a salvare il suo nome. Se torna con qualsiasi altro nome, la sua riga attende: premi **«Usa un altro…»** e scegli il dispositivo; il suo universo e tutte le sue mappature passano a quello (lo show cambia). Il tasto è anche nei controller MIDI che il programma non conosce, per passare le loro mappature a un altro dispositivo che non ne ha ancora. Due controller con esattamente lo stesso nome non si distinguono: se ne scolleghi uno, l'altro può prendere il suo posto finché non torna.

Un controller collegato che non si apre (lo usa un altro programma) compare in rosso, **«Non si apre: forse un altro programma lo sta usando»**, con un avviso: chiudi quel programma e il controller si apre da solo in pochi secondi. **«Cerca di nuovo»** cerca quelli che mancano e inoltre chiude e riapre per un attimo i controller collegati e rinvia loro la modalità e i LED, nel caso uno non rispondesse più; al ritorno dalla sospensione, il programma lo fa da solo. Un nuovo controller che lo show non usa compare da solo nell'elenco; se è un Akai APC o un SMC-PAD via USB, o se ha mappature in questo show, una barra lo dice nelle pagine di allestimento, **«Nuovo controller MIDI: …»**, con **«Attiva»**. Nello SHOW, in Live e con lo SHOW bloccato non c'è barra, che sposterebbe i tasti sotto la tua mano: un messaggio in basso lo dice, «Nuovo controller MIDI: … · attivalo in Mappature › Dispositivi», e la barra aspetta nelle pagine di allestimento. Non si attiva mai da solo.

> **Non provato con apparecchi reali:** solo che Windows vede un APC mini mk2 scollegato e ricollegato alla stessa porta USB. Restano da provare il programma con esso, un'altra porta USB, scollegarlo e ricollegarlo molto in fretta, il ritorno dalla sospensione, un altro programma che lo usa, due controller uguali, l'APC40 mkII e i pad MIDI Bluetooth.

## Modalità Apprendi

Il modo più rapido per creare mappature è la **modalità Apprendi**:

1. Attiva l'ingresso del tuo dispositivo in «Dispositivi».
2. Premi il **bersaglio** della barra superiore (o **«Apprendi»** in questa pagina). I controlli che si possono mappare si segnano in **viola**; un numero nell'angolo dice quante mappature hanno già.
3. Fai clic su un controllo del programma: una scena di Live, un master, un tasto del mixer, un playback…
4. La barra viola dice «Muovi un controllo del tuo dispositivo o premi un tasto per: …». Muovi il fader, premi il pad o premi un tasto.
5. Il programma avvisa «Mappato: …». Continua con il controllo successivo.
6. Premi **«Fatto»** (o Esc) per uscire.

Nella modalità Apprendi, **Maiusc+clic** continua a usare il controllo invece di mapparlo. **Esc** annulla il controllo in sospeso; un altro Esc esce dalla modalità. Il tasto «Mappature» della barra viola ti porta a questa pagina.

Un controllo del programma può avere più mappature (per esempio, un pad di un controller e un tasto della tastiera).

> **Consiglio:** quando apprendi un tasto di una Akai APC o un pad di un SMC-PAD via USB, la mappatura ha già i LED in verde durante la riproduzione. Se lo apprendi da un tasto dello SHOW o da un playback, al posto del verde prende il suo colore (vedi [I colori dello SHOW sui pad](mapeos.md#i-colori-dello-show-sui-pad)).

### Cosa si può mappare

- **Barra superiore**: la [spia di salute](directo.md#spia-di-salute), GO, Stop, BeatGO, grand master, Blackout, Ferma tutto e «Arma effetti».
- **Live**: ogni scena, ◀ ▶, Pausa e Rilascia gruppi dell'intestazione, e in ogni gruppo il suo rilascio, precedente, successiva e master.
- **Mixer**: in ogni striscia, il dimmer, la tonalità, la saturazione, lo strobo e la sua velocità, e i tasti Full, Blackout, Flash, Flash escl. e Full escl.
- **Programma**: le palette.
- **Playback**: i nomi delle pagine, ◀ ▶ di pagina, «Rilascia tutto», «Indietro», il GO grande, e in ogni playback la sua ×, il suo nome (selezionare), i suoi tre tasti e il suo fader.
- **SHOW**: i tasti e i fader (il fader intero, con tutti i suoi elementi), ◀ ▶ delle sezioni di playback e le palette delle sezioni [Palette](show.md#palette) (sul gruppo scelto in quel momento).
- **La barra delle schede** no: nella modalità Apprendi continua a cambiare pagina. Per aprire una scheda da un pad o da un tasto, crea in questa pagina una mappatura [«Vai a una scheda»](mapeos.md#vai-a-una-scheda), e per una pagina dello SHOW, una [«Pagina dello SHOW»](mapeos.md#pagina-dello-show).

## L'elenco delle mappature

In **«Mappature»**, ogni riga mostra il controllo del dispositivo, ciò che controlla e il suo comportamento. Un punto viola indica un tasto e uno blu un fader. Fai clic su una mappatura per modificarla a destra, o premi **«Aggiungi»** per crearne una vuota.

I tasti della tastiera e del controller delle liste di cue di QLC+ si possono portare come mappature, e quelli delle tue cuelist vanno nella copia per QLC+ (vedi [Scene](escenas.md#cuelist-e-qlc)).

## Modificare una mappatura

### Controllo

- **Il tipo**: **MIDI**, **OSC**, **«Ingresso DMX»**, **«Tastiera»** o **«La musica»** (i suoi bassi, medi, alti o il suo volume).
- **Dispositivo**: uno specifico o **«Qualsiasi dispositivo»**.
- **MIDI**: **CC** o **Nota**, il suo numero (0–127) e il **Canale** MIDI (1–16).
- **OSC**: il percorso, per esempio `/scene/1`.
- **Ingresso DMX**: il **Canale** (1–512).
- **Tastiera**: il tasto, per esempio `Q` o `F9`.
- **«Apprendi il controllo»**: premi e muovi il controllo del dispositivo per compilare tutto quanto sopra.

### Controlla

Ciò che fa la mappatura. I **tasti**:

| Destinazione | Cosa fa |
|---|---|
| Avvia una scena | La scena scelta (o «La scena selezionata»), nel suo gruppo. **«Macro FX su un gruppo…»** ne crea una nuova con una [macro FX](programar.md#macro-fx). |
| Scena N di un gruppo | La scena che si trova in quella posizione del gruppo (**Numero di scena**). |
| Rilascia un gruppo / Scena successiva di un gruppo / Scena precedente di un gruppo | In un gruppo o in «Tutti i gruppi». |
| Blackout, Ferma tutto, Metti tutto in pausa, Tap tempo, Sull’1, BeatGO, GO, Stop | Come i loro tasti (GO e Stop scelgono la modalità, come nella barra superiore: uno dei due è sempre acceso). Il LED di Tap tempo lampeggia al tempo dello show. |
| Ingresso DMX | Mette nelle luci e toglie il [DMX che entra](salidas.md#mescolare-il-dmx-che-entra). Spento se lo show non ha ingressi. |
| Palette | La palette sulle sue fixture o su un gruppo di fixture, con il suo tempo di entrata e di uscita. |
| Mixer: full, blackout, flash, flash esclusivo, full esclusivo, strobo | Nella striscia scelta del mixer. |
| Playback: GO, indietro, pausa / indietro, flash, rilascia, seleziona | Su un playback. |
| Playback: vai a una cue | Salta alla **Cue** indicata (1 è la prima della lista). |
| GO del playback selezionato / Indietro del playback selezionato | Come il GO grande e «Indietro» di Playback. |
| Pagina di playback N / successiva / precedente | Cambia la pagina di playback. |
| Rilascia tutti i playback | Come «Rilascia tutto». |
| Armare gli effetti speciali | Arma o disarma gli [effetti speciali protetti](directo.md#effetti-speciali-protetti). |
| Arresto dello show (tenere premuto 1 s) | Tenuto premuto un secondo, attiva o toglie l'[arresto dello show](directo.md#arresto-dello-show). |
| Recupera ciò che suonava | Per 10 s dopo Ferma tutto o Rilascia gruppi (in «Tutti i gruppi», non in uno solo), riavvia ciò che hanno fermato; dopo una chiusura inattesa, riporta anche ciò che suonava prima della chiusura (il suo LED si accende finché è proposto). |
| Dissolvenza al nero | Abbassa la luce nel suo **Tempo** (3 s per impostazione predefinita; nell'elenco si vede «Dissolvenza al nero — 3 s») e poi attiva il Blackout. |
| Stato del live | Dice che hai visto i problemi della [spia di salute](directo.md#spia-di-salute): il suo pad smette di lampeggiare. Non cambia nient'altro, e le azioni delle cue non lo premono mai. |
| Vai a una scheda | Apre la pagina che scegli sotto, anche se è nascosta nella barra. Vedi [Vai a una scheda](mapeos.md#vai-a-una-scheda). |
| Pagina dello SHOW / Pagina successiva dello SHOW / Pagina precedente dello SHOW | Lo SHOW sullo schermo su quella pagina, anche bloccato. Vedi [Pagina dello SHOW](mapeos.md#pagina-dello-show). |
| Shift: tenendolo premuto, i controlli fanno altro | Finché lo tieni premuto, i controlli fanno le loro mappature **«Con Shift premuto»**. Vedi [Shift e banchi](mapeos.md#shift-e-banchi). |
| Banco: i prossimi 8 gruppi / Banco: le prossime 8 scene | Le mappature che seguono i banchi passano ai prossimi 8; dopo gli ultimi, ai primi. |
| Invia OSC / Invia MIDI | Manda un messaggio a un altro programma, come quello video. Vedi [Inviare OSC e MIDI](mapeos.md#inviare-osc-e-midi). |

I **fader**:

| Destinazione | Cosa muove |
|---|---|
| Grand master | Il GM. |
| Master di un gruppo | Il master di quel gruppo. |
| Velocità dal vivo di un gruppo | La velocità dal vivo delle scene in riproduzione in quel gruppo (×1 al centro). |
| Dimmer dal vivo di una scena / Velocità dal vivo di una scena / Dimensione dal vivo di una scena / Fase dal vivo di una scena | I cursori dal vivo della scena scelta (o «La scena selezionata»). La dimensione (0–200 %, 100 % a metà) e la fase (0–359°) sono quelle dei suoi FX. |
| BPM | Il tempo. |
| Mixer: dimmer, tonalità, saturazione, velocità strobo | Nella striscia scelta. |
| Fader dello SHOW | Un fader dello SHOW intero. |
| Playback: fader | Il fader di un playback. |
| Velocità delle cue (tutte le cuelist) | La [velocità di tutte le cuelist](playbacks.md#velocità-delle-cue): ×0,1 in basso, ×1 a metà, ×10 in alto. |
| Tempo dal vivo di un playback / Tempo dal vivo del playback selezionato | Il [tempo della cue](playbacks.md#tempo-dal-vivo) in dissolvenza. Come fader: a metà, il tempo con cui è partita; in basso ×0,1 e in alto ×10. Come encoder o con pressioni: il 10 % in più o in meno a ogni passo. |

Per i playback si sceglie la **pagina** («Pagina attuale (segue)», che segue la pagina visibile, o una fissa) e il numero di **Playback**. Con **«O una cuelist o una scena, ovunque si trovi»** la mappatura agisce su quella cuelist o scena su qualsiasi playback si trovi. In «vai a una cue» si vede a quale cue porta ora («Ora: cue 3 di Canzone 1»).

### La scena selezionata

In «Avvia una scena», «Dimmer dal vivo di una scena», «Velocità dal vivo di una scena», «Dimensione dal vivo di una scena» e «Fase dal vivo di una scena», l'elenco delle scene inizia con **«La scena selezionata»**. Quella mappatura agisce sull'ultima scena che hai premuto.

- **Selezionano una scena**: premerla in Live, su un tasto dello SHOW, su un controller o sul telefono, e avviarla con «Scena successiva di un gruppo» o «Scena precedente di un gruppo».
- **Non la cambiano**: i fader dello SHOW, i playback, le azioni delle cue e «Prova» in Scene.
- Resta selezionata quando si ferma. Non si salva: quando apri uno show o ne inizi uno nuovo non ce n'è nessuna.
- Sotto l'elenco si vede qual è ora («Ora: Strofa»). Senza nessuna, la mappatura non fa nulla e il suo LED resta spento.
- Un tasto avvia, ferma o fa flash della scena selezionata nel momento in cui lo premi, nel suo gruppo e secondo GO / Stop. Il suo LED mostra lo stato di quella scena.
- Su un fader assoluto si attiva **«Aggancia il fader (senza motore)»**: quando cambia la scena, il livello non salta. Il fader comanda quando raggiunge il livello della nuova scena. Puoi disattivarlo.
- In Live, la scena selezionata ha una barra sottile sul bordo inferiore, mentre una mappatura usa «La scena selezionata» o nella modalità Apprendi.

Esempio: i pad dell'APC avviano scene, e così le selezionano. Una manopola va su «Velocità dal vivo di una scena» › «La scena selezionata». La manopola cambia la velocità dell'ultima scena che hai premuto.

### Vai a una scheda

**«Vai a una scheda»** apre una pagina del programma da un pad, un tasto, OSC o un ingresso DMX, anche se è nascosta nella [barra delle schede](index.md#la-barra-delle-schede). Scegli la scheda sotto **Controlla**. Così qualsiasi scheda può avere un tasto, anche quelle senza tasto F, come [Monitor](monitor.md). E una fila di pad di una APC può fare da barra delle schede.

- Agisce alla pressione e non ha **Comportamento**.
- Non chiede mai la password: se la schermata di quella pagina è bloccata, la pagina non cambia e un avviso lo dice.
- Non fa nulla con lo SHOW bloccato né con una finestra di dialogo o un menu aperti: nessuna pagina cambia dietro di loro.
- Nella modalità Apprendi, con un controllo in sospeso, premere il pad lo apprende e non cambia pagina.
- Il suo LED mostra **«Sullo schermo»** mentre quella pagina è visibile e **«Un'altra pagina»** altrimenti.
- Non si può portare nello SHOW né premere dal telefono o da una cue: il telefono non cambia mai la pagina di questo computer.
- Una mappatura verso una scheda che questa versione non ha (di uno show fatto con una versione più nuova) resta com'è e non fa nulla: l'elenco mostra «(non in questa versione)» e «Controlla» la conta tra le mappature che non fanno più nulla.

Non provato sui controller.

### Pagina dello SHOW

**«Pagina dello SHOW»** mette lo SHOW sullo schermo sulla pagina che scegli sotto **Controlla**. **«Pagina successiva dello SHOW»** e **«Pagina precedente dello SHOW»** vanno alla pagina accanto a quella che lo SHOW ha ora. Così una fila di pad cambia le pagine dello SHOW senza toccare lo schermo, anche nel chiosco.

- Agisce alla pressione e non ha **Comportamento**.
- Funziona anche con lo SHOW bloccato (il chiosco), senza sbloccarlo, e non chiede mai la password.
- Non fa nulla con una finestra di dialogo o un menu aperti. Dopo l'ultima pagina, «successiva» non fa nulla, e prima della prima, «precedente» nemmeno: non ricomincia da capo.
- Segue la sua pagina anche se la sposti o la rinomini. Se la elimini, l'elenco mostra «pagina eliminata», non fa nulla e «Controlla» la conta tra le mappature che non fanno più nulla.
- Nella modalità Apprendi, con un controllo in sospeso, premere il pad lo apprende e non cambia pagina.
- Il suo LED: in «Pagina dello SHOW», **«Sullo schermo»** mentre lo SHOW è visibile su quella pagina e **«Un'altra pagina»** altrimenti; in «successiva» e «precedente», acceso finché c'è una pagina dove andare.
- Non si può portare nello SHOW né premere dal telefono o da una cue.

Non provato sui controller.

### Inviare OSC e MIDI

**«Invia OSC»** e **«Invia MIDI»** mandano un messaggio a un altro programma, come quello video o quello audio, insieme alle luci. Li possono inviare un controllo mappato, un pulsante dello SHOW, una cue nelle sue azioni all'inizio e una scena quando comincia o quando si ferma (in Live, nelle sue proprietà, **«Messaggi…»**).

- **OSC**: l'**indirizzo** (per esempio, `/livello1/clip2`), il **valore**, e l'**IP** e la **porta** dell'altro programma. Nel valore, `1` è un numero intero, `0.5` un decimale e tutto il resto un testo; vuoto, il messaggio parte senza valore. L'IP `127.0.0.1` è questo stesso computer.
- **MIDI**: il **dispositivo**, il **messaggio** (nota, controllo o program change), il **canale**, il **numero** e il **valore**. Il dispositivo ha bisogno del suo ingresso e del suo feedback attivati in **Dispositivi**. Una nota si rilascia da sola subito dopo.
- **«Invia ora»** lo manda, per provarlo.

Un controllo o un pulsante invia quando lo premi; quando lo rilasci non invia nulla. I messaggi di una scena si salvano nello show, ma non si copiano quando la duplichi. Quando recuperi ciò che suonava, i suoi messaggi di avvio partono di nuovo; quando aggiorni una scena che suona, no.

### Inviare il tempo dello show

Un dispositivo MIDI può ricevere il BPM dello show come **clock MIDI**: così il programma video o una drum machine vanno insieme alle luci. In **Dispositivi**, attiva il suo ingresso, il suo feedback e **«Invia il tempo»**. Si salva nello show. I controller che il programma conosce non hanno questa opzione.

- Per un altro programma di questo computer serve una porta MIDI virtuale. In quel programma, scegli la porta come clock in ingresso.
- Quando lo attivi, riceve uno «Start» sul primo tempo della battuta successiva. **«Sull’1»** ne invia un altro in quel momento.
- Se usi il **Tap**, il clock raggiunge il nuovo battito in un paio di tempi, senza salti.

Non provato con un programma video.

### Shift e banchi

Con **Shift**, un pad o un fader può fare due cose. Mappa un tasto del controller su «Shift: tenendolo premuto, i controlli fanno altro». Finché lo tieni premuto:

- I controlli che hanno una mappatura **«Con Shift premuto»** fanno solo quella. Gli altri restano uguali.
- I loro LED mostrano ciò che fanno ora, e i fader con «Aggancia il fader» devono raggiungere di nuovo il loro livello.
- Lasciando un pad si rilascia ciò che ha premuto, anche se hai lasciato prima Shift.

Per apprendere una mappatura con Shift, tieni premuto Shift e muovi il controllo: nella lista si vede come «Shift + …». C'è un solo Shift per tutti i controller.

I **banchi** vanno oltre i primi 8 gruppi e le prime 8 scene. Ogni pressione di «Banco: i prossimi 8 gruppi» o «Banco: le prossime 8 scene» passa al banco successivo, e un avviso dice quale si vede. Cambiano le mappature con **«Segue i banchi»**: nel secondo banco, quella del gruppo 1 è del 9 e quella della scena 3, della 11. Dove non c'è gruppo o scena, il pad si spegne.

Non provato sui controller.

### Comportamento

Nei **tasti**:

- **«Commuta: ogni pressione on / off»**: ogni pressione accende o spegne. Su una scena si chiama **«Premi: secondo GO / Stop»**: la avvia o la ferma secondo GO e Stop della barra superiore.
- **«Flash: finché è premuto»**.
- **«Solo accensione»** / **«Solo spegnimento»**.

I tasti di playback agiscono alla pressione, tranne il flash, e non hanno questa opzione.

In **«Armare gli effetti speciali»**, «Commuta: ogni pressione on / off» arma o disarma, «Solo accensione» arma, «Solo spegnimento» disarma e «Flash: finché è premuto» li tiene armati finché lo tieni premuto. **«Arresto dello show»**, **«Recupera ciò che suonava»** e **«Dissolvenza al nero»** non hanno questa opzione: l'arresto dello show conta quanto tieni premuto e quando rilasci (se il messaggio di rilascio si perde, cambia comunque dopo il secondo, e la volta successiva funziona come sempre); gli altri due agiscono alla pressione. Le azioni delle cue non armano mai gli effetti, né attivano l'arresto dello show, né recuperano, né fanno una dissolvenza al nero.

Il flash di un playback usa l'attacco e la discesa di quel playback (vedi [Proprietà di un playback](playbacks.md#proprietà-di-un-playback)). Con «O una cuelist o una scena, ovunque si trovi» usa quelli del primo playback che la contiene; se non è su nessun playback, è immediato. Con «Commuta», una pressione durante la discesa lo fa risalire.

Nei **fader**:

- **«Assoluto: segue il fader»**.
- **«Incrementale: un passo per pressione»** (per tasti che alzano o abbassano).
- **«Relativo: encoder infinito»** e **«Relativo: encoder, 1 su e 127 giù»** (encoder infiniti).
- **«Da»** … **«a»**: l'intervallo, da 0 a 100 %. **«Inverti»** lo capovolge.
- **«Passo %»** e **«In ciclo»** (incrementale e relativo).
- **«Aggancia il fader (senza motore)»** (assoluto): il fader del controller muove il livello solo dopo averlo raggiunto, senza salti. Con un fader motorizzato non serve. Sul fader A/B di un playback, il primo valore che arriva dice solo dove si trova; poi il fader del controller deve raggiungere quello sullo schermo.

### Feedback

Con MIDI o OSC, **«Feedback»** fa sì che il programma **accenda il tasto del dispositivo** o **muova il suo fader motorizzato**. Viene inviato solo ciò che cambia.

Un fader motorizzato (assoluto) non si muove mentre lo muovi tu. Il programma aspetta che lo lasci fermo per 0,4 s e lo corregge solo se la sua destinazione è finita su un altro valore, per esempio perché qualcos'altro l'ha cambiata. Finché non lo tocchi, lo schermo, un'altra pagina di playback o un altro controllo lo muovono subito. Gli encoder e i tasti non aspettano.

Per i LED dei tasti MIDI:

1. In **«LED di»**, scegli **«Qualsiasi controller (numeri)»** o il tuo controller: **Akai APC mini**, **Akai APC mini mk2**, **Akai APC40 mkII** o **SMC-PAD**.
2. Per **«Acceso»**, **«Spento»**, **«In pausa»** e, nelle scene, **«In dissolvenza»**, scegli il colore tra i campioni (su una APC) o scrivi il valore (0–127) per qualsiasi altro controller.
3. Nei pad RGB, scegli anche come si accendono: **«Tenue»**, **«Pieno»**, **«Pulsante»** o **«Lampeggiante»** sulla APC mini mk2 e sull'SMC-PAD, e **«Fisso»**, **«Pulsante»** o **«Lampeggiante»** sulla APC40 mkII. Pulsante o lampeggiante, il pad alterna il colore e il buio. Se non scegli nulla, «Acceso» si accende in **«Pieno»** (**«Fisso»** sulla APC40 mkII), «Spento» in **«Tenue»** (**«Fisso»** sulla APC40 mkII) e «In dissolvenza» in **«Pulsante»**.

**«In dissolvenza»** (in «Avvia una scena» e «Scena N di un gruppo»): attiva **«Colore proprio durante la dissolvenza»** e il tasto mostra quel colore mentre la scena entra con la sua dissolvenza e mentre esce con la sua. In una cuelist, lo mostra mentre la sua cue fa la dissolvenza. Altrimenti, in entrata il tasto si accende come «Acceso» e in uscita come «Spento». Una scena in pausa o in attesa si accende come «In pausa».

Quando apprendi un pad di una Akai APC: **«Armare gli effetti speciali»** si accende in rosso finché sono armati e resta spento altrimenti (rosso al 100 % sull'APC mini mk2); **«Arresto dello show»**, in rosso finché è attivo e in rosso lampeggiante mentre lo tieni premuto; **«Recupera ciò che suonava»**, in giallo finché si può (pulsante sull'APC mini mk2 e sull'APC40 mkII); **«Dissolvenza al nero»** si accende durante la dissolvenza. I tasti con un solo LED si accendono come sempre (l'arresto dello show lampeggia mentre lo tieni premuto). Non provato sui controller.

**«Stato del live»** ha quattro stati: **«Nuovo errore»**, **«Tutto a posto»**, **«Avviso»** e **«Errore visto»** (questo sempre con il suo colore: non ha interruttore). Quando lo apprendi su un pad di una APC mini mk2 o di una APC40 mkII: magenta lampeggiante con un errore nuovo, magenta con un errore visto, arancione con soli avvisi e spento quando è tutto a posto (un pad verde acceso vuol dire «in esecuzione» nei modelli). Su un pad di una delle due fatto a mano (scegliendolo in **«Controlla»** della mappatura, anche su un pad che controllava altro), se non scegli nulla «Nuovo errore» si accende in **«Lampeggiante»** e «Errore visto» in **«Pieno»** (**«Fisso»** sulla APC40 mkII) con il colore di «Nuovo errore» (o quello di «In dissolvenza», se lo portava da una scena) se non ne scegli un altro; ciò che scegli nelle sue righe prevale. Un pad che controllava altro tiene i suoi colori e il modo in cui si accende «Avviso», a meno che così non sembri «Nuovo errore» o «Errore visto»: allora «Avviso» passa a **«Pulsante»**; se era verde, scegli altri colori, perché un verde acceso vuol dire «in esecuzione». La APC mini di prima generazione non ha altri colori: rosso lampeggiante con un errore nuovo, rosso con uno visto e giallo lampeggiante con gli avvisi; tienilo lontano dal pad di «Armare gli effetti speciali». Su un pad della APC mini di prima generazione fatto a mano, lampeggiare è solo un campione in più (quelli segnati con «~», come «Rosso, lampeggiante»), e su un altro controller solo un numero in più: ogni stato si accende con il campione o il numero che ha, e «Errore visto», senza uno suo, come «Nuovo errore». Premerlo vale come «visto»: i problemi di adesso, anche gli avvisi, risultano visti e il pad smette di lampeggiare; uno nuovo lo fa lampeggiare di nuovo. Il pad di un controller scollegato non può mostrare niente. Non provato sui controller.

I LED del controller si spengono quando chiudi il programma, quando elimini una mappatura o la sposti su un altro controllo, quando apri un altro show o quando disattivi il dispositivo o il suo feedback.

### I colori dello SHOW sui pad

Un pad RGB di una Akai APC (APC mini mk2 o APC40 mkII) che apprendi da un **tasto dello SHOW** si accende del colore di quel tasto: pieno mentre suona, tenue mentre è spento (sulla APC40 mkII, una tonalità più scura dello stesso colore) e pulsante in pausa. Se cambi il colore del tasto, il pad cambia con esso, e se sposti il tasto nella sua sezione, il pad lo segue. Un tasto in **«Flash: finché è premuto»** dà un pad in flash. La APC mini di prima generazione ha solo verde, rosso e giallo: il pad prende il più simile e si spegne quando non suona niente; con un tasto blu, ciano, viola, bianco o grigio tiene i suoi colori. Un tasto senza un colore proprio dà al pad il blu che ha nel tema «Scuro» e sul telefono, anche se usi un altro tema.

I pad che apprendi dai tasti di un **playback** (GO, Pausa/Indietro, Flash) prendono il colore del playback: il suo o, se non ne ha, quello del suo tipo di scena. Seguono il playback che sta in quel posto: se cambi pagina di playback, prendono il colore di quello della nuova pagina; con il posto vuoto restano come erano.

Nell'editor della mappatura, **«Colore del LED»** dice da dove lo prende («Del tasto dello SHOW: Rosso · Principale»):

- **«Cerca nello SHOW»**: i tasti dello SHOW che fanno lo stesso della mappatura, con il loro colore. Scegline uno e il pad prende il suo.
- **«Colori propri»**: toglie il collegamento. Il pad tiene i colori che ha e puoi sceglierli tra i campioni.
- **«Spento»**: **«Il suo colore, tenue»** o **«Scuro»**.

Se il suo tasto non c'è più (per esempio, hai eliminato la sua sezione), il pad prende il colore del tasto che fa lo stesso altrove nello SHOW; se ce ne sono diversi di colori diversi, tiene quelli che aveva finché non ne scegli uno. Ferma tutto, tap e BeatGO non hanno stato: il loro pad si accende tenue e diventa pieno mentre lo tieni premuto. I pad di **«Armare gli effetti speciali»**, **«Arresto dello show»**, **«Recupera ciò che suonava»**, **«Dissolvenza al nero»** e **«Stato del live»** tengono sempre i loro colori; i tasti con un solo LED e i tasti della tastiera non hanno colore.

Per i pad di un controller che ha già delle mappature (per esempio, da «Mappa tutto»), apri **«Mappa tutto»** nella sua riga in «Dispositivi» e scegli **«Prendi i colori dello SHOW»**. Ogni pad che fa lo stesso di un tasto dello SHOW prende il suo colore, e i tasti di un playback senza tasto nello SHOW, quello del playback. Un avviso dice quanti pad hanno preso un colore e quanti fanno lo stesso di tasti di più colori: per questi, scegline uno con «Cerca nello SHOW». I pad che prendono già un colore non cambiano.

Nell'elenco delle mappature, un quadrato mostra il colore con cui si accende ogni pad, con un anello di catena se è quello di un tasto dello SHOW o di un playback. Il collegamento si salva con lo show.

> **Non provato con apparecchi reali:** quanto i colori dei pad somigliano a quelli dello schermo, se il tenue si distingue bene dallo spento, le tonalità scure della APC40 mkII e i tempi dei messaggi MIDI. I colori vengono dalla tabella dei colori di ogni controller.

### Duplicare ed eliminare

**«Duplica»** crea una copia della mappatura (utile per un altro dispositivo o canale) ed **«Elimina»** la cancella. Prima chiede conferma. Nell'elenco, **↑** e **↓** passano da una mappatura all'altra, **Canc** elimina quella selezionata e **«Cerca…»** lo filtra.

## Tastiera

Le mappature da tastiera funzionano in qualsiasi pagina e hanno la precedenza sulle scorciatoie del programma che usano lo stesso tasto. Non scattano mentre scrivi in un campo di testo (in Programma, mentre la riga di comando ha la tastiera) né con Ctrl o Alt premuti. I tasti dello SHOW hanno inoltre il loro tasto della tastiera, che funziona solo nella pagina Show (vedi [Show](show.md#opzioni-di-un-tasto)). Il tasto **Pausa** è quello dell'[arresto dello show](directo.md#arresto-dello-show) (premuto due volte) e non si può apprendere. Se uno show aveva già una mappatura su Pausa, Pausa continua a fare quello che fa quella mappatura e non l'arresto dello show, che resta su un tasto dello SHOW, un pad o il telefono: quando lo apri un avviso lo dice una volta («Questo show mappa il tasto Pausa: …»), la sua riga compare in arancione («Tasto PAUSA (al posto dell’arresto dello show)») e l'editor avvisa sotto il tasto. Eliminala o assegnale un altro tasto per avere l'arresto dello show su Pausa. Una mappatura da tastiera su «Arresto dello show» con un altro tasto si tiene premuta 1 s, come un pad (su un portatile senza Pausa); se il programma perde la tastiera mentre lo tieni premuto (un'altra finestra, un avviso di Windows), il tasto viene rilasciato e non cambia nulla.

## Modelli per Akai APC

**«Mappa tutto»** assegna in un colpo solo un intero controller. Si trova in ogni dispositivo MIDI della scheda «Dispositivi»:

1. Premi **«Mappa tutto»** sul tuo controller.
2. Scegli il modello:
   - **«Akai APC mini → Gruppi»** / **«Akai APC mini mk2 → Gruppi»**
   - **«Akai APC mini → Playback»** / **«Akai APC mini mk2 → Playback»**
   - **«Akai APC40 mkII → Playback»**
   - **«SMC-PAD → Gruppi»** (vedi [L'SMC-PAD via USB](mapeos.md#lsmc-pad-via-usb))
3. Leggi cosa fa ogni controllo e premi **«Mappa»**. Le mappature che aveva quel dispositivo vengono sostituite; se il suo ingresso era spento, viene attivato.

**→ Gruppi** (APC mini e mk2): ogni colonna di pad avvia le scene di un gruppo (verde: in riproduzione; giallo: pronta; spento: non c'è scena). I fader sono i master dei gruppi e l'ultimo il grand master. I tasti sotto i pad rilasciano i gruppi; quelli a destra sono banco dei gruppi, banco delle scene, pausa, tap, BeatGO, precedente, successiva e flash. Con Shift premuto, ogni pad fa il flash della sua scena, ogni fader è la velocità del suo gruppo, e il primo tasto a destra è blackout e l'ultimo, ferma tutto. I fader agganciano il livello.

**→ Playback** (APC mini e mk2): ogni colonna è un playback 1-8 della pagina di playback attuale: il suo fader (aggancia il livello) e, dal basso, GO, Pausa/Indietro, Flash e le sue prime 5 cue (la cue 1 in alto). Il tasto sotto i pad lo rilascia. L'ultimo fader è il grand master; i tasti a destra sono pagina precedente e successiva, GO e Indietro del playback selezionato, blackout (con Shift), tap, BeatGO e ferma tutto (con Shift). Se il fader di un playback è in A/B (vedi [Il fader](playbacks.md#il-fader)), ogni corsa del fader dell'APC è un GO di cui fai la dissolvenza a mano.

**→ Playback** (APC40 mkII): ogni traccia è un playback 1-8 della pagina attuale: il suo fader, GO sul tasto della traccia, Pausa/Indietro su S, Flash sull'armamento di registrazione, seleziona e rilascia, e le sue prime 5 cue sulle clip (verde: in riproduzione; verde pulsante: la successiva; blu tenue: le altre). I tasti di scena vanno alle pagine 1-5, quelli di banco cambiano la pagina e il gruppo, e Play e Record sono GO e Indietro del playback selezionato. Le manopole device sono i fader dei playback 9-16 e le manopole di traccia i master dei primi gruppi.

L'APC mini mk2 passa da solo in modalità Session, e l'APC40 mkII in modalità Ableton: all'avvio del programma, quando apri uno show, quando attivi il suo feedback, quando lo ricolleghi e con «Mappa tutto». In modalità Nota o Batteria, i pad del mk2 non arrivano alle mappature.

> **Consiglio:** dopo «Mappa tutto», ogni controllo compare come una normale mappatura nell'elenco: puoi cambiarne una qualsiasi, o cancellarla, senza toccare le altre.

**I tuoi modelli:** nello stesso menu, **«Salva le sue mappature come modello…»** salva in un file `.dtcmap` le mappature del controller, con i colori dei suoi LED. **«Con un mio modello…»** lo applica a qualsiasi controller, in questo show o in un altro, e sostituisce le mappature di quel dispositivo. Ogni controllo va a ciò che in quello show ha lo stesso nome (la sua scena, il suo gruppo, la sua palette o la sua pagina dello SHOW); i playback vanno per pagina e per numero. Ciò che non c'è resta senza fare nulla, e un avviso dice quante cose mancano. Le mappature dei fader dello SHOW passano solo tra show con le stesse pagine, come due versioni dello stesso show. Usalo su un controller dello stesso modello: ogni modello ha le sue note e i suoi colori.

## L'SMC-PAD via USB

L'**SMC-PAD** (16 pad colorati, 8 manopole e 5 tasti) prende i colori dal programma quando è **collegato via USB**: attivalo in «Dispositivi» con il suo nome, **SMC-PAD** (le altre sue porte, «MIDIIN2 (SMC-PAD)» e «MIDIIN3 (SMC-PAD)», non servono). I suoi pad hanno gli stessi colori di quelli dell'APC mini mk2 e si accendono negli stessi modi, anche con i [colori dello SHOW](mapeos.md#i-colori-dello-show-sui-pad). Le manopole e i tasti si mappano, ma non hanno luce.

- **Via Bluetooth** si mappa allo stesso modo, ma i suoi pad non prendono colori. Se l'avevi già mappato via Bluetooth, collegalo via USB e, nella riga della sua porta Bluetooth, premi **«Usa un altro…»** e scegli **SMC-PAD**: tutte le sue mappature passano all'USB, ora con i colori.
- **«Mappa tutto» › «SMC-PAD → Gruppi»**: ogni colonna di pad avvia le prime 4 scene di un gruppo, dall'alto (verde: in riproduzione; giallo: pronta; spento: non c'è scena): i gruppi 1-4 con PAD BANK acceso e 5-8 con PAD BANK spento. Le manopole sono i master dei gruppi e agganciano il livello. ◀ cambia il banco dei gruppi, ▶ quello delle scene, play è BeatGO, stop è ferma tutto e registra è Shift. Con Shift premuto, i pad avviano le scene 5-8, le manopole sono la velocità dei gruppi, play è tap e stop è blackout.
- **Con PAD BANK spento**, le note dei suoi pad cambiano con l'ottava dell'apparecchio. Il modello usa quella che ha quando lo colleghi.
- **Mentre premi un pad**, l'apparecchio ne cambia la luce da solo; quando lo lasci torna il colore del programma.
- **I suoi colori non si perdono**: il programma non salva niente nella sua memoria. Tornano quando lo disattivi, spegni il suo feedback, chiudi il programma o lo scolleghi.

> **Non provato con apparecchi reali:** su un vero SMC-PAD si sono visti i colori, le luminosità e la pulsazione, con una prova a parte. Resta da usarlo con il programma in uno show, per ore e con un'altra versione dell'apparecchio.

## Monitor

**«Monitor»** mostra i **messaggi in entrata e in uscita**: l'ora, **IN** o **OUT**, il dispositivo (o «Tastiera»), il messaggio e il suo valore. Muovi un controllo di un dispositivo attivato per vedere cosa invia. **«Pulisci»** svuota l'elenco. Lo stesso monitor, con lo stesso elenco, è nella pagina [Monitor](monitor.md#ingressi), accanto all'uscita DMX e a ciò che suona.

Il Monitor mostra come **OUT** i cambi di modalità che il programma invia: «SysEx · modalità Session» sull'APC mini mk2 e «SysEx · modalità Ableton» sull'APC40 mkII.

La spia verde del bersaglio, nella barra superiore, lampeggia a ogni messaggio in arrivo.

## Alt+clic

Fuori dalla modalità Apprendi, **Alt+clic** su un controllo che si può mappare lo porta nello SHOW: vedi [Show](show.md#portare-qualsiasi-controllo-nello-show).
