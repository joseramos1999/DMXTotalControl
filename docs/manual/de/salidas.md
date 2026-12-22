# Ausgänge

![Die Seite Ausgänge](../img/salidas.png)

**Ausgänge** (F7) verbindet jedes **Universum** der Show (512 DMX-Kanäle) mit einem **Interface**: einem DMX-USB-Interface, einem Art-Net-Node oder einem sACN-Ausgang. Außerdem enthält die Seite den Monitor für die [DMX-Pegel](salidas.md#dmx-pegel), der live zeigt, was ausgegeben wird.

Im Kopf:

- **„Universen“** / **„DMX-Pegel“**: die beiden Ansichten der Seite.
- **„Neu suchen“**: sucht erneut nach angeschlossenen Interfaces.
- **„Prüfen“**: die [Rig-Prüfung](patch.md#rig-prüfen), mit der Zahl der schweren Probleme oder Warnungen.
- **„Universum entfernen“** und **„Universum hinzufügen“**.

## Ein Universum verbinden

1. Schließen Sie das Interface an den Computer an (oder ans Netzwerk, bei Art-Net und sACN).
2. Erscheint es nicht unter **„Erkannte Ausgänge“**, drücken Sie **„Neu suchen“**.
3. Öffnen Sie in der Zeile des Universums die Auswahlliste (dort steht „Nicht verbunden“) und wählen Sie den Ausgang.

Jeder Ausgang erscheint mit dem Namen seines Typs und dem des Interfaces oder Netzwerks: „DMX USB — …“, „ArtNet — …“, „E1.31 — …“ (E1.31 ist sACN). Das verbundene Universum wird grün markiert. Zum Trennen wählen Sie „Nicht verbunden“.

DMX-USB-Interfaces (FTDI-Interfaces wie Enttec, Eurolite oder DMXKing sowie serielle) werden automatisch erkannt, wenn Sie sie bei laufendem Programm anschließen oder abziehen. Ziehen Sie das eines Universums ab, wartet das Universum auf genau dieses Interface („Warte auf …“) und kehrt beim Wiederanschließen zu ihm zurück, auch in anderer Reihenfolge: Es wechselt nie zu einem anderen. Nur zwei identische Interfaces mit derselben Seriennummer (manche Klone) lassen sich nicht unterscheiden: Öffnen Sie die Show in diesem Fall mit beiden angeschlossen. Ändern sich die Interfaces, schließen und öffnen sich die offenen DMX-USB-Ausgänge kurz. uDMX- und Peperoni-Interfaces, die bei laufendem Programm angeschlossen werden, erscheinen nach einem Neustart. Die [Zustandsanzeige](directo.md#zustandsanzeige) wird rot („Universum 1 ohne Schnittstelle“), bis es zurück ist (orange, wenn das Universum keine Fixtures hat oder es beim Öffnen der Show schon fehlte).

Ein Universum, das über einen MIDI-Port ausgibt (selten), wartet ebenfalls über seinen Namen auf diesen Port („Warte auf …“) und kehrt beim Anschließen zu ihm zurück.

Art-Net- und sACN-Ausgänge sind die Netzwerkadressen dieses Computers („ArtNet — 192.168.1.10“). Öffnen Sie eine Show, deren Adresse auf keiner Netzwerkkarte dieses Computers liegt (ein anderer Laptop, das Kabel des Nodes nicht eingesteckt), wartet das Universum auf diese Adresse („Warte auf 192.168.1.10“), statt über eine andere Karte auszugeben, und beim Speichern bleibt sie in der Show erhalten. Sobald eine Karte diese Adresse hat (Sie stecken das Kabel ein, das Netzwerk vergibt sie), kehrt das Universum innerhalb weniger Sekunden von selbst zu ihr zurück. Eine Adresse, die bei laufendem Programm erscheint (eine andere Karte, ein VPN), kommt ans Ende der Liste, ohne die anderen zu verschieben; eine, die verschwindet, bleibt bis zum Neustart des Programms in der Liste.

Verliert die Netzwerkkarte eines Art-Net- oder sACN-Ausgangs während der Show ihre Verbindung oder verschwindet sie (das Kabel löst sich, das WLAN fällt aus), warnt die [Zustandsanzeige](directo.md#zustandsanzeige) nach wenigen Sekunden; kommt die Karte mit einer anderen Adresse zurück, wählen Sie diesen Ausgang. Eine Zeile mit einem Problem der Zustandsanzeige ist nie grün: Ihr Rand wird rot (orange ohne Fixtures), und unter ihrem Namen steht, was los ist („Die Schnittstelle ist nicht verbunden“, „Die Schnittstelle öffnet sich nicht“, „Das Netzwerk 192.168.1.10 ist nicht da“).

Kann der Ausgang, den die Show verlangte, so nicht warten (eine Ausgangsart, die auf diesem Computer nicht installiert ist, oder ein Interface, das nicht nach seinem Namen gesucht wird), bleibt das Universum unverbunden oder geht über den Ausgang mit seiner Nummer hinaus: Unter seinem Namen steht in Orange, welchen Ausgang die Show verlangte („Die Show: ArtNet — 192.168.1.10 (hier nicht installiert)“ oder „(nicht hier)“), es wird nicht grün markiert und [„Prüfen“](patch.md#rig-prüfen) meldet es.

> **Nicht mit echten Geräten getestet:** abgezogene und wieder eingesteckte Netzwerkkarten, verlorenes WLAN, Adressänderungen und ob Art-Net- und sACN-Nodes wieder empfangen, wenn ihre Adresse zurückkommt.

Die Verbindung wird für den nächsten Programmstart gespeichert und mit der Show gespeichert: Ein Ausgang, den die Show verlangte und der nicht auf diesem Computer ist, bleibt gespeichert, bis Sie einen anderen wählen.

> **Tipp:** DMX-USB-Interfaces mit FTDI-Chips brauchen deren Treiber. Haben Sie sie nicht, bietet der Installer des Programms am Ende die Seite zum Herunterladen an.

## Mehrere Ausgänge und Netzwerkeinstellungen

Ein Universum kann gleichzeitig über mehrere Wege hinausgehen, mit denselben Werten: zum Beispiel über das DMX-USB-Interface für das Licht und über Art-Net für einen anderen Computer. Drücken Sie in seiner Zeile **„Ausgang hinzufügen“** und wählen Sie einen weiteren. Um einen zu entfernen, wählen Sie in seiner Auswahlliste „Nicht verbunden“. Die Zeile ist nur grün, wenn alle hinausgehen.

Unter einem Netzwerkausgang (Art-Net oder sACN) sehen Sie, wohin er geht. Der Button mit dem Zahnrad öffnet seine Einstellungen:

- **Universum:** die Nummer, die es im Netzwerk hat. Bei Art-Net beginnt sie bei 0, und daneben sehen Sie sie als Net, Subnet und Universum, so wie viele Nodes sie verlangen. Bei sACN beginnt sie bei 1. Ohne Änderung ist Universum 1 des Programms die 0 bei Art-Net und die 1 bei sACN.
- **Senden an:** **„Alle“** Geräte im Netzwerk oder **„Eine Adresse“**, die IP eines einzelnen Geräts. Bei Art-Net stehen darunter die Nodes, die geantwortet haben: Klicken Sie auf einen, um seine Adresse zu übernehmen.
- **Priorität** (nur sACN): Senden zwei Geräte dasselbe Universum, folgen die Empfänger der höchsten. Üblich ist 100, das Maximum ist 200.
- **Mit „Blind“ senden, was Sie programmieren:** Solange „Blind“ in Programmieren aktiv ist, sendet dieser Ausgang den Inhalt des Programmers mit seinen FX, und die anderen bleiben bei der Bühne. Das ist für einen Visualisierer: **Schalten Sie es nicht für einen Ausgang mit echten Scheinwerfern ein**. Schalten Sie „Blind“ aus, sendet er wieder dasselbe wie die anderen. Die geschützten Spezialeffekte gehen auch hier nie aus dem Programmer hinaus, und Blackout und der Show-Stopp verdunkeln ihn ebenfalls.

Die Ausgänge und ihre Einstellungen werden mit der Show gespeichert. Ohne gespeicherte Show merkt sich das Programm nur den ersten Ausgang jedes Universums, ohne seine Einstellungen.

> **Nicht mit echten Geräten getestet:** zwei Ausgänge gleichzeitig, die Einstellungen mit Art-Net- und sACN-Nodes und die Liste der Nodes.

## Ankommendes DMX mischen

Ein Universum kann auch das DMX eines anderen Pults oder Programms empfangen (über Art-Net, über sACN oder über ein DMX-USB-Interface mit Eingang) und mit dem mischen, was hinausgeht: Zum Beispiel gibt das Videoprogramm die Farbe der LED-Bars vor, und Sie machen den Rest. Drücken Sie **„Eingang hinzufügen“** in seiner Zeile:

- **Kommt von:** die Netzwerkadresse dieses Computers oder das Interface, über das es ankommt. Im Netzwerk wählen Sie auch die Universumsnummer, wie bei den Ausgängen. Ein Interface mit nur einem Anschluss kann nicht gleichzeitig senden und empfangen: Ist es schon ein Ausgang, wird es nicht als Eingang geöffnet.
- **Mischung:** **„Der höchste Wert gewinnt, im ganzen Universum“** oder **„Er bestimmt, bei den gewählten Fixtures“**: Bei diesen Fixtures sehen Sie nicht, was Sie starten oder programmieren.

Grand Master, Grenzen, Mixer, geparkte Kanäle, Blackout und Show-Stopp gehen vor dem, was ankommt, und es löst nie einen [geschützten Spezialeffekt](directo.md#geschützte-spezialeffekte) aus. Die Kanäle ohne Fixture sinken nicht mit dem Grand Master, aber Blackout schaltet sie aus.

**„Alles stoppen“** (Esc) nimmt ihn aus den Lichtern, und [„Zurückholen, was lief“](directo.md#zurückholen-was-lief) bringt ihn zurück. Die Taste **„DMX-Eingang“** über den Universen schaltet ihn ein und aus; Sie können sie auch [zuordnen](mapeos.md) und in die SHOW bringen. Wenn Sie eine Show mit Eingängen öffnen, sind sie eingeschaltet.

Unter den Ausgängen des Universums sehen Sie, woher er kommt und ob er ankommt. Kommt im Netzwerk 5 Sekunden lang nichts an oder wird sein Interface abgezogen, bleiben die Lichter bei den zuletzt gesendeten Werten, und die [Zustandsanzeige](directo.md#zustandsanzeige) warnt. Bei einem USB-Interface wird nicht bemerkt, wenn sein DMX-Kabel abgezogen wird. Ein Universum, das dieses Programm selbst sendet, wird nicht gemischt.

> **Nicht mit echten Geräten getestet:** der Eingang eines anderen Pults, eines anderen Programms oder eines Interfaces. Wenn nichts ankommt, prüfen Sie, ob die Windows-Firewall DMX Total Control durchlässt.

## Universen

- **„Universum hinzufügen“** fügt eines am Ende hinzu. Beim Patchen wählen Sie, in welches Universum jedes Fixture kommt.
- Klicken Sie auf den **Namen** eines Universums, um ihn zu ändern (der Name wird mit der Show gespeichert).
- **„Universum entfernen“** entfernt das **letzte** (eines bleibt immer). Sind darin Fixtures gepatcht, geht das nicht: Verschieben Sie sie vorher im Patch in ein anderes Universum oder löschen Sie sie. Ist es der Eingang eines Controllers, wird vorher nachgefragt, denn dieser Controller funktioniert dann nicht mehr, bis Sie ihn unter Zuordnungen wieder aktivieren.

## DMX-Pegel

**„DMX-Pegel“** zeigt die 512 Kanäle eines Universums so, wie sie das Programm verlassen, mit allem angewendet (Szenen, Programmer, Mischer, Grand Master, Grenzen, geparkte Kanäle, Show-Stopp…); ein entschärfter geschützter Spezialeffekt steht auf 0, auch wenn seine Szene läuft:

- Wählen Sie das **Universum** in der Auswahlliste.
- Jedes Feld enthält die Kanalnummer und ihren Wert (0–255). **„In % anzeigen“** wechselt zu Prozent.
- Felder mit Rand gehören zu einem Fixture. Fahren Sie mit der Maus über einen Kanal, um zu sehen, zu welchem Fixture er gehört („Name — Kanal N“). Mit **„Fixture-Namen“** steht der Name jedes Fixtures über seinen Kanälen, einmal in jeder Zeile.
- Oben rechts im Feld kennzeichnet ein **Schloss** einen [geparkten](patch.md#kanäle-parken) Kanal („geparkt auf 77“, „· auch im Blackout“), ein **Schild** einen [geschützten Spezialeffekt](directo.md#geschützte-spezialeffekte) („geschützter Spezialeffekt (entschärft: Ausgang 0)“, „(scharf)“ oder, mit Schloss, „ausgeschaltet geparkt“) und eine **rote Hand**, was der [Show-Stopp](directo.md#show-stopp) setzt („Show-Stopp“ oder „Show-Stopp: bleibt, wo er ist“ bei Pan und Tilt). Ein unter dem Show-Stopp geparkter Kanal sagt „geparkt auf 77, unter dem Show-Stopp“, und während eines Ausblendens auf Schwarz sagt einer ohne „auch im Blackout“ „geparkt auf 77, sinkt mit dem Ausblenden auf Schwarz“. Die Markierungen stehen auf dem eigenen Kanal des Fixtures, vor dem Tauschen von Pan und Tilt. Solange es eine Markierung gibt, steht ihre Legende unter den Kanälen.

> **Tipp:** Reagiert ein Fixture nicht, schauen Sie hier, ob sich sein Kanal bewegt. Bewegt er sich, liegt das Problem im Kabel, in der Adresse des Geräts oder im Interface; wenn nicht, im Patch oder in dem, was Sie starten.

Derselbe Monitor kann auch ein Bereich der [SHOW](show.md) sein („DMX-Pegel“) und steht auf der Seite [Monitor](monitor.md#dmx-ausgang), mit den Fixture-Namen.

## DMX-Eingang

Ein Interface mit DMX-Eingang (oder ein daran angeschlossenes Pult) kann das Programm steuern: Es wird unter [Zuordnungen](mapeos.md#geräte) als Gerät aktiviert. Wie Sie Ankommendes mit den Lichtern mischen, steht unter [Ankommendes DMX mischen](salidas.md#ankommendes-dmx-mischen).
