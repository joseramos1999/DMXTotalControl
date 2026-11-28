/*
  Q Light Controller
  win32midioutputdevice.cpp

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

#include <QDebug>

#include "win32midioutputdevice.h"
#include "midiprotocol.h"
// (DMX Total Control: winmm through its table; the name of a port)
#include "win32midiapi.h"
#include "win32midienumeratorprivate.h"

Win32MidiOutputDevice::Win32MidiOutputDevice(const QVariant& uid, const QString& name, UINT id,
                                             QObject* parent)
    : MidiOutputDevice(uid, name, parent)
    , m_id(id)
    , m_handle(NULL)
    , m_universe(MAX_MIDI_DMX_CHANNELS, char(0))
    , m_lost(false)
    , m_closing(false)
{
    qDebug() << Q_FUNC_INFO;
}

Win32MidiOutputDevice::~Win32MidiOutputDevice()
{
    qDebug() << Q_FUNC_INFO;
    // DMX Total Control: never deleted open (MidiEnumeratorPrivate closes it
    // first, and keeps it when that fails)
    close();
    qDeleteAll(m_held);
}

bool Win32MidiOutputDevice::open()
{
    qDebug() << Q_FUNC_INFO;

    // (DMX Total Control: also one whose close failed: it never opens again)
    if (m_handle != NULL)
        return false;

    m_closing = false;
    m_lost = false;

    // DMX Total Control: its number may be another port's now (a port came
    // or went before it, not looked at yet): only the port of its name is
    // opened (never the LEDs of a controller to another device); the plugin
    // is asked to look again (it gives it its number)
    if (MidiEnumeratorPrivate::extractOutputName(m_id) != name())
    {
        qWarning() << Q_FUNC_INFO << "another port has the number of" << name() << "now:" << m_id;
        emit lost();
        return false;
    }

    MMRESULT result = win32MidiApi().outOpen(&m_handle, m_id, 0, 0, 0);
    if (result != MMSYSERR_NOERROR)
    {
        qWarning() << Q_FUNC_INFO << "Unable to open MIDI output device with id:" << m_id
                   << "name:" << name() << ":" << result;
        m_handle = NULL;
        return false;
    }
    // DMX Total Control: the path of its device now (another one later
    // under the same name: the port came back, this handle is dead)
    m_interface = win32MidiInterface(false, m_id);
    return true;
}

void Win32MidiOutputDevice::close()
{
    qDebug() << Q_FUNC_INFO;

    if (m_handle == NULL)
        return;

    const Win32MidiApi &api = win32MidiApi();
    m_closing = true;

    // DMX Total Control: a SysEx message winmm didn't give back: it is asked
    // for it (a reset), else the port can't close
    if (m_held.isEmpty() == false)
    {
        api.outReset(m_handle);
        for (int i = m_held.size() - 1; i >= 0; i--)
        {
            if (api.outUnprepareHeader(m_handle, &m_held.at(i)->header, sizeof(MIDIHDR)) == MMSYSERR_NOERROR)
                delete m_held.takeAt(i);
        }
    }

    MMRESULT result = api.outClose(m_handle);
    if (result != MMSYSERR_NOERROR)
    {
        qWarning() << Q_FUNC_INFO << "Unable to close MIDI output with id:" << m_id
                   << "name:" << name() << ":" << result;
        // DMX Total Control: (a port whose device went may refuse it) winmm
        // may still read its messages: it keeps them, and is never deleted
        // while so (closeFailed())
        return;
    }
    m_handle = NULL;
    m_interface.clear();
    // (closed: winmm has given everything back)
    qDeleteAll(m_held);
    m_held.clear();
}

bool Win32MidiOutputDevice::isOpen() const
{
    // (DMX Total Control: one whose close failed is not open)
    if (m_handle != NULL && m_closing == false)
        return true;
    else
        return false;
}

/****************************************************************************
 * DMX Total Control: ports that come and go while the program runs
 ****************************************************************************/

UINT Win32MidiOutputDevice::id() const
{
    return m_id;
}

void Win32MidiOutputDevice::setId(UINT id)
{
    m_id = id;
}

bool Win32MidiOutputDevice::isLost() const
{
    return m_lost.load() || closeFailed();
}

bool Win32MidiOutputDevice::closeFailed() const
{
    return m_handle != NULL && m_closing;
}

QString Win32MidiOutputDevice::openedInterface() const
{
    return m_interface;
}

int Win32MidiOutputDevice::heldMessages() const
{
    return m_held.size();
}

void Win32MidiOutputDevice::markLost()
{
    // (once: the plugin is told, to look again)
    if (m_lost.exchange(true) == false)
        emit lost();
}

void Win32MidiOutputDevice::writeChannel(ushort channel, uchar value)
{
    // m_universe contains scaled values (0-127), so we have to compare scaled value as well
    // however, since writeUniverse scales the value again, we have to store unscaled value.
    char scaled = DMX2MIDI(value);
    if (channel < ushort(m_universe.size()) && m_universe[channel] != scaled)
    {
        QByteArray tmp(m_universe);

        for (uchar ch = 0; ch < MAX_MIDI_DMX_CHANNELS && ch < tmp.size(); ++ch)
        {
           char midi = tmp[ch];
           tmp[ch] = (char)MIDI2DMX(midi);
        }

        tmp[channel] = value;
        writeUniverse(tmp);
    }
}

void Win32MidiOutputDevice::writeUniverse(const QByteArray& universe)
{
    // (DMX Total Control: nothing more to a port lost)
    if (isOpen() == false || m_lost)
        return;

    for (BYTE channel = 0; channel < MAX_MIDI_DMX_CHANNELS &&
                           channel < universe.size(); channel++)
    {
        /* Scale 0-255 to 0-127 */
        char scaled = DMX2MIDI(uchar(universe[channel]));

        /* Since MIDI is so slow, we only send values that are
           actually changed. */
        if (m_universe[channel] == scaled)
            continue;

        /* Store the changed MIDI value */
        m_universe[channel] = scaled;

        if (mode() == Note)
        {
            if (scaled == 0)
            {
                /* Zero is sent as a note off command */
                sendData(MIDI_NOTE_OFF | (BYTE) midiChannel(), channel, scaled);
            }
            else
            {
                /* 1-127 are sent as note on commands */
                sendData(MIDI_NOTE_ON | (BYTE) midiChannel(), channel, scaled);
            }
        }
        else if (mode() == ProgramChange)
        {
            /* Program change */
            sendData(MIDI_PROGRAM_CHANGE | (BYTE) midiChannel(), channel, (BYTE)scaled);
        }
        else
        {
            //qDebug() << "[writeUniverse] MIDI: " << midiChannel() << ", channel: " << channel << ", value: " << scaled;
            /* Control change */
            sendData(MIDI_CONTROL_CHANGE | (BYTE) midiChannel(), channel, (BYTE)scaled);
        }
    }
}

void Win32MidiOutputDevice::writeFeedback(uchar cmd, uchar data1, uchar data2)
{
    // (DMX Total Control: nothing more to a port lost)
    if (isOpen() == false || m_lost)
        return;

    sendData(cmd, data1, data2);
}

void Win32MidiOutputDevice::sendData(BYTE command, BYTE channel, BYTE value)
{
    union
    {
        DWORD dwData;
        BYTE bData[4];
    } msg;

    msg.bData[0] = command;
    msg.bData[1] = channel;
    msg.bData[2] = value;
    msg.bData[3] = 0;

    /* Push the message out */
    // (DMX Total Control: refused on a dead handle: the port is lost, see
    // isLost(); busy a moment: only this message is not sent)
    if (win32MidiDeadHandle(win32MidiApi().outShortMsg(m_handle, msg.dwData)))
        markLost();
}

void Win32MidiOutputDevice::writeSysEx(QByteArray message)
{
    if (message.isEmpty())
        return;

    // (DMX Total Control: nothing more to a port lost)
    if (isOpen() == false || m_lost)
        return;

    const Win32MidiApi &api = win32MidiApi();

    // DMX Total Control: the header and the bytes live on their own, not on
    // this stack: winmm may keep them (below)
    HeldSysEx *held = new HeldSysEx;
    held->data = message;
    ZeroMemory(&held->header, sizeof(MIDIHDR));

    /* Store pointer in MIDIHDR */
    held->header.lpData = (LPSTR)held->data.data();

    /* Store its size in the MIDIHDR */
    held->header.dwBufferLength = held->data.length();

    /* Flags must be set to 0 */
    held->header.dwFlags = 0;

    UINT err;
    /* Prepare the buffer and MIDIHDR */
    err = api.outPrepareHeader(m_handle, &held->header, sizeof(MIDIHDR));
    if (err)
    {
        delete held;
        return;
    }

    /* Output the SysEx message */
    err = api.outLongMsg(m_handle, &held->header, sizeof(MIDIHDR));
    if (err)
    {
        qDebug() << "Error while sending SysEx message";
        // (DMX Total Control: refused on a dead handle: the port is lost)
        if (win32MidiDeadHandle(err))
            markLost();
    }

    /* Unprepare the buffer and MIDIHDR */
    // DMX Total Control: winmm gives it back once sent: waited for 200 ms
    // at most (a device that went can keep it forever: this is the thread
    // of the interface), then a reset and once more. Still not given back,
    // its bytes stay alive until the port closes (winmm may read them yet)
    MMRESULT unprepared = api.outUnprepareHeader(m_handle, &held->header, sizeof(MIDIHDR));
    for (int i = 0; unprepared == MIDIERR_STILLPLAYING && i < 200; i++)
    {
        api.sleep(1);
        unprepared = api.outUnprepareHeader(m_handle, &held->header, sizeof(MIDIHDR));
    }
    if (unprepared == MIDIERR_STILLPLAYING)
    {
        api.outReset(m_handle);
        unprepared = api.outUnprepareHeader(m_handle, &held->header, sizeof(MIDIHDR));
    }
    if (unprepared == MMSYSERR_NOERROR)
        delete held;
    else
        m_held.append(held);
}
