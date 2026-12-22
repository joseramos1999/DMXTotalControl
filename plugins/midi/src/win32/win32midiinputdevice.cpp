/*
  Q Light Controller
  win32midiinputdevice.cpp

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

#include "win32midiinputdevice.h"
#include "midiprotocol.h"
// (DMX Total Control: winmm through its table; the name of a port)
#include "win32midiapi.h"
#include "win32midienumeratorprivate.h"

namespace
{
/** DMX Total Control: a callback of winmm running on a device (close()
 *  waits for it to end before the device can be deleted) */
struct RunningCallback
{
    explicit RunningCallback(Win32MidiInputDevice *device) : m_device(device) { m_device->enterCallback(); }
    ~RunningCallback() { m_device->leaveCallback(); }
    Win32MidiInputDevice *m_device;
};
}

extern "C" {
static void CALLBACK MidiInProc(HMIDIIN hMidiIn, UINT wMsg,
                                DWORD_PTR dwInstance, DWORD_PTR dwParam1,
                                DWORD_PTR dwParam2)
{
    Q_UNUSED(dwParam2)
    Win32MidiInputDevice* self = (Win32MidiInputDevice*) dwInstance;
    Q_ASSERT(self != NULL);

    // DMX Total Control: nothing while it closes, or once it closed (winmm
    // gives its buffers back and says MIM_CLOSE for its own close; a late
    // call). winmm closing it by itself (its device went): the port is
    // lost, and comes back as a new one at the next look. MIM_ERROR is one
    // invalid message on a port that works (a stray byte, a noisy cable, a
    // Bluetooth pad): only that message is dropped, never the port
    RunningCallback running(self);
    if (self->isClosing())
        return;
    if (wMsg == MIM_CLOSE)
    {
        self->markLost();
        return;
    }
    if (wMsg == MIM_ERROR || wMsg == MIM_OPEN)
        return;

    // DMX Total Control: a SysEx message (a full frame of a MIDI timecode);
    // a broken one (MIM_LONGERROR) brings its buffer back too
    if (wMsg == MIM_LONGDATA || wMsg == MIM_LONGERROR)
    {
        self->processSysExBuffer(hMidiIn, (MIDIHDR*) dwParam1, wMsg == MIM_LONGDATA);
        return;
    }

    if (wMsg == MIM_DATA)
    {
        BYTE cmd = dwParam1 & 0xFF;
        BYTE data1 = (dwParam1 & 0xFF00) >> 8;
        BYTE data2 = (dwParam1 & 0xFF0000) >> 16;

        // DMX Total Control: a quarter frame of a MIDI timecode
        if (cmd == MIDI_TIME_CODE)
        {
            self->processQuarterFrame(data1);
            return;
        }

        if (cmd >= MIDI_BEAT_CLOCK && cmd <= MIDI_BEAT_STOP)
        {
            if (self->processMBC(cmd) == false)
                return;
        }
        if (MIDI_CMD(cmd) == MIDI_PROGRAM_CHANGE)
            data2 = 127;

        quint32 channel = 0;
        uchar value = 0;

        if (QLCMIDIProtocol::midiToInput(cmd, data1, data2,
            uchar(self->midiChannel()), &channel, &value) == true)
        {
            self->emitValueChanged(channel, value);
            // for MIDI beat clock signals,
            // generate a synthetic release event
            if (cmd >= MIDI_BEAT_CLOCK && cmd <= MIDI_BEAT_STOP)
                self->emitValueChanged(channel, 0);
        }
    }
}
}

Win32MidiInputDevice::Win32MidiInputDevice(const QVariant& uid, const QString& name, UINT id,
                                           QObject* parent)
    : MidiInputDevice(uid, name, parent)
    , m_id(id)
    , m_handle(NULL)
    , m_universe(MAX_MIDI_DMX_CHANNELS, char(0))
    , m_mbc_counter(UINT_MAX)
    , m_closing(false)
    , m_lost(false)
    , m_inCallback(0)
{
    qDebug() << Q_FUNC_INFO;
    ZeroMemory(m_sysExHeaders, sizeof(m_sysExHeaders));
}

Win32MidiInputDevice::~Win32MidiInputDevice()
{
    qDebug() << Q_FUNC_INFO;
    // DMX Total Control: never deleted open (its handle would call a freed
    // object back, and keep the port taken: MidiEnumeratorPrivate closes it
    // first, and keeps it when that fails)
    close();
}

bool Win32MidiInputDevice::open()
{
    qDebug() << Q_FUNC_INFO;

    // (DMX Total Control: also one whose close failed: it never opens again)
    if (m_handle != NULL)
        return false;

    // DMX Total Control: a MIDI timecode starts again
    resetTimecode();
    m_closing = false;
    m_lost = false;

    const Win32MidiApi &api = win32MidiApi();

    // DMX Total Control: its number may be another port's now (a port came
    // or went before it, not looked at yet): only the port of its name is
    // opened; the plugin is asked to look again (it gives it its number)
    if (MidiEnumeratorPrivate::extractInputName(m_id) != name())
    {
        qWarning() << Q_FUNC_INFO << "another port has the number of" << name() << "now:" << m_id;
        emit lost();
        return false;
    }

    MMRESULT result = api.inOpen(&m_handle, m_id, (DWORD_PTR) MidiInProc, (DWORD_PTR) this, CALLBACK_FUNCTION);
    if (result != MMSYSERR_NOERROR)
    {
        qWarning() << Q_FUNC_INFO << "Unable to open MIDI input device with id:" << m_id
                   << "name:" << name() << ":" << result;
        m_handle = NULL;
        return false;
    }
    else
    {
        // DMX Total Control: the buffers of the SysEx messages
        for (int i = 0; i < SysExBuffers; i++)
        {
            MIDIHDR* header = &m_sysExHeaders[i];
            ZeroMemory(header, sizeof(MIDIHDR));
            header->lpData = m_sysExData[i];
            header->dwBufferLength = SysExSize;
            if (api.inPrepareHeader(m_handle, header, sizeof(MIDIHDR)) == MMSYSERR_NOERROR)
                api.inAddBuffer(m_handle, header, sizeof(MIDIHDR));
        }
        api.inStart(m_handle);
        // DMX Total Control: the path of its device now (another one later
        // under the same name: the port came back, this handle is dead)
        m_interface = win32MidiInterface(true, m_id);
    }
    return true;
}

void Win32MidiInputDevice::close()
{
    qDebug() << Q_FUNC_INFO;

    if (m_handle == NULL)
        return;

    const Win32MidiApi &api = win32MidiApi();

    // DMX Total Control: closing before anything: the callbacks do nothing
    // from here (the SysEx buffers come back, not to be queued again)
    m_closing = true;

    MMRESULT result = api.inStop(m_handle);
    if (result != MMSYSERR_NOERROR)
        qWarning() << Q_FUNC_INFO << "Unable to stop MIDI input with id:" << m_id
                   << "name:" << name() << ":" << result;

    // DMX Total Control: the SysEx buffers come back and are released
    // before the device closes
    api.inReset(m_handle);
    for (int i = 0; i < SysExBuffers; i++)
    {
        if (m_sysExHeaders[i].dwFlags & MHDR_PREPARED)
            api.inUnprepareHeader(m_handle, &m_sysExHeaders[i], sizeof(MIDIHDR));
    }

    result = api.inClose(m_handle);
    if (result != MMSYSERR_NOERROR)
    {
        qWarning() << Q_FUNC_INFO << "Unable to close MIDI input with id:" << m_id
                   << "name:" << name() << ":" << result;
        // DMX Total Control: (a port whose device went may refuse it) its
        // handle may still call this object back: it keeps it, and is never
        // deleted while so (closeFailed())
        return;
    }
    m_handle = NULL;
    m_interface.clear();

    // DMX Total Control: a callback still running in the MIDI thread ends
    // before this object can go (else closeFailed(): it is kept)
    for (int i = 0; m_inCallback.load() > 0 && i < 200; i++)
        api.sleep(1);
}

bool Win32MidiInputDevice::isOpen() const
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

UINT Win32MidiInputDevice::id() const
{
    return m_id;
}

void Win32MidiInputDevice::setId(UINT id)
{
    m_id = id;
}

bool Win32MidiInputDevice::isLost() const
{
    return m_lost.load() || closeFailed();
}

bool Win32MidiInputDevice::closeFailed() const
{
    // (a callback running while it is open is no failure)
    return m_closing && (m_handle != NULL || m_inCallback.load() > 0);
}

QString Win32MidiInputDevice::openedInterface() const
{
    return m_interface;
}

bool Win32MidiInputDevice::isClosing() const
{
    return m_closing;
}

void Win32MidiInputDevice::markLost()
{
    // (once: the plugin is told, to look again)
    if (m_lost.exchange(true) == false)
        emit lost();
}

void Win32MidiInputDevice::enterCallback()
{
    m_inCallback.fetch_add(1);
}

void Win32MidiInputDevice::leaveCallback()
{
    m_inCallback.fetch_sub(1);
}

void Win32MidiInputDevice::processSysExBuffer(HMIDIIN handle, MIDIHDR* header, bool complete)
{
    // DMX Total Control: (a closing device gets its buffers back empty; a
    // broken message is not read, its buffer is queued again all the same)
    if (header == NULL)
        return;
    if (complete && header->dwBytesRecorded > 0)
        processSysEx(QByteArray(header->lpData, int(header->dwBytesRecorded)));
    if (m_closing == false)
        win32MidiApi().inAddBuffer(handle, header, sizeof(MIDIHDR));
}

bool Win32MidiInputDevice::processMBC(int type)
{
    // DMX Total Control: the first clock after a start is the first beat, and
    // the next one is 24 clocks later (they came 1 or 2 clocks early)
    if (type == MIDI_BEAT_START || type == MIDI_BEAT_STOP)
    {
        m_mbc_counter = MIDI_BEAT_CLOCK_PPQ - 1;
        return true;
    }
    else if (type == MIDI_BEAT_CONTINUE)
    {
        return true;
    }
    else if (type == MIDI_BEAT_CLOCK)
    {
        if (m_mbc_counter == UINT_MAX)
        {
            m_mbc_counter = 0;
            return true;
        }
        m_mbc_counter++;
        if (m_mbc_counter == MIDI_BEAT_CLOCK_PPQ)
        {
            m_mbc_counter = 0;
            return true;
        }
    }
    return false;
}
