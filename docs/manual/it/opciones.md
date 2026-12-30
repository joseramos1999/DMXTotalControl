# Opzioni

![La pagina Opzioni](../img/opciones.png)

**Opzioni** (F9) raccoglie le impostazioni del programma. A sinistra ci sono le impostazioni generali, l'avvio, il blocco, la sicurezza durante lo show, il salvataggio automatico e le chiusure impreviste, le versioni e la seconda copia, la riproduzione e l'audio; a destra, il controllo remoto, la libreria di fixture, gli aggiornamenti, l'aiuto e «Informazioni». I tasti in alto portano a ogni sezione.

Le impostazioni di questa pagina sono del computer, non dello show: valgono per tutti gli show che apri. Solo l'arresto dello show (in [Sicurezza durante lo show](opciones.md#arresto-dello-show)) si salva con lo show.

## Generale

- **Lingua**: «Lingua del sistema», Español, English, Português, Français, Italiano o Deutsch. Si applica al prossimo avvio del programma.
- **Tema**: **Scuro**, **Chiaro**, **Alto contrasto** o **Notte (attenuato)**. Cambia subito. Chiaro, per sale illuminate; Alto contrasto, per leggere da lontano; Notte, molto scuro e in rosso, per una regia al buio senza abbagliarti. Il [controllo remoto](remoto.md) segue lo stesso tema.
- **Dimensione dell'interfaccia**: dall'80 % al 150 %, più piccola per i portatili piccoli e più grande per gli schermi touch. Si applica al prossimo avvio del programma.
- **Apri l'ultimo show all'avvio**.
- **Pagina all'avvio**: la pagina che si apre all'avvio, una delle schede o **L'ultima che ho usato**. Dopo una chiusura inaspettata si apre sempre Live, e anche se la schermata di quella pagina è bloccata (all'avvio la password non viene mai chiesta). Non conta se lo SHOW si apre a schermo intero all'avvio.
- **Barra delle schede**: **Personalizza…** sceglie quali schede sono nella barra laterale e in quale ordine, su questo computer. Vedi [La barra delle schede](index.md#la-barra-delle-schede).
- **Controlla l'impianto all'apertura di uno show** (attivo): qualche secondo dopo l'apertura di uno show, se il [controllo dell'impianto](patch.md#controllare-limpianto) trova qualcosa di grave, una barra lo dice nelle pagine di allestimento (nello SHOW, in Live e con lo SHOW bloccato, un messaggio). Disattivato, non avvisa e le fixture senza la loro definizione si segnalano a parte (quelle di un canale, sempre a parte); «Controlla» continua a contare.

> **Consiglio:** il tema Chiaro va meglio nelle prove di giorno o all'aperto; Alto contrasto, quando c'è molta luce intorno allo schermo.

## SHOW e blocco

- **Apri lo SHOW a schermo intero all'avvio**: per installazioni e chioschi. Il programma si avvia nella pagina Show a schermo intero.
- **…e bloccato**: inoltre si avvia bloccato: solo lo SHOW, senza navigazione. Per uscire, tieni premuto il tasto del lucchetto (con la password, se c'è). Vedi [Show](show.md#schermo-intero-e-blocco).
- **Blocca schermate**: **«Blocca…»** / **«Sblocca…»**. È lo stesso del lucchetto della barra superiore.

### Bloccare le schermate

Il blocco evita che qualcosa cambi per errore durante lo show. Live e lo SHOW continuano a funzionare, e i playback restano in riproduzione.

1. Premi il **lucchetto** della barra superiore (o «Blocca…» qui).
2. Scegli cosa bloccare:
   - **Setup**: Patch, Fixture, Uscite, Mappature e Opzioni. Non si può nemmeno aprire o creare un altro show.
   - **Programmazione**: Programma e Scene. In Playback non si può registrare, aggiornare né assegnare.
   - **Modifica dello SHOW**: le pagine dello SHOW si usano, non si modificano.
3. Se vuoi, scrivi una **password** (è facoltativa).
4. Premi **«Blocca»**.

Le pagine bloccate hanno un lucchetto nella barra laterale. Quando ne apri una, viene chiesta la password (se c'è) e si sblocca tutto. Per sbloccare, premi il lucchetto della barra superiore. **«Rimuovi la password»** si trova nella stessa finestra, al momento del blocco.

## Sicurezza durante lo show

Ciò che protegge lo show durante il live (vedi [Sicurezza durante lo show](directo.md#sicurezza-durante-lo-show)):

- **Tenere sveglio il computer** (attivo per impostazione predefinita): mentre il programma è aperto, Windows non sospende il computer né spegne lo schermo. Quando chiudi il programma, o disattivi questa opzione, Windows torna a farlo come sempre. Non cambia niente nelle impostazioni di Windows.
- **Modalità show** (disattivata per impostazione predefinita): chiudere il programma o aprire un altro show chiede di tenere premuto un tasto. Bloccare lo SHOW la attiva; sbloccarlo non la disattiva. Anche lo scudo della barra superiore la attiva e la disattiva (vedi [Modalità show](directo.md#modalità-show)).
- **Ferma tutto con dissolvenza**: da 0 a 5 s (0 per impostazione predefinita: subito, come sempre). Le funzioni scendono in quel tempo; Esc due volte, subito. Per 10 secondi, Ctrl+Z recupera ciò che ha fermato (vedi [Ferma tutto con dissolvenza](directo.md#ferma-tutto-con-dissolvenza)).
- **Disarma gli effetti non usati dopo**: da 0 a 120 minuti senza attivazioni (10 per impostazione predefinita; 0, «Mai»). Mai mentre uno si attiva (vedi [Effetti speciali protetti](directo.md#effetti-speciali-protetti)).
- **A batteria** e **La sospensione selettiva USB è attiva** compaiono solo quando succede. La prima dice quanta batteria resta; la seconda ha **«Come disattivarla»**, che apre la sezione [Sospensione selettiva USB](opciones.md#sospensione-selettiva-usb), più sotto.

### Arresto dello show

Cosa illumina l'[arresto dello show](directo.md#arresto-dello-show) e a che livello. Questo sì si salva con lo show, nella sua sezione di DMX Total Control (QLC+ non lo legge).

- **Fixture**: **«Tutte le luci»** (predefinito) o **«Questi gruppi…»**, che apre l'elenco dei gruppi di fixture dello show per spuntarli («Gruppi che l’arresto dello show illumina»). Senza nessuno spuntato, tutte le luci. Un gruppo eliminato si toglie da solo. Dei gruppi scelti si illuminano solo le luci: mai il loro fumo, i loro hazer, i loro strobo e i loro laser.
- **Livello**: da 0 a 100 % (100 per impostazione predefinita).

Si illuminano le teste mobili, gli scanner, i PAR e i wash, le barre LED, i blinder e i dimmer. Un dimmer generico (Generic › Generic Dimmer) solo quando il suo nome dice che è una luce (PAR, FRESNEL, DIMMER, BLINDER, PROIETTORE, SAGOMATORE, FARO, LUCE, CONTRA, SPOT, PC, SALA, PLATEA…) o la sua icona nella pianta è quella di una luce. Quelli che si chiamano VIDEO, TRIGGER, RELÈ, MOTORE, SCHERMO, KABUKI, SIPARIO… restano come sono, anche dentro un gruppo scelto; un PIRO… è un effetto speciale protetto e si spegne. Per illuminarne uno, dagli un'icona di luce in Patch › «Aspetto» › «Icona». I dimmer della libreria si illuminano come sempre.

<a id="usb-selective-suspend"></a>

### Sospensione selettiva USB

Windows può sospendere una porta USB che gli sembra inattiva per risparmiare energia, e con essa l'interfaccia DMX: l'uscita si ferma in pieno show. È un'impostazione della combinazione per il risparmio di energia di Windows. Il programma la legge soltanto all'avvio (e lo avvisa con una barra blu e in questa pagina): non la cambia mai. Per disattivarla:

1. Apri il **Pannello di controllo** › **Hardware e suoni** › **Opzioni risparmio energia**.
2. Accanto alla combinazione che usi, fai clic su **«Modifica impostazioni combinazione»** e poi su **«Cambia impostazioni avanzate risparmio energia»**.
3. Apri **«Impostazioni USB»** › **«Impostazione sospensione selettiva USB»** e scegli **«Disattivato»** per **«Alimentazione a batteria»** e per **«Alimentazione da rete»** (senza batteria c'è un solo valore).
4. Fai clic su **«OK»**.

Se l'interfaccia continua a fermarsi, apri **Gestione dispositivi** e, nelle proprietà di ogni **«Hub principale USB»**, nella scheda **«Risparmio energia»**, togli la spunta da **«Consenti al computer di spegnere il dispositivo per risparmiare energia»**. I nomi possono cambiare un po' secondo la versione di Windows.

> **Non provato con apparecchi reali:** i cambi di batteria e di alimentazione, la percentuale della batteria, l'effetto reale di tenere sveglio il computer e la lettura della sospensione selettiva USB.

## Salvataggio automatico e chiusure impreviste

- **Salva una copia di recupero**, **Ogni (minuti)**: da 1 a 60.
- **Riaprire il programma dopo un errore** (attivo): dopo un errore, il programma si riapre da solo in pochi secondi, a riposo, e chiede; non dopo una sessione di meno di 60 s né due volte in 10 minuti (vedi [Dopo una chiusura inattesa](directo.md#dopo-una-chiusura-inattesa)).

Il salvataggio automatico non tocca il file dello show: ogni pochi minuti, se ci sono modifiche non salvate, salva a parte una copia di recupero, e il punto **●** resta. Solo **Salva** scrive il file; la versione che c'era prima del primo salvataggio di ogni sessione si conserva come `.bak`. Inoltre, ogni Salva conserva il file che sostituisce nella cartella «Versioni» (vedi [Versioni precedenti](opciones.md#versioni-precedenti)). La copia si cancella quando salvi, quando chiudi (salvando o no) e quando apri un altro show. Se il programma si chiude in modo inatteso, quando lo riapri ti propone ciò che suonava e la copia in un solo avviso («Il programma si è chiuso di colpo», con «Recupera anche le modifiche non salvate»), o solo la copia se non suonava niente («Recuperare lo show non salvato?»): recuperandola si apre quello show con le sue modifiche, ancora non salvate; salvalo per conservarle. Una copia che non usi non si cancella: viene messa da parte, in «Copie di recupero» (la freccia **▾** accanto ad «Apri»), finché non salvi di nuovo il suo show o per 30 giorni. «Scarta», in «Recuperare lo show non salvato?», la cancella. Nella barra superiore si vede l'ora dell'ultima copia («copia di recupero…»); se non riesce (un disco pieno), compare un avviso in rosso, e la [spia di salute](directo.md#spia-di-salute) lo ricorda in arancione fino alla prossima copia buona o finché non salvi. «Apri Opzioni», nel suo elenco, ti porta a questa sezione, che lo dice anche lei.

## Versioni e seconda copia

Oltre al salvataggio automatico, altre due protezioni del file dello show: le versioni precedenti, accanto allo show, e una seconda copia in un'altra cartella (una chiavetta USB o il portatile di riserva).

### Versioni precedenti

Ogni **Salva** conserva il file dello show che sostituisce, così com'era, in una cartella **«Versioni»** accanto allo show, con la data e l'ora in cui quel file è stato salvato: `Versioni\EDC 2026-11-21 23.15.07.qxw`. Lo stesso vale per salvare sopra un altro file con «Salva come…» (quello che c'era si conserva, nella sua cartella), per la copia per QLC+ sopra un file e per «Torna a questa versione». Se non è cambiato niente, non c'è versione; il salvataggio automatico, le importazioni e le copie di recupero non fanno versioni. La cartella prende il nome nella lingua del programma quando viene creata (Versiones, Versions, Versões, Versioni, Versionen) e si leggono tutte. Il `.bak` resta come sempre.

- **Conserva le versioni precedenti** (attivo per impostazione predefinita). Disattivato, non si fanno versioni nuove, ma quelle che ci sono si vedono e si aprono ancora.
- **Conserva le più recenti**: da 5 a 100 (20 per impostazione predefinita), e **…e la più recente di ogni giorno, per (giorni)**: da 0 a 365 (30 per impostazione predefinita; 0, solo le più recenti). Al massimo 50 per show, o il numero sopra se è più alto. Quelle in più si tolgono al salvataggio e vanno nel Cestino (se l'unità non ce l'ha, si cancellano). Se abbassi i numeri, un avviso dice quante ne toglierà il prossimo Salva («Al prossimo Salva verranno tolte 6 versioni di «EDC»»).

Le versioni sono nella freccia **▾** accanto ad «Apri», in **«Versioni precedenti»**, la più recente in alto: «Oggi 18:40», «Ieri 23:15», «gio 19 nov · 21:02», con «· 1.1.0» se l'ha salvata un'altra versione del programma, e un segno su quella aperta; in cima, prima dell'elenco, **«Apri la cartella delle versioni»**. Senza versioni (uno show senza titolo o non ancora salvato due volte), la voce è spenta (e, con le versioni disattivate, lo dice). Aprirne una sostituisce lo show aperto come «Apri» (prima chiede se salvare le modifiche e, con la Modalità show, di tenere premuto un tasto): si apre senza titolo, come «EDC (versione 2026-11-21 23.15)», con i suoni, i video e le immagini della cartella dello show, e il file dello show non si tocca. Una barra blu lo dice nelle pagine di allestimento (tutte tranne Live e lo SHOW), con **«Torna a questa versione»** (chiede prima; lo show che c'era diventa una versione, anche con le versioni disattivate; se non è più nella sua cartella, la versione viene salvata lì con il suo nome), **«Salva come…»** (nella cartella dello show, con quel nome) e **«Apri lo show attuale»**. In Live, nello SHOW e con lo SHOW bloccato la barra non c'è, perché sposterebbe i pulsanti sotto la mano: un avviso lo dice una volta all'apertura, con dove sono i suoi pulsanti, e la barra compare quando passi a una pagina di allestimento. Un file di una cartella di versioni si apre sempre così, anche da Esplora file, e non ci si salva mai sopra. Per recuperare solo una scena cancellata, importala dalla versione (vedi [Patch](patch.md#importare-da-un-altro-show)).

### Seconda copia

Con **«Copia anche in un'altra cartella»**, ogni **Salva** copia lo show anche in un'altra cartella: una chiavetta USB o una cartella condivisa del portatile di riserva. È una copia a senso unico: ciò che cambia lì non torna mai su questo computer, e le versioni precedenti restano qui. Lo show va in una cartella con il nome della cartella dello show (`E:\DTC\DMXTotalControl\EDC.qxw`; «Shows» per uno show nella radice di un'unità), così i suoni e i video restano al loro posto sull'altro computer. Le fixture viaggiano dentro il file dello show. Le copie non entrano mai negli show recenti.

- **Copia anche in un'altra cartella** (disattivato per impostazione predefinita) e **Cartella della copia**, con **«Scegli…»**: una cartella per tutti gli show. Si vede con il nome della sua unità: «E:\DTC («KINGSTON»)». Non si può scegliere la cartella dello show aperto (né una al suo interno) né una cartella di versioni.
- **Copia anche suoni, video e immagini** (attivo per impostazione predefinita): quelli dentro la cartella dello show, solo se lì mancano o sono cambiati. Quelli fuori non vengono copiati, e sotto si dice quanti e quali («1 file dello show è fuori dalla sua cartella e non viene copiato: Outro.wav»). Lo SHOW conserva le sue immagini con il percorso completo: non si vedranno su un altro computer se la cartella cambia (sotto ci sono i nomi).
- Sotto, come va: «Ultima copia: «EDC» alle 19:09», «Copia di «EDC» · Intro.wav (42 %)», in arancione la cartella che non c'è o non risponde, in rosso un errore (l'unità piena, protetta da scrittura, un file di più di 4 GB su un'unità FAT32…; un file che non può andare, come quello, lascia andare gli altri). **«Copia ora»** riprova ciò che aspetta (in modalità show, anche con i suoi suoni, video e immagini) o, se non aspetta niente, copia lo show aperto.

Non blocca mai il programma: la copia si fa a parte, dopo aver salvato lo show; i suoni e i video al massimo a 4 MB/s, e in modalità show solo il file dello show (il resto con «Copia ora» o alla fine della modalità show; se la modalità show si attiva a metà di una copia, ciò che manca aspetta). Se la cartella non c'è quando salvi (la chiavetta non è inserita), un messaggio lo dice una volta per show, sotto «Show salvato» («La seconda cartella non c'è (E:\DTC): la copia verrà fatta al suo ritorno»), il nome dello show nella barra superiore è seguito da **«· senza seconda copia»** in arancione finché non viene copiato, e la [spia di salute](directo.md#spia-di-salute) dice «Seconda copia in sospeso» («Apri Opzioni» porta a questa sezione). Si riprova quando salvi, quando si collega un'unità, ogni minuto, con «Copia ora» e alla riapertura del programma, e quando è fatta lo dice: «Copia fatta in E:\DTC». Una cartella che impiega più di 20 s a rispondere appare in arancione («la cartella non risponde»): non si annulla niente. Una chiavetta che cambia lettera (era E: e ora è F:) viene trovata da sola; una formattata di nuovo, solo se ha lo stesso nome e la cartella è ancora lì; altrimenti, «scegli di nuovo la cartella in Opzioni» (scegliere di nuovo la stessa cartella, su una chiavetta nuova con quella lettera, va bene lo stesso: si guarda di nuovo su quale unità è).

Non scrive mai sopra una copia modificata su un altro computer (il portatile di riserva ci ha salvato): prima la mette da parte con un altro nome, «EDC (modificato su un altro computer 2026-11-21 19.09).qxw», e un messaggio lo dice (uno per tutti i file di una copia); la spia di salute lo ricorda («Una copia modificata su un altro computer è stata messa da parte») finché non si apre un altro show. Un'unità FAT32 conserva l'ora locale: dopo il cambio dell'ora legale, le sue copie non contano come modificate. Una copia a metà (una chiavetta tolta durante la copia) non sostituisce mai la precedente. Se lo show non si è potuto salvare (un disco pieno), la copia si fa comunque con ciò che si stava salvando: «Non è stato possibile salvare EDC.qxw, ma c'è una copia in E:\DTC\DMXTotalControl\EDC.qxw». Uno show aperto dalla seconda cartella non viene copiato. Alla chiusura il programma aspetta al massimo 3 s una copia che non finisce; ciò che manca si copia alla riapertura.

> **Non provato con apparecchi reali:** chiavette USB tolte a metà copia, unità FAT32 ed exFAT, lettere di unità che cambiano, la cartella condivisa di un portatile in sospensione, una chiavetta bloccata alla chiusura del programma, il riquadro «Nessun disco nell'unità» di Windows, le cartelle di OneDrive e l'uscita DMX USB durante una copia grande.

### Uno show salvato con una versione più recente

Da questa versione, il file dello show dice quali parti contiene. Quando apri uno show salvato con una versione più recente di DMX Total Control, una barra lo dice (quella blu e quella arancione nelle pagine di allestimento; in Live, nello SHOW e con lo SHOW bloccato, un avviso con il suo testo all'apertura):

- **Blu** (si può nascondere): solo la versione è più recente; può avere parti che questa non conosce.
- **Arancione** (si può nascondere): contiene parti che questa versione non conosce e che si perderebbero salvandoci sopra; **«Salva come…»** propone un altro nome, con il numero di questa versione del programma («EDC (1.2.0)»).
- **Rossa**, in tutte le pagine, anche in Live, nello SHOW e con lo SHOW bloccato: contiene impostazioni di sicurezza che questa versione non applica (effetti speciali protetti, canali parcheggiati, arresto dello show, protezione dal grand master). Aggiorna il programma prima dello show; **«Ho capito»** toglie la barra un momento dopo, perché un doppio tocco non prema quello che c'è sotto. Quello che salvi con questa versione non ha più quelle impostazioni: salvarlo sopra (dopo la domanda) toglie la barra, e salvarlo con un altro nome la lascia e dice dove sono ancora (il file di prima, o la sua versione in «Versioni precedenti»); aggiornare il programma non le restituisce allo show salvato.

Salvare sopra un file così (Salva, «Salva come…», «Torna a questa versione») chiede prima, una volta per file in ogni sessione, **«Salvare sopra «EDC»?»**: **«Salva con un altro nome…»** (propone «EDC (1.2.0)» nella stessa cartella), «Salva sopra» (il file che c'era resta come versione) o «Annulla». Le versioni del programma precedenti a questa non avvisano: usa la stessa versione su tutti i computer dello show.

> **Non provato con apparecchi reali:** le versioni di uno show in una cartella di OneDrive, di rete o su una chiavetta USB, e il Cestino di quelle unità.

## Riproduzione

- **Priorità predefinita delle nuove scene**: da 0 a 10. Se due scene controllano lo stesso canale, vince quella con priorità più alta (vedi [Priorità](directo.md#priorità)).
- **Priorità delle modifiche dal vivo**: ciò che metti in Programma vince sulle scene con questa priorità o inferiore. Con 10, su tutte le scene.
- **Quando parte una scena, le modifiche dal vivo**:
  - **«Restituiscono alla scena i suoi canali»**: i canali che la scena tocca escono dal programmatore.
  - **«Restano sempre»**.
  - **«Vengono tutte azzerate»**: il programmatore si svuota.
- **Il grand master agisce su**: **«Canali di intensità»** (la luce: i dimmer e i colori delle fixture senza dimmer) o **«Tutti i canali»**. Non abbassa mai le fixture [protette dal grand master](patch.md#limiti).

## Audio

- **Ingresso audio**: il microfono o l'ingresso di linea che ascoltano **Impulso** e le matrici audio. **«Predefinito del sistema»** usa quello del sistema operativo. Impulso cambia ingresso subito; una matrice audio già in riproduzione, al suo prossimo avvio. Un ingresso scelto che ora non è collegato appare come «(non collegato)», e nel frattempo si usa quello predefinito.
- **Timecode LTC**: le cuelist «Timecode» con un [timecode esterno](escenas.md#opzioni-della-cuelist) seguono l'LTC che arriva dall'ingresso audio, in avanti e alla sua velocità normale. Se l'ingresso è stereo, i suoi due canali vengono mescolati: non mettere musica sull'altro. È di questo computer, non dello show.
- **Tempo dello show**: da dove viene il BPM. È di questo computer, non dello show. Gli FX in «BPM dello show», le scene in BPM e i chase lo seguono da soli.
  - **«A mano (Tap)»**: quello che batti con Tap o scrivi, come sempre.
  - **«Ascolta la musica»**: quello della musica dell'ingresso audio.
  - **«Clock MIDI»**: quello di un mixer da DJ o di un programma di musica. Attiva prima il suo dispositivo in [Mappature](mapeos.md).
  - **«Programma da DJ (OS2L)»**: i battiti di un programma da DJ via rete. Il programma lo trova da solo; se no, dagli l'IP di questo computer e la porta che si legge sotto. Windows può chiederti il permesso per la rete.
  - Sotto si legge se arrivano i battiti. Se si perdono, continua l'ultimo BPM. Quando lo cambi a mano (Tap, **−**, **+**, un fader o una cue) resta **bloccato**: rilascia **Blocca** nella sezione [Ritmo](show.md#tipi-di-sezione) dello SHOW per tornare a seguirli.

## Show recenti

L'elenco degli ultimi show aperti (anche nella freccia **▾** della barra superiore, con le [versioni precedenti](opciones.md#versioni-precedenti) dello show aperto). **«Svuota elenco»** lo cancella. Un clic su uno lo apre.

## Controllo remoto

Per usare le pagine dello SHOW da un telefono o un tablet sulla stessa rete wifi, senza installare niente:

- **Controllo remoto attivo**.
- **Porta**: cambiala se un altro programma la usa (di default, 8800). Se è occupata, viene segnalato in rosso.
- **PIN**: viene chiesto una volta su ogni dispositivo. Se è vuoto, chiunque sulla rete può usarlo.
- **Nome sulla rete**: il telefono apre il remoto con `http://dmxtotalcontrol.local:8800/`, anche quando l'indirizzo del computer cambia (iPhone, iPad e telefoni Android recenti). Se un altro computer usa già il nome, questo prende `dmxtotalcontrol-2`. Se è vuoto, non c'è nessun nome. Se la porta di rete 5353 non è disponibile, o se altri computer usano il nome e da `-2` a `-9`, viene segnalato in rosso.
- Gli **indirizzi** da aprire nel browser del telefono, con un tasto per copiarli. Davanti a ognuno c'è il nome della sua rete, come lo chiama Windows («Wi-Fi», «Ethernet 2»). Prima viene l'indirizzo **«Per nome»**, poi il wifi, poi il cavo (Ethernet) e alla fine gli adattatori virtuali e le VPN. L'elenco si aggiorna da solo pochi secondi dopo aver collegato o scollegato una rete. Se il computer non è su nessuna rete, al loro posto compare un avviso.
- Un **codice QR** dell'indirizzo con il bordo (all'inizio, il primo numerico), per aprirlo con la fotocamera del telefono. Fai clic su un altro indirizzo per cambiarlo. Se c'è un PIN, il codice lo contiene e il telefono entra senza chiederlo. **«Più grande»** lo mostra in grande.
- Quanti dispositivi sono collegati.

Vedi [Controllo remoto](remoto.md).

## Visualizzatore 3D

Il **visualizzatore 3D** è un programma a parte, che si installa per conto suo: mostra il palco in 3D con la luce di questo show, mentre lo programmi e dal vivo. Quando è su questo computer, la [barra superiore](index.md#la-barra-superiore) ha il tasto del **cubo**:

- **Un clic** sul cubo apre il visualizzatore (o si collega alla finestra che ha aperto prima) e gli passa lo show salvato. Se accanto allo show c'è un progetto del visualizzatore con lo stesso nome (`.mvr`), apre quel progetto: il palco che hai salvato lì, senza le modifiche che fai dopo allo show. Quando apri un altro show qui, si apre anche lì. Se il visualizzatore ha modifiche non salvate, tiene il suo progetto e lo avvisa: non si perdono mai.
- **Collegato**, il cubo è evidenziato e il visualizzatore riceve l'uscita DMX di questo computer così come esce (con il grand master, il Blackout e i canali parcheggiati), anche se [Uscite](salidas.md) non ha nessuna uscita. Va in sACN solo dentro il computer, mai sulla rete: l'universo 1 è il sACN 1, il 2 il sACN 2, e così via. Ha priorità 150, perché il visualizzatore lo preferisca a un'uscita E1.31 degli stessi universi.
- Collegato, il menu del cubo ha **«Apri questo show nel visualizzatore 3D»** (lo show com'è salvato: salva prima per vedere le tue modifiche; o il suo `.mvr`, se ce l'ha) e **«Scollega il visualizzatore 3D»** (smette di inviargli DMX; il visualizzatore resta aperto). Se chiudi il visualizzatore, il cubo si spegne e lo avvisa. In arancione, si sta avviando, o ha perso la connessione e riprova.

In questa sezione:

- **Programma**: dice se è il visualizzatore installato o uno scelto a mano. **«Scegli…»** usa un altro programma (`.exe`), per esempio una versione di prova; **«Usa quello installato»** torna a quello installato.
- **Stato**: collegato (e quanti universi riceve) o non collegato, con **«Apri il visualizzatore 3D»** o **«Scollega»**.

## Libreria di fixture

Indica quante definizioni di fixture sono disponibili (la libreria integrata, le generiche e le tue) e permette di ampliarla:

- **Fixture dello show aperto**: compare quando lo show aperto ha fixture senza la loro definizione, tipi che la tua libreria non ha o tipi con un'altra versione in essa, e dice quanti. **«Vedi…»** apre «Fixture di questo show» (vedi [Fixture](fixtures.md#le-fixture-viaggiano-con-lo-show)).
- **Open Fixture Library**: **«Scarica»** (serve internet). Una volta scaricata, si vede quante fixture ha e quando è stata scaricata, e il tasto diventa **«Aggiorna»**: porta le fixture nuove e quelle migliorate, e conserva le tue fixture e quelle che la libreria non ha più. Se ci sono novità, viene segnalato e il tasto si evidenzia (vedi [Fixture](fixtures.md#open-fixture-library)).
- **Importa file di fixture**: **«Importa…»** definizioni `.qxf` (il formato di QLC+), file `.gdtf` o uno `.zip` che li contenga.
- **Fixture GDTF**: **«GDTF-Share…»** cerca, scarica e importa fixture da GDTF-Share (vedi [Fixture](fixtures.md#gdtf-share)); **«Importa GDTF…»** importa file, cartelle o lo `.zip` del suo download multiplo. Indica quante fixture GDTF ci sono nella libreria.
- **Fixture scaricate da GDTF-Share**: compare quando ce ne sono. **«Converti di nuovo»** le converte di nuovo con questa versione del programma, dal `.gdtf` conservato (vedi [Fixture](fixtures.md#converti-di-nuovo)).
- **Revisioni più recenti su GDTF-Share**: compare quando fixture GDTF della libreria hanno una revisione più recente su GDTF-Share. **«Aggiorna»** le mostra in GDTF-Share, dove **«Aggiorna tutte»** scarica la più recente di ciascuna e la converte: le fixture patchate con esse la ricevono. Conta quelle che hai scaricato da GDTF-Share. Un file importato a mano conta se il testo della sua ultima revisione coincide con una sola revisione di GDTF-Share. Usa l'ultima lista di GDTF-Share che il programma ha (vedi [Fixture](fixtures.md#revisioni-più-recenti)).
- **Importa le mie fixture di QLC+**: **«Importa»** copia le fixture che hai creato in QLC+.
- **Cartella delle fixture utente**: **«Apri cartella»**.

Tutto questo è spiegato in [Fixture](fixtures.md).

## Aggiornamenti

- **Cerca aggiornamenti all'avvio**: una volta al giorno, su GitHub: il programma e, se hai scaricato la Open Fixture Library, se ha fixture nuove (lo dice un avviso). Se hai salvato il tuo account GDTF-Share, accede anche a GDTF-Share e avvisa se le fixture che hai scaricato da lì hanno revisioni più recenti (ogni revisione viene segnalata una volta). Non si scarica né si installa niente senza chiederti. Senza internet, non dà fastidio.
- **Includi versioni di prova**: le novità prima, meno collaudate. Con una versione di prova installata è attivo, e la versione finale arriva come un aggiornamento in più.

Sotto si vede lo stato («Hai l'ultima versione», «È disponibile la versione…») e i tasti:

- **«Cerca aggiornamenti»**: controlla ora (anche la Open Fixture Library).
- **«Novità»**: le novità di quella versione.
- **«Scarica e installa»**: scarica l'installer e verifica la sua impronta SHA-256 prima di salvarlo. Se una versione non pubblica la sua impronta, si può scaricare solo dalla sua pagina («Apri su GitHub»).
- **«Installa ora»**: il programma si chiude (prima chiede se salvare lo show), si installa la nuova versione e si riapre.
- **«Alla chiusura»** / **«Non alla chiusura»**: installarla quando chiudi il programma.
- **«Apri su GitHub»**: la pagina della versione.

Quando c'è una nuova versione, compare anche un avviso sopra le pagine con gli stessi tasti. **«Più tardi»** toglie l'avviso per quella versione; resta disponibile qui.

## Aiuto

- **Manuale**: **«Apri il manuale»** apre questo manuale sul suo indice. F12 o il tasto **«?»** della barra superiore lo aprono alla pagina in cui ti trovi. È nella lingua del programma (spagnolo, inglese, portoghese, francese, italiano o tedesco); le schermate sono quelle della versione spagnola.
- **Guida ai primi passi**: **«Avvia la guida»** riapre la guida (vedi [Primi passi](primeros-pasos.md#la-guida)).
- **Show di esempio**: si trovano nella freccia **▾** accanto ad «Apri» della barra superiore, in «Esempi» (vedi [l'indice](index.md#la-guida-e-gli-show-di-esempio)).
- **Segnala un errore**: **«Segnala un errore…»** prepara un testo in inglese per una nuova segnalazione su GitHub su una sessione (la versione, Windows, come si è chiusa, le interfacce e la fine del suo registro), senza percorsi, senza il tuo nome utente né quello del computer; lo leggi tutto, lo copi con «Copia» e «Apri GitHub» apre una nuova segnalazione vuota. Il programma non invia niente.
- **Registri delle sessioni**: **«Apri la cartella»** apre `%LOCALAPPDATA%\DMXTotalControl\DMX Total Control\logs`: un file per sessione con ciò che ha fatto il programma (in inglese, per chi corregge un errore), le ultime 20 sessioni e 60 giorni al massimo. Restano sul computer.

## Informazioni

La versione del programma, la sua licenza (software libero, Apache 2.0) e i crediti.
