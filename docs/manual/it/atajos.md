# Scorciatoie da tastiera

Tutti i tasti e le combinazioni del programma, per pagina. I tasti che assegni tu in [Mappature](mapeos.md#tastiera) e i tasti della tastiera assegnati ai tasti dello [SHOW](show.md#opzioni-di-un-tasto) si aggiungono a questi. Un tasto assegnato in Mappature ha la precedenza sulla scorciatoia del programma che usa lo stesso tasto.

## In qualsiasi pagina

| Tasto | Cosa fa |
|---|---|
| **F1** | Live |
| **F2** | Show (su una pagina non fissata nella barra delle schede) |
| **F3** | Programma |
| **F4** | Scene |
| **F5** | Patch |
| **F6** | Fixture |
| **F7** | Uscite |
| **F8** | Mappature |
| **F9** | Opzioni |
| **F10** | Playback |
| **Ctrl+1** … **Ctrl+9** | Dalla prima alla nona scheda della barra laterale, nel suo ordine, anche quelle delle pagine dello SHOW (vedi [La barra delle schede](index.md#la-barra-delle-schede)); anche con il tastierino numerico. Un altro tasto per qualsiasi scheda: una mappatura da tastiera [«Vai a una scheda»](mapeos.md#vai-a-una-scheda); così le pagine senza tasto F, come [Monitor](monitor.md), ne hanno uno |
| **F11** | Schermo intero (e ritorno alla finestra); nella [seconda finestra](show.md#in-unaltra-finestra), il suo |
| **F12** | Apre questo manuale alla pagina in cui ti trovi (anche il tasto **«?»** della barra superiore) |
| **Ctrl+N** | Nuovo show |
| **Ctrl+O** | Apri uno show |
| **Ctrl+S** | Salva lo show (la prima volta chiede il nome) |
| **Ctrl+Maiusc+S** | Salva lo show con un altro nome («Salva come…») |
| **Ctrl+B** | Blackout (accendere e spegnere) |
| **Pausa** due volte (in 2 s) | Attiva o toglie l'[arresto dello show](directo.md#arresto-dello-show), in qualsiasi pagina, con qualsiasi modificatore e anche mentre scrivi. Una sola pressione avvisa soltanto («Arresto dello show: premi di nuovo Pausa per attivarlo»); tenerlo premuto non fa altro. Non si può assegnare in Mappature; uno show che lo mappava già lo mantiene |
| **Esc** | Ferma tutto; con l'elenco della [spia di salute](directo.md#spia-di-salute) aperto, ferma tutto lo stesso e lo chiude. Nella modalità Apprendi, annulla il controllo in sospeso o esce dalla modalità; con «Registra» armato in Playback, lo disarma; con gruppi isolati nella pianta di Patch o di Programma, termina l'isolamento ed Esc di nuovo ferma tutto (con un menu, un elenco a discesa o una finestra della pagina aperti, come «Aggiungi fixture», «Modifica» o «Limiti», li chiude soltanto; un avviso come «Salvare le modifiche?» non si chiude con Esc). In una finestra in cui scrivi un nome o un numero («Crea gruppo», «Rinomina», «Rinumera»…), la chiude senza applicare nulla: premi di nuovo Esc per fermare tutto |
| **Esc** due volte | Durante la dissolvenza di «Ferma tutto con dissolvenza», ferma tutto subito (anche con gruppi isolati nella pianta o testo nella riga di comando) |
| **Invio** | In una finestra con campi, come «Aggiungi fixture» o «Modifica»: preme il suo tasto principale |
| **Ctrl+Z** | In Live e nello SHOW (non in modalità modifica né mentre scrivi), per 10 s dopo «Ferma tutto» o «Rilascia gruppi»: [recupera ciò che suonava](directo.md#recupera-ciò-che-suonava); dopo una chiusura inattesa, finché è proposto (con il suo avviso risposto): [tornare a ciò che suonava](directo.md#dopo-una-chiusura-inattesa) |
| **Ctrl+Z** / **Ctrl+Y** | Nella modalità modifica dello SHOW: annulla / ripete l'ultima modifica delle sue pagine |
| **Ctrl+Z** / **Ctrl+Y** | Nel Patch: annulla / ripete [l'ultima modifica](patch.md#annullare-e-ripetere) |
| **Ctrl+→** | Scena successiva in ogni gruppo attivo |
| **Ctrl+←** | Scena precedente in ogni gruppo attivo |
| **G** | BeatGO (tranne nella pagina Show) |

Se una pagina è bloccata, il suo tasto chiede la password (se c'è) e sblocca. Con lo SHOW bloccato (modalità chiosco) i tasti delle pagine non funzionano, e con il Setup bloccato nemmeno Ctrl+N, Ctrl+O e Ctrl+Maiusc+S.

T, G e i tasti che assegni in Mappature non agiscono mentre scrivi in un campo di testo, come la riga di comando di Programma. Il tasto Pausa (l'arresto dello show) invece funziona anche mentre scrivi.

## Modalità show

Con la [Modalità show](directo.md#modalità-show) attiva, quando chiudi il programma o apri o inizi un altro show:

| Tasto | Cosa fa |
|---|---|
| Tenere premuto **Spazio** o **Invio** 1,5 s | Come tenere premuto il tasto: conferma (la ripetizione del tasto non conta) |
| **Esc** | Annulla; in quella finestra non ferma mai lo show |

## Playback

| Tasto | Cosa fa |
|---|---|
| **Spazio** | GO del playback selezionato (un GO per pressione) |
| **Maiusc+Spazio** | Indietro sul playback selezionato |
| **PgUp** | Pagina di playback precedente |
| **PgDn** | Pagina di playback successiva |
| **Esc** | Disarma «Registra» |

Funzionano nella pagina Playback purché tu non stia scrivendo in un campo di testo.

## Programma

| Tasto | Cosa fa |
|---|---|
| Scrivere | Ciò che scrivi nella pagina va nella riga di comando |
| **Invio** | Esegue il comando |
| **↑** / **↓** | Gli ultimi comandi |
| **Esc** | Svuota la riga di comando (con la riga vuota e gruppi isolati nella pianta, termina l'isolamento; altrimenti, Ferma tutto) |
| **Esc** in «Cerca…» delle macro FX | Svuota la ricerca e restituisce la tastiera alla riga di comando (se è già vuota, non tocca la riga di comando: con gruppi isolati nella pianta, termina l'isolamento; altrimenti, Ferma tutto) |
| **Ctrl+Z** | Annulla l'ultima modifica del programmatore (con del testo scritto nella riga di comando, prima quel testo) |
| **Ctrl+Y** / **Ctrl+Maiusc+Z** | Ripete ciò che è stato annullato |

Vedi [la riga di comando](programar.md#riga-di-comando).

## Show

| Tasto | Cosa fa |
|---|---|
| Il tasto della tastiera di un tasto dello SHOW | Preme quel tasto (finché lo tieni premuto, se è flash) |
| **Canc** / **Backspace** | Nella modalità modifica, rimuove il controllo della cella selezionata |
| **Ctrl+C** / **Ctrl+V** | Nella modalità modifica, copia il controllo della cella selezionata e lo incolla in un'altra, anche di un'altra pagina |
| **Esc** | Nella modalità modifica, annulla la selezione |

## Super scene

| Tasto o gesto | Cosa fa |
|---|---|
| **Spazio** | Riproduce o ferma dal cursore |
| **Canc** / **Backspace** | Elimina i blocchi selezionati |
| **Ctrl+A** | Seleziona tutti i blocchi delle tracce visibili |
| **Ctrl+D** | Duplica i blocchi selezionati subito dopo |
| **Ctrl+C** | Copia i blocchi selezionati |
| **Ctrl+X** | Taglia i blocchi selezionati (quelli delle tracce bloccate vengono solo copiati) |
| **Ctrl+V** | Incolla i blocchi copiati sul cursore, a partire dalla traccia selezionata |
| **Ctrl+Z** | Annulla l'ultima modifica (non mentre scrivi in un campo) |
| **Ctrl+Y** / **Ctrl+Maiusc+Z** | Ripete ciò che è stato annullato |
| **Ctrl+clic** su un blocco | Lo aggiunge alla selezione o lo toglie |
| **Maiusc+clic** su un blocco | Seleziona dall'ultimo blocco scelto fino a questo |
| Trascinare in una zona vuota delle tracce | Disegna un rettangolo che seleziona i blocchi che tocca (con **Ctrl** o **Maiusc**, si aggiungono) |
| Clic destro su una zona vuota di una traccia | «Incolla qui» e «Seleziona tutto» |
| **Ctrl+rotella** | Zoom sulla timeline |
| **Maiusc+rotella** | Spostarsi nel tempo |
| Doppio clic sul righello | Riproduce da lì |

I tasti dei blocchi non agiscono mentre scrivi in un campo. Vedi [Selezionare più blocchi](escenas.md#selezionare-più-blocchi) e [Copiare e incollare](escenas.md#copiare-e-incollare).

## Fader e cursori

Dopo aver fatto clic su un fader o un cursore:

| Tasto o gesto | Cosa fa |
|---|---|
| **↑** / **→** | Sale di un passo |
| **↓** / **←** | Scende di un passo |
| **PgUp** / **PgDn** | Sale o scende di dieci passi |
| Doppio clic | Lo riporta al suo valore di riposo (di solito zero; un master, al massimo) |
| Doppio clic sul numero | Sul livello di un playback o sulla velocità di un FX: scrivi il valore esatto |

## Cuelist e passi (Scene)

| Tasto o gesto | Cosa fa |
|---|---|
| **Ctrl+clic** / **Maiusc+clic** | Seleziona più cue o passi per cambiarne i tempi o spostarli insieme |
| Doppio clic su una cue o un passo | Lo carica nel programmatore |
| Doppio clic sul numero di una cue | Ne cambia il numero |
| Rotella su un tempo premuto | ±0,1 s (con **Maiusc**, ±1 s) |
| **Ctrl+Z** | Annulla l'ultima modifica della cuelist o della scena (statica, a passi o con FX) aperta (in un campo con del testo scritto, prima quel testo) |
| **Ctrl+Y** / **Ctrl+Maiusc+Z** | Ripete ciò che è stato annullato |
| **Esc** in un campo | Lascia il valore com'era |

## Mouse e modificatori

| Gesto | Dove | Cosa fa |
|---|---|---|
| **Alt+clic** | Quasi qualsiasi controllo | Lo porta nella pagina dello SHOW aperta |
| **Maiusc+clic** | Modalità Apprendi | Usa il controllo invece di mapparlo |
| **Maiusc+clic** | Una macro FX (Programma) | La aggiunge sopra, senza togliere gli altri FX della selezione (ma sostituisce uno degli stessi canali) |
| **Ctrl+clic** | Tasti Flash del mixer | Lasciano il flash acceso fino al clic successivo |
| **Ctrl+clic** / **Maiusc+clic** | Fixture, gruppi e pianta 2D (Programma e Patch), elenco delle scene, blocchi di una super scena | Aggiunge o toglie dalla selezione |
| **Alt+clic** / **Alt** mentre disegni | Riquadri di Programma, pianta 2D e la sua legenda (Programma e Patch) | Toglie dalla selezione |
| Rotella | Pianta 2D | Zoom |
| Trascinare con il tasto destro o centrale | Pianta 2D | Sposta la vista (doppio clic: la centra) |
| Trascinare qualcosa fino a un bordo | Gruppi di Live, elenchi, playback, SHOW, pianta 2D e linea temporale | La vista scorre da sola finché resti sul bordo |
| Clic destro | Tasto 15° della pianta 2D | Ruota nell'altro senso |
| Clic destro, o tenere il dito | Una fixture, un gruppo di fixture, una scena di un elenco, una scheda di pagina… (su un riquadro di Live o un tasto dello SHOW, tenere il dito è la sua pressione) | Apre il suo menu |
| Clic destro, o il suo **⋯** | Una macro FX (Programma) | Apre il suo menu: preferita, cambia la forma, duplica… |
| Clic destro | Tasto dello SHOW (dal vivo) | Ferma ciò che avvia (la sua scena, il suo gruppo, il suo playback o la sua palette), anche con GO; quello di «Arma effetti» li disarma |
| Tenere premuto «Sblocca» | Show bloccato | Sblocca |
| Tenere premuto 1 s | Tasto «Arresto dello show» dello SHOW, un pad o un tasto mappati, la mano del telefono, «Tieni premuto per togliere» | Attiva o toglie l'arresto dello show |
