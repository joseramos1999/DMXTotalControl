/*
  DMX Total Control
  dmxinputs.cpp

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

#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <algorithm>

#include "dmxinputs.h"
#include "visualizerlink.h"
#include "networkwatcher.h"
#include "patchmanager.h"
#include "sessionlog.h"
#include "iomanager.h"
#include "dtccore.h"

#include "inputoutputmap.h"
#include "ioplugincache.h"
#include "qlcioplugin.h"
#include "inputpatch.h"
#include "universe.h"
#include "fixture.h"
#include "doc.h"

/** To the plugins, each input is a universe of its own: a controller on the
 *  input of that universe neither gets its values nor shares its settings */
static const quint32 KFirst = 0x10000;

DmxInputs::DmxInputs(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
{
    m_flush.setTimerType(Qt::PreciseTimer);
    m_flush.setInterval(10);
    connect(&m_flush, &QTimer::timeout, this, [this]() {
        for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
        {
            if (it->patch != nullptr)
                it->patch->flush(UINT_MAX);
            if (it->dirty)
                push(it.key(), *it);
        }
    });
    m_check.setInterval(500);
    connect(&m_check, &QTimer::timeout, this, &DmxInputs::check);

    connect(m_core->doc()->inputOutputMap(), SIGNAL(pluginConfigurationChanged(QString,bool)),
            this, SLOT(slotPluginChanged(QString)));
    connect(m_core->doc(), SIGNAL(fixtureRemoved(quint32)), this, SLOT(slotFixtureRemoved(quint32)));
    connect(m_core->patch(), &PatchManager::fixturesChanged, this, &DmxInputs::slotFixturesChanged);
    connect(m_core->io(), &IOManager::universeAboutToBeRemoved, this, &DmxInputs::clearInput);
    // (the output that used its interface may be another one now)
    connect(m_core->io(), &IOManager::universesChanged, this, [this]() {
        for (Input &input : m_inputs)
            if (input.state == QLatin1String("busy") && input.patch != nullptr)
                input.patch->reconnect();
    });
    m_core->io()->network()->setMoreInputs([this]() { return patches(); });
}

DmxInputs::~DmxInputs()
{
    m_core->io()->network()->setMoreInputs({});
    clear();
}

QString DmxInputs::kindOf(const QLCIOPlugin *plugin) const
{
    if (plugin != nullptr && plugin->name() == QLatin1String("DMX USB"))
        return QStringLiteral("usb");
    return IOManager::settingsKind(plugin);
}

/*********************************************************************
 * What comes in
 *********************************************************************/

void DmxInputs::open(int universe, Input &input, int line)
{
    delete input.patch;
    input.patch = nullptr;
    QLCIOPlugin *plugin = m_core->doc()->ioPluginCache()->plugin(input.plugin);
    input.kind = kindOf(plugin);
    if (input.kind.isEmpty())
        return;
    if (line < 0)
        line = qMax(0, int(plugin->inputs().indexOf(input.name)));
    input.patch = new InputPatch(KFirst + quint32(universe), this);
    connect(input.patch, SIGNAL(inputValueChanged(quint32,quint32,uchar,QString)),
            this, SLOT(slotValue(quint32,quint32,uchar)));
    input.patch->set(plugin, quint32(line), nullptr, input.name);
    if (input.kind == QLatin1String("artnet"))
    {
        input.patch->setPluginParameter("inputUni", input.number);
    }
    else if (input.kind == QLatin1String("sacn"))
    {
        input.patch->setPluginParameter("universe", input.number);
        input.patch->setPluginParameter("mcastFullIP", QString("239.255.%1.%2").arg(input.number >> 8).arg(input.number & 0xff));
    }
}

void DmxInputs::slotValue(quint32 universe, quint32 channel, uchar value)
{
    const auto it = m_inputs.find(int(universe - KFirst));
    if (it == m_inputs.end() || channel >= quint32(it->values.size()))
        return;
    // (opened again, it tells only what isn't 0)
    if (it->stale)
        it->values.fill(0);
    it->stale = false;
    it->values[int(channel)] = char(value);
    it->received = true;
    it->dirty = true;
}

void DmxInputs::push(int universe, Input &input)
{
    input.dirty = false;
    Universe *to = m_core->doc()->inputOutputMap()->universes().value(universe);
    if (to == nullptr)
        return;
    QSharedPointer<InputLayer> layer;
    if (input.received && input.state != QLatin1String("loop"))
    {
        layer.reset(new InputLayer);
        layer->values = input.values;
        layer->rules = input.mask;
        layer->on = m_on;
        layer->fadeMs = m_fadeMs;
    }
    to->setInputLayer(layer);
}

bool DmxInputs::isLoop(const Input &input) const
{
    if (input.kind == QLatin1String("usb"))
        return false;
    const bool sacn = input.kind == QLatin1String("sacn");
    // (what the 3D visualizer gets)
    if (sacn && input.name == QLatin1String("127.0.0.1") && m_core->visualizer() != nullptr &&
        input.number <= m_core->visualizer()->universes())
        return true;
    for (const QVariant &u : m_core->io()->universes())
    {
        for (const QVariant &o : u.toMap().value("outputs").toList())
        {
            const QVariantMap output = o.toMap();
            const QVariantMap settings = output.value("settings").toMap();
            if (output.value("kind").toString() != input.kind || settings.value("universe").toInt() != input.number)
                continue;
            const QString to = settings.value("address").toString();
            // (sACN to everybody comes back through its own card only; the
            // Art-Net one of any card comes in by the same socket)
            if (sacn ? (to.isEmpty() ? output.value("outputName").toString() : to) == input.name
                     : to.isEmpty() || to.endsWith(QLatin1String(".255")) || to.startsWith(QLatin1String("127.")) ||
                       m_core->io()->network()->lookup(to))
                return true;
        }
    }
    return false;
}

QString DmxInputs::stateOf(int universe, const Input &input) const
{
    if (input.patch == nullptr || input.patch->lineGone())
        return QStringLiteral("gone");
    if (input.patch->isOpen() == false)
        return input.kind == QLatin1String("usb") ? QStringLiteral("busy") : QStringLiteral("gone");
    if (isLoop(input))
        return QStringLiteral("loop");
    int age = -1;
    if (input.kind == QLatin1String("usb"))
        age = input.received && input.stale == false ? 0 : -1;
    else
        QMetaObject::invokeMethod(input.patch->plugin(), "inputAge", Q_RETURN_ARG(int, age),
                                  Q_ARG(uint, input.patch->input()), Q_ARG(uint, KFirst + quint32(universe)));
    return age < 0 ? QStringLiteral("waiting") : age > KLostMs ? QStringLiteral("lost") : QStringLiteral("ok");
}

void DmxInputs::check()
{
    bool told = false;
    for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
    {
        const QString state = stateOf(it.key(), *it);
        // (what comes is all at 0: no value was told)
        if (state == QLatin1String("ok") && (it->stale || it->received == false))
        {
            it->values.fill(0);
            it->stale = false;
            it->received = true;
            it->dirty = true;
        }
        if (state == it->state)
            continue;
        qCInfo(lcDtc).noquote() << "DMX input of U" + QString::number(it.key() + 1) + ":" << state;
        it->state = state;
        it->dirty = true;
        told = true;
    }
    if (told)
        emit changed();
}

void DmxInputs::slotPluginChanged(const QString &plugin)
{
    for (Input &input : m_inputs)
    {
        if (input.patch == nullptr || input.plugin != plugin)
            continue;
        const bool wasOpen = input.patch->lineGone() == false && input.patch->isOpen();
        input.patch->reconnect();
        // (a USB interface is probed anew: it starts from 0 and tells what
        // isn't. The other desk all at 0 says nothing: the last look stays)
        if (wasOpen == false || input.kind == QLatin1String("usb"))
            input.stale = true;
    }
    check();
}

bool DmxInputs::useNetworkAddress(const QString &from, const QString &to)
{
    bool moved = false;
    for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
    {
        if (it->name != from || it->patch == nullptr || NetworkWatcher::isNetworkPlugin(it->patch->plugin()) == false)
            continue;
        const int line = int(it->patch->plugin()->inputs().indexOf(to));
        if (line < 0)
            continue;
        it->name = to;
        it->stale = true;
        open(it.key(), *it, line);
        moved = true;
    }
    if (moved == false)
        return false;
    m_core->doc()->setModified();
    check();
    emit changed();
    return true;
}

/*********************************************************************
 * On and off, what there is
 *********************************************************************/

void DmxInputs::setOn(bool on, int fadeMs)
{
    m_fadeMs = fadeMs;
    m_on = on;
    for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
        push(it.key(), *it);
    emit changed();
}

bool DmxInputs::live() const
{
    return m_on && std::any_of(m_inputs.cbegin(), m_inputs.cend(), [](const Input &input) {
        return input.received && input.state != QLatin1String("loop");
    });
}

QVariantList DmxInputs::inputs() const
{
    QVariantList list;
    for (auto it = m_inputs.cbegin(); it != m_inputs.cend(); ++it)
    {
        QVariantList fixtures;
        for (quint32 id : it->fixtures)
            fixtures.append(id);
        list.append(QVariantMap({ { "universe", it.key() }, { "plugin", it->plugin }, { "name", it->name },
                                  { "kind", it->kind }, { "number", it->number }, { "rules", it->rules },
                                  { "fixtures", fixtures }, { "state", it->state } }));
    }
    return list;
}

QList<int> DmxInputs::lost() const
{
    QList<int> list;
    for (auto it = m_inputs.cbegin(); it != m_inputs.cend(); ++it)
        if (m_on && it->received && (it->state == QLatin1String("lost") || it->state == QLatin1String("gone")))
            list.append(it.key());
    return list;
}

QList<InputPatch *> DmxInputs::patches() const
{
    QList<InputPatch *> list;
    for (const Input &input : m_inputs)
        list.append(input.patch);
    return list;
}

QVariantList DmxInputs::sources() const
{
    QVariantList list;
    for (QLCIOPlugin *plugin : m_core->doc()->ioPluginCache()->plugins())
    {
        const QString kind = kindOf(plugin);
        if (kind.isEmpty() || (plugin->capabilities() & QLCIOPlugin::Input) == 0)
            continue;
        const QStringList lines = plugin->inputs();
        for (int i = 0; i < lines.size(); i++)
        {
            // (the MIDI port of a USB interface; and sACN of this computer to
            // itself: there it would take what the 3D visualizer gets)
            if ((kind == QLatin1String("usb") && lines.at(i).contains(QLatin1String("MIDI"))) ||
                (kind == QLatin1String("sacn") && lines.at(i) == QLatin1String("127.0.0.1")))
                continue;
            list.append(QVariantMap({ { "key", QString("%1|%2").arg(plugin->name()).arg(i) }, { "plugin", plugin->name() },
                                      { "line", i }, { "name", lines.at(i) }, { "kind", kind } }));
        }
    }
    return list;
}

QVariantList DmxInputs::fixturesOf(int universe) const
{
    QList<Fixture *> fixtures = m_core->doc()->fixtures();
    std::sort(fixtures.begin(), fixtures.end(), [](const Fixture *a, const Fixture *b) {
        return a->universeAddress() < b->universeAddress();
    });
    QVariantList list;
    for (const Fixture *fixture : std::as_const(fixtures))
    {
        const quint32 first = fixture->universeAddress();
        if (fixture->channels() == 0 || int(first >> 9) > universe || int((first + fixture->channels() - 1) >> 9) < universe)
            continue;
        list.append(QVariantMap({ { "id", fixture->id() }, { "name", fixture->name() },
                                  { "address", QString("%1.%2").arg((first >> 9) + 1).arg((first & 511) + 1, 3, 10, QLatin1Char('0')) } }));
    }
    return list;
}

bool DmxInputs::setInput(int universe, const QVariantMap &input)
{
    if (universe < 0 || quint32(universe) >= m_core->doc()->inputOutputMap()->universesCount())
        return false;
    const int line = input.value("line", -1).toInt();
    const bool keep = line < 0 && m_inputs.contains(universe);
    const QString pluginName = keep ? m_inputs.value(universe).plugin : input.value("plugin").toString();
    QLCIOPlugin *plugin = m_core->doc()->ioPluginCache()->plugin(pluginName);
    const QString kind = kindOf(plugin);
    const QString name = keep ? m_inputs.value(universe).name : kind.isEmpty() ? QString() : plugin->inputs().value(line);
    if (name.isEmpty())
        return false;

    // (Stop all, with nothing coming in, isn't for the first one)
    if (any() == false)
    {
        m_on = true;
        m_fadeMs = 0;
    }
    Input &now = m_inputs[universe];
    const int number = kind == QLatin1String("sacn") ? qBound(1, input.value("number").toInt(), 63999)
                     : kind == QLatin1String("artnet") ? qBound(0, input.value("number").toInt(), 0x7fff)
                     : kind.isEmpty() ? now.number : 0;
    const bool same = now.patch != nullptr && now.number == number &&
                      (keep || (now.patch->lineGone() == false && now.patch->plugin() == plugin &&
                                now.patch->input() == quint32(line)));
    now.rules = input.value("rules").toBool();
    now.fixtures.clear();
    if (now.rules)
        for (const QVariant &id : input.value("fixtures").toList())
            now.fixtures.append(id.toUInt());
    now.mask = maskOf(universe, now);
    // (another source: nothing of the one before)
    if (same == false)
    {
        now.plugin = pluginName;
        now.name = name;
        now.number = number;
        now.values.fill(0);
        now.received = now.stale = false;
        open(universe, now, line);
    }
    now.dirty = true;
    m_core->doc()->setModified();
    follow();
    check();
    emit changed();
    return true;
}

void DmxInputs::clearInput(int universe)
{
    if (m_inputs.contains(universe) == false)
        return;
    Input input = m_inputs.take(universe);
    input.received = false;
    push(universe, input);
    delete input.patch;
    m_core->doc()->setModified();
    follow();
    emit changed();
}

void DmxInputs::clear()
{
    for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
    {
        it->received = false;
        push(it.key(), *it);
        delete it->patch;
    }
    m_inputs.clear();
    m_on = true;
    m_fadeMs = 0;
    follow();
    emit changed();
}

void DmxInputs::follow()
{
    if (any() && m_flush.isActive() == false)
    {
        m_flush.start();
        m_check.start();
    }
    else if (any() == false)
    {
        m_flush.stop();
        m_check.stop();
    }
    m_core->io()->network()->update();
}

/*********************************************************************
 * The fixtures it rules on
 *********************************************************************/

QByteArray DmxInputs::maskOf(int universe, const Input &input) const
{
    if (input.rules == false)
        return QByteArray();
    QByteArray mask(512, char(0));
    for (quint32 id : input.fixtures)
    {
        const Fixture *fixture = m_core->doc()->fixture(id);
        for (quint32 ch = 0; fixture != nullptr && ch < fixture->channels(); ch++)
        {
            const quint32 address = fixture->universeAddress() + ch;
            if (int(address >> 9) == universe)
                mask[int(address & 511)] = 1;
        }
    }
    return mask;
}

void DmxInputs::slotFixtureRemoved(quint32 id)
{
    // (its number may be another one's later)
    bool told = false;
    for (Input &input : m_inputs)
        told = input.fixtures.removeAll(id) > 0 || told;
    if (told)
        emit changed();
}

QHash<int, QList<quint32>> DmxInputs::ruled() const
{
    QHash<int, QList<quint32>> lists;
    for (auto it = m_inputs.cbegin(); it != m_inputs.cend(); ++it)
        if (it->rules)
            lists.insert(it.key(), it->fixtures);
    return lists;
}

void DmxInputs::ruleAgain(const QHash<int, QList<quint32>> &lists, const QSet<quint32> &back)
{
    bool told = false;
    for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
    {
        for (quint32 id : lists.value(it.key()))
        {
            if (it->rules == false || back.contains(id) == false || it->fixtures.contains(id))
                continue;
            it->fixtures.append(id);
            told = true;
        }
    }
    if (told == false)
        return;
    slotFixturesChanged();
    emit changed();
}

void DmxInputs::slotFixturesChanged()
{
    for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
    {
        const QByteArray mask = maskOf(it.key(), *it);
        it->dirty = it->dirty || mask != it->mask;
        it->mask = mask;
    }
}

/*********************************************************************
 * The show
 *********************************************************************/

void DmxInputs::saveXML(QXmlStreamWriter *doc) const
{
    if (any() == false)
        return;
    doc->writeStartElement(KXMLDTCDmxInputs);
    for (auto it = m_inputs.cbegin(); it != m_inputs.cend(); ++it)
    {
        doc->writeStartElement("Input");
        doc->writeAttribute("Universe", QString::number(it.key()));
        doc->writeAttribute("Plugin", it->plugin);
        doc->writeAttribute("Name", it->name);
        doc->writeAttribute("Number", QString::number(it->number));
        // (there, also empty: it rules on those)
        if (it->rules)
        {
            QStringList ids;
            for (quint32 id : it->fixtures)
                ids.append(QString::number(id));
            doc->writeAttribute("Fixtures", ids.join(QLatin1Char(',')));
        }
        doc->writeEndElement();
    }
    doc->writeEndElement();
}

void DmxInputs::loadXML(QXmlStreamReader &root)
{
    clear();
    while (root.readNextStartElement())
    {
        const QXmlStreamAttributes attrs = root.attributes();
        bool ok = false;
        const uint universe = attrs.value("Universe").toUInt(&ok);
        if (ok && universe < m_core->doc()->inputOutputMap()->universesCount() && attrs.value("Plugin").isEmpty() == false)
        {
            Input &input = m_inputs[int(universe)];
            input.plugin = attrs.value("Plugin").toString();
            input.name = attrs.value("Name").toString();
            input.number = qBound(0, attrs.value("Number").toInt(), 63999);
            input.rules = attrs.hasAttribute("Fixtures");
            input.fixtures.clear();
            for (const QString &id : attrs.value("Fixtures").toString().split(QLatin1Char(','), Qt::SkipEmptyParts))
                if (m_core->doc()->fixture(id.toUInt()) != nullptr)
                    input.fixtures.append(id.toUInt());
            input.mask = maskOf(int(universe), input);
            open(int(universe), input);
        }
        root.skipCurrentElement();
    }
    follow();
    check();
}
