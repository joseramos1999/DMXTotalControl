# Handbuch von DMX Total Control

DMX Total Control ist ein freies Programm, mit dem Sie DMX-Beleuchtung von einem Windows-Computer aus steuern. Es ist für den Live-Einsatz gedacht: Sie starten Szenen in Gruppen, programmieren schnell mit dem Programmer, fahren Cuelists mit GO auf den Playbacks und bauen sich, wenn Sie möchten, Ihren eigenen Touchscreen (die SHOW), den Sie auch vom Smartphone aus bedienen.

Mit DMX Total Control können Sie:

- Die Fixtures Ihres Rigs patchen, mit einer Bibliothek aus Tausenden von Definitionen, dazu die Open Fixture Library, GDTF-Share, der GDTF-Import und Ihre eigenen Fixtures.
- Den ausgewählten Fixtures Dimmer, Farbe, Position, Gobos und jeden anderen Kanal geben, mit Paletten, FX und einer Befehlszeile.
- Statische Szenen, Schritte, FX, Superszenen mit Zeitleiste und Audio sowie Cuelists mit Tracking aufnehmen.
- Sie unter Live in Gruppen starten, auf den Playbacks mit GO oder aus Ihrer SHOW.
- DMX über DMX-USB-Interfaces, Art-Net oder sACN ausgeben und alles über MIDI, OSC, DMX-Eingang oder die Tastatur steuern.
- Das Rig vor der Show prüfen: Ausgänge, Netzwerk, Controller, Fixtures ohne Definition, den Plan und mehr, mit einem Klick dorthin, wo es behoben wird.

Shows werden in `.qxw`-Dateien gespeichert, demselben Format, das QLC+ verwendet. Sie können also mit QLC+ erstellte Shows öffnen. QLC+ liest keine Cuelists: Um sie nach QLC+ zu bringen, speichern Sie eine Kopie für QLC+ (siehe [Szenen](escenas.md#cuelists-und-qlc)). Ist das Programm schon geöffnet und öffnen Sie eine Show im Explorer (Doppelklick auf die Datei), öffnet sie sich im selben Fenster, das in den Vordergrund kommt (vorher wird nach den ungespeicherten Änderungen gefragt). Startet es noch, wartet es bis zu etwa 30 s; antwortet es bis dahin nicht, sagt es Ihnen das in einer Meldung und öffnet kein zweites Programm: Es laufen nie zwei gleichzeitig, die an dieselbe Schnittstelle senden. Kann es nicht in seinen Datenordner schreiben, sagt die Meldung das.

## So öffnen Sie dieses Handbuch

Drücken Sie **F12** oder die Taste **„?“** in der oberen Leiste. Das Handbuch öffnet sich rechts im Fenster, auf der Seite, die die Seite erklärt, auf der Sie gerade sind: Wenn Sie unter Programmieren sind, öffnet es sich bei [Programmieren](programar.md). Die Links führen zu anderen Seiten des Handbuchs; im Handbuch können Sie zur vorherigen Seite oder zu diesem „Inhalt“ zurückkehren. Es öffnet sich auch über Optionen › Hilfe › **„Handbuch öffnen“**.

## Die Anleitung und die Beispielshows

- **Die Einstiegsanleitung**: eine Karte unten rechts, die Sie in fünf Schritten durch die Seiten führt (die Fixtures, ein Look, eine Szene, Live und die Playbacks). Sie erscheint beim ersten Start des Programms; danach über Optionen › Hilfe › **„Anleitung starten“**. Die Seiten lassen sich benutzen, während sie offen ist. Siehe [Erste Schritte](primeros-pasos.md).
- **Die Beispielshows**: fertige Shows zum Öffnen und Ausprobieren. Sie finden sie im Pfeil **▾** neben „Öffnen“, unter **„Beispiele“**:
  - **Primeros pasos**: die Übungsshow der Anleitung, mit 4 PARs, 2 Moving Heads und der leeren Gruppe „Mis escenas“.
  - **Bolo pequeño**: ein kleiner Gig mit PARs vorne und hinten, Stroboskopen und Nebelmaschine. Farben, Effekte und Grundlicht in drei Gruppen, und eine SHOW-Seite, die daraus gebaut ist.
  - **Concierto con cabezas móviles**: ein Konzert mit Farb- und Positionspaletten, einem gespiegelten Kreis und einem Song als Cuelist auf den Playbacks.
  - **Sala con playbacks**: ein Club mit einer Cuelist pro Song auf der ersten Playback-Seite und einer SHOW mit diesen Playbacks.

Die Beispiele öffnen sich wie jede andere Show: Wenn Sie Änderungen speichern, verwenden Sie „Speichern unter…“, damit das Beispiel bleibt, wie es war.

## Das Programmfenster

Das Fenster hat drei Teile: die obere Leiste, die Seitenleiste mit den Seiten und die Seite, die Sie gerade benutzen.

### Die Seiten

| Seite | Taste | Wofür |
|---|---|---|
| Live | F1 | Szenen in Gruppen starten und den Mischer benutzen |
| Show | F2 | Ihr Show-Bildschirm: Tasten, Fader, Drehregler, Gruppen, Uhr… |
| Playbacks | F10 | Fader mit GO, Pause und Flash für Cuelists und Szenen |
| Programmieren | F3 | Fixtures auswählen, ihnen Werte, FX und Paletten geben und aufnehmen |
| Szenen | F4 | Szenen, Effekte, Superszenen und Cuelists erstellen und bearbeiten |
| Patch | F5 | Die Fixtures des Rigs, ihre Adressen, Gruppen und der 2D-Plan |
| Fixtures | F6 | Eigene Fixture-Definitionen erstellen |
| Ausgänge | F7 | Universen und DMX-Interfaces |
| Zuordnungen | F8 | MIDI-Controller, OSC, DMX-Eingang und Tastatur |
| Monitor | — | Was per DMX hinausgeht, was hereinkommt und was gerade läuft |
| Plan | — | Der Plan von Programmieren auf einer ganzen Seite, mit den Gruppen |
| Optionen | F9 | Programmeinstellungen, Fixture-Bibliothek und Updates |

**F11** schaltet das Fenster in den Vollbildmodus oder zurück auf seine Größe. Ist eine Seite gesperrt, trägt sie in der Seitenleiste ein Schloss, und beim Öffnen wird das Passwort abgefragt, falls es eines gibt (siehe [Optionen](opciones.md#show-und-sperre)).

Unten in der Seitenleiste stehen die Programmversion und die **CPU**-Auslastung des Programms („CPU 12 %“, alle Kerne des Computers zusammen). Ab 70 % wird sie orange, ab 90 % rot: Die Ausgabe kann aus dem Takt geraten. Schließen Sie andere Programme oder stoppen Sie einige Effekte. Mit der Maus darüber zeigt sie auch, wie viel der ganze Computer nutzt. Die [Zustandsanzeige](directo.md#zustandsanzeige) warnt, wenn die CPU hoch bleibt oder Frames verspätet kommen, auch bei gesperrter SHOW, wenn die Seitenleiste nicht zu sehen ist.

### Die Tab-Leiste

Die Tabs der Seitenleiste lassen sich auf jedem Computer ordnen und ausblenden. Klicken Sie mit der rechten Maustaste auf die Leiste, oder halten Sie einen Tab gedrückt, um ihr Menü zu öffnen: **Ausblenden**, **Nach oben**, **Nach unten**, die **Ausgeblendeten Tabs** (um einen zu öffnen, ohne ihn in die Leiste zu setzen), **Tab hinzufügen**, **Leiste anpassen…** und **Leiste zurücksetzen** (die Tabs wie bei der Installation des Programms). **Leiste anpassen** (auch in [Optionen](opciones.md#allgemein)) zeigt alle Seiten der Reihe nach, jede mit ihren Pfeilen und dem Schalter **In der Leiste**. Änderungen sind sofort zu sehen und werden auf diesem Computer gespeichert, nicht in der Show. Die Tabs ändern ihre Reihenfolge nur mit den Pfeilen oder mit Nach oben und Nach unten, nie durch Ziehen.

- **Optionen** wird nie ausgeblendet: Es ist der Weg zurück zu dieser Liste.
- Ausblenden ist nicht Sperren: Eine ausgeblendete Seite öffnet sich weiterhin mit ihrer F-Taste, einem Link von „Prüfen“ oder einer Zuordnung [„Zu einem Tab wechseln“](mapeos.md#zu-einem-tab-wechseln), und Zugeordnetes funktioniert weiterhin. Solange sie auf dem Bildschirm ist, erscheint ihr Tab gedimmt am Ende der Leiste, und ihr Menü bietet **Wieder in die Leiste**. Um sie zu schützen, sperren Sie ihren Bildschirm.
- **SHOW-Seiten in der Leiste**: Eine Seite der [SHOW](show.md#seiten) kann einen eigenen Tab haben. Fixieren Sie sie per Rechtsklick auf ihren Namen › **„In der Tab-Leiste fixieren“** oder über **Tab hinzufügen › SHOW-Seiten**. Ihre Tabs stehen zusammen am Ende, nach den Tabs des Programms, und werden mit der Show gespeichert, nicht auf diesem Computer: So wechseln die gewohnten Tabs von einer Show zur anderen nicht den Platz. **Nach oben** und **Nach unten** ordnen sie untereinander; **Aus der Leiste nehmen** entfernt ihren Tab, und die Seite bleibt in der SHOW. In **Leiste anpassen** stehen sie gesondert unter „SHOW-Seiten“.
- Der Tab **Show** (und **F2**) öffnet die SHOW auf einer Seite, die nicht fixiert ist: der gezeigten oder der zuletzt gesehenen davon (sind alle fixiert, die SHOW, wie sie ist). Solange eine fixierte Seite zu sehen ist, leuchtet ihr Tab, nicht der von Show.
- **Tab hinzufügen › Neue SHOW-Seite** legt eine Seite an, fixiert sie in der Leiste und öffnet sie: **„Leere Seite“** (zum Aufbauen im Bearbeitungsmodus), **„Inspizient“** (die Uhr, ein Countdown, Notizen und was gerade läuft), **„Spezialeffekte“** (sie scharf schalten, der Show-Stopp und das Ausblenden auf Schwarz, und eine Flash-Taste für jede Szene, die einen geschützten Effekt auslöst), **„Mischer“** (der Live-Mischer, der Grand Master und die Master der Gruppen) oder **„Paletten“** (die Paletten als große Tasten mit den Fixture-Gruppen darüber, um sie live zu setzen und wegzunehmen; siehe [Paletten](show.md#paletten)).
- Bei gesperrtem Setup fragt jede Änderung der Leiste (ausblenden, hinzufügen, verschieben, anpassen oder zurücksetzen) nach dem Passwort. Eine SHOW-Seite fixieren, herausnehmen oder verschieben oder eine anlegen ändert die Show: Das fragt auch bei gesperrter SHOW-Bearbeitung nach dem Passwort.
- **Strg+1** bis **Strg+9** öffnen den ersten bis neunten Tab der Leiste, in ihrer Reihenfolge, auch die der SHOW-Seiten. Die F-Tasten öffnen immer ihre Seite, wo auch immer ihr Tab ist.
- Passen die Tabs nicht hinein, scrollt die Leiste mit dem Mausrad oder mit dem Finger. Bewegt sie sich von selbst (Sie haben eine Seite mit einer Taste, einem Link oder einer Zuordnung geöffnet, oder ihre Tabs haben sich geändert), nimmt sie eine halbe Sekunde lang keine Berührung an.
- Neue Seiten, die ein Update bringt, kommen ausgeblendet an, im Menü und in Leiste anpassen als „Neu“ markiert, wie der [Monitor](monitor.md) und der [Plan](programar.md).

### Die obere Leiste

![Die obere Leiste mit der Zustandsanzeige: alles in Ordnung, und ein Fehler](../img/piloto.png)

Von links nach rechts:

- **Die Zustandsanzeige**: Das Programmsymbol hat einen grünen Punkt, solange alles in Ordnung ist. Wenn etwas ausfällt, wird der Programmname durch das ersetzt, was los ist, in Orange (eine Warnung) oder auf rotem Grund (ein Fehler), auch bei gesperrter SHOW. Klicken Sie darauf, um die Liste zu sehen und die Seite zu öffnen, auf der es behoben wird (siehe [Zustandsanzeige](directo.md#zustandsanzeige)).
- **Die Show**: ihr Name. Ein Punkt **●** davor zeigt ungespeicherte Änderungen an; ist das automatische Speichern aktiv, sehen Sie auch die Uhrzeit der letzten Wiederherstellungskopie („Wiederherstellungskopie …“). Mit der [zweiten Kopie](opciones.md#zweite-kopie) zeigt **„· ohne zweite Kopie“** in Orange, dass das letzte Speichern noch nicht in ihrem Ordner ist (der USB-Stick steckt nicht); die Zustandsanzeige sagt es auch.
- **Datei**: „Neue Show (Strg+N)“, „Öffnen (Strg+O)“, der Pfeil **▾** mit den letzten Shows, den früheren Versionen der Show, den Wiederherstellungskopien und „Beispiele“, „Speichern (Strg+S)“ und „Speichern unter…“ (Strg+Umschalt+S).
- **Der Würfel**: der [3D-Visualizer](opciones.md#3d-visualizer), nur wenn er auf diesem Computer ist (nicht bei gesperrter SHOW). Er öffnet ihn mit dieser Show und schickt ihm den DMX-Ausgang; verbunden ist er hervorgehoben.
- **Rhythmus**: **„GO“** und **„Stop“** ändern, was die Szenentasten tun (unter Live, in der SHOW, in den Zuordnungen und auf dem Smartphone). Mit **GO** an startet ein Druck auf eine Szene diese, und die folgenden Drücke geben ihren Rhythmus vor, ohne sie je zu stoppen; mit **Stop** an stoppt ein Druck auf eine Szene diese. Eine der beiden ist immer an, und das Programm startet in **GO** ([Live](directo.md#rhythmus-einer-szene-mit-schritten)). Jede Taste einer laufenden Szene mit Schritten, Cuelist oder FX auf „BPM der Show“ (unter Live, in der SHOW, auf den Playbacks und auf dem Smartphone) enthält einen **zweigeteilten Balken**, der bei jedem Schritt (bei einem FX bei jedem Schlag) erst die eine, dann die andere Hälfte aufleuchten lässt: So sehen Sie den Rhythmus jeder einzelnen. Danach kommen **„BeatGO“** (nächste Unterteilung der Szenen, die mit BeatGO laufen, auch mit der Taste G) und **„Puls“**, der den Audioeingang des Computers abhört (auswählbar unter [Optionen](opciones.md#audio)): Jede Spitze, die die Linie des Pegelmessers überschreitet, bewegt die Szenen, die mit Puls laufen. Ziehen Sie die Linie des Pegelmessers, um die Schwelle zu ändern. Das Tempo der Show, also das der FX und der Szenen im BPM-Modus, ändern Sie mit einem BPM-Fader oder -Drehregler der [SHOW](show.md) oder mit den [Zuordnungen](mapeos.md).
- **Das Schloss**: sperrt Bildschirme, damit sich nichts versehentlich ändert (siehe [Optionen](opciones.md#show-und-sperre)).
- **Das Schild**: der [Show-Modus](directo.md#show-modus). Eingeschaltet (orange) muss zum Schließen des Programms oder Öffnen einer anderen Show eine Taste gedrückt gehalten werden.
- **Die Zielscheibe**: der Lernmodus, um MIDI- oder OSC-Bedienelemente oder Tasten zuzuordnen (siehe [Zuordnungen](mapeos.md#lernmodus)). Ihre grüne Kontrollleuchte blinkt bei jeder eingehenden Nachricht.
- **„N laufen“**: wie viele Szenen und Effekte gerade laufen.
- **GM**: der Grand Master. Unter 100 % wird er orange. Mit davor geschützten Fixtures ein **Anker** daneben (siehe [Master](directo.md#master)).
- **„Effekte scharf schalten“**: nur, wenn die Show geschützte Spezialeffekte hat (CO2, Flammen, Funken, Konfetti). Schaltet sie scharf oder entschärft sie; ihr Pfeil **▾** zeigt die letzten Auslösungen (siehe [Live](directo.md#geschützte-spezialeffekte)).
- **„Blackout“** (Strg+B): schaltet alles auf Schwarz, solange er an ist. Er entschärft auch die Spezialeffekte.
- **„Alles stoppen“** (Esc): stoppt alles, was läuft. Der Programmer wird nicht geleert. Die Szenen, die ein hochgezogener Fader des SHOW hält, laufen weiter: Nur das Herunterziehen dieses Faders stoppt sie. Es entschärft auch die Spezialeffekte, und 10 s lang können Sie [zurückholen, was lief](directo.md#zurückholen-was-lief).
- **„?“**: öffnet dieses Handbuch (F12).

In einem schmalen Fenster oder auf einem kleinen Bildschirm wird die Leiste kompakter: Der Showname wird gekürzt (und was die Zustandsanzeige sagt, die bei gesperrter SHOW auch den Platz der Dateischaltflächen einnimmt: Mit der Maus darüber lesen Sie es ganz), „Speichern unter…“ erscheint nur als Symbol, „N laufen“ nur als Zahl, und in den schmalsten Fenstern zeigen „Blackout“ und „Alles stoppen“ nur ihr Symbol (mit Spezialeffekten in der Show auch „Effekte scharf schalten“, unter 1450 px Breite). Fahren Sie mit der Maus über ein Symbol, um zu sehen, was es ist. Wirkt alles zu klein oder zu groß, ändern Sie die **Größe der Oberfläche** unter [Optionen](opciones.md#allgemein).

Wenn Sie das Programm schließen oder eine andere Show öffnen oder anlegen und es ungespeicherte Änderungen gibt, fragt das Programm „Änderungen speichern?“ mit „Abbrechen“, „Nicht speichern“ und „Speichern“; bei eingeschaltetem [Show-Modus](directo.md#show-modus) muss vorher eine Taste gedrückt gehalten werden. Beim Schließen entschärft das Programm die Spezialeffekte, lässt die geparkten Kanäle los, stoppt alle Szenen, die Playbacks und den Programmer und lässt die Ausgänge die Bühne in Ruhe senden: Viele Geräte behalten das Letzte, was sie empfangen haben.

Verwendet die Show, die Sie öffnen, fehlende Dateien (ihre Sounds, Videos oder Bilder; zum Beispiel bei einer Show von einem anderen Computer), erscheint ein Hinweis mit der Liste. Die Show läuft ohne sie. Mit **„In einem Ordner suchen…“** wählen Sie den Ordner, in dem sie liegen: Sie werden nach ihrem Namen gesucht, auch in den Unterordnern, und die Show verwendet sie dann (speichern Sie die Show, damit das so bleibt).

Die Definitionen der Fixtures reisen in der Show mit: Eine Show von einem anderen Computer hat ihre Fixtures, auch wenn Ihre Bibliothek sie nicht hat. Fehlt eine (eine mit einer früheren Version oder mit QLC+ gespeicherte Show), sagt es eine Meldung beim Öffnen der Show (die der [Rig-Prüfung](patch.md#rig-prüfen) bei Fixtures mit mehreren Kanälen), und im Patch zeigt die Kennzeichnung **„Fehlende Definitionen“** sie (siehe [Fixtures](fixtures.md#fixtures-reisen-mit-der-show)).

> **Tipp:** Wurde das Programm unerwartet beendet, sagt es beim nächsten Start, wie es beendet wurde, und bietet **„Zurück zu dem, was lief“** und die ungespeicherten Änderungen an; die Bühne bleibt in Ruhe, bis Sie wählen (siehe [Nach einem unerwarteten Beenden](directo.md#nach-einem-unerwarteten-beenden)).

## So ist dieses Handbuch aufgebaut

Beginnen Sie mit **Erste Schritte**, wenn Sie das Programm zum ersten Mal benutzen. Die übrigen Seiten erklären je eine Seite des Programms und lassen sich in beliebiger Reihenfolge lesen.

1. [Erste Schritte](primeros-pasos.md): eine vollständige erste Sitzung, vom Patch bis zum Speichern der Show.
2. [Live](directo.md): Gruppen, exklusiv oder mischen, Überblendung, Master, Freigaben, Flash, Mischer und Sicherheit während der Show (Show-Modus, geschützte Spezialeffekte, Show-Stopp, Zurückholen, was lief, und Ausblenden auf Schwarz).
3. [Show](show.md): der Touchscreen, seine Bereiche, Tasten, Fader, Drehregler, Farbrad, XY-Feld, Bearbeitung und Sperre.
4. [Playbacks](playbacks.md): Playback-Seiten, GO, Pause/Zurück, Flash, Pegel, Aufnehmen auf ein Playback und APC-Controller.
5. [Programmieren](programar.md): Auswahl, Gruppen, 2D-Plan, Dimmer, Farbe, Position, Features, Fader, Paletten, FX, Fächer, Blind, Hervorheben und Lokalisieren, Befehlszeile, Aufnehmen und Aktualisieren.
6. [Szenen](escenas.md): alle Szenentypen, Superszenen, Cuelists mit Tracking, Ordner, Import und Export.
7. [Patch](patch.md): Fixtures hinzufügen, Adressen, Universen, Nummern, Fixture-Gruppen, 2D-Plan, Grenzen, LED-Matrizen, Import aus einer anderen Show, geschützte Spezialeffekte, Kanäle parken und das Rig prüfen.
8. [Fixtures](fixtures.md): die Bibliothek, die Fixtures, die mit der Show reisen, der Fixture-Editor, die Open Fixture Library, GDTF-Share, GDTF und Ihre Fixtures.
9. [Ausgänge](salidas.md): Universen, DMX-USB-Interfaces, Art-Net und sACN sowie der Monitor für die DMX-Pegel.
10. [Zuordnungen](mapeos.md): MIDI, OSC, DMX-Eingang und Tastatur, der Lernmodus und die Vorlagen für Akai APC und SMC-PAD.
11. [Monitor](monitor.md): die DMX-Ausgangspegel mit den Fixture-Namen und den geparkten Kanälen, was gerade läuft und was von den Controllern hereinkommt.
12. [Optionen](opciones.md): Sprache, Design, Größe, Start, Sperre, Sicherheit während der Show, automatisches Speichern und unerwartetes Beenden, Versionen und zweite Kopie, Prioritäten, Fernsteuerung, Bibliothek, Updates.
13. [Fernsteuerung](remoto.md): die SHOW auf dem Smartphone oder Tablet.
14. [Tastenkürzel](atajos.md): alle Tasten und Kombinationen.

## Wörter, die Ihnen oft begegnen

- **Fixture**: jedes gepatchte Lichtgerät (ein PAR, ein Moving Head, ein LED-Streifen…).
- **Universum**: 512 DMX-Kanäle. Jedes Universum wird über ein Interface ausgegeben.
- **Programmer**: Hier geben Sie den ausgewählten Fixtures Werte. Was im Programmer ist, hat Vorrang vor allem, bis Sie ihn leeren.
- **Szene**: was Sie aufnehmen, um es später abzuspielen. Es gibt mehrere Typen: statisch, Schritte, FX, Superszene, Cuelist… (siehe [Szenen](escenas.md)).
- **Gruppe**: eine Spalte mit Szenen unter Live. In einer exklusiven Gruppe läuft immer nur eine Szene.
- **Fixture-Gruppe**: eine Zusammenstellung von Fixtures, um sie auf einmal auszuwählen (sie werden im [Patch](patch.md#fixture-gruppen) erstellt).
- **Cuelist**: eine Liste von Cues, die mit GO weiterschalten. Jeder Cue speichert nur, was sich ändert.
- **Playback**: ein Fader mit seinen Tasten (GO, Pause/Zurück, Flash), der eine Cuelist oder eine Szene abspielt.
- **Palette**: ein gespeicherter Wert (eine Farbe, eine Position…), dem die Szenen per Referenz folgen: Ändern Sie die Palette, ändern sich die Szenen, die sie verwenden.
- **Priorität**: von 0 bis 10. Steuern zwei Szenen denselben Kanal, gewinnt die mit der höheren Priorität.
- **SHOW**: der Bedienbildschirm, den Sie selbst bauen.
- **Geschützter Spezialeffekt**: eine CO2-, Flammen-, Funken- oder Konfettimaschine, die nur bei scharf geschalteten Effekten auslöst (siehe [Live](directo.md#geschützte-spezialeffekte)).
- **Parken**: Kanäle mit einem festen Wert am Ausgang halten, über allem anderen (siehe [Patch](patch.md#kanäle-parken)).
