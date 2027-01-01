/*
  DMX Total Control
  liveupdate.cpp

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

#include "liveupdate.h"
#include "cuelisteditor.h"
#include "dtccore.h"
#include "palettemanager.h"
#include "patchmanager.h"
#include "programmer.h"

#include "fixture.h"
#include "inputoutputmap.h"
#include "universe.h"
#include "doc.h"

typedef Cuelist::Key Key;
typedef Cuelist::FxKey FxKey;

/** The slots of the FX $own that $changed takes whole: an FX isn't split, so
 *  one on pan alone doesn't take the place of a pan/tilt one */
static QSet<FxKey> slotsIn(const QList<FXScene::Layer> &own, const QSet<FxKey> &changed)
{
    QSet<FxKey> keys;
    for (const FXScene::Layer &layer : own)
    {
        const QStringList axes = Cuelist::fxAxes(layer.param);
        for (quint32 fixture : layer.fixtures)
        {
            QSet<FxKey> its;
            for (const QString &axis : axes)
                its.insert(FxKey(axis, fixture));
            if (changed.contains(its))
                keys.unite(its);
        }
    }
    return keys;
}

/** $layers on the slots $keys only */
static QList<FXScene::Layer> layersOn(const QList<FXScene::Layer> &layers, const QSet<FxKey> &keys)
{
    QList<FXScene::Layer> list;
    for (const FXScene::Layer &layer : layers)
    {
        const FXScene::Layer mine = CuelistEditor::layerWithout(layer, Cuelist::fxKeysOf(layer) - keys);
        if (mine.fixtures.isEmpty() == false)
            list.append(mine);
    }
    return list;
}

/** The same FX in the same places of its wave (whatever its link group) */
static bool sameFx(const FXScene::Layer &a, FXScene::Layer b)
{
    b.link = a.link;
    return a == b && a.samePlaces(b);
}

static QSet<FxKey> slotsOf(const QList<FXScene::Layer> &layers)
{
    QSet<FxKey> keys;
    for (const FXScene::Layer &layer : layers)
        keys.unite(Cuelist::fxKeysOf(layer));
    return keys;
}

LiveUpdate::LiveUpdate(DtcCore *core)
    : QObject(core)
    , m_core(core)
{
    connect(core->doc(), SIGNAL(clearing()), this, SLOT(forget()));
}

void LiveUpdate::forget()
{
    m_targets.clear();
}

bool LiveUpdate::read(quint32 function, quint32 cue, QMap<Key, uchar> &values, QHash<Key, int> &refs,
                      QList<FXScene::Layer> &fx) const
{
    const Cuelist *cuelist = qobject_cast<Cuelist *>(m_core->doc()->function(function));
    if (cuelist == nullptr)
    {
        QList<quint32> fixtures;
        return m_core->programmer()->readScene(function, values, fixtures, fx, refs);
    }
    const int index = cuelist->indexOfUid(cue);
    if (index < 0)
        return false;
    const Cuelist::State state = cuelist->trackedState(index);
    for (auto it = state.values.cbegin(); it != state.values.cend(); ++it)
        values.insert(it.key(), it.value());
    refs = state.palettes;
    fx = state.fx;
    return true;
}

QVariantMap LiveUpdate::offer()
{
    m_targets.clear();
    m_same.clear();
    m_sameFx.clear();
    m_sameHeld.clear();
    Doc *doc = m_core->doc();
    const Programmer *programmer = m_core->programmer();
    const QMap<Key, uchar> values = programmer->valuesIn(QStringList());
    const QHash<Key, int> refs = programmer->paletteRefs();
    const QList<FXScene::Layer> layers = programmer->fxIn(QStringList());
    const QSet<FxKey> changedFx = slotsOf(layers);

    // what each channel and FX of the programmer is in, and what an update takes
    QHash<Key, QSet<quint32>> holders;
    QHash<FxKey, QSet<quint32>> fxHolders;
    QSet<Key> held;
    QMap<int, QSet<Key>> palettes;
    // the palettes that would change a protected special effect that plays
    QSet<int> guarded;
    QVariantList rows;
    for (const QVariant &v : m_core->playingNow())
    {
        QVariantMap row = v.toMap();
        Target target;
        target.function = row.value("id").toUInt();
        target.key = QStringLiteral("scene:%1").arg(target.function);
        const Cuelist *cuelist = qobject_cast<Cuelist *>(doc->function(target.function));
        if (cuelist != nullptr)
        {
            const Cuelist::Status status = cuelist->status();
            if (status.current < 0)
                continue;
            target.cue = status.currentUid;
            target.key = QStringLiteral("cue:%1:%2").arg(target.function).arg(target.cue);
        }
        QMap<Key, uchar> own;
        QHash<Key, int> ownRefs;
        QList<FXScene::Layer> ownFx;
        if (read(target.function, target.cue, own, ownRefs, ownFx) == false)
            continue;
        for (auto it = ownRefs.cbegin(); it != ownRefs.cend(); ++it)
            if (m_core->patch()->isProtected(it.key().first))
                guarded.insert(it.value());

        for (auto it = values.cbegin(); it != values.cend(); ++it)
        {
            const auto mine = own.constFind(it.key());
            if (mine == own.cend())
                continue;
            holders[it.key()].insert(target.function);
            // (a cue has no padlocks)
            if (cuelist == nullptr && programmer->heldAmong({ it.key() }).isEmpty() == false)
            {
                if (doc->function(target.function)->heldFixtures().contains(it.key().first))
                    m_sameHeld.insert(it.key().first);
                else
                    target.held.insert(it.key());
            }
            const int palette = ownRefs.value(it.key(), -1);
            const int ref = refs.value(it.key(), -1);
            if (mine.value() == it.value())
                m_same.insert(it.key());
            if (mine.value() == it.value() && (ref < 0 || ref == palette))
            {
                held.insert(it.key());
                continue;
            }
            // (what plays would fire it at once)
            if (m_core->patch()->isProtected(it.key().first))
                continue;
            held.insert(it.key());
            target.channels.insert(it.key());
            // (a value that comes from another palette says nothing of this one;
            // and one that only follows its type would make it a fan)
            if (palette >= 0 && ref < 0 && m_core->palettes()->recordedOn(palette, it.key().first))
                palettes[palette].insert(it.key());
        }

        int fx = 0;
        for (const FXScene::Layer &layer : layersOn(layers, slotsIn(ownFx, changedFx)))
        {
            const QSet<FxKey> keys = Cuelist::fxKeysOf(layer);
            for (const FxKey &key : keys)
                fxHolders[key].insert(target.function);
            if (std::any_of(ownFx.cbegin(), ownFx.cend(), [&layer](const FXScene::Layer &l) { return sameFx(l, layer); }))
            {
                m_sameFx.unite(keys);
                continue;
            }
            target.fx.unite(keys);
            fx++;
        }
        if (target.channels.isEmpty() && target.fx.isEmpty() && target.held.isEmpty())
            continue;

        row.insert("key", target.key);
        row.insert("kind", cuelist != nullptr ? "cue" : "scene");
        row.insert("channels", int(target.channels.count()));
        row.insert("fx", fx);
        row.insert("held", int(programmer->heldAmong(target.held.values()).count()));
        rows.append(row);
        m_targets.append(target);
    }

    // how much of what each one changes is what the stage shows
    const QList<Universe *> universes = doc->inputOutputMap()->universes();
    const auto shows = [&](quint32 function, quint32 fixture, quint32 channel, const QSet<quint32> &among) {
        const Fixture *fxi = doc->fixture(fixture);
        // (a virtual dimmer has no channel of its own: every one that has it)
        if (among.count() == 1 || channel == QLCChannel::invalid() || fxi == nullptr ||
            fxi->universe() >= quint32(universes.count()))
            return true;
        return universes.at(int(fxi->universe()))->topFunction(fixture, channel, among) == function;
    };
    for (int i = 0; i < rows.count(); i++)
    {
        const Target &target = m_targets.at(i);
        int top = 0;
        for (const Key &key : target.channels + target.held)
            top += shows(target.function, key.first, key.second, holders.value(key)) ? 1 : 0;
        for (const FxKey &key : target.fx)
            top += shows(target.function, key.second, FXScene::channelFor(doc->fixture(key.second), key.first),
                         fxHolders.value(key)) ? 1 : 0;
        QVariantMap row = rows.at(i).toMap();
        row.insert("top", top);
        rows[i] = row;
    }

    for (auto it = palettes.cbegin(); it != palettes.cend(); ++it)
    {
        const QVariantMap palette = m_core->palettes()->palette(it.key());
        if (palette.isEmpty() || guarded.contains(it.key()))
            continue;
        Target target;
        target.palette = it.key();
        target.key = QStringLiteral("palette:%1").arg(it.key());
        target.channels = it.value();
        rows.append(QVariantMap({ { "key", target.key }, { "kind", "palette" }, { "name", palette.value("name") },
                                  { "code", palette.value("code") }, { "uses", palette.value("scenes") },
                                  { "channels", int(it.value().count()) }, { "fx", 0 }, { "top", 0 } }));
        m_targets.append(target);
    }

    int left = 0;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        left += held.contains(it.key()) ? 0 : 1;
    for (const FXScene::Layer &layer : layers)
    {
        const QSet<FxKey> keys = Cuelist::fxKeysOf(layer);
        left += std::all_of(keys.cbegin(), keys.cend(), [&](const FxKey &key) { return fxHolders.contains(key); }) ? 0 : 1;
    }
    return QVariantMap({ { "rows", rows }, { "left", left } });
}

void LiveUpdate::updateScene(quint32 id, const QHash<Key, uchar> &values, const QHash<Key, int> &refs,
                             const QList<FXScene::Layer> &ownFx, const QList<FXScene::Layer> &fx, const QSet<quint32> &held)
{
    // only what changes: the rest of the scene goes on as it is (a fade under
    // way, the order of its fixtures)
    Function *function = m_core->doc()->function(id);
    if (FXScene *scene = qobject_cast<FXScene *>(function))
    {
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            scene->setValue(it.key().first, it.key().second, it.value());
        if (fx.isEmpty() == false)
        {
            // the FX of the programmer instead of the ones on the same places,
            // in link groups of their own
            const QSet<FxKey> replaced = slotsOf(fx);
            QList<FXScene::Layer> layers;
            int links = 0;
            for (const FXScene::Layer &layer : ownFx)
            {
                links = qMax(links, layer.link);
                const FXScene::Layer rest = CuelistEditor::layerWithout(layer, replaced);
                if (rest.fixtures.isEmpty() == false)
                    layers.append(rest);
            }
            for (FXScene::Layer layer : fx)
            {
                if (layer.link > 0)
                    layer.link += links;
                layers.append(layer);
            }
            scene->setLayers(layers);
        }
    }
    else if (Scene *scene = qobject_cast<Scene *>(function))
    {
        for (auto it = values.cbegin(); it != values.cend(); ++it)
            scene->setValue(it.key().first, it.key().second, it.value());
    }
    function->setHeldFixtures(function->heldFixtures() + held);
    m_core->palettes()->mergeSceneRefs(id, refs, values.keys());
    m_core->doc()->setModified();
    emit m_core->programmer()->sceneUpdated(id);
}

QVariantMap LiveUpdate::apply(const QStringList &keys, bool cueOnly)
{
    const Programmer *programmer = m_core->programmer();
    const QList<Target> targets = std::exchange(m_targets, QList<Target>());
    // (as they were: a palette updated takes the values of the programmer)
    const QHash<Key, int> refs = programmer->paletteRefs();
    QStringList done;

    // the palettes first: what uses them follows
    QHash<int, QSet<Key>> palettes;
    for (const Target &target : targets)
    {
        if (target.palette < 0 || keys.contains(target.key) == false ||
            m_core->palettes()->updateChannels(target.palette, target.channels) == false)
            continue;
        palettes.insert(target.palette, target.channels);
        done.append(target.key);
    }

    const QMap<Key, uchar> now = programmer->valuesIn(QStringList());
    const QList<FXScene::Layer> layers = programmer->fxIn(QStringList());
    for (const Target &target : targets)
    {
        QMap<Key, uchar> own;
        QHash<Key, int> ownRefs;
        QList<FXScene::Layer> ownFx;
        if (target.palette >= 0 || keys.contains(target.key) == false ||
            read(target.function, target.cue, own, ownRefs, ownFx) == false)
            continue;

        // (what it still has, of what the programmer still has)
        QHash<Key, uchar> values;
        QHash<Key, int> its;
        bool followed = false;
        for (const Key &key : target.channels)
        {
            if (now.contains(key) == false || own.contains(key) == false)
                continue;
            if (palettes.value(ownRefs.value(key, -1)).contains(key))
            {
                followed = true;
                continue;
            }
            values.insert(key, now.value(key));
            if (refs.contains(key))
                its.insert(key, refs.value(key));
        }
        const QList<FXScene::Layer> fx = layersOn(layers, slotsIn(ownFx, slotsOf(layers)) & target.fx);
        const QSet<quint32> held = programmer->heldAmong(target.held.values());
        if (values.isEmpty() && fx.isEmpty() && held.isEmpty())
        {
            if (followed)
                done.append(target.key);
            continue;
        }
        if (const Cuelist *cuelist = qobject_cast<Cuelist *>(m_core->doc()->function(target.function)))
        {
            if (m_core->cuelists()->updateCue(target.function, cuelist->indexOfUid(target.cue),
                                              { { "cueOnly", cueOnly } }, values, its, fx) == false)
                continue;
        }
        else
        {
            updateScene(target.function, values, its, ownFx, fx, held);
        }
        done.append(target.key);
    }

    // what the programmer has now, which may have changed since the offer
    offer();
    m_targets.clear();
    bool all = done.isEmpty() == false && (slotsOf(layers) - m_sameFx).isEmpty();
    for (auto it = now.cbegin(); it != now.cend() && all; ++it)
        all = m_same.contains(it.key());
    for (const QVariant &fid : programmer->heldFixtures())
        all = all && m_sameHeld.contains(fid.toUInt());
    return QVariantMap({ { "done", done }, { "all", all } });
}
