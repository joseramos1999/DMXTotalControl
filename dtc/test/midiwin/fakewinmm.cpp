/*
  DMX Total Control
  fakewinmm.cpp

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

#include <QRecursiveMutex>
#include <QMutexLocker>
#include <QMutex>
#include <QScopeGuard>
#include <QThread>
#include <QHash>
#include <cstring>
#include <map>
#include <thread>
#include <vector>

#include "fakewinmm.h"

namespace
{

typedef void (CALLBACK *InProc)(HMIDIIN, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR);

/** A handle the plugin opened */
struct Handle
{
    bool input = true;
    UINT id = 0;
    QString name;
    QString path;
    DWORD_PTR callback = 0;
    DWORD_PTR instance = 0;
    /** not closed yet */
    bool open = true;
    /** its device went: every call fails */
    bool dead = false;
    /** an input's buffers given (midiInAddBuffer), not back yet */
    QList<MIDIHDR*> queued;
    /** an output's SysEx messages not given back yet */
    QList<MIDIHDR*> playing;
};

struct State
{
    QList<FakeWinmm::Port> inputs;
    QList<FakeWinmm::Port> outputs;
    QMap<QString, QStringList> instanceIds;
    std::map<quintptr, Handle> handles;
    quintptr next = 0x10000;
    QStringList log;
    int failCloseIn = 0;
    int failCloseOut = 0;
    bool deadCloseFails = false;
    QStringList busy;
    bool noInterface = false;
    FakeWinmm::SysExMode sysex = FakeWinmm::SysExDone;
    bool closeWaits = true;
    bool realSleep = false;
    int sleeps = 0;
    int outUnprepares = 0;
    int outResets = 0;
    int interfaceQueries = 0;
    int notReady = 0;
    /** a change of the lists in the middle of a look (changeBefore()) */
    bool changeArmed = false;
    FakeWinmm::Call changeCall = FakeWinmm::InDevCaps;
    int changeLeft = 0;
    bool changeInput = true;
    QList<FakeWinmm::Port> changePorts;
};

/** The state; a callback running (a close waits for it, closeWaits) */
QRecursiveMutex g_lock;
QMutex g_dispatch;
State g_state;
std::vector<std::thread> g_threads;

Handle *findHandle(quintptr value)
{
    auto it = g_state.handles.find(value);
    return it == g_state.handles.end() ? nullptr : &it->second;
}

QString text(const Handle &handle)
{
    return QString("%1 %2").arg(handle.id).arg(handle.name);
}

/** The port at $path held by an open handle (one open per port, as the USB
 *  MIDI drivers) */
bool held(bool input, const QString &path)
{
    for (const auto &entry : g_state.handles)
    {
        const Handle &h = entry.second;
        if (h.input == input && h.open && h.dead == false && h.path == path)
            return true;
    }
    return false;
}

/** $wMsg to the callback of the input handle $value, if it is open, in this
 *  thread (a close waits for it when closeWaits) */
void dispatch(quintptr value, UINT wMsg, DWORD_PTR param1)
{
    bool waits;
    {
        QMutexLocker locker(&g_lock);
        waits = g_state.closeWaits;
    }
    if (waits)
        g_dispatch.lock();
    InProc proc = nullptr;
    DWORD_PTR instance = 0;
    {
        QMutexLocker locker(&g_lock);
        Handle *h = findHandle(value);
        if (h != nullptr && h->open && h->input)
        {
            proc = (InProc) h->callback;
            instance = h->instance;
        }
    }
    if (proc != nullptr)
        proc((HMIDIIN) value, wMsg, instance, param1, 0);
    if (waits)
        g_dispatch.unlock();
}

/** The first open input handle, not dead, on the port $name (0: none) */
quintptr inputHandle(const QString &name)
{
    for (const auto &entry : g_state.handles)
    {
        const Handle &h = entry.second;
        if (h.input && h.open && h.dead == false && h.name == name)
            return entry.first;
    }
    return 0;
}

QList<FakeWinmm::Port> withPaths(const QStringList &names)
{
    QList<FakeWinmm::Port> ports;
    QHash<QString, int> seen;
    for (const QString &name : names)
    {
        const int k = seen.value(name, 0);
        seen[name] = k + 1;
        ports.append({ name, QString("usb#%1#%2").arg(name).arg(k) });
    }
    return ports;
}

void setPorts(bool input, const QList<FakeWinmm::Port> &ports)
{
    QMutexLocker locker(&g_lock);
    // (a port gone: its device went, its open handles are dead)
    for (auto &entry : g_state.handles)
    {
        Handle &h = entry.second;
        if (h.input != input || h.open == false || h.dead)
            continue;
        bool listed = false;
        for (const FakeWinmm::Port &port : ports)
            listed = listed || port.path == h.path;
        if (listed == false)
            h.dead = true;
    }
    if (input)
        g_state.inputs = ports;
    else
        g_state.outputs = ports;
}

/** A call $call is being answered: the change of the lists armed for it
 *  happens now, when it is its turn (g_lock held) */
void beforeCall(FakeWinmm::Call call)
{
    if (g_state.changeArmed == false || g_state.changeCall != call || --g_state.changeLeft > 0)
        return;
    g_state.changeArmed = false;
    setPorts(g_state.changeInput, g_state.changePorts);
}

MMRESULT interfaceMessage(bool input, UINT id, UINT message, DWORD_PTR param1, DWORD_PTR param2)
{
    QMutexLocker locker(&g_lock);
    if (message != DRV_QUERYDEVICEINTERFACESIZE && message != DRV_QUERYDEVICEINTERFACE)
        return MMSYSERR_NOTSUPPORTED;
    if (message == DRV_QUERYDEVICEINTERFACESIZE)
    {
        g_state.interfaceQueries++;
        beforeCall(input ? FakeWinmm::InInterface : FakeWinmm::OutInterface);
    }
    if (g_state.noInterface)
        return MMSYSERR_NOTSUPPORTED;
    const QList<FakeWinmm::Port> &ports = input ? g_state.inputs : g_state.outputs;
    if (id >= UINT(ports.size()))
        return MMSYSERR_BADDEVICEID;
    const QString path = ports.at(int(id)).path;
    const ULONG needed = ULONG((path.size() + 1) * sizeof(WCHAR));
    if (message == DRV_QUERYDEVICEINTERFACESIZE)
    {
        *reinterpret_cast<ULONG*>(param1) = needed;
        return MMSYSERR_NOERROR;
    }
    if (ULONG(param2) < needed)
        return MMSYSERR_INVALPARAM;
    WCHAR *out = reinterpret_cast<WCHAR*>(param1);
    path.toWCharArray(out);
    out[path.size()] = 0;
    return MMSYSERR_NOERROR;
}

/*****************************************************************************
 * The table
 *****************************************************************************/

UINT WINAPI fakeInGetNumDevs()
{
    QMutexLocker locker(&g_lock);
    return UINT(g_state.inputs.size());
}

MMRESULT WINAPI fakeInGetDevCaps(UINT_PTR id, LPMIDIINCAPS caps, UINT size)
{
    QMutexLocker locker(&g_lock);
    beforeCall(FakeWinmm::InDevCaps);
    if (id >= UINT_PTR(g_state.inputs.size()))
        return MMSYSERR_BADDEVICEID;
    if (caps == nullptr || size < sizeof(MIDIINCAPS))
        return MMSYSERR_INVALPARAM;
    ZeroMemory(caps, size);
    g_state.inputs.at(int(id)).name.left(MAXPNAMELEN - 1).toWCharArray(caps->szPname);
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeInOpen(LPHMIDIIN handle, UINT id, DWORD_PTR callback, DWORD_PTR instance, DWORD flags)
{
    Q_UNUSED(flags)
    quintptr value;
    {
        QMutexLocker locker(&g_lock);
        if (id >= UINT(g_state.inputs.size()))
            return MMSYSERR_BADDEVICEID;
        const FakeWinmm::Port port = g_state.inputs.at(int(id));
        if (g_state.busy.contains(port.name) || held(true, port.path))
            return MMSYSERR_ALLOCATED;
        Handle h;
        h.input = true;
        h.id = id;
        h.name = port.name;
        h.path = port.path;
        h.callback = callback;
        h.instance = instance;
        value = g_state.next++;
        g_state.handles[value] = h;
        *handle = (HMIDIIN) value;
        g_state.log << "openin " + text(h);
    }
    // (winmm says MIM_OPEN before it returns)
    if (callback != 0)
        ((InProc) callback)((HMIDIIN) value, MIM_OPEN, instance, 0, 0);
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeInClose(HMIDIIN handle)
{
    bool waits;
    {
        QMutexLocker locker(&g_lock);
        waits = g_state.closeWaits;
    }
    if (waits)
        g_dispatch.lock();
    const auto unlock = qScopeGuard([waits]() {
        if (waits)
            g_dispatch.unlock();
    });

    InProc proc = nullptr;
    DWORD_PTR instance = 0;
    {
        QMutexLocker locker(&g_lock);
        Handle *h = findHandle(quintptr(handle));
        if (h == nullptr || h->input == false || h->open == false)
            return MMSYSERR_INVALHANDLE;
        if (h->dead && g_state.deadCloseFails)
        {
            g_state.log << "closein failed " + text(*h);
            return MMSYSERR_NODRIVER;
        }
        if (g_state.failCloseIn > 0)
        {
            g_state.failCloseIn--;
            g_state.log << "closein failed " + text(*h);
            return MMSYSERR_ERROR;
        }
        if (h->queued.isEmpty() == false)
            return MIDIERR_STILLPLAYING;
        h->open = false;
        g_state.log << "closein " + text(*h);
        proc = (InProc) h->callback;
        instance = h->instance;
    }
    // (winmm says MIM_CLOSE before it returns)
    if (proc != nullptr)
        proc(handle, MIM_CLOSE, instance, 0, 0);
    return MMSYSERR_NOERROR;
}

MMRESULT inState(HMIDIIN handle)
{
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->open == false)
        return MMSYSERR_INVALHANDLE;
    return h->dead ? MMSYSERR_NODRIVER : MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeInStart(HMIDIIN handle)
{
    return inState(handle);
}

MMRESULT WINAPI fakeInStop(HMIDIIN handle)
{
    return inState(handle);
}

MMRESULT WINAPI fakeInReset(HMIDIIN handle)
{
    QList<MIDIHDR*> back;
    InProc proc = nullptr;
    DWORD_PTR instance = 0;
    bool dead = false;
    {
        QMutexLocker locker(&g_lock);
        Handle *h = findHandle(quintptr(handle));
        if (h == nullptr || h->open == false)
            return MMSYSERR_INVALHANDLE;
        back = h->queued;
        h->queued.clear();
        for (MIDIHDR *header : std::as_const(back))
        {
            header->dwFlags &= ~MHDR_INQUEUE;
            header->dwFlags |= MHDR_DONE;
            header->dwBytesRecorded = 0;
        }
        proc = (InProc) h->callback;
        instance = h->instance;
        dead = h->dead;
    }
    // (the buffers come back to the callback, empty)
    for (MIDIHDR *header : std::as_const(back))
    {
        if (proc != nullptr)
            proc(handle, MIM_LONGDATA, instance, (DWORD_PTR) header, 0);
    }
    return dead ? MMSYSERR_NODRIVER : MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeInPrepareHeader(HMIDIIN handle, LPMIDIHDR header, UINT size)
{
    Q_UNUSED(size)
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->open == false)
        return MMSYSERR_INVALHANDLE;
    header->dwFlags |= MHDR_PREPARED;
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeInUnprepareHeader(HMIDIIN handle, LPMIDIHDR header, UINT size)
{
    Q_UNUSED(size)
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->open == false)
        return MMSYSERR_INVALHANDLE;
    if (h->queued.contains(header))
        return MIDIERR_STILLPLAYING;
    header->dwFlags &= ~MHDR_PREPARED;
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeInAddBuffer(HMIDIIN handle, LPMIDIHDR header, UINT size)
{
    Q_UNUSED(size)
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->open == false)
        return MMSYSERR_INVALHANDLE;
    if (h->dead)
        return MMSYSERR_NODRIVER;
    if ((header->dwFlags & MHDR_PREPARED) == 0)
        return MIDIERR_UNPREPARED;
    header->dwFlags |= MHDR_INQUEUE;
    header->dwFlags &= ~MHDR_DONE;
    h->queued.append(header);
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeInMessage(HMIDIIN handle, UINT message, DWORD_PTR param1, DWORD_PTR param2)
{
    // (the device-interface path: the handle is the winmm ID)
    return interfaceMessage(true, UINT(UINT_PTR(handle)), message, param1, param2);
}

UINT WINAPI fakeOutGetNumDevs()
{
    QMutexLocker locker(&g_lock);
    return UINT(g_state.outputs.size());
}

MMRESULT WINAPI fakeOutGetDevCaps(UINT_PTR id, LPMIDIOUTCAPS caps, UINT size)
{
    QMutexLocker locker(&g_lock);
    beforeCall(FakeWinmm::OutDevCaps);
    if (id >= UINT_PTR(g_state.outputs.size()))
        return MMSYSERR_BADDEVICEID;
    if (caps == nullptr || size < sizeof(MIDIOUTCAPS))
        return MMSYSERR_INVALPARAM;
    ZeroMemory(caps, size);
    g_state.outputs.at(int(id)).name.left(MAXPNAMELEN - 1).toWCharArray(caps->szPname);
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutOpen(LPHMIDIOUT handle, UINT id, DWORD_PTR callback, DWORD_PTR instance, DWORD flags)
{
    Q_UNUSED(flags)
    QMutexLocker locker(&g_lock);
    if (id >= UINT(g_state.outputs.size()))
        return MMSYSERR_BADDEVICEID;
    const FakeWinmm::Port port = g_state.outputs.at(int(id));
    if (g_state.busy.contains(port.name) || held(false, port.path))
        return MMSYSERR_ALLOCATED;
    Handle h;
    h.input = false;
    h.id = id;
    h.name = port.name;
    h.path = port.path;
    h.callback = callback;
    h.instance = instance;
    const quintptr value = g_state.next++;
    g_state.handles[value] = h;
    *handle = (HMIDIOUT) value;
    g_state.log << "openout " + text(h);
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutClose(HMIDIOUT handle)
{
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->input || h->open == false)
        return MMSYSERR_INVALHANDLE;
    if (h->dead && g_state.deadCloseFails)
    {
        g_state.log << "closeout failed " + text(*h);
        return MMSYSERR_NODRIVER;
    }
    if (g_state.failCloseOut > 0)
    {
        g_state.failCloseOut--;
        g_state.log << "closeout failed " + text(*h);
        return MMSYSERR_ERROR;
    }
    if (h->playing.isEmpty() == false)
    {
        g_state.log << "closeout playing " + text(*h);
        return MIDIERR_STILLPLAYING;
    }
    h->open = false;
    g_state.log << "closeout " + text(*h);
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutReset(HMIDIOUT handle)
{
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->open == false)
        return MMSYSERR_INVALHANDLE;
    g_state.outResets++;
    g_state.log << "resetout " + text(*h);
    // (forever: a driver that never gives it back)
    if (g_state.sysex != FakeWinmm::SysExForever)
    {
        for (MIDIHDR *header : std::as_const(h->playing))
        {
            header->dwFlags &= ~MHDR_INQUEUE;
            header->dwFlags |= MHDR_DONE;
        }
        h->playing.clear();
    }
    return h->dead ? MMSYSERR_NODRIVER : MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutShortMsg(HMIDIOUT handle, DWORD message)
{
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->input || h->open == false)
        return MMSYSERR_INVALHANDLE;
    if (h->dead)
    {
        g_state.log << "refused " + text(*h);
        return MMSYSERR_NODRIVER;
    }
    if (g_state.notReady > 0)
    {
        g_state.notReady--;
        g_state.log << "notready " + text(*h);
        return MIDIERR_NOTREADY;
    }
    g_state.log << QString("short %1 %2%3%4").arg(text(*h))
                       .arg(message & 0xFF, 2, 16, QChar('0'))
                       .arg((message >> 8) & 0xFF, 2, 16, QChar('0'))
                       .arg((message >> 16) & 0xFF, 2, 16, QChar('0'));
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutLongMsg(HMIDIOUT handle, LPMIDIHDR header, UINT size)
{
    Q_UNUSED(size)
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->input || h->open == false)
        return MMSYSERR_INVALHANDLE;
    if (h->dead)
    {
        g_state.log << "refused " + text(*h);
        return MMSYSERR_NODRIVER;
    }
    if ((header->dwFlags & MHDR_PREPARED) == 0)
        return MIDIERR_UNPREPARED;
    if (g_state.notReady > 0)
    {
        g_state.notReady--;
        g_state.log << "notready " + text(*h);
        return MIDIERR_NOTREADY;
    }
    g_state.log << QString("sysex %1 %2").arg(text(*h))
                       .arg(QString::fromLatin1(QByteArray(header->lpData, int(header->dwBufferLength)).toHex().toUpper()));
    if (g_state.sysex == FakeWinmm::SysExDone)
    {
        header->dwFlags |= MHDR_DONE;
    }
    else
    {
        header->dwFlags |= MHDR_INQUEUE;
        h->playing.append(header);
    }
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutPrepareHeader(HMIDIOUT handle, LPMIDIHDR header, UINT size)
{
    Q_UNUSED(size)
    QMutexLocker locker(&g_lock);
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->open == false)
        return MMSYSERR_INVALHANDLE;
    header->dwFlags |= MHDR_PREPARED;
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutUnprepareHeader(HMIDIOUT handle, LPMIDIHDR header, UINT size)
{
    Q_UNUSED(size)
    QMutexLocker locker(&g_lock);
    g_state.outUnprepares++;
    Handle *h = findHandle(quintptr(handle));
    if (h == nullptr || h->open == false)
        return MMSYSERR_INVALHANDLE;
    if (h->playing.contains(header))
        return MIDIERR_STILLPLAYING;
    header->dwFlags &= ~MHDR_PREPARED;
    return MMSYSERR_NOERROR;
}

MMRESULT WINAPI fakeOutMessage(HMIDIOUT handle, UINT message, DWORD_PTR param1, DWORD_PTR param2)
{
    return interfaceMessage(false, UINT(UINT_PTR(handle)), message, param1, param2);
}

QMap<QString, QStringList> fakeDeviceInstanceIds()
{
    QMutexLocker locker(&g_lock);
    return g_state.instanceIds;
}

void fakeSleep(DWORD ms)
{
    bool real;
    {
        QMutexLocker locker(&g_lock);
        g_state.sleeps++;
        real = g_state.realSleep;
    }
    if (real)
        QThread::msleep(ms);
}

} // namespace

/*****************************************************************************
 * What the plugin calls: this fake, never winmm
 *****************************************************************************/

const Win32MidiApi &win32MidiApi()
{
    return FakeWinmm::api();
}

const Win32MidiApi &FakeWinmm::api()
{
    static const Win32MidiApi table = {
        fakeInGetNumDevs, fakeInGetDevCaps, fakeInOpen, fakeInClose, fakeInStart, fakeInStop,
        fakeInReset, fakeInPrepareHeader, fakeInUnprepareHeader, fakeInAddBuffer, fakeInMessage,
        fakeOutGetNumDevs, fakeOutGetDevCaps, fakeOutOpen, fakeOutClose, fakeOutReset,
        fakeOutShortMsg, fakeOutLongMsg, fakeOutPrepareHeader, fakeOutUnprepareHeader, fakeOutMessage,
        fakeDeviceInstanceIds, fakeSleep
    };
    return table;
}

/*****************************************************************************
 * The test drives it
 *****************************************************************************/

void FakeWinmm::reset()
{
    joinThreads();
    QMutexLocker locker(&g_lock);
    g_state = State();
}

void FakeWinmm::setInputs(const QList<Port> &ports)
{
    setPorts(true, ports);
}

void FakeWinmm::setOutputs(const QList<Port> &ports)
{
    setPorts(false, ports);
}

void FakeWinmm::setInputNames(const QStringList &names)
{
    setPorts(true, withPaths(names));
}

void FakeWinmm::setOutputNames(const QStringList &names)
{
    setPorts(false, withPaths(names));
}

QList<FakeWinmm::Port> FakeWinmm::inputs()
{
    QMutexLocker locker(&g_lock);
    return g_state.inputs;
}

QList<FakeWinmm::Port> FakeWinmm::outputs()
{
    QMutexLocker locker(&g_lock);
    return g_state.outputs;
}

void FakeWinmm::setInstanceIds(const QMap<QString, QStringList> &ids)
{
    QMutexLocker locker(&g_lock);
    g_state.instanceIds = ids;
}

void FakeWinmm::killHandles(const QString &path, bool tellInput)
{
    QList<quintptr> told;
    {
        QMutexLocker locker(&g_lock);
        for (auto &entry : g_state.handles)
        {
            Handle &h = entry.second;
            if (h.open && h.dead == false && h.path == path)
            {
                h.dead = true;
                if (h.input)
                    told << entry.first;
            }
        }
    }
    if (tellInput == false)
        return;
    // (as winmm: from its own thread)
    for (quintptr value : std::as_const(told))
    {
        std::thread thread([value]() { dispatch(value, MIM_CLOSE, 0); });
        thread.join();
    }
}

void FakeWinmm::setCloseFails(bool input, int count)
{
    QMutexLocker locker(&g_lock);
    if (input)
        g_state.failCloseIn = count;
    else
        g_state.failCloseOut = count;
}

void FakeWinmm::setDeadCloseFails(bool fail)
{
    QMutexLocker locker(&g_lock);
    g_state.deadCloseFails = fail;
}

void FakeWinmm::setBusy(const QStringList &names)
{
    QMutexLocker locker(&g_lock);
    g_state.busy = names;
}

void FakeWinmm::setNoInterface(bool none)
{
    QMutexLocker locker(&g_lock);
    g_state.noInterface = none;
}

void FakeWinmm::setSysExMode(SysExMode mode)
{
    QMutexLocker locker(&g_lock);
    g_state.sysex = mode;
}

void FakeWinmm::setNotReady(int count)
{
    QMutexLocker locker(&g_lock);
    g_state.notReady = count;
}

void FakeWinmm::changeBefore(Call call, int nth, bool input, const QList<Port> &ports)
{
    QMutexLocker locker(&g_lock);
    g_state.changeArmed = nth > 0;
    g_state.changeCall = call;
    g_state.changeLeft = nth;
    g_state.changeInput = input;
    g_state.changePorts = ports;
}

void FakeWinmm::setCloseWaitsForCallbacks(bool waits)
{
    QMutexLocker locker(&g_lock);
    g_state.closeWaits = waits;
}

void FakeWinmm::setRealSleep(bool real)
{
    QMutexLocker locker(&g_lock);
    g_state.realSleep = real;
}

bool FakeWinmm::sendInput(const QString &name, DWORD message)
{
    quintptr value;
    {
        QMutexLocker locker(&g_lock);
        value = inputHandle(name);
    }
    if (value == 0)
        return false;
    std::thread thread([value, message]() { dispatch(value, MIM_DATA, message); });
    thread.join();
    return true;
}

bool FakeWinmm::sendInputHere(const QString &name, DWORD message)
{
    quintptr value;
    {
        QMutexLocker locker(&g_lock);
        value = inputHandle(name);
    }
    if (value == 0)
        return false;
    dispatch(value, MIM_DATA, message);
    return true;
}

bool FakeWinmm::sendInputAsync(const QString &name, DWORD message)
{
    QMutexLocker locker(&g_lock);
    const quintptr value = inputHandle(name);
    if (value == 0)
        return false;
    g_threads.emplace_back([value, message]() { dispatch(value, MIM_DATA, message); });
    return true;
}

void FakeWinmm::joinThreads()
{
    std::vector<std::thread> threads;
    {
        QMutexLocker locker(&g_lock);
        threads.swap(g_threads);
    }
    for (std::thread &thread : threads)
        thread.join();
}

bool FakeWinmm::sendInputSysEx(const QString &name, const QByteArray &message)
{
    quintptr value;
    MIDIHDR *header = nullptr;
    {
        QMutexLocker locker(&g_lock);
        value = inputHandle(name);
        Handle *h = value != 0 ? findHandle(value) : nullptr;
        if (h == nullptr || h->queued.isEmpty())
            return false;
        header = h->queued.takeFirst();
        const int n = qMin(int(header->dwBufferLength), int(message.size()));
        memcpy(header->lpData, message.constData(), size_t(n));
        header->dwBytesRecorded = DWORD(n);
        header->dwFlags &= ~MHDR_INQUEUE;
        header->dwFlags |= MHDR_DONE;
    }
    dispatch(value, MIM_LONGDATA, (DWORD_PTR) header);
    return true;
}

bool FakeWinmm::callLate(DWORD_PTR instance, UINT wMsg, DWORD_PTR param1)
{
    InProc proc = nullptr;
    quintptr value = 0;
    {
        QMutexLocker locker(&g_lock);
        for (const auto &entry : g_state.handles)
        {
            if (entry.second.input && entry.second.instance == instance)
            {
                proc = (InProc) entry.second.callback;
                value = entry.first;
            }
        }
    }
    if (proc == nullptr)
        return false;
    proc((HMIDIIN) value, wMsg, instance, param1, 0);
    return true;
}

DWORD_PTR FakeWinmm::lastInstance(const QString &name)
{
    QMutexLocker locker(&g_lock);
    DWORD_PTR instance = 0;
    for (const auto &entry : g_state.handles)
    {
        if (entry.second.input && entry.second.name == name)
            instance = entry.second.instance;
    }
    return instance;
}

QStringList FakeWinmm::takeLog()
{
    QMutexLocker locker(&g_lock);
    const QStringList log = g_state.log;
    g_state.log.clear();
    return log;
}

int FakeWinmm::openHandles(bool input, const QString &name)
{
    QMutexLocker locker(&g_lock);
    int count = 0;
    for (const auto &entry : g_state.handles)
    {
        const Handle &h = entry.second;
        if (h.input == input && h.open && (name.isEmpty() || h.name == name))
            count++;
    }
    return count;
}

int FakeWinmm::sleeps()
{
    QMutexLocker locker(&g_lock);
    return g_state.sleeps;
}

int FakeWinmm::outUnprepares()
{
    QMutexLocker locker(&g_lock);
    return g_state.outUnprepares;
}

int FakeWinmm::outResets()
{
    QMutexLocker locker(&g_lock);
    return g_state.outResets;
}

int FakeWinmm::interfaceQueries()
{
    QMutexLocker locker(&g_lock);
    return g_state.interfaceQueries;
}
