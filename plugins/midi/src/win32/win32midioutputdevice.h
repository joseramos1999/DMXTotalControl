/*
  Q Light Controller
  win32midioutputdevice.h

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

#ifndef WIN32MIDIOUTPUTDEVICE_H
#define WIN32MIDIOUTPUTDEVICE_H

#include <Windows.h>
#include <QObject>
#include <QList>
#include <atomic>

#include "midioutputdevice.h"

class Win32MidiOutputDevice final : public MidiOutputDevice
{
    Q_OBJECT

public:
    Win32MidiOutputDevice(const QVariant& uid, const QString& name, UINT id, QObject* parent = 0);
    ~Win32MidiOutputDevice();

    bool open();
    void close();
    bool isOpen() const;

    void writeChannel(ushort channel, uchar value);
    void writeUniverse(const QByteArray& universe);
    void writeFeedback(uchar cmd, uchar data1, uchar data2);
    void writeSysEx(QByteArray message);

    /*********************************************************************
     * DMX Total Control: ports that come and go while the program runs
     *********************************************************************/
public:
    /** Its winmm ID (as Win32MidiInputDevice) */
    UINT id() const;
    void setId(UINT id);

    /** Its port was lost while open (a message winmm refused on a dead
     *  handle; Windows said its device went: markLost()), or it couldn't be
     *  closed: the port counts as gone at the next look */
    bool isLost() const;
    /** Its last close() failed: winmm may still hold its messages (never
     *  deleted while so; not open, and it doesn't open again) */
    bool closeFailed() const;
    /** The device-interface path of its port when it opened */
    QString openedInterface() const;
    /** The SysEx messages winmm didn't give back (kept until it closes) */
    int heldMessages() const;
    /** Its port is lost (once; lost() is told) */
    void markLost();

signals:
    /** Its port was lost while open (in the thread that saw it), or an
     *  open found another port at its number: the plugin looks again */
    void lost();

private:
    void sendData(BYTE command, BYTE channel, BYTE value);

private:
    UINT m_id;
    HMIDIOUT m_handle;
    QByteArray m_universe;

    /** DMX Total Control: lost, a close that failed, the path it opened on;
     *  a SysEx message winmm still has (its header and bytes, alive until
     *  winmm gives them back or the port closes) */
    std::atomic<bool> m_lost;
    bool m_closing;
    QString m_interface;
    struct HeldSysEx
    {
        MIDIHDR header;
        QByteArray data;
    };
    QList<HeldSysEx*> m_held;
};

#endif
