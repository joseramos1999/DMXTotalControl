# Optionen

![Die Seite Optionen](../img/opciones.png)

**Optionen** (F9) bündelt die Einstellungen des Programms. Links stehen die allgemeinen Einstellungen, der Start, die Sperre, die Sicherheit während der Show, das automatische Speichern und unerwartetes Beenden, die Versionen und die zweite Kopie, die Wiedergabe und das Audio; rechts die Fernsteuerung, die Fixture-Bibliothek, die Updates, die Hilfe und „Über“. Die Tasten oben führen zu jedem Abschnitt.

Die Einstellungen dieser Seite gehören zum Computer, nicht zur Show: Sie gelten für alle Shows, die Sie öffnen. Nur der Show-Stopp (unter [Sicherheit während der Show](opciones.md#show-stopp)) wird mit der Show gespeichert.

## Allgemein

- **Sprache**: „Systemsprache“, Español, English, Português, Français, Italiano oder Deutsch. Wird beim nächsten Start des Programms übernommen.
- **Design**: **Dunkel**, **Hell**, **Hoher Kontrast** oder **Nacht (gedimmt)**. Ändert sich sofort. Hell für helle Räume; Hoher Kontrast zum Lesen aus der Ferne; Nacht, sehr dunkel und in Rot, für einen dunklen Regieplatz, ohne geblendet zu werden. Die [Fernsteuerung](remoto.md) folgt demselben Design.
- **Größe der Oberfläche**: von 80 % bis 150 %, kleiner für kleine Laptops und größer für Touchscreens. Wird beim nächsten Start des Programms übernommen.
- **Letzte Show beim Start öffnen**.
- **Seite beim Start**: die Seite, die sich beim Start öffnet, einer der Tabs oder **Die zuletzt benutzte**. Nach einem unerwarteten Beenden öffnet sich immer Live, ebenso wenn der Bildschirm dieser Seite gesperrt ist (beim Start wird nie nach dem Passwort gefragt). Zählt nicht, wenn die SHOW beim Start im Vollbild öffnet.
- **Tab-Leiste**: **Anpassen…** wählt, welche Tabs in der Seitenleiste sind und in welcher Reihenfolge, auf diesem Computer. Siehe [Die Tab-Leiste](index.md#die-tab-leiste).
- **Rig beim Öffnen einer Show prüfen** (an): Einige Sekunden nach dem Öffnen einer Show sagt eine Leiste auf den Einrichtungsseiten, wenn die [Rig-Prüfung](patch.md#rig-prüfen) etwas Schweres findet (in der SHOW, in Live und bei gesperrter SHOW eine Meldung). Aus, warnt sie nicht, und Fixtures ohne Definition werden eigens gemeldet (die mit einem Kanal immer eigens); „Prüfen“ zählt weiter.

> **Tipp:** Das Design Hell eignet sich besser für Proben bei Tag oder im Freien; Hoher Kontrast, wenn viel Licht um den Bildschirm herum ist.

## SHOW und Sperre

- **SHOW beim Start im Vollbild öffnen**: für Installationen und Kiosks. Das Programm startet auf der Seite Show im Vollbild.
- **…und gesperrt**: Es startet außerdem gesperrt: nur die SHOW, ohne Navigation. Zum Verlassen halten Sie die Sperrtaste gedrückt (mit dem Passwort, falls es eines gibt). Siehe [Show](show.md#vollbild-und-sperre).
- **Bildschirme sperren**: **„Sperren…“** / **„Entsperren…“**. Das ist dasselbe wie das Schloss in der oberen Leiste.

### Bildschirme sperren

Die Sperre verhindert, dass sich während der Show etwas versehentlich ändert. Live und die SHOW funktionieren weiter, und die Playbacks laufen weiter.

1. Drücken Sie das **Schloss** in der oberen Leiste (oder hier „Sperren…“).
2. Wählen Sie, was gesperrt werden soll:
   - **Setup**: Patch, Fixtures, Ausgänge, Zuordnungen und Optionen. Außerdem lässt sich keine andere Show öffnen oder anlegen.
   - **Programmierung**: Programmieren und Szenen. Unter Playbacks lässt sich nicht aufnehmen, aktualisieren oder zuweisen.
   - **SHOW-Bearbeitung**: Die SHOW-Seiten werden bedient, nicht geändert.
3. Wenn Sie möchten, geben Sie ein **Passwort** ein (es ist optional).
4. Drücken Sie **„Sperren“**.

Gesperrte Seiten tragen in der Seitenleiste ein Schloss. Öffnen Sie eine, wird das Passwort abgefragt (falls es eines gibt), und alles wird entsperrt. Zum Entsperren drücken Sie das Schloss in der oberen Leiste. **„Passwort entfernen“** finden Sie im selben Fenster, beim Sperren.

## Sicherheit während der Show

Was die Show im Live-Betrieb schützt (siehe [Sicherheit während der Show](directo.md#sicherheit-während-der-show)):

- **Computer wach halten** (standardmäßig an): Solange das Programm geöffnet ist, versetzt Windows den Computer nicht in den Energiesparmodus und schaltet den Bildschirm nicht aus. Schließen Sie das Programm oder schalten Sie dies aus, tut Windows es wieder wie immer. An den Windows-Einstellungen ändert sich nichts.
- **Show-Modus** (standardmäßig aus): Zum Schließen des Programms oder Öffnen einer anderen Show muss eine Taste gedrückt gehalten werden. Das Sperren der SHOW schaltet ihn ein; das Entsperren schaltet ihn nicht aus. Das Schild in der oberen Leiste schaltet ihn ebenso ein und aus (siehe [Show-Modus](directo.md#show-modus)).
- **Alles stoppen mit Ausblenden**: 0 bis 5 s (Standard 0: sofort, wie bisher). Die Funktionen blenden in dieser Zeit aus; zweimal Esc: sofort. Bis 10 Sekunden danach holt Strg+Z zurück, was gestoppt wurde (siehe [Alles stoppen mit Ausblenden](directo.md#alles-stoppen-mit-ausblenden)).
- **Unbenutzte Spezialeffekte entschärfen nach**: 0 bis 120 Minuten ohne Auslösung (Standard 10; 0, „Nie“). Nie, solange einer auslöst (siehe [Geschützte Spezialeffekte](directo.md#geschützte-spezialeffekte)).
- **Akkubetrieb** und **Selektives USB-Energiesparen ist an** erscheinen nur, wenn es so ist. Das erste sagt, wie viel Akku noch bleibt; das zweite hat **„So schalten Sie es aus“**, das den Abschnitt [Selektives USB-Energiesparen](opciones.md#selektives-usb-energiesparen) weiter unten öffnet.

### Show-Stopp

Was der [Show-Stopp](directo.md#show-stopp) beleuchtet und mit welchem Pegel. Dies wird mit der Show gespeichert, in ihrem Abschnitt von DMX Total Control (QLC+ liest es nicht).

- **Fixtures**: **„Alle Lichter“** (Standard) oder **„Diese Gruppen…“**, das die Liste der Fixture-Gruppen der Show zum Ankreuzen öffnet („Gruppen, die der Show-Stopp beleuchtet“). Ist keine angekreuzt, alle Lichter. Eine gelöschte Gruppe fällt von selbst heraus. Von den gewählten Gruppen leuchten nur die Lichter: nie ihr Nebel, ihre Hazer, ihre Stroboskope oder ihre Laser.
- **Pegel**: 0 bis 100 % (Standard 100).

Es leuchten Moving Heads, Scanner, PARs und Washes, LED-Leisten, Blinder und Dimmer. Ein generischer Dimmer (Generic › Generic Dimmer) nur, wenn sein Name sagt, dass er ein Licht ist (PAR, FRESNEL, DIMMER, BLINDER, SCHEINWERFER, LICHT, SPOT, PROFIL, FRONT, PC, SAAL…), oder wenn sein Symbol im Plan das eines Lichts ist. Die mit Namen wie VIDEO, TRIGGER, AUSLÖSER, RELAIS, MOTOR, LEINWAND, BEAMER, VORHANG, KABUKI… bleiben, wie sie sind, auch in einer gewählten Gruppe; ein PYRO… ist ein geschützter Spezialeffekt und geht aus. Um einen davon zu beleuchten, geben Sie ihm im Patch unter „Aussehen“ › „Symbol“ ein Licht-Symbol. Die Dimmer der Bibliothek leuchten wie immer.

<a id="usb-selective-suspend"></a>

### Selektives USB-Energiesparen

Windows kann einen USB-Anschluss, der untätig scheint, zum Energiesparen anhalten und mit ihm das DMX-Interface: Die Ausgabe stoppt mitten in der Show. Es ist eine Einstellung des Windows-Energiesparplans. Das Programm liest sie nur beim Start (und meldet es mit einem blauen Balken und auf dieser Seite): Es ändert sie nie. So schalten Sie es aus:

1. Öffnen Sie **Systemsteuerung** › **Hardware und Sound** › **Energieoptionen**.
2. Klicken Sie neben dem Energiesparplan, den Sie verwenden, auf **„Energiesparplaneinstellungen ändern“** und dann auf **„Erweiterte Energieeinstellungen ändern“**.
3. Öffnen Sie **„USB-Einstellungen“** › **„Einstellung für selektives USB-Energiesparen“** und wählen Sie **„Deaktiviert“** für **„Auf Akku“** und für **„Netzbetrieb“** (ohne Akku gibt es nur einen Wert).
4. Klicken Sie auf **„OK“**.

Stoppt das Interface weiterhin, öffnen Sie den **Geräte-Manager** und entfernen Sie in den Eigenschaften jedes **„USB-Root-Hub“** auf der Registerkarte **„Energieverwaltung“** den Haken bei **„Computer kann das Gerät ausschalten, um Energie zu sparen“**. Die Namen können sich je nach Windows-Version etwas unterscheiden.

> **Nicht mit echten Geräten getestet:** Akku- und Netzwechsel, der Akkustand, die echte Wirkung des Wachhaltens und das Lesen des selektiven USB-Energiesparens.

## Automatisches Speichern und unerwartetes Beenden

- **Wiederherstellungskopie speichern**, **Intervall (Minuten)**: von 1 bis 60.
- **Programm nach einem Fehler wieder öffnen** (an): Nach einem Fehler öffnet sich das Programm in wenigen Sekunden von selbst wieder, in Ruhe, und fragt; nicht nach einer Sitzung unter 60 s und nicht zweimal in 10 Minuten (siehe [Nach einem unerwarteten Beenden](directo.md#nach-einem-unerwarteten-beenden)).

Das automatische Speichern verändert die Show-Datei nicht: Alle paar Minuten speichert es bei ungespeicherten Änderungen eine separate Wiederherstellungskopie, und der Punkt **●** bleibt. Nur **Speichern** schreibt die Datei; die Version vor dem ersten Speichern jeder Sitzung bleibt als `.bak` erhalten. Außerdem bewahrt jedes Speichern die ersetzte Datei im Ordner „Versionen“ auf (siehe [Frühere Versionen](opciones.md#frühere-versionen)). Die Kopie wird gelöscht, wenn Sie speichern, wenn Sie schließen (mit oder ohne Speichern) und wenn Sie eine andere Show öffnen. Wird das Programm unerwartet beendet, bietet es beim nächsten Start in einem einzigen Hinweis an, was lief, und die Kopie („Das Programm wurde plötzlich beendet“, mit „Auch die ungespeicherten Änderungen wiederherstellen“), oder nur die Kopie, wenn nichts lief („Ungespeicherte Show wiederherstellen?“): Beim Wiederherstellen öffnet sich diese Show mit ihren Änderungen, noch ungespeichert; speichern Sie sie, um sie zu behalten. Eine Kopie, die Sie nicht nutzen, wird nicht gelöscht: Sie wird beiseitegelegt, unter „Wiederherstellungskopien“ (der Pfeil **▾** neben „Öffnen“), bis Sie ihre Show wieder speichern, oder 30 Tage lang. „Verwerfen“ in „Ungespeicherte Show wiederherstellen?“ löscht sie. In der oberen Leiste sehen Sie die Uhrzeit der letzten Kopie („Wiederherstellungskopie …“); schlägt sie fehl (volle Festplatte), erscheint ein Hinweis in Rot, und die [Zustandsanzeige](directo.md#zustandsanzeige) zeigt es weiter in Orange bis zur nächsten guten Kopie oder bis Sie speichern. „Optionen öffnen“ in ihrer Liste bringt Sie zu diesem Abschnitt, der es ebenfalls anzeigt.

## Versionen und zweite Kopie

Neben dem automatischen Speichern zwei weitere Schutzmaßnahmen für die Show-Datei: die früheren Versionen neben der Show und eine zweite Kopie in einem anderen Ordner (ein USB-Stick oder der Ersatz-Laptop).

### Frühere Versionen

Jedes **Speichern** bewahrt die ersetzte Show-Datei, so wie sie war, in einem Ordner **„Versionen“** neben der Show auf, mit Datum und Uhrzeit, zu der diese Datei gespeichert wurde: `Versionen\EDC 2026-11-21 23.15.07.qxw`. Ebenso das Speichern über eine andere Datei mit „Speichern unter…“ (die vorhandene bleibt erhalten, in ihrem eigenen Ordner), die Kopie für QLC+ über eine Datei und „Zu dieser Version zurück“. Hat sich nichts geändert, entsteht keine Version; das automatische Speichern, Importe und Wiederherstellungskopien erzeugen keine Versionen. Der Ordner erhält beim Anlegen den Namen in der Sprache des Programms (Versiones, Versions, Versões, Versioni, Versionen), und alle werden gelesen. Die `.bak` bleibt wie immer.

- **Frühere Versionen aufbewahren** (standardmäßig an). Ist es aus, entstehen keine neuen Versionen; die vorhandenen sind aber weiter zu sehen und zu öffnen.
- **Die neuesten aufbewahren**: 5 bis 100 (Standard 20), und **…und die neueste jedes Tages, für (Tage)**: 0 bis 365 (Standard 30; 0, nur die neuesten). Höchstens 50 pro Show, oder die Zahl darüber, wenn sie höher ist. Überzählige werden beim Speichern entfernt und kommen in den Papierkorb (gelöscht, wenn das Laufwerk keinen hat). Senken Sie die Zahlen, sagt ein Hinweis, wie viele das nächste Speichern entfernt („Beim nächsten Speichern werden 6 Versionen von „EDC“ entfernt“).

Die Versionen sind im Pfeil **▾** neben „Öffnen“, unter **„Frühere Versionen“**, die neueste oben: „Heute 18:40“, „Gestern 23:15“, „Do. 19 Nov. · 21:02“, mit „· 1.1.0“, wenn eine andere Version des Programms sie gespeichert hat, und einem Haken an der geöffneten; ganz oben, vor der Liste, **„Versionsordner öffnen“**. Ohne Versionen (eine Show ohne Titel oder noch nicht zweimal gespeichert) ist der Eintrag ausgegraut (und bei ausgeschalteten Versionen sagt er das). Das Öffnen einer Version ersetzt die offene Show wie „Öffnen“ (vorher wird gefragt, ob die Änderungen gespeichert werden sollen, und im Show-Modus muss eine Taste gedrückt gehalten werden): Sie öffnet sich ohne Titel, als „EDC (Version 2026-11-21 23.15)“, mit den Sounds, Videos und Bildern des Show-Ordners, und die Show-Datei wird nicht angerührt. Eine blaue Leiste sagt es auf den Einrichtungsseiten (allen außer Live und der SHOW), mit **„Zu dieser Version zurück“** (fragt vorher; die bisherige Show wird zu einer Version, auch bei ausgeschalteten Versionen; ist sie nicht mehr in ihrem Ordner, wird die Version dort unter ihrem Namen gespeichert), **„Speichern unter…“** (im Show-Ordner, mit diesem Namen) und **„Aktuelle Show öffnen“**. Unter Live, in der SHOW und bei gesperrter SHOW gibt es keine Leiste, die die Tasten unter Ihrer Hand verschieben würde: Eine Meldung sagt es einmal beim Öffnen, mit dem Ort ihrer Tasten, und die Leiste erscheint, wenn Sie zu einer Einrichtungsseite wechseln. Eine Datei eines Versionsordners öffnet sich immer so, auch aus dem Explorer, und wird nie überschrieben. Um nur eine gelöschte Szene zurückzuholen, importieren Sie sie aus der Version (siehe [Patch](patch.md#aus-einer-anderen-show-importieren)).

### Zweite Kopie

Mit **„Auch in einen anderen Ordner kopieren“** kopiert jedes **Speichern** die Show auch in einen anderen Ordner: einen USB-Stick oder einen freigegebenen Ordner des Ersatz-Laptops. Es ist eine Kopie in eine Richtung: Was sich dort ändert, kommt nie auf diesen Computer zurück, und die früheren Versionen bleiben hier. Die Show kommt in einen Ordner mit dem Namen des Show-Ordners (`E:\DTC\DMXTotalControl\EDC.qxw`; „Shows“ für eine Show im Stammverzeichnis eines Laufwerks), so bleiben Sounds und Videos auf dem anderen Computer an ihrem Platz. Die Fixtures reisen in der Show-Datei mit. Die Kopien kommen nie in die letzten Shows.

- **Auch in einen anderen Ordner kopieren** (standardmäßig aus) und **Ordner der Kopie**, mit **„Wählen…“**: ein Ordner für alle Shows. Er wird mit dem Namen seines Laufwerks angezeigt: „E:\DTC (‚KINGSTON‘)“. Der Ordner der offenen Show (oder einer darin) und ein Versionsordner können nicht gewählt werden.
- **Auch Sounds, Videos und Bilder kopieren** (standardmäßig an): die im Ordner der Show, nur wenn sie dort fehlen oder sich geändert haben. Die außerhalb werden nicht kopiert, und darunter steht, wie viele und welche („1 Datei der Show liegt außerhalb ihres Ordners und wird nicht kopiert: Outro.wav“). Die SHOW speichert ihre Bilder mit dem vollständigen Pfad: Auf einem anderen Computer sind sie nicht zu sehen, wenn sich der Ordner ändert (sie werden darunter genannt).
- Darunter, wie es läuft: „Letzte Kopie: ‚EDC‘ um 19:09“, beim Kopieren die Datei und wie weit sie ist („Intro.wav (42 %)“), in Orange der Ordner, der nicht da ist oder nicht antwortet, in Rot ein Fehler (das Laufwerk voll, schreibgeschützt, eine Datei über 4 GB auf einem FAT32-Laufwerk…; eine Datei, die nicht mitkann wie diese, hält die anderen nicht auf). **„Jetzt kopieren“** versucht erneut, was wartet (im Show-Modus auch mit seinen Sounds, Videos und Bildern), oder kopiert, wenn nichts wartet, die offene Show.

Sie hält das Programm nie auf: Die Kopie wird nebenher gemacht, nach dem Speichern der Show; Sounds und Videos mit höchstens 4 MB/s, und im Show-Modus nur die Show-Datei (der Rest mit „Jetzt kopieren“ oder wenn der Show-Modus endet; wird der Show-Modus mitten in einer Kopie eingeschaltet, wartet, was fehlt). Ist der Ordner beim Speichern nicht da (der USB-Stick steckt nicht), sagt es eine Meldung einmal pro Show, unter „Show gespeichert“ („Der zweite Ordner ist nicht da (E:\DTC): Die Kopie wird gemacht, sobald er wieder da ist“), auf den Namen der Show in der oberen Leiste folgt **„· ohne zweite Kopie“** in Orange, bis sie kopiert ist, und die [Zustandsanzeige](directo.md#zustandsanzeige) sagt „Zweite Kopie ausstehend“ („Optionen öffnen“ führt zu diesem Abschnitt). Erneut versucht wird beim Speichern, beim Anschließen eines Laufwerks, jede Minute, mit „Jetzt kopieren“ und beim nächsten Start des Programms, und wenn es geklappt hat, sagt es das: „Kopie erstellt in E:\DTC“. Ein Ordner, der länger als 20 s nicht antwortet, erscheint in Orange („der Ordner antwortet nicht“): Nichts wird abgebrochen. Ein USB-Stick, der den Buchstaben wechselt (er war E: und ist jetzt F:), wird von selbst gefunden; einer, der neu formatiert wurde, nur wenn er denselben Namen hat und der Ordner noch darauf ist; sonst „Wählen Sie den Ordner in den Optionen erneut“ (denselben Ordner erneut zu wählen, auf einem neuen USB-Stick mit diesem Buchstaben, geht auch: Es wird neu geschaut, auf welchem Laufwerk er ist).

Sie schreibt nie über eine Kopie, die auf einem anderen Computer geändert wurde (der Ersatz-Laptop hat dort gespeichert): Sie legt sie vorher unter einem anderen Namen beiseite, „EDC (auf einem anderen Computer geändert 2026-11-21 19.09).qxw“, und eine Meldung sagt es (eine für alle Dateien einer Kopie); die Zustandsanzeige behält es („Eine auf einem anderen Computer geänderte Kopie wurde beiseitegelegt“), bis eine andere Show geöffnet wird. Ein FAT32-Laufwerk speichert die Ortszeit: Nach der Umstellung auf oder von der Sommerzeit zählen seine Kopien nicht als geändert. Eine halbe Kopie (ein USB-Stick, der während des Kopierens abgezogen wird) ersetzt nie die vorige. Konnte die Show nicht gespeichert werden (eine volle Festplatte), wird die Kopie trotzdem mit dem gemacht, was gespeichert werden sollte: „EDC.qxw konnte nicht gespeichert werden, aber es gibt eine Kopie in E:\DTC\DMXTotalControl\EDC.qxw“. Eine aus dem zweiten Ordner geöffnete Show wird nicht kopiert. Beim Schließen wartet das Programm höchstens 3 s auf eine Kopie, die nicht fertig wird; was fehlt, wird beim nächsten Start kopiert.

> **Nicht mit echten Geräten getestet:** USB-Sticks, die mitten im Kopieren abgezogen werden, FAT32- und exFAT-Laufwerke, wechselnde Laufwerksbuchstaben, der freigegebene Ordner eines Laptops im Ruhezustand, ein beim Schließen des Programms hängender USB-Stick, das Windows-Fenster „Es befindet sich kein Datenträger im Laufwerk“, OneDrive-Ordner und die DMX-USB-Ausgabe während einer großen Kopie.

### Mit einer neueren Version gespeicherte Shows

Ab dieser Version sagt die Show-Datei, welche Teile sie enthält. Öffnen Sie eine Show, die mit einer neueren Version von DMX Total Control gespeichert wurde, sagt es eine Leiste (die blaue und die orange auf den Einrichtungsseiten; unter Live, in der SHOW und bei gesperrter SHOW eine Meldung mit ihrem Text beim Öffnen):

- **Blau** (ausblendbar): Nur die Version ist neuer; die Show kann Teile haben, die diese nicht kennt.
- **Orange** (ausblendbar): Die Show hat Teile, die diese Version nicht kennt und die beim Darüberspeichern verloren gingen; **„Speichern unter…“** schlägt einen anderen Namen mit der Nummer dieser Programmversion vor („EDC (1.2.0)“).
- **Rot**, auf allen Seiten, auch unter Live, in der SHOW und bei gesperrter SHOW: Die Show hat Sicherheitseinstellungen, die diese Version nicht anwendet (geschützte Spezialeffekte, geparkte Kanäle, Show-Stopp, Schutz vor dem Grand Master). Aktualisieren Sie das Programm vor der Show; **„Verstanden“** entfernt die Leiste einen Moment später, damit ein Doppeltippen nicht auslöst, was darunter liegt. Was Sie mit dieser Version speichern, hat diese Einstellungen nicht mehr: Darüberspeichern (nach der Frage) entfernt die Leiste, Speichern unter anderem Namen lässt sie stehen und sagt, wo sie noch sind (die Datei von vorher oder ihre Version unter „Frühere Versionen“); ein Update des Programms bringt sie nicht in die gespeicherte Show zurück.

Das Speichern über eine solche Datei (Speichern, „Speichern unter…“, „Zu dieser Version zurück“) fragt vorher, einmal pro Datei und Sitzung, **„Über „EDC“ speichern?“**: **„Unter anderem Namen speichern…“** (schlägt „EDC (1.2.0)“ im selben Ordner vor), „Darüber speichern“ (die vorhandene Datei bleibt als Version) oder „Abbrechen“. Frühere Versionen des Programms warnen nicht: Verwenden Sie dieselbe Version auf allen Computern der Show.

> **Nicht mit echten Geräten getestet:** die Versionen einer Show in einem OneDrive-Ordner, im Netzwerk oder auf einem USB-Stick, und der Papierkorb dieser Laufwerke.

## Wiedergabe

- **Standardpriorität neuer Szenen**: von 0 bis 10. Steuern zwei Szenen denselben Kanal, gewinnt die mit der höheren Priorität (siehe [Prioritäten](directo.md#prioritäten)).
- **Priorität der Live-Änderungen**: Was Sie unter Programmieren einstellen, hat Vorrang vor den Szenen dieser oder niedrigerer Priorität. Mit 10 vor allen Szenen.
- **Beim Start einer Szene: Live-Änderungen**:
  - **„Geben der Szene ihre Kanäle zurück“**: Die Kanäle, die die Szene berührt, sind nicht mehr im Programmer.
  - **„Bleiben immer“**.
  - **„Werden alle zurückgesetzt“**: Der Programmer wird geleert.
- **Grand Master wirkt auf**: **„Intensitätskanäle“** (das Licht: die Dimmer und die Farben der Fixtures ohne Dimmer) oder **„Alle Kanäle“**. Fixtures, die [vor dem Grand Master geschützt](patch.md#grenzen) sind, senkt er nie ab.

## Audio

- **Audioeingang**: das Mikrofon oder der Line-Eingang, den **Puls** und die Audio-Matrizen abhören. **„Systemstandard“** verwendet den des Betriebssystems. Puls wechselt den Eingang sofort; eine Audio-Matrix, die schon läuft, bei ihrem nächsten Start. Ein gewählter Eingang, der gerade nicht verbunden ist, erscheint als „(nicht verbunden)“, und solange wird der Standardeingang verwendet.
- **LTC-Timecode**: Die „Timecode“-Cuelists mit [externem Timecode](escenas.md#optionen-der-cuelist) folgen dem LTC, das am Audioeingang ankommt, vorwärts und in seiner normalen Geschwindigkeit. Bei einem Stereoeingang werden beide Kanäle gemischt: Legen Sie keine Musik auf den anderen. Er gehört zu diesem Computer, nicht zur Show.
- **Tempo der Show**: woher das BPM kommt. Es gehört zu diesem Computer, nicht zur Show. Die FX auf „BPM der Show“, die Szenen in BPM und die Chases folgen ihm von selbst.
  - **„Von Hand (Tap)“**: das, das Sie tippen oder eingeben, wie immer.
  - **„Der Musik zuhören“**: das der Musik am Audioeingang.
  - **„MIDI-Clock“**: das eines DJ-Mixers oder Musikprogramms. Schalten Sie zuerst sein Gerät unter [Zuordnungen](mapeos.md) ein.
  - **„DJ-Programm (OS2L)“**: die Schläge eines DJ-Programms über das Netzwerk. Das Programm findet es von selbst; sonst geben Sie ihm die IP dieses Computers und den Port, der darunter steht. Windows fragt eventuell nach der Erlaubnis für das Netzwerk.
  - Darunter steht, ob die Schläge kommen. Gehen sie verloren, läuft das letzte BPM weiter. Ändern Sie es von Hand (Tap, **−**, **+**, ein Fader oder eine Cue), wird es **gehalten**: Lösen Sie **Halten** im Bereich [Rhythmus](show.md#bereichstypen) des SHOW, um ihnen wieder zu folgen.

## Letzte Shows

Die Liste der zuletzt geöffneten Shows (auch im Pfeil **▾** in der oberen Leiste, mit den [früheren Versionen](opciones.md#frühere-versionen) der offenen Show). **„Liste leeren“** löscht sie. Ein Klick auf eine öffnet sie.

## Fernsteuerung

Um die SHOW-Seiten von einem Smartphone oder Tablet im selben WLAN zu bedienen, ohne etwas zu installieren:

- **Fernsteuerung an**.
- **Port**: Ändern Sie ihn, wenn ein anderes Programm ihn nutzt (standardmäßig 8800). Ist er belegt, erscheint ein Hinweis in Rot.
- **PIN**: wird auf jedem Gerät einmal abgefragt. Leer: Jeder im Netzwerk kann die Fernsteuerung nutzen.
- **Name im Netzwerk**: Das Smartphone öffnet die Fernsteuerung mit `http://dmxtotalcontrol.local:8800/`, auch wenn sich die Adresse des Computers ändert (iPhone, iPad und neuere Android-Smartphones). Nutzt ein anderer Computer den Namen schon, nimmt dieser `dmxtotalcontrol-2`. Leer: kein Name. Ist der Netzwerkport 5353 nicht verfügbar oder nutzen andere Computer den Namen und `-2` bis `-9`, erscheint ein Hinweis in Rot.
- Die **Adressen**, die Sie im Browser des Smartphones öffnen müssen, mit einer Taste zum Kopieren. Vor jeder steht der Name ihres Netzwerks, wie Windows es nennt („WLAN“, „Ethernet 2“). Zuerst kommt die Adresse **„Über den Namen“**, dann das WLAN, dann das Kabel (Ethernet) und zuletzt virtuelle Adapter und VPNs. Die Liste aktualisiert sich von selbst wenige Sekunden, nachdem ein Netzwerk verbunden oder getrennt wurde. Ist der Computer in keinem Netzwerk, erscheint stattdessen ein Hinweis.
- Ein **QR-Code** der umrandeten Adresse (anfangs die erste numerische), um sie mit der Kamera des Smartphones zu öffnen. Klicken Sie auf eine andere Adresse, um sie zu wechseln. Gibt es eine PIN, steckt sie im Code und das Smartphone kommt ohne Abfrage hinein. **„Größer“** zeigt ihn groß.
- Wie viele Geräte verbunden sind.

Siehe [Fernsteuerung](remoto.md).

## 3D-Visualizer

Der **3D-Visualizer** ist ein eigenes Programm, das separat installiert wird: Er zeigt die Bühne in 3D mit dem Licht dieser Show, beim Programmieren und live. Ist er auf diesem Computer, hat die [obere Leiste](index.md#die-obere-leiste) die Schaltfläche mit dem **Würfel**:

- **Ein Klick** auf den Würfel öffnet den Visualizer (oder verbindet sich mit dem Fenster, das er vorher geöffnet hat) und gibt ihm die gespeicherte Show. Liegt neben der Show ein Visualizer-Projekt mit demselben Namen (`.mvr`), öffnet er dieses Projekt: die Bühne, die Sie dort gespeichert haben, ohne die späteren Änderungen an der Show. Öffnen Sie hier eine andere Show, öffnet sie sich dort auch. Hat der Visualizer ungespeicherte Änderungen, behält er sein Projekt und meldet es: Sie gehen nie verloren.
- **Verbunden** ist der Würfel hervorgehoben, und der Visualizer bekommt den DMX-Ausgang dieses Computers so, wie er hinausgeht (mit Grand Master, Blackout und geparkten Kanälen), auch wenn [Ausgänge](salidas.md) keinen Ausgang hat. Er läuft als sACN nur innerhalb des Computers, nie ins Netzwerk: Universum 1 ist sACN 1, 2 ist sACN 2 und so weiter. Seine Priorität ist 150, damit der Visualizer ihn einem E1.31-Ausgang derselben Universen vorzieht.
- Verbunden hat das Menü des Würfels **„Diese Show im 3D-Visualizer öffnen“** (die Show, wie sie gespeichert ist: Speichern Sie vorher, um Ihre Änderungen zu sehen; oder ihr `.mvr`, falls es eins gibt) und **„3D-Visualizer trennen“** (er schickt kein DMX mehr; der Visualizer bleibt offen). Schließen Sie den Visualizer, erlischt der Würfel und meldet es. In Orange startet er gerade, oder er hat die Verbindung verloren und versucht es erneut.

In diesem Abschnitt:

- **Programm**: sagt, ob es der installierte Visualizer ist oder ein von Hand gewählter. **„Wählen…“** nimmt ein anderes Programm (`.exe`), zum Beispiel eine Testversion; **„Das installierte verwenden“** kehrt zum installierten zurück.
- **Zustand**: verbunden (und wie viele Universen er bekommt) oder nicht verbunden, mit **„3D-Visualizer öffnen“** oder **„Trennen“**.

## Fixture-Bibliothek

Zeigt, wie viele Fixture-Definitionen verfügbar sind (die integrierte Bibliothek, die generischen Fixtures und Ihre eigenen), und erlaubt, die Bibliothek zu erweitern:

- **Fixtures der offenen Show**: erscheint, wenn die offene Show Fixtures ohne ihre Definition hat, Typen, die Ihre Bibliothek nicht hat, oder Typen mit einer anderen Version darin, und sagt, wie viele. **„Ansehen…“** öffnet „Fixtures dieser Show“ (siehe [Fixtures](fixtures.md#fixtures-reisen-mit-der-show)).
- **Open Fixture Library**: **„Herunterladen“** (braucht Internet). Ist sie heruntergeladen, sehen Sie, wie viele Fixtures sie enthält und wann sie heruntergeladen wurde, und die Taste wird zu **„Aktualisieren“**: Sie holt die neuen und verbesserten Fixtures und behält Ihre Fixtures sowie die, die es in der Bibliothek nicht mehr gibt. Gibt es Neues, wird darauf hingewiesen und die Taste hervorgehoben (siehe [Fixtures](fixtures.md#open-fixture-library)).
- **Fixture-Dateien importieren**: **„Importieren…“** von `.qxf`-Definitionen (dem Format von QLC+), `.gdtf`-Dateien oder einer `.zip` damit.
- **GDTF-Fixtures**: **„GDTF-Share…“** sucht Fixtures auf GDTF-Share, lädt sie herunter und importiert sie (siehe [Fixtures](fixtures.md#gdtf-share)); **„GDTF importieren…“** importiert Dateien, Ordner oder die `.zip` des Sammel-Downloads. Zeigt, wie viele GDTF-Fixtures in der Bibliothek sind.
- **Von GDTF-Share heruntergeladene Fixtures**: erscheint, wenn es welche gibt. **„Erneut konvertieren“** konvertiert sie mit dieser Programmversion neu, aus der aufbewahrten `.gdtf` (siehe [Fixtures](fixtures.md#erneut-konvertieren)).
- **Neuere Revisionen auf GDTF-Share**: erscheint, wenn GDTF-Fixtures der Bibliothek eine neuere Revision auf GDTF-Share haben. **„Aktualisieren“** zeigt sie in GDTF-Share, wo **„Alle aktualisieren“** die neueste jedes Fixtures herunterlädt und konvertiert: Die damit gepatchten Fixtures erhalten sie. Gezählt werden die Fixtures, die Sie von GDTF-Share heruntergeladen haben. Eine von Hand importierte Datei zählt, wenn der Text ihrer letzten Revision genau einer Revision auf GDTF-Share entspricht. Grundlage ist die letzte GDTF-Share-Liste, die das Programm hat (siehe [Fixtures](fixtures.md#neuere-revisionen)).
- **Meine QLC+-Fixtures importieren**: **„Importieren“** kopiert die Fixtures, die Sie in QLC+ erstellt haben.
- **Ordner für Benutzer-Fixtures**: **„Ordner öffnen“**.

All das wird unter [Fixtures](fixtures.md) erklärt.

## Updates

- **Beim Start nach Updates suchen**: einmal täglich, auf GitHub: das Programm und, falls Sie die Open Fixture Library heruntergeladen haben, ob sie neue Fixtures hat (ein Hinweis zeigt es an). Falls Sie Ihr GDTF-Share-Konto gespeichert haben, meldet es sich auch bei GDTF-Share an und zeigt, ob die dort heruntergeladenen Fixtures neuere Revisionen haben (jede Revision wird einmal gemeldet). Ohne Ihre Zustimmung wird nichts heruntergeladen oder installiert. Ohne Internet stört es nicht.
- **Testversionen einbeziehen**: Neuerungen früher, weniger getestet. Mit einer installierten Testversion ist es eingeschaltet, und die endgültige Version kommt als ein weiteres Update.

Darunter sehen Sie den Status („Sie haben die neueste Version“, „Version … ist erschienen“) und die Tasten:

- **„Nach Updates suchen“**: prüft jetzt (auch die Open Fixture Library).
- **„Neuigkeiten“**: was in dieser Version neu ist.
- **„Herunterladen und installieren“**: lädt den Installer herunter und prüft seinen SHA-256-Hash, bevor er gespeichert wird. Veröffentlicht eine Version keinen Hash, kann sie nur über ihre Seite heruntergeladen werden („Auf GitHub öffnen“).
- **„Jetzt installieren“**: Das Programm wird beendet (vorher fragt es, ob die Show gespeichert werden soll), die neue Version wird installiert, und das Programm startet neu.
- **„Beim Beenden“** / **„Nicht beim Beenden“**: die Version installieren, wenn Sie das Programm schließen.
- **„Auf GitHub öffnen“**: die Seite der Version.

Gibt es eine neue Version, erscheint auch ein Hinweis über den Seiten, mit denselben Tasten. **„Später“** blendet den Hinweis für diese Version aus; sie bleibt hier verfügbar.

## Hilfe

- **Handbuch**: **„Handbuch öffnen“** öffnet dieses Handbuch bei seinem Inhalt. F12 oder die Taste **„?“** in der oberen Leiste öffnen es auf der Seite, auf der Sie gerade sind. Es erscheint in der Sprache des Programms (Spanisch, Englisch, Portugiesisch, Französisch, Italienisch oder Deutsch); die Screenshots stammen aus der spanischen Version.
- **Einstiegsanleitung**: **„Anleitung starten“** öffnet die Anleitung erneut (siehe [Erste Schritte](primeros-pasos.md#die-anleitung)).
- **Beispielshows**: Sie finden sie im Pfeil **▾** neben „Öffnen“ in der oberen Leiste, unter „Beispiele“ (siehe [den Inhalt](index.md#die-anleitung-und-die-beispielshows)).
- **Einen Fehler melden**: **„Einen Fehler melden…“** bereitet einen englischen Text für ein neues GitHub-Issue zu einer Sitzung vor (die Version, Windows, wie sie beendet wurde, die Interfaces und das Ende ihres Protokolls), ohne Pfade, ohne Ihren Benutzernamen und den des Computers; Sie lesen ihn ganz, kopieren ihn mit „Kopieren“, und „GitHub öffnen“ öffnet ein neues leeres Issue. Das Programm sendet nichts.
- **Sitzungsprotokolle**: **„Ordner öffnen“** öffnet `%LOCALAPPDATA%\DMXTotalControl\DMX Total Control\logs`: eine Datei pro Sitzung mit dem, was das Programm getan hat (auf Englisch, für die Person, die einen Fehler behebt), die letzten 20 Sitzungen und höchstens 60 Tage. Sie bleiben auf dem Computer.

## Über

Die Version des Programms, seine Lizenz (freie Software, Apache 2.0) und die Credits.
