/*
  Q Light Controller
  mididevice.h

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

#ifndef MIDIDEVICE_H
#define MIDIDEVICE_H

#include <QVariant>
#include <QObject>
#include <atomic>

#include "miditemplate.h"

class MidiDevice : public QObject
{
    Q_OBJECT

    /************************************************************************
     * Device Type
     ************************************************************************/
public:
    enum DeviceType { Input, Output };

    DeviceType deviceType() const;

    static QString deviceTypeToString(DeviceType deviceType);

private:
    DeviceType m_deviceType;


    /************************************************************************
     * Initialization
     ************************************************************************/
public:
    MidiDevice(const QVariant& uid, const QString& name, DeviceType deviceType, QObject* parent = 0);
    virtual ~MidiDevice();

    QVariant uid() const;
    QString name() const;

private:
    void loadSettings();
    void saveSettings() const;

private:
    const QVariant m_uid;
    const QString m_name;


    /************************************************************************
     * MIDI Channel
     ************************************************************************/
public:
    void setMidiChannel(int channel);
    int midiChannel() const;

private:
    int m_midiChannel;

    /************************************************************************
     * Mode
     ************************************************************************/
public:
    enum Mode { ControlChange, Note, ProgramChange };

    void setMode(Mode mode);
    Mode mode() const;

    static QString modeToString(Mode mode);
    static Mode stringToMode(const QString& mode);

private:
    Mode m_mode;

    /************************************************************************
    * Send Note OFF
    ************************************************************************/
public:
    void setSendNoteOff(bool sendNoteOff);
    bool sendNoteOff() const;

private:
    bool m_sendNoteOff;

    /************************************************************************
     * Midi template
     ************************************************************************/
public:
    void setMidiTemplateName(QString midiTemplateName);
    QString midiTemplateName() const;

private:
    QString m_midiTemplateName;

    /************************************************************************
     * Virtual Open/Close
     ************************************************************************/
public:
    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;

    /************************************************************************
     * DMX Total Control: the universe that opened it
     ************************************************************************/
public:
    /** The universe whose patch opened it (MidiPlugin::openInput/Output):
     *  only that universe's values and settings reach it, and its values
     *  go out with it. UINT_MAX: no patch has it open */
    quint32 openUniverse() const;
    void setOpenUniverse(quint32 universe);
    /** The line an output was opened at, or told it has now (its patch
     *  opens it at its new number when the ports are numbered anew): its
     *  values, LEDs and SysEx are taken only at that line, so a port that
     *  took another one's number before its patch was told never gets that
     *  one's data (a universe whose DMX output is a MIDI port and whose
     *  LEDs go to a controller). UINT_MAX: not open */
    quint32 openLine() const;
    void setOpenLine(quint32 line);

private:
    /** (read by the universe threads: MidiPlugin::writeUniverse) */
    std::atomic<quint32> m_openUniverse;
    std::atomic<quint32> m_openLine;
};

#endif
