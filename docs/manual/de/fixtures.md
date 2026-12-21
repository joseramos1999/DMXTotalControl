# Fixtures

![Die Seite Fixtures](../img/fixtures.png)

Um ein Gerät zu patchen, braucht das Programm seine **Definition**: welche Kanäle es hat, was jeder tut und in welchen Modi es arbeitet. Diese Seite erklärt, woher die Definitionen kommen und wie Sie auf der Seite **Fixtures** (F6) eigene erstellen.

## Die Fixture-Bibliothek

Beim Hinzufügen von Fixtures im [Patch](patch.md#fixtures-hinzufügen) wählen Sie aus all diesen Definitionen:

- **Die integrierte Bibliothek**: Tausende Fixtures vieler Hersteller, im Format `.qxf`.
- **Die generischen Fixtures**: 36 Fixtures beim Hersteller **Generic**: die Basis-Fixtures (LED-PAR RGB, RGBA, RGBW, RGBWA, RGBWA+UV und Weiß, LED-Bar mit 8 Segmenten, Spot-, Beam- und Wash-Moving-Heads, Scanner, Stroboskop, Blinder, Laser, Nebelmaschine und Hazer), dazu der **Generic Dimmer**, und die Spezialeffekt-Maschinen des 3D-Visualizers mit denselben Kanälen: CO2-Jet (auch mit Farb-LEDs), Flammenmaschine, Kaltfunkenmaschine, Konfettikanone und -gebläse, RGB-Scanlaser und Pyrotechnik (Gerb, Wasserfall, Komet, Mine, Airburst, Flash-Pot, Rauchtopf, Cake, Fächer und Reihe aus Gerbs und eine Feuerwerksbatterie mit 24 Kanälen). Die Pyrotechnik hat „Pyro“ im Namen und ist wie die Flammen ein geschützter Effekt.
- **Die Open Fixture Library**, wenn Sie sie herunterladen.
- **Die GDTF-Fixtures**, die Sie von GDTF-Share herunterladen oder importieren.
- **Ihre Fixtures**: die Sie auf dieser Seite erstellen oder importieren.

Unter [Optionen › Fixture-Bibliothek](opciones.md#fixture-bibliothek) sehen Sie, wie viele Definitionen verfügbar sind, und finden alles, um die Bibliothek zu erweitern.

> **Tipp:** Damit Programmieren, die FX und die Paletten die Funktion jedes Kanals erkennen (Dimmer, Rot, Pan, Gobo…), muss die Definition die Gruppe oder das Preset des Kanals enthalten. Die Definitionen der Bibliothek haben sie; wählen Sie bei Ihren eigenen das Preset jedes Kanals sorgfältig.

## Fixtures reisen mit der Show

Beim Speichern trägt die Show die Definition jedes Fixture-Typs in sich, den ihre Fixtures verwenden: Ihre eigenen, die GDTF-Typen (mit den Bildern ihrer Räder), die der Open Fixture Library und auch die der integrierten Bibliothek. Nur der Generic Dimmer und die generischen RGB-Panels, die das Programm selbst erzeugt, bleiben draußen. So hat die Show, auf einem anderen Computer, einem Reserve-Laptop oder mit einer anderen Programmversion geöffnet, ihre Fixtures so, wie Sie sie programmiert haben, auch wenn diese Bibliothek sie nicht hat. Es genügt, die Show-Datei (`.qxw`) zu kopieren: Keine weitere Datei ist nötig, und sie enthält keinen Pfad Ihres Computers.

Beim Öffnen einer Show wird jede Definition, die sie mitbringt, mit der Ihrer Bibliothek verglichen:

- Hat Ihre Bibliothek sie nicht, wird die der Show verwendet.
- Hat Ihre Bibliothek eine mit denselben Kanälen in den Modi, die die Show verwendet, wird Ihre verwendet. Es zählen Anzahl, Name, Funktion und Bereiche jedes Kanals: Ein Kanal mit anderem Namen ist ein anderer Kanal.
- Hat Ihre andere Kanäle, verwendet die Show ihre eigene, solange sie offen ist, denn ihre Szenen haben Werte für diese Kanäle. Ihre Bibliothek ändert sich nicht.
- Bringt die Show sie nicht mit (eine mit einer früheren Version oder mit QLC+ gespeicherte Show), wird die `.qxf` mit ihrem Namen neben der Show verwendet, wie es QLC+ tut, aber nur, wenn Ihre Bibliothek dieses Modell nicht hat; ist auch sie nicht da, bleibt das Fixture [ohne seine Definition](fixtures.md#fixtures-ohne-ihre-definition).

Nichts davon öffnet von selbst ein Fenster. Fehlen Definitionen von Fixtures mit mehreren Kanälen, sagt es die Meldung der [Rig-Prüfung](patch.md#rig-prüfen) beim Öffnen der Show, vor allem anderen; die von Fixtures mit einem Kanal (und alle bei ausgeschalteter Prüfung in den Optionen oder gesperrter SHOW) sagt eine eigene Meldung. Im [Patch](patch.md#die-liste) öffnet die Kennzeichnung **„Fehlende Definitionen“** (orange) oder **„Fixtures der Show“** (grau; orange, wenn Ihre Bibliothek eine andere Version mit anderen Kanälen hat) das Fenster **„Fixtures dieser Show“**, das sich auch unter [Optionen › Fixture-Bibliothek](opciones.md#fixture-bibliothek) öffnet. Es hat drei Teile, jeden nur, wenn es etwas zu sagen gibt:

- **„Ohne Definition“**: die Fixtures ohne ihre Definition, nach Modell und Modus, und warum: Es ist nicht in Ihrer Bibliothek, Ihre Version hat diesen Modus nicht, oder Ihre Version des Modus hat eine andere Kanalzahl. **„Auf GDTF-Share suchen…“** öffnet [GDTF-Share](fixtures.md#gdtf-share) mit dem bereits eingegebenen Modell (dafür braucht es Internet und Ihr Konto), und **„Fixture-Dateien importieren…“** importiert eine `.qxf`, eine `.gdtf` oder eine `.zip`. Sobald die Definition kommt, bekommt das Fixture sie und seine Zeile verschwindet; speichern Sie die Show, damit das so bleibt.
- **„Mit der Show gekommen“**: die Typen, die die Show mitbringt und Ihre Bibliothek nicht hat, mit ihrer Herkunft. **„Zu meiner Bibliothek hinzufügen“** fügt die angehakten hinzu: GDTF-Typen zu Ihren GDTF-Fixtures (mit den Bildern ihrer Räder und ihrem GDTF-Share-Eintrag, damit ihre [neueren Revisionen](fixtures.md#neuere-revisionen) erscheinen), die der Open Fixture Library in deren Ordner, wenn Sie sie heruntergeladen haben, und die übrigen zu „Meine Fixtures“. Hat schon eine andere Datei diesen Namen, heißt die neue `-2`, `-3`… Die Fixtures der Show bleiben, wie sie sind. **„Jetzt nicht“** lässt sie nur in der Show, und dieser Computer merkt es sich für jeden Typ.
- **„Anders als in Ihrer Bibliothek“**: die Typen, die die Show in ihrer eigenen Version verwendet, weil Ihre andere Kanäle hat, mit dem Unterschied (zum Beispiel „Modus Basic: Kanal 5 ist ‚Gobo‘ in der Show und ‚Color‘ in Ihrer Bibliothek“). **„Version meiner Bibliothek verwenden“** stellt nach einer Rückfrage alle ihre Fixtures auf Ihre Version um, auf einen Modus mit demselben Namen und derselben Kanalzahl. Hat ein Modus, den sie verwenden, in Ihrer Version eine andere Kanalzahl (zum Beispiel „Modus Basic: 26 Kanäle in der Show, 24 in Ihrer Bibliothek“), ändert sich keines, denn die Show kann nur eine Version jedes Modells mitführen: Patchen Sie diese Fixtures zuerst neu (Patch › Bearbeiten). Ihre Szenen, Cues und Paletten bleiben auf denselben Kanalnummern: Prüfen Sie, ob sie dasselbe tun.

Die Kopie für QLC+ (siehe [Cuelists und QLC+](escenas.md#cuelists-und-qlc)) speichert neben sich auch eine `.qxf` jedes Typs, den QLC+ nicht mitbringt.

## Fixtures ohne ihre Definition

Fehlt beim Öffnen einer Show die Definition eines Fixtures (sein Modell oder sein Modus fehlt, oder dieser Modus hat andere Kanäle als die, die die Show gespeichert hat), bleibt das Fixture mit seinen Kanälen an seiner Adresse und wartet auf seine Definition. Seine Szenen und Cues senden weiter ihre Werte, und beim Speichern behält die Show seinen Hersteller, sein Modell und seinen Modus.

Bis dahin wird es mit **mehreren Kanälen** nur dunkel geschaltet, denn das Programm weiß nicht, was jeder Kanal tut (ein Pan, ein Strobe, ein Gobo…): Blackout, der Grand Master, die Master, die Fader der SHOW, der Dimmer und der Blackout des Mischers, das Ausblenden auf Schwarz und Alles stoppen nehmen alle seine Kanäle herunter, und der [Show-Stopp](directo.md#show-stopp) hält sie auf 0. Nichts anderes schaltet es ein: weder der Programmer (`@`, der Fader **Dimmer** im Bereich Schnell, „Beam on“, „Lokalisieren“, die Paletten) noch Identifizieren, Hervorheben, der [Mischer](directo.md#mischer) (Full, Flash, Farbe, Strobe), die FX und ihre Makros, Move FX, Colour FX oder Curve FX; neue Effekte lassen es aus, und Programmieren zeigt seine Kanäle nicht. Mit **einem einzigen Kanal** ist es ein normaler Dimmer.

Kommt seine Definition (Sie importieren sie, laden sie von GDTF-Share oder der Open Fixture Library herunter, erstellen sie auf dieser Seite, oder eine andere Show, die Sie importieren, bringt sie mit), bekommt das Fixture sie sofort, an seiner Adresse, wenn sie einen Modus mit demselben Namen und denselben Kanälen hat (mit oder ohne „(GDTF)“ im Modell): Seine Grenzen und die übrigen Optionen seiner Kanäle bleiben auf denselben Kanälen. Sonst wartet es weiter.

Ändert sich eine Definition, die die offene Show verwendet (Sie bearbeiten sie auf dieser Seite, importieren sie erneut, aktualisieren sie), verwendet die Show bei denselben Kanälen in ihren Modi die neue; bei anderen Kanälen behält die Show ihre eigene, bis Sie sie schließen, und speichert sie mit, denn ihre Szenen haben Werte für diese Kanäle. Die Meldung sagt es.

## Ein Fixture erstellen

Die Seite **Fixtures** ist der Fixture-Editor. Links listet **„Meine Fixtures“** die von Ihnen erstellten auf; rechts ist der Editor.

1. Drücken Sie **„Neues Fixture“** oder **„Vorlage aus der Bibliothek…“**, um mit einer Kopie eines vorhandenen Fixtures zu beginnen (es heißt gleich, mit „(Kopie)“).
2. Geben Sie unter **Fixture** den **Hersteller** (zum Beispiel `Generic` oder die Marke) und das **Modell** (`PAR 18x10W RGBWA`) ein und wählen Sie den **Typ**.
3. Fügen Sie die **Kanäle** hinzu (siehe unten).
4. Legen Sie die **Modi** an.
5. Drücken Sie **„Fixture speichern“**.

Das Fixture steht sofort im Patch zur Verfügung, unter seinem Hersteller. Oben sehen Sie seinen Status: „Ungespeicherte Änderungen“, „In Ihren Fixtures gespeichert“ oder „Noch nicht gespeichert“. Öffnen Sie ein anderes Fixture, während es ungespeicherte Änderungen gibt, wird gefragt, ob sie verworfen werden sollen („Weiter bearbeiten“ / „Änderungen verwerfen“).

### Kanäle

Unter **Kanäle** bietet die Taste **„Hinzufügen“** die häufigsten Kanäle an (Dimmer, Rot, Grün, Blau, Weiß, Amber, UV, Pan und Pan fein, Tilt und Tilt fein, Stroboskop, Farbrad, Goborad, Pan/Tilt-Geschwindigkeit) sowie **„Eigener Kanal“**.

Bei jedem Kanal:

- Sein **Name** und sein **Preset** (die Auswahlliste): Das Preset sagt, was der Kanal tut. Ein Wechsel des Presets ändert auch den Namen, außer Sie haben ihm einen eigenen gegeben.
- Der Papierkorb löscht ihn.

Ein Kanal **„Benutzerdefiniert“** hat außerdem:

- **Gruppe**: seine allgemeine Funktion (Intensität, Farbe, Gobo, Beam…).
- **Farbe**: bei einem Intensitätskanal, welche Farbe er ist (Rot, Grün…), oder „Keine“ für einen Dimmer.
- **Fein**: Er ist der Feinkanal (16 Bit) eines anderen.
- **„Bereiche (N)“**: was jeder Bereich von DMX-Werten tut, zum Beispiel 0-7 Geschlossen, 8-255 Stroboskop. Drücken Sie **„Bereich hinzufügen“** und geben Sie seine **Beschreibung** ein. Bereiche dürfen sich nicht überlappen. Sie sind die Presets, die Sie später unter Programmieren als Tasten sehen.

Neue Kanäle werden am Ende des gerade geöffneten Modus hinzugefügt.

### Modi

Unter **Modi** erstellt **„Hinzufügen“** einen Modus mit allen Kanälen. Jeder Tab ist ein Modus:

- **Name** des Modus und der Papierkorb zum Löschen (einer bleibt immer).
- Die Liste ist die **DMX-Reihenfolge** des Modus: Haken Sie die verwendeten Kanäle an und schieben Sie sie mit **▲ ▼** an ihre Position. Die Zahl links ist ihr DMX-Kanal innerhalb des Modus.
- Hat der Modus mehrere Dimmer (Intensitätskanäle mit **Farbe** „Keine“), setzen Sie den Hauptdimmer an den Anfang und nennen Sie ihn „Dimmer“ oder „Master dimmer“: Er ist der **Dimmer** des Fixtures in Programmieren und in seinen FX. Jeder der anderen bekommt einen eigenen FX mit seinem Namen. Ist einer davon kein Licht, das dem Dimmer folgen soll, sondern der Blitz eines Stroboskops, ein Effekt, Nebel oder eine Lampensteuerung, schreiben Sie das englische Wort in seinen Namen („Flash“, „Strobe“, „Effect“, „Fog“, „Lamp“): Dann lassen ihn der Fader **Dimmer** im Bereich Schnell, `@` und **„Beam on“** in Ruhe.

### Ein eigenes Fixture löschen

Öffnen Sie das Fixture unter „Meine Fixtures“ und drücken Sie **„Löschen“**. Es verschwindet beim nächsten Start aus der Bibliothek. Die Shows, die Sie damit gespeichert haben, bringen es weiterhin mit.

Ihre Fixtures werden als `.qxf`-Dateien im Ordner für Benutzer-Fixtures gespeichert (unter Optionen › „Ordner für Benutzer-Fixtures“ › „Ordner öffnen“).

## Open Fixture Library

Die Open Fixture Library ist eine offene Bibliothek mit Tausenden zusätzlicher Fixtures (MIT-Lizenz).

1. Öffnen Sie **Optionen** (F9).
2. Drücken Sie unter **Fixture-Bibliothek › Open Fixture Library** **„Herunterladen“**. Dafür ist Internet nötig.
3. Warten Sie, bis der Fortschrittsbalken fertig ist („Abbrechen“ stoppt ihn).

Am Ende wird angezeigt, wie viele Fixtures heruntergeladen wurden und wie viele neu sind. Danach sehen Sie an derselben Stelle, wie viele sie enthält und wann sie heruntergeladen wurde.

Zum Aktualisieren drücken Sie **„Aktualisieren“** (dieselbe Taste). Ist unter Optionen „Beim Start nach Updates suchen“ aktiviert, prüft das Programm einmal täglich auf GitHub, ob die Bibliothek seit Ihrem Download neue oder verbesserte Fixtures hat, weist Sie darauf hin und hebt die Taste hervor; „Nach Updates suchen“ prüft es sofort. Die Aktualisierung:

- fügt die neuen Fixtures hinzu (sie werden darunter aufgelistet);
- ändert die verbesserten, auch die von Ihnen gepatchten (passt ihr neuer Modus nicht an ihre Stelle, behalten sie die vorherige Version, bis Sie sie erneut patchen);
- behält die Fixtures, die es in der Bibliothek nicht mehr gibt, falls eine Show sie verwendet;
- lässt Ihre Fixtures und die der integrierten Bibliothek unberührt: Haben sie denselben Hersteller und dasselbe Modell, bleibt Ihres (bzw. das integrierte).

Ein Download, der sich nicht lesen lässt oder abbricht, ändert nichts.

## GDTF-Share

GDTF-Share ist die Website, auf der die Hersteller ihre Fixtures im GDTF-Format veröffentlichen. Das Programm nutzt sie mit Ihrem eigenen kostenlosen Konto.

Sie öffnen es mit **„GDTF-Share…“** unter **Optionen › Fixture-Bibliothek › GDTF-Fixtures** oder mit **„Auf GDTF-Share suchen…“** unter **Patch › Fixtures hinzufügen**. Unten öffnet **„gdtf-share.com“** die Website.

### Das Konto

Drücken Sie **„Anmelden“** und geben Sie Benutzername und Passwort von gdtf-share.com ein. Sie werden nur an gdtf-share.com gesendet. Haben Sie kein Konto, öffnet **„Kostenloses Konto erstellen“** die Website.

- Ohne **„Auf diesem Computer merken“** bleibt das Passwort nur im Speicher, bis Sie das Programm schließen: Es wird einmal pro Sitzung abgefragt.
- Mit dieser Option wird es verschlüsselt für Ihren Windows-Benutzer gespeichert: Wer dieses Windows-Konto verwendet, kann sich damit anmelden.
- Der Benutzername wird immer gemerkt.

Nach der Anmeldung zeigt die Taste Ihren Benutzernamen. Ihr Menü hat **„Abmelden“** (das gespeicherte Passwort bleibt für das nächste Mal) und, falls Sie es gespeichert haben, **„Gespeichertes Passwort vergessen“**, das es vom Computer löscht. Nach dem Abmelden mit gespeichertem Passwort öffnet die Taste **„Anmelden“** dieses Menü: **„Anmelden“** und **„Gespeichertes Passwort vergessen“**.

### Suchen

Die Liste von GDTF-Share wird auf dem Computer gespeichert und funktioniert ohne Internet. Ihr Datum steht oben („Liste vom…“). Sie wird erneut heruntergeladen, wenn sie älter als 20 Stunden ist (nicht, wenn sie aus der [Rig-Prüfung](patch.md#rig-prüfen) geöffnet wird: Dann gilt die gespeicherte), oder mit **„Liste aktualisieren“** (die Pfeile). Sendet GDTF-Share eine leere Liste, bleibt die vorherige.

- Geben Sie einen Teil des Herstellers oder des Namens ein, in beliebiger Reihenfolge.
- Die Filter: **„Alle“**, **„Von Herstellern“** (vom Hersteller selbst hochgeladen), **„In meiner Bibliothek“** und **„Aktualisierungen“** (die Ihrer Bibliothek mit einer neueren Revision).
- Links die Hersteller dessen, was Sie finden, und wie viele Fixtures jeder hat.
- Jedes Fixture zeigt, wer es hochgeladen hat (**Hersteller** oder **Benutzer**), seine Bewertung und ob es **In der Bibliothek** ist, eine **Neuere Revision** hat oder Sie es **Aus einer Datei** importiert haben.
- Es werden höchstens 400 angezeigt: Geben Sie mehr ein, um die Liste einzugrenzen.

### Herunterladen und importieren

Wählen Sie ein Fixture: Rechts stehen seine Details (wer es hochgeladen hat, die Revision, die GDTF-Version, die Größe und die Kanäle jedes Modus).

1. Für eine ältere Revision wählen Sie diese unter **Revisionen**.
2. Drücken Sie **„Herunterladen und importieren“**. Es wird heruntergeladen und wie mit „GDTF importieren“ konvertiert, mit einem Fortschrittsbalken. **„Abbrechen“** stoppt es. Laden Sie mehrere auf einmal herunter, werden die bereits angekommenen trotzdem importiert. Die ursprüngliche `.gdtf` wird aufbewahrt (siehe „Erneut konvertieren“ weiter unten).
3. Aus „Fixtures hinzufügen“ wählt **„Patchen“** das Fixture zum Patchen aus (auch eines, das schon in Ihrer Bibliothek war).

Ist das Fixture schon in Ihrer Bibliothek, heißt die Taste **„Auf diese Revision aktualisieren“** oder **„Erneut herunterladen“**. Haben Sie einen anderen Upload desselben Fixtures, weist ein Hinweis darauf hin: Der neue ersetzt ihn.

### Neuere Revisionen

Ein Fixture Ihrer Bibliothek hat eine neuere Revision, wenn GDTF-Share eine spätere Revision desselben Fixtures hat. Gezählt werden die Fixtures, die Sie von GDTF-Share heruntergeladen haben, und die aus einer Datei importierten, deren letzte Revision denselben Text hat wie genau eine Revision auf GDTF-Share.

- In GDTF-Share listet **„Aktualisierungen“** sie auf, und **„Alle aktualisieren“** lädt die neueste Revision jedes Fixtures herunter. Die damit gepatchten Fixtures erhalten sie.
- Unter **Optionen › Fixture-Bibliothek** zeigt die Zeile **„Neuere Revisionen auf GDTF-Share“**, wie viele es sind, und **„Aktualisieren“** öffnet GDTF-Share mit „Aktualisierungen“.
- Die [Rig-Prüfung](patch.md#rig-prüfen) sagt, welche Fixture-Typen der Show eine neuere Revision haben, nach der gespeicherten Liste und ohne Internet; **„GDTF-Share jetzt abfragen“** in ihrer Zeile fordert eine neue Liste bei GDTF-Share an.
- Mit gespeichertem Passwort und eingeschaltetem **„Beim Start nach Updates suchen“** ([Optionen](opciones.md#updates)) meldet sich das Programm einmal täglich beim Start selbst an, lädt die Liste herunter und zeigt, ob die von GDTF-Share heruntergeladenen Fixtures neuere Revisionen haben. Jede Revision wird einmal gemeldet. Klappt es nicht, meldet es nichts.

### Erneut konvertieren

Das Programm bewahrt die `.gdtf` jedes Fixtures auf, das Sie von GDTF-Share herunterladen. **„Erneut konvertieren“** unter **Optionen › Fixture-Bibliothek › Von GDTF-Share heruntergeladene Fixtures** konvertiert sie mit Ihrer Programmversion neu, ohne sie herunterzuladen: So erhalten sie die Verbesserungen einer neuen Version. Die damit gepatchten Fixtures erhalten die Änderung. Die Zeile erscheint, wenn es von GDTF-Share heruntergeladene Fixtures gibt.

## GDTF importieren

GDTF ist das offene Format, das die Hersteller auf GDTF-Share veröffentlichen (mit kostenlosem Konto).

1. Laden Sie die `.gdtf`-Dateien Ihrer Geräte von gdtf-share.com herunter (oder die `.zip` des Sammel-Downloads). Wie Sie sie im Programm suchen und herunterladen, steht oben unter GDTF-Share.
2. Drücken Sie unter **Optionen › Fixture-Bibliothek › GDTF-Fixtures** **„GDTF importieren…“** und wählen Sie die Dateien, Ordner oder die `.zip`.
3. Sie werden im Hintergrund umgewandelt, mit einem Fortschrittsbalken. **„Stopp“** hält den Import an.

Am Ende wird angezeigt, wie viele umgewandelt wurden und, falls sich eines nicht lesen ließ, warum. Ist dasselbe Fixture bereits in einer anderen Bibliothek, wird das GDTF-Fixture als „(GDTF)“ hinzugefügt, und Sie können beide verwenden. Ein erneuter Import aktualisiert es.

Ein Modus mit mehreren *DMX-Breaks* (zwei DMX-Eingänge oder ein Teil in einem anderen Universum) wird zu mehreren Modi. Der erste Break behält den Namen des Modus. Jeder weitere ist ein eigener Modus, zum Beispiel „Standard (DMX break 2)“, nur mit seinen Kanälen, ab Adresse 1. Patchen Sie ihn als weiteres Fixture an einer eigenen Adresse: **„Fixtures hinzufügen“** erinnert Sie daran, wenn Sie den Modus wählen.

Virtuelle Kanäle (ohne DMX) werden ausgelassen. Sie sind nicht nötig: Ein RGB-Fixture ohne Dimmer leuchtet über seine Farben, und der Grand Master senkt sie.

Manche Kanäle ändern ihre Funktion je nach dem Wert eines anderen Kanals (zum Beispiel dreht die Prismenrotation nur, wenn das Prisma auf „Rotation“ steht). Bei ihnen werden die Funktionen ausgelassen, die nichts tun, und wo es mehrere gibt, trägt jeder Abschnitt ihre Namen zusammen (zum Beispiel „0 deg / Stop“).

Um diese Änderungen bei einem früher importierten Fixture zu sehen, importieren Sie seine `.gdtf` erneut. Bei den von GDTF-Share heruntergeladenen drücken Sie „Erneut konvertieren“.

## Fixture-Dateien importieren

**Optionen › Fixture-Dateien importieren › „Importieren…“** akzeptiert `.qxf`-Definitionen (das Format von QLC+), `.gdtf`-Dateien oder eine `.zip`, die sie enthält. Sie werden der Bibliothek hinzugefügt, und es wird angezeigt, wie viele neu sind.

### Meine QLC+-Fixtures importieren

Haben Sie auf diesem Computer Fixtures in QLC+ erstellt, kopiert **Optionen › „Meine QLC+-Fixtures importieren“ › „Importieren“** sie zu Ihren Fixtures.

## Formate, die sich nicht importieren lassen

Bibliotheken anderer Programme in geschlossenen oder verschlüsselten Formaten lassen sich nicht importieren. Die meisten Fixtures gibt es in der Open Fixture Library oder auf GDTF-Share, das Sie im Programm durchsuchen können; fehlende erstellen Sie auf dieser Seite.
