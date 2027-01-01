/*
  DMX Total Control
  fixtureclone.h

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

#ifndef FIXTURECLONE_H
#define FIXTURECLONE_H

#include <QObject>
#include <QVariant>
#include <QHash>
#include <QList>
#include <QMap>
#include <QSet>
#include <QSharedPointer>
#include <functional>
#include <tuple>

#include "palettemanager.h"
#include "patchmanager.h"
#include "effecteditor.h"
#include "safetymanager.h"
#include "cuelist.h"

class DtcCore;
class Fixture;

/**
 * What the values of a fixture are on another one: the same on one of its
 * type; on another type, by what its channels do. Pan and tilt by degrees, the
 * steps (gobos, shutter, macros) by their name or what they do, the colour as
 * a whole when the emitters aren't the same ones.
 */
class FixtureMatch
{
public:
    typedef QMap<quint32, uchar> Values;

    FixtureMatch() = default;
    FixtureMatch(const DtcCore *core, const Fixture *from, const Fixture *to);
    /** The same with how far each one moves: fixtures that aren't in the show */
    FixtureMatch(const Fixture *from, const Fixture *to, const AimMount &fromMount, const AimMount &toMount);
    /** Nothing of the first one says what the other one does */
    static FixtureMatch none(const Fixture *from, const Fixture *to);

    const Fixture *from() const { return m_from; }
    const Fixture *to() const { return m_to; }
    /** The channel of the first one that $channel of the other one takes its
     *  options (limits, fades) from, or QLCChannel::invalid() */
    quint32 source(quint32 channel) const;
    /** Whether an FX on $param goes on on the other one */
    bool takes(const QString &param) const;
    /** $given (channel -> value) on the other one. $state: all that the fixture
     *  has then (a colour, or a fine channel, says nothing alone). $lost gets
     *  the names of the channels, or of the steps, with nothing like them */
    Values values(const Values &given, const Values &state, QSet<QString> *lost) const;
    /** The channels of the other one that do what the channels $given do */
    QSet<quint32> channels(const QSet<quint32> &given) const;
    /** The ones whose value is worked out here, whatever a palette says: the
     *  colour of one that dims with it, below full in $state; and, unless the
     *  palette knows its type ($typed), other degrees and another shutter */
    QSet<quint32> own(const Values &state, bool typed) const;
    bool isSame() const { return m_same; }

private:
    struct Axis
    {
        quint32 from, fromFine, to, toFine;
        /** the travel of the first one over the travel of the other */
        qreal ratio;
    };
    const Fixture *m_from = nullptr;
    const Fixture *m_to = nullptr;
    bool m_same = true;
    bool m_none = false;
    QList<Axis> m_axes;
    /** each other channel of the second one, and the one it takes its value from */
    QMap<quint32, quint32> m_source;
    /** what the colour as a whole comes from, and goes to */
    QSet<quint32> m_fromColour, m_toColour;
    /** the dimmer of the first one, when the other only dims with its colour */
    quint32 m_level = 0xFFFFFFFF;
    /** the dimmers of the other one, when the first only dims with its
     *  colour, and the emitters of that one: open with them */
    QList<quint32> m_open;
    QSet<quint32> m_emitters;
    /** the shutters of the other one, open; and whether what lights the first
     *  one (m_light) opens them: that one needs no shutter to shine */
    QMap<quint32, uchar> m_shutter;
    QSet<quint32> m_light;
    bool m_opens = false;
};

/**
 * Copies of fixtures, and the programming of some fixtures on others: these do
 * the same as those in the scenes, steps, cues, palettes and FX.
 */
class FixtureClone : public QObject
{
    Q_OBJECT
    friend class PatchHistory;

public:
    explicit FixtureClone(DtcCore *core);

    /**
     * What copy() would do: { scenes, cuelists (how many change), lost (the
     * names of what has nothing like it), skipped (the pairs left out:
     * protected special effects, or fixtures without their definition, of
     * another type), others (the Move, Curve and Colour FX the sources are in,
     * never copied) }
     */
    Q_INVOKABLE QVariantMap preview(const QVariantList &from, const QVariantList &to);
    /** The fixtures $to do the same as the fixtures $from, one to one in their
     *  order (when $from ends, from its first one again), in everything these
     *  are in; what $to had there goes. @return as preview() */
    Q_INVOKABLE QVariantMap copy(const QVariantList &from, const QVariantList &to);
    /** Takes back the last copy(), in every scene and cuelist it changed; or
     *  the last change(), the fixtures too */
    Q_INVOKABLE void undo();

    /** What change() would do: as preview(), and fixtures (how many change),
     *  moved (how many get another address), taken (the protected special
     *  effects that lose what the scenes did with them); error: why it can't */
    Q_INVOKABLE QVariantMap changePreview(const QVariantList &ids, const QString &manufacturer, const QString &model,
                                          const QString &mode);
    /** The fixtures $ids are another model, or mode, from now on: they go on
     *  doing what they did. @return as changePreview() */
    Q_INVOKABLE QVariantMap change(const QVariantList &ids, const QString &manufacturer, const QString &model,
                                   const QString &mode);
    /** The programming of the fixtures of $types follows them: $apply changes
     *  them (null: only what it would do). @return as preview(), and taken */
    QVariantMap retype(const QList<PatchManager::NewType> &types, const std::function<void()> &apply);
    /** $copies of each fixture, patched from an address on
     *  (PatchManager::duplicateFixtures); $programming: they do the same as
     *  theirs. @return as preview(), and ids: the new ones */
    Q_INVOKABLE QVariantMap duplicate(const QVariantList &ids, int copies, int universe, int address,
                                      bool programming);

    /** The programmer: the selection takes the values and the FX the fixtures
     *  $from have in it. @return how many fixtures got something */
    int toProgrammer(const QList<quint32> &from);

signals:
    /** Another show: nothing to undo, and the fixtures were of the other one */
    void forgotten();

private slots:
    void forget();

private:
    typedef Cuelist::Key Key;
    /** Who takes from whom */
    struct Pairs
    {
        QList<quint32> takers;
        QHash<quint32, quint32> sourceOf;
        QHash<quint32, FixtureMatch> matches;
        QSet<quint32> sources;
        /** the fixtures don't have their new type yet: their palettes say
         *  nothing of it */
        bool early = false;
        int skipped = 0;
        QSet<QString> lost;
    };
    Pairs pairs(const QList<quint32> &from, const QList<quint32> &to) const;
    /** The takers get what their sources have, instead of what they had.
     *  $state: all the values there are then */
    void giveValues(QMap<Key, uchar> &values, QHash<Key, int> &refs, const QMap<Key, uchar> &state, Pairs &pairs) const;
    /** $shared: the link groups that share their places (Programmer::Look):
     *  the copies of one do too */
    void giveLayers(QList<FXScene::Layer> &layers, Pairs &pairs, QSet<int> *shared = nullptr) const;
    /** Held still («Fijar») as their sources */
    static void giveHeld(QSet<quint32> &held, const Pairs &pairs);
    /** @return whether a source is in it: only then it is changed */
    bool give(EffectEditor::Look &look, Pairs &pairs) const;
    bool give(QList<Cuelist::Cue> &cues, bool tracking, Pairs &pairs) const;
    QVariantMap run(const QList<quint32> &from, const QList<quint32> &to, bool dry);
    /** What a function has, to put it back */
    struct Was
    {
        quint32 id;
        EffectEditor::Look look;
        QList<Cuelist::Cue> cues;
        QMap<Key, uchar> values;
        /** the heads of a Move FX: fixture, head, mode, direction, offset (the
         *  fixtures of a Curve FX are in its look) */
        QList<std::tuple<quint32, int, int, int, int>> heads;
        bool operator==(const Was &other) const;
    };
    /** @return false: it has nothing of the fixtures by itself */
    bool read(Function *function, Was *was) const;
    void put(const Was &was);
    /** The ones that follow a fixture to another one (not Move nor Curve FX) */
    QList<Was> all() const;
    /** $were with what the takers get. $changed: the ones it changed */
    QVariantMap giveAll(const QList<Was> &were, Pairs &who, bool dry, QList<quint32> *changed);
    void putStatics(quint32 show, const QMap<Key, uchar> &values, const QString &text);
    /** What the editors undo names channels of before */
    void forgetHistories();
    QVariantMap changeTo(const QVariantList &ids, const QString &manufacturer, const QString &model,
                         const QString &mode, bool dry);

    DtcCore *m_core;
    /** What the last copy() changed, and the places it gave in the fans */
    QList<quint32> m_changed;
    QList<QPair<int, quint32>> m_placed;
    /** The last one was a change(): the patch undoes it */
    bool m_retyped = false;
};

#endif
