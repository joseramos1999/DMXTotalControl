/*
  DMX Total Control
  iomanager.h

  Copyright (c) DMX Total Control contributors

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#ifndef IOMANAGER_H
#define IOMANAGER_H

#include <QObject>
#include <QVariant>
#include <QByteArray>
#include <QHash>
#include <QStringList>

class InputOutputMap;
class NetworkWatcher;
class MidiWatcher;
class QLCIOPlugin;
class Doc;

/**
 * Universes and output patching. Outputs come from the QLC+ I/O plugins,
 * so every interface QLC+ supports (DMX USB, uDMX, Art-Net, sACN...) is
 * available here.
 */
class IOManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList universes READ universes NOTIFY universesChanged)
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY outputsChanged)

public:
    IOManager(Doc *doc, QObject *parent = nullptr);

    /** The patches of $plugin find their line by its name, never the line
     *  that took its number, and wait for it while it isn't there
     *  (KPluginLinesByName): DMX USB and MIDI, whose lines are numbered anew
     *  when a device comes or goes, and the network plugins ($network:
     *  Art-Net, sACN and OSC, whose lines are the addresses of this
     *  computer; the NetworkWatcher looks at them). Nothing for none */
    static void markLinesByName(QLCIOPlugin *plugin, bool network = false);

    /** The settings a network plugin has: "artnet", "sacn"; empty: none */
    static QString settingsKind(const QLCIOPlugin *plugin);

    /** The network cards of this computer, for the network outputs and
     *  inputs */
    NetworkWatcher *network() const;

    /** Parte 2 · 4: when the MIDI ports are looked at again (a device plugged
     *  in or out, «Buscar de nuevo», back from sleep, a port waited for) */
    MidiWatcher *midiWatcher() const;

    /** Developer (--midi-plugin-dir, with --grab only): the MIDI plugin of
     *  the tests from $folder (build/dtc/test/testmidi) as «MIDI», with no
     *  port: a controller of the show waits for its port in the screenshots
     *  (they load no real MIDI plugin). @return whether it was loaded */
    bool loadScreenshotMidi(const QString &folder);
    /** Developer (--midi-plug, with --grab and --midi-plugin-dir only): the
     *  ports $ports (inputs and outputs) plugged into the MIDI plugin of the
     *  tests loaded by loadScreenshotMidi(), and looked at at once, as when a
     *  device comes. Never a real plugin. @return whether its ports changed */
    bool plugScreenshotMidi(const QStringList &ports);

    /** [{ index, name, plugin, line, outputName, open; waiting: true while
     *  its line isn't there (of its first output); outputs: the same of each
     *  one, with the settings of a network one: kind ("artnet", "sacn") and
     *  settings { universe, address (empty: to everybody), priority (sACN) }
     *  }] */
    QVariantList universes() const;

    /** The outputs and inputs in one line, for the session log (English;
     *  from the patches only, never the lines of a plugin): universes with
     *  the same output together. "outputs: U1-8 ArtNet "192.168.18.75"
     *  waiting; U9 DMX USB "FT232R USB UART" open; U10 none; inputs: U1
     *  MIDI "APC mini mk2" open, feedback open" (states: open, waiting, not
     *  open; "inputs: none") */
    QString summary() const;

    /** Every output line of every plugin: [{ plugin, line, name, key }] */
    QVariantList outputs() const;

    /** The output $index of $universe (one more after the last) goes to
     *  $line of $plugin. Nothing when another output of it has that line */
    Q_INVOKABLE void setOutput(int universe, const QString &plugin, int line, int index = 0);
    Q_INVOKABLE void clearOutput(int universe, int index = 0);
    /** The settings of a network output, as universes() gives them.
     *  @return false when it has none, or the address isn't one */
    Q_INVOKABLE bool setOutputSettings(int universe, int index, const QVariantMap &settings);
    /** The Art-Net nodes that answered there: [{ name, address }] */
    Q_INVOKABLE QVariantList networkNodes(int universe, int index) const;
    Q_INVOKABLE void setUniverseName(int universe, const QString &name);

    Q_INVOKABLE void addUniverse();
    /** What uses a universe: { fixtures: how many fixtures have channels in
     *  it, devices: the names of the controllers whose input it is } */
    Q_INVOKABLE QVariantMap universeUse(int universe) const;
    /** Remove the last universe (never the only one). Refused while fixtures
     *  are patched in it: they would be left on a universe that doesn't exist
     *  (and the engine writes to the universe of each fixture). A controller
     *  whose input it is turns its LEDs off first, and is disabled.
     *  @return whether it was removed */
    Q_INVOKABLE bool removeLastUniverse();

    /** "Rescan": the DMX USB plugin probes its interfaces again (one plugged
     *  in since, one that didn't answer the first time), and the lists are
     *  read again. The DMX USB lines open are closed and opened again by
     *  their patches (a moment), each one on its interface. The network
     *  cards are read again when a universe uses or waits for one. Parte 2
     *  · 4: the MIDI ports too (a universe may output to one): those there
     *  stay open, a port there that didn't open is tried again */
    Q_INVOKABLE void refresh();

    /** «Use 192.168.18.80»: every universe that outputs to the network
     *  address $from goes to $to, the same kind of output (Art-Net, sACN,
     *  OSC) with its settings (the card got another address). Only asked,
     *  never by itself. @return how many outputs moved */
    Q_INVOKABLE int useNetworkAddress(const QString &from, const QString &to);

    /** Last output values of a universe (512 values, after the grand master) */
    Q_INVOKABLE QVariantList channelValues(int universe) const;
    /** The same as bytes: always 512, zeros where nothing was written (the
     *  DMX levels of the remote control) */
    QByteArray lastValues(int universe) const;

signals:
    void universesChanged();
    void outputsChanged();
    /** The last universe goes now: what it patches can still be reached */
    void universeAboutToBeRemoved(int universe);

public slots:
    /** A USB device plugged in or out (HotPlugMonitor; on Windows the window
     *  passes it the device changes, main.cpp): the DMX USB plugin looks
     *  again, if it is one of its interfaces. Only that plugin here: the MIDI
     *  ports are looked at by the MidiWatcher, which the window tells of
     *  every device change itself (main.cpp: one way, never two looks for one
     *  device); its look keeps the ports there open and touches nothing when
     *  nothing changed (a DMX USB interface plugged in) */
    void slotDeviceAdded(uint vid, uint pid);
    void slotDeviceRemoved(uint vid, uint pid);

public:
    /** A DMX USB interface that came since the plugin's first search (at the
     *  start, before the window was told of the devices: main.cpp), and the
     *  MIDI ports that came meanwhile (MidiWatcher::poke()) */
    void lookForInterfaces();

private slots:
    /** A universe added or removed (a show loading: told once it is loaded) */
    void slotUniversesChanged();
    /** The lines of $plugin changed (a rescan, a device plugged in or out,
     *  a network address that came): the session log says which DMX USB
     *  interfaces came or went, and which patches got their line back or
     *  lost it */
    void slotPluginConfigurationChanged(const QString &plugin);
    void slotUniverseWritten(quint32 universe, const QByteArray &data);
    /** What each patch is now (for the next slotPluginConfigurationChanged) */
    void rememberPatchStates();

private:
    void saveDefaults();
    /** Each patch: "output|<universe>|<index>", "input|<universe>",
     *  "feedback|<universe>" -> { plugin, line name or number, state } */
    QHash<QString, QStringList> patchStates() const;
    /** The DMX USB interfaces now, against the ones known before */
    void tellDmxUsbChanges();
    /** The DMX USB plugin told of a device ($added or removed); false
     *  without the plugin */
    bool tellDmxUsb(uint vid, uint pid, bool added);
    /** Its inputs and outputs, to see whether a rescan found something */
    int dmxUsbLines() const;

private:
    Doc *m_doc;
    InputOutputMap *m_ioMap;
    QHash<quint32, QByteArray> m_lastValues;
    NetworkWatcher *m_network;
    MidiWatcher *m_midi;
    /** For the session log: the patches, and the DMX USB interfaces, as they
     *  were last time */
    QHash<QString, QStringList> m_patchStates;
    QStringList m_dmxUsbLines;
};

#endif
