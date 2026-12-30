# Show

![Die Seite Show](../img/show.png)

Die Seite **Show** (F2) ist Ihr Bedienbildschirm: Sie bauen ihn selbst, nach Ihren Wünschen, mit Tasten, Fadern, Drehreglern, Gruppen, Playbacks, Uhr, Notizen… Sie ist für Touchscreens gedacht, für den Vollbildbetrieb während der Show und auch für die Bedienung vom Smartphone mit der [Fernsteuerung](remoto.md). Sie wird mit der Show gespeichert.

Eine SHOW hat **Seiten**. Jede Seite besteht aus **Bereichen**, die den Bildschirm füllen. Jeder Bereich lässt sich in zwei Hälften teilen, nebeneinander oder übereinander, so oft Sie möchten, und jeder Bereich zeigt eine Sache: eine Tabelle mit Tasten, eine Tabelle mit Fadern, eine Gruppe, eine Uhr…

## Loslegen

Bei einer neuen Show ist die Seite leer und bietet zwei Tasten:

- **„Neue Seite“**: erstellt eine Seite mit einer Tastentabelle und wechselt in den Bearbeitungsmodus.
- **„Aus meinen Gruppen erstellen“**: erstellt die Seite „Gruppen“ mit all Ihren Live-Gruppen oben und darunter eine Fader-Tabelle „Master“ (der Grand Master und die Master der ersten Gruppen), einen Rhythmus-Bereich und eine Uhr. Erscheint nur, wenn Sie schon Gruppen haben.

## Der Bearbeitungsmodus

Drücken Sie **„Bearbeiten“**, um den Bildschirm zu bauen, und **„Fertig“**, um ihn wieder zu benutzen. Im Bearbeitungsmodus:

- Klicken Sie auf einen Bereich, um ihn **auszuwählen** (bei einer Tabelle auf eine ihrer Zellen oder auf sein Etikett oben rechts). Seine Eigenschaften erscheinen rechts unter **„Eigenschaften“**.
- Wenn die Maus über einem Bereich ist, und beim ausgewählten, erscheint oben rechts ein Etikett mit seinem Typ und drei Tasten: **in zwei Hälften nebeneinander teilen**, **übereinander teilen** und **diesen Bereich entfernen** (bei einem Bereich mit Titel stehen sie in seiner Titelleiste). Dieselben finden Sie in den Eigenschaften: „Nebeneinander“, „Übereinander“ und „Bereich entfernen“.
- Die Bereiche behalten ihre Höhe: Beim Bearbeiten bekommen sie keine Leiste dazu. Mit den Eigenschaften rechts werden sie nur so weit schmaler, wie ihre Tabellen ohne Scrollen hineinpassen; reicht das nicht, scrollt die Seite mit der Leiste unten seitwärts (höchstens ist sie so breit wie ohne die Eigenschaften).
- Ziehen Sie den **Trenner** zwischen zwei Hälften, um ihre Größe zu ändern. Er rastet von selbst bei Vierteln, Dritteln und Hälften ein.
- Ein Bereich **„Leer“** zeigt Tasten mit allen Typen: Klicken Sie auf einen, um zu wählen, was er zeigt. Ist der Bereich klein und passen sie nicht hinein, bleibt eine einzige Taste, **„Was er zeigt ▾“**, mit der Liste.
- Die Pfeile **Rückgängig** und **Wiederholen** neben „Fertig“ (auch **Strg+Z** und **Strg+Y**) machen die Änderungen der Seiten rückgängig und stellen sie wieder her. Eine gelöschte Seite oder ein gelöschter Bereich kommt mit den Bedienelementen an seinen Platz zurück. Beim Darüberfahren sagen sie, was sie rückgängig machen; mehrere Änderungen direkt nacheinander zählen als eine. Sie beginnen neu, wenn Sie eine Show öffnen, eine Szene oder eine Fixture-Gruppe löschen und eine Playback-Seite verschieben oder löschen.

### Bereichstypen

| Typ | Was er zeigt |
|---|---|
| **Tasten** | Eine Tabelle mit Tasten (Spalten × Zeilen). |
| **Fader** | Eine Reihe von Fadern. |
| **Eine Gruppe** | Eine Live-Gruppe mit großen Tasten. |
| **Alle Gruppen** | Alle Live-Gruppen, nebeneinander. |
| **Playbacks** | Die Playbacks der Seite Playbacks, mit GO, Tasten und Fader. |
| **Live-Mischer** | Der [Mischer](directo.md#mischer) von Live. |
| **Uhr** | Die Uhrzeit, wahlweise mit Sekunden und Datum. |
| **Timer** | Eine Stoppuhr oder ein Countdown. |
| **Rhythmus: GO und Stop** | Große Tasten **GO** und **Stop** wie die in der oberen Leiste (sie ändern, was die Szenentasten tun), und **BeatGO**. Ist der Bereich hoch genug, auch das Tempo der Show, mit **−** und **+** zum Korrigieren um ein Zehntel BPM, **Tap** (blinkt im Takt) und **Auf die 1**. Bei mehr Höhe die [Quelle des Tempos](opciones.md#audio), **Halten**, **÷2**, **×2** und **+½** (verschiebt den Schlag um einen halben). Wenn eine Zuordnung [der Musik](mapeos.md#die-musik) folgt, schaltet **Die Musik steuert das Licht** sie ein und aus. Die Tasten von Szenen mit Schritten, Cuelists oder FX auf „BPM der Show“ enthalten ihren Rhythmusbalken. |
| **Notizen** | Ein Text von Ihnen, in beliebiger Größe. |
| **Läuft gerade** | Was gerade läuft, mit einer Taste zum Stoppen. |
| **Drehregler und Räder** | Eine Tabelle mit Drehreglern oder Endlosrädern. |
| **Farbrad** | Ein Rad, um einer Fixture-Gruppe Farbe zu geben. |
| **XY-Feld (Pan und Tilt)** | Eine Fläche, um Moving Heads zu bewegen. |
| **Paletten** | Die Paletten unter Programmieren als große Tasten, nach Art, mit den Fixture-Gruppen darüber: Jede Taste setzt ihre Palette auf die gewählte Gruppe oder nimmt sie weg. |
| **Bild** | Ein Bild (ein Logo, ein Plan…). |
| **DMX-Pegel** | Die 512 Kanäle eines Universums, live. |
| **Leer** | Nichts (im Bearbeitungsmodus die Liste der Typen). |

### Eigenschaften des Bereichs

Je nach Typ zeigen die Eigenschaften:

- **Zeigt**: den Bereichstyp.
- **Titel**: den Text seiner Titelleiste. Ohne Titel hat der Bereich keine Leiste, auch nicht im Bearbeitungsmodus.
- **Hintergrund**: die Hintergrundfarbe des Bereichs, aus denselben Farben wie die Tasten, oder **∅** (die des Designs). Sie erscheint als Tönung, beim Bearbeiten, beim Spielen und auf dem Handy, und der Text darauf bleibt lesbar.
- **Farbe aller Tasten** (aller Fader, aller Drehregler): gibt allen in der Tabelle auf einmal diese Farbe. Leere Zellen bleiben leer.
- **Spalten** und **Zeilen**: die Größe der Tabelle (bis 32). Tasten, Fader und Drehregler füllen ihre Zellen. In einem Bereich, der für seine Tabelle zu klein ist, schrumpfen die Zellen nicht unter eine lesbare und bedienbare Größe: Die Tabelle lässt sich scrollen (mit dem Mausrad oder durch Ziehen).
- **Mit den Szenen einer Gruppe füllen** (Tasten): legt auf einmal eine Taste für jede Szene dieser Gruppe an.
- **Gruppe** (eine Gruppe): welche angezeigt wird.
- **Fixtures** (Farbrad und XY-Feld): auf welche Fixture-Gruppe sie wirken, oder „Alle Fixtures mit Farbe“ / „Alle Moving Heads“.
- **Art**, **Gruppe beim Start** und **Spalten** (Paletten): welche Paletten er zeigt („Alle Arten“ oder nur eine), auf welche Gruppe sie beim Öffnen der Show gehen („Eigene Fixtures“ oder eine Fixture-Gruppe) und wie viele Tasten in jede Zeile passen.
- **Einblendung** und **Ausblendung** (Paletten): wie lange die Palette zum Ankommen braucht, wenn Sie sie setzen, und zum Verschwinden, wenn Sie sie wegnehmen. Bei 0 sofort.
- **Bild** (Bild): die Datei, und „Ganzes Bild“ oder „Bereich füllen“.
- **Sekunden** und **Datum** (Uhr).
- **Zählt** (Timer): „Aufwärts (Stoppuhr)“ oder „Abwärts (Countdown)“, mit seinen **Minuten**.
- **Text** und **Größe** (Notizen).
- **Universum** (DMX-Pegel).
- **Playback-Seite**, **Playbacks** und **Erstes Playback** (Playbacks): siehe [Playbacks in der SHOW](show.md#playbacks-in-der-show).

## Tasten

1. Wählen Sie einen Tastenbereich aus und klicken Sie auf eine leere Zelle (die mit dem **+**).
2. Drücken Sie **„Hier eine Taste hinzufügen“**.
3. Wählen Sie ihre **Aktion** und was sie braucht (die Szene, die Gruppe, die Palette…).

Am schnellsten füllen Sie eine Tabelle, indem Sie **Szenen** aus der Liste unter den Eigenschaften („Ziehen Sie eine Szene auf eine Zelle:“) in die Zellen **ziehen**: Jede Szene wird zu einer Taste, die sie startet.

### Aktionen einer Taste

| Aktion | Was sie tut |
|---|---|
| **Szene abspielen** | Startet die Szene in ihrer Gruppe (oder allein, wenn sie in keiner Gruppe ist). Mehrmals hintereinander gedrückt, gibt sie den [Rhythmus](directo.md#rhythmus-einer-szene-mit-schritten) einer Szene mit Schritten, einer Cuelist oder einer FX-Szene mit FX auf „BPM der Show“ vor. Mit **Stop** in der oberen Leiste stoppt sie die Szene. **„FX-Makro auf eine Gruppe…“** erstellt die Szene sofort, mit einem [FX-Makro](programar.md#fx-makros) auf der Fixture-Gruppe Ihrer Wahl. |
| **Nächste Szene einer Gruppe** / **Vorherige Szene einer Gruppe** | In einer Gruppe oder in „Alle Gruppen“. |
| **Gruppe freigeben** | Eine Gruppe oder alle. |
| **Blackout** | Schaltet den Blackout ein oder aus. |
| **Alles stoppen** | Wie die Taste in der oberen Leiste. |
| **Tap-Tempo** | Gibt das Tempo der Show vor (das der FX und der Szenen im BPM-Modus), mit seinen Nachkommastellen: je mehr Drücke hintereinander (bis zu 17), desto genauer; ein Druck weit weg von diesem Rhythmus ändert es nicht, und zwei solche hintereinander, die übereinstimmen, geben ein neues Tempo vor. Jeder Druck ist ein Schlag: Die FX auf „BPM der Show“ und die Chases fallen wieder darauf, auch bei gleichem Tempo. |
| **Auf die 1 (die FX auf BPM beginnen neu)** | Drücken Sie sie auf dem ersten Schlag des Takts: Alle FX auf „BPM der Show“ beginnen auf diesem Schlag gemeinsam neu und zählen ihre Durchläufe von dort. Das Tempo ändert sich nicht. Die Chases und die Cuelists fallen nur auf den Schlag, wie mit **Tap-Tempo**. |
| **BeatGO (nächste Unterteilung)** | Wie die Taste BeatGO in der oberen Leiste. |
| **Eine Palette** | Setzt die Palette auf die Fixtures, mit denen sie aufgenommen wurde („Eigene Fixtures“), oder auf eine Fixture-Gruppe, als Live-Änderung im Programmer: Sie liegt über den Szenen, bis Sie erneut drücken. Mit **„Einblendung“** und **„Ausblendung“** kommt und geht sie in dieser Zeit. |
| **Cuelist-GO** / **Cuelist zurück** / **Cuelist freigeben** | Auf die Cuelist, die Sie unter **Cuelist** wählen. |
| **Zu einem Cue…** | Springt zu dem **Cue**, den Sie in dieser Cuelist wählen. |
| **Effekte scharf schalten** | Schaltet die [geschützten Spezialeffekte](directo.md#geschützte-spezialeffekte) scharf oder entschärft sie. Leuchtet, solange sie scharf sind. Standardmäßig rot mit einer Flamme. |
| **Show-Stopp (1 s halten)** | Eine Sekunde halten, um den [Show-Stopp](directo.md#show-stopp) auszulösen, und erneut, um ihn aufzuheben; während Sie sie halten, füllt sich ein Streifen an ihrem unteren Rand. Leuchtet, solange er an ist. Standardmäßig gelb mit einer Hand. |
| **Zurückholen, was lief** | Bis 10 s nach „Alles stoppen“ oder „Gruppen freigeben“ (alle Gruppen, nicht nur eine) startet sie wieder, was diese gestoppt haben ([Zurückholen, was lief](directo.md#zurückholen-was-lief)). Nach einem unerwarteten Beenden holt sie auch zurück, was vor dem Beenden lief ([Nach einem unerwarteten Beenden](directo.md#nach-einem-unerwarteten-beenden)). Leuchtet, solange es geht. Mit einem Rückgängig-Pfeil. |
| **Ausblenden auf Schwarz** | Nimmt das Licht in ihrer **Zeit** herunter (0,1 bis 60 s; Standard 3 s) und schaltet dann den Blackout ein ([Ausblenden auf Schwarz](directo.md#ausblenden-auf-schwarz)). Leuchtet mit einem Streifen, solange es ausblendet. Mit einem Mond. |
| **OSC senden** / **MIDI senden** | Schickt eine Nachricht an ein anderes Programm, etwa das Video ([OSC und MIDI senden](mapeos.md#osc-und-midi-senden)). |

Eine mit Alt+Klick von einer anderen Seite geholte Taste zeigt „Ein Element auf einer anderen Seite“ und darunter, was sie tut („Macht: …“).

**Rechtsklick** auf eine Taste: Sie stoppt, was sie abspielt, auch mit **GO** in der oberen Leiste (mit GO stoppt ein Druck auf eine laufende Szene sie nicht). Ihre Szene stoppt; Tasten für nächste, vorherige und Freigeben geben ihre Gruppe frei; die einer Cuelist oder eines Playbacks geben es frei; die einer Palette schaltet sie aus. Eine Szene, die ein hochgezogener Fader hält, läuft weiter: Nur ihr Fader stoppt sie. Die von „Effekte scharf schalten“ entschärft sie. Die anderen (Blackout, Alles stoppen, Tap, BeatGO, Show-Stopp, Zurückholen und Ausblenden auf Schwarz) tun nichts. Auf einem Touchscreen nutzen Sie **Stop** in der oberen Leiste.

### Optionen einer Taste

- **Beschriftung**: ihr Text. Ist sie leer („Automatisch“), zeigt die Taste den Namen der Szene, der Palette oder der Aktion.
- **Verhalten** (Szene, Blackout und Palette): **„Umschalten: an / aus“** oder **„Flash: solange gedrückt“**. Flash-Tasten tragen einen Blitz in der Ecke. Bei einer Szene steht statt „Umschalten“ **„Drücken: je nach GO / Stop“**: Die Taste startet oder stoppt sie je nach **GO** und **Stop** in der oberen Leiste. Bei „Effekte scharf schalten“: **„Umschalten: scharf schalten / entschärfen“**, **„Scharf schalten“** oder **„Entschärfen“** (diese heißt „Effekte entschärfen“ und trägt das Ausschalt-Symbol).
- **Tastaturtaste**: eine Taste der Tastatur, die sie drückt, solange Sie auf der Seite Show sind. Der Buchstabe steht in der Ecke der Taste. Bei einer Taste „Show-Stopp“ halten Sie die Tastaturtaste eine Sekunde.
- **Farbe**, **Symbol** und **Bild** als Hintergrund (das Bild erscheint abgedunkelt, solange die Taste aus ist).

Ihre Farbe ist ein Streifen oben (ein Fünftel der Taste); eingeschaltet füllt sich die ganze Taste damit. Die Farben sind kräftig und gut zu unterscheiden, auch auf dem Smartphone. Ein Pad einer Akai APC, das von der Taste gelernt wurde, leuchtet in ihrer Farbe und folgt ihr (siehe [Die Farben des SHOW auf den Pads](mapeos.md#die-farben-des-show-auf-den-pads)).

### Verschieben und entfernen

Ziehen Sie im Bearbeitungsmodus eine Taste, einen Fader oder einen Drehregler in eine andere Zelle, auch eines anderen Bereichs, um sie zu verschieben. Die Zuordnungen eines Faders oder Drehreglers gehen mit. **Strg+C** und **Strg+V** (oder „Kopieren“ und „Einfügen“ in den Eigenschaften) kopieren das Element in eine andere Zelle, auch auf einer anderen Seite. Zum Entfernen wählen Sie das Element aus und drücken **Entf** (oder „Taste entfernen“ / „Fader entfernen“ in den Eigenschaften). **Esc** hebt die Auswahl auf.

## Fader

Ein Fader der SHOW kann **mehrere Dinge gleichzeitig** steuern. In seinen Eigenschaften ist unter **Steuert** jedes Element eines davon:

| Element | Was der Fader tut |
|---|---|
| **Szene abspielen (ihre Intensität)** | Beim Hochziehen ab 0 startet die Szene in ihrer Gruppe; bei 0 stoppt sie; dazwischen ist er ihre Intensität. Der Fader fügt seine Szene hinzu: Er stoppt keine andere (weder die seiner Gruppe, auch nicht in einer exklusiven, noch die, die ihr Modus „Beim Start freigeben“ stoppen würde), und kein anderer Fader stoppt seine; Sie können also mehrere gleichzeitig hochziehen. Solange er oben ist, stoppt sie nichts anderes: weder die Tasten der Gruppe noch ihre eigene, weder „Gruppen freigeben“ noch „Alles stoppen“; nur ihn ganz herunterzuziehen (auch das Schließen oder Wechseln der Show stoppt sie). Auf gemeinsamen Kanälen gilt bei gleicher Priorität die höchste Intensität, der Rest (Farbe, Position…) kommt von der zuletzt hochgezogenen; ziehen Sie sie herunter, kommt die andere zurück. Bei unterschiedlicher Priorität gewinnt die höhere ([Prioritäten](directo.md#prioritäten)). |
| **Dimmer einer Szene (ohne sie abzuspielen)** | Dimmt die Szene, egal wer sie startet (ihre Gruppe, ein Playback, eine Taste, eine Superszene). Er startet oder stoppt sie nicht. Sein Pegel wird mit der Show gespeichert und gilt, solange es einen Dimmer-Fader oder -Drehregler für diese Szene gibt: Entfernen Sie ihn, geht die Szene auf 100 % zurück. |
| **Master einer Gruppe** | Der Master dieser Live-Gruppe. |
| **Grand Master** | Der GM der oberen Leiste. |
| **Dimmer von Fixtures** | Der Mischer-Dimmer aller Fixtures oder einer Fixture-Gruppe. |
| **Bewegungstempo der Moving Heads** | Das Tempo dessen, was die Moving Heads bewegt (alle oder die einer Gruppe): ihre Pan/Tilt-FX, die des Programmers und die Schritte, die sie bewegen. Unten ×0,1, in der Mitte das normale Tempo (×1), oben ×10; der Fader zeigt den Faktor, ein Doppelklick setzt ihn auf ×1 zurück. Ein FX mit Pan/Tilt und Farbe ändert nur das Tempo der Bewegung (und dessen, was damit verknüpft ist und auf ihrer Uhr läuft), eine Cuelist das ihrer FX. Der Geschwindigkeitskanal der Motoren bleibt unberührt. |
| **Tempo einer Szene** | Das Live-Tempo dieser Szene (×0,1 bis ×10, wie das Bewegungstempo). |
| **FX-Größe einer Szene** / **FX-Phase einer Szene** | Die Live-Größe der FX dieser Szene (0–200 %, 100 % in der Mitte; ein Doppelklick geht zurück auf 100 %) und ihre Phase (0–359°). In einer Live-Gruppe sind es die ihrer Eigenschaften und werden mit der Show gespeichert; bei einer Szene ohne Gruppe werden sie nicht gespeichert. |
| **Szene abspielen (ihr Tempo)** | Wie „Szene abspielen (ihre Intensität)“, aber der Fader ist ihr Tempo: Ganz unten ist die Szene gestoppt; beim Hochziehen startet sie in ihrer Gruppe, und der Weg ist ihr Tempo, ×0,1 knapp über unten, ×1 in der Mitte und ×10 oben. Der Text zeigt „Gestoppt“, solange sie nicht läuft, und der Fader folgt der Szene, wenn sie anderswo gestoppt oder gestartet wird. Das Tempo gilt nur für diesen Durchlauf: Gestoppt kehrt die Szene zu ihrem vorherigen Tempo zurück (das Tempo in Live ändert sich nicht). Ein Doppelklick setzt sie auf ×1 (und startet sie, wenn sie gestoppt war). Wie der Intensitäts-Fader fügt er seine Szene ihrer Gruppe hinzu und hält sie: Mehrere gleichzeitig laufen zusammen (auch mehrere Szenen derselben exklusiven Gruppe auf einem Fader), und nur ganz Herunterziehen stoppt sie. |
| **BPM** | Das Tempo der Show, von 20 bis 300. Es ändert sich ohne Sprung: Der Schlag läuft dort weiter, wo er ist. |
| **Cue-Tempo (alle Cuelists)** | Das [Tempo aller Cuelists](playbacks.md#cue-tempo): ihre Überblendungen (auch die laufenden), Verzögerungen, Folgen und Warten. Von ×0,1 bis ×10, wie das Bewegungstempo. Es wird nicht mit der Show gespeichert. |

Der Unterschied zwischen den beiden Szenen-Elementen: **„Szene abspielen (ihre Intensität)“** ist die Szene selbst und startet und stoppt sie; **„Dimmer einer Szene (ohne sie abzuspielen)“** dimmt sie nur, auch wenn sie von woanders gestartet wird. Beide lassen sich zusammen verwenden: Mit dem Dimmer auf 50 % und dem startenden Fader auf 80 % läuft die Szene mit 40 %.

Drücken Sie **„Weiteres Element hinzufügen“**, um ein weiteres hinzuzufügen, und das Papierkorbsymbol, um es zu entfernen. Ziehen Sie eine Szene auf eine Fader-Zelle, entsteht ein Fader, der sie startet.

Mit **Bereich**, **Von** … **bis** … (von 0 bis 100 %) deckt der Weg des Faders nur diesen Teil dessen ab, was er steuert, bei all seinen Elementen. Zum Beispiel das Tempo einer Szene von 20 bis 80 % oder ein Dimmer von 0 bis 60 %, damit er nicht darüber geht. Ist „Von“ größer als „bis“, oder mit **„Invertieren“**, arbeitet der Fader umgekehrt. Ein Fader, der eine Szene startet, stoppt sie an dem Ende, an dem der Wert am niedrigsten ist (ganz unten; ganz oben, wenn er invertiert ist), auch wenn „Von“ nicht 0 ist.

Der Text des Faders zeigt den tatsächlichen Wert (die %, die BPM oder, wenn er nur Tempi steuert, den Faktor ×), nicht die Stellung des Faders. Bringt ein anderes Bedienelement den Wert außerhalb des Bereichs, bleibt der Fader am Ende stehen. Ein Fader, der nur Tempi steuert (der Bewegung, von Szenen oder der Cues, eines oder mehrere), kehrt mit einem Doppelklick auf ×1 zurück.

Unter jedem Fader gibt es eine Taste **„Flash“**: Sie bringt ihn ganz an das obere Ende seines Wegs, solange Sie sie drücken, und stellt beim Loslassen genau das wieder her, was vorher war. Sie wird mit dem Schalter „Flash-Taste: voll, solange gedrückt“ in seinen Eigenschaften ein- oder ausgeblendet. Auf dem A/B-Fader eines Playbacks ist der Flash der des Playbacks: Er bringt es auf voll, solange Sie drücken, mit seinem Anstieg und Abfall, ohne die Überblendung zu bewegen oder zu einem anderen Cue zu wechseln (siehe [Der Flash](playbacks.md#der-flash)).

> **Tipp:** Ein Fader mit „Master einer Gruppe“ Ihrer Washes und „Dimmer von Fixtures“ der PARs auf der Publikumsseite gibt Ihnen einen einzigen Fader, um das ganze Frontlicht herunterzuziehen.

## Drehregler und Räder

Drehregler steuern dasselbe wie Fader (die Tabelle oben), mit demselben **Bereich**. Jeder Drehregler kann sein:

- Ein **Drehregler**: durchläuft seinen ganzen Bereich in einer Dreivierteldrehung. Ein Doppelklick bringt ihn an den Anfang seines Wegs (den Wert von „Von“, oder den von „bis“, wenn er invertiert ist); steuert er die BPM, auf 90, oder auf das nächste Ende des Bereichs, wenn 90 außerhalb liegt; steuert er nur Tempi, auf ×1.
- Ein **inkrementelles Rad** („Inkrementelles Rad: dreht endlos, jede Raste addiert oder subtrahiert einen Schritt“): dreht endlos, und jede Raste addiert den **Schritt** (von 1 bis 25 %) zum aktuellen Wert oder subtrahiert ihn. Der Schritt ist ein % des Werts, nicht des Wegs, und das Rad verlässt den Bereich nicht; drehen Sie es bei gestoppter Szene nach oben, startet es sie bei „Von“. Der Bogen außen herum zeigt den Pegel.

Zum Drehen ziehen Sie mit der Maus oder dem Finger um die Mitte herum, oder nahe der Mitte nach oben und unten. Jeder Schritt des Mausrads dreht ihn ein wenig (bei einem inkrementellen Rad eine Raste).

## Farbrad und XY-Feld

- **Farbrad**: Berühren Sie das Rad, um den Fixtures des Bereichs Farbton und Sättigung zu geben (Weiß in der Mitte), oder drücken Sie eines der Farbfelder darunter.
- **XY-Feld (Pan und Tilt)**: Ziehen Sie den Punkt, um die Köpfe zu bewegen. **„Mitte“** bringt sie in die Mitte.

Beide wirken wie eine Live-Änderung im Programmer: Sie liegen über den Szenen, bis Sie **„Freigeben“** drücken; dann geben die Szenen wieder Farbe bzw. Position vor. Wie der Programmer lassen sie die [geschützten Spezialeffekte](programar.md#geschützte-spezialeffekte) einer gemischten Gruppe aus; bei einer Gruppe nur aus ihnen bleiben die Werte im Programmer, gehen aber nicht hinaus. „Alles“-Paletten auf einer Gruppe tun dasselbe.

## Paletten

Der Bereich **Paletten** setzt die unter Programmieren aufgenommenen [Paletten](programar.md#paletten) live und nimmt sie wieder weg: Er ändert nie die Auswahl und nimmt nichts auf (Aufnehmen und Aktualisieren bleiben unter Programmieren).

- Oben die Gruppen: **„Eigene Fixtures“** (jede Palette auf den Fixtures, mit denen sie aufgenommen wurde) und Ihre [Fixture-Gruppen](patch.md#fixture-gruppen). Berühren Sie eine, um sie zu wählen; sie leuchtet auf. Ein Gruppenwechsel nimmt nichts weg: Die Tasten zeigen, was auf der gewählten Gruppe liegt.
- Darunter die Paletten als große Tasten in ihrer Farbe, nach Art (**Intensität**, **Position**, **Farbe**, **Beam** und **Alles**, jede mit ihrem Titel), oder nur die der gewählten **Art**. Ein Tippen setzt die Palette auf die gewählte Gruppe und die Taste leuchtet; ein weiteres Tippen oder ein Rechtsklick nimmt sie weg, und die Szenen geben diese Kanäle wieder vor. Eine andere Palette derselben Art auf dieser Gruppe nimmt ihren Platz ein.
- Eine Palette, die auf kein Fixture der Gruppe passt, erscheint gedimmt und lässt sich nicht drücken.
- **„Alle entfernen“** nimmt alle Paletten des Bereichs von der gewählten Gruppe.

Er tut dasselbe wie eine Taste „Eine Palette“: eine Live-Änderung im Programmer, über den Szenen, die Programmieren anzeigt und die „Aufnehmen“ mitnimmt. „Alles zurücksetzen“ unter Programmieren nimmt sie weg, ebenso eine Szene, die auf diesen Kanälen startet, je nach der Option [„Beim Start einer Szene: Live-Änderungen“](opciones.md#wiedergabe); „Alles stoppen“, „Gruppen freigeben“ und der Blackout nicht. Mit „Programmer nach dem Aufnehmen leeren“ (standardmäßig an) nimmt auch das Aufnehmen oder Aktualisieren unter Programmieren sie weg, ebenso das Laden einer Szene oder eines Cues zum Bearbeiten; ist „Blind“ aktiv, leuchtet die Taste, aber die Palette geht erst an die Scheinwerfer, wenn Sie es ausschalten. Wenn Sie eine Palette zum ersten Mal auf Fixtures setzen, mit denen sie nicht aufgenommen wurde, bekommen diese ihren Platz im Fächer, und das wird mit der Show gespeichert.

Die gewählte Gruppe ist auf dem Computer und auf den Smartphones dieselbe und wird nicht gespeichert: Beim Öffnen der Show kehrt sie zu ihrer **„Gruppe beim Start“** zurück. Der Bereich funktioniert auch bei gesperrter SHOW und in der [Fernsteuerung](remoto.md). Im Lernmodus wird eine Palette einem Pad auf der in diesem Moment gewählten Gruppe zugeordnet, und die Zuordnung behält diese Gruppe.

## Gruppen und Mischer

Die Bereiche **Eine Gruppe** und **Alle Gruppen** zeigen die Spalten von [Live](directo.md) mit großen Tasten, ihrer Taste für vorherige/nächste Szene, ihrer Freigabetaste und ihrem Master, ohne Bearbeitungsoptionen. **Live-Mischer** zeigt die Kanalzüge des Mischers, an die Breite angepasst.

Gruppen lassen sich auch hier **einklappen**, mit dem Pfeil neben ihrem Namen: In **Alle Gruppen** wird die Gruppe zu einem schmalen Streifen, und die anderen teilen sich die Breite; ein Bereich **Eine Gruppe**, der eine Hälfte der Seite einnimmt, klappt auf seinen Streifen ein (oder auf seine Kopfzeile, wenn die Hälften übereinander liegen), und die andere Hälfte wird größer. Ihre Szenen laufen weiter, und das Einklappen wird mit der Seite gespeichert (unabhängig vom Einklappen unter Live). In einer gesperrten SHOW lässt sich nichts einklappen.

## Playbacks in der SHOW

Der Bereich **Playbacks** zeigt Streifen wie die der Seite [Playbacks](playbacks.md):

- **Playback-Seite**: **„Der aktuellen Seite folgen“** (die Titelleiste zeigt ◀ den Namen der Seite ▶, um sie zu wechseln) oder eine feste Seite.
- **Playbacks**: wie viele zu sehen sind (bis 20), und **Erstes Playback**: ab welchem.
- Drei Schalter, um die **zweite Taste (Pause / Zurück)**, die **dritte Taste (Flash)** und **den laufenden Cue und den nächsten** ein- oder auszublenden.

Legen Sie im Bearbeitungsmodus eine Szene auf einem Streifen ab, um sie auf dieses Playback zu legen.

## Hilfsmittel

- **Uhr**: Uhrzeit und Datum des Computers.
- **Timer**: **„Starten“** / **„Pause“** und **„Zurücksetzen“**. Als Countdown wird er in der letzten Minute orange und bei null rot. Er zählt weiter, auch wenn Sie die Seite wechseln. Die [Fernsteuerung](remoto.md) zeigt denselben Timer. Wenn Sie eine andere Show öffnen, steht er wieder auf null.
- **Rhythmus**: **GO**, **Stop** und **BeatGO**.
- **Notizen**: der Text, den Sie in ihre Eigenschaften schreiben (der Ablaufplan, Hinweise für den Operator…).
- **Läuft gerade**: was läuft, mit der Stopptaste neben jeder Szene.
- **DMX-Pegel**: ein Raster mit den 512 Kanälen des gewählten Universums. Die [Fernsteuerung](remoto.md) zeigt es auch.
- **Bild**: ganz oder den Bereich füllend.

## Seiten

- Im Bearbeitungsmodus fügt **„+ Seite“** eine Seite hinzu.
- Klicken Sie auf den Namen einer Seite, um sie zu sehen. Die Seiten-Tabs erscheinen, wenn es mehr als eine gibt. Passen nicht alle hinein, scrollt das Mausrad darüber.
- Im Bearbeitungsmodus benennt ein Doppelklick auf einen Tab ihn um; ein Rechtsklick öffnet **„Umbenennen…“**, **„Nach links“**, **„Nach rechts“** und **„Seite löschen…“**. Beim Löschen erscheint ein Hinweis, wie viele Bereiche und Bedienelemente mit ihr verschwinden (und, ist sie in der Tab-Leiste fixiert, dass auch ihr Tab verschwindet); **Strg+Z** holt sie zurück.
- Ein Rechtsklick auf ihren Namen, auch außerhalb des Bearbeitungsmodus, bietet **„In der Tab-Leiste fixieren“**: Die Seite bekommt einen eigenen Tab in der [Seitenleiste](index.md#die-tab-leiste), nach den Tabs des Programms, und das wird mit der Show gespeichert. Eine fixierte Seite trägt einen Anker neben ihrem Namen; **„Aus der Tab-Leiste nehmen“** nimmt sie heraus. Bei gesperrter SHOW gibt es kein Menü.
- Jede Seite hat eine eigene Kennung: Ihr Tab und ihre Zuordnungen [„SHOW-Seite“](mapeos.md#show-seite) folgen ihr, auch wenn Sie sie verschieben oder umbenennen. Eine ältere Version des Programms öffnet die Show ohne die in der Leiste fixierten Seiten; speichert sie die Show, verlieren diese Zuordnungen ihre Seite.

## Jedes Bedienelement in die SHOW holen

**Alt+Klick** auf fast jedes Bedienelement des Programms kopiert es auf die SHOW-Seite, die Sie geöffnet haben: eine Szene unter Live, den Master einer Gruppe, eine Taste des Mischers, den Grand Master, den Blackout, „Effekte scharf schalten“, eine Palette unter Programmieren, die Tasten und den Fader eines Playbacks… Das Programm meldet „Zur SHOW hinzugefügt, Seite ‚…‘“.

Das neue Bedienelement kommt in die erste freie Zelle einer Tasten- oder Fader-Tabelle dieser Seite. Gibt es keine, wird ein leerer Bereich zu einer solchen Tabelle (mit dem Titel „Touch“), oder der letzte Bereich wird geteilt.

## Vollbild und Sperre

- **„Vollbild“** (F11) und **„Vollbild beenden“**.
- **„Sperren“**: blendet die Seitenleiste aus und lässt nur die SHOW übrig, ohne Bearbeitung und Navigation. Zum Verlassen **halten Sie „Entsperren“ gedrückt** (unter der Taste füllt sich ein Balken). Gibt es ein Sperrpasswort, wird es abgefragt. Das Sperren schaltet auch den [Show-Modus](directo.md#show-modus) ein.

### In einem anderen Fenster

Mit zwei Bildschirmen kann eine Live-Seite auf den zweiten, während das Hauptfenster auf Programmieren, Szenen oder Patch bleibt. Drücken Sie auf der Seite Show die Taste mit den **zwei Fenstern**, oder klicken Sie mit der rechten Maustaste auf den Tab Show, Live, Playbacks, Monitor oder auf eine an der Leiste angeheftete SHOW-Seite und wählen Sie **„In einem anderen Fenster öffnen“**.

- Die Tasten oben wählen, was es zeigt: Live, Show, Playbacks, Monitor oder den **Bühnenplan**, wie er gerade spielt. Die SHOW hat dort ihre eigene Seite; sie wird bedient, aber nicht bearbeitet.
- **„Blackout“** und **„Alles stoppen“** sind auch dort, und **Esc** stoppt alles aus beiden Fenstern. **F11** schaltet es auf Vollbild.
- Das Programm merkt sich seinen Bildschirm, seine Größe und was es zeigte. War es beim Schließen des Programms offen, öffnet es sich beim nächsten Mal von selbst.
- Bei gesperrter SHOW lässt sich dieses Fenster weder schließen noch umschalten: Es zeigt die SHOW, oder Monitor oder den Plan, wenn sie darin waren.
- Die Meldungen des Programms erscheinen nur im Hauptfenster.

### Sperre und Kiosk-Modus

- Unter Optionen › „SHOW und Sperre“ öffnet **„SHOW beim Start im Vollbild öffnen“** direkt die SHOW. Mit **„…und gesperrt“** startet sie außerdem gesperrt: nur die SHOW, wie ein Kiosk.
- Sperren Sie die **„SHOW-Bearbeitung“** mit dem Schloss in der oberen Leiste, verschwindet die Taste „Bearbeiten“: Die Seiten werden bedient, aber nicht geändert.

Siehe [Optionen](opciones.md#show-und-sperre).

## Tastaturtasten, Zuordnungen und Fernsteuerung

- Die **Tastaturtasten** der SHOW-Tasten funktionieren nur auf der Seite Show. Deshalb löst die Taste G auf dieser Seite kein BeatGO aus.
- Im Lernmodus lassen sich die Tasten und Fader der SHOW einem Controller zuordnen; ein MIDI-Bedienelement kann einen ganzen SHOW-Fader bewegen, mit all seinen Elementen (siehe [Zuordnungen](mapeos.md)).
- Eine Zuordnung [„SHOW-Seite“](mapeos.md#show-seite) (eine Seite, die nächste oder die vorherige) wechselt die Seite mit einem Pad oder einer Taste, auch bei gesperrter SHOW.
- Die SHOW-Seiten lassen sich mit der [Fernsteuerung](remoto.md) auf dem Smartphone oder Tablet ansehen und bedienen.
