/*
  DMX Total Control
  patchhistory.cpp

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

#include <QSignalBlocker>
#include <algorithm>

#include "inputoutputmap.h"
#include "fixture.h"
#include "doc.h"

#include "patchhistory.h"
#include "dmxinputs.h"
#include "palettemanager.h"
#include "dtccore.h"

/** The ones that aren't the same in both */
template <typename T, typename Same = std::equal_to<T>>
static QSet<quint32> differing(const QHash<quint32, T> &a, const QHash<quint32, T> &b, const Same &same = Same())
{
    QSet<quint32> ids;
    for (auto it = a.cbegin(); it != a.cend(); ++it)
    {
        const auto other = b.constFind(it.key());
        if (other == b.cend() || same(it.value(), other.value()) == false)
            ids.insert(it.key());
    }
    for (auto it = b.cbegin(); it != b.cend(); ++it)
        if (a.contains(it.key()) == false)
            ids.insert(it.key());
    return ids;
}

static bool samePlace(const FixturePreviewItem &a, const FixturePreviewItem &b)
{
    return a.m_baseItem.m_position == b.m_baseItem.m_position && a.m_baseItem.m_rotation == b.m_baseItem.m_rotation;
}

/** The palette $id of $list, or null */
template <typename T> static const T *paletteOf(const QList<T> &list, int id)
{
    const auto it = std::find_if(list.cbegin(), list.cend(), [id](const T &palette) { return palette.id == id; });
    return it != list.cend() ? &*it : nullptr;
}

PatchHistory::PatchHistory(DtcCore *core)
    : QObject(core)
    , m_core(core)
{
    m_clock.start();
    connect(core->doc(), SIGNAL(clearing()), this, SLOT(forget()));
    connect(core->doc(), SIGNAL(loaded()), this, SLOT(forget()));
    connect(core->patch(), &PatchManager::stageShifted, this, [this](qreal dx, qreal dy) { m_shift += QPointF(dx, dy); });
}

QVariantMap PatchHistory::history() const
{
    const bool canUndo = m_done > 0, canRedo = m_done < m_changes.count();
    return { { "canUndo", canUndo },
             { "canRedo", canRedo },
             { "undo", canUndo ? m_changes.at(m_done - 1).text : QString() },
             { "redo", canRedo ? m_changes.at(m_done).text : QString() } };
}

void PatchHistory::forget()
{
    if (m_changes.isEmpty())
        return;
    m_changes.clear();
    m_done = 0;
    emit changed();
}

/*********************************************************************
 * The changes
 *********************************************************************/

template <typename With> void PatchHistory::eachMap(const With &with) const
{
    PatchManager *patch = m_core->patch();
    with(patch->m_numbers, &State::numbers);
    with(patch->m_shapes, &State::shapes);
    with(patch->m_icons, &State::icons);
    with(patch->m_importIcons, &State::importIcons);
    with(patch->m_importTypes, &State::importTypes);
    with(patch->m_importIds, &State::importIds);
    with(patch->m_effectKinds, &State::effectKinds);
    with(patch->m_aims, &State::aims);
    with(patch->m_effects, &State::effects);
}

PatchHistory::State PatchHistory::state(const QSet<quint32> &ids, bool programs) const
{
    const Doc *doc = m_core->doc();
    const PatchManager *patch = m_core->patch();
    const StageItems *stage = m_core->stage();
    const MonitorProperties *monitor = m_core->doc()->monitorProperties();
    State now;
    for (const Fixture *fxi : doc->fixtures())
    {
        now.all.insert(fxi->id());
        if (ids.contains(fxi->id()))
            now.fixtures.insert(fxi->id(), patch->keep(fxi->id()));
    }
    eachMap([&now](const auto &map, auto member) { now.*member = map; });
    for (quint32 id : monitor->fixtureItemsID())
        now.places.insert(id, monitor->fixtureProperties(id));
    now.grid = monitor->gridSize();
    for (const FixtureGroup *group : doc->fixtureGroups())
        now.groups.insert(group->id(), groupOf(group));
    now.order = patch->m_groupOrder;
    now.selections = patch->m_selections;
    now.items = stage->m_items;
    now.picture = stage->m_picture;
    now.locked = stage->m_locked;
    now.parks = parks(ids);
    now.stop = m_core->safety()->showStopGroups();
    now.inputs = m_core->dmxInputs()->ruled();
    if (programs)
    {
        now.functions = functions();
        now.palettes = m_core->palettes()->m_palettes;
    }
    return now;
}

bool PatchHistory::differs(const State &a, const State &b) const
{
    bool same = a.order == b.order && a.selections == b.selections && a.grid == b.grid && a.items == b.items &&
                a.picture == b.picture && a.locked == b.locked;
    eachMap([&](const auto &, auto member) { same = same && a.*member == b.*member; });
    return same == false || differing(a.fixtures, b.fixtures).isEmpty() == false ||
           differing(a.places, b.places, samePlace).isEmpty() == false || differing(a.groups, b.groups).isEmpty() == false;
}

QHash<quint32, FixtureClone::Was> PatchHistory::functions() const
{
    QHash<quint32, FixtureClone::Was> list;
    for (Function *function : m_core->doc()->functions())
    {
        FixtureClone::Was was;
        if (m_core->clone()->read(function, &was))
            list.insert(was.id, was);
    }
    return list;
}

QList<SafetyManager::ParkEntry> PatchHistory::parks(const QSet<quint32> &ids) const
{
    QList<SafetyManager::ParkEntry> parks = m_core->safety()->parks();
    parks.removeIf([&ids](const SafetyManager::ParkEntry &park) { return ids.contains(park.fixture) == false; });
    return parks;
}

PatchHistory::Group PatchHistory::groupOf(const FixtureGroup *group)
{
    return { group->name(), group->size(), group->headsMap() };
}

QSet<quint32> PatchHistory::retyped(const State &a, const State &b)
{
    QSet<quint32> ids;
    for (const PatchManager::Kept &was : a.fixtures)
        if (b.fixtures.contains(was.id) && b.fixtures.value(was.id).sameType(was) == false)
            ids.insert(was.id);
    return ids;
}

bool PatchHistory::uses(const FixtureClone::Was &was, const QSet<quint32> &ids)
{
    const auto among = [&ids](const auto &keys) {
        return std::any_of(keys.keyBegin(), keys.keyEnd(), [&ids](const auto &key) { return ids.contains(key.first); });
    };
    const auto layers = [&ids](const QList<FXScene::Layer> &fx) {
        return std::any_of(fx.cbegin(), fx.cend(), [&ids](const FXScene::Layer &layer) {
            return std::any_of(layer.fixtures.cbegin(), layer.fixtures.cend(), [&ids](quint32 id) { return ids.contains(id); });
        });
    };
    return among(was.values) || among(was.look.values) || layers(was.look.fx) ||
           std::any_of(was.look.steps.cbegin(), was.look.steps.cend(), [&ids](const ChaserStep &step) {
               return std::any_of(step.values.cbegin(), step.values.cend(),
                                  [&ids](const SceneValue &scv) { return ids.contains(scv.fxi); });
           }) ||
           std::any_of(was.cues.cbegin(), was.cues.cend(), [&](const Cuelist::Cue &cue) {
               return among(cue.values) || layers(cue.fx) ||
                      std::any_of(cue.releases.cbegin(), cue.releases.cend(),
                                  [&ids](const Cuelist::Key &key) { return ids.contains(key.first); }) ||
                      std::any_of(cue.fixtureTimes.keyBegin(), cue.fixtureTimes.keyEnd(),
                                  [&ids](quint32 id) { return ids.contains(id); });
           });
}

void PatchHistory::dropSame(State &a, State &b)
{
    const QSet<quint32> changed = differing(a.functions, b.functions), types = retyped(a, b);
    for (quint32 id : a.functions.keys())
    {
        if (changed.contains(id))
            continue;
        if (types.isEmpty() == false && uses(a.functions.value(id), types))
            b.functions[id] = a.functions.value(id); // (one copy)
        else
            a.functions.remove(id);
    }
    b.functions.removeIf([&](QHash<quint32, FixtureClone::Was>::iterator it) {
        return changed.contains(it.key()) == false && a.functions.contains(it.key()) == false;
    });
    if (a.palettes == b.palettes)
    {
        b.palettes = a.palettes;
        if (types.isEmpty())
        {
            a.palettes.clear();
            b.palettes.clear();
        }
    }
}

qsizetype PatchHistory::weight(const Change &change)
{
    qsizetype values = 0;
    for (const State *state : { &change.before, &change.after })
        for (const FixtureClone::Was &was : state->functions)
        {
            values += was.values.count() + was.look.values.count();
            for (const ChaserStep &step : was.look.steps)
                values += step.values.count();
            for (const Cuelist::Cue &cue : was.cues)
                values += cue.values.count();
        }
    return values;
}

std::shared_ptr<void> PatchHistory::record(const QString &text, const QVariantList &ids, const QString &key, bool programs)
{
    // (nor while a show opens or closes)
    if (m_busy || m_core->patch()->loading() || m_core->doc()->isClearingOrLoading())
        return nullptr;
    m_busy = true;
    m_shift = QPointF();
    QSet<quint32> about;
    QString whole = key;
    for (const QVariant &id : ids)
    {
        about.insert(id.toUInt());
        whole += key.isEmpty() ? QString() : QLatin1Char(' ') + id.toString();
    }
    const State before = state(about, programs);
    return std::shared_ptr<void>(nullptr, [this, text, whole, before, about, programs](void *) {
        close(text, whole, before, about, programs);
    });
}

void PatchHistory::close(const QString &text, const QString &key, const State &before, QSet<quint32> ids, bool programs)
{
    m_busy = false;
    for (const Fixture *fxi : m_core->doc()->fixtures())
        if (before.all.contains(fxi->id()) == false)
            ids.insert(fxi->id());
    Change change { text, key, m_clock.elapsed(), before, state(ids, programs), m_shift };
    if (differs(change.before, change.after) == false)
        return;
    m_changes.resize(m_done);
    Change *last = m_changes.isEmpty() ? nullptr : &m_changes.last();
    if (last != nullptr && key.isEmpty() == false && last->key == key && change.at - last->at < 1000 && programs == false)
    {
        change.after.functions = last->after.functions;
        change.after.palettes = last->after.palettes;
        last->after = change.after;
        last->shift += change.shift;
        // (there and back within the second: nothing to undo)
        if (differs(last->before, last->after) == false)
            m_changes.removeLast();
    }
    else
    {
        dropSame(change.before, change.after);
        // (most changes move nothing: one copy)
        if (differing(change.before.places, change.after.places, samePlace).isEmpty())
            change.after.places = change.before.places;
        m_changes.append(change);
        // shortcut: at most 100 changes, and 2 million values of scenes in them
        // (some 120 MB); keep only what each change moves if big shows need more
        qsizetype values = 0;
        for (const Change &one : std::as_const(m_changes))
            values += weight(one);
        while (m_changes.count() > 100 || (values > 2000000 && m_changes.count() > 1))
            values -= weight(m_changes.takeFirst());
    }
    m_done = int(m_changes.count());
    // (what it took to read the show isn't time between two changes)
    if (m_changes.isEmpty() == false)
        m_changes.last().at = m_clock.elapsed();
    emit changed();
}

/*********************************************************************
 * There and back
 *********************************************************************/

bool PatchHistory::possible(const State &from, const State &to) const
{
    const Doc *doc = m_core->doc();
    for (const PatchManager::Kept &was : from.fixtures)
        if (doc->fixture(was.id) == nullptr || (m_core->patch()->keep(was.id) == was) == false)
            return false;
    for (const PatchManager::Kept &was : to.fixtures)
    {
        const bool comes = from.fixtures.contains(was.id) == false;
        if (comes ? doc->fixture(was.id) != nullptr
                  : was.options->universe() >= m_core->doc()->inputOutputMap()->universesCount())
            return false;
        for (quint32 c = 0; c < was.options->channels(); c++)
        {
            const quint32 user = doc->fixtureForAddress(was.options->universeAddress() + c);
            if (user != Fixture::invalidId() && from.fixtures.contains(user) == false)
                return false;
        }
    }
    return std::none_of(to.groups.keyBegin(), to.groups.keyEnd(), [&](quint32 id) {
        return from.groups.contains(id) == false && doc->fixtureGroup(id) != nullptr;
    });
}

bool PatchHistory::travel(bool back)
{
    if (m_busy || (back ? m_done == 0 : m_done == m_changes.count()))
        return false;
    Change &change = m_changes[back ? m_done - 1 : m_done];
    State &from = back ? change.after : change.before;
    State &to = back ? change.before : change.after;
    if (possible(from, to) == false)
    {
        forget();
        emit message(tr("The patch has changed another way since then: there is nothing to undo any more"));
        return false;
    }
    m_busy = true;

    Doc *doc = m_core->doc();
    PatchManager *patch = m_core->patch();
    PaletteManager *palettes = m_core->palettes();
    FixtureClone *clone = m_core->clone();
    StageItems *stage = m_core->stage();
    MonitorProperties *monitor = doc->monitorProperties();

    // the fixtures that change, and the ones that come, go or have other
    // channels: what the scenes do with these goes with them
    const QSet<quint32> ids = differing(from.fixtures, to.fixtures);
    const QSet<quint32> others = differing(from.fixtures, to.fixtures, [](const PatchManager::Kept &a, const PatchManager::Kept &b) {
        return a.sameType(b);
    });
    const bool programs = others.isEmpty() == false || from.functions.isEmpty() == false || from.palettes.isEmpty() == false;
    QHash<quint32, FixtureClone::Was> had;
    QList<PaletteManager::Palette> hadPalettes;
    if (programs)
    {
        had = functions();
        hadPalettes = palettes->m_palettes;
    }
    // no special effect loses its protection here, as it isn't asked: only one
    // that is another model again, once every fixture has its address
    QSet<quint32> until;
    QStringList stay;
    for (quint32 id : ids + differing(from.effects, to.effects))
    {
        const Fixture *fxi = doc->fixture(id);
        if (fxi == nullptr || from.fixtures.contains(id) != to.fixtures.contains(id) || patch->isProtected(id) == false ||
            to.effects.value(id).protect)
            continue;
        if (to.fixtures.contains(id) && PatchManager::sameModel(fxi, to.fixtures.value(id).options.data()) == false)
        {
            until.insert(id);
            continue;
        }
        to.effects[id].protect = true;
        stay.append(fxi->name());
    }
    // (a special effect protected, or not any more, is parked another way)
    const QSet<quint32> parked = others + differing(from.effects, to.effects, [](const PatchManager::EffectSetup &a, const PatchManager::EffectSetup &b) {
        return a.protect == b.protect;
    });
    from.parks = parks(parked);

    // a group that isn't as this change left it any more (another effect that
    // took its place) stays as it is
    int left = 0;
    QSet<quint32> groups = differing(from.groups, to.groups);
    groups.removeIf([&](quint32 id) {
        const FixtureGroup *now = doc->fixtureGroup(id);
        const bool stale = from.groups.contains(id) && (now == nullptr || (groupOf(now) == from.groups.value(id)) == false);
        left += stale ? 1 : 0;
        return stale;
    });

    // the fixtures of another type from now on, as FixtureClone::retype():
    // what was programmed on them since follows by what their channels do
    FixtureClone::Pairs who;
    for (quint32 id : retyped(from, to))
    {
        const PatchManager::Kept was = from.fixtures.value(id), then = to.fixtures.value(id);
        const bool guess = (patch->isProtected(id) || to.effects.value(id).protect) &&
                           PatchManager::sameModel(was.options.data(), then.options.data()) == false;
        const bool unknown = was.standIn.isEmpty() == false || then.standIn.isEmpty() == false;
        if (unknown && guess == false && was.options->channels() == then.options->channels())
            continue;
        const FixtureMatch match = guess || unknown
                                       ? FixtureMatch::none(was.options.data(), then.options.data())
                                       : FixtureMatch(was.options.data(), then.options.data(), patch->aimMount(id),
                                                      patch->aimMount(id, nullptr, then.options.data()));
        if (match.isSame())
            continue;
        who.takers.append(id);
        who.sources.insert(id);
        who.sourceOf.insert(id, id);
        who.matches.insert(id, match);
    }

    // what goes
    for (quint32 id : others)
        if (to.fixtures.contains(id) == false)
            doc->deleteFixture(id);
    for (quint32 id : std::as_const(groups))
        if (to.groups.contains(id) == false)
            doc->deleteFixtureGroup(id);

    // the fixtures: what is said of each one before its first frame (its
    // protection), and again after (on the way its kind was another one for a
    // moment). The ones that come, once the others have left their addresses
    const auto putMaps = [&](const QSet<quint32> &stillProtected) {
        eachMap([&](auto &map, auto member) {
            const auto &wanted = to.*member;
            for (quint32 id : differing(from.*member, wanted) + ids)
            {
                const auto it = wanted.constFind(id);
                if (it == wanted.cend())
                    map.remove(id);
                else
                    map.insert(id, it.value());
            }
        });
        for (quint32 id : stillProtected)
            patch->m_effects[id].protect = true;
    };
    patch->m_restoring = true;
    putMaps(until);
    for (bool comes : { false, true })
        for (quint32 id : ids)
            if (to.fixtures.contains(id) && from.fixtures.contains(id) != comes)
                patch->putBack(to.fixtures.value(id));
    putMaps({});
    patch->m_restoring = false;

    // the plan
    for (quint32 id : differing(from.places, to.places, samePlace))
    {
        if (to.places.contains(id))
            monitor->setFixtureProperties(id, to.places.value(id));
        else
            monitor->removeFixture(id);
    }
    const QPointF shift = back ? -change.shift : change.shift;
    if (from.grid != to.grid)
    {
        monitor->setGridSize(to.grid);
        emit patch->stageSizeChanged();
    }
    if (shift.isNull() == false)
    {
        for (quint32 id : monitor->genericItemsID())
            monitor->setItemPosition(id, monitor->itemPosition(id) + QVector3D(float(shift.x()), float(shift.y()), 0));
        // (the point Follow aims at, and those of the palettes)
        emit patch->stageShifted(shift.x(), shift.y());
    }
    if (from.items != to.items || from.picture != to.picture || from.locked != to.locked)
    {
        stage->m_items = to.items;
        stage->m_picture = to.picture;
        stage->m_locked = to.locked;
        stage->touched();
    }

    // the outputs know the protected special effects before anything fires them
    emit patch->protectionChanged();
    doc->refreshChannelCapabilities();
    if (parked.isEmpty() == false)
    {
        QList<SafetyManager::ParkEntry> put = to.parks;
        put.removeIf([&parked](const SafetyManager::ParkEntry &park) { return parked.contains(park.fixture) == false; });
        // (a special effect parked since stays parked, off)
        QSet<quint32> others = parked;
        QVariantList off;
        for (quint32 id : parked)
        {
            if (patch->isProtected(id) && m_core->safety()->isParked(id) &&
                std::none_of(put.cbegin(), put.cend(), [id](const SafetyManager::ParkEntry &park) { return park.fixture == id; }))
            {
                others.remove(id);
                off.append(id);
            }
        }
        m_core->safety()->putParks(others, put);
        if (off.isEmpty() == false)
            m_core->safety()->parkOff(off);
    }

    QVariantList stop;
    for (quint32 id : std::as_const(groups))
    {
        if (to.groups.contains(id) == false)
            continue;
        const Group was = to.groups.value(id);
        FixtureGroup *group = doc->fixtureGroup(id);
        const bool comes = group == nullptr;
        if (comes)
            group = new FixtureGroup(doc);
        // (as setGroupFixtures: a mapping that plays on it reads it in the
        // timer thread, and it tells the others once)
        doc->inputOutputMap()->claimUniverses();
        {
            const QSignalBlocker blocker(group);
            group->reset();
            group->setName(was.name);
            group->setSize(was.size);
            for (auto it = was.heads.cbegin(); it != was.heads.cend(); ++it)
                group->assignHead(it.key(), it.value());
        }
        doc->inputOutputMap()->releaseUniverses(false);
        if (comes)
        {
            doc->addFixtureGroup(group, id);
            if (to.stop.contains(id))
                stop.append(id);
        }
        else
        {
            group->setSize(was.size);
        }
    }
    if (stop.isEmpty() == false)
        m_core->safety()->setShowStopGroups(m_core->safety()->showStopGroups() + stop);
    if (from.order != to.order)
        patch->m_groupOrder = to.order;
    if (from.selections != to.selections)
        patch->m_selections = to.selections;
    m_core->dmxInputs()->ruleAgain(to.inputs, QSet<quint32>(to.all).subtract(from.all));

    // the programming: what is still as this change left it. (The palettes
    // before the plan is told: those with a point follow it). When fixtures
    // only go, it has gone with them
    const bool brings = others.isEmpty() ||
                        std::any_of(others.cbegin(), others.cend(), [&to](quint32 id) { return to.fixtures.contains(id); });
    QSet<int> repaired = who.takers.isEmpty() ? QSet<int>() : palettes->retype(who.matches);
    for (const PaletteManager::Palette &wanted : std::as_const(to.palettes))
    {
        const PaletteManager::Palette *was = paletteOf(from.palettes, wanted.id), *now = paletteOf(hadPalettes, wanted.id);
        PaletteManager::Palette *its = palettes->find(wanted.id);
        if (was == nullptr || now == nullptr || its == nullptr)
            continue;
        if ((*now == *was) == false)
            left += brings && (*was == wanted) == false ? 1 : 0;
        else if ((*its == wanted) == false)
        {
            *its = wanted;
            repaired.insert(wanted.id);
        }
    }
    if (who.takers.isEmpty() == false)
    {
        QList<FixtureClone::Was> since;
        for (const FixtureClone::Was &now : std::as_const(had))
        {
            const Function::Type type = doc->function(now.id)->type();
            if (type != Function::EFXType && type != Function::CurveFXType &&
                (from.functions.contains(now.id) == false || (now == from.functions.value(now.id)) == false))
                since.append(now);
        }
        QList<quint32> adapted;
        clone->giveAll(since, who, false, &adapted);
    }
    for (const FixtureClone::Was &wanted : std::as_const(to.functions))
    {
        Function *function = doc->function(wanted.id);
        if (function == nullptr || had.contains(wanted.id) == false)
            continue;
        FixtureClone::Was now;
        const FixtureClone::Was was = from.functions.value(wanted.id);
        if ((had.value(wanted.id) == was) == false)
            left += brings && (was == wanted) == false ? 1 : 0;
        else if (clone->read(function, &now) == false || (now == wanted) == false)
            clone->put(wanted);
    }
    if (programs)
    {
        palettes->refresh(repaired, &ids);
        clone->forgetHistories();
    }

    doc->setModified();
    patch->shareOrder();
    patch->m_shiftingStage = shift.isNull() == false;
    patch->notifyFixtures();
    patch->m_shiftingStage = false;
    emit patch->groupsChanged();
    emit patch->selectionsChanged();

    // (the way back brings what there was now: a fixture taken away again may
    // have been programmed since)
    if (programs)
    {
        from.functions = had;
        from.palettes = hadPalettes;
        to.functions = functions();
        to.palettes = palettes->m_palettes;
        dropSame(from, to);
    }
    m_busy = false;
    m_done += back ? -1 : 1;
    emit changed();
    if (left > 0)
        emit message(tr("%n scene(s), cuelist(s), palette(s) or group(s) changed since then keep what they have now", "", left));
    if (stay.isEmpty() == false)
    {
        QStringList names = stay.mid(0, 6);
        if (stay.count() > names.count())
            names.append(QStringLiteral("…"));
        emit message(tr("Still protected: %1 (Patch › Special effect takes the protection off)").arg(names.join(QStringLiteral(", "))));
    }
    return true;
}
