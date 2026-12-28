/*
  DMX Total Control
  testmidiplugin.cpp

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

#include "testmidiplugin.h"
#include "outputpatch.h"
#include "midilinematch.h"

/** The lines it has unless a test gives others (the second port of the
 *  mk2, Note mode, is not a controller) */
static const QStringList KFixedLines = { "APC mini mk2", "APC40 mkII", "APC MINI", "MIDIIN2 (APC mini mk2)" };

void TestMidiPlugin::init()
{
    setProperty("sent", QStringList());
    m_inputs = follow({}, KFixedLines);
    m_outputs = follow({}, KFixedLines);
}

QString TestMidiPlugin::name() const
{
    // (a MIDI plugin to the mappings: its name says MIDI. Parte 2 · 4 (w8b):
    // «MIDI» itself in the screenshots, --midi-plugin-dir)
    const QString as = property("pluginName").toString();
    return as.isEmpty() ? QStringLiteral("Test MIDI") : as;
}

int TestMidiPlugin::capabilities() const
{
    return QLCIOPlugin::Output | QLCIOPlugin::Input | QLCIOPlugin::Feedback;
}

QString TestMidiPlugin::pluginInfo() const
{
    return QStringLiteral("A MIDI plugin for the tests, without devices.");
}

bool TestMidiPlugin::openOutput(quint32 output, quint32 universe)
{
    if (output >= quint32(m_outputs.size()))
        return false;
    addToMap(universe, output, Output);
    note(QString("open %1").arg(output));
    return openPort(m_outputs, output, universe);
}

void TestMidiPlugin::closeOutput(quint32 output, quint32 universe)
{
    removeFromMap(universe, output, Output);
    if (output >= quint32(m_outputs.size()))
        return;
    note(QString("closeout %1").arg(output));
    closePort(m_outputs, output, universe);
}

QStringList TestMidiPlugin::outputs()
{
    return names(m_outputs);
}

void TestMidiPlugin::writeUniverse(quint32 universe, quint32 output, const QByteArray &data, bool dataChanged)
{
    Q_UNUSED(universe)
    Q_UNUSED(output)
    Q_UNUSED(data)
    Q_UNUSED(dataChanged)
}

bool TestMidiPlugin::openInput(quint32 input, quint32 universe)
{
    if (input >= quint32(m_inputs.size()))
        return false;
    addToMap(universe, input, Input);
    note(QString("openin %1").arg(input));
    return openPort(m_inputs, input, universe);
}

void TestMidiPlugin::closeInput(quint32 input, quint32 universe)
{
    removeFromMap(universe, input, Input);
    if (input >= quint32(m_inputs.size()))
        return;
    note(QString("closein %1").arg(input));
    closePort(m_inputs, input, universe);
}

QStringList TestMidiPlugin::inputs()
{
    return names(m_inputs);
}

/** (w8b) The UIDs of $ports: "uids" (name -> UID), "" for the others */
static QStringList uidsOf(const QVariantMap &uids, const QStringList &ports)
{
    QStringList list;
    for (const QString &port : ports)
        list << uids.value(port).toString();
    return list;
}

QStringList TestMidiPlugin::inputsUID()
{
    return uidsOf(property("uids").toMap(), inputs());
}

QStringList TestMidiPlugin::outputsUID()
{
    return uidsOf(property("uids").toMap(), outputs());
}

void TestMidiPlugin::sendFeedBack(quint32 universe, quint32 output, quint32 channel, uchar value,
                                  const QVariant &params)
{
    Q_UNUSED(params)
    // (the real rules: only to a port its universe opened)
    if (openFor(m_outputs, output, universe) == false)
        return;
    note(QString("feedback %1 %2 %3").arg(output).arg(channel).arg(value));
}

void TestMidiPlugin::setParameter(quint32 universe, quint32 line, Capability type,
                                  QString name, QVariant value)
{
    // a SysEx is sent, not kept (as the MIDI plugin does)
    if (type == Output && name == KPluginSendSysEx)
    {
        if (openFor(m_outputs, line, universe))
        {
            note(QString("sysex %1 %2").arg(line).arg(QString::fromLatin1(value.toByteArray().toHex().toUpper())));
            emit sysExSent(int(line), value.toByteArray());
        }
        return;
    }
    if (type == Output)
        note(QString("param %1 %2=%3").arg(line).arg(name, value.toString()));
    QLCIOPlugin::setParameter(universe, line, type, name, value);
}

bool TestMidiPlugin::rescanIfChanged(bool force)
{
    setProperty("rescans", property("rescans").toInt() + 1);
    const QVariant in = property("inputLines");
    const QVariant out = property("outputLines");
    QStringList inputsNow = in.isValid() ? in.toStringList() : KFixedLines;
    QStringList outputsNow = out.isValid() ? out.toStringList() : KFixedLines;
    // (w8b) the ports lost while open count as gone, as the real plugin's,
    // until the test lets them come back
    for (const QString &lost : property("lostPorts").toStringList())
    {
        inputsNow.removeAll(lost);
        outputsNow.removeAll(lost);
    }

    const bool changed = names(m_inputs) != inputsNow || names(m_outputs) != outputsNow;
    m_inputs = follow(m_inputs, inputsNow);
    m_outputs = follow(m_outputs, outputsNow);
    if (changed || force)
        emit configurationChanged();
    return changed;
}

void TestMidiPlugin::loseDevice(const QString &name)
{
    // (as the real plugin: a port whose handle died, told later, never from
    // inside the write that saw it)
    setProperty("lostPorts", property("lostPorts").toStringList() << name);
    QMetaObject::invokeMethod(this, "deviceLost", Qt::QueuedConnection);
}

bool TestMidiPlugin::interfaceRemoved(const QString &path)
{
    // (w8fix) as the real plugin: the ports open on that device are lost
    setProperty("removed", property("removed").toStringList() << path);
    const QVariantMap interfaces = property("interfaces").toMap();
    const QString key = MidiLineMatch::interfaceKey(path);
    QStringList lost;
    auto look = [&](const QList<Port> &ports) {
        for (const Port &port : ports)
        {
            const QString of = MidiLineMatch::interfaceKey(interfaces.value(port.name).toString());
            if (port.open && key.isEmpty() == false && of == key && lost.contains(port.name) == false)
                lost << port.name;
        }
    };
    look(m_inputs);
    look(m_outputs);
    for (const QString &name : std::as_const(lost))
        loseDevice(name);
    return lost.isEmpty() == false;
}

void TestMidiPlugin::emitInput(int line, int channel, int value)
{
    if (line < 0 || line >= m_inputs.size() || m_inputs.at(line).open == false)
        return;
    // (the real rules: a line more than one patch has goes with any
    // universe, as MidiPlugin::emittingUniverse())
    quint32 universe = m_inputs.at(line).universe;
    int patches = 0;
    for (auto it = m_universesMap.cbegin(); it != m_universesMap.cend(); ++it)
    {
        if (it.value().inputLine == quint32(line))
            patches++;
    }
    if (realRules() && patches > 1)
        universe = UINT_MAX;
    emit valueChanged(universe, quint32(line), quint32(channel), uchar(value));
}

void TestMidiPlugin::emitSysEx(int line, const QByteArray &message)
{
    if (line >= 0 && line < m_inputs.size() && m_inputs.at(line).open)
        emit sysExReceived(m_inputs.at(line).universe, quint32(line), message);
}

bool TestMidiPlugin::realRules() const
{
    return property(KPluginKeepsOpenLines).toBool();
}

QList<TestMidiPlugin::Port> TestMidiPlugin::follow(const QList<Port> &ports, const QStringList &names)
{
    const QList<int> match = MidiLineMatch::match(TestMidiPlugin::names(ports), names);
    QList<Port> next;
    for (int i = 0; i < names.size(); i++)
    {
        if (match.at(i) >= 0)
        {
            next << ports.at(match.at(i));
        }
        else
        {
            Port port;
            port.name = names.at(i);
            next << port;
        }
    }
    return next;
}

QStringList TestMidiPlugin::names(const QList<Port> &ports)
{
    QStringList list;
    for (const Port &port : ports)
        list << port.name;
    return list;
}

bool TestMidiPlugin::openPort(QList<Port> &ports, quint32 line, quint32 universe)
{
    Port &port = ports[int(line)];
    if (realRules())
    {
        switch (MidiLineMatch::openAction(port.open, port.universe, universe))
        {
            case MidiLineMatch::AlreadyOpen:
                return true;
            case MidiLineMatch::Refuse:
                return false;
            case MidiLineMatch::Open:
                break;
        }
    }
    if (property("busy").toStringList().contains(port.name))
        return false;
    // (w8b: an output only, the LEDs of a controller another program holds)
    if (&ports == &m_outputs && property("busyOutputs").toStringList().contains(port.name))
        return false;
    // (without the real rules: a port of two universes is shared, its values
    // go to both)
    if (realRules() == false && port.open && port.universe != universe)
    {
        port.universe = UINT_MAX;
        return true;
    }
    port.open = true;
    port.universe = universe;
    return true;
}

void TestMidiPlugin::closePort(QList<Port> &ports, quint32 line, quint32 universe)
{
    Port &port = ports[int(line)];
    if (realRules() && (port.open == false || port.universe != universe))
        return;
    port.open = false;
    port.universe = UINT_MAX;
}

bool TestMidiPlugin::openFor(const QList<Port> &ports, quint32 line, quint32 universe) const
{
    // (without the real rules: everything goes, as the tests before them)
    if (realRules() == false)
        return true;
    return line < quint32(ports.size()) && ports.at(int(line)).open && ports.at(int(line)).universe == universe;
}

void TestMidiPlugin::sendRealtime(quint32 universe, int message)
{
    QMetaObject::invokeMethod(this, [this, universe, message]() {
        note(QString("realtime %1 %2").arg(universe).arg(QString::number(message, 16).toUpper()));
    }, Qt::QueuedConnection);
}

void TestMidiPlugin::note(const QString &what)
{
    setProperty("sent", property("sent").toStringList() << what);
}
