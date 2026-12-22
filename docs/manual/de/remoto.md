# Fernsteuerung

Die **Fernsteuerung** zeigt die Seiten der [SHOW](show.md) im Browser eines Smartphones oder Tablets, das mit demselben WLAN verbunden ist wie der Computer. Sie müssen nichts installieren: Sie funktioniert in beide Richtungen, was Sie auf dem Smartphone berühren, ändert sich auf dem Computer, und was sich auf dem Computer ändert, sehen Sie auf dem Smartphone.

## Aktivieren

1. Öffnen Sie auf dem Computer **Optionen** (F9) › **Fernsteuerung**.
2. Aktivieren Sie **„Fernsteuerung an“**.
3. Wenn Sie möchten, geben Sie eine **PIN** ein. Ohne PIN kann jeder im Netzwerk die Fernsteuerung nutzen.
4. Darunter erscheinen die **Adressen** des Computers (zum Beispiel `http://192.168.1.20:8800/`), eine für jedes Netzwerk, mit dem er verbunden ist, mit dem Namen des Netzwerks davor. Das WLAN steht zuerst. Die Kopiertaste legt die Adresse in die Zwischenablage. Hat der Computer einen **Namen im Netzwerk**, ist die erste Adresse die des Namens, zum Beispiel `http://dmxtotalcontrol.local:8800/` (weiter unten).

## Smartphone oder Tablet verbinden

1. Verbinden Sie das Smartphone mit **demselben WLAN** wie den Computer.
2. Öffnen Sie den Browser und geben Sie eine der Adressen ein, oder scannen Sie den QR-Code (weiter unten).
3. Gibt es eine PIN, geben Sie sie ein und drücken Sie **OK**. Sie wird auf jedem Gerät nur einmal abgefragt.

Unter Optionen sehen Sie, wie viele Geräte verbunden sind.

> **Tipp:** Legen Sie die Seite auf den Startbildschirm des Smartphones: Sie öffnet sich dann wie eine App, mit dem Symbol des Programms.

> **Tipp:** Verbindet sich das Smartphone nicht, prüfen Sie, ob beide im selben Netzwerk sind und ob die Windows-Firewall DMX Total Control den Netzwerkzugriff erlaubt. Nutzt ein anderes Programm den Port, ändern Sie ihn unter Optionen (der Hinweis erscheint in Rot).

> **Tipp:** Beim ersten Einschalten der Fernsteuerung fragt Windows, ob DMX Total Control das Netzwerk nutzen darf. Erlauben Sie es in **privaten** Netzwerken. Führt Windows das WLAN als **öffentliches** Netzwerk, erreicht das Smartphone den Computer nicht: Stellen Sie es in den Netzwerkeinstellungen von Windows auf privat.

> **Tipp:** Lässt das WLAN des Veranstaltungsorts die Geräte einander nicht sehen, schalten Sie am Computer den **mobilen Hotspot** von Windows ein und verbinden Sie das Smartphone damit. Die Fernsteuerung ist dann immer unter `http://192.168.137.1:8800/` erreichbar.

## Den QR-Code scannen

Bei eingeschalteter Fernsteuerung erscheint unter den Adressen ein **QR-Code**. Damit öffnet sich die Fernsteuerung, ohne etwas einzugeben:

1. Verbinden Sie das Smartphone oder Tablet mit **demselben WLAN** wie den Computer.
2. Richten Sie die Kamera auf den Code.
3. Tippen Sie auf den Link, der erscheint.

- Der Code enthält die Adresse mit dem farbigen Rahmen: anfangs die erste numerische Adresse, die auf jedem Smartphone funktioniert. Für eine andere klicken Sie auf ihre Zeile oder auf ihre QR-Code-Taste.
- Gibt es eine PIN, steckt sie auch im Code: Das Smartphone kommt ohne Abfrage hinein. Die PIN bleibt nicht in der Adresszeile des Browsers stehen.
- Deshalb kann mit PIN jeder hinein, der den Code fotografiert.
- **„Größer“** zeigt den Code groß, um ihn aus ein paar Metern zu scannen.
- Im Design **Nacht** ist der Code gedämpft, damit er nicht blendet.

## Profile: eine PIN für jede Person

Unter Optionen › Fernsteuerung legt **„Profil hinzufügen“** eine weitere PIN an, die nur einen Teil der Fernsteuerung öffnet: Die Inspizienz sieht den Timer und was läuft, wer die Effekte fährt, hat die eigene Seite und das Scharfschalten, und die PIN oben öffnet weiterhin alles.

- **Seiten:** Wählen Sie, welche SHOW-Seiten es bekommt, oder **„Alle Seiten“**. **„Playbacks“** ist die Playback-Seite der Fernsteuerung.
- **„Bedienen“:** Ausgeschaltet sieht das Smartphone seine Seiten, kann aber nichts ändern.
- **„Blackout, Show-Stopp und „Zurückholen““** und **„Spezialeffekte scharf schalten“:** die Tasten in der Leiste der Fernsteuerung. Ohne sie erscheinen sie nicht, und auch der Computer nimmt sie von diesem Smartphone nicht an.
- **„Lichter einleuchten“:** fügt die Seite [„Einleuchten“](remoto.md#von-der-bühne-einleuchten) hinzu. „Bedienen“ ist auch nötig.
- Die Profile werden auf diesem Computer gespeichert, nicht in der Show. Die Seiten gehen nach ihrem **Namen**, ein Profil gilt also für alle Shows, die eine gleichnamige Seite haben. Benennen Sie eine Seite um, sieht das Profil sie nicht mehr.
- Ist die PIN oben leer und hat ein Profil eine PIN, fragt die Fernsteuerung nach einer PIN, und nur die Profile kommen hinein.
- Ein Profil ohne PIN oder mit einer schon vergebenen lässt niemanden hinein: Das steht dann darunter.
- Ändern Sie ein Profil, ändern sich die Smartphones, die es nutzen, sofort. Ändern Sie seine PIN, fliegen sie hinaus.
- Unter den Adressen können Sie wählen, für wen der **QR-Code** ist: Er enthält die PIN dieses Profils.

> **Wichtig:** Eine SHOW-Taste tut auf dem Smartphone dasselbe wie auf dem Computer. Hat eine Seite des Profils eine Taste für Blackout oder zum Scharfschalten, funktioniert sie auch ohne die Berechtigung des Profils.

## Über den Namen finden

Der Router kann dem Computer von einem Tag auf den anderen eine andere Adresse geben. Der Name ändert sich nicht: Bei eingeschalteter Fernsteuerung öffnet das Smartphone `http://dmxtotalcontrol.local:8800/`, auch wenn die Adresse eine andere ist. So funktioniert das Symbol auf dem Startbildschirm weiter.

Öffnen Sie die Fernsteuerung mit dem QR-Code oder einer numerischen Adresse, prüft das Smartphone im Hintergrund, ob es den Computer über den Namen erreicht. Wenn ja, wechselt es von selbst zu `http://dmxtotalcontrol.local:8800/`, auf derselben Seite und ohne nach der PIN zu fragen. Legen Sie das Symbol erst nach diesem Wechsel auf den Startbildschirm: Die Adresszeile zeigt dann den Namen.

- Unter Optionen steht die Adresse **„Über den Namen“** an erster Stelle.
- Den Namen ändern Sie unter **Name im Netzwerk**. Erlaubt sind Buchstaben, Ziffern und Bindestriche; Großbuchstaben werden zu Kleinbuchstaben und Leerzeichen zu Bindestrichen. Leer: kein Name.
- Es funktioniert auf iPhone und iPad sowie auf Smartphones ab Android 12. Auf älteren verwenden Sie eine numerische Adresse oder den QR-Code.
- Es funktioniert nicht, wenn auf dem Smartphone ein VPN aktiv ist oder es mobile Daten nutzt.
- Erreicht das Smartphone den Computer nicht über den Namen, bleibt es ohne Hinweis bei der numerischen Adresse.
- Antwortet der Name später nicht mehr, kehrt das Smartphone zur numerischen Adresse zurück, sofern diese antwortet.
- Nutzt ein anderer Computer im Netzwerk den Namen schon (zum Beispiel ein anderes DMX Total Control), nimmt dieser den nächsten, `dmxtotalcontrol-2`, und Optionen zeigt das unter dem Namen an.
- Ist der Netzwerkport 5353 nicht verfügbar oder nutzen andere Computer den Namen und `-2` bis `-9` schon, erscheint ein Hinweis in Rot. Die numerischen Adressen funktionieren weiter.

## Was Sie sehen

Oben ist die Leiste der Fernsteuerung:

- Der **Name der Show** und die **Tabs** der SHOW-Seiten. Das Smartphone merkt sich die zuletzt geöffnete Seite. Auf einem schmalen Smartphone wird der Name kürzer und verschwindet nur, wenn die Tabs keinen Platz hätten (in einer Show mit Spezialeffekten, deren Scharfschalt-Taste in der Leiste steht).
- Der **Zustand des Computers** (ein Dreieck mit einer Zahl): nur, wenn die [Zustandsanzeige](directo.md#zustandsanzeige) etwas sieht, in Orange (Warnungen) oder Rot (Fehler), mit der Zahl der Probleme; bei einem neuen Fehler blinkt er dreimal. Ein Tippen zeigt die Liste „Zustand des Computers“ mit der Uhrzeit und einem kurzen Text zu jedem Problem (ohne Zahlen oder Adressen; die ersten fünf und wie viele weitere es gibt) und „Beheben Sie es am Computer.“; ein Tippen daneben schließt sie. Solange alles in Ordnung ist, ist er nicht zu sehen.
- Ein **Punkt**, der anzeigt, ob eine Verbindung zum Computer besteht.
- **BO**: Blackout.
- **Scharf schalten** (mit einer Flamme): nur, wenn die Show geschützte Spezialeffekte hat; rot, „SCHARF“, bei scharf geschalteten Effekten. Auf einem hochkant gehaltenen Smartphone (480 px Breite oder weniger) zeigt sie nur die Flamme.
- Die **Hand**: der [Show-Stopp](directo.md#show-stopp). Halten Sie sie eine Sekunde (ein Streifen füllt sich); rot, solange er an ist.
- Die Taste für den **Vollbildmodus**.

Darunter die Seite mit ihren Bereichen, wie auf dem Computer:

- **Tasten**: werden mit dem Finger gedrückt, auch Flash-Tasten (solange der Finger darauf liegt). Sie leuchten, wenn sie aktiv sind.
- **Fader**: werden gezogen; die mit einer **Flash**-Taste haben sie darunter.
- **Drehregler und Räder**: werden bewegt, indem Sie den Finger nach oben und unten ziehen. Fader und Drehregler folgen demselben [Bereich](show.md#fader) wie auf dem Computer und zeigen den tatsächlichen Wert.
- **Gruppen**: ihre Szenen als Tasten und ihr Master.
- **Playbacks**: die Streifen mit Name, laufendem und nächstem Cue, **GO**, **Zurück**, Fader und **Flash**. Ein A/B-Fader zeigt „A/B“ und wie weit seine Überblendung ist, mit gestricheltem Rand. Bereiche, die der aktuellen Seite folgen, haben ◀ ▶ zum Wechseln.
- **Farbrad** und **XY-Feld**, mit ihren Tasten **Freigeben** und **Mitte**.
- **Paletten**: oben die Gruppen und die Paletten nach Art. Ein Tippen setzt die Palette auf die gewählte Gruppe oder nimmt sie weg, und **Alle entfernen** nimmt alle weg. Die gewählte Gruppe ist auf dem Computer und auf den Smartphones dieselbe.
- **Uhr**, **Rhythmus** (**GO**, **Stop** und **BeatGO**; die Tasten von Szenen mit Schritten, Cuelists oder FX auf „BPM der Show“ enthalten ihren Rhythmusbalken), **Notizen**, **Läuft gerade** und **Bild**.
- **Timer**: derselbe wie auf dem Computer, mit **Starten** / **Pause** und **Zurücksetzen**. Starten Sie ihn auf dem Smartphone, läuft er auch auf dem Computer. Halten Sie ihn auf dem Computer an, stoppt er auf allen Smartphones. Als Countdown wird er in der letzten Minute orange und bei null rot.
- **DMX-Pegel**: die 512 Kanäle des gewählten Universums, wie auf dem Computer: Je höher der Wert, desto heller das Feld. Das Smartphone erhält sie etwa 8-mal pro Sekunde, nur solange diese Seite auf dem Bildschirm ist.
- **Live-Mischer**: dieselben Kanalzüge wie der [Mischer](directo.md#mischer) des Computers, nebeneinander: „Alle Fixtures“ und einer für jede Fixture-Gruppe. Passen sie nicht auf den Bildschirm, wischen Sie seitwärts. Jeder Kanalzug hat den Dimmer, **Voll**, **Blackout**, **Farbton**, **Sättigung**, **Farbe zurücksetzen**, **Stroboskop** mit seinem Tempo, **Flash**, **Flash exkl.** und **Voll exkl.**
  - **Flash** und **Flash exkl.** wirken, solange der Finger darauf liegt. Sie werden losgelassen, wenn das Smartphone die Verbindung verliert, sich sperrt oder Sie die App wechseln.
  - Beim Loslassen gehen sie aus, auch wenn sie auf dem Computer eingerastet waren (Strg+Klick).
  - Der Rand eines Kanalzugs wird bei einem Flash oder Voll orange und bei Blackout rot.
  - Was Sie auf dem Smartphone ändern, ändert sich auf dem Computer, und umgekehrt.

Hat ein Playback etwas zugewiesen, fügt die Fernsteuerung eine Seite **„Playbacks“** mit den Streifen der aktuellen Playback-Seite hinzu.

Die Fernsteuerung verwendet dasselbe [Design](opciones.md#allgemein) wie das Programm und erscheint in der Sprache des Smartphones, wenn diese Spanisch, Portugiesisch, Französisch, Italienisch oder Deutsch ist (sonst auf Englisch).

## Von der Bühne einleuchten

Eine Seite auf dem Smartphone, um die Lichter zu bewegen, während Sie auf der Bühne stehen. Aktivieren Sie sie unter **Optionen › Fernsteuerung › „Seite zum Einleuchten“** oder im Profil der Person, die einleuchtet. Die Fernsteuerung fügt sie am Ende hinzu, mit dem Namen **„Einleuchten“**:

1. Geben Sie die **Nummer** eines Fixtures ein und drücken Sie **OK**, oder tippen Sie auf eine **Gruppe**.
2. Mit **◀** und **▶** gehen Sie zum vorherigen und zum nächsten: eins nach dem anderen in der Gruppe oder, bei einem einzelnen Fixture, nach seiner Nummer. **„Alle“** kehrt zur ganzen Gruppe zurück.
3. **„Hervorheben“** stellt es auf Weiß und volle Helligkeit, um es zu finden.
4. Ziehen Sie den Punkt im **Raster**, um es zu bewegen. Mit **„Fein“** bewegt der Finger ihn von seiner Stelle aus und zehnmal langsamer. **„Mitte“** bringt ihn in die Mitte.
5. Die Balken haben Zoom, Fokus, Iris, Gobo und was sonst den Strahl formt, falls das Fixture es hat. **−** und **+** gehen Schritt für Schritt; bei einem Rad von Gobo zu Gobo.
6. Tippen Sie auf eine **Positionspalette**, um die Lichter dorthin zu bringen. Korrigieren Sie die Position und halten Sie eine Sekunde **„Halten, um zu aktualisieren“**: Die Palette behält die neue.

- Es ist **dieselbe Auswahl** und derselbe Programmer wie in Programmieren: Was Sie auf dem Smartphone tun, sieht man am Computer, und umgekehrt. Zwei Personen, die gleichzeitig einleuchten, bewegen dieselben Lichter.
- Was Sie bewegen, bleibt im Programmer, bis Sie **„Freigeben“** drücken oder es am Computer aufnehmen. „Freigeben“ löst alles, was der Programmer von diesen Fixtures hat, auch die am Computer gesetzte Farbe oder den Dimmer.
- Eine Palette zu aktualisieren ändert alle Szenen, die sie verwenden, und lässt sich nicht rückgängig machen.
- Sie funktioniert auch, wenn Programmieren am Computer mit einem Passwort gesperrt ist: Die Erlaubnis ist diese Option oder das Profil.
- Ist Programmieren in Blind, bewegen sich die Lichter nicht, und die Seite sagt es.
- Geschützte Spezialeffekte lassen sich von hier nicht bewegen.

## Sicherheit auf dem Smartphone

- **Scharf schalten**: Ein Tippen verlangt das Gegenteil dessen, was das Smartphone zeigt; eine verspätete oder doppelte Meldung schaltet also nie scharf, was gerade entschärft wurde. Scharf geschaltet sagt ein roter Balken **„EFFEKTE SCHARF“**, was auslöst, und hat **„Entschärfen“** (siehe [Geschützte Spezialeffekte](directo.md#geschützte-spezialeffekte)).
- **Show-Stopp**: die Hand in der Leiste oder eine SHOW-Taste „Show-Stopp“, eine Sekunde gehalten. Ist er an, ein roter Balken **„SHOW-STOPP“** mit **„Halten zum Aufheben“**. Ein Smartphone, das beim Halten die Verbindung verliert, lässt los, ohne etwas zu ändern, und zwei Smartphones gleichzeitig zählen wie ein einziges Halten (siehe [Show-Stopp](directo.md#show-stopp)).
- **Zurückholen, was lief**: nach Alles stoppen ein blauer Balken mit **„Zurückholen“** und einem Streifen von 10 s (ein Tippen in seiner ersten halben Sekunde zählt nicht). Nach einem unerwarteten Beenden sagt derselbe Balken „Vor dem Schließen: zurück zu dem, was lief“: Halten Sie **„Halten zum Zurückholen“** 1 s gedrückt (siehe [Nach einem unerwarteten Beenden](directo.md#nach-einem-unerwarteten-beenden)).
- Diese Balken stehen unter der Leiste der Fernsteuerung, und die Seite wird kürzer. Die SHOW-Tasten „Effekte scharf schalten“, „Show-Stopp“, „Zurückholen“ und „Ausblenden auf Schwarz“ funktionieren vom Smartphone aus und leuchten auch dort.

> **Nicht mit echten Geräten getestet:** Die Fernsteuerung wurde nicht auf einem echten Smartphone in einem WLAN mit Aussetzern ausprobiert, nur die Computerseite und die Webseite in einem Browser.

## Wenn die Verbindung abreißt

Verliert das Smartphone die Verbindung, erscheint „Keine Verbindung mit DMX Total Control. Neuer Versuch…“, und es verbindet sich von selbst neu. Was der Finger gedrückt hielt (ein Flash, eine Taste), wird auf dem Computer losgelassen, damit nichts eingeschaltet bleibt. Auch ein gerade gehaltener Show-Stopp wird losgelassen, ohne etwas zu ändern.
