# Monitor

Der **Monitor** zeigt auf einer Seite, was per DMX hinausgeht, was gerade läuft und was von den Controllern hereinkommt, damit Sie es während der Show im Blick haben. Er dient nur zum Ansehen: Nichts auf dieser Seite ändert die Show oder das, was hinausgeht.

## So öffnen Sie ihn

Der Monitor hat keine F-Taste. Da er mit einem Update kam, ist sein Tab nicht in der [Tab-Leiste](index.md#die-tab-leiste), sondern in ihrem Menü und in **Leiste anpassen** als „Neu“ markiert:

- **Ausgeblendete Tabs › Monitor** öffnet ihn, ohne ihn in die Leiste zu setzen.
- **Tab hinzufügen › Monitor** oder sein Schalter **In der Leiste** in Leiste anpassen setzt ihn in die Leiste, vor Optionen.
- **Strg+1** … **Strg+9** öffnen ihn, wenn sein Tab unter den ersten neun der Leiste ist. In der üblichen Leiste ist er der zehnte: Schieben Sie ihn nach oben, wenn Sie eine dieser Tasten möchten.
- Eine Zuordnung [„Zu einem Tab wechseln“](mapeos.md#zu-einem-tab-wechseln) (von einer Taste, einem Pad oder OSC) öffnet ihn auch außerhalb der Leiste, und unter [Optionen](opciones.md#allgemein) kann er die **Seite beim Start** sein.

Er wird nie gesperrt, weil er nichts ändert: Er öffnet sich auch bei gesperrtem Setup. Bei gesperrter SHOW (siehe [Vollbild und Sperre](show.md#vollbild-und-sperre)) ist er nicht zu sehen: Es bleibt nur die SHOW.

Er liest nur, solange Sie ihn sehen: Auf einer anderen Seite, bei gesperrter SHOW oder bei minimiertem Fenster liest er nichts und kostet den Computer nichts.

## DMX-Ausgang

Die 512 Kanäle eines Universums so, wie sie das Programm verlassen, wie unter [„DMX-Pegel“](salidas.md#dmx-pegel) in Ausgänge: Wählen Sie das **Universum** in der Auswahlliste und, wenn Sie möchten, **„In % anzeigen“**. Nur das Universum, das Sie sehen, wird gelesen, also kosten viele Universen so viel wie eines. Der Monitor wählt sein Universum unabhängig von der Seite Ausgänge, und die Wahl wird nicht gespeichert.

**„Fixture-Namen“** ist schon eingeschaltet: Der Name jedes Fixtures steht in einem Streifen über seinen Kanälen, einmal in jeder Zeile (geht ein Fixture in der nächsten Zeile weiter, steht sein Name in beiden), mit einem Strich dort, wo es beginnt. Fahren Sie mit der Maus über einen Kanal, um sein Fixture und den Text seiner Markierung zu sehen.

Die Markierungen sind die der DMX-Pegel: ein **Schloss** auf einem [geparkten](patch.md#kanäle-parken) Kanal, ein **Schild** auf einem [geschützten Spezialeffekt](directo.md#geschützte-spezialeffekte) und eine **rote Hand** auf dem, was der [Show-Stopp](directo.md#show-stopp) setzt. Solange es eine gibt, steht unter den Kanälen die Legende: „Geparkt“, „Geschützter Spezialeffekt“ und „Show-Stopp“.

## Was gerade läuft

Eine Zeile für jede Szene, die von sich aus läuft: dieselben, die **„Alles stoppen“** stoppt (siehe [Pause, freigeben und stoppen](directo.md#pause-freigeben-und-stoppen)), und auch die, die ein Fader der SHOW hält. Szenen, die in einer anderen laufen (die Schritte einer Szene mit Schritten, die Spuren einer Superszene), erscheinen nicht: Es erscheint die, die sie enthält. Auch der Programmer erscheint nicht. Die Liste wird viermal pro Sekunde aktualisiert.

Jede Zeile trägt die Farbe und das Symbol ihres Typs, ihren Namen und darunter ihren Typ (gefolgt von „Pausiert“, wenn sie pausiert ist) und ihre Herkunft: „Gruppe …“ (die Gruppe, in der sie läuft), „Playback“, „Fader der SHOW“ (ein hochgezogener Fader der SHOW hält sie) oder „Flash“ (solange ein Flash gehalten wird); und bei einer Cuelist die Cue auf der Bühne und ihr Name („Cue 2 · Refrain“). Rechts ihr Pegel: der ihres Playbacks oder Faders, des Masters ihrer Gruppe und des Dimmers der Szene, vor dem Grand Master.

Die Zeilen haben keine Tasten: Um etwas zu stoppen, verwenden Sie „Alles stoppen“, die Gruppe oder das Playback. Läuft nichts, steht in der Liste „Nichts läuft“.

## Eingänge

Es ist derselbe Monitor wie der Tab [„Monitor“ unter Zuordnungen](mapeos.md#monitor): Uhrzeit, **IN** oder **OUT**, das Gerät (oder „Tastatur“), die Nachricht und ihr Wert, die neuesten oben. **„Leeren“** leert die Liste hier und unter Zuordnungen. Hier sehen Sie ihn auch bei gesperrtem Setup. Bei vielen Nachrichten hintereinander wird die Liste zehnmal pro Sekunde aktualisiert; in einem schmalen Fenster steht die Uhrzeit ohne Millisekunden.

> **Nicht mit echten Geräten getestet:** wie viel CPU der Monitor auf dem Bildschirm mit laufendem DMX-USB-Ausgang und mit vielen Art-Net- oder sACN-Universen braucht, und die Eingänge bei vielen Nachrichten hintereinander von einem Controller oder einem DMX-Pult.
