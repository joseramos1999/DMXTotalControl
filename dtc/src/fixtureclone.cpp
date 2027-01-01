/*
  DMX Total Control
  fixtureclone.cpp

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

#include <QRegularExpression>
#include <algorithm>

#include "efx.h"
#include "efxfixture.h"
#include "show.h"
#include "curvefx.h"
#include "rgbmatrix.h"
#include "fixture.h"
#include "fixturegroup.h"
#include "qlccapability.h"
#include "qlcchannel.h"
#include "doc.h"

#include "fixtureclone.h"
#include "aim.h"
#include "dtccore.h"
#include "cuelisteditor.h"
#include "fixturelook.h"
#include "palettemanager.h"
#include "patchmanager.h"
#include "patchhistory.h"
#include "programmer.h"
#include "timelineeditor.h"

typedef Cuelist::Key Key;
typedef Cuelist::FxKey FxKey;

/*********************************************************************
 * One fixture as another
 *********************************************************************/

/** $value of the stepped channel $a as one of $b: the step of the same name, or
 *  the one that does the same, at the same place of it (a strobe as fast). -1:
 *  it has nothing like it */
static int stepOn(const QLCChannel *a, uchar value, const QLCChannel *b)
{
    const QLCCapability *cap = a->searchCapability(value);
    if (cap == nullptr)
        return -1;
    const QList<QLCCapability *> steps = b->capabilities();
    auto found = std::find_if(steps.cbegin(), steps.cend(), [cap](const QLCCapability *step) {
        return step->name().compare(cap->name(), Qt::CaseInsensitive) == 0;
    });
    if (found == steps.cend() && cap->preset() != QLCCapability::Custom &&
        cap->presetType() != QLCCapability::SingleColor && cap->presetType() != QLCCapability::DoubleColor)
        found = std::find_if(steps.cbegin(), steps.cend(), [cap](const QLCCapability *step) {
            return step->preset() == cap->preset() &&
                   (cap->presetType() != QLCCapability::Picture || step->resource(0) == cap->resource(0));
        });
    if (found == steps.cend())
        return -1;
    const int width = cap->max() - cap->min();
    return (*found)->min() + (width > 0 ? ((*found)->max() - (*found)->min()) * (value - cap->min()) / width : 0);
}

/** Whether $ch is a shutter or a strobe */
static bool isShutter(const QLCChannel *ch)
{
    return ch->group() == QLCChannel::Shutter && FXScene::attributeOf(ch) != QLatin1String("iris");
}

/** $value of the shutter $a on the shutter $b, which is open at $open: open, or
 *  a strobe as fast. One of a single range is open at 0, and from there on
 *  strobes faster and faster. -1: it has nothing like it */
static int shutterOn(const QLCChannel *a, uchar value, const QLCChannel *b, int open)
{
    const bool plain = a->capabilities().count() <= 1;
    if (plain == (b->capabilities().count() <= 1))
        return plain ? int(value) : stepOn(a, value, b);
    // (many definitions only have the name)
    const auto strobes = [](const QLCCapability *cap) {
        static const QRegularExpression other(QStringLiteral("random|puls|fast to slow|\\bno\\b|off"),
                                              QRegularExpression::CaseInsensitiveOption);
        return cap->preset() == QLCCapability::StrobeSlowToFast || cap->preset() == QLCCapability::StrobeFreqRange ||
               (cap->preset() == QLCCapability::Custom && cap->name().contains(QLatin1String("strob"), Qt::CaseInsensitive) &&
                cap->name().contains(other) == false);
    };
    if (plain)
    {
        if (value == 0)
            return open;
        for (const QLCCapability *step : b->capabilities())
            if (strobes(step))
                return step->min() + (step->max() - step->min()) * value / 255;
        return -1;
    }
    const QLCCapability *cap = a->searchCapability(value);
    if (cap == nullptr)
        return -1;
    if (strobes(cap))
        return qMax(1, 255 * (value - cap->min()) / qMax(1, cap->max() - cap->min()));
    return cap->preset() == QLCCapability::ShutterOpen || cap->name().contains(QLatin1String("open"), Qt::CaseInsensitive)
               ? open : -1;
}

FixtureMatch::FixtureMatch(const DtcCore *core, const Fixture *from, const Fixture *to)
    : FixtureMatch(from, to, core->patch()->aimMount(from->id()), core->patch()->aimMount(to->id()))
{
}

FixtureMatch FixtureMatch::none(const Fixture *from, const Fixture *to)
{
    FixtureMatch match;
    match.m_from = from;
    match.m_to = to;
    match.m_same = false;
    match.m_none = true;
    return match;
}

FixtureMatch::FixtureMatch(const Fixture *from, const Fixture *to, const AimMount &a, const AimMount &b)
    : m_from(from)
    , m_to(to)
{
    const QStringList fromKeys = Programmer::attributeKeys(from), toKeys = Programmer::attributeKeys(to);
    m_same = from->typeKey() == to->typeKey() && fromKeys == toKeys;
    if (m_same)
        return;

    // by attribute and head; a head the first one doesn't have, as its first
    static const QRegularExpression head(QStringLiteral(" \\d+(?=#|$)"));
    QHash<QString, quint32> byKey, byBase;
    for (quint32 c = 0; c < from->channels(); c++)
    {
        const QString key = fromKeys.at(int(c));
        const QString base = QString(key).remove(head);
        byKey.insert(key, c);
        if (byBase.contains(base) == false)
            byBase.insert(base, c);
    }
    const quint32 none = QLCChannel::invalid();
    const QList<quint32> levels = FXScene::levelDimmerChannels(to);
    for (quint32 c = 0; c < to->channels(); c++)
    {
        const QLCChannel *ch = to->channel(c);
        // (never a reset nor a lamp)
        if (ch == nullptr || ch->group() == QLCChannel::Maintenance)
            continue;
        const QString key = toKeys.at(int(c));
        const QString base = QString(key).remove(head);
        // (a second dimmer that isn't a level: the flash of a strobe with an aura)
        const bool ownDimmer = key != QLatin1String("dimmer") && base == QLatin1String("dimmer") &&
                               levels.contains(c) == false;
        const quint32 source = byKey.value(key, ownDimmer ? none : byBase.value(base, none));
        if (source != none)
            m_source.insert(c, source);
    }

    // pan and tilt, by the degrees each one travels
    for (const bool pan : { true, false })
    {
        const QString param = pan ? QStringLiteral("pan") : QStringLiteral("tilt");
        Axis axis { none, none, none, none, 1.0 };
        axis.from = FXScene::channelFor(from, param, &axis.fromFine);
        axis.to = FXScene::channelFor(to, param, &axis.toFine);
        if (axis.from == none || axis.to == none)
            continue;
        axis.ratio = pan ? qreal(a.panRange) / b.panRange : qreal(a.tiltRange) / b.tiltRange;
        m_source.remove(axis.to);
        m_source.remove(axis.toFine);
        m_axes.append(axis);
    }

    // the colour: channel by channel when the other one has all its emitters,
    // else as a whole; also when the other one only dims with it
    const QList<quint32> dimmers = FXScene::levelDimmerChannels(from);
    const QList<quint32> used = m_source.values();
    bool all = true;
    QSet<quint32> colours;
    for (quint32 c = 0; c < from->channels(); c++)
    {
        const QLCChannel *ch = from->channel(c);
        if (ch == nullptr || ch->controlByte() != QLCChannel::MSB ||
            PaletteManager::typeOf(ch) != QLatin1String("colour"))
            continue;
        if (ch->group() == QLCChannel::Intensity)
            m_emitters.insert(c);
        // (what colourOf() reads)
        const bool mixes = ch->group() == QLCChannel::Colour || ch->colour() == QLCChannel::Red ||
                           ch->colour() == QLCChannel::Green || ch->colour() == QLCChannel::Blue ||
                           ch->colour() == QLCChannel::White || ch->colour() == QLCChannel::Cyan ||
                           ch->colour() == QLCChannel::Magenta || ch->colour() == QLCChannel::Yellow;
        if (mixes == false)
            continue;
        colours.insert(c);
        all = all && used.contains(c);
    }
    const bool dims = dimmers.isEmpty() == false && levels.isEmpty() &&
                      FXScene::virtualDimmerChannels(to).isEmpty() == false;
    if ((all == false || dims) && colours.isEmpty() == false)
    {
        for (quint32 c : PaletteManager::colourOn(to, Qt::white).keys())
            m_toColour.insert(c);
        for (quint32 c : std::as_const(m_toColour))
            m_source.remove(c);
        if (m_toColour.isEmpty() == false)
        {
            m_fromColour = colours;
            if (dims)
            {
                m_level = dimmers.first();
                m_fromColour.insert(m_level);
            }
        }
    }
    if (dimmers.isEmpty() && m_emitters.isEmpty() == false)
        m_open = levels;

    // a head is dark until its shutter opens: one that needs none never says it
    m_shutter = FixtureLook::shutterOpen(to);
    const QList<uchar> opens = FixtureLook::shutterOpen(from).values();
    m_opens = std::all_of(opens.cbegin(), opens.cend(), [](uchar value) { return value == 0; });
    m_light = dimmers.isEmpty() ? m_emitters : QSet<quint32>(dimmers.cbegin(), dimmers.cend());
}

FixtureMatch::Values FixtureMatch::values(const Values &given, const Values &state, QSet<QString> *lost) const
{
    Values values;
    if (m_same)
    {
        for (auto it = given.cbegin(); it != given.cend() && it.key() < m_to->channels(); ++it)
            values.insert(it.key(), it.value());
        return values;
    }
    const auto at = [&given, &state](quint32 channel, int none) {
        return given.contains(channel) ? int(given.value(channel))
                                       : state.contains(channel) ? int(state.value(channel)) : none;
    };

    QSet<quint32> said;
    for (const Axis &axis : m_axes)
    {
        said << axis.from << axis.fromFine;
        if (given.contains(axis.from) == false && given.contains(axis.fromFine) == false)
            continue;
        const int coarse = at(axis.from, 128);
        const int wide = (coarse << 8) | at(axis.fromFine, coarse);
        const int its = qRound(qBound(0.0, 0.5 + (wide / 65535.0 - 0.5) * axis.ratio, 1.0) * 65535.0);
        values.insert(axis.to, uchar(its >> 8));
        if (axis.toFine != QLCChannel::invalid())
            values.insert(axis.toFine, uchar(its & 0xff));
    }

    for (auto it = m_source.cbegin(); it != m_source.cend(); ++it)
    {
        said.insert(it.value());
        const auto value = given.constFind(it.value());
        if (value == given.cend())
            continue;
        const QLCChannel *a = m_from->channel(it.value()), *b = m_to->channel(it.key());
        int its = value.value();
        const bool shutter = isShutter(a) && isShutter(b);
        if (shutter)
        {
            its = shutterOn(a, value.value(), b, m_shutter.value(it.key(), 0));
        }
        // (a level is a level, however its ranges are called)
        else if (b->capabilities().count() > 1 && b->group() != QLCChannel::Intensity)
        {
            its = a->capabilities().count() > 1 ? stepOn(a, value.value(), b) : -1;
            if (its < 0 && b->group() == QLCChannel::Colour)
                its = PaletteManager::slotFor(b, PaletteManager::colourOf(m_from, { { it.value(), value.value() } }));
        }
        if (its >= 0)
        {
            values.insert(it.key(), uchar(its));
            continue;
        }
        const QLCCapability *step = a->searchCapability(value.value());
        if (lost != nullptr)
            lost->insert(step != nullptr ? a->name() + QStringLiteral(": ") + step->name() : a->name());
        // (a strobe it doesn't have leaves it open, not dark)
        if (shutter && m_shutter.contains(it.key()) &&
            (step == nullptr || (step->preset() != QLCCapability::ShutterClose &&
                                 step->name().contains(QLatin1String("close"), Qt::CaseInsensitive) == false)))
            values.insert(it.key(), m_shutter.value(it.key()));
    }

    bool colour = false, emits = false, lights = false;
    for (auto it = given.cbegin(); it != given.cend(); ++it)
    {
        lights = lights || m_light.contains(it.key());
        colour = colour || m_fromColour.contains(it.key());
        emits = emits || m_emitters.contains(it.key());
        const QLCChannel *ch = m_from->channel(it.key());
        if (lost != nullptr && ch != nullptr && ch->controlByte() == QLCChannel::MSB &&
            ch->group() != QLCChannel::Maintenance && said.contains(it.key()) == false &&
            m_fromColour.contains(it.key()) == false)
            lost->insert(ch->name());
    }
    if (colour)
    {
        Values all = state;
        all.insert(given);
        QColor mix = PaletteManager::colourOf(m_from, all);
        const int level = m_level != QLCChannel::invalid() ? at(m_level, 255) : 255;
        if (mix.isValid())
            mix = QColor(mix.red() * level / 255, mix.green() * level / 255, mix.blue() * level / 255);
        // (off, whatever its colour is)
        else if (level == 0)
            mix = Qt::black;
        values.insert(PaletteManager::colourOn(m_to, mix));
    }
    if (emits)
        for (quint32 c : m_open)
            values.insert(c, 255);
    if (m_opens && lights)
    {
        // (a strobe of the first one says what it does)
        for (auto it = m_shutter.cbegin(); it != m_shutter.cend(); ++it)
            if (it.value() > 0 && values.contains(it.key()) == false &&
                state.contains(m_source.value(it.key(), QLCChannel::invalid())) == false)
                values.insert(it.key(), it.value());
    }
    return values;
}

QSet<quint32> FixtureMatch::channels(const QSet<quint32> &given) const
{
    QSet<quint32> channels;
    if (m_same)
        return given;
    for (const Axis &axis : m_axes)
    {
        if (given.contains(axis.from) == false && given.contains(axis.fromFine) == false)
            continue;
        channels.insert(axis.to);
        if (axis.toFine != QLCChannel::invalid())
            channels.insert(axis.toFine);
    }
    for (auto it = m_source.cbegin(); it != m_source.cend(); ++it)
        if (given.contains(it.value()))
            channels.insert(it.key());
    if (given.intersects(m_fromColour))
        channels.unite(m_toColour);
    if (given.intersects(m_emitters))
        for (quint32 c : m_open)
            channels.insert(c);
    if (m_opens && given.intersects(m_light))
        for (auto it = m_shutter.cbegin(); it != m_shutter.cend(); ++it)
            if (it.value() > 0)
                channels.insert(it.key());
    return channels;
}

quint32 FixtureMatch::source(quint32 channel) const
{
    if (m_same)
        return channel;
    for (const Axis &axis : m_axes)
    {
        if (channel == axis.to)
            return axis.from;
        if (channel == axis.toFine)
            return axis.fromFine;
    }
    return m_source.value(channel, QLCChannel::invalid());
}

bool FixtureMatch::takes(const QString &param) const
{
    return m_none == false && FXScene::hasParam(m_to, param);
}

QSet<quint32> FixtureMatch::own(const Values &state, bool typed) const
{
    QSet<quint32> own;
    if (m_level != QLCChannel::invalid() && state.value(m_level, 255) != 255)
        own = m_toColour;
    if (typed)
        return own;
    for (const Axis &axis : m_axes)
        if (qFuzzyCompare(axis.ratio, 1.0) == false)
            own << axis.to << axis.toFine;
    for (quint32 c : m_shutter.keys())
        if (m_source.contains(c) && (m_from->channel(m_source.value(c))->capabilities().count() > 1) !=
                                        (m_to->channel(c)->capabilities().count() > 1))
            own.insert(c);
    return own;
}

/*********************************************************************
 * The programming of some fixtures on others
 *********************************************************************/

static QList<quint32> toIds(const QVariantList &list)
{
    QList<quint32> ids;
    for (const QVariant &v : list)
        ids.append(v.toUInt());
    return ids;
}

FixtureClone::FixtureClone(DtcCore *core)
    : QObject(core)
    , m_core(core)
{
    connect(core->doc(), SIGNAL(clearing()), this, SLOT(forget()));
}

void FixtureClone::forget()
{
    m_changed.clear();
    m_placed.clear();
    m_retyped = false;
    emit forgotten();
}

FixtureClone::Pairs FixtureClone::pairs(const QList<quint32> &from, const QList<quint32> &to) const
{
    Pairs pairs;
    const Doc *doc = m_core->doc();
    const PatchManager *patch = m_core->patch();
    for (int i = 0; i < to.count() && from.isEmpty() == false; i++)
    {
        const Fixture *source = doc->fixture(from.at(i % from.count())), *taker = doc->fixture(to.at(i));
        if (source == nullptr || taker == nullptr || source == taker || pairs.matches.contains(taker->id()))
            continue;
        // what another type does on a special effect that fires, or on
        // channels nobody knows, is a guess
        if (source->typeKey() != taker->typeKey() &&
            (patch->isProtected(source->id()) || patch->isProtected(taker->id()) ||
             source->isDarkOnly() || taker->isDarkOnly()))
        {
            pairs.skipped++;
            continue;
        }
        pairs.takers.append(taker->id());
        pairs.sources.insert(source->id());
        pairs.sourceOf.insert(taker->id(), source->id());
        pairs.matches.insert(taker->id(), FixtureMatch(m_core, source, taker));
    }
    return pairs;
}

/** What $fixture has in $values (channel -> value) */
static FixtureMatch::Values valuesOf(const QMap<Key, uchar> &values, quint32 fixture)
{
    FixtureMatch::Values its;
    for (auto it = values.lowerBound(Key(fixture, 0)); it != values.cend() && it.key().first == fixture; ++it)
        its.insert(it.key().second, it.value());
    return its;
}

void FixtureClone::giveValues(QMap<Key, uchar> &values, QHash<Key, int> &refs, const QMap<Key, uchar> &state,
                              Pairs &pairs) const
{
    // (a taker may be the source of another one)
    const QMap<Key, uchar> had = values;
    const QHash<Key, int> hadRefs = refs;
    for (quint32 taker : std::as_const(pairs.takers))
    {
        for (quint32 c : valuesOf(had, taker).keys())
        {
            values.remove(Key(taker, c));
            refs.remove(Key(taker, c));
        }
    }
    for (quint32 taker : std::as_const(pairs.takers))
    {
        const quint32 source = pairs.sourceOf.value(taker);
        const FixtureMatch &match = pairs.matches[taker];
        const FixtureMatch::Values its = valuesOf(had, source), all = valuesOf(state, source);
        // what comes from no palette first (-1)
        QMap<int, FixtureMatch::Values> byPalette;
        for (auto it = its.cbegin(); it != its.cend(); ++it)
            byPalette[hadRefs.value(Key(source, it.key()), -1)].insert(it.key(), it.value());
        for (auto part = byPalette.cbegin(); part != byPalette.cend(); ++part)
        {
            const FixtureMatch::Values given = match.values(part.value(), all, &pairs.lost);
            for (auto it = given.cbegin(); it != given.cend(); ++it)
            {
                values.insert(Key(taker, it.key()), it.value());
                refs.remove(Key(taker, it.key()));
            }
            if (part.key() < 0)
                continue;
            // (the palette says what it is there, and goes on saying it)
            const QList<quint32> named = part.value().keys();
            QSet<quint32> own = match.own(all, match.isSame() || m_core->palettes()->recordedOn(part.key(), taker, true));
            // (it aims it at its point from where it is, whatever its travel)
            if (m_core->palettes()->aimsAt(part.key(), taker))
                own.removeIf([&match](quint32 c) { return Programmer::isPositionChannel(match.to()->channel(c)); });
            const QSet<quint32> channels = match.channels(QSet<quint32>(named.cbegin(), named.cend())) - own;
            const FixtureMatch::Values palette = pairs.early ? given : m_core->palettes()->valuesFor(part.key(), taker);
            for (auto it = palette.cbegin(); it != palette.cend(); ++it)
            {
                if (channels.contains(it.key()) == false)
                    continue;
                values.insert(Key(taker, it.key()), it.value());
                refs.insert(Key(taker, it.key()), part.key());
            }
        }
    }
}

void FixtureClone::giveLayers(QList<FXScene::Layer> &layers, Pairs &pairs, QSet<int> *shared) const
{
    const QList<FXScene::Layer> had = layers;
    layers.clear();
    // how many take from each source: that many copies of its FX
    QHash<quint32, QList<quint32>> takersOf;
    int copies = 0;
    for (quint32 taker : std::as_const(pairs.takers))
    {
        if (pairs.sourceOf.value(taker) == taker)
            continue;
        QList<quint32> &takers = takersOf[pairs.sourceOf.value(taker)];
        takers.append(taker);
        copies = qMax(copies, int(takers.count()));
    }
    // (each copy in link groups of its own, past the ones that stay)
    int links = 0;
    QHash<QPair<int, int>, int> linkOf;
    for (const FXScene::Layer &layer : had)
        if (std::any_of(layer.fixtures.cbegin(), layer.fixtures.cend(),
                        [&pairs](quint32 id) { return pairs.matches.contains(id) == false; }))
            links = qMax(links, layer.link);
    for (const FXScene::Layer &layer : had)
    {
        const QList<quint32> places = layer.spread.isEmpty() ? layer.fixtures : layer.spread;
        FXScene::Layer left = layer;
        const auto leaves = [&pairs, &layer](quint32 id) {
            if (pairs.matches.contains(id) == false)
                return false;
            if (pairs.sourceOf.value(id) != id)
                return true;
            // (one that changes type stays in its FX, if it can do it)
            if (pairs.matches[id].takes(layer.param))
                return false;
            pairs.lost.insert(QStringLiteral("FX: ") + layer.param);
            return true;
        };
        if (left.fixtures.removeIf(leaves) > 0)
            left.spread = places;
        if (left.fixtures.isEmpty() == false)
            layers.append(left);

        // each copy as another FX, in the places of the sources: on the same
        // wave it would spread over all of them
        for (int copy = 0; copy < copies; copy++)
        {
            FXScene::Layer its = layer;
            its.fixtures.clear();
            its.own.clear();
            its.spread = places;
            for (quint32 source : layer.fixtures)
            {
                const QList<quint32> takers = takersOf.value(source);
                if (copy >= takers.count())
                    continue;
                const quint32 taker = takers.at(copy);
                if (pairs.matches[taker].takes(layer.param) == false)
                {
                    pairs.lost.insert(QStringLiteral("FX: ") + layer.param);
                    continue;
                }
                its.fixtures.append(taker);
                const qsizetype place = places.indexOf(source), other = its.spread.indexOf(taker);
                if (other >= 0)
                    its.spread[other] = its.spread.value(place);
                if (place >= 0)
                    its.spread[place] = taker;
                if (layer.own.contains(source))
                    its.own.insert(taker, layer.own.value(source));
            }
            if (its.fixtures.isEmpty())
                continue;
            if (its.spread == its.fixtures)
                its.spread.clear();
            if (its.link > 0)
            {
                int &link = linkOf[{ layer.link, copy }];
                if (link == 0)
                    link = ++links;
                its.link = link;
            }
            layers.append(its);
        }
    }
    if (shared != nullptr)
        for (auto it = linkOf.cbegin(); it != linkOf.cend(); ++it)
            if (shared->contains(it.key().first))
                shared->insert(it.value());
}

void FixtureClone::giveHeld(QSet<quint32> &held, const Pairs &pairs)
{
    const QSet<quint32> were = held;
    for (quint32 taker : pairs.takers)
    {
        if (were.contains(pairs.sourceOf.value(taker)))
            held.insert(taker);
        else
            held.remove(taker);
    }
}

bool FixtureClone::give(EffectEditor::Look &look, Pairs &pairs) const
{
    const QSet<quint32> &sources = pairs.sources;
    if (look.type == Function::SequenceType)
    {
        bool any = false;
        for (auto it = look.values.cbegin(); it != look.values.cend() && any == false; ++it)
            any = sources.contains(it.key().first);
        for (const ChaserStep &step : std::as_const(look.steps))
            for (const SceneValue &scv : step.values)
                any = any || sources.contains(scv.fxi);
        if (any == false)
            return false;
        for (quint32 taker : std::as_const(pairs.takers))
            for (quint32 c : valuesOf(look.values, taker).keys())
                look.values.remove(Key(taker, c));
        for (ChaserStep &step : look.steps)
        {
            QMap<Key, uchar> values;
            for (const SceneValue &scv : std::as_const(step.values))
                values.insert(Key(scv.fxi, scv.channel), scv.value);
            giveValues(values, step.palettes, QMap<Key, uchar>(values), pairs);
            step.values.clear();
            for (auto it = values.cbegin(); it != values.cend(); ++it)
            {
                step.values.append(SceneValue(it.key().first, it.key().second, it.value()));
                if (pairs.matches.contains(it.key().first))
                    look.values.insert(it.key(), 0);
            }
        }
        return true;
    }

    // (an FX without fixtures of its own goes on all the ones of the scene)
    for (FXScene::Layer &layer : look.fx)
        if (layer.fixtures.isEmpty())
            layer.fixtures = look.fixtures;
    bool any = std::any_of(look.fixtures.cbegin(), look.fixtures.cend(), [&](quint32 id) { return sources.contains(id); });
    for (auto it = look.values.cbegin(); it != look.values.cend() && any == false; ++it)
        any = sources.contains(it.key().first);
    for (const FXScene::Layer &layer : std::as_const(look.fx))
        any = any || std::any_of(layer.fixtures.cbegin(), layer.fixtures.cend(),
                                 [&](quint32 id) { return sources.contains(id); });
    if (any == false)
        return false;
    giveValues(look.values, look.refs, QMap<Key, uchar>(look.values), pairs);
    giveLayers(look.fx, pairs);
    giveHeld(look.held, pairs);
    for (quint32 taker : std::as_const(pairs.takers))
        if (look.fixtures.contains(pairs.sourceOf.value(taker)) && look.fixtures.contains(taker) == false)
            look.fixtures.append(taker);
    return true;
}

bool FixtureClone::give(QList<Cuelist::Cue> &cues, bool tracking, Pairs &pairs) const
{
    const QSet<quint32> &sources = pairs.sources;
    const auto isIn = [&sources](const Cuelist::Cue &cue) {
        for (auto it = cue.values.cbegin(); it != cue.values.cend(); ++it)
            if (sources.contains(it.key().first))
                return true;
        for (const Key &key : cue.releases)
            if (sources.contains(key.first))
                return true;
        for (const FXScene::Layer &layer : cue.fx)
            for (quint32 id : layer.fixtures)
                if (sources.contains(id))
                    return true;
        for (const FxKey &key : cue.fxReleases)
            if (sources.contains(key.second))
                return true;
        return false;
    };
    if (std::none_of(cues.cbegin(), cues.cend(), isIn))
        return false;

    const QList<Cuelist::Cue> had = cues;
    const bool mixed = std::any_of(pairs.matches.cbegin(), pairs.matches.cend(),
                                   [](const FixtureMatch &match) { return match.isSame() == false; });
    for (int i = 0; i < cues.count(); i++)
    {
        Cuelist::Cue &cue = cues[i];
        const auto ordered = [](const QHash<Key, uchar> &hash) {
            QMap<Key, uchar> map;
            for (auto it = hash.cbegin(); it != hash.cend(); ++it)
                map.insert(it.key(), it.value());
            return map;
        };
        // (a cue that only changes the red of a colour: the rest of it, from
        // what the cues before left)
        QMap<Key, uchar> values = ordered(cue.values);
        giveValues(values, cue.palettes, mixed ? ordered(Cuelist::trackedStateOf(had, tracking, i).values) : values, pairs);
        cue.values.clear();
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            cue.values.insert(it.key(), it.value());
        giveLayers(cue.fx, pairs);

        cue.releases.removeIf([&pairs](const Key &key) { return pairs.matches.contains(key.first); });
        cue.fxReleases.removeIf([&pairs](const FxKey &key) { return pairs.matches.contains(key.second); });
        for (quint32 taker : std::as_const(pairs.takers))
        {
            const quint32 source = pairs.sourceOf.value(taker);
            QSet<quint32> released;
            for (const Key &key : had.at(i).releases)
                if (key.first == source)
                    released.insert(key.second);
            for (quint32 c : pairs.matches[taker].channels(released))
                if (cue.values.contains(Key(taker, c)) == false)
                    cue.releases.insert(Key(taker, c));
            for (const FxKey &key : had.at(i).fxReleases)
                if (key.second == source && pairs.matches[taker].takes(key.first))
                    cue.fxReleases.insert(FxKey(key.first, taker));
            cue.fixtureTimes.remove(taker);
            if (had.at(i).fixtureTimes.contains(source))
                cue.fixtureTimes.insert(taker, had.at(i).fixtureTimes.value(source));
        }
    }
    return true;
}

QVariantMap FixtureClone::run(const QList<quint32> &from, const QList<quint32> &to, bool dry)
{
    Doc *doc = m_core->doc();
    Pairs who = pairs(from, to);
    if (dry == false)
    {
        m_changed.clear();
        m_retyped = false;
        // (first: a palette that changes forgets what the editors undo)
        m_placed = m_core->palettes()->placeLike(who.takers, who.sourceOf);
    }
    QVariantMap result = giveAll(who.takers.isEmpty() ? QList<Was>() : all(), who, dry, &m_changed);

    int others = 0;
    const QList<Function *> functions = who.takers.isEmpty() ? QList<Function *>() : doc->functions();
    for (const Function *function : functions)
    {
        QList<quint32> fixtures;
        if (const EFX *efx = qobject_cast<const EFX *>(function))
            for (const EFXFixture *fixture : efx->fixtures())
                fixtures.append(fixture->head().fxi);
        else if (const CurveFX *curve = qobject_cast<const CurveFX *>(function))
            fixtures = curve->fixtures();
        else if (const RGBMatrix *matrix = qobject_cast<const RGBMatrix *>(function))
            if (const FixtureGroup *group = doc->fixtureGroup(matrix->fixtureGroup()))
                fixtures = group->fixtureList();
        others += std::any_of(fixtures.cbegin(), fixtures.cend(),
                              [&who](quint32 fixture) { return who.sources.contains(fixture); }) ? 1 : 0;
    }
    result.insert("others", others);
    return result;
}

bool FixtureClone::Was::operator==(const Was &other) const
{
    // (two looks are the same whatever the places of their FX)
    const auto places = [](const FXScene::Layer &a, const FXScene::Layer &b) { return a.samePlaces(b); };
    return look == other.look && cues == other.cues && values == other.values && heads == other.heads &&
           std::equal(look.fx.cbegin(), look.fx.cend(), other.look.fx.cbegin(), other.look.fx.cend(), places);
}

bool FixtureClone::read(Function *function, Was *was) const
{
    was->id = function->id();
    if (const Cuelist *cuelist = qobject_cast<Cuelist *>(function))
    {
        was->cues = cuelist->cues();
    }
    else if (const Show *show = qobject_cast<Show *>(function))
    {
        // its static values (its blocks play other scenes)
        const Scene *statics = qobject_cast<Scene *>(m_core->doc()->function(show->staticScene()));
        for (const SceneValue &scv : statics != nullptr ? statics->values() : QList<SceneValue>())
            was->values.insert(Key(scv.fxi, scv.channel), scv.value);
    }
    else if (const EFX *efx = qobject_cast<EFX *>(function))
    {
        for (const EFXFixture *its : efx->fixtures())
            was->heads.append({ its->head().fxi, its->head().head, int(its->mode()), int(its->direction()), its->startOffset() });
    }
    else if (const CurveFX *curve = qobject_cast<CurveFX *>(function))
    {
        was->look.fixtures = curve->fixtures();
    }
    // (the hidden scene of steps, or of a super scene, goes with them)
    else if (function->isVisible() && (function->type() == Function::SceneType ||
                                       function->type() == Function::FXSceneType ||
                                       function->type() == Function::SequenceType))
    {
        was->look = m_core->effects()->look(was->id);
    }
    else
    {
        return false;
    }
    return true;
}

void FixtureClone::put(const Was &was)
{
    Function *function = m_core->doc()->function(was.id);
    if (Cuelist *cuelist = qobject_cast<Cuelist *>(function))
    {
        cuelist->setCues(was.cues);
        m_core->cuelists()->touch(was.id);
    }
    else if (qobject_cast<Show *>(function) != nullptr)
    {
        putStatics(was.id, was.values, QString());
    }
    else if (EFX *efx = qobject_cast<EFX *>(function))
    {
        // (it plays with them in the timer thread)
        efx->stopAndWait();
        const QList<EFXFixture *> gone = efx->fixtures();
        efx->removeAllFixtures();
        qDeleteAll(gone);
        for (const auto &[fixture, head, mode, direction, offset] : was.heads)
        {
            EFXFixture *its = new EFXFixture(efx);
            its->setHead(GroupHead(fixture, head));
            its->setMode(EFXFixture::Mode(mode));
            its->setDirection(Function::Direction(direction));
            its->setStartOffset(offset);
            efx->addFixture(its);
        }
    }
    else if (CurveFX *curve = qobject_cast<CurveFX *>(function))
    {
        curve->setFixtures(was.look.fixtures);
    }
    else if (function != nullptr)
    {
        m_core->effects()->putLook(was.id, was.look);
        m_core->effects()->touch(was.id);
    }
}

QList<FixtureClone::Was> FixtureClone::all() const
{
    QList<Was> were;
    for (Function *function : m_core->doc()->functions())
    {
        Was was;
        if (function->type() != Function::EFXType && function->type() != Function::CurveFXType && read(function, &was))
            were.append(was);
    }
    return were;
}

void FixtureClone::putStatics(quint32 id, const QMap<Key, uchar> &values, const QString &text)
{
    Show *show = qobject_cast<Show *>(m_core->doc()->function(id));
    QList<SceneValue> list;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        list.append(SceneValue(it.key().first, it.key().second, it.value()));
    TimelineEditor *timeline = m_core->timeline();
    const TimelineEditor::Edit edit(timeline, show, text);
    timeline->setStaticValues(show, list);
    timeline->touch(show);
}

QVariantMap FixtureClone::giveAll(const QList<Was> &were, Pairs &who, bool dry, QList<quint32> *changed)
{
    Doc *doc = m_core->doc();
    const QString text = tr("Programming copied from other fixtures");
    int scenes = 0, cuelists = 0;
    for (const Was &was : were)
    {
        const quint32 id = was.id;
        Function *function = doc->function(id);
        if (Cuelist *cuelist = qobject_cast<Cuelist *>(function))
        {
            // (one that stays the same makes no step to undo: undo() would
            // take back what somebody did before)
            const QList<Cuelist::Cue> had = was.cues;
            QList<Cuelist::Cue> cues = had;
            if (give(cues, cuelist->tracking(), who) == false || cues == had)
                continue;
            cuelists++;
            if (dry)
                continue;
            {
                const CuelistEditor::EditScope scope(m_core->cuelists(), id, text);
                cuelist->setCues(cues);
                m_core->cuelists()->touch(id);
            }
            if (cuelist->cues() != had)
                changed->append(id);
        }
        else if (qobject_cast<Show *>(function) != nullptr)
        {
            const QMap<Key, uchar> had = was.values;
            QMap<Key, uchar> values = had;
            QHash<Key, int> none;
            if (std::none_of(had.keyBegin(), had.keyEnd(), [&who](const Key &key) { return who.sources.contains(key.first); }))
                continue;
            giveValues(values, none, had, who);
            if (values == had)
                continue;
            scenes++;
            if (dry)
                continue;
            putStatics(id, values, text);
            changed->append(id);
        }
        else
        {
            EffectEditor *effects = m_core->effects();
            const EffectEditor::Look before = was.look;
            EffectEditor::Look look = before;
            if (give(look, who) == false || look == before)
                continue;
            scenes++;
            if (dry)
                continue;
            effects->putLook(id, look);
            effects->touch(id, before, text);
            if ((effects->look(id) == before) == false)
                changed->append(id);
        }
    }
    if (changed->isEmpty() == false && dry == false)
        doc->setModified();
    QStringList lost(who.lost.cbegin(), who.lost.cend());
    lost.sort(Qt::CaseInsensitive);
    return QVariantMap({ { "scenes", scenes }, { "cuelists", cuelists }, { "lost", lost },
                         { "skipped", who.skipped }, { "others", 0 } });
}

QVariantMap FixtureClone::preview(const QVariantList &from, const QVariantList &to)
{
    return run(toIds(from), toIds(to), true);
}

QVariantMap FixtureClone::copy(const QVariantList &from, const QVariantList &to)
{
    return run(toIds(from), toIds(to), false);
}

void FixtureClone::forgetHistories()
{
    CuelistEditor *cuelists = m_core->cuelists();
    for (const Function *function : m_core->doc()->functionsByType(Function::CuelistType))
        cuelists->dropUndo(function->id());
    m_core->timeline()->forgetHistory();
    m_core->effects()->forgetHistory();
}

QVariantMap FixtureClone::retype(const QList<PatchManager::NewType> &types, const std::function<void()> &apply)
{
    const Doc *doc = m_core->doc();
    PatchManager *patch = m_core->patch();
    PaletteManager *palettes = m_core->palettes();
    const bool dry = apply == nullptr;
    Pairs who;
    who.early = dry;
    // what each one is and what it will be, out of the show
    QList<QSharedPointer<Fixture>> outside;
    QList<PatchManager::Kept> kept;
    QVariantList wereProtected;
    int taken = 0;
    for (const PatchManager::NewType &type : types)
    {
        const Fixture *fxi = doc->fixture(type.id);
        if (fxi == nullptr)
            continue;
        kept.append(patch->keep(type.id));
        if (patch->isProtected(type.id))
            wereProtected.append(type.id);
        // what another model does on a special effect that fires is a guess
        bool other = false;
        const QString kind = patch->kindAfter(type, &other);
        const bool guess = other && (patch->isProtected(type.id) || PatchManager::protectedByDefault(kind));
        // (nobody knows what the channels of one without its definition did:
        // its programming stays by number, as the show has it)
        if (fxi->isStandIn() && guess == false)
            continue;
        const QSharedPointer<Fixture> before = kept.last().options;
        const QSharedPointer<Fixture> after = PatchManager::fixtureOf(type.def, type.mode, type.channels);
        after->setName(type.name.isEmpty() ? fxi->name() : type.name);
        outside << before << after;
        const FixtureMatch match = guess ? FixtureMatch::none(before.data(), after.data())
                                         : FixtureMatch(before.data(), after.data(), patch->aimMount(type.id),
                                                        patch->aimMount(type.id, nullptr, after.data()));
        if (match.isSame())
            continue;
        taken += guess ? 1 : 0;
        who.takers.append(type.id);
        who.sources.insert(type.id);
        who.sourceOf.insert(type.id, type.id);
        who.matches.insert(type.id, match);
    }

    const QList<Was> were = who.takers.isEmpty() ? QList<Was>() : all();
    QList<quint32> changed;
    if (dry)
    {
        QVariantMap result = giveAll(were, who, true, &changed);
        result.insert("taken", taken);
        return result;
    }

    m_changed.clear();
    m_placed.clear();
    m_retyped = true;
    QSet<quint32> ids;
    for (const PatchManager::Kept &was : std::as_const(kept))
        ids.insert(was.id);
    apply();
    // (parked off because it was a protected special effect: not any more)
    wereProtected.removeIf([patch](const QVariant &id) { return patch->isProtected(id.toUInt()); });
    m_core->safety()->unpark(wereProtected);
    // the options of its channels follow by what they do (by their name, the
    // engine has already moved them)
    for (const PatchManager::Kept &was : std::as_const(kept))
        if (who.matches.contains(was.id))
            patch->takeOptions(was, [&who, &was](quint32 channel) { return who.matches[was.id].source(channel); });
    const QSet<int> repaired = palettes->retype(who.matches);
    QVariantMap result = giveAll(were, who, false, &changed);
    palettes->refresh(repaired, &ids);
    forgetHistories();
    result.insert("taken", taken);
    return result;
}

QVariantMap FixtureClone::changeTo(const QVariantList &ids, const QString &manufacturer, const QString &model,
                                   const QString &mode, bool dry)
{
    PatchManager *patch = m_core->patch();
    QList<PatchManager::NewType> types;
    if (patch->planTypes(ids, manufacturer, model, mode, &types) == false)
        return QVariantMap({ { "error", patch->lastError() } });
    int moved = 0;
    for (const PatchManager::NewType &type : std::as_const(types))
    {
        const Fixture *fxi = m_core->doc()->fixture(type.id);
        moved += fxi->universe() != type.universe || fxi->address() != type.address ? 1 : 0;
    }
    QVariantMap result = dry ? retype(types, nullptr) : patch->changeTypes(types);
    result.insert("fixtures", int(types.count()));
    result.insert("moved", moved);
    return result;
}

QVariantMap FixtureClone::changePreview(const QVariantList &ids, const QString &manufacturer, const QString &model,
                                        const QString &mode)
{
    return changeTo(ids, manufacturer, model, mode, true);
}

QVariantMap FixtureClone::change(const QVariantList &ids, const QString &manufacturer, const QString &model,
                                 const QString &mode)
{
    return changeTo(ids, manufacturer, model, mode, false);
}

void FixtureClone::undo()
{
    if (std::exchange(m_retyped, false))
    {
        m_core->patchHistory()->undo();
        return;
    }

    // the last one first: two of them may share a hidden scene
    const QList<quint32> changed = std::exchange(m_changed, QList<quint32>());
    for (auto it = changed.crbegin(); it != changed.crend(); ++it)
    {
        const Function *function = m_core->doc()->function(*it);
        if (qobject_cast<const Cuelist *>(function) != nullptr)
            m_core->cuelists()->undo(*it);
        else if (qobject_cast<const Show *>(function) != nullptr)
            m_core->timeline()->undo(*it);
        else
            m_core->effects()->undo(*it);
    }
    m_core->palettes()->forgetPlaces(std::exchange(m_placed, QList<QPair<int, quint32>>()));
}

QVariantMap FixtureClone::duplicate(const QVariantList &ids, int copies, int universe, int address, bool programming)
{
    const QList<QPair<quint32, quint32>> made = m_core->patch()->duplicateFixtures(ids, copies, universe, address);
    QList<quint32> from, to;
    QVariantList fresh;
    for (const QPair<quint32, quint32> &pair : made)
    {
        to.append(pair.first);
        from.append(pair.second);
        fresh.append(pair.first);
    }
    QVariantMap result = programming ? run(from, to, false) : QVariantMap();
    m_changed.clear();
    m_placed.clear();
    result.insert("ids", fresh);
    return result;
}

int FixtureClone::toProgrammer(const QList<quint32> &from)
{
    Programmer *programmer = m_core->programmer();
    const PatchManager *patch = m_core->patch();
    Pairs who = pairs(from, programmer->selectionIds());
    // (the programmer never fires a protected special effect)
    who.takers.removeIf([&who, patch](quint32 taker) {
        if (patch->isProtected(taker) == false && patch->isProtected(who.sourceOf.value(taker)) == false)
            return false;
        who.matches.remove(taker);
        return true;
    });
    Programmer::Look look = programmer->look();
    QSet<quint32> has;
    for (auto it = look.values.cbegin(); it != look.values.cend(); ++it)
        has.insert(it.key().first);
    for (const FXScene::Layer &layer : std::as_const(look.fx))
        for (quint32 id : layer.fixtures)
            has.insert(id);
    int count = 0;
    for (quint32 taker : std::as_const(who.takers))
        count += has.contains(who.sourceOf.value(taker)) ? 1 : 0;
    if (count == 0)
        return 0;
    giveValues(look.values, look.refs, QMap<Key, uchar>(look.values), who);
    giveLayers(look.fx, who, &look.shared);
    giveHeld(look.held, who);
    programmer->putLook(look);
    return count;
}
