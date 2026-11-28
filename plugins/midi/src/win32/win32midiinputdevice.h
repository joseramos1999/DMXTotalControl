/*
  Q Light Controller
  win32midiinputdevice.h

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

#ifndef WIN32MIDIINPUTDEVICE_H
#define WIN32MIDIINPUTDEVICE_H

#include <Windows.h>
#include <QObject>
#include <atomic>

#include "midiinputdevice.h"

class Win32MidiInputDevice final : public MidiInputDevice
{
    Q_OBJECT

public:
    Win32MidiInputDevice(const QVariant& uid, const QString& name, UINT id, QObject* parent = 0);
    ~Win32MidiInputDevice();

    bool open();
    void close();
    bool isOpen() const;

    bool processMBC(int type);

    /** DMX Total Control: a SysEx buffer came back (in the MIDI thread):
     *  its message is read when $complete (not a broken one), and it goes
     *  back for the next one, unless the device closes */
    void processSysExBuffer(HMIDIIN handle, MIDIHDR* header, bool complete);

    /*********************************************************************
     * DMX Total Control: ports that come and go while the program runs
     *********************************************************************/
public:
    /** Its winmm ID: the ports are numbered anew when one comes or goes,
     *  an open handle stays good (the ID is used by the next open()) */
    UINT id() const;
    void setId(UINT id);

    /** Its port was lost while open (winmm closed it: MIM_CLOSE; Windows
     *  said its device went: markLost()), or it couldn't be closed: the port
     *  counts as gone at the next look, and comes back as a new one. One
     *  invalid message (MIM_ERROR) is not a loss */
    bool isLost() const;
    /** Its last close() failed, or a callback of winmm was still running
     *  when it ended: winmm may still call it (never deleted while so; not
     *  open, and it doesn't open again) */
    bool closeFailed() const;
    /** The device-interface path of its port when it opened (empty: closed,
     *  or not told) */
    QString openedInterface() const;

    /** (the MIDI thread, MidiInProc; markLost() also the plugin, when
     *  Windows says the device of its port went) */
    bool isClosing() const;
    void markLost();
    void enterCallback();
    void leaveCallback();

signals:
    /** Its port was lost while open (in the thread that saw it), or an
     *  open found another port at its number: the plugin looks again */
    void lost();

private:
    UINT m_id;
    HMIDIIN m_handle;
    QByteArray m_universe;
    uint m_mbc_counter;

    /** DMX Total Control: the buffers the SysEx messages come in (a full
     *  frame of a MIDI timecode, sent on a locate) */
    enum { SysExBuffers = 4, SysExSize = 256 };
    MIDIHDR m_sysExHeaders[SysExBuffers];
    char m_sysExData[SysExBuffers][SysExSize];
    std::atomic<bool> m_closing;

    /** DMX Total Control: lost (isLost()), the callbacks running now (the
     *  MIDI thread), the path it opened on */
    std::atomic<bool> m_lost;
    std::atomic<int> m_inCallback;
    QString m_interface;
};

#endif
