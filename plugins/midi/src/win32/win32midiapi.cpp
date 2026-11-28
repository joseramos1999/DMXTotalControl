/*
  DMX Total Control
  win32midiapi.cpp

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

#include <windows.h>
#include <setupapi.h>

#include "win32midiapi.h"

// {6994AD04-93EF-11D0-A3CC-00A0C9223196}
static const GUID kKsCategoryMidi = {
    0x6994AD04, 0x93EF, 0x11D0, {0xA3, 0xCC, 0x00, 0xA0, 0xC9, 0x22, 0x31, 0x96}
};

// Returns a map of device friendly name -> list of device instance IDs (in
// enumeration order). Two identical devices share a name but get distinct
// instance IDs encoding their USB location, e.g. "USB\VID_1235&PID_000A\5&3A4B…".
// Virtual/software MIDI ports (loopMIDI, etc.) don't appear here.
// (moved here from win32midienumerator.cpp, unchanged)
static QMap<QString, QStringList> buildMidiDeviceMap()
{
    QMap<QString, QStringList> result;

    HDEVINFO devInfo = SetupDiGetClassDevs(
        &kKsCategoryMidi, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (devInfo == INVALID_HANDLE_VALUE)
        return result;

    SP_DEVICE_INTERFACE_DATA ifaceData;
    ifaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);

    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(devInfo, NULL, &kKsCategoryMidi, i, &ifaceData); i++)
    {
        SP_DEVINFO_DATA devData;
        devData.cbSize = sizeof(SP_DEVINFO_DATA);
        DWORD required = 0;
        // Intentionally passing NULL to get devData populated; call will fail with
        // ERROR_INSUFFICIENT_BUFFER but that's expected.
        SetupDiGetDeviceInterfaceDetail(devInfo, &ifaceData, NULL, 0, &required, &devData);

        WCHAR instanceId[256] = {};
        if (!SetupDiGetDeviceInstanceIdW(devInfo, &devData, instanceId, 256, NULL))
            continue;

        WCHAR friendlyName[256] = {};
        DWORD propType = 0;
        if (!SetupDiGetDeviceRegistryPropertyW(devInfo, &devData, SPDRP_FRIENDLYNAME,
                                               &propType, (PBYTE)friendlyName,
                                               sizeof(friendlyName), NULL))
        {
            SetupDiGetDeviceRegistryPropertyW(devInfo, &devData, SPDRP_DEVICEDESC,
                                              &propType, (PBYTE)friendlyName,
                                              sizeof(friendlyName), NULL);
        }

        QString name = QString::fromWCharArray(friendlyName);
        QString instId = QString::fromWCharArray(instanceId).replace('&', ':');

        if (!name.isEmpty() && !instId.isEmpty() && !result[name].contains(instId))
            result[name].append(instId);
    }

    SetupDiDestroyDeviceInfoList(devInfo);
    return result;
}

static void realSleep(DWORD ms)
{
    Sleep(ms);
}

const Win32MidiApi &win32MidiApi()
{
    static const Win32MidiApi api = {
        midiInGetNumDevs, midiInGetDevCaps, midiInOpen, midiInClose, midiInStart, midiInStop,
        midiInReset, midiInPrepareHeader, midiInUnprepareHeader, midiInAddBuffer, midiInMessage,
        midiOutGetNumDevs, midiOutGetDevCaps, midiOutOpen, midiOutClose, midiOutReset,
        midiOutShortMsg, midiOutLongMsg, midiOutPrepareHeader, midiOutUnprepareHeader, midiOutMessage,
        buildMidiDeviceMap, realSleep
    };
    return api;
}
