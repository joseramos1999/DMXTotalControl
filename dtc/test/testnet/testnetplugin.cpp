/*
  DMX Total Control
  testnetplugin.cpp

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

#include "testnetplugin.h"
#include "outputpatch.h"

void TestNetPlugin::init()
{
    setProperty("lines", QStringList({ "127.0.0.1" }));
    setProperty("sent", QStringList());
    setProperty("listed", 0);
    // (as the network plugins: their lines keep their numbers in a session)
    setProperty(KPluginKeepsOpenLines, true);
}

QString TestNetPlugin::name() const
{
#ifdef DTC_TEST_OSC
    // (w6osc: an OSC plugin to the mappings: its name says OSC)
    return QStringLiteral("Test OSC");
#else
    return QStringLiteral("Test Net");
#endif
}

int TestNetPlugin::capabilities() const
{
    return QLCIOPlugin::Output | QLCIOPlugin::Input | QLCIOPlugin::Feedback;
}

QString TestNetPlugin::pluginInfo() const
{
    return QStringLiteral("A network plugin for the tests, without sockets.");
}

QStringList TestNetPlugin::lines() const
{
    return property("lines").toStringList();
}

QStringList TestNetPlugin::uids() const
{
    QStringList list = property("uids").toStringList();
    while (list.size() < lines().size())
        list.append(QString());
    return list.mid(0, lines().size());
}

bool TestNetPlugin::opens(quint32 line) const
{
    const QStringList names = lines();
    return line < quint32(names.size()) && property("busy").toStringList().contains(names.at(int(line))) == false;
}

void TestNetPlugin::counted()
{
    setProperty("listed", property("listed").toInt() + 1);
}

bool TestNetPlugin::openOutput(quint32 output, quint32 universe)
{
    note(QString("open %1 %2").arg(output).arg(universe));
    if (opens(output) == false)
        return false;
    addToMap(universe, output, Output);
    return true;
}

void TestNetPlugin::closeOutput(quint32 output, quint32 universe)
{
    note(QString("close %1 %2").arg(output).arg(universe));
    removeFromMap(universe, output, Output);
}

QStringList TestNetPlugin::outputs()
{
    counted();
    return lines();
}

QStringList TestNetPlugin::outputsUID()
{
    counted();
    return uids();
}

void TestNetPlugin::writeUniverse(quint32 universe, quint32 output, const QByteArray &data, bool dataChanged)
{
    // (the thread of the universe: nothing is noted)
    Q_UNUSED(universe)
    Q_UNUSED(output)
    Q_UNUSED(data)
    Q_UNUSED(dataChanged)
}

bool TestNetPlugin::openInput(quint32 input, quint32 universe)
{
    note(QString("openin %1 %2").arg(input).arg(universe));
    if (opens(input) == false)
        return false;
    addToMap(universe, input, Input);
    return true;
}

void TestNetPlugin::closeInput(quint32 input, quint32 universe)
{
    note(QString("closein %1 %2").arg(input).arg(universe));
    removeFromMap(universe, input, Input);
}

QStringList TestNetPlugin::inputs()
{
    counted();
    return lines();
}

QStringList TestNetPlugin::inputsUID()
{
    counted();
    return uids();
}

void TestNetPlugin::sendFeedBack(quint32 universe, quint32 output, quint32 channel, uchar value,
                                 const QVariant &params)
{
    // (w6osc) an OSC path, as the OSC plugin takes it: the message it sends
    // to the port of the universe (the channel is only the hash of the path)
    if (params.userType() == QMetaType::QString)
    {
        note(QString("osc %1 %2 %3 %4").arg(universe).arg(output).arg(value).arg(params.toString()));
        return;
    }
    note(QString("feedback %1 %2 %3").arg(output).arg(channel).arg(value));
}

void TestNetPlugin::setParameter(quint32 universe, quint32 line, Capability type,
                                 QString name, QVariant value)
{
    if (type == Output)
        note(QString("param %1 %2=%3").arg(line).arg(name, value.toString()));
    else if (type == Input)
        note(QString("paramin %1 %2=%3").arg(line).arg(name, value.toString()));
    QLCIOPlugin::setParameter(universe, line, type, name, value);
}

QVariantList TestNetPlugin::nodes(uint line) const
{
    Q_UNUSED(line)
    return property("nodes").toList();
}

int TestNetPlugin::inputAge(uint line, uint universe) const
{
    Q_UNUSED(line)
    Q_UNUSED(universe)
    const QVariant age = property("inputAge");
    return age.isValid() ? age.toInt() : -1;
}

void TestNetPlugin::note(const QString &what)
{
    setProperty("sent", property("sent").toStringList() << what);
}
