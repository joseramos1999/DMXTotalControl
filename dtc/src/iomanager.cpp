/*
  DMX Total Control
  iomanager.cpp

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

#include <QHostAddress>
#include <QTimer>
#include <QDebug>
#include <QDir>

#include <QMap>
#include <QPair>

#include <algorithm>

#include "iomanager.h"
#include "networkwatcher.h"
#include "midiwatcher.h"
#include "setupprobes.h"
#include "sessionlog.h"
#include "inputoutputmap.h"
#include "outputpatch.h"
#include "inputpatch.h"
#include "qlcioplugin.h"
#include "ioplugincache.h"
#include "hotplugmonitor.h"
#include "universe.h"
#include "fixture.h"
#include "doc.h"

/** The plugin of the DMX USB interfaces (FTDI: Enttec, Eurolite, DMXKing…) */
static const char *KDmxUsbPlugin = "DMX USB";
/** The VID and PID of an FTDI interface: a rescan asked as if one came */
static const uint KFtdiVid = 0x0403;
static const uint KFtdiPid = 0x6001;

IOManager::IOManager(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_ioMap(doc->inputOutputMap())
{
    // opening a show adds each universe before it reads its name and patches:
    // they are read once the show is loaded
    connect(m_ioMap, SIGNAL(universeAdded(quint32)), this, SLOT(slotUniversesChanged()));
    connect(m_ioMap, SIGNAL(universeRemoved(quint32)), this, SLOT(slotUniversesChanged()));
    connect(m_doc, SIGNAL(loaded()), this, SIGNAL(universesChanged()));
    // Hot plugged devices make the plugins reconfigure themselves
    connect(m_ioMap, SIGNAL(pluginConfigurationChanged(QString,bool)),
            this, SLOT(slotPluginConfigurationChanged(QString)));
    // (the session log: what each patch was, to tell what changed when a
    // plugin's lines change; the DMX USB interfaces there at the start)
    connect(this, &IOManager::universesChanged, this, &IOManager::rememberPatchStates);
    if (QLCIOPlugin *usb = m_doc->ioPluginCache()->plugin(KDmxUsbPlugin))
    {
        m_dmxUsbLines = usb->outputs();
        for (const QString &line : usb->inputs())
            if (m_dmxUsbLines.contains(line) == false)
                m_dmxUsbLines.append(line);
    }
    connect(m_ioMap, SIGNAL(universeWritten(quint32,QByteArray)),
            this, SLOT(slotUniverseWritten(quint32,QByteArray)));
    // an interface plugged in while the program runs (the engine connects the
    // plugins only with a setting this program doesn't have)
    HotPlugMonitor::connectListener(this);

    // the network cards of the network outputs and inputs: an address a
    // universe waits for brings it back when it comes. It looks again when
    // the patches change (it also looks at them every few seconds: the
    // inputs of the controllers change elsewhere)
    m_network = new NetworkWatcher(doc, this);
    connect(this, &IOManager::universesChanged, m_network, &NetworkWatcher::update);

    // Parte 2 · 4: the MIDI ports, looked at again when a device comes or
    // goes (the window tells it, main.cpp), and every few seconds while a
    // MIDI patch waits for its port (it looks again when the patches change)
    m_midi = new MidiWatcher(doc, this);
    connect(this, &IOManager::universesChanged, m_midi, &MidiWatcher::update);
}

void IOManager::markLinesByName(QLCIOPlugin *plugin, bool network)
{
    if (plugin == nullptr)
        return;
    plugin->setProperty(KPluginLinesByName, true);
    if (network)
        plugin->setProperty(KPluginNetworkLines, true);
}

NetworkWatcher *IOManager::network() const
{
    return m_network;
}

MidiWatcher *IOManager::midiWatcher() const
{
    return m_midi;
}

bool IOManager::loadScreenshotMidi(const QString &folder)
{
    // (never a real MIDI plugin: the one of the tests, which opens nothing;
    // and never beside one)
    if (m_doc->ioPluginCache()->plugin(QStringLiteral("MIDI")) != nullptr)
        return false;
    m_doc->ioPluginCache()->load(QDir(folder));
    QLCIOPlugin *plugin = m_doc->ioPluginCache()->plugin(QStringLiteral("Test MIDI"));
    if (plugin == nullptr)
        return false;
    // («MIDI» to the shows, as the real one; its ports found by name, kept
    // open; none there)
    plugin->setProperty("pluginName", QStringLiteral("MIDI"));
    markLinesByName(plugin);
    plugin->setProperty(KPluginKeepsOpenLines, true);
    plugin->setProperty("inputLines", QStringList());
    plugin->setProperty("outputLines", QStringList());
    bool changed = false;
    QMetaObject::invokeMethod(plugin, "rescanIfChanged", Qt::DirectConnection,
                              Q_RETURN_ARG(bool, changed), Q_ARG(bool, true));
    return true;
}

bool IOManager::plugScreenshotMidi(const QStringList &ports)
{
    // (only the plugin of the tests loadScreenshotMidi() named «MIDI»: the
    // real one never gets here)
    QLCIOPlugin *plugin = m_doc->ioPluginCache()->plugin(QStringLiteral("MIDI"));
    if (plugin == nullptr || plugin->property("pluginName").toString() != QLatin1String("MIDI") ||
        plugin->property("inputLines").isValid() == false)
        return false;
    plugin->setProperty("inputLines", ports);
    plugin->setProperty("outputLines", ports);
    // (as a device that comes: the watcher looks, the patches and the
    // controllers follow)
    return m_midi->checkNow(false);
}

bool IOManager::tellDmxUsb(uint vid, uint pid, bool added)
{
    // (the plugin checks the VID and PID: another device changes nothing. It
    // lists every FTDI chip, but knows the PID of a few: all of them count)
    QLCIOPlugin *plugin = m_doc->ioPluginCache()->plugin(KDmxUsbPlugin);
    if (plugin == nullptr)
        return false;
    if (vid == KFtdiVid)
        pid = KFtdiPid;
    QMetaObject::invokeMethod(plugin, added ? "slotDeviceAdded" : "slotDeviceRemoved",
                              Q_ARG(uint, vid), Q_ARG(uint, pid));
    return true;
}

int IOManager::dmxUsbLines() const
{
    QLCIOPlugin *plugin = m_doc->ioPluginCache()->plugin(KDmxUsbPlugin);
    return plugin == nullptr ? 0 : int(plugin->inputs().count() + plugin->outputs().count());
}

void IOManager::slotDeviceAdded(uint vid, uint pid)
{
    // the driver of an FTDI interface may still be loading when the device
    // arrives: if nothing new turned up, once more a moment later
    const int lines = dmxUsbLines();
    if (tellDmxUsb(vid, pid, true) == false || dmxUsbLines() != lines)
        return;
    QTimer::singleShot(2000, this, [this, vid, pid, lines]() {
        if (dmxUsbLines() == lines)
            tellDmxUsb(vid, pid, true);
    });
}

void IOManager::slotDeviceRemoved(uint vid, uint pid)
{
    tellDmxUsb(vid, pid, false);
}

void IOManager::lookForInterfaces()
{
    // (the plugin compares what is present with what it found: nothing new,
    // nothing is closed)
    slotDeviceAdded(KFtdiVid, KFtdiPid);
    // (Parte 2 · 4: the same for the MIDI ports)
    m_midi->poke();
}

void IOManager::slotUniversesChanged()
{
    if (m_doc->isClearingOrLoading() == false)
        emit universesChanged();
}

/** The settings a network output has: "artnet", "sacn"; empty: none */
static QString settingsKind(const OutputPatch *patch)
{
    const QLCIOPlugin *plugin = patch == nullptr ? nullptr : patch->plugin();
    if (plugin == nullptr)
        return QString();
    if (plugin->name() == QLatin1String("ArtNet"))
        return QStringLiteral("artnet");
    if (plugin->name() == QLatin1String("E1.31"))
        return QStringLiteral("sacn");
    // (the network plugin of the tests)
    return plugin->property("settingsKind").toString();
}

/** What an output of $universe is, for the page */
static QVariantMap outputRow(OutputPatch *patch, quint32 universe)
{
    QVariantMap row({ { "plugin", QString() }, { "line", -1 }, { "outputName", QString() }, { "missing", false } });
    if (patch == nullptr || (patch->lineGone() == false && patch->output() == QLCIOPlugin::invalidLine()))
        return row;

    row.insert("plugin", patch->pluginName());
    row.insert("open", patch->isOpen());
    if (patch->lineGone())
    {
        // its interface unplugged (or its network address not on this
        // computer): it waits for it (and goes back to it)
        row.insert("outputName", patch->outputName());
        row.insert("waiting", true);
        row.insert("open", false);
    }
    else
    {
        // (a plugin whose lines are found by name: the name the patch
        // knows, without listing the lines again: a network plugin reads
        // every network card of the computer each time)
        const bool byName = patch->plugin() != nullptr && patch->plugin()->property(KPluginLinesByName).toBool();
        row.insert("outputName", byName && patch->lineName().isEmpty() == false ? patch->lineName() : patch->outputName());
        // (a line number this computer doesn't have: no line, never shown as
        // going out)
        const bool missing = patch->lineName().isEmpty();
        row.insert("line", missing ? -1 : int(patch->output()));
        row.insert("missing", missing);
    }

    const QString kind = settingsKind(patch);
    if (kind.isEmpty())
        return row;
    // (what isn't set: as the plugins send it)
    const QMap<QString, QVariant> kept = patch->getPluginParameters();
    row.insert("kind", kind);
    if (kind == QLatin1String("artnet"))
        row.insert("settings", QVariantMap({ { "universe", kept.value("outputUni", universe).toInt() },
                                             { "address", kept.value("outputIP").toString() } }));
    else
        row.insert("settings", QVariantMap({ { "universe", kept.value("universe", universe + 1).toInt() },
                                             { "address", kept.value("multicast", 1).toInt() != 0 ? QString() : kept.value("ucastIP").toString() },
                                             { "priority", kept.value("priority", 100).toInt() } }));
    row.insert("blindPreview", patch->blindPreview());
    return row;
}

QVariantList IOManager::universes() const
{
    QVariantList list;
    const QStringList names = m_ioMap->universeNames();
    // Parte 2 · 6: the output each universe asked for and didn't get (its
    // plugin isn't installed, or it fell back to a line number)
    QHash<quint32, InputOutputMap::UnmatchedPatch> asked;
    for (const InputOutputMap::UnmatchedPatch &patch : m_ioMap->unmatchedPatches())
    {
        if (patch.role == InputOutputMap::UnmatchedPatch::Output && asked.contains(patch.universe) == false)
            asked.insert(patch.universe, patch);
    }

    for (quint32 i = 0; i < m_ioMap->universesCount(); i++)
    {
        QVariantMap info = outputRow(m_ioMap->outputPatch(i), i);
        QVariantList outputs;
        bool missing = false;
        for (int o = 0; o < m_ioMap->outputPatchesCount(i); o++)
        {
            const QVariantMap row = outputRow(m_ioMap->outputPatch(i, o), i);
            missing = missing || row.value("missing").toBool();
            outputs.append(row);
        }
        info.insert("outputs", outputs);
        info.insert("index", i);
        // the name the engine gives a universe is shown in the language of the program
        const QString defaultName = QString("Universe %1").arg(i + 1);
        const QString name = i < quint32(names.count()) ? names.at(i) : defaultName;
        info.insert("name", name == defaultName ? tr("Universe %1").arg(i + 1) : name);

        // Parte 2 · 6: what the show asked for (while it isn't there), and
        // whether an output is missing: asked for and not there, or on a
        // line number this computer doesn't have
        if (asked.contains(i))
        {
            const InputOutputMap::UnmatchedPatch &patch = asked.value(i);
            info.insert("requested", patch.name.isEmpty()
                                         ? tr("%1 (line %2)").arg(patch.plugin).arg(patch.savedLine + 1)
                                         : QStringLiteral("%1 — %2").arg(patch.plugin, patch.name));
            info.insert("requestedPluginMissing", patch.pluginMissing);
            missing = true;
        }
        info.insert("missing", missing);
        list.append(info);
    }
    return list;
}

QVariantList IOManager::outputs() const
{
    QVariantList list;
    const QStringList plugins = m_ioMap->outputPluginNames();

    for (const QString &plugin : plugins)
    {
        const QStringList lines = m_ioMap->pluginOutputs(plugin);
        for (int line = 0; line < lines.count(); line++)
        {
            QVariantMap info;
            info.insert("plugin", plugin);
            info.insert("line", line);
            info.insert("name", lines.at(line));
            info.insert("key", QString("%1|%2").arg(plugin).arg(line));
            list.append(info);
        }
    }
    return list;
}

/** An output of a universe as "plugin|line", empty for none */
static QString outputOf(InputOutputMap *io, quint32 universe, int index)
{
    OutputPatch *patch = io->outputPatch(universe, index);
    if (patch == nullptr || patch->output() == QLCIOPlugin::invalidLine())
        return QString();
    // (waiting for its interface: not the line that took its number)
    if (patch->lineGone())
        return QString("%1|waiting|%2").arg(patch->pluginName(), patch->outputName());
    return QString("%1|%2").arg(patch->pluginName()).arg(patch->output());
}

/** Whether an output of $universe, not the one at $index, is $wanted */
static bool usedByAnother(InputOutputMap *io, quint32 universe, int index, const QString &wanted)
{
    for (int i = 0; i < io->outputPatchesCount(universe); i++)
    {
        if (i != index && outputOf(io, universe, i) == wanted)
            return true;
    }
    return false;
}

void IOManager::setOutput(int universe, const QString &plugin, int line, int index)
{
    if (universe < 0 || quint32(universe) >= m_ioMap->universesCount() || index < 0)
        return;

    const int count = m_ioMap->outputPatchesCount(quint32(universe));
    const QString wanted = QString("%1|%2").arg(plugin).arg(line);
    if (usedByAnother(m_ioMap, quint32(universe), index, wanted))
        return;
    // one more: after what the show asked for and isn't here, which is kept
    int place = index;
    if (index > 0 && index >= count)
    {
        for (const InputOutputMap::UnmatchedPatch &asked : m_ioMap->unmatchedPatches())
        {
            if (asked.role == InputOutputMap::UnmatchedPatch::Output && asked.universe == quint32(universe))
                place = qMax(place, asked.index + 1);
        }
    }

    const QString before = outputOf(m_ioMap, quint32(universe), index);
    // (the same one again, to try it again: with its settings)
    QMap<QString, QVariant> kept;
    if (before == wanted)
        kept = m_ioMap->outputPatch(quint32(universe), index)->getPluginParameters();
    m_ioMap->setOutputPatch(universe, plugin, QString(), QString(), quint32(line), false, place);
    for (auto it = kept.constBegin(); it != kept.constEnd(); ++it)
        m_ioMap->outputPatch(quint32(universe), index)->setPluginParameter(it.key(), it.value());
    // (one that waited gives its settings to the next one: not this, there
    // may be real lights on it)
    if (OutputPatch *now = before != wanted && index < count ? m_ioMap->outputPatch(quint32(universe), index) : nullptr)
        now->unsetPluginParameter(KOutputBlindPreview);
    // (a still look too: a network output sends only what changes)
    m_ioMap->universes().at(universe)->requestFrame();
    saveDefaults();
    // (saved in the show too: the same output again changes nothing)
    if (outputOf(m_ioMap, quint32(universe), qMin(index, count)) != before)
        m_doc->setModified();
    emit universesChanged();
}

void IOManager::clearOutput(int universe, int index)
{
    if (universe < 0 || quint32(universe) >= m_ioMap->universesCount() || index < 0)
        return;

    const bool there = outputOf(m_ioMap, quint32(universe), index).isEmpty() == false;
    m_ioMap->setOutputPatch(universe, KOutputNone, QString(), QString(), QLCIOPlugin::invalidLine(), false, index);
    saveDefaults();
    if (there)
        m_doc->setModified();
    emit universesChanged();
}

bool IOManager::setOutputSettings(int universe, int index, const QVariantMap &settings)
{
    if (universe < 0 || quint32(universe) >= m_ioMap->universesCount())
        return false;
    OutputPatch *patch = m_ioMap->outputPatch(quint32(universe), index);
    const QString kind = settingsKind(patch);
    const QString address = settings.value("address").toString().trimmed();
    const bool everybody = address.isEmpty();
    if (kind.isEmpty() ||
        (everybody == false && (address.count(QLatin1Char('.')) != 3 ||
                                QHostAddress(address).protocol() != QAbstractSocket::IPv4Protocol)))
        return false;

    if (kind == QLatin1String("artnet"))
    {
        patch->setPluginParameter("outputUni", qBound(0, settings.value("universe").toInt(), 0x7fff));
        patch->setPluginParameter("outputIP", address);
    }
    else
    {
        const int number = qBound(1, settings.value("universe").toInt(), 63999);
        patch->setPluginParameter("universe", number);
        patch->setPluginParameter("multicast", everybody ? 1 : 0);
        // (the address everybody listens to goes with the number; the old way
        // to say it, of an old show, would win over it)
        patch->unsetPluginParameter("mcastIP");
        if (everybody)
            patch->setPluginParameter("mcastFullIP", QString("239.255.%1.%2").arg(number >> 8).arg(number & 0xff));
        else
            patch->setPluginParameter("ucastIP", address);
        patch->setPluginParameter("priority", qBound(0, settings.value("priority", 100).toInt(), 200));
    }
    if (settings.value("blindPreview").toBool())
        patch->setPluginParameter(KOutputBlindPreview, 1);
    else
        patch->unsetPluginParameter(KOutputBlindPreview);
    m_ioMap->universes().at(universe)->requestFrame();
    m_doc->setModified();
    emit universesChanged();
    return true;
}

QVariantList IOManager::networkNodes(int universe, int index) const
{
    QVariantList nodes;
    if (universe < 0 || quint32(universe) >= m_ioMap->universesCount())
        return nodes;
    OutputPatch *patch = m_ioMap->outputPatch(quint32(universe), index);
    if (settingsKind(patch) != QLatin1String("artnet") || patch->lineGone())
        return nodes;
    QMetaObject::invokeMethod(patch->plugin(), "nodes", Qt::DirectConnection, Q_RETURN_ARG(QVariantList, nodes),
                              Q_ARG(uint, patch->output()));
    std::sort(nodes.begin(), nodes.end(), [](const QVariant &a, const QVariant &b) {
        return QHostAddress(a.toMap().value("address").toString()).toIPv4Address() <
               QHostAddress(b.toMap().value("address").toString()).toIPv4Address();
    });
    return nodes;
}

void IOManager::setUniverseName(int universe, const QString &name)
{
    if (universe < 0 || quint32(universe) >= m_ioMap->universesCount())
        return;

    m_ioMap->setUniverseName(universe, name);
    m_doc->setModified();
    emit universesChanged();
}

void IOManager::addUniverse()
{
    m_ioMap->addUniverse();
    m_ioMap->startUniverses();
    m_doc->setModified();
    emit universesChanged();
}

QVariantMap IOManager::universeUse(int universe) const
{
    int fixtures = 0;
    QStringList devices;
    if (universe >= 0 && quint32(universe) < m_ioMap->universesCount())
    {
        // (a fixture can go on into the next universe)
        for (Fixture *fixture : m_doc->fixtures())
        {
            const quint32 first = fixture->universe();
            const quint32 last = qMax(first, (fixture->universeAddress() + qMax(fixture->channels(), quint32(1)) - 1) >> 9);
            if (quint32(universe) >= first && quint32(universe) <= last)
                fixtures++;
        }
        InputPatch *input = m_ioMap->inputPatch(quint32(universe));
        if (input != nullptr && input->isPatched())
            devices.append(input->inputName());
    }
    return { { "fixtures", fixtures }, { "devices", devices } };
}

bool IOManager::removeLastUniverse()
{
    const quint32 count = m_ioMap->universesCount();
    if (count <= 1)
        return false;
    const int last = int(count) - 1;

    // its fixtures would be left on a universe that doesn't exist (nor beyond it)
    for (Fixture *fixture : m_doc->fixtures())
    {
        const quint32 end = (fixture->universeAddress() + qMax(fixture->channels(), quint32(1)) - 1) >> 9;
        if (fixture->universe() >= quint32(last) || end >= quint32(last))
            return false;
    }

    // the LEDs of its controller go off while they can still hear us
    emit universeAboutToBeRemoved(last);
    m_ioMap->removeUniverse(last);
    m_lastValues.remove(quint32(last));
    m_doc->setModified();
    emit universesChanged();
    return true;
}

void IOManager::refresh()
{
    // asked: the plugin probes them all again, also when the same devices are
    // there (one that didn't answer in time, a DMXKing that was busy)
    if (QLCIOPlugin *plugin = m_doc->ioPluginCache()->plugin(KDmxUsbPlugin))
        QMetaObject::invokeMethod(plugin, "rescanWidgets");
    // (and the network cards, when a universe uses or waits for one)
    if (m_network->isWatching())
        m_network->checkNow();
    // (Parte 2 · 4: and the MIDI ports, a port that didn't open tried again)
    m_midi->checkNow(true);
    emit outputsChanged();
    emit universesChanged();
}

int IOManager::useNetworkAddress(const QString &from, const QString &to)
{
    if (from.isEmpty() || to.isEmpty() || from == to)
        return 0;

    int moved = 0;
    QHash<QLCIOPlugin *, QStringList> lines;
    for (quint32 u = 0; u < m_ioMap->universesCount(); u++)
    {
        for (int i = 0; i < m_ioMap->outputPatchesCount(u); i++)
        {
            OutputPatch *patch = m_ioMap->outputPatch(u, i);
            if (patch == nullptr || NetworkWatcher::isNetworkPlugin(patch->plugin()) == false ||
                patch->lineName() != from)
                continue;
            QLCIOPlugin *plugin = patch->plugin();
            if (lines.contains(plugin) == false)
                lines.insert(plugin, plugin->outputs());
            const int line = lines.value(plugin).indexOf(to);
            // (one its universe already goes out through: not twice)
            if (line < 0 || usedByAnother(m_ioMap, u, i, QString("%1|%2").arg(plugin->name()).arg(line)))
                continue;
            // (with its settings: its Art-Net universe, its address...)
            const QMap<QString, QVariant> parameters = patch->getPluginParameters();
            m_ioMap->setOutputPatch(u, plugin->name(), QString(), QString(), quint32(line), false, i);
            if (OutputPatch *now = m_ioMap->outputPatch(u, i))
            {
                for (auto it = parameters.constBegin(); it != parameters.constEnd(); ++it)
                    now->setPluginParameter(it.key(), it.value());
            }
            moved++;
        }
    }
    if (moved > 0)
    {
        qCInfo(lcDtc).noquote() << "network:" << moved << "output(s) moved from" << from << "to" << to;
        saveDefaults();
        m_doc->setModified();
        emit universesChanged();
    }
    return moved;
}

void IOManager::slotUniverseWritten(quint32 universe, const QByteArray &data)
{
    m_lastValues[universe] = data;
}

QVariantList IOManager::channelValues(int universe) const
{
    const QByteArray data = lastValues(universe);
    QVariantList values;
    values.reserve(512);
    for (int i = 0; i < 512; i++)
        values.append(int(uchar(data.at(i))));
    return values;
}

QByteArray IOManager::lastValues(int universe) const
{
    // (a universe that wrote nothing yet, or isn't there: all at zero)
    const QByteArray data = m_lastValues.value(quint32(universe));
    if (data.size() == 512)
        return data;
    return data.leftJustified(512, '\0', true);
}

/*********************************************************************
 * The session log
 *********************************************************************/

/** "waiting" (its line isn't there), "open", "not open" (there, it didn't open) */
static QString patchState(bool gone, bool open)
{
    return gone ? QStringLiteral("waiting") : open ? QStringLiteral("open") : QStringLiteral("not open");
}

/** A line as the log says it: "ArtNet "192.168.18.75"" (its number when
 *  its name isn't known) */
static QString patchLine(const QString &plugin, const QString &name, quint32 line)
{
    return name.isEmpty() ? QStringLiteral("%1 line %2").arg(plugin).arg(line + 1)
                          : QStringLiteral("%1 \"%2\"").arg(plugin, name);
}

/** "U1-8", "U2,5" (1-based) */
static QString universesText(const QList<int> &universes)
{
    return QStringLiteral("U") + SetupProbes::universesKey(universes);
}

/** $texts with their universes, those with the same text together, in the
 *  order they first came */
static QString grouped(const QList<QPair<int, QString>> &texts)
{
    QStringList order;
    QHash<QString, QList<int>> universes;
    for (const auto &text : texts)
    {
        if (universes.contains(text.second) == false)
            order.append(text.second);
        universes[text.second].append(text.first);
    }
    QStringList parts;
    for (const QString &text : std::as_const(order))
        parts.append(universesText(universes.value(text)) + ' ' + text);
    return parts.join(QStringLiteral("; "));
}

QString IOManager::summary() const
{
    QList<QPair<int, QString>> outputs, inputs;
    for (quint32 u = 0; u < m_ioMap->universesCount(); u++)
    {
        QStringList parts;
        for (int i = 0; i < m_ioMap->outputPatchesCount(u); i++)
        {
            OutputPatch *patch = m_ioMap->outputPatch(u, i);
            if (patch == nullptr || patch->isPatched() == false)
                continue;
            parts.append(patchLine(patch->pluginName(), patch->lineName(), patch->output()) + ' ' +
                         patchState(patch->lineGone(), patch->isOpen()));
        }
        outputs.append({ int(u), parts.isEmpty() ? QStringLiteral("none") : parts.join(QStringLiteral(" + ")) });

        // a controller or a DMX input, and its LEDs (feedback)
        InputPatch *input = m_ioMap->inputPatch(u);
        OutputPatch *feedback = m_ioMap->feedbackPatch(u);
        const bool hasInput = input != nullptr && input->plugin() != nullptr && input->isPatched();
        const bool hasFeedback = feedback != nullptr && feedback->isPatched();
        QString text;
        if (hasInput)
            text = patchLine(input->pluginName(), input->lineName(), input->input()) + ' ' +
                   patchState(input->lineGone(), input->isOpen());
        if (hasFeedback)
        {
            // (on the device of its input: only its state)
            const bool same = hasInput && feedback->pluginName() == input->pluginName() &&
                              feedback->lineName() == input->lineName();
            text += QString(hasInput ? ", " : "") + "feedback " +
                    (same ? QString() : patchLine(feedback->pluginName(), feedback->lineName(), feedback->output()) + ' ') +
                    patchState(feedback->lineGone(), feedback->isOpen());
        }
        if (text.isEmpty() == false)
            inputs.append({ int(u), text });
    }
    return QStringLiteral("outputs: %1; inputs: %2")
            .arg(grouped(outputs), inputs.isEmpty() ? QStringLiteral("none") : grouped(inputs));
}

QHash<QString, QStringList> IOManager::patchStates() const
{
    QHash<QString, QStringList> states;
    for (quint32 u = 0; u < m_ioMap->universesCount(); u++)
    {
        for (int i = 0; i < m_ioMap->outputPatchesCount(u); i++)
        {
            OutputPatch *patch = m_ioMap->outputPatch(u, i);
            if (patch != nullptr && patch->isPatched())
                states.insert(QStringLiteral("output|%1|%2").arg(u).arg(i),
                              { patch->pluginName(), patchLine(patch->pluginName(), patch->lineName(), patch->output()),
                                patchState(patch->lineGone(), patch->isOpen()) });
        }
        InputPatch *input = m_ioMap->inputPatch(u);
        if (input != nullptr && input->plugin() != nullptr && input->isPatched())
            states.insert(QStringLiteral("input|%1").arg(u),
                          { input->pluginName(), patchLine(input->pluginName(), input->lineName(), input->input()),
                            patchState(input->lineGone(), input->isOpen()) });
        OutputPatch *feedback = m_ioMap->feedbackPatch(u);
        if (feedback != nullptr && feedback->isPatched())
            states.insert(QStringLiteral("feedback|%1").arg(u),
                          { feedback->pluginName(), patchLine(feedback->pluginName(), feedback->lineName(), feedback->output()),
                            patchState(feedback->lineGone(), feedback->isOpen()) });
    }
    return states;
}

void IOManager::rememberPatchStates()
{
    m_patchStates = patchStates();
}

void IOManager::tellDmxUsbChanges()
{
    QLCIOPlugin *plugin = m_doc->ioPluginCache()->plugin(KDmxUsbPlugin);
    if (plugin == nullptr)
        return;
    QStringList lines = plugin->outputs();
    for (const QString &line : plugin->inputs())
        if (lines.contains(line) == false)
            lines.append(line);
    for (const QString &line : std::as_const(lines))
        if (m_dmxUsbLines.contains(line) == false)
            qCInfo(lcDtc).noquote() << "hot plug: DMX USB interface connected:" << line;
    for (const QString &line : std::as_const(m_dmxUsbLines))
        if (lines.contains(line) == false)
            qCInfo(lcDtc).noquote() << "hot plug: DMX USB interface disconnected:" << line;
    m_dmxUsbLines = lines;
}

void IOManager::slotPluginConfigurationChanged(const QString &plugin)
{
    if (plugin == QLatin1String(KDmxUsbPlugin))
        tellDmxUsbChanges();

    // the patches of that plugin that got their line back, lost it or can't
    // open it (the same change of several universes on one line)
    const QHash<QString, QStringList> now = patchStates();
    QMap<QString, QList<int>> changes;
    for (auto it = now.constBegin(); it != now.constEnd(); ++it)
    {
        const QStringList &state = it.value();
        const QStringList before = m_patchStates.value(it.key());
        if (state.at(0) != plugin || before.size() != 3 || before.at(1) != state.at(1) || before.at(2) == state.at(2))
            continue;
        const QString kind = it.key().section('|', 0, 0);
        QString what;
        if (state.at(2) == QLatin1String("open"))
            what = kind + " reconnected:";
        else if (state.at(2) == QLatin1String("waiting"))
            what = kind + " lost its line, waiting for it:";
        else
            what = kind + " there but not opening:";
        changes[what + '\n' + state.at(1)].append(it.key().section('|', 1, 1).toInt());
    }
    for (auto it = changes.constBegin(); it != changes.constEnd(); ++it)
    {
        QList<int> universes = it.value();
        std::sort(universes.begin(), universes.end());
        const QString what = it.key().section('\n', 0, 0);
        const QString line = it.key().section('\n', 1);
        if (what.contains(QLatin1String("reconnected")))
            qCInfo(lcDtc).noquote() << what << universesText(universes) << line;
        else
            qCWarning(lcDtc).noquote() << what << universesText(universes) << line;
    }
    m_patchStates = now;

    emit outputsChanged();
    emit universesChanged();
}

void IOManager::saveDefaults()
{
    // Remember the patch for the next session (the settings, not the show)
    m_ioMap->saveDefaults();
}
