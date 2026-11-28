/*
  DMX Total Control
  win32midiapi.h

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

#ifndef WIN32MIDIAPI_H
#define WIN32MIDIAPI_H

#include <Windows.h>
#include <mmsystem.h>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

/**
 * DMX Total Control: every call the Windows MIDI plugin makes to winmm (and
 * to SetupAPI, for the UIDs) goes through this table. The plugin's one is
 * the real winmm (win32midiapi.cpp, the only file of the plugin that calls
 * it). The tests of the program build the same enumerator and devices with
 * a table of their own, a fake winmm (ports that come, go and are numbered
 * anew, a callback while a port closes, a close that fails, a message that
 * never ends): the code that runs on the user's computer is tested without
 * a MIDI device, and the test never loads winmm.dll.
 */
struct Win32MidiApi
{
    /* Inputs */
    decltype(&::midiInGetNumDevs) inGetNumDevs;
    decltype(&::midiInGetDevCaps) inGetDevCaps;
    decltype(&::midiInOpen) inOpen;
    decltype(&::midiInClose) inClose;
    decltype(&::midiInStart) inStart;
    decltype(&::midiInStop) inStop;
    decltype(&::midiInReset) inReset;
    decltype(&::midiInPrepareHeader) inPrepareHeader;
    decltype(&::midiInUnprepareHeader) inUnprepareHeader;
    decltype(&::midiInAddBuffer) inAddBuffer;
    decltype(&::midiInMessage) inMessage;

    /* Outputs */
    decltype(&::midiOutGetNumDevs) outGetNumDevs;
    decltype(&::midiOutGetDevCaps) outGetDevCaps;
    decltype(&::midiOutOpen) outOpen;
    decltype(&::midiOutClose) outClose;
    decltype(&::midiOutReset) outReset;
    decltype(&::midiOutShortMsg) outShortMsg;
    decltype(&::midiOutLongMsg) outLongMsg;
    decltype(&::midiOutPrepareHeader) outPrepareHeader;
    decltype(&::midiOutUnprepareHeader) outUnprepareHeader;
    decltype(&::midiOutMessage) outMessage;

    /** The device instance IDs of the MIDI devices, by their friendly name,
     *  in enumeration order (SetupAPI; '&' written ':') */
    QMap<QString, QStringList> (*deviceInstanceIds)();

    /** Waits $ms milliseconds (Sleep) */
    void (*sleep)(DWORD ms);
};

/** The table in use: the real winmm in the plugin */
const Win32MidiApi &win32MidiApi();

/** A result of a message sent to an open port that says its handle is dead
 *  (its device went, its driver with it): the port is lost. Not one that
 *  says it is busy a moment (MIDIERR_NOTREADY, MIDIERR_STILLPLAYING): that
 *  message alone is not sent */
inline bool win32MidiDeadHandle(MMRESULT result)
{
    return result == MMSYSERR_INVALHANDLE || result == MMSYSERR_NODRIVER || result == MMSYSERR_ERROR ||
           result == MMSYSERR_BADDEVICEID || result == MIDIERR_NODEVICE;
}

/* The messages that ask a driver the device-interface path of a port (with
 * its winmm ID as the handle; mmddk.h) */
#ifndef DRV_QUERYDEVICEINTERFACE
#   define DRV_QUERYDEVICEINTERFACE (DRV_RESERVED + 12)
#endif
#ifndef DRV_QUERYDEVICEINTERFACESIZE
#   define DRV_QUERYDEVICEINTERFACESIZE (DRV_RESERVED + 13)
#endif

/** The device-interface path of the input ($input) or output port with the
 *  winmm ID $id, as its driver gives it: the same port name on another USB
 *  port, or a device that came back, has another one. Empty: not told */
inline QString win32MidiInterface(bool input, UINT id)
{
    const Win32MidiApi &api = win32MidiApi();
    ULONG size = 0;
    MMRESULT result = input
        ? api.inMessage((HMIDIIN)(UINT_PTR)id, DRV_QUERYDEVICEINTERFACESIZE, (DWORD_PTR)&size, 0)
        : api.outMessage((HMIDIOUT)(UINT_PTR)id, DRV_QUERYDEVICEINTERFACESIZE, (DWORD_PTR)&size, 0);
    if (result != MMSYSERR_NOERROR || size < sizeof(WCHAR) || size > 8192)
        return QString();
    // (one more character: always ended, whatever the driver writes)
    QList<WCHAR> buffer(int(size / sizeof(WCHAR)) + 1, WCHAR(0));
    result = input
        ? api.inMessage((HMIDIIN)(UINT_PTR)id, DRV_QUERYDEVICEINTERFACE, (DWORD_PTR)buffer.data(), size)
        : api.outMessage((HMIDIOUT)(UINT_PTR)id, DRV_QUERYDEVICEINTERFACE, (DWORD_PTR)buffer.data(), size);
    if (result != MMSYSERR_NOERROR)
        return QString();
    return QString::fromWCharArray(buffer.constData());
}

#endif
