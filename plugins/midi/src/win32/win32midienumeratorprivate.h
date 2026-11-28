/*
  Q Light Controller
  win32midienumeratorprivate.h

  Copyright (c) Heikki Junnila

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

#ifndef WIN32MIDIENUMERATORPRIVATE_H
#define WIN32MIDIENUMERATORPRIVATE_H

#include <Windows.h>
#include <QObject>
#include <QList>
#include <QMap>
#include <QStringList>
#include <QVariant>
#include <QElapsedTimer>
#include <QSet>

#include "midienumerator.h"

class MidiOutputDevice;
class MidiInputDevice;
class MidiDevice;

class MidiEnumeratorPrivate final : public QObject
{
    Q_OBJECT

public:
    MidiEnumeratorPrivate(MidiEnumerator* parent);
    ~MidiEnumeratorPrivate();

    MidiEnumerator* enumerator() const;

    static QString extractInputName(UINT id);
    static QString extractOutputName(UINT id);

    static QVariant makeUID(const QString& name, QMap<QString, int>& seen,
                            const QMap<QString, QStringList>& deviceMap);

    void rescan();

    /** DMX Total Control: the ports winmm lists now against the devices
     *  (names only, no port opened: microseconds), plus the ports lost
     *  while open (isLost(), or another device-interface path under the
     *  same name, or open on the device of a port lost or gone). The lists
     *  are read until two reads agree (Windows changes them in a thread of
     *  its own: a device-interface path read on a list that moved is
     *  another port's); still moving after a few reads: false, nothing
     *  touched, deviceLost() (later) so the plugin is looked at again soon.
     *  Nothing changed and not $force: false, nothing done. Else the lists
     *  are made again keeping every device still there as it is, open or
     *  not (only its winmm ID changes, MidiLineMatch); new ports get new
     *  devices; the others are closed and deleted, or kept aside when their
     *  close failed (keptAside()). A port lost while open is left out this
     *  time with every port of its name (it counts as gone) and comes back
     *  as a new device at a later look: once winmm's list changed, after
     *  lostHoldMs(), or $force. Emits nothing else (MidiPlugin does,
     *  without its lock). @return whether the lists changed */
    bool rescanIfChanged(bool force);

    /** The devices whose close failed: never deleted while winmm may call
     *  them (until the plugin goes) */
    QList<MidiDevice*> keptAside() const;

    /** How long a port lost while open, still listed, waits before it is
     *  offered again (a device going: winmm lists it a moment more, and it
     *  wouldn't open). The tests change it */
    static int lostHoldMs();
    static void setLostHoldMs(int ms);

    MidiOutputDevice* outputDevice(const QVariant& uid) const;
    MidiInputDevice* inputDevice(const QVariant& uid) const;

    QList <MidiOutputDevice*> outputDevices() const;
    QList <MidiInputDevice*> inputDevices() const;

signals:
    void configurationChanged();
    /** DMX Total Control: a device lost its port while open (queued from
     *  the thread that saw it), or a look found the lists still moving: the
     *  plugin is to be looked at again soon */
    void deviceLost();

public:
    /** DMX Total Control: Windows says the device whose device-interface
     *  path is $path went (DBT_DEVICEREMOVECOMPLETE): every port open on
     *  that device (MidiLineMatch::interfaceKey(), either direction) is lost
     *  now, though winmm may list it a moment more, or again under the same
     *  name (a fast re-seat into the same USB port: a dead handle a names
     *  look never sees). @return how many */
    int markInterfaceLost(const QString &path);

private:
    /** DMX Total Control: a device out of the lists: closed and deleted, or
     *  kept aside when its close failed */
    void retire(MidiDevice *device);
    /** The names of winmm's inputs ($input) or outputs, by their winmm ID.
     *  The ports at its end winmm didn't name are left out; $holes: one it
     *  didn't name has others after it (an empty name keeps their IDs).
     *  @return false when the count changed while they were read */
    static bool readNames(bool input, QStringList *names, bool *holes);
    /** The names of the ports lost now, of each direction (see
     *  rescanIfChanged()), against the lists $inputsNow / $outputsNow:
     *  isLost(), open on another device-interface path than the one there
     *  under its name, or open on the same device (its path) as a port lost
     *  or gone, of either direction */
    void findLost(const QStringList &inputsNow, const QStringList &outputsNow,
                  QSet<QString> *lostInputs, QSet<QString> *lostOutputs);
    /** The lists made again from winmm's (read and checked): see
     *  rescanIfChanged(). Every port of a name in $lostInputs/$lostOutputs
     *  is left out this time */
    bool update(bool force, const QStringList &inputsNow, const QStringList &outputsNow,
                const QSet<QString> &lostInputs, const QSet<QString> &lostOutputs);

private:
    QList <MidiOutputDevice*> m_outputDevices;
    QList <MidiInputDevice*> m_inputDevices;

    /** DMX Total Control: the devices whose close failed; the ports lost
     *  while open and left out (input or output, name), with winmm's lists
     *  when they were, and since when */
    QList <MidiDevice*> m_keptAside;
    struct LostPort
    {
        bool input;
        QString name;
    };
    QList <LostPort> m_lostPorts;
    QStringList m_inputsAtLoss;
    QStringList m_outputsAtLoss;
    QElapsedTimer m_lostSince;
};

#endif
