/*
  DMX Total Control
  testmidiplugin.h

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

#ifndef TESTMIDIPLUGIN_H
#define TESTMIDIPLUGIN_H

#include <QStringList>
#include <QList>

#include "qlcioplugin.h"

/**
 * A MIDI plugin for the tests, without any device: its lines (inputs and
 * outputs) are named like the known controllers, and it notes what it gets
 * in its dynamic property "sent" (a QStringList, newest last):
 *   "open <line>"                  an output opened
 *   "closeout <line>"              an output closed
 *   "openin <line>"                an input opened
 *   "closein <line>"               an input closed
 *   "sysex <line> <HEX>"           a SysEx (OutputPatch::sendSysEx); also
 *                                  sysExSent(), for a test that answers it
 *                                  with emitSysEx()
 *   "feedback <line> <channel> <value>"
 *   "param <line> <name>=<value>"  an output parameter (kept, as QLCIOPlugin does)
 *   "realtime <universe> <HEX>"    a byte of a MIDI clock (sendRealtime())
 *
 * Parte 2 · 4 (w8): the MIDI ports that come and go, as the Windows MIDI
 * plugin. Dynamic properties a test sets:
 *   "inputLines", "outputLines"    the ports there now (QStringList; none:
 *                                  the fixed list): its lines follow them at
 *                                  rescanIfChanged(), as the real plugin's
 *   "busy"                         names of ports another program holds:
 *                                  they don't open
 *   KPluginKeepsOpenLines          ("keepsOpenLines", off unless a test sets
 *                                  it) the rules of the real plugin on
 *                                  Windows: a port open already for a
 *                                  universe is open (nothing opened again),
 *                                  for another one it doesn't open; feedback,
 *                                  SysEx and closes only for the universe
 *                                  that opened it. Off: every open works (a
 *                                  port of two universes is shared), as the
 *                                  tests before it
 * and it counts its rescans in "rescans" (an int).
 *
 * Parte 2 · 4 (w8b): "lostPorts" (QStringList) the names of ports whose
 * handle died while open (loseDevice()): left out of its lines at the next
 * rescanIfChanged() until a test takes them out of it, as the real plugin
 * leaves a lost port out for a while; "pluginName" the name it says
 * (default «Test MIDI»; «MIDI» for the screenshots, --midi-plugin-dir);
 * "busyOutputs" names of ports whose output alone doesn't open (another
 * program holds the LEDs of a controller); "uids" the UID of each port.
 *
 * (w8fix) "interfaces" (QVariantMap name -> device-interface path) and
 * "removed" (the paths interfaceRemoved() was told), for Windows' removal
 * message.
 */
class TestMidiPlugin final : public QLCIOPlugin
{
    Q_OBJECT
    Q_INTERFACES(QLCIOPlugin)
    Q_PLUGIN_METADATA(IID QLCIOPlugin_iid)

public:
    void init() override;
    QString name() const override;
    int capabilities() const override;
    QString pluginInfo() const override;

    bool openOutput(quint32 output, quint32 universe) override;
    void closeOutput(quint32 output, quint32 universe) override;
    QStringList outputs() override;
    void writeUniverse(quint32 universe, quint32 output, const QByteArray &data, bool dataChanged) override;

    bool openInput(quint32 input, quint32 universe) override;
    void closeInput(quint32 input, quint32 universe) override;
    QStringList inputs() override;
    /** (w8b) "uids" (QVariantMap name -> UID): the UID of each port, "" for
     *  the others (the default of the plugins) */
    QStringList inputsUID() override;
    QStringList outputsUID() override;

    void sendFeedBack(quint32 universe, quint32 output, quint32 channel, uchar value,
                      const QVariant &params) override;
    void setParameter(quint32 universe, quint32 line, Capability type,
                      QString name, QVariant value) override;

public slots:
    /** As MidiPlugin::rescanIfChanged(): the lines follow "inputLines" and
     *  "outputLines", keeping each port still there as it is (open or not,
     *  MidiLineMatch); configurationChanged() when they changed, or $force.
     *  @return whether they changed */
    bool rescanIfChanged(bool force);

    /** A value from the input port at $line, as the real plugin sends it:
     *  with the universe that opened it (UINT_MAX: shared by two, or a line
     *  more than one patch has), only while it is open */
    void emitInput(int line, int channel, int value);

    /** A SysEx from the input port at $line, only while it is open */
    void emitSysEx(int line, const QByteArray &message);

    /** (w8b) The port $name lost while open, as the real plugin finds one
     *  (winmm closed it, refused a message): "lostPorts" gets it and
     *  deviceLost() is told (later, from the event loop) */
    void loseDevice(const QString &name);

    /** (w8fix) As MidiPlugin::interfaceRemoved(): Windows says the device of
     *  the device-interface path $path went. "removed" (QStringList) gets
     *  it; every port open whose path ("interfaces", QVariantMap name ->
     *  path) names that device (MidiLineMatch::interfaceKey()) is lost, as
     *  loseDevice(). @return whether one was */
    bool interfaceRemoved(const QString &path);

    /** As MidiPlugin::sendRealtime(), from any thread: noted in this one */
    void sendRealtime(quint32 universe, int message);

signals:
    /** As MidiPlugin::deviceLost(): a port lost while open */
    void deviceLost();
    /** As MidiPlugin::sysExReceived() */
    void sysExReceived(quint32 universe, quint32 input, const QByteArray &message);
    /** A SysEx sent to the output at $line */
    void sysExSent(int line, const QByteArray &message);

private:
    struct Port
    {
        QString name;
        bool open = false;
        quint32 universe = UINT_MAX;
    };

    /** The rules of the real plugin (KPluginKeepsOpenLines set) */
    bool realRules() const;
    /** The ports of $names, the same ones of $ports kept (open or not) */
    static QList<Port> follow(const QList<Port> &ports, const QStringList &names);
    static QStringList names(const QList<Port> &ports);
    bool openPort(QList<Port> &ports, quint32 line, quint32 universe);
    void closePort(QList<Port> &ports, quint32 line, quint32 universe);
    /** The port at $line open for $universe (with the real rules), or open */
    bool openFor(const QList<Port> &ports, quint32 line, quint32 universe) const;
    void note(const QString &what);

    QList<Port> m_inputs;
    QList<Port> m_outputs;
};

#endif
