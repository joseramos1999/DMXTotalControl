/*
  Q Light Controller
  midienumerator.h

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

#ifndef MIDIENUMERATOR_H
#define MIDIENUMERATOR_H

#include <QObject>
#include <QList>

class MidiEnumeratorPrivate;
class MidiOutputDevice;
class MidiInputDevice;

class MidiEnumerator final : public QObject
{
    Q_OBJECT

public:
    MidiEnumerator(QObject* parent = 0);
    ~MidiEnumerator();

    void rescan();

    /** DMX Total Control: compares the ports there now with the devices,
     *  and makes the lists again keeping the devices still there as they
     *  are (open or not) when something changed, or $force. Emits nothing.
     *  Windows only (MidiPlugin::rescanIfChanged calls it there): whether
     *  the lists changed */
    bool rescanIfChanged(bool force);
    /** DMX Total Control: Windows says the device of the device-interface
     *  path $path went: the ports open on it are lost now (they count as
     *  gone at the next rescanIfChanged()). Windows only (MidiPlugin calls
     *  it there): how many */
    int markInterfaceLost(const QString &path);

    QList <MidiOutputDevice*> outputDevices() const;
    QList <MidiInputDevice*> inputDevices() const;

    MidiOutputDevice* outputDevice(const QVariant& uid) const;
    MidiInputDevice* inputDevice(const QVariant& uid) const;

signals:
    void configurationChanged();
    /** DMX Total Control: a device lost its port while open (Windows) */
    void deviceLost();

private:
    MidiEnumeratorPrivate* d_ptr;
};

#endif
