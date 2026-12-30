# Zuordnungen

![Die Seite Zuordnungen](../img/mapeos.png)

**Zuordnungen** (F8) dient dazu, die Show von außen zu steuern: mit **MIDI**-Controllern, **OSC** aus einer anderen Anwendung, einem Pult über den **DMX-Eingang** oder der **Tastatur**. Eine Zuordnung verbindet ein Bedienelement Ihres Geräts (ein Pad, einen Fader, eine Taste…) mit etwas im Programm (einer Szene, einem Master, einem GO…). Zuordnungen werden mit der Show gespeichert.

Die Seite hat drei Tabs: **„Zuordnungen“**, **„Geräte“** und **„Monitor“**, und die Tasten **„Prüfen“** (die [Rig-Prüfung](patch.md#rig-prüfen)) und **„Lernen“**.

## Geräte

Unter **„Geräte“** erscheinen die Eingabegeräte, die das Programm findet, mit ihrem Typ (MIDI, OSC oder DMX), ihrem Namen und dem Universum, das sie verwenden. Zuerst kommen die Controller (MIDI und OSC) und die Geräte, die Sie schon verwenden, unter **„Controller und verwendete Geräte“**; danach, unter **„DMX-Eingänge: Interfaces und Netzwerk“**, die übrigen DMX-Eingänge, mit einer Zeile pro Netzwerkkarte.

1. Schließen Sie den Controller an: Er erscheint von selbst (falls nicht, drücken Sie **„Erneut suchen“**).
2. Aktivieren Sie seinen **„Eingang“**.
3. Hat das Gerät einen Ausgang, aktivieren Sie **„Feedback (LEDs)“**, damit das Programm seine LEDs leuchten lässt oder seine Motorfader bewegt.

Bei einem Akai APC (APC mini, APC mini mk2 oder APC40 mkII) oder einem SMC-PAD über USB mit aktiviertem Eingang und Feedback erscheint **„Vorbereiten“**. Es versetzt den Controller in den Modus seiner Zuordnungen und sendet alle LEDs erneut. Beim erneuten Anschließen geschieht das von selbst; verwenden Sie es, wenn die LEDs nicht stimmen, oder nach einem Moduswechsel.

Ein eingeschaltetes **OSC**-Gerät zeigt darunter **„Hört auf Port“** und **„Feedback an“** mit seiner IP und seinem Port. Sie können sie ändern: Sie werden in der Show gespeichert. Lassen Sie sie, wie sie sind, hängen die Ports vom Universum des Geräts ab. `127.0.0.1` erreicht nur diesen Computer: Um das Feedback an ein Tablet oder einen anderen Computer zu senden, schalten Sie das Gerät mit der Adresse Ihrer Netzwerkkarte ein und geben Sie in „Feedback an“ die IP des anderen ein.

Eine Zuordnung für ein Gerät, das nicht angeschlossen ist, bleibt erhalten und funktioniert wieder, sobald Sie es anschließen (siehe [Wenn ein Controller getrennt wird](mapeos.md#wenn-ein-controller-getrennt-wird)). Ein Controller mit Zuordnungen, der nicht angeschlossen, nicht aktiviert ist oder sich nicht öffnet, erscheint unter [„Prüfen“](patch.md#rig-prüfen) als schweres Problem; werden nur seine LEDs über den Ausgang eines anderen Geräts ausgegeben, als Warnung. Wenn Sie das Gerät deaktivieren, das seine Nummer bekam, bleibt er in der Show: Beim Speichern wird der Controller der Show weiter gespeichert.

Der Eingang eines MIDI-Geräts bringt auch seinen MIDI-Timecode (MTC) zu den [„Timecode“-Cuelists](escenas.md#optionen-der-cuelist), die ihm folgen. Es genügt, seinen **„Eingang“** zu aktivieren; eine Zuordnung ist nicht nötig. Der von Art-Net bringt ebenso den Timecode des Netzwerks.

### Die Musik

Unter den Geräten arbeitet **„Die Musik (Audioeingang)“** wie ein weiterer Controller: Ihre **Bässe**, **Mitten**, **Höhen** und ihre **Lautstärke** bewegen, was Sie wählen. Zum Beispiel bewegen die Bässe den Master einer Gruppe, ein Schlag der Bassdrum blitzt die Blinder und die Höhen erhöhen die Geschwindigkeit eines FX.

1. Drücken Sie **„Zuordnen“** und klicken Sie auf das, was Sie bewegen wollen.
2. Drücken Sie in der Leiste oben, neben **„Oder mit der Musik:“**, **Bässe**, **Mitten**, **Höhen** oder **Lautstärke**.

- Ein **Fader** folgt dem Pegel. Mit seinem **Minimum** und seinem **Maximum** wählen Sie, zwischen welchen Werten er sich bewegt.
- Eine **Taste** bleibt gedrückt, solange der Pegel über seiner **Schwelle** liegt (der Strich der Anzeige). Sie beginnt im Modus **Flash**.
- **Verstärkung**: wie stark der Pegel steigt. Das Programm passt sich schon von selbst daran an, wie laut die Musik ankommt.
- **Abfall**: wie lange er nach einem Schlag zum Sinken braucht.
- **„Eingang“** schaltet die Musik für alle ihre Zuordnungen aus: als ob sie schwiege. Im SHOW ist sie auch im Bereich [Rhythmus](show.md#bereichstypen), als **„Die Musik steuert das Licht“**.

**Alles stoppen** schaltet die Musik nicht aus: Der nächste Schlag startet das Ihre wieder. Das Scharfschalten der Spezialeffekte, der Show-Stopp, Blackout, Alles stoppen und das Ausblenden ins Schwarze lassen sich der Musik nicht zuordnen. Solange die **Spezialeffekte scharf sind**, drückt die Musik keine Taste und bewegt weder die Master und die Dimmer der Szenen noch die Fader der Playbacks und des SHOW (sie bleiben, wo sie waren): Nur die Hand löst sie aus. Den Eingang wählen Sie unter [Optionen › Audio](opciones.md#audio); diese Einstellungen gehören zum Computer, nicht zur Show.

### Wenn ein Controller getrennt wird

Ziehen Sie einen aktivierten MIDI-Controller bei laufendem Programm ab (oder löst sich sein Kabel, oder ein USB-Hub verliert den Strom), bleibt seine Zeile unter „Geräte“ mit seinem Universum und seinen Zuordnungen und zeigt in Orange **„Wartet auf den Anschluss“**. Was Sie darauf gedrückt hielten, wird losgelassen, als höben Sie den Finger: Ein Flash geht aus, ein Auslösen eines Spezialeffekts stoppt, und ein Show-Stopp, den Sie gerade hielten, wird nicht gesetzt (ein schon gesetzter bleibt gesetzt). Die Fader bleiben, wo sie waren, und scharfe Spezialeffekte bleiben scharf. Eine rote Meldung sagt es („APC mini mk2 wurde getrennt. Was es gedrückt hielt, wurde losgelassen; seine Zuordnungen kehren von selbst zurück, wenn Sie es wieder anschließen.“), und hat er Zuordnungen, bleibt die [Zustandsanzeige](directo.md#zustandsanzeige) rot, bis er zurück ist. Inzwischen wird nichts an ihn gesendet und auch nicht an ein anderes Gerät an seiner Stelle.

Schließen Sie ihn wieder an, öffnet das Programm ihn in ein bis zwei Sekunden von selbst und sendet alle seine LEDs erneut; ein Akai APC kehrt außerdem in seinen Modus zurück: „APC mini mk2 wieder verbunden: Modus und LEDs bereit“. Ein Fader mit „Fader abholen“, den Sie bewegt haben, während er getrennt war, lässt nichts springen: Er muss zuerst seinen Wert durchlaufen. Kommt nur sein Eingang zurück, funktioniert er und zeigt **„LEDs: warten auf den Anschluss“**, bis sein Ausgang zurück ist. Die anderen MIDI-Geräte werden nicht angetastet: weder beim Abziehen oder Anschließen dieses Geräts noch beim Anschließen oder Abziehen eines DMX-USB-Interfaces.

Eine Show, die ohne ihren Controller geöffnet wird, wartet auf ihn: Sie verwendet nie ein anderes MIDI-Gerät an seiner Stelle, sagt es („APC mini mk2 ist nicht verbunden: Seine Zuordnungen funktionieren, sobald es angeschlossen wird“; hat er Zuordnungen und ist „Rig beim Öffnen einer Show prüfen“ aktiviert, sagt es der Hinweis der Prüfung) und behält beim Speichern seinen Namen. Er funktioniert, sobald Sie ihn anschließen.

Gibt Windows ihm bei der Rückkehr den Namen eines zweiten gleichen Geräts („2- APC mini mk2“), verwendet das Programm ihn als seinen eigenen und sagt es („APC mini mk2 als „2- APC mini mk2“ verbunden“); die Show speichert weiter seinen Namen. Kommt er mit einem ganz anderen Namen zurück, wartet seine Zeile: Drücken Sie **„Anderes Gerät verwenden…“** und wählen Sie das Gerät; sein Universum und alle seine Zuordnungen gehen auf dieses über (die Show ändert sich). Die Taste gibt es auch bei MIDI-Controllern, die das Programm nicht kennt, um ihre Zuordnungen auf ein anderes Gerät zu übertragen, das noch keine hat. Zwei Controller mit genau demselben Namen lassen sich nicht unterscheiden: Ziehen Sie einen ab, kann der andere seinen Platz einnehmen, bis er zurück ist.

Ein angeschlossener Controller, der sich nicht öffnen lässt (ein anderes Programm verwendet ihn), erscheint rot, **„Lässt sich nicht öffnen: Vielleicht verwendet es ein anderes Programm“**, mit einer Meldung: Schließen Sie dieses Programm, dann öffnet sich der Controller in wenigen Sekunden von selbst. **„Erneut suchen“** sucht die fehlenden, schließt außerdem die angeschlossenen Controller kurz, öffnet sie wieder und sendet ihnen erneut ihren Modus und ihre LEDs, falls einer nicht mehr antwortet; nach dem Ruhezustand macht das Programm das von selbst. Ein neuer Controller, den die Show nicht verwendet, erscheint von selbst in der Liste; ist es ein Akai APC oder ein SMC-PAD über USB oder hat er Zuordnungen in dieser Show, sagt es eine Leiste auf den Einrichtungsseiten, **„Neuer MIDI-Controller: …“**, mit **„Aktivieren“**. In der SHOW, in Live und bei gesperrter SHOW gibt es keine Leiste, die die Tasten unter Ihrer Hand verschieben würde: Eine Meldung unten sagt es, „Neuer MIDI-Controller: … · in Zuordnungen › Geräte aktivieren“, und die Leiste wartet auf den Einrichtungsseiten. Er wird nie von selbst aktiviert.

> **Nicht mit echten Geräten getestet:** nur, dass Windows einen APC mini mk2 sieht, der abgezogen und wieder am selben USB-Anschluss eingesteckt wird. Noch zu testen: das Programm mit ihm, ein anderer USB-Anschluss, sehr schnelles Abziehen und Anschließen, das Aufwachen aus dem Ruhezustand, ein anderes Programm, das ihn verwendet, zwei gleiche Controller, der APC40 mkII und MIDI-Pads über Bluetooth.

## Lernmodus

Am schnellsten erstellen Sie Zuordnungen mit dem **Lernmodus**:

1. Aktivieren Sie den Eingang Ihres Geräts unter „Geräte“.
2. Drücken Sie die **Zielscheibe** in der oberen Leiste (oder **„Lernen“** auf dieser Seite). Die zuordenbaren Bedienelemente werden **violett** markiert; eine Zahl in der Ecke zeigt, wie viele Zuordnungen sie schon haben.
3. Klicken Sie auf ein Bedienelement des Programms: eine Szene unter Live, einen Master, eine Taste des Mischers, ein Playback…
4. Die violette Leiste zeigt „Bewegen Sie einen Regler Ihres Geräts oder drücken Sie eine Taste für: …“. Bewegen Sie den Fader, drücken Sie das Pad oder drücken Sie eine Taste.
5. Das Programm meldet „Zugeordnet: …“. Machen Sie mit dem nächsten Bedienelement weiter.
6. Drücken Sie **„Fertig“** (oder Esc), um den Modus zu verlassen.

Im Lernmodus bedient **Umschalt+Klick** das Bedienelement weiterhin, statt es zuzuordnen. **Esc** bricht das ausstehende Bedienelement ab; ein weiteres Esc verlässt den Modus. Die Taste „Zuordnungen“ in der violetten Leiste bringt Sie auf diese Seite.

Ein Bedienelement des Programms kann mehrere Zuordnungen haben (zum Beispiel ein Pad eines Controllers und eine Taste).

> **Tipp:** Wenn Sie eine Taste einer Akai APC oder ein Pad eines SMC-PAD über USB lernen, bringt die Zuordnung bereits die LEDs mit, die grün leuchten, solange das Element läuft. Lernen Sie sie von einer SHOW-Taste oder einem Playback, übernimmt sie statt Grün deren Farbe (siehe [Die Farben des SHOW auf den Pads](mapeos.md#die-farben-des-show-auf-den-pads)).

### Was sich zuordnen lässt

- **Obere Leiste**: die [Zustandsanzeige](directo.md#zustandsanzeige), GO, Stop, BeatGO, Grand Master, Blackout, Alles stoppen und „Effekte scharf schalten“.
- **Live**: jede Szene, ◀ ▶, Pause und Gruppen freigeben im Kopf, und in jeder Gruppe Freigeben, vorherige, nächste und Master.
- **Mischer**: in jedem Kanalzug der Dimmer, der Farbton, die Sättigung, das Stroboskop und sein Tempo, sowie die Tasten Voll, Blackout, Flash, Flash exkl. und Voll exkl.
- **Programmieren**: die Paletten.
- **Playbacks**: die Seitennamen, ◀ ▶ der Seiten, „Alle freigeben“, „Zurück“, das große GO, und bei jedem Playback sein ×, sein Name (auswählen), seine drei Tasten und sein Fader.
- **SHOW**: die Tasten und Fader (der ganze Fader, mit all seinen Elementen), ◀ ▶ der Playback-Bereiche und die Paletten der Bereiche [Paletten](show.md#paletten) (auf der in diesem Moment gewählten Gruppe).
- **Die Tab-Leiste** nicht: Im Lernmodus wechselt sie weiterhin die Seite. Um einen Tab mit einem Pad oder einer Taste zu öffnen, legen Sie auf dieser Seite eine Zuordnung [„Zu einem Tab wechseln“](mapeos.md#zu-einem-tab-wechseln) an, und für eine SHOW-Seite eine Zuordnung [„SHOW-Seite“](mapeos.md#show-seite).

## Die Liste der Zuordnungen

Unter **„Zuordnungen“** zeigt jede Zeile das Bedienelement des Geräts, was es steuert, und sein Verhalten. Ein violetter Punkt steht für eine Taste, ein blauer für einen Fader. Klicken Sie auf eine Zuordnung, um sie rechts zu bearbeiten, oder drücken Sie **„Hinzufügen“**, um eine leere zu erstellen.

Die Tastatur- und Controller-Tasten der Cue-Listen von QLC+ lassen sich als Zuordnungen übernehmen, und die Ihrer Cuelists gehen in die Kopie für QLC+ (siehe [Szenen](escenas.md#cuelists-und-qlc)).

## Eine Zuordnung bearbeiten

### Bedienelement

- **Der Typ**: **MIDI**, **OSC**, **„DMX-Eingang“**, **„Tastatur“** oder **„Die Musik“** (ihre Bässe, Mitten, Höhen oder Lautstärke).
- **Gerät**: ein bestimmtes oder **„Beliebiges Gerät“**.
- **MIDI**: **CC** oder **Note**, ihre Nummer (0–127) und der MIDI-**Kanal** (1–16).
- **OSC**: der Pfad, zum Beispiel `/scene/1`.
- **DMX-Eingang**: der **Kanal** (1–512).
- **Tastatur**: die Taste, zum Beispiel `Q` oder `F9`.
- **„Bedienelement lernen“**: Drücken Sie darauf und bewegen Sie das Bedienelement des Geräts, um alles oben Genannte auszufüllen.

### Steuert

Was die Zuordnung tut. Die **Tasten**:

| Ziel | Was es tut |
|---|---|
| Szene starten | Die gewählte Szene (oder „Die ausgewählte Szene“), in ihrer Gruppe. **„FX-Makro auf eine Gruppe…“** erstellt eine neue mit einem [FX-Makro](programar.md#fx-makros). |
| Szene N einer Gruppe | Die Szene, die an dieser Stelle der Gruppe steht (**Szenennummer**). |
| Gruppe freigeben / Nächste Szene einer Gruppe / Vorherige Szene einer Gruppe | In einer Gruppe oder in „Alle Gruppen“. |
| Blackout, Alles stoppen, Alles pausieren, Tap-Tempo, Auf die 1, BeatGO, GO, Stop | Wie ihre Tasten (GO und Stop wählen den Modus, wie in der oberen Leiste: Eine der beiden ist immer an). Die LED von Tap-Tempo blinkt im Tempo der Show. |
| DMX-Eingang | Nimmt das [ankommende DMX](salidas.md#ankommendes-dmx-mischen) in die Lichter hinein und heraus. Aus, wenn die Show keine Eingänge hat. |
| Palette | Die Palette auf ihren eigenen Fixtures oder auf einer Fixture-Gruppe, mit ihrer Einblend- und Ausblendzeit. |
| Mischer: Voll, Blackout, Flash, Flash exklusiv, Voll exklusiv, Stroboskop | Im gewählten Kanalzug des Mischers. |
| Playback: GO, Zurück, Pause / Zurück, Flash, Freigeben, Auswählen | Auf einem Playback. |
| Playback: zu einem Cue | Springt zum angegebenen **Cue** (1 ist der erste in der Liste). |
| GO des ausgewählten Playbacks / Zurück des ausgewählten Playbacks | Wie das große GO und „Zurück“ unter Playbacks. |
| Playback-Seite N / nächste / vorherige | Wechselt die Playback-Seite. |
| Alle Playbacks freigeben | Wie „Alle freigeben“. |
| Spezialeffekte scharf schalten | Schaltet die [geschützten Spezialeffekte](directo.md#geschützte-spezialeffekte) scharf oder entschärft sie. |
| Show-Stopp (1 s halten) | Eine Sekunde gehalten, löst den [Show-Stopp](directo.md#show-stopp) aus oder hebt ihn auf. |
| Zurückholen, was lief | Bis 10 s nach Alles stoppen oder Gruppen freigeben (in „Alle Gruppen“, nicht in einer einzelnen) startet sie wieder, was diese gestoppt haben; nach einem unerwarteten Beenden holt sie auch zurück, was vor dem Beenden lief (ihre LED leuchtet, solange es angeboten wird). |
| Ausblenden auf Schwarz | Nimmt das Licht in ihrer **Zeit** herunter (Standard 3 s; die Liste zeigt „Ausblenden auf Schwarz — 3 s“) und schaltet dann den Blackout ein. |
| Live-Zustand | Meldet, dass Sie die Probleme der [Zustandsanzeige](directo.md#zustandsanzeige) gesehen haben: Ihr Pad hört auf zu blinken. Sonst ändert es nichts, und die Aktionen der Cues drücken es nie. |
| Zu einem Tab wechseln | Öffnet die Seite, die Sie darunter wählen, auch wenn sie in der Leiste ausgeblendet ist. Siehe [Zu einem Tab wechseln](mapeos.md#zu-einem-tab-wechseln). |
| SHOW-Seite / Nächste SHOW-Seite / Vorherige SHOW-Seite | Die SHOW auf dem Bildschirm auf dieser Seite, auch gesperrt. Siehe [SHOW-Seite](mapeos.md#show-seite). |
| Shift: gehalten tun die Bedienelemente etwas anderes | Solange Sie es halten, führen die Bedienelemente ihre Zuordnungen **„Mit gehaltenem Shift“** aus. Siehe [Shift und Bänke](mapeos.md#shift-und-bänke). |
| Bank: nächste 8 Gruppen / Bank: nächste 8 Szenen | Die Zuordnungen, die den Bänken folgen, gehen zu den nächsten 8; nach den letzten zu den ersten. |
| OSC senden / MIDI senden | Schickt eine Nachricht an ein anderes Programm, etwa das Video. Siehe [OSC und MIDI senden](mapeos.md#osc-und-midi-senden). |

Die **Fader**:

| Ziel | Was er bewegt |
|---|---|
| Grand Master | Den GM. |
| Master einer Gruppe | Den Master dieser Gruppe. |
| Live-Tempo einer Gruppe | Das Live-Tempo der Szenen, die in dieser Gruppe laufen (×1 in der Mitte). |
| Live-Dimmer einer Szene / Live-Tempo einer Szene / Live-Größe einer Szene / Live-Phase einer Szene | Die Live-Schieberegler der gewählten Szene (oder „Die ausgewählte Szene“). Die Größe (0–200 %, 100 % in der Mitte) und die Phase (0–359°) sind die ihrer FX. |
| BPM | Das Tempo. |
| Mischer: Dimmer, Farbton, Sättigung, Stroboskop-Tempo | Im gewählten Kanalzug. |
| Fader der SHOW | Einen ganzen SHOW-Fader. |
| Playback: Fader | Den Fader eines Playbacks. |
| Cue-Tempo (alle Cuelists) | Das [Tempo aller Cuelists](playbacks.md#cue-tempo): unten ×0,1, in der Mitte ×1, oben ×10. |
| Live-Zeit eines Playbacks / Live-Zeit des ausgewählten Playbacks | Die [Zeit des Cues](playbacks.md#live-zeit), der gerade überblendet. Als Fader: in der Mitte die Zeit, mit der er begonnen hat, unten ×0,1 und oben ×10. Als Endlos-Encoder oder mit Tastendrücken: 10 % mehr oder weniger pro Schritt. |

Für die Playbacks wählen Sie die **Seite** („Aktuelle Seite (folgt)“, die der angezeigten Seite folgt, oder eine feste) und die Nummer des **Playbacks**. Mit **„Oder eine Cuelist oder Szene, egal wo“** wirkt die Zuordnung auf diese Cuelist oder Szene auf jedem Playback, auf dem sie liegt. Bei „zu einem Cue“ sehen Sie, zu welchem Cue es gerade führt („Jetzt: Cue 3 von Song 1“).

### Die ausgewählte Szene

Bei „Szene starten“, „Live-Dimmer einer Szene“, „Live-Tempo einer Szene“, „Live-Größe einer Szene“ und „Live-Phase einer Szene“ beginnt die Liste der Szenen mit **„Die ausgewählte Szene“**. Diese Zuordnung wirkt auf die Szene, die Sie zuletzt gedrückt haben.

- **So wird eine Szene ausgewählt**: Sie drücken sie in Live, auf einer Taste der SHOW, auf einem Controller oder auf dem Smartphone, oder Sie starten sie mit „Nächste Szene einer Gruppe“ oder „Vorherige Szene einer Gruppe“.
- **Das ändert sie nicht**: die Fader der SHOW, die Playbacks, die Aktionen der Cues und „Testen“ in Szenen.
- Sie bleibt ausgewählt, wenn sie stoppt. Sie wird nicht gespeichert: Wenn Sie eine Show öffnen oder eine neue beginnen, gibt es keine.
- Unter der Liste sehen Sie, welche es gerade ist („Jetzt: Strophe“). Ohne eine tut die Zuordnung nichts und ihre LED bleibt aus.
- Eine Taste startet, stoppt oder blitzt die Szene, die beim Drücken ausgewählt ist, in ihrer Gruppe und nach GO / Stop. Ihre LED zeigt den Zustand dieser Szene.
- Bei einem absoluten Fader wird **„Fader abholen (ohne Motor)“** eingeschaltet: Wechselt die Szene, springt der Pegel nicht. Der Fader übernimmt, wenn er den Pegel der neuen Szene erreicht. Sie können es ausschalten.
- In Live hat die ausgewählte Szene einen dünnen Balken an ihrem unteren Rand, solange eine Zuordnung „Die ausgewählte Szene“ verwendet, oder im Lernmodus.

Beispiel: Die Pads der APC starten Szenen und wählen sie so aus. Ein Drehregler geht auf „Live-Tempo einer Szene“ › „Die ausgewählte Szene“. Er ändert das Tempo der Szene, die Sie zuletzt gedrückt haben.

### Zu einem Tab wechseln

**„Zu einem Tab wechseln“** öffnet eine Seite des Programms mit einem Pad, einer Taste, OSC oder einem DMX-Eingang, auch wenn sie in der [Tab-Leiste](index.md#die-tab-leiste) ausgeblendet ist. Wählen Sie den Tab unter **Steuert**. So kann jeder Tab eine Taste bekommen, auch die ohne F-Taste, wie der [Monitor](monitor.md). Und eine Reihe Pads einer APC kann zur Tab-Leiste werden.

- Es wirkt beim Drücken und hat kein **Verhalten**.
- Es fragt nie nach dem Passwort: Ist der Bildschirm dieser Seite gesperrt, wechselt die Seite nicht, und ein Hinweis sagt es.
- Bei gesperrter SHOW oder mit einem offenen Dialog oder Menü passiert nichts: Hinter ihnen wechselt keine Seite.
- Im Lernmodus, mit einem ausstehenden Bedienelement, wird das Pad beim Drücken diesem zugeordnet, und die Seite wechselt nicht.
- Seine LED zeigt **„Auf dem Bildschirm“**, solange diese Seite zu sehen ist, und sonst **„Eine andere Seite“**.
- Es lässt sich nicht in die SHOW bringen und nicht vom Smartphone oder von einer Cue aus drücken: Das Smartphone wechselt nie die Seite dieses Computers.
- Eine Zuordnung zu einem Tab, den diese Version nicht hat (aus einer Show einer neueren Version), bleibt, wie sie ist, und tut nichts: Die Liste zeigt „(nicht in dieser Version)“, und „Prüfen“ zählt sie zu den Zuordnungen, die nichts mehr steuern.

Nicht an den Controllern getestet.

### SHOW-Seite

**„SHOW-Seite“** bringt die SHOW auf der Seite auf den Bildschirm, die Sie unter **Steuert** wählen. **„Nächste SHOW-Seite“** und **„Vorherige SHOW-Seite“** gehen zur Nachbarseite der Seite, die die SHOW gerade zeigt. So wechselt eine Reihe Pads die Seiten der SHOW, ohne den Bildschirm zu berühren, auch im Kiosk.

- Es wirkt beim Drücken und hat kein **Verhalten**.
- Es funktioniert auch bei gesperrter SHOW (dem Kiosk), ohne sie zu entsperren, und fragt nie nach dem Passwort.
- Mit einem offenen Dialog oder Menü passiert nichts. Nach der letzten Seite tut „nächste“ nichts, und vor der ersten „vorherige“ ebenso wenig: Es springt nicht an den Anfang zurück.
- Es folgt seiner Seite, auch wenn Sie sie verschieben oder umbenennen. Löschen Sie sie, zeigt die Liste „gelöschte Seite“, es tut nichts, und „Prüfen“ zählt es zu den Zuordnungen, die nichts mehr steuern.
- Im Lernmodus, mit einem ausstehenden Bedienelement, wird das Pad beim Drücken diesem zugeordnet, und die Seite wechselt nicht.
- Seine LED: bei „SHOW-Seite“ **„Auf dem Bildschirm“**, solange die SHOW diese Seite zeigt, und sonst **„Eine andere Seite“**; bei „nächste“ und „vorherige“ an, solange es eine Seite gibt, zu der es gehen kann.
- Es lässt sich nicht in die SHOW bringen und nicht vom Smartphone oder von einer Cue aus drücken.

Nicht an den Controllern getestet.

### OSC und MIDI senden

**„OSC senden“** und **„MIDI senden“** schicken eine Nachricht an ein anderes Programm, etwa das Video oder den Ton, zusammen mit dem Licht. Senden können sie ein zugeordnetes Bedienelement, eine SHOW-Taste, eine Cue in ihren Aktionen beim Start und eine Szene, wenn sie startet oder stoppt (in Live, in ihren Eigenschaften, **„Nachrichten…“**).

- **OSC**: die **Adresse** (zum Beispiel `/ebene1/clip2`), der **Wert** sowie die **IP** und der **Port** des anderen Programms. Beim Wert ist `1` eine ganze Zahl, `0.5` eine Dezimalzahl und alles andere ein Text; bleibt er leer, geht die Nachricht ohne Wert raus. Die IP `127.0.0.1` ist dieser Computer selbst.
- **MIDI**: das **Gerät**, die **Nachricht** (Note, Control oder Program Change), der **Kanal**, die **Nummer** und der **Wert**. Das Gerät braucht seinen Eingang und sein Feedback eingeschaltet unter **Geräte**. Eine Note wird gleich danach von selbst losgelassen.
- **„Jetzt senden“** schickt sie ab, zum Ausprobieren.

Ein Bedienelement oder eine Taste sendet beim Drücken; beim Loslassen geht nichts raus. Die Nachrichten einer Szene werden in der Show gespeichert, beim Duplizieren aber nicht kopiert. Beim Zurückholen dessen, was lief, werden ihre Startnachrichten noch einmal gesendet; beim Aktualisieren einer laufenden Szene nicht.

### Das Tempo der Show senden

Ein MIDI-Gerät kann das BPM der Show als **MIDI-Clock** bekommen: Das Videoprogramm oder eine Drum Machine laufen dann mit dem Licht. Schalten Sie unter **Geräte** seinen Eingang, sein Feedback und **„Tempo senden“** ein. Das wird in der Show gespeichert. Die Controller, die das Programm kennt, haben diese Option nicht.

- Für ein anderes Programm auf diesem Computer brauchen Sie einen virtuellen MIDI-Port. Wählen Sie ihn in diesem Programm als Clock-Eingang.
- Beim Einschalten bekommt es ein „Start“ auf dem ersten Schlag des nächsten Takts. **„Auf die 1“** sendet in diesem Moment ein weiteres.
- Wenn Sie **Tap** benutzen, erreicht die Clock den neuen Schlag innerhalb von ein, zwei Schlägen, ohne Sprünge.

Nicht mit einem Videoprogramm getestet.

### Shift und Bänke

Mit **Shift** kann ein Pad oder ein Fader zwei Dinge tun. Ordnen Sie eine Taste des Controllers „Shift: gehalten tun die Bedienelemente etwas anderes“ zu. Solange Sie sie halten:

- Bedienelemente mit einer Zuordnung **„Mit gehaltenem Shift“** führen nur diese aus. Die übrigen bleiben gleich.
- Ihre LEDs zeigen, was sie jetzt tun, und Fader mit „Fader abholen“ müssen ihren Pegel erneut erreichen.
- Beim Loslassen eines Pads wird losgelassen, was es gedrückt hat, auch wenn Sie Shift vorher losgelassen haben.

Um eine Zuordnung mit Shift zu lernen, halten Sie Shift und bewegen Sie das Bedienelement: Die Liste zeigt sie als „Shift + …“. Es gibt ein Shift für alle Controller.

Die **Bänke** reichen über die ersten 8 Gruppen und Szenen hinaus. Jeder Druck auf „Bank: nächste 8 Gruppen“ oder „Bank: nächste 8 Szenen“ geht zur nächsten Bank, und eine Meldung sagt, welche zu sehen ist. Es ändern sich die Zuordnungen mit **„Folgt den Bänken“**: In der zweiten Bank gilt die der Gruppe 1 für Gruppe 9 und die der Szene 3 für Szene 11. Wo es keine Gruppe oder Szene gibt, bleibt das Pad dunkel.

Nicht an den Controllern getestet.

### Verhalten

Bei den **Tasten**:

- **„Umschalten: jeder Druck an / aus“**: Jeder Druck schaltet ein oder aus. Bei einer Szene heißt dieser Modus **„Drücken: je nach GO / Stop“** und startet oder stoppt sie je nach GO und Stop in der oberen Leiste.
- **„Flash: solange gedrückt“**.
- **„Nur an“** / **„Nur aus“**.

Die Playback-Tasten wirken beim Drücken, außer Flash, und haben diese Option nicht.

Bei **„Spezialeffekte scharf schalten“** schaltet „Umschalten: jeder Druck an / aus“ scharf oder entschärft, „Nur an“ schaltet scharf, „Nur aus“ entschärft, und „Flash: solange gedrückt“ hält sie scharf, solange Sie drücken. **„Show-Stopp“**, **„Zurückholen, was lief“** und **„Ausblenden auf Schwarz“** haben diese Option nicht: Der Show-Stopp zählt, wie lange Sie halten und wann Sie loslassen (geht die Loslassen-Meldung verloren, wechselt er trotzdem nach der Sekunde, und das nächste Mal geht es wie immer); die anderen beiden wirken beim Drücken. Cue-Aktionen schalten die Effekte nie scharf, lösen keinen Show-Stopp aus, holen nichts zurück und blenden nicht auf Schwarz aus.

Der Flash eines Playbacks nutzt den Anstieg und den Abfall dieses Playbacks (siehe [Eigenschaften eines Playbacks](playbacks.md#eigenschaften-eines-playbacks)). Mit „Oder eine Cuelist oder Szene, egal wo“ nutzt er die des ersten Playbacks, auf dem sie liegt; liegt sie auf keinem Playback, geht es sofort. Bei „Umschalten“ steigt er wieder, wenn Sie während des Abfalls drücken.

Bei den **Fadern**:

- **„Absolut: folgt dem Fader“**.
- **„Inkrementell: jeder Druck ein Schritt“** (für Tasten, die hoch- oder herunterzählen).
- **„Relativ: Endlos-Encoder“** und **„Relativ: Encoder, 1 auf und 127 ab“** (Endlos-Encoder).
- **„Von“** … **„bis“**: der Bereich, von 0 bis 100 %. **„Invertieren“** kehrt ihn um.
- **„Schritt %“** und **„Schleife“** (inkrementell und relativ).
- **„Fader abholen (ohne Motor)“** (absolut): Der Fader des Controllers steuert den Pegel erst, nachdem er ihn erreicht hat, ohne Sprünge. Ein Motorfader braucht das nicht. Beim A/B-Fader eines Playbacks sagt der erste Wert nur, wo er steht; danach muss der Fader des Controllers den auf dem Bildschirm erreichen.

### Feedback

Bei MIDI oder OSC sorgt **„Feedback“** dafür, dass das Programm **die Taste des Geräts beleuchtet** oder **seinen Motorfader bewegt**. Gesendet wird nur, was sich ändert.

Ein Motorfader (absolut) bewegt sich nicht, während Sie ihn bewegen. Das Programm wartet, bis Sie ihn 0,4 s ruhen lassen, und korrigiert ihn nur, wenn sein Ziel auf einem anderen Wert gelandet ist, zum Beispiel weil etwas anderes es geändert hat. Solange Sie ihn nicht berühren, bewegen ihn der Bildschirm, eine andere Playback-Seite oder ein anderes Bedienelement sofort. Encoder und Tasten warten nicht.

Für die LEDs der MIDI-Tasten:

1. Wählen Sie unter **„LEDs von“** **„Beliebiger Controller (Zahlen)“** oder Ihren Controller: **Akai APC mini**, **Akai APC mini mk2**, **Akai APC40 mkII** oder **SMC-PAD**.
2. Wählen Sie für **„An“**, **„Aus“**, **„Pausiert“** und bei Szenen **„Beim Überblenden“** die Farbe in den Farbfeldern (bei einer APC) oder geben Sie bei jedem anderen Controller den Wert ein (0–127).
3. Wählen Sie bei den RGB-Pads auch, wie sie leuchten: **„Gedimmt“**, **„Voll“**, **„Pulsierend“** oder **„Blinkend“** bei der APC mini mk2 und dem SMC-PAD und **„Dauerhaft“**, **„Pulsierend“** oder **„Blinkend“** bei der APC40 mkII. Pulsierend oder blinkend wechselt das Pad zwischen der Farbe und dunkel. Ohne Auswahl leuchtet „An“ **„Voll“** (bei der APC40 mkII **„Dauerhaft“**), „Aus“ **„Gedimmt“** (bei der APC40 mkII **„Dauerhaft“**) und „Beim Überblenden“ **„Pulsierend“**.

**„Beim Überblenden“** (bei „Szene starten“ und „Szene N einer Gruppe“): Schalten Sie **„Eigene Farbe beim Überblenden“** ein, dann zeigt die Taste diese Farbe, solange die Szene mit ihrer Überblendung einsetzt und solange sie mit ihrer ausblendet. Bei einer Cuelist zeigt sie die Farbe, solange ihre Cue überblendet. Ohne diese Option zeigt die Einblendung die Farbe von „An“ und die Ausblendung die von „Aus“. Eine pausierte oder wartende Szene leuchtet wie „Pausiert“.

Beim Lernen eines Pads einer Akai APC: **„Spezialeffekte scharf schalten“** leuchtet rot, solange sie scharf sind, sonst dunkel (rot mit 100 % auf der APC mini mk2); **„Show-Stopp“** rot, solange er an ist, und rot blinkend, während Sie halten; **„Zurückholen, was lief“** gelb, solange es geht (pulsierend auf der APC mini mk2 und der APC40 mkII); **„Ausblenden auf Schwarz“** leuchtet, solange es ausblendet. Tasten mit nur einer LED leuchten wie gewohnt (der Show-Stopp blinkt, während Sie halten). Nicht an den Controllern getestet.

**„Live-Zustand“** hat vier Zustände: **„Neuer Fehler“**, **„Alles in Ordnung“**, **„Warnung“** und **„Fehler gesehen“** (dieser immer mit seiner Farbe: Er hat keinen Schalter). Beim Lernen auf einem Pad einer APC mini mk2 oder einer APC40 mkII: Magenta blinkend bei einem neuen Fehler, Magenta bei einem gesehenen Fehler, Orange nur bei Warnungen und dunkel, wenn alles in Ordnung ist (ein grün leuchtendes Pad bedeutet in den Vorlagen „läuft“). Bei einem von Hand angelegten Pad einer der beiden (unter **„Steuert“** gewählt, auch bei einem Pad, das vorher etwas anderes steuerte) leuchtet ohne Auswahl „Neuer Fehler“ **„Blinkend“** und „Fehler gesehen“ **„Voll“** (bei der APC40 mkII **„Dauerhaft“**) in der Farbe von „Neuer Fehler“ (oder der von „Beim Überblenden“, wenn es sie von einer Szene mitbrachte), solange Sie keine andere wählen; was Sie in seinen Zeilen wählen, hat Vorrang. Ein Pad, das vorher etwas anderes steuerte, behält seine Farben und die Leuchtart von „Warnung“, es sei denn, „Warnung“ sähe dann aus wie „Neuer Fehler“ oder „Fehler gesehen“: Dann leuchtet „Warnung“ **„Pulsierend“**; war es grün, wählen Sie andere Farben, denn grün leuchtend bedeutet „läuft“. Die APC mini der ersten Generation hat keine weiteren Farben: Rot blinkend bei einem neuen Fehler, Rot bei einem gesehenen und Gelb blinkend bei Warnungen; legen Sie es weit weg vom Pad für „Spezialeffekte scharf schalten“. Bei einem von Hand angelegten Pad der APC mini der ersten Generation ist Blinken nur ein weiteres Farbfeld (die mit „~“, etwa „Rot, blinkend“), auf einem anderen Controller nur eine weitere Zahl: Jeder Zustand leuchtet mit dem Farbfeld oder der Zahl, die er hat, und „Fehler gesehen“ ohne eigenen Wert wie „Neuer Fehler“. Ein Druck darauf heißt „verstanden“: Die aktuellen Probleme, auch die Warnungen, gelten als gesehen, und das Pad hört auf zu blinken; ein neues lässt es wieder blinken. Das Pad eines abgezogenen Controllers kann nichts zeigen. Nicht an den Controllern getestet.

Die LEDs des Controllers gehen aus, wenn Sie das Programm schließen, eine Zuordnung löschen oder einem anderen Bedienelement zuweisen, eine andere Show öffnen oder das Gerät oder sein Feedback deaktivieren.

### Die Farben des SHOW auf den Pads

Ein RGB-Pad einer Akai APC (APC mini mk2 oder APC40 mkII), das Sie von einer **SHOW-Taste** lernen, leuchtet in der Farbe dieser Taste: voll, solange sie läuft, gedimmt, solange sie aus ist (bei der APC40 mkII ein dunklerer Ton derselben Farbe), und pulsierend, wenn sie pausiert. Ändern Sie die Farbe der Taste, ändert sich das Pad mit; verschieben Sie die Taste in ihrem Abschnitt, folgt ihr das Pad. Eine Taste mit **„Flash: solange gedrückt“** ergibt ein Pad mit Flash. Die APC mini der ersten Generation hat nur Grün, Rot und Gelb: Das Pad nimmt die ähnlichste Farbe und geht aus, wenn nichts läuft; bei einer blauen, cyanfarbenen, violetten, weißen oder grauen Taste behält es seine eigenen Farben. Eine Taste ohne eigene Farbe gibt dem Pad das Blau, das sie im Design „Dunkel“ und auf dem Smartphone hat, auch wenn Sie ein anderes Design verwenden.

Die Pads, die Sie von den Tasten eines **Playbacks** lernen (GO, Pause/Zurück, Flash), übernehmen die Farbe des Playbacks: seine eigene oder, wenn es keine hat, die seines Szenentyps. Sie folgen dem Playback auf diesem Platz: Wechseln Sie die Playback-Seite, übernehmen sie die Farbe des Playbacks der neuen Seite; ist der Platz leer, bleiben sie, wie sie waren.

Im Zuordnungs-Editor zeigt **„LED-Farbe“**, woher sie kommt („Von der SHOW-Taste: Rot · Hauptseite“):

- **„Im SHOW suchen“**: die SHOW-Tasten, die dasselbe tun wie die Zuordnung, mit ihrer Farbe. Wählen Sie eine, und das Pad übernimmt ihre Farbe.
- **„Eigene Farben“**: hebt die Verknüpfung auf. Das Pad behält seine Farben, und Sie können sie in den Farbfeldern wählen.
- **„Aus“**: **„Seine Farbe, gedimmt“** oder **„Dunkel“**.

Ist seine Taste nicht mehr da (zum Beispiel, weil Sie ihren Abschnitt gelöscht haben), übernimmt das Pad die Farbe der Taste, die anderswo im SHOW dasselbe tut; gibt es mehrere in verschiedenen Farben, behält es seine bisherigen, bis Sie eine wählen. Alles stoppen, Tap und BeatGO haben keinen Zustand: Ihr Pad leuchtet gedimmt und voll, solange Sie es halten. Die Pads von **„Spezialeffekte scharf schalten“**, **„Show-Stopp“**, **„Zurückholen, was lief“**, **„Ausblenden auf Schwarz“** und **„Live-Zustand“** behalten immer ihre eigenen Farben; Tasten mit nur einer LED und Tastaturtasten haben keine Farbe.

Für die Pads eines Controllers, der schon Zuordnungen hat (zum Beispiel aus „Alles zuordnen“), öffnen Sie **„Alles zuordnen“** in seiner Zeile unter „Geräte“ und wählen **„Farben des SHOW übernehmen“**. Jedes Pad, das dasselbe tut wie eine SHOW-Taste, übernimmt ihre Farbe, und die Tasten eines Playbacks ohne Taste im SHOW die des Playbacks. Eine Meldung sagt, wie viele Pads eine Farbe übernommen haben und wie viele dasselbe tun wie Tasten mehrerer Farben: Wählen Sie für diese eine mit „Im SHOW suchen“. Pads, die schon eine Farbe übernehmen, ändern sich nicht.

In der Liste der Zuordnungen zeigt ein Quadrat die Farbe, in der jedes Pad leuchtet, mit einem Kettenglied, wenn es die einer SHOW-Taste oder eines Playbacks ist. Die Verknüpfung wird mit der Show gespeichert.

> **Nicht mit echten Geräten getestet:** wie ähnlich die Farben der Pads denen auf dem Bildschirm sind, ob gedimmt gut von aus zu unterscheiden ist, die dunklen Töne der APC40 mkII und das Timing der MIDI-Meldungen. Die Farben stammen aus der Farbtabelle jedes Controllers.

### Duplizieren und löschen

**„Duplizieren“** erstellt eine Kopie der Zuordnung (nützlich für ein anderes Gerät oder einen anderen Kanal), und **„Löschen“** entfernt sie. Vorher wird gefragt. In der Liste wechseln **↑** und **↓** zwischen den Zuordnungen, **Entf** löscht die ausgewählte und **„Suchen…“** filtert sie.

## Tastatur

Tastaturzuordnungen funktionieren auf jeder Seite und haben Vorrang vor Tastenkürzeln des Programms, die dieselbe Taste verwenden. Sie lösen nicht aus, während Sie in ein Textfeld schreiben (unter Programmieren, solange die Befehlszeile die Tastatur hat), und auch nicht bei gedrückter Strg- oder Alt-Taste. Die SHOW-Tasten haben außerdem ihre eigene Tastaturtaste, die nur auf der Seite Show funktioniert (siehe [Show](show.md#optionen-einer-taste)). Die **Pause**-Taste ist die des [Show-Stopps](directo.md#show-stopp) (zweimal gedrückt) und lässt sich nicht anlernen. Hatte eine Show schon eine Zuordnung auf Pause, tut Pause weiter, was diese Zuordnung tut, und nicht den Show-Stopp, der weiter über eine SHOW-Taste, ein Pad oder das Smartphone geht: Beim Öffnen sagt es einmal eine Meldung („Diese Show hat eine Zuordnung auf der Pause-Taste: …“), ihre Zeile erscheint orange („Taste PAUSE (statt des Show-Stopps)“), und der Editor warnt unter der Taste. Löschen Sie sie oder geben Sie ihr eine andere Taste, um den Show-Stopp auf Pause zu haben. Eine Tastaturzuordnung auf „Show-Stopp“ mit einer anderen Taste wird 1 s gehalten, wie ein Pad (auf einem Laptop ohne Pause); verliert das Programm die Tastatur, während Sie sie halten (ein anderes Fenster, eine Meldung von Windows), wird sie losgelassen, und nichts ändert sich.

## Vorlagen für Akai APC

**„Alles zuordnen“** weist einen ganzen Controller auf einmal zu. Sie finden es bei jedem MIDI-Gerät im Tab „Geräte“:

1. Drücken Sie **„Alles zuordnen“** bei Ihrem Controller.
2. Wählen Sie die Vorlage:
   - **„Akai APC mini → Gruppen“** / **„Akai APC mini mk2 → Gruppen“**
   - **„Akai APC mini → Playbacks“** / **„Akai APC mini mk2 → Playbacks“**
   - **„Akai APC40 mkII → Playbacks“**
   - **„SMC-PAD → Gruppen“** (siehe [Das SMC-PAD über USB](mapeos.md#das-smc-pad-über-usb))
3. Lesen Sie, was jedes Bedienelement tut, und drücken Sie **„Zuordnen“**. Die bisherigen Zuordnungen dieses Geräts werden ersetzt; war sein Eingang aus, wird er aktiviert.

**→ Gruppen** (APC mini und mk2): Jede Pad-Spalte startet die Szenen einer Gruppe (grün: läuft; gelb: bereit; aus: keine Szene). Die Fader sind die Master der Gruppen und der letzte der Grand Master. Die Tasten unter den Pads geben die Gruppen frei; die rechten sind Gruppenbank, Szenenbank, Pause, Tap, BeatGO, vorherige, nächste und Flash. Mit gehaltenem Shift macht jedes Pad den Flash seiner Szene, jeder Fader ist das Tempo seiner Gruppe, und die erste rechte Taste ist Blackout und die letzte Alles stoppen. Die Fader holen den Pegel ab.

**→ Playbacks** (APC mini und mk2): Jede Spalte ist ein Playback 1-8 der aktuellen Playback-Seite: sein Fader (holt den Pegel ab) und, von unten, GO, Pause/Zurück, Flash und seine ersten 5 Cues (Cue 1 oben). Die Taste unter den Pads gibt es frei. Der letzte Fader ist der Grand Master; die rechten Tasten sind vorherige und nächste Seite, GO und Zurück des ausgewählten Playbacks, Blackout (mit Shift), Tap, BeatGO und Alles stoppen (mit Shift). Ist der Fader eines Playbacks auf A/B (siehe [Der Fader](playbacks.md#der-fader)), ist jeder Weg des APC-Faders ein GO, dessen Überblendung Sie von Hand machen.

**→ Playbacks** (APC40 mkII): Jede Spur ist ein Playback 1-8 der aktuellen Seite: sein Fader, GO auf der Track-Taste, Pause/Zurück auf S, Flash auf Record Arm, Auswählen und Freigeben, und seine ersten 5 Cues auf den Clips (grün: läuft; grün pulsierend: die nächste; blau gedimmt: die übrigen). Die Scene-Tasten wechseln zu den Seiten 1-5, die Bank-Tasten ändern Seite und Gruppe, und Play und Record sind GO und Zurück des ausgewählten Playbacks. Die Device-Regler sind die Fader der Playbacks 9-16, die Track-Regler die Master der ersten Gruppen.

Der APC mini mk2 wechselt von selbst in den Session-Modus und der APC40 mkII in den Ableton-Modus: beim Start des Programms, beim Öffnen einer Show, wenn Sie sein Feedback aktivieren, wenn Sie ihn wieder anschließen, und mit „Alles zuordnen“. Im Note- oder Drum-Modus erreichen die Pads des mk2 die Zuordnungen nicht.

> **Tipp:** Nach „Alles zuordnen“ erscheint jedes Bedienelement als normale Zuordnung in der Liste: Sie können jede einzelne ändern oder löschen, ohne die anderen zu berühren.

**Eigene Vorlagen:** Im selben Menü speichert **„Zuordnungen als Vorlage speichern…“** die Zuordnungen des Controllers mit den Farben seiner LEDs in einer `.dtcmap`-Datei. **„Mit einer eigenen Vorlage…“** wendet sie auf jeden Controller an, in dieser oder einer anderen Show, und ersetzt die Zuordnungen dieses Geräts. Jedes Bedienelement geht an das, was in jener Show denselben Namen hat (seine Szene, seine Gruppe, seine Palette oder seine SHOW-Seite); Playbacks gehen nach Seite und Nummer. Was fehlt, tut nichts, und eine Meldung sagt, wie viel fehlt. Zuordnungen von SHOW-Fadern gehen nur zwischen Shows mit denselben Seiten über, etwa zwei Versionen derselben Show. Nutzen Sie sie auf einem Controller desselben Modells: Jedes Modell hat eigene Noten und Farben.

## Das SMC-PAD über USB

Das **SMC-PAD** (16 farbige Pads, 8 Drehregler und 5 Tasten) erhält seine Farben vom Programm, wenn es **über USB angeschlossen** ist: Aktivieren Sie es unter „Geräte“ mit seinem Namen, **SMC-PAD** (seine anderen Anschlüsse, „MIDIIN2 (SMC-PAD)“ und „MIDIIN3 (SMC-PAD)“, sind nicht nötig). Seine Pads haben dieselben Farben wie die des APC mini mk2 und leuchten auf dieselben Arten, auch mit den [Farben des SHOW](mapeos.md#die-farben-des-show-auf-den-pads). Seine Drehregler und Tasten lassen sich zuordnen, haben aber kein Licht.

- **Über Bluetooth** wird es genauso zugeordnet, aber seine Pads nehmen keine Farben an. Hatten Sie es schon über Bluetooth zugeordnet, schließen Sie es über USB an, drücken Sie in der Zeile seines Bluetooth-Anschlusses **„Anderes Gerät verwenden…“** und wählen Sie **SMC-PAD**: Alle seine Zuordnungen gehen auf USB über, nun mit Farben.
- **„Alles zuordnen“ › „SMC-PAD → Gruppen“**: Jede Pad-Spalte startet die ersten 4 Szenen einer Gruppe, von oben (grün: läuft; gelb: bereit; aus: keine Szene): die Gruppen 1-4 mit leuchtendem PAD BANK und 5-8 mit dunklem. Die Drehregler sind die Master der Gruppen und holen den Pegel ab. ◀ wechselt die Gruppenbank, ▶ die Szenenbank, Play ist BeatGO, Stop ist Alles stoppen und Aufnahme ist Shift. Mit gehaltenem Shift starten die Pads die Szenen 5-8, die Drehregler sind das Tempo der Gruppen, Play ist Tap und Stop ist Blackout.
- **Mit dunklem PAD BANK** ändern sich die Noten seiner Pads mit der Oktave des Geräts. Die Vorlage verwendet die, die es beim Anschließen hat.
- **Solange Sie ein Pad drücken**, ändert das Gerät dessen Licht von selbst; beim Loslassen kommt die Farbe des Programms zurück.
- **Seine eigenen Farben gehen nicht verloren**: Das Programm speichert nichts in seinem Speicher. Sie kommen zurück, wenn Sie es deaktivieren, sein Feedback ausschalten, das Programm schließen oder es abziehen.

> **Nicht mit echten Geräten getestet:** An einem echten SMC-PAD wurden die Farben, die Helligkeiten und das Pulsieren gesehen, mit einem eigenen Test. Noch offen: die Verwendung mit dem Programm in einer Show, über Stunden und mit einer anderen Version des Geräts.

## Monitor

**„Monitor“** zeigt die **ein- und ausgehenden Nachrichten**: Uhrzeit, **IN** oder **OUT**, das Gerät (oder „Tastatur“), die Nachricht und ihren Wert. Bewegen Sie ein Bedienelement eines aktivierten Geräts, um zu sehen, was es sendet. **„Leeren“** leert die Liste. Derselbe Monitor mit derselben Liste ist auch auf der Seite [Monitor](monitor.md#eingänge), neben dem DMX-Ausgang und dem, was gerade läuft.

Der Monitor zeigt die Moduswechsel, die das Programm sendet, als **OUT**: „SysEx · Session-Modus“ beim APC mini mk2 und „SysEx · Ableton-Modus“ beim APC40 mkII.

Die grüne Kontrollleuchte der Zielscheibe in der oberen Leiste blinkt bei jeder eingehenden Nachricht.

## Alt+Klick

Außerhalb des Lernmodus bringt **Alt+Klick** auf ein zuordenbares Bedienelement dieses in die SHOW: siehe [Show](show.md#jedes-bedienelement-in-die-show-holen).
