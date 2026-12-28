# Manuale di DMX Total Control

DMX Total Control è un programma libero per controllare l'illuminazione DMX da un computer con Windows. È pensato per il live: avvii le scene per gruppi, programmi in fretta con il programmatore, gestisci le cuelist con GO nei playback e, se vuoi, costruisci la tua schermata touch (lo SHOW) e la usi anche dal telefono.

Con DMX Total Control puoi:

- Patchare le fixture del tuo impianto con una libreria di migliaia di definizioni, più la Open Fixture Library, GDTF-Share, l'importazione GDTF e le tue fixture.
- Dare dimmer, colore, posizione, gobo e qualsiasi altro canale alle fixture selezionate, con palette, FX e una riga di comando.
- Registrare scene statiche, passi, FX, super scene con timeline e audio, e cuelist con tracking.
- Avviarle in Live per gruppi, nei Playback con GO o dal tuo SHOW.
- Inviare il DMX tramite interfacce DMX USB, Art-Net o sACN, e controllare tutto da MIDI, OSC, ingresso DMX o tastiera.
- Controllare l'impianto prima dello show: uscite, rete, controller, fixture senza la loro definizione, la pianta e altro, con un clic dove si sistema.

Gli show si salvano in file `.qxw`, lo stesso formato che usa QLC+, quindi puoi aprire show fatti con QLC+. QLC+ non legge le cuelist: per portarle in QLC+, salva una copia per QLC+ (vedi [Scene](escenas.md#cuelist-e-qlc)). Se il programma è già aperto e apri uno show da Esplora file (doppio clic sul file), si apre nella stessa finestra, che passa in primo piano (prima ti chiede delle modifiche non salvate). Se si sta ancora aprendo, aspetta fino a circa 30 s; se per allora non risponde, te lo dice in un messaggio e non apre un secondo programma: non ce ne sono mai due insieme che inviano alla stessa interfaccia. Se non può scrivere nella sua cartella dei dati, il messaggio lo dice.

## Come aprire questo manuale

Premi **F12** o il tasto **«?»** della barra superiore. Il manuale si apre sul lato destro della finestra, alla pagina che spiega la pagina in cui ti trovi: se sei in Programma, si apre su [Programma](programar.md). I link portano ad altre pagine del manuale; dal pannello puoi tornare alla pagina precedente o a questo «Indice». Si apre anche da Opzioni › Aiuto › **«Apri il manuale»**.

## La guida e gli show di esempio

- **La guida ai primi passi**: una scheda in basso a destra che ti accompagna tra le pagine in cinque passi (le fixture, un look, una scena, Live e i playback). Compare la prima volta che apri il programma; dopo, in Opzioni › Aiuto › **«Avvia la guida»**. Le pagine si possono usare mentre è aperta. Vedi [Primi passi](primeros-pasos.md).
- **Gli show di esempio**: show già pronti da aprire per fare prove. Si trovano nella freccia **▾** accanto ad «Apri», in **«Esempi»**:
  - **Primeros pasos**: lo show di prova della guida, con 4 PAR, 2 teste mobili e il gruppo «Mis escenas» vuoto.
  - **Bolo pequeño**: PAR davanti e dietro, strobo e macchina del fumo. Colori, effetti e generali in tre gruppi, e una pagina dello SHOW fatta con essi.
  - **Concierto con cabezas móviles**: palette di colore e di posizione, un cerchio a specchio e una canzone come cuelist nei playback.
  - **Sala con playbacks**: una cuelist per canzone nella prima pagina di playback e uno SHOW con quei playback.

Gli esempi si aprono come qualsiasi show: se salvi delle modifiche, usa «Salva come…» per lasciare l'esempio com'era.

## La finestra del programma

La finestra ha tre parti: la barra superiore, la barra laterale con le pagine e la pagina che stai usando.

### Le pagine

| Pagina | Tasto | A cosa serve |
|---|---|---|
| Live | F1 | Avviare le scene per gruppi e usare il mixer |
| Show | F2 | La tua schermata dello show: tasti, fader, manopole, gruppi, orologio… |
| Playback | F10 | Fader con GO, pausa e flash per cuelist e scene |
| Programma | F3 | Selezionare fixture, dare loro valori, FX e palette, e registrare |
| Scene | F4 | Creare e modificare scene, effetti, super scene e cuelist |
| Patch | F5 | Le fixture dell'impianto, i loro indirizzi, gruppi e pianta 2D |
| Fixture | F6 | Creare le tue definizioni di fixture |
| Uscite | F7 | Universi e interfacce DMX |
| Mappature | F8 | Controller MIDI, OSC, ingresso DMX e tastiera |
| Monitor | — | Ciò che esce in DMX, ciò che entra e ciò che suona |
| Pianta | — | La pianta di Programma a pagina intera, con i gruppi |
| Opzioni | F9 | Impostazioni del programma, libreria di fixture e aggiornamenti |

**F11** porta la finestra a schermo intero o la riporta alla sua dimensione. Se una pagina è bloccata, nella barra laterale ha un lucchetto e quando la apri viene chiesta la password, se c'è (vedi [Opzioni](opciones.md#show-e-blocco)).

In fondo alla barra laterale ci sono la versione del programma e la **CPU** che usa («CPU 12 %», di tutti i core del computer insieme). Dal 70 % diventa arancione, e dal 90 %, rossa: l'uscita può perdere il ritmo. Chiudi altri programmi o ferma alcuni effetti. Con il mouse sopra dice anche quanto usa tutto il computer. La [spia di salute](directo.md#spia-di-salute) avvisa quando la CPU resta alta o i fotogrammi arrivano in ritardo, anche con lo SHOW bloccato, quando la barra laterale non si vede.

### La barra delle schede

Le schede della barra laterale si possono ordinare e nascondere su ogni computer. Fai clic destro sulla barra, o tieni premuta una scheda, per aprire il suo menu: **Nascondi**, **Sposta su**, **Sposta giù**, le **Schede nascoste** (per aprirne una senza metterla nella barra), **Aggiungi scheda**, **Personalizza la barra…** e **Ripristina la barra** (le schede come all'installazione del programma). **Personalizza la barra** (anche in [Opzioni](opciones.md#generale)) mostra tutte le pagine in ordine, ognuna con le sue frecce e l'interruttore **Nella barra**. Le modifiche si vedono subito e si salvano su questo computer, non nello show. Le schede cambiano ordine solo con le frecce o con Sposta su e Sposta giù, mai trascinandole.

- **Opzioni** non si nasconde mai: è la via per tornare a questo elenco.
- Nascondere non è bloccare: una pagina nascosta si apre ancora con il suo tasto F, un link di «Controlla» o una mappatura [«Vai a una scheda»](mapeos.md#vai-a-una-scheda), e ciò che è mappato funziona ancora. Mentre è sullo schermo, la sua scheda appare attenuata in fondo alla barra, e il suo menu ha **Rimetti nella barra**. Per proteggerla, blocca la sua schermata.
- **Pagine dello SHOW nella barra**: una pagina dello [SHOW](show.md#pagine) può avere una scheda tutta sua. Fissala con il clic destro sul suo nome › **«Fissa nella barra delle schede»**, o da **Aggiungi scheda › Pagine dello SHOW**. Le loro schede stanno insieme in fondo, dopo quelle del programma, e si salvano con lo show, non su questo computer: così le schede di sempre non cambiano posto da uno show all'altro. **Sposta su** e **Sposta giù** le ordinano tra loro; **Togli dalla barra** toglie la sua scheda, e la pagina resta nello SHOW. In **Personalizza la barra** appaiono a parte, sotto «Pagine dello SHOW».
- La scheda **Show** (e **F2**) apre lo SHOW su una pagina che non è fissata: quella visibile, o l'ultima di esse che hai visto (se sono tutte fissate, lo SHOW così com'è). Mentre è visibile una pagina fissata, si accende la sua scheda e non quella di Show.
- **Aggiungi scheda › Nuova pagina dello SHOW** crea una pagina, la fissa nella barra e la apre: **«Pagina vuota»** (per costruirla nella modalità modifica), **«Direttore di scena»** (l'orologio, un conto alla rovescia, note e ciò che suona), **«Effetti speciali»** (armarli, l'arresto dello show e la dissolvenza al nero, e un tasto flash per ogni scena che attiva un effetto protetto), **«Mixer»** (il mixer dal vivo, il grand master e i master dei gruppi) o **«Palette»** (le palette in tasti grandi con i gruppi di fixture sopra, per metterle e toglierle dal vivo; vedi [Palette](show.md#palette)).
- Con il Setup bloccato, cambiare la barra (nascondere, aggiungere, spostare, personalizzare o ripristinare) chiede la password. Fissare, togliere o spostare una pagina dello SHOW, o crearne una, cambia lo show: chiede la password anche con la Modifica dello SHOW bloccata.
- **Ctrl+1** fino a **Ctrl+9** aprono dalla prima alla nona scheda della barra, nel suo ordine, anche quelle delle pagine dello SHOW. I tasti F aprono sempre la loro pagina, ovunque sia la sua scheda.
- Se le schede non ci stanno, la barra scorre con la rotella o con il dito. Quando si muove da sola (hai aperto una pagina con un tasto, un link o una mappatura, o le sue schede sono cambiate), ignora i tocchi per mezzo secondo.
- Le pagine nuove che porta un aggiornamento arrivano nascoste, segnate «Nuova» nel menu e in Personalizza la barra, come [Monitor](monitor.md) e [Pianta](programar.md).

### La barra superiore

![La barra superiore con la spia di salute: tutto a posto, e un errore](../img/piloto.png)

Da sinistra a destra:

- **La spia di salute**: l'icona del programma ha un punto verde finché tutto va bene. Se qualcosa non va, il nome del programma viene sostituito da ciò che succede, in arancione (un avviso) o su sfondo rosso (un errore), anche con lo SHOW bloccato. Cliccala per vedere l'elenco e aprire la pagina dove si risolve (vedi [Spia di salute](directo.md#spia-di-salute)).
- **Lo show**: il suo nome. Un punto **●** davanti avvisa che ci sono modifiche non salvate; se il salvataggio automatico è attivo, si vede anche l'ora dell'ultima copia di recupero («copia di recupero…»). Con la [seconda copia](opciones.md#seconda-copia), **«· senza seconda copia»** in arancione dice che l'ultimo Salva non è ancora nella sua cartella (la chiavetta non è inserita); lo dice anche la spia.
- **File**: «Nuovo show (Ctrl+N)», «Apri (Ctrl+O)», la freccia **▾** con gli show recenti, le versioni precedenti dello show, le copie di recupero e gli «Esempi», «Salva (Ctrl+S)» e «Salva come…» (Ctrl+Maiusc+S).
- **Il cubo**: il [visualizzatore 3D](opciones.md#visualizzatore-3d), solo se è su questo computer (non con lo SHOW bloccato). Lo apre con questo show e gli invia l'uscita DMX; collegato, è evidenziato.
- **Ritmo**: **«GO»** e **«Stop»** cambiano ciò che fanno i tasti delle scene (in Live, nello SHOW, nelle mappature e sul telefono). Con **GO** acceso, premere una scena la avvia e le pressioni successive ne battono il ritmo, senza mai fermarla; con **Stop** acceso, premere una scena la ferma. Uno dei due è sempre acceso, e il programma parte in **GO** ([Live](directo.md#ritmo-di-una-scena-a-passi)). Ogni tasto di una scena a passi, di una cuelist o di un FX in «BPM dello show» in riproduzione (in Live, nello SHOW, nei playback e sul telefono) contiene una **barra divisa in due** che accende un lato e poi l'altro a ogni passo (in un FX, a ogni battito): così vedi il ritmo di ciascuna. Poi **«BeatGO»** (divisione successiva delle scene guidate da BeatGO, anche con il tasto G) e **«Impulso»**, che ascolta l'ingresso audio del computer (si sceglie in [Opzioni](opciones.md#audio)): ogni picco che supera la linea del misuratore fa avanzare le scene guidate da Impulso. Trascina la linea del misuratore per cambiare la soglia. Il tempo dello show, quello degli FX e delle scene in modalità BPM, si cambia con un fader o una manopola di BPM dello [SHOW](show.md) o con le [mappature](mapeos.md).
- **Il lucchetto**: blocca le schermate perché niente cambi per errore (vedi [Opzioni](opciones.md#show-e-blocco)).
- **Lo scudo**: la [Modalità show](directo.md#modalità-show). Attiva (arancione), chiudere il programma o aprire un altro show chiede di tenere premuto un tasto.
- **Il bersaglio**: la modalità Apprendi, per assegnare controlli MIDI, OSC o tasti (vedi [Mappature](mapeos.md#modalità-apprendi)). La sua spia verde lampeggia a ogni messaggio in arrivo.
- **«N in esecuzione»**: quante scene ed effetti sono in riproduzione.
- **GM**: il grand master. Sotto il 100 % diventa arancione. Con fixture che ne sono protette, un'**ancora** accanto (vedi [Master](directo.md#master)).
- **«Arma effetti»**: solo se lo show ha effetti speciali protetti (CO2, fiamme, scintille, coriandoli). Li arma o li disarma; la sua freccia **▾** mostra le ultime attivazioni (vedi [Live](directo.md#effetti-speciali-protetti)).
- **«Blackout»** (Ctrl+B): manda tutto al buio finché è acceso. Disarma anche gli effetti speciali.
- **«Ferma tutto»** (Esc): ferma tutto ciò che è in riproduzione. Il programmatore non viene svuotato. Le scene che un fader dello SHOW alzato trattiene continuano: solo abbassare quel fader le ferma. Disarma anche gli effetti speciali, e per 10 s si può [recuperare ciò che suonava](directo.md#recupera-ciò-che-suonava).
- **«?»**: apre questo manuale (F12).

In una finestra stretta o su uno schermo piccolo, la barra si compatta: il nome dello show viene accorciato (e ciò che dice la spia di salute, che con lo SHOW bloccato occupa anche il posto dei pulsanti dei file: con il mouse sopra si legge intero), «Salva come…» resta come icona, «N in esecuzione» si riduce al numero e, nelle più strette, «Blackout» e «Ferma tutto» restano solo con la loro icona (con effetti speciali nello show, anche «Arma effetti», sotto i 1450 px di larghezza). Passa il mouse sopra un'icona per vedere cos'è. Se tutto appare piccolo o grande, cambia la **Dimensione dell'interfaccia** in [Opzioni](opciones.md#generale).

Quando chiudi il programma, o apri o crei un altro show, se ci sono modifiche non salvate viene chiesto «Salvare le modifiche?» con «Annulla», «Non salvare» e «Salva»; con la [Modalità show](directo.md#modalità-show) attiva, prima bisogna tenere premuto un tasto. Alla chiusura, il programma disarma gli effetti speciali, rilascia i canali parcheggiati, ferma tutte le scene, i playback e il programmatore, e lascia che le uscite inviino il palco a riposo: molti apparecchi restano con l'ultima cosa che hanno ricevuto.

Se lo show che apri usa file che mancano (i suoi suoni, video o immagini; per esempio, uno show portato da un altro computer), compare un avviso con l'elenco. Lo show funziona senza di loro. Con **«Cerca in una cartella…»** scegli la cartella dove si trovano: vengono cercati per nome, anche nelle sottocartelle, e lo show passa a usarli (salvalo per mantenerlo così).

Le definizioni delle fixture viaggiano dentro lo show: uno show portato da un altro computer ha le sue fixture anche se la tua libreria non le ha. Se ne manca qualcuna (uno show salvato con una versione precedente o con QLC+), un avviso lo dice all'apertura dello show (quello del [controllo dell'impianto](patch.md#controllare-limpianto), se sono fixture di più canali), e nel Patch l'etichetta **«Definizioni mancanti»** le mostra (vedi [Fixture](fixtures.md#le-fixture-viaggiano-con-lo-show)).

> **Consiglio:** se il programma si è chiuso in modo inatteso, quando lo riapri dice come si è chiuso e ti propone **«Tornare a ciò che suonava»** e le modifiche non salvate; il palco resta a riposo finché non scegli (vedi [Dopo una chiusura inattesa](directo.md#dopo-una-chiusura-inattesa)).

## Com'è organizzato questo manuale

Inizia da **Primi passi** se è la prima volta. Le altre pagine spiegano ogni pagina del programma e si possono leggere in qualsiasi ordine.

1. [Primi passi](primeros-pasos.md): una prima sessione completa, dal patch al salvataggio dello show.
2. [Live](directo.md): gruppi, esclusivo o mix, dissolvenza incrociata, master, rilasci, flash, mixer e la sicurezza durante lo show (Modalità show, effetti speciali protetti, arresto dello show, recupera ciò che suonava e dissolvenza al nero).
3. [Show](show.md): la schermata touch, le sue sezioni, tasti, fader, manopole, ruota dei colori, griglia XY, modifica e blocco.
4. [Playback](playbacks.md): pagine di playback, GO, Pausa/Indietro, Flash, livelli, registrare su un playback e controller APC.
5. [Programma](programar.md): selezione, gruppi, pianta 2D, dimmer, colore, posizione, funzioni, fader, palette, FX, ventaglio, cieco, evidenziare e localizzare, riga di comando, registrare e aggiornare.
6. [Scene](escenas.md): tutti i tipi di scena, super scene, cuelist con tracking, cartelle, importare ed esportare.
7. [Patch](patch.md): aggiungere fixture, indirizzi, universi, numeri, gruppi di fixture, pianta 2D, limiti, matrici LED, importare da un altro show, effetti speciali protetti, parcheggio dei canali e controllo dell'impianto.
8. [Fixture](fixtures.md): la libreria, le fixture che viaggiano con lo show, il creatore di fixture, la Open Fixture Library, GDTF-Share, GDTF e le tue fixture.
9. [Uscite](salidas.md): universi, interfacce DMX USB, Art-Net e sACN, e il monitor dei livelli DMX.
10. [Mappature](mapeos.md): MIDI, OSC, ingresso DMX e tastiera, la modalità Apprendi e i modelli per Akai APC e SMC-PAD.
11. [Monitor](monitor.md): i livelli DMX in uscita con i nomi delle fixture e i canali parcheggiati, ciò che suona e ciò che entra dai controller.
12. [Opzioni](opciones.md): lingua, tema, dimensione, avvio, blocco, sicurezza durante lo show, salvataggio automatico e chiusure impreviste, versioni e seconda copia, priorità, controllo remoto, libreria, aggiornamenti.
13. [Controllo remoto](remoto.md): lo SHOW sul telefono o sul tablet.
14. [Scorciatoie da tastiera](atajos.md): tutti i tasti e le combinazioni.

## Parole che vedrai spesso

- **Fixture**: ogni apparecchio luminoso patchato (un PAR, una testa mobile, una striscia LED…).
- **Universo**: 512 canali DMX. Ogni universo esce da un'interfaccia.
- **Programmatore**: dove dai valori alle fixture selezionate. Ciò che è nel programmatore prevale su tutto finché non lo svuoti.
- **Scena**: ciò che registri per riprodurlo dopo. Ce ne sono di vari tipi: statica, passi, FX, super scena, cuelist… (vedi [Scene](escenas.md)).
- **Gruppo**: una colonna di scene in Live. In un gruppo esclusivo è attiva una sola scena alla volta.
- **Gruppo di fixture**: un insieme di fixture da selezionare in un colpo solo (si creano in [Patch](patch.md#gruppi-di-fixture)).
- **Cuelist**: un elenco di cue che avanzano con GO. Ogni cue salva solo ciò che cambia.
- **Playback**: un fader con i suoi tasti (GO, Pausa/Indietro, Flash) che riproduce una cuelist o una scena.
- **Palette**: un valore salvato (un colore, una posizione…) che le scene seguono per riferimento: se cambi la palette, cambiano le scene che la usano.
- **Priorità**: da 0 a 10. Se due scene controllano lo stesso canale, vince quella con priorità più alta.
- **SHOW**: la schermata operativa che costruisci tu.
- **Effetto speciale protetto**: una macchina di CO2, di fiamme, di scintille o di coriandoli che si attiva solo con gli effetti armati (vedi [Live](directo.md#effetti-speciali-protetti)).
- **Parcheggiare**: tenere dei canali a un valore fisso in uscita, sopra tutto il resto (vedi [Patch](patch.md#parcheggiare-i-canali)).
