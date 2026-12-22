# Uscite

![La pagina Uscite](../img/salidas.png)

**Uscite** (F7) collega ogni **universo** dello show (512 canali DMX) a un'**interfaccia**: un'interfaccia DMX USB, un nodo Art-Net o un'uscita sACN. Contiene anche il monitor dei [livelli DMX](salidas.md#livelli-dmx), che mostra dal vivo ciò che esce.

Nell'intestazione:

- **«Universi»** / **«Livelli DMX»**: le due viste della pagina.
- **«Cerca di nuovo»**: cerca di nuovo le interfacce collegate.
- **«Controlla»**: il [controllo dell'impianto](patch.md#controllare-limpianto), con quanti problemi gravi o avvisi ci sono.
- **«Rimuovi universo»** e **«Aggiungi universo»**.

## Collegare un universo

1. Collega l'interfaccia al computer (o alla rete, per Art-Net e sACN).
2. Se non compare in **«Uscite rilevate»**, premi **«Cerca di nuovo»**.
3. Nella riga dell'universo, apri il menu a tendina (indica «Non collegato») e scegli l'uscita.

Ogni uscita compare con il nome del suo tipo e quello dell'interfaccia o della rete: «DMX USB — …», «ArtNet — …», «E1.31 — …» (E1.31 è sACN). L'universo collegato viene segnato in verde. Per scollegarlo, scegli «Non collegato».

Le interfacce DMX USB (le FTDI, come Enttec, Eurolite o DMXKing, e quelle seriali) vengono rilevate da sole quando le colleghi o le scolleghi con il programma aperto. Se scolleghi quella di un universo, l'universo attende quella stessa interfaccia («In attesa di …») e ci torna quando la ricolleghi, anche in un altro ordine: non passa mai a un'altra. Solo due interfacce identiche con lo stesso numero di serie (alcuni cloni) non si distinguono: con due così, apri lo show con entrambe collegate. Quando le interfacce cambiano, le uscite DMX USB aperte si chiudono e si riaprono per un attimo. Le interfacce uDMX e Peperoni collegate con il programma aperto compaiono al riavvio del programma. La [spia di salute](directo.md#spia-di-salute) diventa rossa («Universo 1 senza interfaccia») finché non torna (arancione se l'universo non ha fixture o se mancava già all'apertura dello show).

Un universo che esce da una porta MIDI (raro) attende anch'esso quella porta per nome («In attesa di …») e ci torna quando la colleghi.

Le uscite Art-Net e sACN sono gli indirizzi di rete di questo computer («ArtNet — 192.168.1.10»). Se apri uno show il cui indirizzo non è su nessuna scheda di rete di questo computer (un altro portatile, il cavo del nodo scollegato), l'universo attende quell'indirizzo («In attesa di 192.168.1.10») invece di uscire da un'altra scheda, e salvando lo show lo conserva. Appena una scheda ha quell'indirizzo (colleghi il cavo, la rete glielo assegna), l'universo ci torna da solo, in pochi secondi. Un indirizzo che compare con il programma aperto (un'altra scheda, una VPN) si aggiunge in fondo alla lista senza spostare gli altri; uno che scompare resta nella lista fino al riavvio del programma.

Se la scheda di rete di un'uscita Art-Net o sACN resta senza connessione o scompare durante lo show (si stacca il cavo, cade il Wi-Fi), la [spia di salute](directo.md#spia-di-salute) avvisa in pochi secondi; se la scheda torna con un altro indirizzo, scegli quell'uscita. Una riga con un problema della spia non si vede mai in verde: il suo bordo diventa rosso (arancione senza fixture) e sotto il suo nome dice cosa succede («L'interfaccia non è collegata», «L'interfaccia non si apre», «La rete 192.168.1.10 non c'è»).

Se l'uscita che chiedeva lo show non può aspettare così (un tipo di uscita che non è installato su questo computer, o un'interfaccia che non si cerca per nome), l'universo resta non collegato o esce dall'uscita che ha il suo numero: sotto il suo nome si vede in arancione quale uscita chiedeva lo show («Lo show: ArtNet — 192.168.1.10 (non installato qui)», o «(non è qui)»), non si segna in verde e [«Controlla»](patch.md#controllare-limpianto) lo segnala.

> **Non provato con apparecchi reali:** le schede di rete scollegate e ricollegate, il Wi-Fi perso, i cambi di indirizzo e se i nodi Art-Net e sACN tornano a ricevere quando torna il loro indirizzo.

Il collegamento viene ricordato per la prossima volta che apri il programma, e si salva con lo show: quello che chiedeva lo show e che non è su questo computer resta salvato finché non ne scegli un altro.

> **Consiglio:** le interfacce DMX USB basate su chip FTDI hanno bisogno dei loro driver. Se non li hai, l'installer del programma offre alla fine la pagina per scaricarli.

## Più uscite e impostazioni di rete

Un universo può uscire da più posti insieme, con gli stessi valori: per esempio, l'interfaccia DMX USB per le luci e Art-Net per un altro computer. Premi **«Aggiungi uscita»** nella sua riga e scegline un'altra. Per toglierne una, scegli «Non collegato» nel suo menu a tendina. La riga è verde solo quando escono tutte.

Sotto un'uscita di rete (Art-Net o sACN) vedi dove va. Il pulsante con l'ingranaggio apre le sue impostazioni:

- **Universo:** il numero che ha sulla rete. In Art-Net comincia da 0, e accanto lo vedi come net, subnet e universo, il modo in cui lo chiedono molti nodi. In sACN comincia da 1. Se non lo cambi, l'universo 1 del programma è lo 0 in Art-Net e l'1 in sACN.
- **Invia a:** **«Tutti»** i dispositivi della rete o **«Un indirizzo»**, l'IP di un solo dispositivo. In Art-Net, i nodi che hanno risposto compaiono sotto: fai clic su uno per usare il suo indirizzo.
- **Priorità** (solo sACN): se due dispositivi inviano lo stesso universo, i ricevitori seguono la più alta. Di solito è 100; il massimo è 200.
- **Con «Cieco», inviare ciò che programmi:** finché «Cieco» è attivo in Programma, questa uscita invia ciò che c'è nel programmatore, con i suoi FX, e le altre continuano con il palco. È per un visualizzatore: **non attivarlo su un'uscita con luci reali**. Quando disattivi «Cieco», torna a inviare lo stesso delle altre. Gli effetti speciali protetti non escono mai dal programmatore nemmeno qui, e il Blackout e l'arresto dello show spengono anche lei.

Le uscite e le loro impostazioni si salvano con lo show. Senza uno show salvato, il programma ricorda solo la prima uscita di ogni universo, senza le sue impostazioni.

> **Non provato con apparecchi reali:** due uscite insieme, le impostazioni con nodi Art-Net e sACN, e l'elenco dei nodi.

## Universi

- **«Aggiungi universo»** ne aggiunge uno alla fine. Quando patchi scegli in quale universo va ogni fixture.
- Fai clic sul **nome** di un universo per cambiarlo (il nome si salva con lo show).
- **«Rimuovi universo»** rimuove l'**ultimo** (ne resta sempre uno). Se ha fixture patchate, non si può: spostale in un altro universo o eliminale prima nel Patch. Se è l'ingresso di un controller, viene chiesto prima, perché quel controller smetterà di funzionare finché non lo riattivi in Mappature.

## Livelli DMX

**«Livelli DMX»** mostra i 512 canali di un universo così come escono dal programma, con tutto applicato (scene, programmatore, mixer, grand master, limiti, canali parcheggiati, arresto dello show…); un effetto speciale protetto disarmato si vede a 0 anche se la sua scena suona:

- Scegli l'**Universo** nel menu a tendina.
- Ogni casella ha il numero del canale e il suo valore (0–255). **«Mostra in %»** passa alla percentuale.
- Le caselle con il bordo appartengono a una fixture. Passa il mouse su un canale per vedere di quale fixture è («Nome — canale N»). Con **«Nomi delle fixture»**, il nome di ogni fixture va sopra i suoi canali, una volta per ogni riga.
- In alto a destra della casella, un **lucchetto** indica un canale [parcheggiato](patch.md#parcheggiare-i-canali) («parcheggiato a 77», «· anche in blackout»), uno **scudo** un [effetto speciale protetto](directo.md#effetti-speciali-protetti) («effetto speciale protetto (disarmato: esce 0)», «(armato)» o, con il lucchetto, «parcheggiato spento») e una **mano rossa** ciò che mette l'[arresto dello show](directo.md#arresto-dello-show) («arresto dello show», o «arresto dello show: resta dov’è» sul pan e sul tilt). Un canale parcheggiato sotto l'arresto dice «parcheggiato a 77, sotto l’arresto dello show», e durante una dissolvenza al nero uno senza «anche in blackout» dice «parcheggiato a 77, scende con la dissolvenza al nero». I segni sono sul canale proprio della fixture, prima dello scambio di pan e tilt. Finché c'è un segno, sotto i canali si vede la sua legenda.

> **Consiglio:** se una fixture non risponde, guarda qui se il suo canale si muove. Se si muove, il problema è nel cavo, nell'indirizzo dell'apparecchio o nell'interfaccia; se no, nel patch o in ciò che stai avviando.

Lo stesso monitor può essere una sezione dello [SHOW](show.md) («Livelli DMX») ed è nella pagina [Monitor](monitor.md#uscita-dmx), con i nomi delle fixture.

## Ingresso DMX

Un'interfaccia con ingresso DMX (o una console collegata a essa) serve per controllare il programma: si attiva come dispositivo in [Mappature](mapeos.md#dispositivi).
