/*
  DMX Total Control
  programmer.cpp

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

#include <QDebug>
#include <QScopedValueRollback>
#include <QSet>
#include <QUrl>
#include <QFileInfo>
#include <QVector3D>
#include <algorithm>
#include <cmath>

#include "programmer.h"
#include "planorder.h"
#include "zonemanager.h"
#include "zone.h"
#include "palettemanager.h"
#include "patchmanager.h"
#include "channelmodifier.h"
#include "fixturelook.h"
#include "aim.h"

#include "genericdmxsource.h"
#include "qlccapability.h"
#include "qlcchannel.h"
#include "mastertimer.h"
#include "monitorproperties.h"
#include "inputoutputmap.h"
#include "fixturegroup.h"
#include "efxfixture.h"
#include "rgbmatrix.h"
#include "sequence.h"
#include "universe.h"
#include "cuelist.h"
#include "curvefx.h"
#include "fxtools.h"
#include "fxscene.h"
#include "efx.h"
#include "fixture.h"
#include "scene.h"
#include "doc.h"

Programmer::Programmer(Doc *doc, ZoneManager *zones, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_zones(zones)
    , m_blind(false)
    , m_releaseMode("channels")
    , m_fx(nullptr)
    , m_palettes(nullptr)
    , m_highlight(false)
    , m_stepIndex(-1)
    , m_inStep(false)
{
    m_source = new GenericDMXSource(m_doc);
    m_source->setOutputEnabled(true);
    m_source->setPriority(Function::maxPriority());

    // highlight goes over everything, the programmer included
    m_highlightSource = new GenericDMXSource(m_doc);
    m_highlightSource->setOutputEnabled(true);
    m_highlightSource->setPriority(-1);

    // the FX of the programmer: a scene of its own, not in the show
    m_fx = new FXScene(m_doc);
    m_fx->setName(tr("Programmer FX"));
    m_fx->setPriority(Function::maxPriority());

    // «Fijar»: a head whose position is let go isn't held any more (the first
    // one: the rest read them)
    connect(this, &Programmer::valuesChanged, this, [this]() {
        if (m_held.isEmpty() == false)
            m_held = heldAmong(m_values.keys());
        m_source->setHeldFixtures(m_held);
    });

    // Follow aims the heads of a selection
    connect(this, &Programmer::selectionChanged, this, &Programmer::dropAim);
    // (and no more once their values change another way)
    connect(this, &Programmer::valuesChanged, this, [this]() {
        if (m_aim.isEmpty() == false && aimHolds() == false)
            dropAim();
    });

    // scenes that start take back the channels they play (live edit)
    connect(m_doc->masterTimer(), SIGNAL(functionStarted(quint32)), this, SLOT(slotFunctionStarted(quint32)));
    // and so does each GO of a running cuelist, on the channels it changes
    connect(m_doc->masterTimer(), SIGNAL(cueStarted(quint32,quint32)), this, SLOT(slotCueStarted(quint32,quint32)));

    connect(m_doc, SIGNAL(fixtureRemoved(quint32)), this, SLOT(slotFixtureRemoved(quint32)));
    // a fixture moved or changed mode: its values follow it
    connect(m_doc, SIGNAL(fixtureChanged(quint32)), this, SLOT(slotFixtureChanged(quint32)));
    connect(m_doc, SIGNAL(cleared()), this, SLOT(slotDocCleared()));
    // (DMX Total Control: the groups isolated on the plan follow theirs)
    connect(m_doc, SIGNAL(fixtureGroupRemoved(quint32)), this, SLOT(slotGroupRemoved(quint32)));
    connect(m_doc, SIGNAL(fixtureGroupChanged(quint32)), this, SLOT(slotGroupChanged(quint32)));
    connect(this, &Programmer::selectionChanged, this, &Programmer::fxParamsChanged);
    connect(this, &Programmer::fxChanged, this, &Programmer::fxParamsChanged);
    // the programmer values on the channels of the FX are their base
    connect(this, &Programmer::valuesChanged, this, &Programmer::syncFx);
    connect(this, &Programmer::selectionChanged, this, &Programmer::slotSelectionChanged);

    // (each change starts it again: a fader that moves is one step)
    m_settle.setSingleShot(true);
    m_settle.setInterval(400);
    connect(&m_settle, &QTimer::timeout, this, &Programmer::settle);
    connect(this, &Programmer::fxChanged, &m_settle, qOverload<>(&QTimer::start));
    connect(this, &Programmer::lookLoaded, this, &Programmer::forgetHistory);
}

Programmer::~Programmer()
{
    // the timer lets go of the FX also when it waits for its first tick
    // (started, or stopped and started again by a stop all): deleted while
    // queued, the next tick would run a deleted function
    m_doc->masterTimer()->releaseFunction(m_fx);
    delete m_fx;
    delete m_source;
    delete m_highlightSource;
}

/*********************************************************************
 * Undo
 *********************************************************************/

Programmer::Look Programmer::look() const
{
    return { m_values, m_paletteRefs, m_fxLayers, m_sharedPlaces, m_held };
}

void Programmer::settle()
{
    m_settle.stop();
    const Look now = look();
    if (now == m_settled)
        return;
    m_undo.append(m_settled);
    if (m_undo.count() > 100)
        m_undo.removeFirst();
    m_redo.clear();
    m_settled = now;
    emit historyChanged();
}

void Programmer::forgetHistory()
{
    m_settle.stop();
    m_settled = look();
    if (m_undo.isEmpty() && m_redo.isEmpty())
        return;
    m_undo.clear();
    m_redo.clear();
    emit historyChanged();
}

QVariantMap Programmer::history() const
{
    return { { "canUndo", m_undo.isEmpty() == false },
             { "canRedo", m_redo.isEmpty() == false },
             { "undo", m_undo.isEmpty() ? QString() : changeText(m_undo.last(), m_settled) },
             { "redo", m_redo.isEmpty() ? QString() : changeText(m_settled, m_redo.last()) } };
}

QString Programmer::undo()
{
    return step(m_undo, m_redo);
}

QString Programmer::redo()
{
    return step(m_redo, m_undo);
}

QString Programmer::step(QList<Look> &from, QList<Look> &to)
{
    // (what is still moving counts; a new change leaves nothing to redo)
    settle();
    if (from.isEmpty())
        return QString();
    const Look before = m_settled;
    const Look wanted = from.takeLast();
    const QString text = &from == &m_undo ? changeText(wanted, before) : changeText(before, wanted);
    to.append(before);
    putLook(wanted);
    m_settle.stop();
    m_settled = look();
    emit historyChanged();
    return text;
}

void Programmer::putLook(const Look &look)
{
    // (it was here: a protected special effect in it stays, still never sent,
    // and so does a stand-in)
    const QScopedValueRollback<ProtectedRule> rule(m_protectedRule, ProtectedRule::Keep);
    const QScopedValueRollback<bool> loading(m_lookLoading, true);
    m_fxLayers = look.fx;
    m_sharedPlaces = look.shared;
    for (auto it = m_values.begin(); it != m_values.end();)
    {
        if (look.values.contains(it.key()))
        {
            ++it;
            continue;
        }
        m_source->unset(it.key().first, it.key().second);
        it = m_values.erase(it);
    }
    for (auto it = look.values.cbegin(); it != look.values.cend(); ++it)
    {
        auto held = m_values.constFind(it.key());
        if (held == m_values.constEnd() || held.value() != it.value())
            setValue(it.key().first, it.key().second, it.value());
    }
    m_paletteRefs = look.refs;
    m_held = look.held;
    // (it syncs the FX: their channels go from the source to them, or back)
    notifyValues();
}

QString Programmer::changeText(const Look &from, const Look &to) const
{
    // what changed ("Colour, Position") and on how many fixtures
    QStringList names;
    QSet<quint32> fixtures;
    const QString groups[] = { tr("Intensity"), tr("Colour"), tr("Position"), tr("Beam") };
    bool changed[4] = { false, false, false, false };
    auto compare = [&](const Look &a, const Look &b) {
        for (auto it = a.values.cbegin(); it != a.values.cend(); ++it)
        {
            auto other = b.values.constFind(it.key());
            if (other != b.values.constEnd() && other.value() == it.value() &&
                a.refs.value(it.key(), -1) == b.refs.value(it.key(), -1))
                continue;
            fixtures.insert(it.key().first);
            const Fixture *fxi = m_doc->fixture(it.key().first);
            const int group = Cuelist::timeGroupOf(fxi != nullptr ? fxi->channel(it.key().second) : nullptr);
            changed[group < 0 ? 3 : group] = true;
        }
    };
    compare(from, to);
    compare(to, from);
    const QSet<quint32> held = (from.held - to.held) + (to.held - from.held);
    changed[2] = changed[2] || held.isEmpty() == false;
    fixtures.unite(held);
    for (int i = 0; i < 4; i++)
        if (changed[i])
            names.append(groups[i]);
    if (from.fx != to.fx)
    {
        names.append(tr("FX"));
        for (const QList<FXScene::Layer> &layers : { from.fx, to.fx })
            for (const FXScene::Layer &layer : layers)
                if (from.fx.contains(layer) == false || to.fx.contains(layer) == false)
                    fixtures.unite(QSet<quint32>(layer.fixtures.cbegin(), layer.fixtures.cend()));
    }
    return names.join(QLatin1String(", ")) + QStringLiteral(" · ") + tr("%n fixture(s)", "", int(fixtures.count()));
}

/*********************************************************************
 * Selection
 *********************************************************************/

QVariantList Programmer::selection() const
{
    QVariantList list;
    for (quint32 id : m_selection)
        list.append(id);
    return list;
}

bool Programmer::isSelected(quint32 fixtureId) const
{
    return m_selection.contains(fixtureId);
}

void Programmer::select(quint32 fixtureId, bool additive)
{
    if (m_doc->fixture(fixtureId) == nullptr)
        return;

    if (additive == false)
        m_selection.clear();
    if (m_selection.contains(fixtureId) == false)
        m_selection.append(fixtureId);

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::toggle(quint32 fixtureId)
{
    if (m_selection.contains(fixtureId))
        m_selection.removeAll(fixtureId);
    else if (m_doc->fixture(fixtureId) != nullptr)
        m_selection.append(fixtureId);
    else
        return;

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::selectAll()
{
    m_selection.clear();
    // DMX Total Control: with groups isolated, theirs (in their order)
    if (m_isolated.isEmpty() == false)
        m_selection = isolatedList();
    else
        for (Fixture *fxi : m_doc->fixtures())
            m_selection.append(fxi->id());

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::clearSelection()
{
    if (m_selection.isEmpty())
        return;

    m_selection.clear();
    emit selectionChanged();
    emit channelsChanged();
}

/*********************************************************************
 * Values
 *********************************************************************/

QString Programmer::channelKey(quint32 fixtureId, quint32 channel) const
{
    Fixture *fxi = m_doc->fixture(fixtureId);
    if (fxi == nullptr)
        return QString();
    return keysOf(fxi).value(int(channel));
}

QString Programmer::attributeKey(quint32 fixtureId, quint32 channel) const
{
    return channelKey(fixtureId, channel);
}

QStringList Programmer::keysOf(const Fixture *fxi) const
{
    auto cached = m_keyCache.constFind(fxi->id());
    if (cached != m_keyCache.constEnd() && cached->first == fxi->fixtureMode() &&
        cached->second.count() == int(fxi->channels()))
        return cached->second;
    const QStringList keys = attributeKeys(fxi);
    m_keyCache.insert(fxi->id(), qMakePair(static_cast<const void *>(fxi->fixtureMode()), keys));
    return keys;
}

QStringList Programmer::attributeKeys(const Fixture *fxi)
{
    // by function, so "Red", "R" and "Rojo" of two fixtures are one attribute
    QStringList keys;
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *ch = fxi->channel(c);
        QString key = FXScene::attributeOf(ch);
        if (ch != nullptr && ch->controlByte() == QLCChannel::LSB)
            key += QLatin1String(" fine");
        // each head of a bar keeps its own channels: "red 1", "red 2"...
        int head = FXScene::headOf(fxi, c);
        if (head >= 0)
            key += QLatin1Char(' ') + QString::number(head + 1);
        // two channels that do the same (two gobo wheels): "gobo", "gobo#2"
        if (keys.contains(key))
        {
            int n = 2;
            while (keys.contains(key + QLatin1Char('#') + QString::number(n)))
                n++;
            key += QLatin1Char('#') + QString::number(n);
        }
        keys.append(key);
    }
    // the "dimmer" of a fixture with several is its master dimmer (the one the
    // FX and the dimmer palettes use), and its fine channel "dimmer fine": the
    // other dimmers keep their "#2", "#3"
    auto toFront = [&keys](const QString &base, quint32 channel) {
        if (channel == QLCChannel::invalid() || channel >= quint32(keys.count()) ||
            keys.at(int(channel)).startsWith(base + QLatin1Char('#')) == false)
            return;
        const int first = keys.indexOf(base);
        if (first >= 0)
            keys.swapItemsAt(first, int(channel));
    };
    quint32 fine = QLCChannel::invalid();
    const quint32 master = FXScene::channelFor(fxi, QStringLiteral("dimmer"), &fine);
    toFront(QStringLiteral("dimmer"), master);
    toFront(QStringLiteral("dimmer fine"), fine);
    return keys;
}

/** The features tab of a channel */
static QString featureTab(const QLCChannel *ch)
{
    QString name = ch->name().toLower();
    switch (ch->group())
    {
        case QLCChannel::Intensity:
            return ch->colour() == QLCChannel::NoColour ? "dimmer" : "color";
        case QLCChannel::Shutter:
            return "dimmer";
        case QLCChannel::Colour:
            return "color";
        // the position is pan and tilt alone: their rotations and speeds go
        // with the others
        case QLCChannel::Pan:
        case QLCChannel::Tilt:
            return Programmer::isPositionChannel(ch) ? "position" : "other";
        case QLCChannel::Gobo:
            return "gobo";
        case QLCChannel::Prism:
            return "beam";
        case QLCChannel::Beam:
            return name.contains("focus") || name.contains("zoom") ? "focus" : "beam";
        case QLCChannel::Speed:
            return "other";
        default:
            return name.contains("focus") || name.contains("zoom") ? "focus" : "other";
    }
}

/** Whether $ch can take a fan, and the values it goes through: all of them,
 *  or those of its widest function (an iris that also pulses). Not a wheel or
 *  a shutter: between two of their values there is a third one */
static bool fanRange(const QLCChannel *ch, int *low, int *high)
{
    *low = 0;
    *high = 255;
    if (ch == nullptr || ch->controlByte() == QLCChannel::LSB || Programmer::isPositionChannel(ch))
        return false;
    const QList<QLCCapability *> caps = ch->capabilities();
    if (caps.count() <= 1)
        return true;
    if (ch->group() != QLCChannel::Intensity && ch->group() != QLCChannel::Beam)
        return false;
    for (const QLCCapability *cap : caps)
    {
        if (cap->max() - cap->min() < 127)
            continue;
        *low = cap->min();
        *high = cap->max();
        return true;
    }
    return false;
}

QVariantList Programmer::channels() const
{
    QVariantList list;
    QStringList keys;
    // DMX Total Control: with other fixtures, the protected special effects
    // are not set (setValue): their faders would show what they don't get
    const bool mixed = selectionMixed();

    for (quint32 fxid : m_selection)
    {
        Fixture *fxi = m_doc->fixture(fxid);
        // (Parte 2 · 1: a stand-in of several channels takes no value of the
        // programmer: no faders that would do nothing)
        if (fxi == nullptr || fxi->isDarkOnly())
            continue;
        const bool held = isProtected(fxid);
        if (held && mixed)
            continue;

        const QStringList fixtureKeys = keysOf(fxi);
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch == nullptr)
                continue;

            const QString key = fixtureKeys.value(int(c));
            if (keys.contains(key))
                continue;
            keys.append(key);

            auto it = m_values.constFind(qMakePair(fxid, c));
            bool active = it != m_values.constEnd();

            QVariantList caps;
            for (QLCCapability *cap : ch->capabilities())
            {
                QVariantMap capInfo;
                capInfo.insert("name", cap->name());
                capInfo.insert("min", cap->min());
                capInfo.insert("max", cap->max());
                // colour wheels and gobos show what they are
                if (cap->presetType() == QLCCapability::SingleColor || cap->presetType() == QLCCapability::DoubleColor)
                {
                    capInfo.insert("color", cap->resource(0).value<QColor>().name());
                    if (cap->presetType() == QLCCapability::DoubleColor)
                        capInfo.insert("color2", cap->resource(1).value<QColor>().name());
                }
                else if (cap->presetType() == QLCCapability::Picture)
                {
                    QString path = cap->resource(0).toString();
                    if (QFileInfo::exists(path))
                        capInfo.insert("image", QUrl::fromLocalFile(path).toString());
                }
                caps.append(capInfo);
            }

            QVariantMap info;
            info.insert("key", key);
            info.insert("name", ch->name());
            info.insert("group", QLCChannel::groupToString(ch->group()));
            info.insert("colour", ch->colour() == QLCChannel::NoColour ?
                                  QString() : QColor(QRgb(ch->colour())).name());
            info.insert("value", active ? int(it.value()) : int(ch->defaultValue()));
            info.insert("active", active);
            info.insert("capabilities", caps);
            info.insert("tab", featureTab(ch));
            info.insert("fine", ch->controlByte() == QLCChannel::LSB);
            // DMX Total Control: a protected special effect: recorded, never sent
            if (held)
                info.insert("held", true);
            int low, high;
            if (fanRange(ch, &low, &high))
            {
                // (with a fan, its value is the centre: what the first one had)
                const ChannelFan fan = m_fans.value(key);
                const bool fanned = fan.amount != 0.0 && fanHolds(key);
                info.insert("fan", fanned ? fan.amount : 0.0);
                info.insert("fanMode", fan.mode);
                if (fanned)
                    info.insert("value", int(fan.bases.first()));
            }
            list.append(info);
        }
    }
    return list;
}

bool Programmer::hasValues() const
{
    return m_values.isEmpty() == false;
}

int Programmer::valuesCount() const
{
    return m_values.count();
}

int Programmer::heldEffects() const
{
    if (m_patch == nullptr)
        return 0;
    int count = 0;
    for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
        if (isProtected(it.key().first))
            count++;
    return count;
}

bool Programmer::isProtected(quint32 fixtureId) const
{
    return m_patch != nullptr && m_patch->isProtected(fixtureId);
}

bool Programmer::hasUnprotected(const QList<quint32> &fixtures) const
{
    for (quint32 fid : fixtures)
        if (m_doc->fixture(fid) != nullptr && isProtected(fid) == false)
            return true;
    return false;
}

bool Programmer::selectionMixed() const
{
    if (m_mixedValid == false || m_mixedFor != m_selection)
    {
        m_mixedFor = m_selection;
        m_mixed = hasUnprotected(m_selection);
        m_mixedValid = true;
    }
    return m_mixed;
}

bool Programmer::setValue(quint32 fixtureId, quint32 channel, uchar value)
{
    // DMX Total Control: a protected special effect never goes out from the
    // programmer (the output denies it). Its value is kept only to record a
    // scene of it: given to it alone (a selection of only protected ones, a
    // list of only them), or of a look loaded to edit. With other fixtures
    // it is left out, so nothing records it by mistake (a «1 THRU 24 @ FULL»
    // into a scene that fires once armed)
    if (m_protectedRule != ProtectedRule::Keep && isProtected(fixtureId))
    {
        if (m_protectedRule == ProtectedRule::Skip || selectionMixed())
            return false;
    }
    // Parte 2 · 1: a stand-in of several channels only from a look loaded to
    // edit: nothing of the programmer lights it (Fixture::isDarkOnly)
    const Fixture *fxi = m_doc->fixture(fixtureId);
    if (fxi != nullptr && fxi->isStandIn())
    {
        if (m_lookLoading == false && fxi->isDarkOnly())
            return false;
        m_standIns.insert(fixtureId);
    }

    // what each channel of the fixture is, should it change mode
    if (m_valueKeys.contains(fixtureId) == false)
    {
        if (fxi != nullptr)
            m_valueKeys.insert(fixtureId, keysOf(fxi));
    }
    m_values.insert(qMakePair(fixtureId, channel), value);
    // set by hand: it no longer comes from a palette
    m_paletteRefs.remove(qMakePair(fixtureId, channel));
    // a channel with an FX: the value is its base, the FX sends it
    if (m_blind == false && m_fxChannels.contains(qMakePair(fixtureId, channel)) == false)
        m_source->set(fixtureId, channel, value, fadeOf(fixtureId));
    return true;
}

int Programmer::fade() const
{
    return m_fade;
}

void Programmer::setFade(int ms)
{
    ms = qBound(0, ms, 600000);
    if (ms == m_fade)
        return;
    m_fade = ms;
    emit fadeChanged();
}

QScopedValueRollback<uint> Programmer::jump(int ms)
{
    return QScopedValueRollback<uint>(m_fadeNow, uint(qBound(0, ms, 600000)));
}

uint Programmer::fadeOf(quint32 fixtureId) const
{
    return isProtected(fixtureId) ? 0 : m_fadeNow;
}

void Programmer::notifyValues()
{
    emit valuesChanged();
    emit channelsChanged();
}

void Programmer::setChannelValue(const QString &key, int value)
{
    uchar dmx = uchar(qBound(0, value, 255));
    bool changed = false;
    // with a fan, its centre goes there and the fan stays
    const bool fanned = m_fans.value(key).amount != 0.0 && fanHolds(key);

    for (quint32 fxid : m_selection)
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;

        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            if (channelKey(fxid, c) == key && (fanned == false || m_fans[key].channels.contains({ fxid, c }) == false) &&
                setValue(fxid, c, dmx))
                changed = true;
        }
    }
    if (fanned)
    {
        ChannelFan &fan = m_fans[key];
        fan.bases.fill(dmx);
        fan.had.fill(true);
        applyFan(fan);
        changed = true;
    }

    if (changed)
    {
        setLastParam(paramOfKey(key));
        emit valuesChanged();
        emit channelsChanged();
    }
}

void Programmer::releaseChannel(const QString &key)
{
    const auto timed = jump(m_fade);
    bool changed = false;
    for (auto it = m_values.begin(); it != m_values.end();)
    {
        if (m_selection.contains(it.key().first) && channelKey(it.key().first, it.key().second) == key)
        {
            m_source->unset(it.key().first, it.key().second, fadeOf(it.key().first));
            it = m_values.erase(it);
            changed = true;
        }
        else
        {
            ++it;
        }
    }

    if (changed)
    {
        emit valuesChanged();
        emit channelsChanged();
    }
}

int Programmer::releaseChannels(const QList<quint32> &fixtures, const std::function<bool(const QLCChannel *)> &match)
{
    int count = 0;

    // the FX of the programmer on those channels go too
    bool fxChanged = false;
    for (FXScene::Layer &layer : m_fxLayers)
    {
        for (int i = layer.fixtures.count() - 1; i >= 0; i--)
        {
            quint32 fid = layer.fixtures.at(i);
            Fixture *fxi = fixtures.contains(fid) ? m_doc->fixture(fid) : nullptr;
            if (fxi == nullptr)
                continue;
            QStringList params = layer.isPanTilt() ? QStringList({ "pan", "tilt" }) : QStringList({ layer.param });
            bool matched = false;
            for (const QString &param : params)
            {
                // (DMX Total Control: on every head it plays)
                for (quint32 c : FXScene::channelsFor(fxi, param))
                    matched = matched || match(fxi->channel(c));
            }
            if (matched)
            {
                layer.own.remove(fid);
                layer.fixtures.removeAt(i);
                fxChanged = true;
            }
        }
    }
    if (fxChanged)
    {
        m_fxLayers.erase(std::remove_if(m_fxLayers.begin(), m_fxLayers.end(),
                                        [](const FXScene::Layer &l) { return l.fixtures.isEmpty(); }), m_fxLayers.end());
        syncFx();
    }

    for (quint32 fid : fixtures)
    {
        const Fixture *fxi = m_doc->fixture(fid);
        for (quint32 c = 0; fxi != nullptr && c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch == nullptr || match(ch) == false)
                continue;
            // (not held either: it may still leave in its time)
            m_source->unset(fid, c);
            count += int(m_values.remove(qMakePair(fid, c)));
        }
    }

    if (count > 0)
    {
        emit valuesChanged();
        emit channelsChanged();
    }
    return count;
}

int Programmer::setDimmer(int value, bool inTime)
{
    const auto timed = jump(inTime ? m_fade : 0);
    uchar dmx = uchar(qBound(0, value, 255));
    int fixtures = 0;

    for (quint32 fxid : m_selection)
    {
        const QList<quint32> dimmers = FXScene::levelDimmerChannels(m_doc->fixture(fxid));
        // (DMX Total Control: a protected special effect left out isn't counted)
        bool set = false;
        for (quint32 c : dimmers)
            set = setValue(fxid, c, dmx) || set;
        if (set)
            fixtures++;
    }

    setLastParam("dimmer");
    emit valuesChanged();
    emit channelsChanged();
    return fixtures;
}

void Programmer::setColor(const QColor &color, bool inTime)
{
    const auto timed = jump(inTime ? m_fade : 0);
    setColorFor(m_selection, color);
    setLastParam("red");
}

void Programmer::setColorFor(const QList<quint32> &fixtures, const QColor &color)
{
    // DMX Total Control: these fixtures (a group of the SHOW, the selection)
    // say whether their protected special effects keep a value
    const QScopedValueRollback<ProtectedRule> rule(m_protectedRule, hasUnprotected(fixtures) ? ProtectedRule::Skip
                                                                                              : ProtectedRule::Keep);
    for (quint32 fxid : fixtures)
    {
        const QMap<quint32, uchar> values = colourMix(m_doc->fixture(fxid), color);
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            setValue(fxid, it.key(), it.value());
    }

    emit valuesChanged();
    emit channelsChanged();
}

QMap<quint32, uchar> Programmer::colourMix(const Fixture *fxi, const QColor &color)
{
    QMap<quint32, uchar> values;
    if (fxi == nullptr || color.isValid() == false)
        return values;

    const int r = color.red(), g = color.green(), b = color.blue();
    // the white part of the colour goes to the white emitter, when there is one
    const int w = qMin(r, qMin(g, b));

    bool hasWhite = false;
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *ch = fxi->channel(c);
        if (ch != nullptr && ch->group() == QLCChannel::Intensity && ch->colour() == QLCChannel::White)
            hasWhite = true;
    }

    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *ch = fxi->channel(c);
        if (ch == nullptr || ch->controlByte() != QLCChannel::MSB || ch->group() != QLCChannel::Intensity)
            continue;

        int value = -1;
        switch (ch->colour())
        {
            case QLCChannel::Red: value = hasWhite ? r - w : r; break;
            case QLCChannel::Green: value = hasWhite ? g - w : g; break;
            case QLCChannel::Blue: value = hasWhite ? b - w : b; break;
            case QLCChannel::White: value = w; break;
            case QLCChannel::Cyan: value = 255 - r; break;
            case QLCChannel::Magenta: value = 255 - g; break;
            case QLCChannel::Yellow: value = 255 - b; break;
            default: break;
        }
        if (value >= 0)
            values.insert(c, uchar(value));
    }
    return values;
}

void Programmer::clear(bool inTime)
{
    // (asked again with nothing left: what still leaves goes at once)
    const auto timed = jump(inTime && (m_values.isEmpty() && m_fxLayers.isEmpty()) == false ? m_fade : 0);
    if (m_fadeNow == 0)
        m_source->unsetAll();
    else
        for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
            m_source->unset(it.key().first, it.key().second, fadeOf(it.key().first));
    m_values.clear();
    m_valueKeys.clear();
    m_standIns.clear();
    m_paletteRefs.clear();
    m_fxLayers.clear();
    // (DMX Total Control: nor links)
    m_linkGroup = 0;
    m_lastLink = 0;
    m_sharedPlaces.clear();
    // (no fan either)
    m_fans.clear();
    m_fanFixtures.clear();
    m_fanBases.clear();
    m_fanWritten.clear();
    m_fanPan = 0.0;
    m_fanTilt = 0.0;
    dropAim();
    syncFx();

    emit valuesChanged();
    emit channelsChanged();
    emit cleared();
}

/*********************************************************************
 * Record
 *********************************************************************/

QString Programmer::partOf(const QLCChannel *channel)
{
    const int group = Cuelist::timeGroupOf(channel);
    return Cuelist::timeGroupToString(group < 0 ? int(Cuelist::TimeBeam) : group);
}

bool Programmer::isIn(const QPair<quint32, quint32> &key, const QStringList &parts) const
{
    const Fixture *fxi = m_doc->fixture(key.first);
    return parts.contains(partOf(fxi != nullptr ? fxi->channel(key.second) : nullptr));
}

QStringList Programmer::heldParts() const
{
    QSet<QString> held;
    for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
        if (const Fixture *fxi = m_doc->fixture(it.key().first))
            held.insert(partOf(fxi->channel(it.key().second)));
    QStringList parts;
    for (const char *part : { "intensity", "colour", "position", "beam" })
        if (held.contains(QLatin1String(part)))
            parts.append(QLatin1String(part));
    if (m_fxLayers.isEmpty() == false)
        parts.append(QStringLiteral("fx"));
    return parts;
}

QMap<QPair<quint32, quint32>, uchar> Programmer::valuesIn(const QStringList &parts) const
{
    if (parts.isEmpty())
        return m_values;
    QMap<QPair<quint32, quint32>, uchar> values;
    for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
        if (isIn(it.key(), parts))
            values.insert(it.key(), it.value());
    return values;
}

QList<FXScene::Layer> Programmer::fxIn(const QStringList &parts) const
{
    return parts.isEmpty() || parts.contains(QLatin1String("fx")) ? m_fxLayers : QList<FXScene::Layer>();
}

int Programmer::recordScene(const QString &name, int zoneIndex, int priority, const QStringList &parts)
{
    const QMap<QPair<quint32, quint32>, uchar> values = valuesIn(parts);
    const QList<FXScene::Layer> layers = fxIn(parts);
    if (values.isEmpty() && layers.isEmpty())
        return -1;
    QHash<QPair<quint32, quint32>, int> refs = paletteRefs();
    refs.removeIf([&values](const auto &ref) { return values.contains(ref.key()) == false; });

    // with FX: a scene with its base values and its FX layers
    if (layers.isEmpty() == false)
    {
        FXScene *fx = new FXScene(m_doc);
        fx->setName(name.isEmpty() ? tr("FX %1").arg(m_doc->nextFunctionID() + 1) : name);
        if (priority >= 0)
            fx->setPriority(priority);
        QList<quint32> fixtures = fixturesInOrder(values);
        for (const FXScene::Layer &layer : layers)
            for (quint32 fid : layer.fixtures)
                if (fixtures.contains(fid) == false)
                    fixtures.append(fid);
        fx->setFixtures(fixtures);
        fx->setValues(QHash<QPair<quint32, quint32>, uchar>(values.cbegin(), values.cend()));
        fx->setLayers(layers);
        fx->setHeldFixtures(heldAmong(values.keys()));
        if (m_doc->addFunction(fx) == false)
        {
            delete fx;
            return -1;
        }
        Zone *zone = m_zones->zone(zoneIndex);
        if (zone != nullptr)
            zone->addFunction(fx->id());
        if (m_palettes != nullptr)
            m_palettes->setSceneRefs(fx->id(), refs);
        return int(fx->id());
    }

    Scene *scene = new Scene(m_doc);
    scene->setName(name.isEmpty() ? tr("Scene %1").arg(m_doc->nextFunctionID() + 1) : name);
    if (priority >= 0)
        scene->setPriority(priority);

    // the scene keeps the selection order: staggered fades follow it
    for (quint32 fid : fixturesInOrder(values))
        scene->addFixture(fid);
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        if (scene->fixtures().contains(it.key().first) == false)
            scene->addFixture(it.key().first);
        scene->setValue(it.key().first, it.key().second, it.value());
    }
    scene->setHeldFixtures(heldAmong(values.keys()));

    if (m_doc->addFunction(scene) == false)
    {
        delete scene;
        return -1;
    }

    Zone *zone = m_zones->zone(zoneIndex);
    if (zone != nullptr)
        zone->addFunction(scene->id());
    // the values that come from palettes follow them
    if (m_palettes != nullptr)
        m_palettes->setSceneRefs(scene->id(), refs);

    return int(scene->id());
}

bool Programmer::updateScene(quint32 sceneId, const QStringList &parts)
{
    Function *f = m_doc->function(sceneId);
    QMap<QPair<quint32, quint32>, uchar> values = valuesIn(parts);
    QList<FXScene::Layer> layers = fxIn(parts);
    if (f == nullptr || (values.isEmpty() && layers.isEmpty()))
        return false;

    QHash<QPair<quint32, quint32>, int> refs = paletteRefs();
    QList<quint32> order = fixturesInOrder(values);
    QSet<quint32> held = heldAmong(values.keys());
    // only some parts: over what the scene has
    if (parts.isEmpty() == false)
    {
        QMap<QPair<quint32, quint32>, uchar> own;
        QList<quint32> fixtures;
        QList<FXScene::Layer> ownLayers;
        QHash<QPair<quint32, quint32>, int> ownRefs;
        if (readScene(sceneId, own, fixtures, ownLayers, ownRefs) == false)
            return false;
        for (auto it = values.cbegin(); it != values.cend(); ++it)
        {
            own.insert(it.key(), it.value());
            if (refs.contains(it.key()))
                ownRefs.insert(it.key(), refs.value(it.key()));
            else
                ownRefs.remove(it.key());
        }
        // (held as in the programmer the ones it gives the position)
        const QSet<quint32> were = f->heldFixtures();
        held += were - positioned(were, values.keys());
        for (quint32 fid : std::as_const(order))
            if (fixtures.contains(fid) == false)
                fixtures.append(fid);
        values = own;
        order = fixtures;
        refs = ownRefs;
        if (layers.isEmpty())
            layers = ownLayers;
    }

    // a scene with FX, or a static scene that gets FX: an FX scene with its ID
    const bool hasFx = qobject_cast<FXScene *>(f) != nullptr;
    if (hasFx == false && layers.isEmpty() == false)
    {
        // steps play their channels through their scene (a scene of the
        // user in QLC+ shows): it stays a static scene
        for (Function *other : m_doc->functionsByType(Function::SequenceType))
        {
            if (Sequence *sequence = qobject_cast<Sequence *>(other))
                if (sequence->boundSceneID() == sceneId)
                    return false;
        }
    }
    for (const FXScene::Layer &layer : std::as_const(layers))
        for (quint32 fid : layer.fixtures)
            if (order.contains(fid) == false)
                order.append(fid);
    return writeScene(sceneId, hasFx || layers.isEmpty() == false, values, order, layers, refs, held);
}

bool Programmer::writeScene(quint32 sceneId, bool withFx, const QMap<QPair<quint32, quint32>, uchar> &values,
                            const QList<quint32> &fixtures, const QList<FXScene::Layer> &layers,
                            const QHash<QPair<quint32, quint32>, int> &refs, const QSet<quint32> &held)
{
    Function *f = m_doc->function(sceneId);
    const bool hasFx = qobject_cast<FXScene *>(f) != nullptr;
    if (hasFx == false && qobject_cast<Scene *>(f) == nullptr)
        return false;
    // (it plays on, as another kind)
    QList<FunctionParent> parents;
    if (hasFx != withFx)
    {
        // the old scene is deleted: the chasers and shows that play it let
        // it go (Doc::functionReplaced)
        Function *fresh = withFx ? static_cast<Function *>(new FXScene(m_doc)) : new Scene(m_doc);
        // (only what every function has: its name, times and settings)
        fresh->Function::copyFrom(f);
        parents = f->interruptAndWait();
        if (m_doc->replaceFunction(sceneId, fresh) == false)
        {
            delete fresh;
            f->resume(m_doc->masterTimer(), parents);
            return false;
        }
        f = fresh;
    }

    if (FXScene *fx = qobject_cast<FXScene *>(f))
    {
        fx->setFixtures(fixtures);
        fx->setValues(QHash<QPair<quint32, quint32>, uchar>(values.cbegin(), values.cend()));
        fx->setLayers(layers);
    }
    else if (Scene *scene = qobject_cast<Scene *>(f))
    {
        // (one by one: playing, what goes leaves the output and the rest
        // doesn't blink)
        for (const SceneValue &scv : scene->values())
            if (values.contains(qMakePair(scv.fxi, scv.channel)) == false)
                scene->unsetValue(scv.fxi, scv.channel);
        for (quint32 fid : scene->fixtures())
            scene->removeFixture(fid);
        for (quint32 gid : scene->fixtureGroups())
            scene->removeFixtureGroup(gid);
        for (quint32 pid : scene->palettes())
            scene->removePalette(pid);
        for (quint32 fid : fixtures)
            scene->addFixture(fid);
        for (auto it = values.cbegin(); it != values.cend(); ++it)
        {
            if (scene->fixtures().contains(it.key().first) == false)
                scene->addFixture(it.key().first);
            scene->setValue(it.key().first, it.key().second, it.value());
        }
    }
    f->setHeldFixtures(positioned(held, values.keys()));
    if (parents.count() == 1 && parents.first() == FunctionParent::master())
        f->start(m_doc->masterTimer(), FunctionParent::master());
    if (m_palettes != nullptr)
        m_palettes->setSceneRefs(sceneId, refs);

    m_doc->setModified();
    emit sceneUpdated(sceneId);
    return true;
}

bool Programmer::loadScene(quint32 sceneId)
{
    QMap<QPair<quint32, quint32>, uchar> values;
    QList<quint32> fixtures;
    QList<FXScene::Layer> layers;
    QHash<QPair<quint32, quint32>, int> refs;
    if (readScene(sceneId, values, fixtures, layers, refs) == false)
        return false;
    // (a static scene: no FX, the ones the programmer had would be recorded into it)
    loadState(values, fixtures, layers, refs, true, m_doc->function(sceneId)->heldFixtures());
    // a cue loaded before is not what the programmer holds now
    emit lookLoaded();
    return true;
}

bool Programmer::readScene(quint32 sceneId, QMap<QPair<quint32, quint32>, uchar> &values, QList<quint32> &fixtures,
                           QList<FXScene::Layer> &layers, QHash<QPair<quint32, quint32>, int> &refs) const
{
    Function *f = m_doc->function(sceneId);
    // the values that come from palettes still do
    if (m_palettes != nullptr)
        refs = m_palettes->sceneRefs(sceneId);

    // a scene with FX: its base values and its FX
    if (FXScene *fx = qobject_cast<FXScene *>(f))
    {
        const QHash<QPair<quint32, quint32>, uchar> hash = fx->values();
        for (auto it = hash.cbegin(); it != hash.cend(); ++it)
            values.insert(it.key(), it.value());
        fixtures = fx->fixtures();
        // the programmer names the fixtures of each FX ("none" is every
        // fixture of the scene)
        layers = fx->layers();
        for (FXScene::Layer &layer : layers)
            if (layer.fixtures.isEmpty())
                layer.fixtures = fx->fixtures();
        return true;
    }

    Scene *scene = qobject_cast<Scene *>(f);
    if (scene == nullptr)
        return false;

    for (const SceneValue &scv : scene->values())
    {
        values.insert(qMakePair(scv.fxi, scv.channel), scv.value);
        if (fixtures.contains(scv.fxi) == false)
            fixtures.append(scv.fxi);
    }
    return true;
}

bool Programmer::loadParts(const QMap<QPair<quint32, quint32>, uchar> &values, const QList<FXScene::Layer> &fx,
                           const QHash<QPair<quint32, quint32>, int> &refs, const QStringList &parts)
{
    QMap<QPair<quint32, quint32>, uchar> all = m_values;
    QHash<QPair<quint32, quint32>, int> allRefs = paletteRefs();
    QList<quint32> selection = m_selection;
    bool some = false;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        if (isIn(it.key(), parts) == false)
            continue;
        some = true;
        if (m_selection.isEmpty())
            selection.append(it.key().first);
        all.insert(it.key(), it.value());
        allRefs.remove(it.key());
        if (refs.contains(it.key()))
            allRefs.insert(it.key(), refs.value(it.key()));
    }
    const bool withFx = fx.isEmpty() == false && parts.contains(QLatin1String("fx"));
    if (some == false && withFx == false)
        return false;
    for (const FXScene::Layer &layer : fx)
        if (withFx && m_selection.isEmpty())
            selection.append(layer.fixtures);
    loadState(all, selection, withFx ? fx : QList<FXScene::Layer>(m_fxLayers), allRefs, false, m_held);
    return true;
}

void Programmer::slotFixtureRemoved(quint32 fixtureId)
{
    // (after what it does: a look with what was there can't come back)
    const auto forget = qScopeGuard([this]() { forgetHistory(); });
    // a show cleared: everything goes at once (slotDocCleared), not a
    // fixture at a time, each one telling the selection, the values and
    // the FX again
    if (m_doc->isClearing())
        return;
    m_keyCache.remove(fixtureId);
    m_valueKeys.remove(fixtureId);
    m_standIns.remove(fixtureId);
    m_selection.removeAll(fixtureId);
    // (its ID may be given to another one)
    m_trailNow.removeAll(fixtureId);
    for (QList<QList<quint32>> *trail : { &m_trailBack, &m_trailForward })
    {
        for (QList<quint32> &ids : *trail)
            ids.removeAll(fixtureId);
        trail->removeAll(QList<quint32>());
        trail->removeAll(m_trailNow);
    }
    for (const FXScene::Layer &layer : QList<FXScene::Layer>(m_fxLayers))
        removeFromFx(layer.param, { fixtureId });
    for (auto it = m_values.begin(); it != m_values.end();)
    {
        if (it.key().first == fixtureId)
        {
            m_source->unset(it.key().first, it.key().second);
            it = m_values.erase(it);
        }
        else
        {
            ++it;
        }
    }

    emit selectionChanged();
    emit valuesChanged();
    emit channelsChanged();
}

void Programmer::slotFixtureChanged(quint32 fixtureId)
{
    // (after what it does: a look with what was there can't come back)
    const auto forget = qScopeGuard([this]() { forgetHistory(); });
    Fixture *fxi = m_doc->fixture(fixtureId);
    if (fxi == nullptr)
        return;
    // (a new mode makes new keys, so does a definition edited)
    m_keyCache.remove(fixtureId);
    const QStringList before = m_valueKeys.take(fixtureId);
    // Parte 2 · 1: a stand-in given its definition (the same channels) keeps
    // its values by channel number, as its scenes do: the attributes of its
    // generic channels say nothing
    const bool standInBack = fxi->isStandIn() == false && m_standIns.remove(fixtureId) &&
                             before.count() == int(fxi->channels());

    bool hasValues = false;
    for (auto it = m_values.cbegin(); it != m_values.cend() && hasValues == false; ++it)
        hasValues = it.key().first == fixtureId;
    bool inFx = false;
    for (const FXScene::Layer &layer : std::as_const(m_fxLayers))
        inFx = inFx || layer.fixtures.contains(fixtureId);
    if (hasValues == false && inFx == false)
    {
        if (m_selection.contains(fixtureId))
        {
            updateHighlight();
            emit channelsChanged();
        }
        return;
    }

    // its values: on the same attributes as before (another mode may have
    // its dimmer on another channel; what it doesn't have any more goes),
    // sent again so that they reach where it is now
    const QStringList keys = keysOf(fxi);
    const bool sameKeys = before.isEmpty() || before == keys || standInBack;
    QMap<quint32, uchar> kept;
    bool changed = false;
    for (auto it = m_values.begin(); it != m_values.end();)
    {
        if (it.key().first != fixtureId)
        {
            ++it;
            continue;
        }
        const quint32 channel = it.key().second;
        int now = sameKeys ? int(channel) : int(keys.indexOf(before.value(int(channel))));
        if (now < 0 || quint32(now) >= fxi->channels() || (sameKeys == false && before.value(int(channel)).isEmpty()))
            now = -1;
        if (now != int(channel))
        {
            // a value somewhere else, or gone: not from its palette any more
            m_paletteRefs.remove(it.key());
            changed = true;
        }
        if (now >= 0)
            kept.insert(quint32(now), it.value());
        m_source->unset(fixtureId, channel);
        it = m_values.erase(it);
    }
    for (auto it = kept.cbegin(); it != kept.cend(); ++it)
    {
        const QPair<quint32, quint32> key(fixtureId, it.key());
        m_values.insert(key, it.value());
        if (m_blind == false && m_fxChannels.contains(key) == false)
            m_source->set(fixtureId, it.key(), it.value());
    }
    if (kept.isEmpty() == false)
        m_valueKeys.insert(fixtureId, keys);

    if (m_selection.contains(fixtureId))
        updateHighlight();
    // the FX find its channels again (valuesChanged syncs them too)
    if (changed)
        emit valuesChanged();
    else
        syncFx();
    emit channelsChanged();
}

void Programmer::slotDocCleared()
{
    m_keyCache.clear();
    m_valueKeys.clear();
    m_standIns.clear();
    m_paletteRefs.clear();
    m_stepIndex = -1;
    m_stepBase.clear();
    m_trailNow.clear();
    m_trailBack.clear();
    m_trailForward.clear();
    // (DMX Total Control: and without groups isolated, nor «Sumar» or
    // «Quitar» left on)
    endIsolation();
    setPickMode(QString());
    setFade(0);
    // a new show starts without highlight
    if (m_highlight)
    {
        m_highlight = false;
        emit highlightChanged();
    }
    m_source->unsetAll();
    m_selection.clear();
    m_values.clear();
    m_fxLayers.clear();
    m_linkGroup = 0;
    m_lastLink = 0;
    m_sharedPlaces.clear();
    syncFx();

    emit selectionChanged();
    emit valuesChanged();
    emit channelsChanged();
    forgetHistory();
}

void Programmer::selectFixtures(const QVariantList &fixtureIds, bool additive)
{
    QList<quint32> next = additive ? m_selection : QList<quint32>();
    for (const QVariant &v : fixtureIds)
    {
        quint32 id = v.toUInt();
        if (m_doc->fixture(id) != nullptr && next.contains(id) == false)
            next.append(id);
    }
    // (nothing changed, as a gesture over those already in it: nobody hears,
    // «Resaltar» and PREV / NEXT stay as they are)
    if (next == m_selection)
        return;
    m_selection = next;

    emit selectionChanged();
    emit channelsChanged();
}

/*********************************************************************
 * Selection and beam tools
 *********************************************************************/

QList<quint32> Programmer::spatialOrder() const
{
    // like reading the 2D plan: rows from the back, each left to right;
    // fixtures without a position follow in patch order. DMX Total Control:
    // the rows cut from the back (PlanOrder): compared two by two, a raked
    // truss made an order the sort couldn't keep (undefined behaviour). With
    // groups isolated, only their fixtures
    if (m_isolated.isEmpty())
        return PlanOrder::readingOrder(m_doc);
    return PlanOrder::readingOrder(m_doc, isolatedList());
}

void Programmer::invertSelection()
{
    QList<quint32> inverted;
    for (quint32 id : spatialOrder())
    {
        if (m_selection.contains(id) == false)
            inverted.append(id);
    }
    m_selection = inverted;

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::selectEvery(int n)
{
    if (n < 2)
        return;

    QList<quint32> base = m_selection.isEmpty() ? spatialOrder() : m_selection;
    QList<quint32> picked;
    for (int i = 0; i < base.count(); i += n)
        picked.append(base.at(i));
    m_selection = picked;

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::shiftSelection(int direction)
{
    QList<quint32> order = spatialOrder();
    if (order.isEmpty() || m_selection.isEmpty())
        return;

    int count = int(order.count());
    QList<quint32> shifted;
    for (quint32 id : std::as_const(m_selection))
    {
        int idx = int(order.indexOf(id));
        if (idx < 0)
            continue;
        quint32 next = order.at(((idx + direction) % count + count) % count);
        if (shifted.contains(next) == false)
            shifted.append(next);
    }
    m_selection = shifted;

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::deselect(const QVariantList &fixtureIds)
{
    bool changed = false;
    for (const QVariant &v : fixtureIds)
        changed = m_selection.removeAll(v.toUInt()) > 0 || changed;
    if (changed == false)
        return;

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::orderSelection(const QString &how)
{
    if (m_selection.isEmpty())
        return;

    QList<quint32> ordered;
    if (how == QLatin1String("reverse"))
    {
        ordered = m_selection;
        std::reverse(ordered.begin(), ordered.end());
    }
    else if (how == QLatin1String("backFront") || how == QLatin1String("frontBack"))
    {
        ordered = PlanOrder::byRows(m_doc, m_selection, how == QLatin1String("backFront"), true);
    }
    else if (how == QLatin1String("leftRight") || how == QLatin1String("rightLeft"))
    {
        ordered = PlanOrder::byColumns(m_doc, m_selection, how == QLatin1String("leftRight"), true);
    }
    else if (how == QLatin1String("outsideIn") || how == QLatin1String("insideOut"))
    {
        ordered = PlanOrder::fromEnds(m_doc, m_selection, how == QLatin1String("outsideIn"));
    }
    else if (how == QLatin1String("number"))
    {
        // (the numbers of the patch, as the FX «By number»: the ones without
        // one after them)
        ordered = m_selection;
        FXScene::sortByNumber(m_doc, ordered);
    }
    else
    {
        return;
    }
    // (already in that order: nobody hears)
    if (ordered == m_selection)
        return;
    m_selection = ordered;

    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::selectPattern(const QString &pattern)
{
    const QList<quint32> base = m_selection.isEmpty() ? spatialOrder() : m_selection;
    const int n = int(base.count());
    QList<quint32> picked;
    if (pattern == QLatin1String("odd") || pattern == QLatin1String("even"))
    {
        for (int i = pattern == QLatin1String("odd") ? 0 : 1; i < n; i += 2)
            picked.append(base.at(i));
    }
    else if (pattern == QLatin1String("firstHalf"))
    {
        picked = base.mid(0, (n + 1) / 2);
    }
    else if (pattern == QLatin1String("secondHalf"))
    {
        picked = base.mid((n + 1) / 2);
    }
    else
    {
        return;
    }
    // (one of one: «Pares» or «Segunda mitad» have nobody to keep, and an
    // empty selection would make the next pattern take the whole rig: the
    // selection stays; already that one: nobody hears)
    if (picked.isEmpty() || picked == m_selection)
        return;
    m_selection = picked;

    emit selectionChanged();
    emit channelsChanged();
}

QString Programmer::pickMode() const
{
    return m_pickMode;
}

void Programmer::setPickMode(const QString &mode)
{
    const QString value = mode == QLatin1String("add") || mode == QLatin1String("remove") ? mode : QString();
    if (value == m_pickMode)
        return;
    m_pickMode = value;
    emit pickModeChanged();
}

// (the one copy: the programmer, the identify of the patch, the show stop)
using FixtureLook::capabilityValue;

void Programmer::setBeam(bool on)
{
    const auto timed = jump(m_fade);
    for (quint32 fxid : std::as_const(m_selection))
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;

        // the dimmers a dimmer level sets (not the flash of a strobe with an
        // aura, the fog of a fogger with LEDs or a lamp control)
        const QList<quint32> dimmers = FXScene::levelDimmerChannels(fxi);
        const bool hasDimmer = dimmers.isEmpty() == false;

        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch == nullptr || ch->controlByte() != QLCChannel::MSB)
                continue;

            if (ch->group() == QLCChannel::Intensity)
            {
                bool isWhiteMix = ch->colour() == QLCChannel::Red || ch->colour() == QLCChannel::Green ||
                                  ch->colour() == QLCChannel::Blue || ch->colour() == QLCChannel::White;
                if (ch->colour() == QLCChannel::NoColour)
                {
                    if (dimmers.contains(c))
                        setValue(fxid, c, on ? 255 : 0);
                }
                else if (hasDimmer == false && isWhiteMix)
                    // without a dimmer, light comes from the colour mix
                    setValue(fxid, c, on ? 255 : 0);
            }
            // (off in a time, the dimmer does it: closing now would cut it)
            else if (ch->group() == QLCChannel::Shutter && (on || m_fadeNow == 0 || hasDimmer == false))
            {
                int value = on ? capabilityValue(ch, QStringList() << "open" << "abierto")
                               : capabilityValue(ch, QStringList() << "closed" << "close" << "cerrado" << "blackout");
                if (value >= 0)
                    setValue(fxid, c, uchar(value));
            }
        }
    }
    notifyValues();
}

void Programmer::beamOn()
{
    setBeam(true);
}

void Programmer::beamOff()
{
    setBeam(false);
}

void Programmer::centreBeam()
{
    const auto timed = jump(m_fade);
    for (quint32 fxid : std::as_const(m_selection))
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;

        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            bool fine = false;
            if (isPositionChannel(ch, nullptr, &fine))
                setValue(fxid, c, fine ? 0 : 128);
        }
    }
    dropAim();
    notifyValues();
}

/** $channelKey is $key on a head: "dimmer 2" for "dimmer" */
static bool isHeadKey(const QString &channelKey, const QString &key)
{
    if (channelKey.length() <= key.length() + 1 || channelKey.startsWith(key + QLatin1Char(' ')) == false)
        return false;
    bool isNumber = false;
    channelKey.mid(key.length() + 1).toInt(&isNumber);
    return isNumber;
}

int Programmer::setChannelFan(const QString &key, int base, int spread, bool fromCentre)
{
    // the fixtures of the selection that have this channel, in selection
    // order; one with it on each of its heads (a bar) sets them all
    QList<QPair<quint32, QList<quint32>>> targets;
    for (quint32 fxid : std::as_const(m_selection))
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;
        const QStringList keys = keysOf(fxi);
        QList<quint32> channels;
        const int exact = int(keys.indexOf(key));
        if (exact >= 0)
        {
            channels.append(quint32(exact));
        }
        else
        {
            for (int c = 0; c < keys.count(); c++)
                if (isHeadKey(keys.at(c), key))
                    channels.append(quint32(c));
        }
        if (channels.isEmpty() == false)
            targets.append(qMakePair(fxid, channels));
    }

    int n = int(targets.count());
    // (DMX Total Control: a protected special effect left out isn't counted)
    int set = 0;
    for (int i = 0; i < n; i++)
    {
        qreal t = n > 1 ? qreal(i) / qreal(n - 1) : 0.0;
        qreal d = fromCentre ? qAbs(2.0 * t - 1.0) : t;
        int value = qBound(0, qRound(base + spread * d), 255);
        bool kept = false;
        for (quint32 c : targets.at(i).second)
            kept = setValue(targets.at(i).first, c, uchar(value)) || kept;
        if (kept)
            set++;
    }
    setLastParam(paramOfKey(key));
    notifyValues();
    return set;
}

QList<QPair<quint32, quint32>> Programmer::fanChannels(const QString &key) const
{
    // (those that setValue() takes: neither a stand-in nor, with others, a
    // protected special effect)
    const bool mixed = selectionMixed();
    QList<QPair<quint32, quint32>> channels;
    for (quint32 fxid : m_selection)
    {
        const Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr || fxi->isDarkOnly() || (mixed && isProtected(fxid)))
            continue;
        const int c = int(keysOf(fxi).indexOf(key));
        int low, high;
        if (c >= 0 && fanRange(fxi->channel(quint32(c)), &low, &high))
            channels.append({ fxid, quint32(c) });
    }
    return channels;
}

bool Programmer::fanHolds(const QString &key) const
{
    auto fan = m_fans.constFind(key);
    if (fan == m_fans.constEnd() || fan->channels.isEmpty() || fan->channels != fanChannels(key))
        return false;
    for (int i = 0; i < fan->channels.count(); i++)
    {
        auto now = m_values.constFind(fan->channels.at(i));
        if (now == m_values.constEnd() || now.value() != fan->written.at(i))
            return false;
    }
    return true;
}

void Programmer::applyFan(ChannelFan &fan)
{
    const int n = int(fan.channels.count());
    fan.written = fan.bases;
    for (int i = 0; i < n; i++)
    {
        // -0.5..0.5 from one end to the other, 1 0 1 in a V, 0..1 from the first
        const qreal t = n > 1 ? qreal(i) / qreal(n - 1) : 0.5;
        const qreal k = fan.mode == QLatin1String("v") ? qAbs(2.0 * t - 1.0)
                      : fan.mode == QLatin1String("first") ? (n > 1 ? t : 0.0) : t - 0.5;
        const QPair<quint32, quint32> &at = fan.channels.at(i);
        int low, high;
        if (fan.amount != 0.0 && fanRange(m_doc->fixture(at.first)->channel(at.second), &low, &high))
            fan.written[i] = uchar(qBound(low, qRound(fan.bases.at(i) + fan.amount * k * (high - low)), high));
        setValue(at.first, at.second, fan.written.at(i));
    }
}

void Programmer::setFan(const QString &key, qreal amount, const QString &mode)
{
    amount = qIsFinite(amount) ? qBound(-1.0, amount, 1.0) : 0.0;
    const bool holds = fanHolds(key);
    ChannelFan &fan = m_fans[key];
    if (mode == QLatin1String("spread") || mode == QLatin1String("v") || mode == QLatin1String("first"))
        fan.mode = mode;
    if (holds == false)
    {
        // no fan to open (a mode chosen first): nothing written
        fan.amount = 0.0;
        fan.channels = amount != 0.0 ? fanChannels(key) : QList<QPair<quint32, quint32>>();
        if (fan.channels.isEmpty())
        {
            emit channelsChanged();
            return;
        }
        // a new fan (or something else changed them since): from what each one has
        fan.bases.clear();
        fan.had.clear();
        for (const QPair<quint32, quint32> &at : std::as_const(fan.channels))
        {
            fan.had.append(m_values.contains(at));
            fan.bases.append(m_values.value(at, m_doc->fixture(at.first)->channel(at.second)->defaultValue()));
        }
    }
    fan.amount = amount;
    applyFan(fan);
    QSet<QPair<quint32, quint32>> none;
    for (int i = 0; amount == 0.0 && i < fan.channels.count(); i++)
        if (fan.had.at(i) == false)
            none.insert(fan.channels.at(i));
    releaseKeys(none);
    setLastParam(paramOfKey(key));
    notifyValues();
}

void Programmer::spreadColor(const QColor &from, const QColor &to, bool rainbow)
{
    // (those that setValue() takes, as fanChannels())
    const bool mixed = selectionMixed();
    QList<quint32> fixtures;
    for (quint32 fxid : m_selection)
    {
        const Fixture *fxi = m_doc->fixture(fxid);
        if (fxi != nullptr && fxi->isDarkOnly() == false && (mixed && isProtected(fxid)) == false &&
            colourMix(fxi, from).isEmpty() == false)
            fixtures.append(fxid);
    }

    const int n = int(fixtures.count());
    for (int i = 0; i < n; i++)
    {
        QColor colour;
        if (rainbow)
        {
            // (the last one, one step before the first again)
            const qreal hue = qMax(0.0f, from.hsvHueF()) + qreal(i) / qreal(n);
            colour = QColor::fromHsvF(float(hue - std::floor(hue)), from.hsvSaturationF(), from.valueF());
        }
        else
        {
            const qreal t = n > 1 ? qreal(i) / qreal(n - 1) : 0.0;
            colour = QColor(qRound(from.red() + (to.red() - from.red()) * t),
                            qRound(from.green() + (to.green() - from.green()) * t),
                            qRound(from.blue() + (to.blue() - from.blue()) * t));
        }
        const QMap<quint32, uchar> values = colourMix(m_doc->fixture(fixtures.at(i)), colour);
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            setValue(fixtures.at(i), it.key(), it.value());
    }
    setLastParam("red");
    notifyValues();
}

bool Programmer::blind() const
{
    return m_blind;
}

void Programmer::setBlind(bool blind)
{
    if (blind == m_blind)
        return;
    m_blind = blind;

    if (m_blind)
    {
        // keep the values, stop sending them
        m_source->unsetAll();
    }
    else
    {
        for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
            if (m_fxChannels.contains(it.key()) == false)
                m_source->set(it.key().first, it.key().second, it.value());
    }
    // blind, the FX don't play either
    syncFx();
    emit blindChanged();
}

QVector<QByteArray> Programmer::previewFrames(int ms)
{
    if (m_previewClock.isValid() == false)
        m_previewClock.start();
    const qint64 now = m_previewClock.elapsed();
    const qint64 since = now - m_previewed;
    m_previewed = now;

    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    // (as the universe leaves what nobody writes: no light)
    auto rest = [&universes](const Fixture *fxi, quint32 channel) -> uchar {
        const QLCChannel *ch = fxi != nullptr ? fxi->channel(channel) : nullptr;
        const int at = fxi != nullptr ? int(fxi->universeAddress() + channel) : 0;
        if (ch == nullptr || at / UNIVERSE_SIZE >= universes.count() ||
            (universes.at(at / UNIVERSE_SIZE)->channelCapabilities(ushort(at % UNIVERSE_SIZE)) & Universe::HTP))
            return 0;
        return ch->defaultValue();
    };
    QHash<QPair<quint32, quint32>, uchar> values = valueHash();
    values.insert(m_fx->previewValues(uint(ms < 0 ? since : ms), [this, &rest](quint32 fixtureId, quint32 channel) {
        return rest(m_doc->fixture(fixtureId), channel);
    }));

    QVector<QByteArray> frames(universes.count(), QByteArray(UNIVERSE_SIZE, char(0)));
    for (const Fixture *fxi : m_doc->fixtures())
    {
        // (never fired from here, nor in the frame: its channels may be
        // somebody else's before the next one)
        if (isProtected(fxi->id()))
            continue;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const int at = int(fxi->universeAddress() + c);
            if (at / UNIVERSE_SIZE < frames.count())
                frames[at / UNIVERSE_SIZE][at % UNIVERSE_SIZE] = char(values.value(qMakePair(fxi->id(), c), rest(fxi, c)));
        }
    }
    for (int u = 0; u < frames.count(); u++)
        frames[u] = universes.at(u)->modified(frames.at(u));
    return frames;
}

QVariantList Programmer::previewStates()
{
    return m_patch != nullptr ? m_patch->statesOf(previewFrames()) : QVariantList();
}

QList<SceneValue> Programmer::sceneValues() const
{
    QList<SceneValue> list;
    for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
        list.append(SceneValue(it.key().first, it.key().second, it.value()));
    return list;
}

void Programmer::loadValues(const QList<SceneValue> &values, const QHash<QPair<quint32, quint32>, int> &refs)
{
    QMap<QPair<quint32, quint32>, uchar> map;
    QList<quint32> fixtures;
    for (const SceneValue &scv : values)
    {
        map.insert(qMakePair(scv.fxi, scv.channel), scv.value);
        if (fixtures.contains(scv.fxi) == false)
            fixtures.append(scv.fxi);
    }
    // (the values that come from palettes still do)
    loadState(map, fixtures, QList<FXScene::Layer>(), refs);
    // a step: a cue loaded before is not what the programmer holds now
    emit lookLoaded();
}

void Programmer::loadState(const QMap<QPair<quint32, quint32>, uchar> &values, const QList<quint32> &fixtures,
                           const QList<FXScene::Layer> &fx, const QHash<QPair<quint32, quint32>, int> &refs, bool others,
                           const QSet<quint32> &held)
{
    m_held = held;
    // DMX Total Control: a look loaded to edit keeps its protected special
    // effects (still never sent): saved again, the scene doesn't lose them
    const QScopedValueRollback<ProtectedRule> rule(m_protectedRule, ProtectedRule::Keep);
    // (Parte 2 · 1: and its stand-ins of several channels)
    const QScopedValueRollback<bool> look(m_lookLoading, true);
    m_source->unsetAll();
    m_values.clear();
    m_valueKeys.clear();
    m_standIns.clear();
    m_paletteRefs.clear();
    m_selection.clear();

    // the FX first, on the fixtures of the show: the values of their
    // channels are then their base, not sent by the source (DMX Total
    // Control: with their link groups; a new one goes past them)
    m_fxLayers.clear();
    m_linkGroup = 0;
    m_lastLink = 0;
    // (DMX Total Control: the places of a look are its own)
    m_sharedPlaces.clear();
    for (FXScene::Layer layer : fx)
    {
        QList<quint32> ids;
        for (quint32 fid : std::as_const(layer.fixtures))
            if (m_doc->fixture(fid) != nullptr && ids.contains(fid) == false)
                ids.append(fid);
        layer.fixtures = ids;
        layer.own = layer.tidyOwn();
        if (layer.fixtures.isEmpty() == false)
            m_fxLayers.append(layer);
    }
    m_fxChannels.clear();
    syncFx();

    for (auto it = values.cbegin(); it != values.cend(); ++it)
        if (m_doc->fixture(it.key().first) != nullptr)
            setValue(it.key().first, it.key().second, it.value());
    for (auto it = refs.cbegin(); it != refs.cend(); ++it)
        if (m_values.contains(it.key()))
            m_paletteRefs.insert(it.key(), it.value());

    // the fixtures in the order given, then the other ones with values or FX
    auto select = [this](quint32 fid) {
        if (m_doc->fixture(fid) != nullptr && m_selection.contains(fid) == false)
            m_selection.append(fid);
    };
    for (quint32 fid : fixtures)
        select(fid);
    for (auto it = m_values.cbegin(); others && it != m_values.cend(); ++it)
        select(it.key().first);
    for (const FXScene::Layer &layer : std::as_const(m_fxLayers))
        for (quint32 fid : others ? layer.fixtures : QList<quint32>())
            select(fid);
    if (m_fxLayers.isEmpty() == false)
        setLastParam(m_fxLayers.first().param);

    emit selectionChanged();
    emit valuesChanged();
    emit channelsChanged();
}

QList<quint32> Programmer::selectionIds() const
{
    return m_selection;
}

QList<quint32> Programmer::valueFixturesInOrder() const
{
    return fixturesInOrder(m_values);
}

QList<quint32> Programmer::fixturesInOrder(const QMap<QPair<quint32, quint32>, uchar> &values) const
{
    // the selected fixtures first, in selection order, then the others
    QList<quint32> withValues;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        if (withValues.contains(it.key().first) == false)
            withValues.append(it.key().first);

    QList<quint32> order;
    for (quint32 fid : m_selection)
        if (withValues.contains(fid))
            order.append(fid);
    for (quint32 fid : withValues)
        if (order.contains(fid) == false)
            order.append(fid);
    return order;
}

/*********************************************************************
 * Live edits: priority, release, reset
 *********************************************************************/

void Programmer::setLivePriority(int priority)
{
    m_source->setPriority(qBound(0, priority, Function::maxPriority()));
    m_fx->setPriority(qBound(0, priority, Function::maxPriority()));
}

void Programmer::setReleaseMode(const QString &mode)
{
    m_releaseMode = mode;
}

void Programmer::slotFunctionStarted(quint32 id)
{
    Function *f = m_doc->function(id);
    if (f == nullptr)
        return;

    // a cuelist: the channels of its first cue, drained before anything else
    if (Cuelist *cuelist = qobject_cast<Cuelist *>(f))
    {
        releaseForCue(cuelist);
        return;
    }

    // (FX alone are edits too: they are released like the values; so is what
    // still leaves in its time, it would cover what starts)
    if (m_releaseMode == "keep" || (m_values.isEmpty() && m_fxLayers.isEmpty() && m_source->isLeaving() == false))
        return;

    if (m_releaseMode == "all")
    {
        // a scene the user triggers resets every edit (not the hidden
        // scenes that play the steps)
        if (f->isVisible())
            releaseAll();
        return;
    }
    releaseUsedBy(id);
}

void Programmer::slotCueStarted(quint32 functionId, quint32 cueUid)
{
    Q_UNUSED(cueUid)

    // a GO inside a running list: functionStarted isn't emitted again
    if (Cuelist *cuelist = qobject_cast<Cuelist *>(m_doc->function(functionId)))
        releaseForCue(cuelist);
}

void Programmer::releaseForCue(Cuelist *cuelist)
{
    // always taken, even with nothing to release: the keys of this GO must
    // not wait for the next one (they would release the edits made since)
    const QSet<QPair<quint32, quint32>> keys = cuelist->takeChangedKeys();
    if (m_releaseMode == "keep" || (m_values.isEmpty() && m_fxLayers.isEmpty() && m_source->isLeaving() == false))
        return;

    if (m_releaseMode == "all")
    {
        if (cuelist->isVisible())
            releaseAll();
        return;
    }
    // the values on the channels the cue changed, and the FX of the programmer
    // there (also the dimmer FX on the fixtures without a dimmer it dims)
    releaseKeys(keys);
    releaseFxOn(keys);
    releaseVirtualDimmerFx(cuelist->playingFx(), &keys);
}

void Programmer::releaseAll()
{
    // (nothing held: nothing to tell)
    if (m_values.isEmpty() && m_fxLayers.isEmpty())
        m_source->unsetAll();
    else
        clear();
}

bool Programmer::releaseKeys(const QSet<QPair<quint32, quint32>> &keys)
{
    bool changed = false;
    for (const QPair<quint32, quint32> &key : keys)
    {
        // (not held either: it may still leave in its time)
        m_source->unset(key.first, key.second);
        changed = m_values.remove(key) > 0 || changed;
    }
    if (changed)
        notifyValues();
    return changed;
}

bool Programmer::releaseFxOn(const QSet<QPair<quint32, quint32>> &keys)
{
    bool fxChanged = false;
    for (FXScene::Layer &layer : m_fxLayers)
    {
        const QStringList params = layer.isPanTilt() ? QStringList({ "pan", "tilt" }) : QStringList({ layer.param });
        for (int i = layer.fixtures.count() - 1; i >= 0; i--)
        {
            const quint32 fid = layer.fixtures.at(i);
            bool on = false;
            for (const QString &param : params)
            {
                // (DMX Total Control: the channels of every head it plays)
                QList<quint32> fines;
                const QList<quint32> channels = FXScene::channelsFor(m_doc->fixture(fid), param, &fines);
                for (int k = 0; k < channels.count(); k++)
                    on = on || keys.contains(qMakePair(fid, channels.at(k))) ||
                         (fines.at(k) != QLCChannel::invalid() && keys.contains(qMakePair(fid, fines.at(k))));
            }
            if (on)
            {
                layer.own.remove(fid);
                layer.fixtures.removeAt(i);
                fxChanged = true;
            }
        }
    }
    if (fxChanged)
    {
        m_fxLayers.erase(std::remove_if(m_fxLayers.begin(), m_fxLayers.end(),
                                        [](const FXScene::Layer &l) { return l.fixtures.isEmpty(); }), m_fxLayers.end());
        syncFx();
    }
    return fxChanged;
}

bool Programmer::releaseVirtualDimmerFx(const QList<FXScene::Layer> &layers,
                                        const QSet<QPair<quint32, quint32>> *changed)
{
    // DMX Total Control: a dimmer FX on fixtures without a dimmer moves their
    // emitters, which releaseFxOn() doesn't see as a dimmer. It takes the
    // dimmer FX of the programmer off them (not their colour values: a
    // dimmer FX only takes the dimmer)
    QList<quint32> virtualDimmed;
    for (const FXScene::Layer &layer : layers)
    {
        if (layer.param != QLatin1String("dimmer"))
            continue;
        for (quint32 fid : layer.fixtures)
        {
            const QList<QPair<quint32, quint32>> emitters = FXScene::virtualDimmerChannels(m_doc->fixture(fid));
            if (emitters.isEmpty() || virtualDimmed.contains(fid))
                continue;
            if (changed != nullptr && changed->contains(qMakePair(fid, emitters.first().first)) == false)
                continue;
            virtualDimmed.append(fid);
        }
    }
    if (virtualDimmed.isEmpty())
        return false;

    const QList<FXScene::Layer> before = m_fxLayers;
    removeFromFx(QStringLiteral("dimmer"), virtualDimmed);
    if (m_fxLayers == before)
        return false;
    syncFx();
    return true;
}

void Programmer::releaseUsedBy(quint32 functionId)
{
    Function *f = m_doc->function(functionId);
    if (f == nullptr)
        return;

    if (Sequence *sequence = qobject_cast<Sequence *>(f))
        f = m_doc->function(sequence->boundSceneID());
    if (f == nullptr)
        return;

    // DMX Total Control: «Fijar»: the ones a movement without a position of
    // its own takes the position of: the held ones stay where they are
    const auto loose = [this](QList<quint32> fixtures) {
        fixtures.removeIf([this](quint32 fid) { return m_held.contains(fid); });
        return fixtures;
    };

    if (Cuelist *cuelist = qobject_cast<Cuelist *>(f))
    {
        // what its GOs changed since the last time (the other channels it
        // holds were taken back by the GOs that set them)
        const QSet<QPair<quint32, quint32>> keys = cuelist->takeChangedKeys();
        releaseKeys(keys);
        releaseFxOn(keys);
        releaseVirtualDimmerFx(cuelist->playingFx(), &keys);
        return;
    }

    if (Scene *scene = qobject_cast<Scene *>(f))
    {
        // exactly the channels of the scene
        QSet<QPair<quint32, quint32>> used;
        for (const SceneValue &scv : scene->values())
            used.insert(qMakePair(scv.fxi, scv.channel));
        releaseKeys(used);
        return;
    }

    if (FXScene *fx = qobject_cast<FXScene *>(f))
    {
        // its base values and the channels of its FX (DMX Total Control: not
        // the position of a held one when it only moves it: it doesn't)
        QSet<QPair<quint32, quint32>> used;
        const QHash<QPair<quint32, quint32>, uchar> values = fx->values();
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            used.insert(it.key());
        for (const FXScene::Layer &layer : fx->layers())
        {
            QStringList params = layer.isPanTilt() ? QStringList({ "pan", "tilt" }) : QStringList({ layer.param });
            for (quint32 fid : layer.fixtures.isEmpty() ? fx->fixtures() : layer.fixtures)
                for (const QString &param : params)
                {
                    // (DMX Total Control: on every head)
                    const auto channels = FXScene::channelsFor(m_doc->fixture(fid), param);
                    const bool stays = m_held.contains(fid) &&
                        std::none_of(channels.cbegin(), channels.cend(), [&](quint32 c) {
                            return values.contains(qMakePair(fid, c)) ||
                                   isPositionChannel(m_doc->fixture(fid)->channel(c)) == false;
                        });
                    for (quint32 c : channels)
                        if (stays == false)
                            used.insert(qMakePair(fid, c));
                }
        }
        // and the FX of the programmer there
        releaseKeys(used);
        releaseFxOn(used);
        // DMX Total Control: and its dimmer FX on fixtures without a dimmer
        // (a layer without fixtures plays on those of the scene)
        QList<FXScene::Layer> layers = fx->layers();
        for (FXScene::Layer &layer : layers)
        {
            if (layer.fixtures.isEmpty())
                layer.fixtures = fx->fixtures();
        }
        releaseVirtualDimmerFx(layers);
        return;
    }

    if (EFX *efx = qobject_cast<EFX *>(f))
    {
        QList<quint32> fixtures;
        for (EFXFixture *ef : efx->fixtures())
            fixtures.append(ef->head().fxi);
        bool dimmer = efx->dimmerControlEnabled();
        const auto lights = [dimmer](const QLCChannel *ch) {
            return dimmer && ch->group() == QLCChannel::Intensity && ch->colour() == QLCChannel::NoColour;
        };
        const auto moves = [](const QLCChannel *ch) {
            return ch->group() == QLCChannel::Pan || ch->group() == QLCChannel::Tilt;
        };
        releaseChannels(fixtures, lights);
        releaseChannels(efx->isRelative() ? loose(fixtures) : fixtures, moves);
    }
    else if (RGBMatrix *matrix = qobject_cast<RGBMatrix *>(f))
    {
        FixtureGroup *group = m_doc->fixtureGroup(matrix->fixtureGroup());
        if (group != nullptr)
        {
            bool dimmer = matrix->dimmerControl();
            releaseChannels(group->fixtureList(), [dimmer](const QLCChannel *ch) {
                return ch->colour() != QLCChannel::NoColour ||
                       (dimmer && ch->group() == QLCChannel::Intensity);
            });
        }
    }
    else if (CurveFX *curve = qobject_cast<CurveFX *>(f))
    {
        const QStringList features = curve->features();
        releaseChannels(curve->fixtures(), [features](const QLCChannel *ch) {
            return features.contains(ch->name().toLower()) && isPositionChannel(ch) == false;
        });
        releaseChannels(curve->isRelative() ? loose(curve->fixtures()) : curve->fixtures(), [features](const QLCChannel *ch) {
            return features.contains(ch->name().toLower()) && isPositionChannel(ch);
        });
    }
}

void Programmer::resetSelected()
{
    const auto timed = jump(m_fade);
    bool changed = false;
    // the FX of the selection stop too
    for (const FXScene::Layer &layer : QList<FXScene::Layer>(m_fxLayers))
        removeFromFx(layer.param, m_selection);
    syncFx();
    for (auto it = m_values.begin(); it != m_values.end();)
    {
        if (m_selection.contains(it.key().first))
        {
            m_source->unset(it.key().first, it.key().second, fadeOf(it.key().first));
            it = m_values.erase(it);
            changed = true;
        }
        else
        {
            ++it;
        }
    }
    if (changed)
        notifyValues();
}

/*********************************************************************
 * Position (XY grid)
 *********************************************************************/

bool Programmer::isPositionChannel(const QLCChannel *ch, bool *pan, bool *fine)
{
    return ch != nullptr && ch->isPosition(pan, fine);
}

void Programmer::setPosition(qreal x, qreal y)
{
    x = qBound(0.0, x, 1.0);
    y = qBound(0.0, y, 1.0);
    // with a fan: the centre moves, the fixtures keep their fan around it
    if (fanHolds() && (m_fanPan != 0.0 || m_fanTilt != 0.0))
    {
        for (quint32 fxid : std::as_const(m_fanFixtures))
            m_fanBases.insert(fxid, QPointF(x, y));
        applyPositionFan();
    }
    else
    {
        setPositionFor(m_selection, x, y);
    }
    setLastParam("pantilt");
}

void Programmer::writePosition(quint32 fixtureId, qreal x, qreal y, bool onlyMoves)
{
    Fixture *fxi = m_doc->fixture(fixtureId);
    if (fxi == nullptr)
        return;
    // (set this way, the heads aim at no point any more)
    dropAim();
    x = qBound(0.0, x, 1.0);
    y = qBound(0.0, y, 1.0);
    // (the fan: an axis that stays where it is isn't written, so it keeps
    // its palette, and one that isn't in the programmer stays out of it)
    bool panMoves = true, tiltMoves = true;
    if (onlyMoves)
    {
        const QVariantMap now = positionFor({ fixtureId });
        panMoves = qAbs(now.value("x").toDouble() - x) > 1e-9;
        tiltMoves = qAbs(now.value("y").toDouble() - y) > 1e-9;
    }
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        bool pan = false, fine = false;
        if (isPositionChannel(fxi->channel(c), &pan, &fine) == false || (pan ? panMoves : tiltMoves) == false)
            continue;
        // 16 bit: the coarse channel and the fine one
        int value = qRound((pan ? x : y) * 65535.0);
        setValue(fixtureId, c, uchar(fine ? value & 0xff : value >> 8));
    }
}

void Programmer::setPositionFor(const QList<quint32> &fixtures, qreal x, qreal y)
{
    // DMX Total Control: these fixtures say whether their protected special
    // effects keep a value (setColorFor)
    const QScopedValueRollback<ProtectedRule> rule(m_protectedRule, hasUnprotected(fixtures) ? ProtectedRule::Skip
                                                                                              : ProtectedRule::Keep);
    for (quint32 fxid : fixtures)
        writePosition(fxid, x, y);
    notifyValues();
}

QList<quint32> Programmer::positionedSelection() const
{
    QList<quint32> fixtures;
    for (quint32 fxid : m_selection)
    {
        if (positionFor({ fxid }).value("available").toBool())
            fixtures.append(fxid);
    }
    return fixtures;
}

bool Programmer::fanHolds() const
{
    // the same fixtures, in the same order, where the fan put them
    if (m_fanFixtures.isEmpty() || m_fanFixtures != positionedSelection())
        return false;
    for (quint32 fxid : m_fanFixtures)
    {
        const QVariantMap now = positionFor({ fxid });
        const QPointF written = m_fanWritten.value(fxid, QPointF(-1, -1));
        if (qAbs(now.value("x").toDouble() - written.x()) > 1e-9 || qAbs(now.value("y").toDouble() - written.y()) > 1e-9)
            return false;
    }
    return true;
}

void Programmer::applyPositionFan()
{
    const int n = int(m_fanFixtures.count());
    for (int i = 0; i < n; i++)
    {
        const quint32 fxid = m_fanFixtures.at(i);
        // where it is in the fan: -1..1 from one end to the other, 1 0 1 in
        // a V, 0..1 from the first one
        const qreal t = n > 1 ? qreal(i) / qreal(n - 1) : 0.5;
        qreal k = 2.0 * t - 1.0;
        if (m_fanMode == QLatin1String("v"))
            k = qAbs(k);
        else if (m_fanMode == QLatin1String("first"))
            k = n > 1 ? t : 0.0;
        const QPointF base = m_fanBases.value(fxid);
        writePosition(fxid, base.x() + m_fanPan * 0.5 * k, base.y() + m_fanTilt * 0.5 * k, true);
        // (what it has now, through its coarse and fine channels)
        const QVariantMap now = positionFor({ fxid });
        m_fanWritten.insert(fxid, QPointF(now.value("x").toDouble(), now.value("y").toDouble()));
    }
    notifyValues();
}

void Programmer::setPositionFan(qreal pan, qreal tilt, const QString &mode)
{
    pan = qIsFinite(pan) ? qBound(-1.0, pan, 1.0) : 0.0;
    tilt = qIsFinite(tilt) ? qBound(-1.0, tilt, 1.0) : 0.0;
    const bool validMode = mode == QLatin1String("spread") || mode == QLatin1String("v") || mode == QLatin1String("first");
    // no fan to open (a mode chosen first): the mode alone, nothing written
    if (pan == 0.0 && tilt == 0.0 && fanHolds() == false)
    {
        if (validMode && mode != m_fanMode)
        {
            m_fanMode = mode;
            emit channelsChanged();
        }
        return;
    }
    // a new fan (or the fixtures moved since): from where each one is now
    if (fanHolds() == false)
    {
        m_fanFixtures = positionedSelection();
        m_fanBases.clear();
        m_fanWritten.clear();
        for (quint32 fxid : std::as_const(m_fanFixtures))
        {
            const QVariantMap now = positionFor({ fxid });
            m_fanBases.insert(fxid, QPointF(now.value("x").toDouble(), now.value("y").toDouble()));
        }
    }
    if (m_fanFixtures.isEmpty())
        return;
    m_fanPan = pan;
    m_fanTilt = tilt;
    if (validMode)
        m_fanMode = mode;
    applyPositionFan();
    setLastParam("pantilt");
}

QVariantMap Programmer::positionFan() const
{
    const bool holds = fanHolds();
    return QVariantMap({ { "pan", holds ? m_fanPan : 0.0 }, { "tilt", holds ? m_fanTilt : 0.0 }, { "mode", m_fanMode } });
}

QVariantMap Programmer::position() const
{
    QVariantMap map = positionFor(m_selection);
    // where each fixture is (the fan shows)
    QVariantList points;
    for (quint32 fxid : positionedSelection())
    {
        const QVariantMap one = positionFor({ fxid });
        points.append(QVariantMap({ { "x", one.value("x") }, { "y", one.value("y") } }));
    }
    map.insert("points", points);
    const QSet<quint32> there = positioned(QSet<quint32>(m_selection.cbegin(), m_selection.cend()), m_values.keys());
    map.insert("canHold", there.isEmpty() == false);
    map.insert("held", there.isEmpty() == false && m_held.contains(there));
    map.insert("someHeld", m_held.intersects(there));
    // (a pan or a tilt without a value: the movements go on there)
    bool whole = true;
    for (quint32 fxid : m_selection)
    {
        const Fixture *fxi = m_doc->fixture(fxid);
        for (quint32 c = 0; fxi != nullptr && whole && c < fxi->channels(); c++)
        {
            bool fine = false;
            whole = isPositionChannel(fxi->channel(c), nullptr, &fine) == false || fine ||
                    m_values.contains(qMakePair(fxid, c));
        }
    }
    map.insert("loose", whole == false);
    // with a fan, the cross is its centre
    if ((m_fanPan != 0.0 || m_fanTilt != 0.0) && fanHolds())
    {
        qreal x = 0.0, y = 0.0;
        for (quint32 fxid : m_fanFixtures)
        {
            x += m_fanBases.value(fxid).x();
            y += m_fanBases.value(fxid).y();
        }
        map.insert("x", x / m_fanFixtures.count());
        map.insert("y", y / m_fanFixtures.count());
    }
    return map;
}

QVariantList Programmer::heldFixtures() const
{
    QVariantList list;
    for (quint32 fid : m_held)
        list.append(fid);
    return list;
}

void Programmer::setPositionHeld(bool held)
{
    const QSet<quint32> there = positioned(QSet<quint32>(m_selection.cbegin(), m_selection.cend()), m_values.keys());
    const QSet<quint32> now = held ? m_held + there : m_held - there;
    if (now == m_held)
        return;
    m_held = now;
    notifyValues();
}

QSet<quint32> Programmer::heldAmong(const QList<QPair<quint32, quint32>> &keys) const
{
    return positioned(m_held, keys);
}

QSet<quint32> Programmer::positioned(const QSet<quint32> &fixtures, const QList<QPair<quint32, quint32>> &keys) const
{
    QSet<quint32> found;
    for (const QPair<quint32, quint32> &key : keys)
    {
        if (fixtures.contains(key.first) == false)
            continue;
        const Fixture *fxi = m_doc->fixture(key.first);
        // (a fine channel left by itself is no place to stay in)
        bool fine = false;
        if (fxi != nullptr && isPositionChannel(fxi->channel(key.second), nullptr, &fine) && fine == false)
            found.insert(key.first);
    }
    return found;
}

QVariantMap Programmer::positionFor(const QList<quint32> &fixtures) const
{
    QVariantMap map;
    map.insert("available", false);
    map.insert("x", 0.5);
    map.insert("y", 0.5);

    for (quint32 fxid : fixtures)
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;
        int pan = -1, tilt = -1, panFine = 0, tiltFine = 0;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            bool isPan = false, fine = false;
            if (isPositionChannel(ch, &isPan, &fine) == false)
                continue;
            auto it = m_values.constFind(qMakePair(fxid, c));
            int value = it != m_values.constEnd() ? int(it.value()) : int(ch->defaultValue());
            if (fine == false)
                (isPan ? pan : tilt) = value;
            else
                (isPan ? panFine : tiltFine) = value;
        }
        if (pan < 0 && tilt < 0)
            continue;
        map.insert("available", true);
        map.insert("x", pan < 0 ? 0.5 : (pan * 256 + panFine) / 65535.0);
        map.insert("y", tilt < 0 ? 0.5 : (tilt * 256 + tiltFine) / 65535.0);
        break;
    }
    return map;
}

/*********************************************************************
 * Snapshots
 *********************************************************************/

bool Programmer::mergeIntoScene(quint32 sceneId)
{
    Scene *scene = qobject_cast<Scene *>(m_doc->function(sceneId));
    if (scene == nullptr || m_values.isEmpty())
        return false;

    for (quint32 fid : valueFixturesInOrder())
        if (scene->fixtures().contains(fid) == false)
            scene->addFixture(fid);
    for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
        scene->setValue(it.key().first, it.key().second, it.value());
    // (what it held stays: a correction of a position doesn't let it go)
    scene->setHeldFixtures(scene->heldFixtures() + heldAmong(m_values.keys()));
    if (m_palettes != nullptr)
    {
        // the edits replace the values of the scene there, palettes included
        QList<QPair<quint32, quint32>> written = m_values.keys();
        m_palettes->mergeSceneRefs(sceneId, paletteRefs(), written);
    }
    // DMX Total Control: a static scene has no FX: they stay in the
    // programmer, and the user may think they were saved
    if (m_fxLayers.isEmpty() == false)
        emit message(tr("The FX are not saved in a static scene: use Record… to keep them"));

    m_doc->setModified();
    return true;
}

int Programmer::snapshotAll(const QString &name, int zoneIndex, int priority)
{
    // the highlight is over everything, and not part of the look: what is
    // under it can't be read, so it goes off first
    if (m_highlight)
        return -1;

    // what leaves the software now, before the grand master (between two
    // frames: while one is made, the dimmers are at zero until they are written)
    QList<SceneValue> values;
    const QList<Universe *> universes = m_doc->inputOutputMap()->claimUniverses();
    for (Universe *universe : universes)
        universe->lockFrames();
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (fxi->universe() >= quint32(universes.count()))
            continue;
        // DMX Total Control: a protected special effect is not part of a
        // look (a CO2 that fires now would be a scene that fires it again)
        if (isProtected(fxi->id()))
            continue;
        Universe *universe = universes.at(int(fxi->universe()));
        QList<SceneValue> fixtureValues;
        bool lit = false;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            uchar value = universe->preGMValue(int(fxi->address() + c));
            fixtureValues.append(SceneValue(fxi->id(), c, value));
            lit = lit || value > 0;
        }
        // fixtures at zero everywhere are not part of the look
        if (lit)
            values.append(fixtureValues);
    }
    for (Universe *universe : universes)
        universe->unlockFrames();
    m_doc->inputOutputMap()->releaseUniverses(false);

    if (values.isEmpty())
        return -1;

    Scene *scene = new Scene(m_doc);
    scene->setName(name.isEmpty() ? tr("Snapshot %1").arg(m_doc->nextFunctionID() + 1) : name);
    if (priority >= 0)
        scene->setPriority(priority);
    for (const SceneValue &scv : std::as_const(values))
    {
        if (scene->fixtures().contains(scv.fxi) == false)
            scene->addFixture(scv.fxi);
        scene->setValue(scv);
    }
    if (m_doc->addFunction(scene) == false)
    {
        delete scene;
        return -1;
    }
    if (Zone *zone = m_zones->zone(zoneIndex))
        zone->addFunction(scene->id());
    return int(scene->id());
}

/*********************************************************************
 * FX
 *********************************************************************/

QString Programmer::paramOfKey(const QString &key) const
{
    for (quint32 fxid : m_selection)
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            if (channelKey(fxid, c) != key)
                continue;
            QString param = FXScene::fixtureParamOf(fxi, c);
            // pan and tilt go together
            if (param == QLatin1String("pan") || param == QLatin1String("tilt"))
                return QStringLiteral("pantilt");
            return param;
        }
    }
    return QString();
}

QString Programmer::lastParam() const
{
    return m_lastParam;
}

void Programmer::setLastParam(const QString &param)
{
    if (param.isEmpty() || param == m_lastParam)
        return;
    m_lastParam = param;
    emit lastParamChanged();
}

QVariantList Programmer::fxParams() const
{
    QVariantList list;
    QStringList keys;
    bool pan = false, tilt = false;
    // DMX Total Control: a fixture without a dimmer that a dimmer FX dims
    bool virtualDimmer = false;
    // the dimmers that are not the master of their fixture (an FX by name)
    QStringList otherDimmers;

    for (quint32 fxid : m_selection)
    {
        Fixture *fxi = m_doc->fixture(fxid);
        // (Parte 2 · 1: no FX plays on a stand-in of several channels)
        if (fxi == nullptr || fxi->isDarkOnly())
            continue;
        virtualDimmer = virtualDimmer || FXScene::virtualDimmerChannels(fxi).isEmpty() == false;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            // (a dimmer that is not the master is an FX of its own, by name)
            QString param = FXScene::fixtureParamOf(fxi, c);
            if (param.isEmpty() || keys.contains(param))
                continue;
            keys.append(param);
            pan = pan || param == QLatin1String("pan");
            tilt = tilt || param == QLatin1String("tilt");

            // the name of the channel the FX moves (the master dimmer of a
            // fixture with several, not the first one)
            const quint32 moved = FXScene::channelFor(fxi, param);
            if (moved != QLCChannel::invalid() && fxi->channel(moved) != nullptr)
                ch = fxi->channel(moved);

            QVariantMap info;
            info.insert("key", param);
            info.insert("name", ch->name());
            info.insert("group", QLCChannel::groupToString(ch->group()));
            info.insert("colour", ch->colour() == QLCChannel::NoColour ? QString() : QColor(QRgb(ch->colour())).name());
            info.insert("active", fxLayerFor(param, false) >= 0);
            if (param != FXScene::paramOf(fxi->channel(c)))
                otherDimmers.append(param);
            list.append(info);
        }
    }

    // the dimmer before the other dimmers of the fixture (the flash intensity
    // of a strobe comes first in its channels), so it is the one shown first
    int dimmerAt = -1, firstOther = -1;
    for (int i = 0; i < list.count(); i++)
    {
        const QString key = list.at(i).toMap().value("key").toString();
        if (key == QLatin1String("dimmer"))
            dimmerAt = i;
        else if (firstOther < 0 && otherDimmers.contains(key))
            firstOther = i;
    }
    if (dimmerAt > firstOther && firstOther >= 0)
        list.move(dimmerAt, firstOther);

    // DMX Total Control: the dimmer of the ones without one, first after pan/tilt
    if (virtualDimmer && keys.contains(QStringLiteral("dimmer")) == false)
    {
        QVariantMap info;
        info.insert("key", "dimmer");
        info.insert("name", QString());
        info.insert("group", QLCChannel::groupToString(QLCChannel::Intensity));
        info.insert("colour", QString());
        info.insert("active", fxLayerFor("dimmer", false) >= 0);
        info.insert("virtual", true);
        list.prepend(info);
    }

    if (pan && tilt)
    {
        QVariantMap info;
        info.insert("key", "pantilt");
        info.insert("name", QString());
        info.insert("group", QLCChannel::groupToString(QLCChannel::Pan));
        info.insert("colour", QString());
        info.insert("active", fxLayerFor("pantilt", false) >= 0);
        list.prepend(info);
    }
    return list;
}

QList<quint32> Programmer::selectionWith(const QString &param) const
{
    QList<quint32> list;
    for (quint32 fid : m_selection)
    {
        // DMX Total Control: a dimmer FX also dims the colour of the fixtures
        // without a dimmer. An FX never plays on a protected special effect
        if (FXScene::hasParam(m_doc->fixture(fid), param) && isProtected(fid) == false)
            list.append(fid);
    }
    return list;
}

int Programmer::protectedWith(const QString &param) const
{
    int count = 0;
    for (quint32 fid : m_selection)
        if (isProtected(fid) && FXScene::hasParam(m_doc->fixture(fid), param))
            count++;
    return count;
}

void Programmer::tellLeftOut(int count)
{
    if (count > 0)
        emit message(tr("%n protected special effect(s) left out of the FX", "", count));
}

int Programmer::fxLayerFor(const QString &param, bool exact) const
{
    // the selected fixtures that have the parameter
    const QList<quint32> with = selectionWith(param);
    if (with.isEmpty())
        return -1;
    const QSet<quint32> selection(with.cbegin(), with.cend());
    int partial = -1;
    for (int i = 0; i < m_fxLayers.count(); i++)
    {
        const FXScene::Layer &layer = m_fxLayers.at(i);
        if (layer.param != param)
            continue;
        const QSet<quint32> fixtures(layer.fixtures.cbegin(), layer.fixtures.cend());
        if (fixtures == selection)
            return i;
        if (partial < 0 && fixtures.intersects(selection))
            partial = i;
    }
    return exact ? -1 : partial;
}

QList<int> Programmer::fxLayersFor(const QString &param) const
{
    QList<int> indexes;
    const QList<quint32> with = selectionWith(param);
    const QSet<quint32> selection(with.cbegin(), with.cend());
    for (int i = 0; i < m_fxLayers.count() && selection.isEmpty() == false; i++)
    {
        const FXScene::Layer &layer = m_fxLayers.at(i);
        if (layer.param == param && QSet<quint32>(layer.fixtures.cbegin(), layer.fixtures.cend()).intersects(selection))
            indexes.append(i);
    }
    return indexes;
}

int Programmer::newLinkGroup()
{
    m_lastLink = FxTools::newLink(m_fxLayers, m_lastLink);
    return m_lastLink;
}

void Programmer::linkFx(const QList<int> &indexes)
{
    if (indexes.isEmpty())
        return;
    auto alive = [this](int group) {
        for (const FXScene::Layer &layer : std::as_const(m_fxLayers))
            if (layer.link == group)
                return true;
        return false;
    };
    // the group of one of them, else of another FX on the selected
    // fixtures, else the one linked last (an FX on other fixtures), else a new one
    int group = 0;
    for (int i : indexes)
        if (group == 0 && m_fxLayers.at(i).link > 0)
            group = m_fxLayers.at(i).link;
    for (int i = 0; i < m_fxLayers.count() && group == 0; i++)
    {
        const FXScene::Layer &layer = m_fxLayers.at(i);
        if (layer.link == 0 || indexes.contains(i))
            continue;
        for (quint32 fid : layer.fixtures)
            if (m_selection.contains(fid))
                group = layer.link;
    }
    if (group == 0 && m_linkGroup > 0 && alive(m_linkGroup))
        group = m_linkGroup;
    if (group == 0)
        group = newLinkGroup();

    // the ones that join take the timing of the group: of an FX in it
    // already, else of the first of them
    int source = -1;
    for (int i = 0; i < m_fxLayers.count() && source < 0; i++)
        if (m_fxLayers.at(i).link == group)
            source = i;
    if (source < 0)
        source = indexes.first();
    QVariantMap timing;
    const QVariantMap theirs = FxTools::layerToMap(m_fxLayers.at(source));
    for (const QString &key : FxTools::timingKeys())
        timing.insert(key, theirs.value(key));
    for (int i : indexes)
    {
        if (m_fxLayers.at(i).link == group)
            continue;
        // (DMX Total Control: the places of the group it shared them with
        // stay there; the one it joins may give it others: sharePlaces)
        const bool shared = m_sharedPlaces.contains(m_fxLayers.at(i).link);
        m_fxLayers[i] = FxTools::layerFromMap(timing, m_fxLayers.at(i));
        if (shared)
            m_fxLayers[i].spread.clear();
        m_fxLayers[i].link = group;
    }
    m_linkGroup = group;
}

void Programmer::removeFromFx(const QString &param, const QList<quint32> &fixtures)
{
    for (FXScene::Layer &layer : m_fxLayers)
    {
        if (layer.param != param)
            continue;
        for (quint32 fid : fixtures)
        {
            layer.fixtures.removeAll(fid);
            layer.own.remove(fid);
        }
    }
    m_fxLayers.erase(std::remove_if(m_fxLayers.begin(), m_fxLayers.end(),
                                    [](const FXScene::Layer &l) { return l.fixtures.isEmpty(); }), m_fxLayers.end());
}

void Programmer::removeFromOverlapping(const QString &param, const QList<quint32> &fixtures)
{
    // (the engine plays a channel with the first FX on it: the other one
    // went on in «FX en marcha» doing nothing)
    QStringList others;
    if (param == QLatin1String("pantilt"))
        others = { QStringLiteral("pan"), QStringLiteral("tilt") };
    else if (param == QLatin1String("pan") || param == QLatin1String("tilt"))
        others = { QStringLiteral("pantilt") };
    for (const QString &other : std::as_const(others))
        removeFromFx(other, fixtures);
}

FXScene *Programmer::fxScene() const
{
    return m_fx;
}

QVariantList Programmer::fxLayers() const
{
    QVariantList list;
    // (the values, copied once and only for an auto virtual dimmer: this is
    // read at every change of a value)
    QHash<QPair<quint32, quint32>, uchar> values;
    bool valuesRead = false;
    for (int i = 0; i < m_fxLayers.count(); i++)
    {
        const FXScene::Layer &layer = m_fxLayers.at(i);
        QVariantMap map = FxTools::layerToMap(layer);
        map.insert("index", i);
        map.insert("count", layer.fixtures.count());
        // DMX Total Control: the shape their own way, apart from the shift and the delay
        map.insert("ownCount", FxTools::ownShapeCount(layer));
        map.insert("offsetCount", FxTools::offsetCount(layer));
        // DMX Total Control: the fixtures without a dimmer it dims
        if (valuesRead == false && autoVirtualDimmer(layer))
        {
            values = valueHash();
            valuesRead = true;
        }
        map.insert(FxTools::virtualDimmer(m_doc, layer, layer.fixtures, values));
        list.append(map);
    }
    return list;
}

QList<FXScene::Layer> Programmer::fxLayerList() const
{
    return m_fxLayers;
}

QList<FXScene::Layer> Programmer::fxLayersByParam(bool *otherTiming) const
{
    // (DMX Total Control: the FX scenes of «Este show» go the same way)
    return FxTools::layersByParam(m_doc, m_fxLayers, otherTiming);
}

QVariantMap Programmer::fxOf(const QString &param) const
{
    int index = fxLayerFor(param, false);
    FXScene::Layer layer = index >= 0 ? m_fxLayers.at(index) : FxTools::defaultLayer(param);
    QVariantMap map = FxTools::layerToMap(layer);
    const QList<quint32> with = selectionWith(param);
    // DMX Total Control: the FX the selection is on (the first one is shown)
    const QList<int> spans = fxLayersFor(param);
    int ownSelected = 0, offsetSelected = 0;
    bool partial = false, mirror = false, linked = spans.isEmpty() == false;
    QVariantList rows;
    // DMX Total Control: what the selected fixtures do, to say what they don't share
    QList<FXScene::Shape> shapes;
    for (int i : spans)
    {
        const FXScene::Layer &each = m_fxLayers.at(i);
        const QMap<quint32, FXScene::Own> own = each.tidyOwn();
        for (quint32 fid : with)
        {
            if (each.fixtures.contains(fid) == false)
                continue;
            shapes.append(each.shapeOf(fid));
            // DMX Total Control: a shift or a delay alone is not "their own way"
            if (own.value(fid).hasShape())
                ownSelected++;
            if (own.value(fid).hasOffset())
                offsetSelected++;
        }
        // DMX Total Control: its fixtures, with their shift and delay
        rows.append(FxTools::fixtureRows(m_doc, each, each.fixtures, with));
        // the ones on one side go the other way round: they follow the wave of
        // their twins (DMX Total Control: said when it looks a mirror: not
        // backwards on an eight)
        mirror = mirror || FxTools::showsMirror(each, FXScene::orderedFixtures(each, each.fixtures, m_doc));
        // the FX has fixtures that are not selected: the shape changes only on the selected ones
        for (quint32 fid : each.fixtures)
            partial = partial || with.contains(fid) == false;
        linked = linked && each.isLinked();
    }
    if (index >= 0)
    {
        // what the first selected fixture of the FX does (its own way included)
        quint32 first = Fixture::invalidId();
        for (quint32 fid : with)
            if (first == Fixture::invalidId() && layer.fixtures.contains(fid))
                first = fid;
        const FXScene::Shape shape = layer.shapeOf(first);
        map.insert("mode", shape.mode);
        map.insert("figure", shape.figure);
        map.insert("swing", shape.swing);
        map.insert("swingTilt", shape.swingTilt);
        map.insert("phase", shape.phase);
        map.insert("rotate", shape.rotate);
        map.insert("panInvert", shape.panInvert);
        map.insert("tiltInvert", shape.tiltInvert);
        map.insert("reverse", shape.reverse);
        map.insert("ownCount", FxTools::ownShapeCount(layer));
        map.insert("offsetCount", FxTools::offsetCount(layer));
        map.insert("mirror", mirror);
        map.insert("linked", linked);
        // DMX Total Control: the controls the selected fixtures don't share
        // (they showed the first one's: on or off by the order of the
        // selection), and the timing of the FX it spans that they don't share
        // (a step set the first one's value on all of them, unseen)
        QVariantMap mixed = FxTools::mixedKeys(shapes);
        if (spans.count() > 1)
        {
            QList<FXScene::Layer> spanned;
            for (int i : spans)
                spanned.append(m_fxLayers.at(i));
            mixed.insert(FxTools::mixedTiming(spanned));
        }
        map.insert("mixed", mixed);
    }
    // DMX Total Control: the fixtures without a dimmer it dims (or would dim)
    // and the level it dims them from
    map.insert(FxTools::virtualDimmer(m_doc, layer, index >= 0 ? layer.fixtures : with,
                                      autoVirtualDimmer(layer) ? valueHash() : QHash<QPair<quint32, quint32>, uchar>()));
    // DMX Total Control: linked to an FX a change here doesn't reach (its
    // mode would go apart from it: the timing chips)
    bool linkedOthers = false;
    for (int i : spans)
        for (int j = 0; j < m_fxLayers.count() && linkedOthers == false; j++)
            linkedOthers = m_fxLayers.at(i).link > 0 && spans.contains(j) == false &&
                           m_fxLayers.at(j).link == m_fxLayers.at(i).link;
    map.insert("linkedOthers", linkedOthers);
    map.insert("active", index >= 0);
    map.insert("exact", fxLayerFor(param, true) >= 0);
    map.insert("partial", partial);
    map.insert("ownSelected", ownSelected);
    map.insert("offsetSelected", offsetSelected);
    map.insert("rows", rows);
    map.insert("count", with.count());
    map.insert("sets", fxSets(param));
    map.insert("spans", spans.count());
    return map;
}

int Programmer::fxSets(const QString &param) const
{
    int index = fxLayerFor(param, false);
    FXScene::Layer layer = index >= 0 ? m_fxLayers.at(index) : FxTools::defaultLayer(param);
    int sets = 1;
    FXScene::groupSets(m_doc, FXScene::orderedFixtures(layer, selectionWith(param), m_doc), layer.grouping, layer.groupSize, &sets);
    return sets;
}

void Programmer::setFx(const QString &param, const QVariantMap &props)
{
    const QList<quint32> with = selectionWith(param);
    if (param.isEmpty())
        return;
    // DMX Total Control: the protected special effects of the selection stay
    // out of it (said when the FX starts or takes fixtures: not at each change)
    const int leftOut = protectedWith(param);
    if (with.isEmpty())
    {
        tellLeftOut(leftOut);
        return;
    }

    // DMX Total Control: the selected fixtures that come into an FX of the
    // parameter leave the FX that move the same channels (Pan / tilt against
    // Pan or Tilt): the last one takes them
    QList<quint32> entering;
    for (quint32 fid : with)
    {
        bool inFx = false;
        for (const FXScene::Layer &layer : std::as_const(m_fxLayers))
            inFx = inFx || (layer.param == param && layer.fixtures.contains(fid));
        if (inFx == false)
            entering.append(fid);
    }
    removeFromOverlapping(param, entering);

    // DMX Total Control: the FX of the parameter the selection is on. Each one
    // stays what it is (its wave, its mirror): a change goes to each of them,
    // and «Merge into one FX» makes one of them (mergeFx)
    QList<int> indexes = fxLayersFor(param);
    if (indexes.isEmpty())
    {
        // a new FX on the selection
        FXScene::Layer layer = FxTools::defaultLayer(param);
        layer.fixtures = with;
        m_fxLayers.append(layer);
        indexes = { int(m_fxLayers.count()) - 1 };
        tellLeftOut(leftOut);
    }
    else
    {
        // the selected fixtures in none of them join the first one
        const int first = fxLayerFor(param, false);
        QList<quint32> joined;
        for (quint32 fid : with)
        {
            bool inFx = false;
            for (int i : std::as_const(indexes))
                inFx = inFx || m_fxLayers.at(i).fixtures.contains(fid);
            if (inFx == false)
                joined.append(fid);
        }
        if (joined.isEmpty() == false)
        {
            tellLeftOut(leftOut);
            // DMX Total Control: each one in its place by number (it went last,
            // so the wave and the mirror changed with the history of the edits)
            QList<quint32> &fixtures = m_fxLayers[first].fixtures;
            for (quint32 fid : std::as_const(joined))
                fixtures.insert(FXScene::placeByNumber(m_doc, fixtures, fid), fid);
        }
    }

    QVariantMap changes = props;
    changes.remove("param");
    changes.remove("fixtures");
    // DMX Total Control: the link goes apart (linkFx), and ½ or ×2 on each
    // FX from its own speed
    const bool linking = changes.contains("linked");
    const bool link = changes.take("linked").toBool();
    changes.remove("link");
    const qreal bpmScale = changes.take("bpmScale").toDouble();
    // the speed, the timing and the link are the whole FX's; the shape, the
    // size and the direction are of the selected fixtures, for all of them
    // when they are all selected
    QVariantMap shape;
    for (const QString &key : FxTools::ownKeys())
        if (changes.contains(key))
            shape.insert(key, changes.take(key));
    for (int index : std::as_const(indexes))
    {
        FXScene::Layer &layer = m_fxLayers[index];
        QVariantMap timing = changes;
        if (bpmScale > 0 && timing.contains("bpm"))
            timing.insert("bpm", bpmScale < 1 ? qMax(0.5, layer.bpm * bpmScale) : qMin(360.0, qMax(1.0, layer.bpm * bpmScale)));
        layer = FxTools::layerFromMap(timing, layer);
        bool all = true;
        for (quint32 fid : std::as_const(layer.fixtures))
            all = all && with.contains(fid);
        if (all)
        {
            layer = FxTools::layerFromMap(shape, layer);
            FxTools::clearOwn(layer, shape.keys());
        }
        else
        {
            FxTools::setOwn(layer, with, shape);
        }
    }

    if (linking && link)
    {
        linkFx(indexes);
    }
    else if (linking)
    {
        for (int index : std::as_const(indexes))
        {
            FXScene::Layer &layer = m_fxLayers[index];
            // (DMX Total Control: the places it shared were its link
            // group's: on its own it goes over its own fixtures)
            if (m_sharedPlaces.contains(layer.link))
                layer.spread.clear();
            layer.link = 0;
        }
    }

    // linked FX share the speed and the timing: the ones of their link group
    QList<int> groups;
    for (int index : std::as_const(indexes))
    {
        const int group = m_fxLayers.at(index).link;
        if (group <= 0 || groups.contains(group))
            continue;
        groups.append(group);
        QVariantMap timing;
        const QVariantMap now = FxTools::layerToMap(m_fxLayers.at(index));
        for (const QString &key : FxTools::timingKeys())
            if (changes.contains(key))
                timing.insert(key, now.value(key));
        for (int i = 0; i < m_fxLayers.count() && timing.isEmpty() == false; i++)
            if (i != index && m_fxLayers.at(i).link == group)
                m_fxLayers[i] = FxTools::layerFromMap(timing, m_fxLayers.at(i));
    }

    setLastParam(param);
    syncFx();
}

void Programmer::mergeFx(const QString &param)
{
    const int index = fxLayerFor(param, false);
    if (index < 0)
        return;
    // the selected fixtures that are not on it join it. The ones of another
    // FX of the parameter keep what they did there as their own
    const QList<quint32> with = selectionWith(param);
    QList<quint32> joined;
    for (quint32 fid : with)
        if (m_fxLayers.at(index).fixtures.contains(fid) == false)
            joined.append(fid);
    if (joined.isEmpty())
        return;
    for (quint32 fid : std::as_const(joined))
    {
        for (int i = 0; i < m_fxLayers.count(); i++)
        {
            FXScene::Layer &other = m_fxLayers[i];
            if (i == index || other.param != param || other.fixtures.contains(fid) == false)
                continue;
            // (DMX Total Control: its shift and its delay too)
            m_fxLayers[index].own.insert(fid, FxTools::shapeAsOwn(other.shapeOf(fid)));
            other.fixtures.removeAll(fid);
            other.own.remove(fid);
        }
        // (DMX Total Control: in its place by number)
        QList<quint32> &fixtures = m_fxLayers[index].fixtures;
        fixtures.insert(FXScene::placeByNumber(m_doc, fixtures, fid), fid);
    }
    m_fxLayers[index].own = m_fxLayers.at(index).tidyOwn();
    // the FX left without fixtures go
    m_fxLayers.erase(std::remove_if(m_fxLayers.begin(), m_fxLayers.end(),
                                    [](const FXScene::Layer &l) { return l.fixtures.isEmpty(); }), m_fxLayers.end());
    setLastParam(param);
    syncFx();
}

void Programmer::sortFxByNumber(const QString &param)
{
    // DMX Total Control: the fixtures of each FX the selection is on (and the
    // places it keeps for the ones that left it) by number
    bool changed = false;
    auto sortLayer = [this, &changed](FXScene::Layer &layer) {
        const QList<quint32> fixtures = layer.fixtures, spread = layer.spread;
        FXScene::sortByNumber(m_doc, layer.fixtures);
        FXScene::sortByNumber(m_doc, layer.spread);
        changed = changed || layer.fixtures != fixtures || layer.spread != spread;
    };
    QList<int> groups;
    for (int index : fxLayersFor(param))
    {
        sortLayer(m_fxLayers[index]);
        // DMX Total Control: the FX that share their places (a macro on RGB
        // pars and CMY heads) go by number together: sharePlaces would put
        // the old places back from the first one of them
        const int group = m_fxLayers.at(index).link;
        if (m_sharedPlaces.contains(group) && groups.contains(group) == false)
            groups.append(group);
    }
    for (int i = 0; i < m_fxLayers.count() && groups.isEmpty() == false; i++)
        if (groups.contains(m_fxLayers.at(i).link))
            sortLayer(m_fxLayers[i]);
    if (changed)
        syncFx();
}

void Programmer::stopFx(const QString &param)
{
    const QList<int> indexes = fxLayersFor(param);
    if (indexes.isEmpty())
        return;

    // DMX Total Control: the selected fixtures leave the FX of the parameter
    // and every FX of their link groups (on other parameters, on other
    // fixtures); an FX not linked to them keeps them
    QList<int> groups;
    for (int i : indexes)
        if (m_fxLayers.at(i).link > 0)
            groups.append(m_fxLayers.at(i).link);
    for (int i = 0; i < m_fxLayers.count(); i++)
    {
        FXScene::Layer &layer = m_fxLayers[i];
        if (indexes.contains(i) == false && groups.contains(layer.link) == false)
            continue;
        for (quint32 fid : std::as_const(m_selection))
        {
            layer.fixtures.removeAll(fid);
            layer.own.remove(fid);
        }
    }
    m_fxLayers.erase(std::remove_if(m_fxLayers.begin(), m_fxLayers.end(),
                                    [](const FXScene::Layer &l) { return l.fixtures.isEmpty(); }), m_fxLayers.end());
    syncFx();
}

void Programmer::stopFxAt(int index)
{
    if (index < 0 || index >= m_fxLayers.count())
        return;
    // DMX Total Control: the whole FX and its link group, whatever is selected
    const int group = m_fxLayers.at(index).link;
    for (int i = int(m_fxLayers.count()) - 1; i >= 0; i--)
        if (i == index || (group > 0 && m_fxLayers.at(i).link == group))
            m_fxLayers.removeAt(i);
    syncFx();
}

void Programmer::resetFxOwn(const QString &param)
{
    // DMX Total Control: in each FX the selection is on
    const QList<FXScene::Layer> before = m_fxLayers;
    for (int index : fxLayersFor(param))
        FxTools::clearOwn(m_fxLayers[index], FxTools::ownKeys(), selectionWith(param));
    if (m_fxLayers != before)
        syncFx();
}

void Programmer::setFxOffset(const QString &param, quint32 fixtureId, const QString &key, int value)
{
    // the FX the selection is on that has the fixture (DMX Total Control: of
    // all of them)
    if (FxTools::offsetKeys().contains(key) == false)
        return;
    for (int index : fxLayersFor(param))
    {
        FXScene::Layer &layer = m_fxLayers[index];
        if (layer.fixtures.contains(fixtureId) == false)
            continue;
        const QMap<quint32, FXScene::Own> before = layer.tidyOwn();
        FxTools::setOffset(layer, { fixtureId }, key, value);
        if (layer.own != before)
            syncFx();
        return;
    }
}

void Programmer::fanFxOffset(const QString &param, const QString &key, int last)
{
    if (FxTools::offsetKeys().contains(key) == false)
        return;
    // its selected fixtures, in the order of the effect (DMX Total Control:
    // in each FX the selection is on)
    const QList<quint32> with = selectionWith(param);
    const QList<FXScene::Layer> before = m_fxLayers;
    for (int index : fxLayersFor(param))
    {
        FXScene::Layer &layer = m_fxLayers[index];
        const QList<quint32> ordered = FXScene::orderedFixtures(layer, layer.fixtures, m_doc);
        QList<quint32> order;
        for (quint32 fid : ordered)
            if (with.contains(fid))
                order.append(fid);
        FxTools::fanOffset(layer, order, key, last);
    }
    if (m_fxLayers != before)
        syncFx();
}

void Programmer::clearFxOffsets(const QString &param)
{
    const QList<FXScene::Layer> before = m_fxLayers;
    for (int index : fxLayersFor(param))
        FxTools::clearOwn(m_fxLayers[index], FxTools::offsetKeys(), selectionWith(param));
    if (m_fxLayers != before)
        syncFx();
}

void Programmer::stopAllFx()
{
    if (m_fxLayers.isEmpty())
        return;
    m_fxLayers.clear();
    syncFx();
}

void Programmer::selectFx(int index)
{
    if (index < 0 || index >= m_fxLayers.count())
        return;
    QList<quint32> fixtures;
    for (quint32 fid : m_fxLayers.at(index).fixtures)
        if (m_doc->fixture(fid) != nullptr)
            fixtures.append(fid);
    m_selection = fixtures;
    m_lastParam = m_fxLayers.at(index).param;
    emit selectionChanged();
    emit channelsChanged();
    emit lastParamChanged();
}

QVariantList Programmer::fxPreview(const QString &param, qreal cyclePos) const
{
    return fxPreviewAt(param, cyclePos, false);
}

QVariantList Programmer::fxLivePreview(const QString &param, qreal cyclePos) const
{
    return fxPreviewAt(param, cyclePos, true);
}

QVariantList Programmer::fxPreviewAt(const QString &param, qreal cyclePos, bool live) const
{
    // DMX Total Control: the FX the selection is on that go on the clock of
    // the first one (its link group), one after the other
    const QList<int> indexes = fxLayersFor(param);
    const int index = fxLayerFor(param, false);
    QVariantList list;
    for (int i : indexes)
    {
        if (i != index && (m_fxLayers.at(i).link == 0 || m_fxLayers.at(i).link != m_fxLayers.at(index).link))
            continue;
        // (DMX Total Control: the FX scene doesn't have the ones of only
        // protected special effects: they don't play)
        const int played = m_fxPlayIndex.value(i, -1);
        if (played >= 0)
            list.append(live ? m_fx->livePreviewLayer(played, cyclePos) : m_fx->previewLayer(played, cyclePos));
    }
    return list;
}

/** DMX Total Control: whether an FX of $mode only lowers the light (below
 *  its base all the time: «Dip chase») */
static bool lowersOnly(int mode)
{
    for (int k = 0; k < 64; k++)
        if (FXScene::modeValue(mode, k / 64.0) > 0.0)
            return false;
    return true;
}

/** DMX Total Control (FX ola B): whether it never lowers it (above its base
 *  all the time: «Chase») */
static bool raisesOnly(int mode)
{
    for (int k = 0; k < 64; k++)
        if (FXScene::modeValue(mode, k / 64.0) < 0.0)
            return false;
    return true;
}

int Programmer::applyFxMacro(const QList<FXScene::Layer> &layers, const QMap<QString, int> &bases,
                             const QList<QList<FxTools::FixtureLook>> &looks, bool factory, const QString &category,
                             bool onTop)
{
    if (m_selection.isEmpty())
        return 0;

    static const QStringList rgb = { "red", "green", "blue" }, cmy = { "cyan", "magenta", "yellow" };
    // DMX Total Control: a layer linked to a pan/tilt layer of a macro of the
    // factory goes only on the fixtures that move («Tilt and light»): the
    // same places, so its light stays at the top of each one's tilt (one of
    // the user keeps the fixtures each FX had)
    QSet<int> movingLinks;
    // DMX Total Control: a link group with a colour in red, green and blue
    // and again in cyan, magenta and yellow («Rainbow», «White flash chase»,
    // a copy of them in «Mine»): an RGB fixture takes the first, a CMY head
    // the second. The cyan LED of a fixture with red, green and blue stays
    // out (it would wash the colours in cyan); FX not linked so stay as saved
    QSet<int> rgbLinks, cmyLinks;
    // DMX Total Control: what it moves (pan/tilt is the pan and the tilt)
    QSet<QString> moved;
    for (const FXScene::Layer &l : layers)
    {
        if (factory && l.link > 0 && l.isPanTilt())
            movingLinks.insert(l.link);
        if (l.link > 0 && rgb.contains(l.param))
            rgbLinks.insert(l.link);
        if (l.link > 0 && cmy.contains(l.param))
            cmyLinks.insert(l.link);
        if (l.isPanTilt())
            moved.unite({ "pan", "tilt", "pantilt" });
        else
            moved.insert(l.param);
    }
    const QSet<int> bothLinks = rgbLinks & cmyLinks;
    auto cmyOff = [this, &bothLinks](quint32 fid, const FXScene::Layer &layer) {
        if (bothLinks.contains(layer.link) == false || cmy.contains(layer.param) == false)
            return false;
        // (a CMY head with a red LED alone keeps its cyan, magenta and yellow)
        const Fixture *fxi = m_doc->fixture(fid);
        for (const QString &colour : rgb)
            if (FXScene::hasParam(fxi, colour) == false)
                return false;
        return true;
    };

    // the selected fixtures of each layer that have its parameter (DMX Total
    // Control: a dimmer FX also on the ones without a dimmer; never on a
    // protected special effect)
    QList<QList<quint32>> chosen;
    // DMX Total Control: the protected special effects it leaves out
    QSet<quint32> leftOut;
    // DMX Total Control: the fixtures it keeps out of a layer they have the
    // parameter of (a light that doesn't move): its base stays off them too
    QSet<QPair<quint32, QString>> keptOut;
    bool goesOn = false;
    for (const FXScene::Layer &layer : layers)
    {
        QList<quint32> fixtures;
        for (quint32 fid : m_selection)
        {
            const Fixture *fxi = m_doc->fixture(fid);
            if (FXScene::hasParam(fxi, layer.param) == false)
                continue;
            if (isProtected(fid))
            {
                leftOut.insert(fid);
                continue;
            }
            if ((layer.isPanTilt() == false && layer.link > 0 && movingLinks.contains(layer.link) &&
                 FXScene::hasParam(fxi, QStringLiteral("pantilt")) == false) ||
                cmyOff(fid, layer))
            {
                keptOut.insert(qMakePair(fid, layer.param));
                continue;
            }
            fixtures.append(fid);
        }
        goesOn = goesOn || fixtures.isEmpty() == false;
        chosen.append(fixtures);
    }
    tellLeftOut(int(leftOut.count()));
    if (goesOn == false)
        return 0;

    // DMX Total Control: the FX of the selection on what it gives a base to
    // without moving it go (a base under such an FX made it flash: «Fire»
    // after «Colour snap wave»); a position macro of the factory takes the
    // whole movement (a pan FX went on under «Tilt saw»). DMX Total Control
    // (FX ola B): added on top, they all stay
    QSet<QString> gone;
    for (auto it = bases.cbegin(); it != bases.cend() && onTop == false; ++it)
        if (moved.contains(it.key()) == false)
            gone.insert(it.key());
    if (factory && category == QLatin1String("position") && onTop == false)
        gone.unite({ "pan", "tilt", "pantilt" });
    QList<quint32> unprotected;
    for (quint32 fid : std::as_const(m_selection))
        if (isProtected(fid) == false)
            unprotected.append(fid);
    for (const QString &param : std::as_const(gone))
        removeFromFx(param, unprotected);

    int applied = 0;
    QString first;
    // DMX Total Control: whether it puts on a dimmer layer (a dimmer base on
    // the fixtures without a dimmer is the level of its virtual dimmer)
    bool dimmerApplied = false;
    // DMX Total Control: the fixtures of its dimmer FX that only lower the light
    QList<quint32> dipped;
    // DMX Total Control: a macro saved fixture by fixture: the parameters
    // its looks give, and the bases each fixture takes from its place
    QSet<QString> lookParams;
    QList<QPair<quint32, QMap<QString, int>>> lookBases;
    // DMX Total Control: its links, each one a link group of its own (not
    // the one of other FX), each time it goes on
    QHash<int, int> links;
    for (int i = 0; i < layers.count(); i++)
    {
        FXScene::Layer layer = layers.at(i);
        const QList<quint32> fixtures = chosen.at(i);
        if (fixtures.isEmpty())
            continue;
        const QList<FxTools::FixtureLook> placed = FxTools::looksFor(looks.value(i), int(fixtures.count()));
        if (placed.isEmpty() == false)
        {
            const QStringList params = layer.isPanTilt() ? QStringList({ "pan", "tilt" }) : QStringList({ layer.param });
            lookParams.unite(QSet<QString>(params.cbegin(), params.cend()));
        }
        removeFromFx(layer.param, fixtures);
        // (DMX Total Control: and from the FX on the same channels)
        removeFromOverlapping(layer.param, fixtures);
        layer.fixtures = fixtures;
        // (DMX Total Control: places of its own, below: never the ones of
        // the fixtures of another time)
        layer.spread.clear();
        // (a macro is for any fixtures: what some did their own way stays out.
        // DMX Total Control: one saved fixture by fixture gives each one what
        // the one in its place did)
        layer.own.clear();
        for (int j = 0; j < fixtures.count() && placed.isEmpty() == false; j++)
        {
            layer.own.insert(fixtures.at(j), placed.at(j).own);
            lookBases.append(qMakePair(fixtures.at(j), placed.at(j).bases));
        }
        layer.own = layer.tidyOwn();
        if (layer.link > 0)
        {
            if (links.contains(layer.link) == false)
                links.insert(layer.link, newLinkGroup());
            layer.link = links.value(layer.link);
        }
        m_fxLayers.append(layer);
        dimmerApplied = dimmerApplied || layer.param == QLatin1String("dimmer");
        if (layer.param == QLatin1String("dimmer"))
        {
            for (quint32 fid : fixtures)
            {
                // (below the base all the time: never above it)
                if (lowersOnly(layer.shapeOf(fid).mode))
                    dipped.append(fid);
            }
        }
        if (first.isEmpty())
            first = layer.param;
        applied++;
    }
    if (applied == 0)
        return 0;
    // DMX Total Control: its linked RGB and CMY FX that went on different
    // fixtures (RGB pars, CMY heads) share the places of all of them, in the
    // order of the selection: one wave, one chase over it (sharePlaces keeps
    // them). Other linked FX keep their own places, as saved
    for (auto it = links.cbegin(); it != links.cend(); ++it)
    {
        if (bothLinks.contains(it.key()) == false)
            continue;
        const int group = it.value();
        QSet<quint32> all;
        QList<QList<quint32>> theirs;
        for (const FXScene::Layer &l : std::as_const(m_fxLayers))
        {
            if (l.link != group)
                continue;
            all.unite(QSet<quint32>(l.fixtures.cbegin(), l.fixtures.cend()));
            if (theirs.contains(l.fixtures) == false)
                theirs.append(l.fixtures);
        }
        if (theirs.count() < 2)
            continue;
        QList<quint32> places;
        for (quint32 fid : std::as_const(m_selection))
            if (all.contains(fid))
                places.append(fid);
        for (FXScene::Layer &l : m_fxLayers)
            if (l.link == group)
                l.spread = l.fixtures == places ? QList<quint32>() : places;
        m_sharedPlaces.insert(group);
    }
    // (the last dimmer layer: the next layers may have taken FX out before it)
    int dimmerLayer = -1;
    for (int i = int(m_fxLayers.count()) - 1; dimmerApplied && dimmerLayer < 0 && i >= 0; i--)
        if (m_fxLayers.at(i).param == QLatin1String("dimmer"))
            dimmerLayer = i;

    // DMX Total Control: a dimmer FX that only lowers the light and no dimmer
    // base («Dip chase»): it lowers the one there is. A dimmer at 0 in the
    // programmer (another macro left it) goes to full, or it would never show
    if (bases.contains(QStringLiteral("dimmer")) == false)
    {
        for (quint32 fid : std::as_const(dipped))
        {
            QList<quint32> fines;
            const QList<quint32> channels = FXScene::channelsFor(m_doc->fixture(fid), QStringLiteral("dimmer"), &fines);
            for (int i = 0; i < channels.count(); i++)
            {
                auto it = m_values.constFind(qMakePair(fid, channels.at(i)));
                if (it == m_values.constEnd() || it.value() != 0)
                    continue;
                setValue(fid, channels.at(i), 255);
                if (fines.at(i) != QLCChannel::invalid())
                    setValue(fid, fines.at(i), 0);
            }
        }
    }

    // its base values (DMX Total Control: but the ones its looks give: they
    // would reach the fixtures out of their FX; nor on the fixtures it kept
    // out of the FX of their parameter)
    for (auto it = bases.cbegin(); it != bases.cend(); ++it)
    {
        if (lookParams.contains(it.key()))
            continue;
        bool virtualSet = false;
        for (quint32 fid : m_selection)
            if (keptOut.contains(qMakePair(fid, it.key())) == false)
                setMacroBase(fid, it.key(), it.value(), dimmerLayer, virtualSet);
    }
    // DMX Total Control: the ones of each fixture, from its place
    bool virtualSet = false;
    for (const QPair<quint32, QMap<QString, int>> &placed : std::as_const(lookBases))
    {
        for (auto it = placed.second.cbegin(); it != placed.second.cend(); ++it)
            setMacroBase(placed.first, it.key(), it.value(), dimmerLayer, virtualSet);
    }

    setLastParam(first);
    syncFx();
    notifyValues();
    return applied;
}

void Programmer::setMacroBase(quint32 fixtureId, const QString &param, int value, int dimmerLayer, bool &virtualSet)
{
    const Fixture *fxi = m_doc->fixture(fixtureId);
    // DMX Total Control: on every head that has it
    QList<quint32> fines;
    const QList<quint32> channels = FXScene::channelsFor(fxi, param, &fines);
    if (channels.isEmpty())
    {
        // DMX Total Control: without a dimmer, the level the FX dims
        // the colour from (once, for the layer)
        if (param == QLatin1String("dimmer") && dimmerLayer >= 0 && virtualSet == false &&
            FXScene::virtualDimmerChannels(fxi).isEmpty() == false)
        {
            m_fxLayers[dimmerLayer].virtualBase = qBound(0, value, 255);
            virtualSet = true;
        }
        return;
    }
    for (int i = 0; i < channels.count(); i++)
    {
        setValue(fixtureId, channels.at(i), uchar(qBound(0, value, 255)));
        if (fines.at(i) != QLCChannel::invalid())
            setValue(fixtureId, fines.at(i), 0);
    }
}

void Programmer::sharePlaces()
{
    for (auto group = m_sharedPlaces.begin(); group != m_sharedPlaces.end();)
    {
        QList<int> members;
        QSet<quint32> all;
        for (int i = 0; i < m_fxLayers.count(); i++)
        {
            if (m_fxLayers.at(i).link != *group)
                continue;
            members.append(i);
            all.unite(QSet<quint32>(m_fxLayers.at(i).fixtures.cbegin(), m_fxLayers.at(i).fixtures.cend()));
        }
        if (members.isEmpty())
        {
            group = m_sharedPlaces.erase(group);
            continue;
        }
        // the places they had that one of them still has (a fixture that left
        // them all takes its place away), then a fixture that came since
        QList<quint32> places;
        for (int i : std::as_const(members))
            for (quint32 fid : m_fxLayers.at(i).spread)
                if (all.contains(fid) && places.contains(fid) == false)
                    places.append(fid);
        for (int i : std::as_const(members))
            for (quint32 fid : m_fxLayers.at(i).fixtures)
                if (places.contains(fid) == false)
                    places.append(fid);
        for (int i : std::as_const(members))
        {
            FXScene::Layer &layer = m_fxLayers[i];
            layer.spread = layer.fixtures == places ? QList<quint32>() : places;
        }
        ++group;
    }
}

QList<FxTools::FixtureLook> Programmer::fxFixtureLooks(const FXScene::Layer &layer) const
{
    return FxTools::fixtureLooks(m_doc, layer, [this](quint32 fid, quint32 channel) {
        auto it = m_values.constFind(qMakePair(fid, channel));
        return it != m_values.constEnd() ? int(it.value()) : -1;
    });
}

int Programmer::fxBase(quint32 fixtureId, const QString &param) const
{
    const Fixture *fxi = m_doc->fixture(fixtureId);
    const quint32 c = FXScene::channelFor(fxi, param);
    const QLCChannel *ch = fxi != nullptr ? fxi->channel(c) : nullptr;
    if (ch == nullptr)
        return -1;
    auto it = m_values.constFind(qMakePair(fixtureId, c));
    return it != m_values.constEnd() ? int(it.value()) : int(ch->defaultValue());
}

int Programmer::swapFxShape(const QString &param, const QVariantMap &shape)
{
    const QList<int> indexes = fxLayersFor(param);
    if (indexes.isEmpty())
        return 0;
    const bool panTilt = param == QLatin1String("pantilt");
    // the shape alone: never the speed, the size, the timing nor the phase
    const QStringList keys = panTilt ? QStringList({ "figure", "rotate", "panInvert", "tiltInvert" })
                                     : QStringList({ "mode" });
    QVariantMap changes;
    for (const QString &key : keys)
        if (shape.contains(key))
            changes.insert(key, shape.value(key));
    if (changes.isEmpty())
        return 0;

    // (the dimmer base of the macro: for an FX that never lowers the light
    // any more, below)
    const int dimmerBase = qBound(0, shape.value("dimmerBase", 0).toInt(), 255);
    const QList<quint32> with = selectionWith(param);
    const QList<FXScene::Layer> before = m_fxLayers;
    int changed = 0;
    bool valuesSet = false;
    for (int index : indexes)
    {
        FXScene::Layer &layer = m_fxLayers[index];
        const FXScene::Layer was = layer;
        const FXScene::Layer bounded = FxTools::layerFromMap(changes, layer);
        bool all = true;
        for (quint32 fid : std::as_const(layer.fixtures))
            all = all && with.contains(fid);
        // the whole FX: the FX takes it, its fixtures lose a shape of their
        // own; else only the selected ones take it, as their own
        if (all)
        {
            layer.mode = bounded.mode;
            layer.figure = bounded.figure;
            layer.rotate = bounded.rotate;
            layer.panInvert = bounded.panInvert;
            layer.tiltInvert = bounded.tiltInvert;
        }
        for (quint32 fid : std::as_const(was.fixtures))
        {
            if (all == false && with.contains(fid) == false)
                continue;
            FXScene::Own &own = layer.own[fid];
            if (all)
            {
                own.mode.reset();
                own.figure.reset();
                own.rotate.reset();
            }
            else
            {
                own.mode = bounded.mode;
                own.figure = bounded.figure;
                own.rotate = bounded.rotate;
            }
            // (a fixture inverted against its FX stays inverted against it)
            if (panTilt)
            {
                const FXScene::Shape now = was.shapeOf(fid);
                own.panInvert = (now.panInvert != was.panInvert) != bounded.panInvert;
                own.tiltInvert = (now.tiltInvert != was.tiltInvert) != bounded.tiltInvert;
            }
        }
        layer.own = layer.tidyOwn();
        // DMX Total Control: a dimmer FX that only lowers the light now (it
        // raised it): a dimmer at 0 goes to full, as applyFxMacro does, or it
        // would never show («Chase» to «Dip chase»); one that never lowers it
        // now (it only lowered it): a dimmer at full goes to the base of the
        // macro, or it would stay full («Dip chase» to «Chase»). Each fixture
        // by what it does
        if (param == QLatin1String("dimmer"))
        {
            // (the level the virtual dimmer of RGB pars shows: its own, or
            // auto, the first real dimmer of the FX; before any value changes)
            auto virtualLevel = [this](const FXScene::Layer &l) {
                return FxTools::virtualDimmer(m_doc, l, l.fixtures, valueHash()).value("virtualLevel").toInt();
            };
            const int virtualWas = virtualLevel(was);
            bool virtualDips = false, virtualRaises = false, virtualLeft = false;
            for (quint32 fid : std::as_const(was.fixtures))
            {
                const Fixture *fxi = m_doc->fixture(fid);
                QList<quint32> fines;
                const QList<quint32> channels = FXScene::channelsFor(fxi, QStringLiteral("dimmer"), &fines);
                const bool isVirtual = channels.isEmpty() && FXScene::virtualDimmerChannels(fxi).isEmpty() == false;
                if (all == false && with.contains(fid) == false)
                {
                    virtualLeft = virtualLeft || isVirtual;
                    continue;
                }
                const int from = was.shapeOf(fid).mode, to = layer.shapeOf(fid).mode;
                const bool dips = lowersOnly(from) == false && lowersOnly(to);
                const bool raises = lowersOnly(from) && raisesOnly(to);
                virtualDips = virtualDips || (isVirtual && dips);
                virtualRaises = virtualRaises || (isVirtual && raises);
                for (int i = 0; i < channels.count() && (dips || raises); i++)
                {
                    auto it = m_values.constFind(qMakePair(fid, channels.at(i)));
                    if (it == m_values.constEnd() || it.value() != (dips ? 0 : 255))
                        continue;
                    setValue(fid, channels.at(i), uchar(dips ? 255 : dimmerBase));
                    if (fines.at(i) != QLCChannel::invalid())
                        setValue(fid, fines.at(i), 0);
                    valuesSet = true;
                }
            }
            // (the level of the virtual dimmer is the whole FX's: it changes
            // only when all its fixtures without a dimmer take the new shape,
            // by the level it shows, as a real dimmer; the ones left out keep
            // the level they had, though an auto one followed real dimmers
            // that changed)
            if (virtualLeft)
            {
                if (layer.virtualBase < 0 && virtualLevel(layer) != virtualWas)
                    layer.virtualBase = virtualWas;
            }
            else if (virtualDips && virtualWas == 0)
            {
                // (full: auto when the real dimmers give it now, else its own)
                FXScene::Layer asAuto = layer;
                asAuto.virtualBase = -1;
                layer.virtualBase = virtualLevel(asAuto) == 255 ? -1 : 255;
            }
            else if (virtualRaises && virtualWas == 255)
                layer.virtualBase = dimmerBase;
        }
        if (layer != was)
            changed++;
    }
    if (m_fxLayers == before)
        return 0;
    syncFx();
    if (valuesSet)
        notifyValues();
    return changed;
}

bool Programmer::hasFxOn(const QString &param) const
{
    return fxLayersFor(param).isEmpty() == false;
}

Doc *Programmer::doc() const
{
    return m_doc;
}

void Programmer::syncFx()
{
    // DMX Total Control: the FX of a macro that share their places keep
    // sharing the ones left (fixtures came or went since)
    sharePlaces();
    // DMX Total Control: what plays: the FX without their protected special
    // effects (a look loaded may have one on a CO2: m_fxLayers keeps it, to
    // be saved again; an FX left with only them doesn't play)
    QList<FXScene::Layer> played;
    m_fxPlayIndex.clear();
    for (const FXScene::Layer &layer : std::as_const(m_fxLayers))
    {
        FXScene::Layer copy = layer;
        for (quint32 fid : layer.fixtures)
        {
            if (isProtected(fid))
            {
                copy.fixtures.removeAll(fid);
                copy.own.remove(fid);
            }
        }
        // (no fixtures would be every fixture of the scene)
        m_fxPlayIndex.append(copy.fixtures.isEmpty() ? -1 : int(played.count()));
        if (copy.fixtures.isEmpty() == false)
            played.append(copy);
    }

    // the channels the FX move: the source leaves them to the FX. DMX Total
    // Control: a dimmer FX on a fixture without a dimmer, its emitters (their
    // values are the bases the FX dims)
    QSet<QPair<quint32, quint32>> channels;
    for (const FXScene::Layer &layer : std::as_const(played))
    {
        for (quint32 fid : layer.fixtures)
        {
            const QList<QPair<quint32, quint32>> played = FXScene::layerChannels(m_doc->fixture(fid), layer.param);
            for (const QPair<quint32, quint32> &channel : played)
            {
                channels.insert(qMakePair(fid, channel.first));
                if (channel.second != QLCChannel::invalid())
                    channels.insert(qMakePair(fid, channel.second));
            }
        }
    }
    if (m_blind == false)
    {
        // the channels that leave the FX: the programmer sends them again
        for (const QPair<quint32, quint32> &key : std::as_const(m_fxChannels))
        {
            auto it = m_values.constFind(key);
            if (channels.contains(key) == false && it != m_values.constEnd())
                m_source->set(key.first, key.second, it.value());
        }
        // (not held either: it may still leave in its time, over the FX)
        for (const QPair<quint32, quint32> &key : std::as_const(channels))
            m_source->unset(key.first, key.second);
    }
    m_fxChannels = channels;

    const bool play = played.isEmpty() == false && m_blind == false;
    // started but not running yet (the timer starts it at its next tick)
    // counts too: it would run on with the layers of before. Stopped first,
    // it doesn't write what follows
    if (play == false && (m_fx->isRunning() || m_fx->stopped() == false))
    {
        // (released in a time, the FX go in it too)
        m_fx->setFadeOutSpeed(m_fadeNow);
        m_fx->stop(FunctionParent::master());
    }

    // the programmer values of those channels are the base of the FX. Blind
    // too: the FX panel previews them (fxPreview)
    QHash<QPair<quint32, quint32>, uchar> bases;
    QList<quint32> fixtures;
    for (const QPair<quint32, quint32> &key : std::as_const(channels))
    {
        auto it = m_values.constFind(key);
        if (it != m_values.constEnd())
            bases.insert(key, it.value());
    }
    for (const FXScene::Layer &layer : std::as_const(played))
        for (quint32 fid : layer.fixtures)
            if (fixtures.contains(fid) == false)
                fixtures.append(fid);
    // (released in a time: it goes on moving as it goes, with what it had)
    if (play || m_blind || m_fadeNow == 0)
    {
        m_fx->setFixtures(fixtures);
        m_fx->setValues(bases);
        m_fx->setLayers(played);
        m_fx->setHeldFixtures(m_held);
    }

    if (play && (m_fx->isRunning() == false || m_fx->stopped()))
    {
        // (9: a Stop all doesn't wait the time of the last release)
        m_fx->setFadeOutSpeed(0);
        m_fx->start(m_doc->masterTimer(), FunctionParent::master());
    }
    emit fxChanged();
}

QHash<QPair<quint32, quint32>, uchar> Programmer::valueHash() const
{
    return QHash<QPair<quint32, quint32>, uchar>(m_values.cbegin(), m_values.cend());
}

bool Programmer::autoVirtualDimmer(const FXScene::Layer &layer)
{
    return layer.param == QLatin1String("dimmer") && layer.virtualBase < 0;
}

void Programmer::restartFx()
{
    syncFx();
}

bool Programmer::isFxRunning() const
{
    return m_fx->isRunning();
}

QVariantMap Programmer::colour() const
{
    // (black says nothing of the colour)
    const QColor colour = colorFor(m_selection);
    return { { "available", colour.isValid() && colour.value() > 0 },
             { "hue", colour.hsvHueF() }, { "saturation", colour.hsvSaturationF() } };
}

QColor Programmer::colorFor(const QList<quint32> &fixtures) const
{
    for (quint32 fxid : fixtures)
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;
        int r = -1, g = -1, b = -1, w = 0;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch == nullptr || ch->group() != QLCChannel::Intensity || ch->controlByte() != QLCChannel::MSB)
                continue;
            auto it = m_values.constFind(qMakePair(fxid, c));
            if (it == m_values.constEnd())
                continue;
            int v = it.value();
            switch (ch->colour())
            {
                case QLCChannel::Red: r = v; break;
                case QLCChannel::Green: g = v; break;
                case QLCChannel::Blue: b = v; break;
                case QLCChannel::White: w = v; break;
                case QLCChannel::Cyan: r = 255 - v; break;
                case QLCChannel::Magenta: g = 255 - v; break;
                case QLCChannel::Yellow: b = 255 - v; break;
                default: break;
            }
        }
        if (r >= 0 || g >= 0 || b >= 0)
            return QColor(qMin(255, qMax(0, r) + w), qMin(255, qMax(0, g) + w), qMin(255, qMax(0, b) + w));
    }
    return QColor();
}

/*********************************************************************
 * Console tools
 *********************************************************************/

QMap<quint32, uchar> Programmer::openWhite(const Fixture *fxi) const
{
    // (the open white of FixtureLook: Locate, Highlight)
    return FixtureLook::openWhite(fxi);
}

void Programmer::locate()
{
    for (quint32 fxid : std::as_const(m_selection))
    {
        Fixture *fxi = m_doc->fixture(fxid);
        if (fxi == nullptr)
            continue;

        QMap<quint32, uchar> values = openWhite(fxi);
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch == nullptr || values.contains(c))
                continue;
            switch (ch->group())
            {
                // centred (a rotation or a speed of them: at rest)
                case QLCChannel::Pan: case QLCChannel::Tilt:
                {
                    bool fine = false;
                    if (isPositionChannel(ch, nullptr, &fine))
                        values.insert(c, fine ? 0 : 128);
                    else
                        values.insert(c, ch->defaultValue());
                    break;
                }
                // an open beam: no gobo, no prism, the iris open, the rest at rest
                case QLCChannel::Gobo: case QLCChannel::Prism: case QLCChannel::Beam: case QLCChannel::Shutter:
                case QLCChannel::Effect:
                {
                    int value = ch->controlByte() == QLCChannel::MSB
                              ? capabilityValue(ch, QStringList() << "open" << "no gobo" << "off" << "abierto" << "none")
                              : -1;
                    values.insert(c, uchar(value >= 0 ? value : ch->defaultValue()));
                    break;
                }
                default:
                    break;
            }
        }
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            setValue(fxid, it.key(), it.value());
    }
    notifyValues();
}

bool Programmer::highlight() const
{
    return m_highlight;
}

void Programmer::setHighlight(bool on)
{
    if (on == m_highlight)
        return;
    m_highlight = on;
    updateHighlight();
    emit highlightChanged();
}

void Programmer::updateHighlight()
{
    m_highlightSource->unsetAll();
    if (m_highlight == false)
        return;
    for (quint32 fxid : std::as_const(m_selection))
    {
        // DMX Total Control: never a protected special effect (the output
        // denies it anyway), nor a stand-in of several channels (Parte 2 · 1)
        const Fixture *fxi = m_doc->fixture(fxid);
        if (isProtected(fxid) || fxi == nullptr || fxi->isDarkOnly())
            continue;
        const QMap<quint32, uchar> values = openWhite(fxi);
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            m_highlightSource->set(fxid, it.key(), it.value());
    }
}

void Programmer::slotSelectionChanged()
{
    // a selection made another way ends the trip through the old one
    if (m_inStep == false)
    {
        m_stepIndex = -1;
        m_stepBase.clear();
        if (m_selection != m_trailNow)
        {
            // (one more fixture at its end, as click after click: the same one;
            // from one fixture to another, as NEXT on the phone: neither is)
            const bool grown = m_selection.count() == m_trailNow.count() + 1 && m_selection.first(m_trailNow.count()) == m_trailNow;
            const bool stepped = m_selection.count() == 1 && m_trailNow.count() == 1;
            if (m_trailNow.isEmpty() == false && grown == false && stepped == false)
            {
                m_trailBack.removeAll(m_trailNow);
                m_trailBack.append(m_trailNow);
                if (m_trailBack.count() > 20)
                    m_trailBack.removeFirst();
            }
            m_trailForward.clear();
            m_trailNow = m_selection;
            m_trailBack.removeAll(m_trailNow);
        }
    }
    // DMX Total Control: the isolation never hides a fixture of the
    // selection: one selected from outside it (the command line, a palette,
    // a cue, FX...) ends it
    if (selectionOutsideIsolation())
        endIsolation();
    updateHighlight();
}

void Programmer::takeTrail(QList<QList<quint32>> &from, QList<QList<quint32>> &to)
{
    if (from.isEmpty())
        return;
    if (m_trailNow.isEmpty() == false)
        to.append(m_trailNow);
    m_trailNow = from.takeLast();
    m_selection = m_trailNow;
    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::selectionBack()
{
    takeTrail(m_trailBack, m_trailForward);
}

void Programmer::selectionForward()
{
    takeTrail(m_trailForward, m_trailBack);
}

QVariantMap Programmer::selectionTrail() const
{
    return QVariantMap({ { "back", int(m_trailBack.count()) }, { "forward", int(m_trailForward.count()) } });
}

/*********************************************************************
 * DMX Total Control: groups isolated on the plan
 *********************************************************************/

QVariantList Programmer::isolatedGroups() const
{
    QVariantList list;
    for (quint32 id : m_isolated)
        list.append(id);
    return list;
}

QVariantList Programmer::isolatedFixtures() const
{
    QVariantList list;
    for (quint32 id : isolatedList())
        list.append(id);
    return list;
}

QList<quint32> Programmer::isolatedList() const
{
    QList<quint32> fixtures;
    for (quint32 groupId : m_isolated)
    {
        const FixtureGroup *group = m_doc->fixtureGroup(groupId);
        if (group == nullptr)
            continue;
        for (quint32 fid : group->fixtureList())
            if (m_doc->fixture(fid) != nullptr && fixtures.contains(fid) == false)
                fixtures.append(fid);
    }
    return fixtures;
}

bool Programmer::selectionOutsideIsolation() const
{
    if (m_isolated.isEmpty() || m_selection.isEmpty())
        return false;
    const QList<quint32> inside = isolatedList();
    for (quint32 fid : m_selection)
    {
        // (a fixture deleted leaves its groups before the selection)
        if (m_doc->fixture(fid) != nullptr && inside.contains(fid) == false)
            return true;
    }
    return false;
}

void Programmer::isolateGroup(quint32 groupId, bool add, const QVariantList &select)
{
    const FixtureGroup *group = m_doc->fixtureGroup(groupId);
    if (group == nullptr)
        return;
    QList<quint32> fixtures;
    for (quint32 fid : group->fixtureList())
        if (m_doc->fixture(fid) != nullptr && fixtures.contains(fid) == false)
            fixtures.append(fid);
    if (fixtures.isEmpty())
        return;
    // (a selection of the group: only those, in its order; none of them in
    // it, nothing done)
    QList<quint32> chosen;
    for (const QVariant &v : select)
    {
        const quint32 fid = v.toUInt();
        if (fixtures.contains(fid) && chosen.contains(fid) == false)
            chosen.append(fid);
    }
    if (add == false && select.isEmpty() == false && chosen.isEmpty())
        return;

    const QList<quint32> before = m_isolated;
    if (add)
    {
        // (with none isolated: only added, as a group added with Ctrl. The
        // selection is in the groups isolated, so in the ones with it)
        if (m_isolated.isEmpty() == false && m_isolated.contains(groupId) == false)
            m_isolated.append(groupId);
        for (quint32 fid : std::as_const(fixtures))
            if (m_selection.contains(fid) == false)
                m_selection.append(fid);
    }
    else
    {
        m_isolated = { groupId };
        // (at once: the highlight never shows the whole group in between)
        m_selection = select.isEmpty() ? fixtures : chosen;
    }

    // (both set before anyone hears: the selection is always in the isolation)
    if (m_isolated != before)
        emit isolationChanged();
    emit selectionChanged();
    emit channelsChanged();
}

void Programmer::endIsolation()
{
    if (m_isolated.isEmpty())
        return;
    m_isolated.clear();
    emit isolationChanged();
}

void Programmer::slotGroupRemoved(quint32 groupId)
{
    // (a show cleared: slotDocCleared, at once)
    if (m_doc->isClearing() || m_isolated.contains(groupId) == false)
        return;
    m_isolated.removeAll(groupId);
    if (m_isolated.isEmpty() || isolatedList().isEmpty() || selectionOutsideIsolation())
        m_isolated.clear();
    emit isolationChanged();
}

void Programmer::slotGroupChanged(quint32 groupId)
{
    if (m_doc->isClearing() || m_isolated.contains(groupId) == false)
        return;
    // emptied (by hand or its fixtures deleted): out, as if deleted
    const FixtureGroup *group = m_doc->fixtureGroup(groupId);
    bool empty = true;
    if (group != nullptr)
    {
        for (quint32 fid : group->fixtureList())
        {
            if (m_doc->fixture(fid) != nullptr)
            {
                empty = false;
                break;
            }
        }
    }
    if (empty)
        m_isolated.removeAll(groupId);
    // a fixture of the selection taken out of it, or no fixture left: ended
    if (m_isolated.isEmpty() || isolatedList().isEmpty() || selectionOutsideIsolation())
        m_isolated.clear();
    emit isolationChanged();
}

void Programmer::slotProtectionChanged()
{
    // (after what it does: a look with what was there can't come back)
    const auto forget = qScopeGuard([this]() { forgetHistory(); });
    m_mixedValid = false;
    // (a show loading tells it often: nothing here then)
    if (m_selection.isEmpty() && m_values.isEmpty() && m_fxLayers.isEmpty() && m_highlight == false)
        return;
    // the highlight and the FX leave it out (or take it again); the faders
    // of the selection and what is held change (valuesChanged syncs the FX)
    updateHighlight();
    notifyValues();
}

void Programmer::setStep(int index)
{
    m_stepIndex = index;
    m_inStep = true;
    m_selection = { m_stepBase.at(index) };
    emit selectionChanged();
    emit channelsChanged();
    m_inStep = false;
}

void Programmer::nextFixture()
{
    if (m_stepIndex < 0)
    {
        // from the selection, or every fixture when nothing is selected
        // (DMX Total Control: those of the groups isolated)
        m_stepBase = m_selection;
        if (m_stepBase.isEmpty() && m_isolated.isEmpty() == false)
            m_stepBase = isolatedList();
        else if (m_stepBase.isEmpty())
            for (Fixture *fxi : m_doc->fixtures())
                m_stepBase.append(fxi->id());
        if (m_stepBase.isEmpty())
            return;
        setStep(0);
        return;
    }
    setStep((m_stepIndex + 1) % int(m_stepBase.count()));
}

void Programmer::previousFixture()
{
    if (m_stepIndex < 0)
    {
        m_stepBase = m_selection;
        if (m_stepBase.isEmpty() && m_isolated.isEmpty() == false)
            m_stepBase = isolatedList();
        else if (m_stepBase.isEmpty())
            for (Fixture *fxi : m_doc->fixtures())
                m_stepBase.append(fxi->id());
        if (m_stepBase.isEmpty())
            return;
        setStep(int(m_stepBase.count()) - 1);
        return;
    }
    int n = int(m_stepBase.count());
    setStep((m_stepIndex - 1 + n) % n);
}

void Programmer::allFixtures()
{
    if (m_stepIndex < 0)
        return;
    QList<quint32> base;
    for (quint32 fid : std::as_const(m_stepBase))
        if (m_doc->fixture(fid) != nullptr)
            base.append(fid);
    m_stepIndex = -1;
    m_stepBase.clear();
    m_selection = base;
    emit selectionChanged();
    emit channelsChanged();
}

QVariantMap Programmer::stepping() const
{
    return QVariantMap({ { "active", m_stepIndex >= 0 },
                         { "index", m_stepIndex },
                         { "count", int(m_stepBase.count()) } });
}

QVariantList Programmer::stepFixtures() const
{
    QVariantList list;
    if (m_stepIndex >= 0 && m_stepBase.count() < m_doc->fixtures().count())
        for (quint32 id : m_stepBase)
            list.append(id);
    return list;
}

int Programmer::nudgeDimmer(int delta)
{
    int fixtures = 0;
    for (quint32 fxid : std::as_const(m_selection))
    {
        const QList<quint32> dimmers = FXScene::levelDimmerChannels(m_doc->fixture(fxid));
        // (DMX Total Control: a protected special effect left out isn't counted)
        bool set = false;
        for (quint32 c : dimmers)
        {
            auto it = m_values.constFind(qMakePair(fxid, c));
            int now = it != m_values.constEnd() ? int(it.value()) : 0;
            set = setValue(fxid, c, uchar(qBound(0, now + delta, 255))) || set;
        }
        if (set)
            fixtures++;
    }
    setLastParam("dimmer");
    notifyValues();
    return fixtures;
}

/*********************************************************************
 * Palettes
 *********************************************************************/

void Programmer::setPalettes(PaletteManager *palettes)
{
    m_palettes = palettes;
}

/*********************************************************************
 * Follow
 *********************************************************************/

void Programmer::setPatch(PatchManager *patch)
{
    if (m_patch != nullptr)
        disconnect(m_patch, nullptr, this, nullptr);
    m_patch = patch;
    if (m_patch == nullptr)
        return;
    // the heads moved, turned or inverted: they aim no more. (The whole plan
    // moved with a side of the stage: they aim at the same spot, moved too)
    connect(m_patch, &PatchManager::fixturesChanged, this, [this]() {
        if (m_patch->shiftingStage() == false)
            dropAim();
    });
    connect(m_patch, &PatchManager::stageShifted, this, &Programmer::shiftAim);
    // DMX Total Control: the protected special effects (setValue, channels,
    // the FX, the highlight)
    connect(m_patch, &PatchManager::protectionChanged, this, &Programmer::slotProtectionChanged);
    slotProtectionChanged();
}

Programmer *Programmer::aside()
{
    Programmer *other = new Programmer(m_doc, m_zones, this);
    other->setBlind(true);
    other->setPatch(m_patch);
    connect(other, &Programmer::message, this, &Programmer::message);
    return other;
}

void Programmer::shiftAim(qreal dx, qreal dy)
{
    if (m_aim.isEmpty())
        return;
    m_aim.insert("x", m_aim.value("x").toDouble() + dx);
    m_aim.insert("y", m_aim.value("y").toDouble() + dy);
    emit aimChanged();
}

QVariantMap Programmer::aimAt(qreal x, qreal y, qreal z)
{
    if (m_patch == nullptr)
        return aim();

    const auto timed = jump(m_fade);
    const QVector3D target = QVector3D(float(x), float(y), float(z));
    m_aimWritten.clear();
    QVariantList aimed, unreachable, guessed, skipped;
    for (quint32 fxid : positionedSelection())
    {
        // DMX Total Control: a protected special effect (a flame head) with
        // other fixtures gets no value (setValue): it aims at nothing
        if (isProtected(fxid) && selectionMixed())
            continue;
        bool guess = false;
        const AimMount mount = m_patch->aimMount(fxid, &guess);
        // a scanner moves a mirror: not this geometry
        if (mount.mirror)
        {
            skipped.append(fxid);
            continue;
        }
        QPointF angles;
        const bool reached = Aim::solve(mount, target, m_aimAngles.value(fxid), m_aimAngles.contains(fxid), &angles);
        m_aimAngles.insert(fxid, angles);
        writeAim(fxid, angles.x() / mount.panRange, angles.y() / mount.tiltRange);
        aimed.append(fxid);
        if (reached == false)
            unreachable.append(fxid);
        if (guess)
            guessed.append(fxid);
    }

    m_aim = { { "active", true }, { "x", x }, { "y", y }, { "z", z }, { "aimed", aimed },
              { "unreachable", unreachable }, { "guessed", guessed }, { "skipped", skipped } };
    notifyValues();
    setLastParam("pantilt");
    emit aimChanged();
    return m_aim;
}

QVariantMap Programmer::aim() const
{
    if (m_aim.isEmpty())
        return { { "active", false } };
    return m_aim;
}

bool Programmer::aimOf(quint32 fixture, QVector3D *point, QPointF *angles) const
{
    bool written = false;
    for (auto it = m_aimWritten.cbegin(); it != m_aimWritten.cend(); ++it)
    {
        if (it.key().first != fixture)
            continue;
        const auto value = m_values.constFind(it.key());
        if (value == m_values.cend() || value.value() != it.value())
            return false;
        written = true;
    }
    if (m_aim.isEmpty() || written == false)
        return false;
    *point = QVector3D(m_aim.value("x").toFloat(), m_aim.value("y").toFloat(), m_aim.value("z").toFloat());
    *angles = m_aimAngles.value(fixture);
    return true;
}

bool Programmer::aimHolds() const
{
    for (auto it = m_aimWritten.cbegin(); it != m_aimWritten.cend(); ++it)
    {
        auto value = m_values.constFind(it.key());
        if (value == m_values.cend() || value.value() != it.value())
            return false;
    }
    return true;
}

void Programmer::dropAim()
{
    m_aimAngles.clear();
    m_aimWritten.clear();
    if (m_aim.isEmpty())
        return;
    m_aim.clear();
    emit aimChanged();
}

// the value to give a channel so its modifier (an inversion, the limits)
// sends $wanted, or the nearest it can
static uchar beforeModifier(const ChannelModifier *modifier, uchar wanted)
{
    if (modifier == nullptr)
        return wanted;
    int best = wanted, bestGap = 256;
    for (int value = 0; value < 256 && bestGap > 0; value++)
    {
        const int gap = qAbs(int(modifier->getValue(uchar(value))) - int(wanted));
        if (gap < bestGap)
        {
            best = value;
            bestGap = gap;
        }
    }
    return uchar(best);
}

void Programmer::writeAim(quint32 fixtureId, qreal pan, qreal tilt)
{
    const QMap<quint32, uchar> values = aimValues(m_doc->fixture(fixtureId), pan, tilt);
    // (DMX Total Control: a protected special effect left out is not
    // part of the aim: the aim would never hold)
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        if (setValue(fixtureId, it.key(), it.value()))
            m_aimWritten.insert(qMakePair(fixtureId, it.key()), it.value());
}

QMap<quint32, uchar> Programmer::aimValues(Fixture *fxi, qreal pan, qreal tilt)
{
    QMap<quint32, uchar> values;
    if (fxi == nullptr)
        return values;
    const int panValue = qRound(qBound(0.0, pan, 1.0) * 65535.0);
    const int tiltValue = qRound(qBound(0.0, tilt, 1.0) * 65535.0);
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        bool isPan = false, fine = false;
        if (isPositionChannel(fxi->channel(c), &isPan, &fine) == false)
            continue;
        // what it moves at the output: with pan and tilt swapped, the other one
        bool outPan = isPan, outFine = fine;
        const quint32 out = fxi->outputChannel(c);
        if (out != c && out < fxi->channels())
            isPositionChannel(fxi->channel(out), &outPan, &outFine);
        const int value = outPan ? panValue : tiltValue;
        const uchar wanted = uchar(outFine ? value & 0xff : value >> 8);
        values.insert(c, beforeModifier(fxi->channelModifier(c), wanted));
    }
    return values;
}

PaletteManager *Programmer::palettes() const
{
    return m_palettes;
}

const QMap<QPair<quint32, quint32>, uchar> &Programmer::valueMap() const
{
    return m_values;
}

QHash<QPair<quint32, quint32>, int> Programmer::paletteRefs() const
{
    // only the values that are still there
    QHash<QPair<quint32, quint32>, int> refs;
    for (auto it = m_paletteRefs.cbegin(); it != m_paletteRefs.cend(); ++it)
        if (m_values.contains(it.key()))
            refs.insert(it.key(), it.value());
    return refs;
}

void Programmer::setPaletteRefs(const QHash<QPair<quint32, quint32>, int> &refs)
{
    // (a palette recorded from the values: nothing to undo by itself)
    settle();
    m_paletteRefs.clear();
    for (auto it = refs.cbegin(); it != refs.cend(); ++it)
        if (m_values.contains(it.key()))
            m_paletteRefs.insert(it.key(), it.value());
    m_settled.refs = m_paletteRefs;
    emit valuesChanged();
}

void Programmer::applyPaletteValues(const QHash<quint32, QMap<quint32, uchar>> &values, int paletteId)
{
    // DMX Total Control: the fixtures it goes on (a palette «All» on a group,
    // the selection) say whether their protected special effects keep a value
    const QScopedValueRollback<ProtectedRule> rule(m_protectedRule, hasUnprotected(values.keys()) ? ProtectedRule::Skip
                                                                                                 : ProtectedRule::Keep);
    for (auto f = values.cbegin(); f != values.cend(); ++f)
    {
        for (auto it = f.value().cbegin(); it != f.value().cend(); ++it)
        {
            if (setValue(f.key(), it.key(), it.value()))
                m_paletteRefs.insert(qMakePair(f.key(), it.key()), paletteId);
        }
    }
    notifyValues();
}

void Programmer::releasePaletteValues(const QList<quint32> &fixtures, int paletteId)
{
    bool changed = false;
    for (auto it = m_values.begin(); it != m_values.end();)
    {
        if (fixtures.contains(it.key().first) && m_paletteRefs.value(it.key(), -1) == paletteId)
        {
            m_source->unset(it.key().first, it.key().second, fadeOf(it.key().first));
            m_paletteRefs.remove(it.key());
            it = m_values.erase(it);
            changed = true;
        }
        else
        {
            ++it;
        }
    }
    if (changed)
        notifyValues();
}

void Programmer::setPaletteValue(quint32 fixtureId, quint32 channel, uchar value)
{
    const QPair<quint32, quint32> key(fixtureId, channel);
    int paletteId = m_paletteRefs.value(key, -1);
    // (DMX Total Control: a value the programmer has: a protected special
    // effect keeps it)
    const QScopedValueRollback<ProtectedRule> rule(m_protectedRule, m_values.contains(key) ? ProtectedRule::Keep
                                                                                           : m_protectedRule);
    setValue(fixtureId, channel, value);
    if (paletteId >= 0)
        m_paletteRefs.insert(key, paletteId);
    notifyValues();
}

void Programmer::forgetPalette(int paletteId)
{
    // (after what it does: a look with what was there can't come back)
    const auto forget = qScopeGuard([this]() { forgetHistory(); });
    for (auto it = m_paletteRefs.begin(); it != m_paletteRefs.end();)
    {
        if (it.value() == paletteId)
            it = m_paletteRefs.erase(it);
        else
            ++it;
    }
    emit valuesChanged();
}
