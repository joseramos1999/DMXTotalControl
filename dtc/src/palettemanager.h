/*
  DMX Total Control
  palettemanager.h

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

#ifndef PALETTEMANAGER_H
#define PALETTEMANAGER_H

#include <QObject>
#include <QColor>
#include <QHash>
#include <QMap>
#include <QPair>
#include <QSet>
#include <QVariant>
#include <QPointF>
#include <QVector3D>

#include "aim.h"

class QXmlStreamReader;
class QXmlStreamWriter;
class PatchManager;
class FixtureMatch;
class Programmer;
class QLCChannel;
class Fixture;
class Doc;

#define KXMLDTCPalettes QStringLiteral("Palettes")

/**
 * Palettes: intensity, position, colour
 * and beam values recorded from the programmer, for each fixture, or all of
 * them at once ("all": every value but the maintenance channels).
 *
 * They go by reference: the scenes, cues and steps recorded with a palette
 * remember it, so correcting the palette (refocusing "Singer") changes every
 * one that uses it. On a fixture the palette was not recorded for, it uses
 * the values of a fixture of the same type, else the same attributes (and,
 * for colours, the mix of its colour).
 *
 * A palette recorded on several fixtures is a fan, in the order they were
 * selected: the fixtures it was not recorded on share it out in the order
 * of the selection (or of the group), and each one keeps its place in it.
 *
 * Recorded while Follow aims its heads, a palette keeps the point of the
 * plan too: when a head moves, hangs at another height or faces another way,
 * its pan and tilt are worked out again, and the heads it was not recorded on
 * aim at the point as well.
 *
 * Palettes are part of the show (DMX Total Control section): the scenes keep
 * their plain values too, so QLC+ still plays them.
 */
class PaletteManager : public QObject
{
    Q_OBJECT
    friend class FixtureClone;
    friend class PatchHistory;

    /** [{ id, type, number, name, code, color, fixtures, spread, scenes }] by
     *  type and number (code: "COL 2", as the command line says it; spread:
     *  the fixtures it was not recorded on that have a place in its fan;
     *  aims: it keeps a point of the plan; unreached: how many of its heads
     *  don't get there;
     *  scenes: the scenes, the cuelists and the steps that use it) */
    Q_PROPERTY(QVariantList palettes READ palettes NOTIFY palettesChanged)
    /** (barra de pestañas · ola 4) How many times the palettes changed: what
     *  follows them without reading them all (palettes counts their uses) */
    Q_PROPERTY(int revision READ revision NOTIFY palettesChanged)
    /** How each palette is on the selection: { "<id>": 0 none, 1 some, 2 all } */
    Q_PROPERTY(QVariantMap states READ states NOTIFY statesChanged)
    /** How many programmer values of the selection each type would record: { type: n } */
    Q_PROPERTY(QVariantMap recordable READ recordable NOTIFY statesChanged)

public:
    PaletteManager(Doc *doc, Programmer *programmer, PatchManager *patch, QObject *parent = nullptr);

    /** "intensity", "position", "colour", "beam", "all" */
    Q_INVOKABLE static QStringList types();
    /** The type of palette that records a channel, or "" (maintenance, nothing) */
    static QString typeOf(const QLCChannel *channel);
    /** Whether a palette of $type records a channel: the ones of its type, or
     *  for "all" every channel but the maintenance ones (lamp, reset) */
    static bool records(const QString &type, const QLCChannel *channel);
    /** The command word of a type: INT, POS, COL, BEAM, PAL (not translated) */
    static QString word(const QString &type);

    QVariantList palettes() const;
    /** (ola 4) The palettes in the order of palettes(), of $type only (""
     *  every one), with { id, type, number, name, code, color } and nothing
     *  counted: for what reads them often (the SHOW, the phones) */
    QVariantList briefs(const QString &type = QString()) const;
    int revision() const { return m_revision; }
    QVariantMap states() const;
    QVariantMap recordable() const;
    /** One palette, like in palettes(), or an empty map */
    Q_INVOKABLE QVariantMap palette(int id) const;
    /** The palette $number of $type, or -1 */
    Q_INVOKABLE int paletteByNumber(const QString &type, int number) const;
    /** The names of the palettes $ids, in the order of the palettes (by type
     *  and number); IDs of no palette are left out */
    QStringList namesOf(const QSet<int> &ids) const;

    /** Record the programmer values of the selection of $type as a new palette.
     *  Those values then come from it. @return its id, or -1 if there is nothing to record */
    Q_INVOKABLE int record(const QString &type, const QString &name = QString(), int number = -1);
    /** Update: the programmer values of the selection go into the palette,
     *  the other fixtures keep theirs. The scenes that use it follow */
    Q_INVOKABLE bool update(int id);
    /** The same with the programmer values of $channels, whatever is selected */
    bool updateChannels(int id, const QSet<QPair<quint32, quint32>> &channels);
    /** Whether the palette has values of $fixture itself (with $itsType, of
     *  any fixture of its type) */
    bool recordedOn(int id, quint32 fixture, bool itsType = false) const;
    /** Whether the palette, not recorded on $fixture, aims it at its point */
    bool aimsAt(int id, quint32 fixture) const;
    /** Record over: the palette gets exactly the values of the selection */
    Q_INVOKABLE bool replace(int id);
    Q_INVOKABLE void rename(int id, const QString &name);
    /** Give a palette another number in its type. @return an error, empty when done */
    Q_INVOKABLE QString setNumber(int id, int number);
    /** Delete a palette: the scenes keep its values */
    Q_INVOKABLE void remove(int id);

    /** The palette on the selection of the programmer (the fixtures it was not
     *  recorded on keep a place in its fan). @return how many fixtures took it */
    Q_INVOKABLE int apply(int id);
    /** The selected fixtures it was not recorded on get a new place in its
     *  fan, in the order of the selection, and take it; what uses them
     *  follows. @return how many got a place */
    Q_INVOKABLE int spreadAgain(int id);
    /** Select the fixtures of the palette and apply it, to change it and update it */
    Q_INVOKABLE bool load(int id);

    /** Live (SHOW, mappings): the palette as a live edit of the programmer on a
     *  fixture group (its fan in the order of the group), or its own fixtures
     *  with $groupId -1 */
    void setLive(int id, int groupId, bool on, int fadeMs = 0);
    bool isLive(int id, int groupId) const;
    /** (barra de pestañas · ola 4) Whether the palette $id goes on a
     *  fixture of the group (-1: its own fixtures) live: setLive does
     *  nothing when it doesn't */
    bool canGoLive(int id, int groupId) const;
    /** How each palette of $ids is live on the group: 1 on (isLive), 0 off,
     *  -1 it goes on none of its fixtures (canGoLive); IDs of no palette are
     *  left out. The values of the programmer read once (the phones' state).
     *  On (isLive too): every value it gives the group comes from it; with
     *  fixtures that aren't protected special effects, those that are say
     *  nothing (the programmer gives them none: applyPaletteValues) */
    QHash<int, int> liveStates(const QList<int> &ids, int groupId) const;

    /** The fixtures $takers, that the palettes weren't recorded on, take in each
     *  fan the place of the ones they copy ($sourceOf). What uses them
     *  follows. @return the palettes and fixtures given one: forgetPlaces()
     *  takes them back */
    QList<QPair<int, quint32>> placeLike(const QList<quint32> &takers, const QHash<quint32, quint32> &sourceOf);
    void forgetPlaces(const QList<QPair<int, quint32>> &placed);
    /** Fixtures that are of another type now ($matches): what was recorded on
     *  them is what it is there. @return the palettes it changed: refresh() */
    QSet<int> retype(const QHash<quint32, FixtureMatch> &matches);
    /** What uses the palettes $ids follows them (with $heads, on those only) */
    void refresh(const QSet<int> &ids, const QSet<quint32> *retyped = nullptr, const QSet<quint32> *heads = nullptr);
    /** The plan is this one: which heads don't get to their point (their values stay) */
    void settleAims();

    /** The colour $fixture shows with $values (channel -> value): its emitters
     *  (white on the three), else the slot of its wheel */
    static QColor colourOf(const Fixture *fixture, const QMap<quint32, uchar> &values);
    /** $colour on $fixture: its mix, or else the closest slot of its wheel */
    static QMap<quint32, uchar> colourOn(const Fixture *fixture, const QColor &colour);
    /** The middle of the slot of $wheel closest to $colour (-1: none says its colour) */
    static int slotFor(const QLCChannel *wheel, const QColor &colour);

    /** The values of a palette on a fixture: channel -> value (empty: it doesn't apply) */
    QMap<quint32, uchar> valuesFor(int id, quint32 fixtureId) const;

    /*********************************************************************
     * The scenes that use palettes
     *********************************************************************/
    /** The palette of each value of a scene (static or FX) that comes from one */
    QHash<QPair<quint32, quint32>, int> sceneRefs(quint32 functionId) const;
    void setSceneRefs(quint32 functionId, const QHash<QPair<quint32, quint32>, int> &refs);
    /** Some values of a scene were written ($written): theirs are now $refs */
    void mergeSceneRefs(quint32 functionId, const QHash<QPair<quint32, quint32>, int> &refs,
                        const QList<QPair<quint32, quint32>> &written);
    /** The palettes a scene uses: [{ id, type, number, name, color, channels }] */
    Q_INVOKABLE QVariantList scenePalettes(quint32 functionId) const;

    void clear();
    /** $add: to what there is (those of another show: ShowParts) */
    bool loadXML(QXmlStreamReader &root, bool add = false);
    /** The highest ID given to a palette */
    int lastId() const { return m_lastId; }
    bool saveXML(QXmlStreamWriter *doc) const;
    /** Once a show is loaded: the cues and steps that name a palette that isn't
     *  there (a damaged or edited file) keep their values as plain values, like
     *  when it is deleted; and no palette made later gets an ID up to
     *  $usedId (what the SHOW and the mappings still name) */
    void afterLoad(int usedId);

signals:
    void palettesChanged();
    void statesChanged();
    /** A palette has other values, or was deleted: a look kept from before
     *  has the ones it had */
    void looksOutdated();

private slots:
    void slotFunctionRemoved(quint32 id);
    /** A cuelist or steps were added or changed: the palettes their cues or
     *  steps use (counted in "scenes") may have changed */
    void slotFunctionChanged(quint32 id);
    void slotFixtureRemoved(quint32 id);
    /** The programmer or the palettes changed: the states are made again when read */
    void slotStatesChanged();

private:
    struct Value
    {
        quint32 channel;
        /** The attribute of the channel (programmer key) and the name of its
         *  capability at that value, to use it on other fixture types */
        QString key;
        QString capability;
        uchar value;
        auto all() const { return std::tie(channel, key, capability, value); }
        bool operator==(const Value &other) const { return all() == other.all(); }
    };
    struct Entry
    {
        quint32 fixture;
        QString manufacturer;
        QString model;
        QString mode;
        QList<Value> values;
        /** Recorded with Follow: the point it aims at (mm), its pan and tilt
         *  there (degrees), and whether it gets there */
        bool aimed = false;
        QVector3D point = QVector3D();
        QPointF angles = QPointF();
        bool reached = true;
        auto all() const { return std::tie(fixture, manufacturer, model, mode, values, aimed, point, angles, reached); }
        bool operator==(const Entry &other) const { return all() == other.all(); }
    };
    struct Palette
    {
        int id;
        QString type;
        int number;
        QString name;
        QColor color;
        /** In the order the fixtures were selected: the fan */
        QList<Entry> entries;
        /** The fixtures it was not recorded on, and their place in its fan
         *  (0 the first entry .. 1 the last), given the first time they take it */
        QHash<quint32, qreal> places;
        auto all() const { return std::tie(id, type, number, name, color, entries, places); }
        bool operator==(const Palette &other) const { return all() == other.all(); }
    };

    Palette *find(int id);
    const Palette *find(int id) const;
    QVariantMap toMap(const Palette &palette) const;
    /** The programmer values of $type on the selection (or only $channels), as entries */
    QList<Entry> entriesFromProgrammer(const QString &type, const QSet<QPair<quint32, quint32>> *channels = nullptr) const;
    bool updateWith(int id, const QSet<QPair<quint32, quint32>> *channels);
    bool sameType(const Entry &entry, const Fixture *fixture) const;
    /** A fan: recorded on two fixtures of the same type at least (one
     *  fixture of each type gives what it gives on its own) */
    static bool isFan(const Palette &palette);
    /** $fixture, not recorded in the fan $palette, follows its place in it:
     *  its type has no recorded fixture or several (one alone gives its values) */
    bool takesPlace(const Palette &palette, const Fixture *fixture) const;
    /** The values of an entry: channel -> value */
    static QMap<quint32, uchar> valuesOf(const Entry &entry);
    /** A palette on a fixture it was not recorded for, nor its type; with a
     *  $place in its fan, the colour there and the attributes of the nearest
     *  recorded fixture */
    QMap<quint32, uchar> genericValues(const Palette &palette, const Fixture *fixture, qreal place = -1) const;
    /** The values at $place (0..1) of a fan of entries of the type of $fixture:
     *  pan, dimmer, RGB... between its two neighbours (16 bit with their
     *  fine channels), wheels and other stepped channels from the nearest one */
    QMap<quint32, uchar> fanValues(const QList<const Entry *> &fan, const Fixture *fixture, qreal place) const;
    /** The colour of a palette at $place in its fan: the blend of the colours
     *  of the two recorded fixtures around it */
    QColor fanColour(const Palette &palette, qreal place) const;
    /** The fixtures of $ordered it was not recorded on get their place in
     *  the fan of $palette (with $again, the ones that had one too). What
     *  uses them follows. @return how many got a place */
    int placeFixtures(Palette &palette, const QList<quint32> &ordered, bool again);
    /** The moving heads on the plan, how they are there and what they give to
     *  turn (an inversion, limits, another mode), if a palette aims at a point
     *  (not the scanners nor the protected special effects) */
    QHash<quint32, QPair<AimMount, QByteArray>> mounts() const;
    /** The point $fixture, not recorded in $palette, aims at: the one of the
     *  first head of its type recorded with Follow, else of the first of all
     *  (nullptr: none) */
    const QVector3D *pointOf(const Palette &palette, const Fixture *fixture) const;
    /** $fixture, not recorded in $palette, aims at its point */
    bool aimsThere(const Palette &palette, const Fixture *fixture) const;
    /** $entry works out its pan and tilt from where it is now. True when they change */
    bool aim(Entry &entry) const;
    /** $now, that $had was, keeps its point if its pan and tilt are the same */
    void keepAim(Entry &now, const Entry &had) const;
    /** The palettes that aim $heads at a point follow them; the ones that
     *  don't get there any more are said */
    void aimAgain(const QSet<quint32> &heads);
    /** The heads moved, or their height, their way or their travel changed */
    void slotPlanChanged();
    QColor colourOf(const Entry &entry) const;
    /** The colour a palette of $type keeps (colour and "all" palettes): the
     *  one of the first of $entries that has one */
    QColor colourOf(const QString &type, const QList<Entry> &entries) const;
    /** The fixtures a live palette goes on */
    QList<quint32> liveFixtures(const Palette &palette, int groupId) const;
    /** As liveStates, one palette, with the palettes of the programmer
     *  values $refs */
    int liveState(const Palette &palette, int groupId, const QHash<QPair<quint32, quint32>, int> &refs) const;
    /** The palette changed: the programmer and the scenes that use it follow.
     *  With $heads (they moved), only what they do: the others stay */
    void propagate(int id, const QSet<quint32> *retyped = nullptr, const QSet<quint32> *heads = nullptr);
    /** The programmer values of the selection (or of $channels) now come from the palette */
    void linkProgrammer(int id, const QSet<QPair<quint32, quint32>> *channels = nullptr);
    int nextNumber(const QString &type) const;
    void sort();

private:
    Doc *m_doc;
    Programmer *m_programmer;
    PatchManager *m_patch;
    QList<Palette> m_palettes;
    /** The heads as the points were last worked out for */
    QHash<quint32, QPair<AimMount, QByteArray>> m_mounts;
    int m_lastId;
    /** functionId -> (fixture, channel) -> palette */
    QHash<quint32, QHash<QPair<quint32, quint32>, int>> m_sceneRefs;
    /** cuelists and steps: ID -> the palettes they refer to (their references
     *  live in their cues and steps) */
    QHash<quint32, QSet<int>> m_listRefs;
    /** palettesChanged, counted */
    int m_revision;
    /** states() and recordable(), made once after each change */
    mutable bool m_statesDirty;
    mutable QVariantMap m_states;
    mutable QVariantMap m_recordable;
};

#endif
