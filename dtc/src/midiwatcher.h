/*
  DMX Total Control
  midiwatcher.h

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

#ifndef MIDIWATCHER_H
#define MIDIWATCHER_H

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QHash>
#include <QList>
#include <QStringList>

class Doc;
class QLCIOPlugin;

/**
 * When to look at the MIDI ports again (Parte 2 · 4 «Los controladores MIDI
 * se reconectan solos»). The MIDI plugin reads its ports when it loads; this
 * asks it to compare them with the ports there now (its slot
 * rescanIfChanged(bool), called by its name: the interface of the plugins is
 * unchanged) when it is worth it:
 *
 *  - a device change Windows tells the window (WM_DEVICECHANGE: a device
 *    arrived or went, the device tree changed), poke(). They come in bursts
 *    (a USB device is several interfaces: 13 messages in a second for an APC
 *    mini mk2 plugged in), so one check 300 ms after the last one, and two
 *    more 1.5 s and 4 s later (Windows makes the MIDI ports after the USB
 *    arrival, sometimes after installing a driver);
 *  - a device that went, named by that message (DBT_DEVICEREMOVECOMPLETE of
 *    a device interface): the ports open on it are lost at once
 *    (tellRemoved()), then poke(): back before the look in the same USB
 *    port, under the same names, its handles are dead all the same;
 *  - a port the plugin lost while open (its signal deviceLost()), poke();
 *  - the window ready and back from sleep, poke(); «Buscar de nuevo»,
 *    checkNow(true);
 *  - every 3 s, only while a MIDI patch waits for its port or has its port
 *    there but not open (ports that send no USB event: Bluetooth MIDI,
 *    virtual ports; an event missed; a port another program held, which
 *    its patch tries again then, portsRetried()). The patches only are
 *    read for that.
 *
 * A check is cheap (the plugin reads the names of the ports, it opens
 * nothing) and does nothing when nothing changed. When the ports changed the
 * plugin keeps the ports still there open and tells the engine, which finds
 * the port of each patch by its name; the session log says which ports came
 * and went.
 */
class MidiWatcher : public QObject
{
    Q_OBJECT

public:
    explicit MidiWatcher(Doc *doc, QObject *parent = nullptr);
    ~MidiWatcher();

    /** A plugin it asks: its name says MIDI and it has rescanIfChanged(bool)
     *  (the MIDI plugin; «Test MIDI» in the tests) */
    static bool isWatchable(const QLCIOPlugin *plugin);
    /** Its ports come and go by themselves while the program runs: a
     *  watchable plugin that keeps its open ports open when it looks again
     *  (KPluginKeepsOpenLines: the Windows MIDI plugin) */
    static bool findsPortsByItself(const QLCIOPlugin *plugin);
    /** The plugins loaded that it asks */
    QList<QLCIOPlugin *> plugins() const;

    /** Whether the Windows message $message (a MSG) is a device change
     *  worth a look: WM_DEVICECHANGE with DBT_DEVICEARRIVAL,
     *  DBT_DEVICEREMOVECOMPLETE or DBT_DEVNODES_CHANGED (any device class).
     *  Always false elsewhere */
    static bool isDeviceChange(const void *message);
    /** The device-interface path a Windows message $message (a MSG) says
     *  went: WM_DEVICECHANGE, DBT_DEVICEREMOVECOMPLETE of a device
     *  interface (any class). Empty for any other message, and elsewhere */
    static QString removedInterface(const void *message);
    /** A message of the window (HotPlugFilter, main.cpp): poke() for a
     *  device change; a device interface that went is told to the plugins
     *  first (tellRemoved()). @return whether it was a device change */
    bool nativeMessage(const void *message);
    /** The device of the device-interface path $path went: every plugin it
     *  asks that has interfaceRemoved(QString) (the MIDI one) marks the
     *  ports open on it lost (they are gone at the next look: a fast
     *  re-seat into the same USB port lists them again under the same
     *  names, their handles dead). @return whether a port was */
    bool tellRemoved(const QString &path);

    /** A check now. $force: the plugin also tells the engine when nothing
     *  changed, so the patches try their ports again («Buscar de nuevo»).
     *  @return whether the ports of some plugin changed */
    bool checkNow(bool force = false);

    /** Whether the 3 s look runs now */
    bool isPolling() const;
    /** Some patch of a MIDI plugin (input, LEDs or output) waits for its
     *  port. From the patches only */
    bool anyWaiting() const;
    /** Some patch of a MIDI plugin that finds its ports by itself has its
     *  port there but not open (another program holds it), other than one
     *  whose port another universe has open (one input patched into two
     *  universes: the second never opens). From the patches only */
    bool anyNotOpen() const;

    /** Tests: the wait after a poke, the follow-ups after that check (ms
     *  after it, growing) and the time between two looks while a patch
     *  waits */
    void setIntervalsForTests(int debounceMs, const QList<int> &followUpsMs, int pollMs);
    /** Tests: how many checks it made (the plugins asked) */
    int checksForTest() const;

signals:
    /** A check was made; $changed: the ports of some plugin changed */
    void checked(bool changed);
    /** The 3 s look opened a port there that didn't open before (anyNotOpen():
     *  only those patches were tried again, the plugin wasn't told to
     *  reconnect them all): ControlMapper says the controller is back */
    void portsRetried();

public slots:
    /** Something may have changed: one check 300 ms after the last poke,
     *  then two more (1.5 s and 4 s after it). The follow-ups look at a
     *  port there but not open again (as «Buscar de nuevo»: a port opened
     *  too early, before Windows was done with it) */
    void poke();
    /** The patches may have changed: the 3 s look starts or stops */
    void update();

private slots:
    void debounced();
    void followUp();
    void pollTick();

private:
    /** Its deviceLost() for each plugin it asks, once; their ports now, for
     *  the session log */
    void attach();
    /** The session log: which ports of $plugin came and went */
    void logPorts(QLCIOPlugin *plugin);
    /** Each patch of anyNotOpen() tries its port again (its reconnect():
     *  these plugins keep their ports open, nothing else is closed).
     *  @return whether one opened */
    bool retryNotOpen();

private:
    QPointer<Doc> m_doc;
    QTimer m_debounce;
    QTimer m_followUp;
    QTimer m_poll;
    QList<int> m_followUps;
    int m_nextFollowUp;
    int m_checks;
    /** The plugins whose deviceLost() it listens to */
    QList<QPointer<QObject>> m_attached;
    /** The ports of each plugin as the session log last said them */
    QHash<QString, QStringList> m_inputs;
    QHash<QString, QStringList> m_outputs;
};

#endif
