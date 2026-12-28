/*
  Q Light Controller
  midiplugin.h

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

#ifndef MIDIPLUGIN_H
#define MIDIPLUGIN_H

#define KExtMidiTemplate ".qxm" // 'Q'LC+ 'X'ml 'M'idi template

#include <QStringList>
#include <QList>
#include <QDir>
#include <QMutex>

#include "qlcioplugin.h"
#include "miditemplate.h"

class ConfigureMIDIPlugin;
class MidiOutputDevice;
class MidiInputDevice;
class MidiEnumerator;
class MidiTemplate;
class QString;

#define MIDI_MIDICHANNEL "midichannel"
#define MIDI_MODE "mode"
#define MIDI_INITMESSAGE "initmessage"

class MidiPlugin final : public QLCIOPlugin
{
    Q_OBJECT
    Q_INTERFACES(QLCIOPlugin)
    Q_PLUGIN_METADATA(IID QLCIOPlugin_iid)

    friend class ConfigureMidiPlugin;

    /*************************************************************************
     * Initialization
     *************************************************************************/
public:
    /** @reimp */
    ~MidiPlugin() override;

    /** @reimp */
    void init() override;

    /** @reimp */
    QString name() const override;

    /** @reimp */
    int capabilities() const override;

    /** @reimp */
    QString pluginInfo() const override;

private:
    MidiEnumerator* m_enumerator;

    /** DMX Total Control: the lists of devices change (rescanIfChanged) while
     *  the universe threads write to the outputs (writeUniverse): both, and
     *  the opening and closing of an output, hold it. The rest runs in the
     *  thread of the interface, as the rescan, and needs none */
    QMutex m_devicesMutex;

    /*************************************************************************
     * DMX Total Control: ports that come and go while the program runs
     *************************************************************************/
public slots:
    /** Compares the MIDI ports there now with the lines (their names, in
     *  order, and the ports lost while open: no port is opened; cheap). Only
     *  when something changed, or $force: the lines are made again keeping
     *  every port still there as it is, open or not (only its number may
     *  change: its patch opens it at the new one, on a port already open for
     *  its universe nothing happens); new ports are new lines, closed; the
     *  others are closed. Then configurationChanged(), once, also with
     *  $force when nothing changed (the patches try their ports again).
     *  Called by name (QMetaObject::invokeMethod: the interface of the
     *  plugins is unchanged). Windows only; elsewhere false and nothing.
     *  @return whether the lines changed */
    bool rescanIfChanged(bool force);
    /** Windows says the device of the device-interface path $path went (the
     *  window's DBT_DEVICEREMOVECOMPLETE): the ports open on that device
     *  are lost now and count as gone at the next rescanIfChanged(), though
     *  winmm may still list them, or list them again at once (a fast
     *  re-seat into the same USB port gives the same names and paths: a
     *  dead handle a look by name never sees). Called by name, as
     *  rescanIfChanged(). Windows only; elsewhere false and nothing.
     *  @return whether a port open on it was lost */
    bool interfaceRemoved(const QString &path);
    /** A message of one byte (a MIDI clock) now to the port $universe opened.
     *  Any thread. Called by name, as rescanIfChanged() */
    void sendRealtime(quint32 universe, int message);

signals:
    /** A port was lost while open (winmm closed it, refused a message on a
     *  dead handle, Windows said its device went), or a look found the
     *  lists still moving: it counts as gone at the next rescanIfChanged(),
     *  which is to come soon */
    void deviceLost();
    /** A SysEx message from the port at $input, with the universe that
     *  opened it (what a controller answers). Connected by name */
    void sysExReceived(quint32 universe, quint32 input, const QByteArray &message);

    /*************************************************************************
     * Outputs
     *************************************************************************/
public:
    /** @reimp */
    bool openOutput(quint32 output, quint32 universe) override;

    /** @reimp */
    void closeOutput(quint32 output, quint32 universe) override;

    /** @reimp */
    QStringList outputs() override;

    /** @reimp */
    QStringList outputsUID() override;

    /** @reimp */
    QString outputInfo(quint32 output) override;

    /** @reimp */
    void writeUniverse(quint32 universe, quint32 output, const QByteArray& data, bool dataChanged) override;

private:
    /** Get an output device by its output index */
    MidiOutputDevice* outputDevice(quint32 output) const;

    /*************************************************************************
     * Inputs
     *************************************************************************/
public:
    /** @reimp */
    bool openInput(quint32 input, quint32 universe) override;

    /** @reimp */
    void closeInput(quint32 input, quint32 universe) override;

    /** @reimp */
    QStringList inputs() override;

    /** @reimp */
    QStringList inputsUID() override;

    /** @reimp */
    QString inputInfo(quint32 input) override;

    /** @reimp */
    void sendFeedBack(quint32 universe, quint32 output, quint32 channel, uchar value, const QVariant &params) override;

    void sendSysEx(quint32 output, const QByteArray &data);

private:
    /** Get an output device by its output index */
    MidiInputDevice* inputDevice(quint32 input) const;

    /** DMX Total Control: the line of the input that sent the value being
     *  handled (sender(), with $uid), open; -1 for none */
    int emittingInput(const QVariant &uid) const;
    /** DMX Total Control: the universe the values of the input at $input
     *  go with: the one that opened it, UINT_MAX (any) when more than one
     *  patch has that line */
    quint32 emittingUniverse(int input) const;

private slots:
    /** Catch MIDI input device valueChanged signals */
    void slotValueChanged(const QVariant& uid, ushort channel, uchar value);
    /** DMX Total Control: the same with a key (the MIDI timecode) */
    void slotKeyValueChanged(const QVariant& uid, ushort channel, uchar value, const QString& key);
    /** DMX Total Control: a SysEx message, passed on as sysExReceived() */
    void slotSysExReceived(const QVariant& uid, const QByteArray& message);

    /*************************************************************************
     * Configuration
     *************************************************************************/
public:
    /** @reimp */
    void configure() override;

    /** @reimp */
    bool canConfigure() const override;

    /** @reimp */
    void setParameter(quint32 universe, quint32 line, Capability type, QString name, QVariant value) override;

    /*************************************************************************
     * Midi templates
     *************************************************************************/
public:
    QDir userMidiTemplateDirectory() const;

    QDir systemMidiTemplateDirectory() const;

    bool addMidiTemplate(MidiTemplate* templ);

    MidiTemplate* midiTemplate(QString name) const;

    void loadMidiTemplates(const QDir& dir);

    QList <MidiTemplate*> midiTemplates() const;

private:
    /** List that contains all available midi templates */
    QList <MidiTemplate*> m_midiTemplates;

    /********************************************************************
     * Hotplug
     ********************************************************************/
public slots:
    void slotDeviceAdded(uint vid, uint pid);
    void slotDeviceRemoved(uint vid, uint pid);
};

#endif
