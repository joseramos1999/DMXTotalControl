/*
  DMX Total Control
  fakewinmm.h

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

#ifndef FAKEWINMM_H
#define FAKEWINMM_H

#include <QStringList>
#include <QList>
#include <QMap>

#include "win32midiapi.h"

/**
 * A fake winmm (and SetupAPI) for the Windows MIDI plugin, built with its
 * real enumerator and devices in the test: this file gives win32MidiApi()
 * instead of win32midiapi.cpp, so no real MIDI port is ever listed, opened
 * or written (the test doesn't import winmm.dll: midiwin_test checks it).
 *
 * The ports it lists, their handles, and what the plugin did:
 *   "openin <id> <name>"  "closein <id> <name>"  "openout <id> <name>"
 *   "closeout <id> <name>"  "short <id> <name> <3 bytes hex>"
 *   "sysex <id> <name> <HEX>"  "resetout <id> <name>"
 *   "refused <id> <name>" (a message to a dead handle)
 *   "notready <id> <name>" (a message refused as busy, setNotReady())
 * Handles keep the winmm ID they were opened with (the port's ID then).
 */
namespace FakeWinmm
{
    /** A port: its name, and its device-interface path (another USB port,
     *  or the device that came back, gives another one) */
    struct Port
    {
        QString name;
        QString path;
    };

    /** Nothing listed, open or failing; the log empty */
    void reset();

    /** The ports winmm lists now (their order: their IDs). A port not
     *  listed any more (by its path) has its open handles dead: its device
     *  went (every call on them fails) */
    void setInputs(const QList<Port> &ports);
    void setOutputs(const QList<Port> &ports);
    /** (names only; the path of each: "usb#<name>#<k>", k-th of that name) */
    void setInputNames(const QStringList &names);
    void setOutputNames(const QStringList &names);
    QList<Port> inputs();
    QList<Port> outputs();

    /** SetupAPI: the device instance IDs by friendly name */
    void setInstanceIds(const QMap<QString, QStringList> &ids);

    /** The open handles of the ports with that path die (a sleep, a hub
     *  that lost power), the ports still listed. An input's callback gets
     *  MIM_CLOSE (from a thread of its own, as winmm's) when $tellInput */
    void killHandles(const QString &path, bool tellInput);

    /** The next $count closes of inputs ($input) or outputs fail */
    void setCloseFails(bool input, int count);
    /** A close of a dead handle fails (the driver of a device that went) */
    void setDeadCloseFails(bool fail);
    /** Ports (by name) another program holds: they don't open */
    void setBusy(const QStringList &names);
    /** The drivers don't tell their device-interface path */
    void setNoInterface(bool none);

    /** How a SysEx message (midiOutLongMsg) ends: at once; playing until a
     *  reset; playing forever (a device that went, a driver stuck) */
    enum SysExMode { SysExDone, SysExUntilReset, SysExForever };
    void setSysExMode(SysExMode mode);

    /** The next $count messages to outputs (short or SysEx) are refused as
     *  busy (MIDIERR_NOTREADY: a port that works, busy a moment), logged
     *  "notready <id> <name>" */
    void setNotReady(int count);

    /** The calls winmm answers that a look makes */
    enum Call { InDevCaps, OutDevCaps, InInterface, OutInterface };
    /** winmm's lists change while a look reads them (Windows rebuilds them
     *  in a thread of its own): just before the $nth call of $call from now
     *  (1: the next one) is answered, the inputs ($input) or outputs become
     *  $ports (as setInputs()/setOutputs()). Once */
    void changeBefore(Call call, int nth, bool input, const QList<Port> &ports);

    /** A close returns while a callback still runs (a winmm that doesn't
     *  wait for its own thread); default: it waits */
    void setCloseWaitsForCallbacks(bool waits);
    /** sleep() really sleeps (a thread must go on meanwhile); default: no */
    void setRealSleep(bool real);

    /** A short message from the open input port $name (its first open
     *  handle), delivered as winmm does, from a thread of its own (it ends
     *  before this returns); false: no handle open on it */
    bool sendInput(const QString &name, DWORD message);
    /** The same, in the calling thread */
    bool sendInputHere(const QString &name, DWORD message);
    /** The same, from a thread left running (joinThreads() waits for it) */
    bool sendInputAsync(const QString &name, DWORD message);
    void joinThreads();
    /** A SysEx message from the open input $name: in its first queued
     *  buffer (false: none) */
    bool sendInputSysEx(const QString &name, const QByteArray &message);
    /** $wMsg to the callback $instance was opened with, even closed (a late
     *  call of a winmm), in the calling thread; false: never opened */
    bool callLate(DWORD_PTR instance, UINT wMsg, DWORD_PTR param1);
    /** The instance (the device object) of the last input handle opened on
     *  the port $name */
    DWORD_PTR lastInstance(const QString &name);

    /** What was done since the last time */
    QStringList takeLog();
    /** Handles open now (not closed; dead ones too), of inputs ($input) or
     *  outputs, on the port $name ("" any) */
    int openHandles(bool input, const QString &name = QString());
    /** sleep() calls, unprepare calls of outputs, resets of outputs */
    int sleeps();
    int outUnprepares();
    int outResets();
    /** Calls to the device-interface path (a look that reads it) */
    int interfaceQueries();

    /** The table of the fake */
    const Win32MidiApi &api();
}

#endif
